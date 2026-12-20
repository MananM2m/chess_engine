# Performance Evaluation of Population-Count Algorithms in a C++ Chess Engine


## Abstract

This report evaluates four approaches to counting set bits in 64-bit chess bitboards: naive iteration, Brian Kernighan's algorithm, software parallel counting (SWAR), and the C++20 standard-library function `std::popcount`. The objective was to select a production implementation for the engine while investigating the effects of bit density, compiler optimization, hardware instruction selection, and SIMD vectorization.

The experiments were performed on an AMD Ryzen 5 7600X3D using GCC with three release-build configurations. Six input distributions, ranging from empty to nearly full bitboards, were evaluated using identical datasets and a fixed random seed. Each reported measurement represents the median of five trials, with one million logical population-count operations per trial.

Without native CPU targeting, SWAR achieved the lowest average execution time (0.843 ns per bitboard). With native CPU targeting and automatic vectorization enabled, `std::popcount` achieved 0.056 ns per bitboard in the bulk benchmark, approximately 27.65 times faster than its baseline configuration. Assembly inspection confirmed the use of the scalar `POPCNT` and vector `VPOPCNTQ` instructions. Disabling automatic vectorization increased the average time for `std::popcount` to 0.259 ns, indicating a further 4.62-fold throughput improvement from vectorization in this workload.

All reported checksum comparisons passed. Based on the results, `std::popcount` was selected as the engine's default population-count implementation. The alternative algorithms will be retained for testing, education, and future benchmarking. These results characterize isolated bulk throughput rather than individual instruction latency or complete chess-engine performance.

## 1. Introduction

### 1.1 Bitboards in chess engines

A bitboard represents a set of chessboard squares as a 64-bit unsigned integer. The engine maps square A1 to bit 0 and H8 to bit 63, allowing occupancy, piece locations, and attack sets to be manipulated through integer and bitwise operations.

Population count (also called popcount or Hamming weight) determines the number of set bits in a bitboard. For example:

```text
00000000 -> 0
00010101 -> 3
11111111 -> 8
```

Population counting will be useful for:

- Counting pieces of each type and color.
- Measuring occupancy and material balance.
- Counting attacked or controlled squares.
- Evaluating pawn structure, mobility, and other position features.
- Supporting future search and evaluation optimizations.

The engine's existing foundational layer includes square and piece encodings, rank and file masks, bit manipulation, directional shifts, north/south fills, least- and most-significant-bit scans, and bitboard iteration. These primitives establish the representation on which the board and position modules will be built.

### 1.2 Research objectives

This study investigates the following questions:

1. How does the number of set bits affect each population-count algorithm?
2. How much performance improvement results from targeting the host CPU?
3. Can the compiler recognize a software algorithm and replace it with a hardware instruction?
4. What additional throughput is obtained through automatic SIMD vectorization?
5. Which implementation should be used in the production chess engine?

## 2. Algorithms

Let `w` denote the word width (64 bits in this engine) and `k` denote the number of set bits.

### 2.1 Naive iteration

The naive algorithm examines all 64 bit positions, accumulates the value of each bit, and returns the total.

Its source-level work is proportional to the word width, O(w), regardless of bit density. The algorithm is straightforward and useful as an independent reference implementation, but it performs more individual operations than necessary.

### 2.2 Kernighan's algorithm

Kernighan's algorithm repeatedly clears the least-significant set bit:

```cpp
constexpr int countBitsKernighan(Bitboard board) noexcept {
    int count = 0;
    while (board != 0) {
        board &= board - 1;
        ++count;
    }
    return count;
}
```

Subtracting one flips the least-significant set bit and the lower bits. The subsequent AND clears exactly that set bit.

For example:

```text
board       = 10110000
board - 1   = 10101111
AND result  = 10100000
```

The source-level loop executes exactly k times and therefore has O(k) work. Sparse bitboards require fewer iterations than dense bitboards, provided the compiler preserves the original loop.

### 2.3 SWAR (SIMD Within A Register)

SWAR uses parallel arithmetic on groups of bits within a single integer. The implemented version successively combines counts for groups of 2, 4, 8, 16, 32, and 64 bits.

```cpp
constexpr int countBitsSWAR(Bitboard board) noexcept {
    board = (board & 0x5555555555555555ULL)
          + ((board >> 1) & 0x5555555555555555ULL);
    board = (board & 0x3333333333333333ULL)
          + ((board >> 2) & 0x3333333333333333ULL);
    board = (board & 0x0F0F0F0F0F0F0F0FULL)
          + ((board >> 4) & 0x0F0F0F0F0F0F0FULL);
    board = (board & 0x00FF00FF00FF00FFULL)
          + ((board >> 8) & 0x00FF00FF00FF00FFULL);
    board = (board & 0x0000FFFF0000FFFFULL)
          + ((board >> 16) & 0x0000FFFF0000FFFFULL);
    board = (board & 0xFFFFFFFFULL)
          + ((board >> 32) & 0xFFFFFFFFULL);
    return static_cast<int>(board);
}
```

For a word width that is a power of two, the generalized algorithm has O(log w) aggregation stages. For a 64-bit bitboard, it always executes six source-level stages, independent of bit density.

SWAR resembles a parallel reduction or adder tree, making it a useful conceptual starting point for a future hardware population-count unit.

### 2.4 Standard-library population count

C++20 provides `std::popcount` through the `<bit>` header:

```cpp
constexpr int countBits(Bitboard board) noexcept {
    return std::popcount(board);
}
```

The standard defines the result, not a particular instruction sequence. The compiler may use software operations, a scalar hardware instruction, or vectorized instructions when the surrounding code permits.

### 2.5 Algorithmic comparison

| Algorithm | Generalized source-level work | Density dependent? | Primary advantage |
|---|---|---|---|
| Naive | O(w) | No | Simple independent reference |
| Kernighan | O(k) loop iterations | Yes, before optimization | Efficient sparse-set iteration |
| SWAR | O(log w) stages | No | Fixed-stage software parallelism |
| `std::popcount` | Implementation dependent | Implementation dependent | Portable interface and compiler optimization |

Because the engine always uses 64-bit words, all four operations are bounded by a constant with respect to word width. The complexity notation above explains their differing work patterns when generalized to other widths, not an asymptotic difference in chessboard size.

## 3. Experimental Methodology

### 3.1 Hardware and software environment

| Parameter | Configuration |
|---|---|
| Processor | AMD Ryzen 5 7600X3D, 6 cores |
| Operating system | Windows 11 |
| Compiler | GCC 13.2.0 (MinGW-w64; version recorded in native assembly) |
| Language standard | C++20 |
| Build system | CMake and Ninja |
| Optimization level | Release, `-O3` |
| Assertions | Disabled (`NDEBUG`) |
| Bitboard type | `std::uint64_t` |
| Timing mechanism | `std::chrono::steady_clock` |

Exact operating frequencies, background CPU activity, thread affinity, and hardware performance-counter measurements were not recorded.

### 3.2 Compiler configurations

Three configurations were evaluated to distinguish baseline compilation, native instruction selection, and automatic SIMD vectorization.

| Configuration | Additional compiler flags | Description |
|---|---|---|
| Baseline | None | Standard release build, compiler-default target |
| Native scalar | `-march=native -fno-tree-vectorize` | Host CPU targeting with automatic tree vectorization disabled |
| Native SIMD | `-march=native` | Host CPU targeting with automatic vectorization enabled |

All configurations use the same source algorithms and release optimization level. The baseline may still contain vectorized code using the default instruction-set target. The term *native scalar* denotes the intended disabled-auto-vectorization comparison, not a guarantee that every instruction in the executable is scalar.

### 3.3 Input datasets

Each configuration used the same six distributions.

| Dataset | Number of boards | Average set bits | Approximate occupancy | Expected use |
|---|---:|---:|---:|---|
| Empty | 100,000 | 0 | 0.0% | Empty masks and boundary cases |
| Sparse | 100,000 | 2.50532 | 3.9% | Small piece or attack sets |
| Pawn-like | 100,000 | 6.49573 | 10.1% | Pawn-sized piece sets |
| Medium density | 100,000 | 20.0078 | 31.3% | Partial occupancy and larger masks |
| Random | 100,000 | 32.0189 | 50.0% | General randomized bitboards |
| Dense | 100,000 | 60.0085 | 93.8% | Nearly full masks and stress cases |

These synthetic distributions approximate different bitboard densities; they are not sampled from actual engine search positions.

### 3.4 Benchmark protocol

- Random seed: 42.
- Dataset size: 100,000 bitboards (approximately 0.8 MB of input storage).
- Repetitions: 10 per timed trial.
- Trials: 5 per algorithm and dataset.
- Reported result: median trial.
- Logical operations per timed trial: 100,000 × 10 = 1,000,000.
- Timing excludes dataset generation and printed output.
- Warm-up runs and rotation of algorithm order were included in the benchmark design to reduce order effects.
- Each timed computation accumulates its population counts into a checksum, which is used in the output and compared against the expected result.

For each trial:

**Average time per operation (ns)** = elapsed time in nanoseconds / logical operations.

**Throughput (million operations per second)** = logical operations / elapsed seconds / 1,000,000.

**Speedup** = reference execution time / candidate execution time.

An operation denotes one logical population count in the benchmark, not one machine instruction. Multiple logical operations may be executed within a single vector instruction.

## 4. Experimental Results

All values in the following tables are nanoseconds per logical population-count operation. Lower values indicate higher bulk throughput.

### 4.1 Baseline release: `-O3`

| Dataset | Naive | Kernighan | SWAR | std::popcount |
|---|---:|---:|---:|---:|
| Empty | 7.315 | 0.448 | 0.856 | 1.570 |
| Sparse | 7.382 | 4.535 | 0.863 | 1.584 |
| Pawn-like | 7.288 | 6.166 | 0.858 | 1.578 |
| Medium density | 7.305 | 12.671 | 0.859 | 1.574 |
| Random | 6.873 | 17.746 | 0.808 | 1.480 |
| Dense | 6.988 | 28.528 | 0.816 | 1.503 |
| **Mean** | **7.192** | **11.682** | **0.843** | **1.548** |

SWAR provided the lowest average execution time and was the fastest algorithm in five of the six datasets. Kernighan was fastest for empty boards, where its source loop performs no iterations.

Kernighan's time increased from 0.448 ns on empty boards to 28.528 ns on dense boards, demonstrating the cost of a workload-dependent loop.

### 4.2 Native scalar: `-O3 -march=native -fno-tree-vectorize`

| Dataset | Naive | Kernighan | SWAR | std::popcount |
|---|---:|---:|---:|---:|
| Empty | 14.803 | 0.436 | 1.476 | 0.260 |
| Sparse | 14.893 | 0.440 | 1.479 | 0.256 |
| Pawn-like | 14.685 | 0.434 | 1.469 | 0.260 |
| Medium density | 14.711 | 0.431 | 1.467 | 0.256 |
| Random | 14.721 | 0.434 | 1.483 | 0.257 |
| Dense | 14.819 | 0.436 | 1.473 | 0.262 |
| **Mean** | **14.772** | **0.435** | **1.475** | **0.259** |

Native targeting made Kernighan's execution time nearly independent of density. The standard implementation was fastest across all datasets, even without automatic vectorization.

### 4.3 Native SIMD: `-O3 -march=native`

| Dataset | Naive | Kernighan | SWAR | std::popcount |
|---|---:|---:|---:|---:|
| Empty | 3.029 | 0.458 | 0.426 | 0.056 |
| Sparse | 3.022 | 0.462 | 0.428 | 0.056 |
| Pawn-like | 3.022 | 0.458 | 0.428 | 0.056 |
| Medium density | 3.023 | 0.461 | 0.430 | 0.056 |
| Random | 3.025 | 0.461 | 0.432 | 0.056 |
| Dense | 3.025 | 0.461 | 0.427 | 0.056 |
| **Mean** | **3.024** | **0.460** | **0.429** | **0.056** |

The optimized standard implementation achieved approximately 17.8 billion logical population counts per second in the measured bulk workload. This is an aggregate throughput figure, not a measurement of isolated instruction latency.

### 4.4 Cross-configuration comparison

| Algorithm | Baseline (ns/op) | Native scalar (ns/op) | Native SIMD (ns/op) | Baseline → native SIMD speedup | Native scalar → native SIMD speedup |
|---|---:|---:|---:|---:|---:|
| Naive | 7.192 | 14.772 | 3.024 | 2.38× | 4.88× |
| Kernighan | 11.682 | 0.435 | 0.460 | 25.39× | 0.95× |
| SWAR | 0.843 | 1.475 | 0.429 | 1.97× | 3.44× |
| std::popcount | 1.548 | 0.259 | 0.056 | 27.65× | 4.62× |

The means are arithmetic averages of the six reported dataset medians, giving each dataset equal weight. Speedups are calculated from the unrounded means of the supplied timings. This weighting is a convenient summary and does not represent the frequency of operations in an actual chess engine.

In the native SIMD build, the standard implementation was approximately:

- **54.01×** faster than naive iteration.
- **8.22×** faster than Kernighan's implementation.
- **7.65×** faster than SWAR.

Compared with the fastest baseline algorithm (SWAR), the selected native standard implementation was approximately 15.06× faster.

### 4.5 Correctness validation

For all three configurations, all four algorithms produced the following matching checksums.

| Dataset | Expected accumulated count | Baseline | Native scalar | Native SIMD |
|---|---:|---|---|---|
| Empty | 0 | PASS | PASS | PASS |
| Sparse | 2,505,320 | PASS | PASS | PASS |
| Pawn-like | 6,495,730 | PASS | PASS | PASS |
| Medium density | 20,007,750 | PASS | PASS | PASS |
| Random | 32,018,890 | PASS | PASS | PASS |
| Dense | 60,008,460 | PASS | PASS | PASS |

Identical aggregate checksums provide evidence that the algorithms agree over the tested workloads. They are not a formal proof of correctness: individual errors could theoretically cancel in a sum. Per-input comparisons and compile-time edge-case tests should remain part of the engine's separate correctness suite.

## 5. Assembly-Level Analysis

Native assembly generated from the actual benchmark translation unit was examined to determine which instructions executed the population-count computations.

### 5.1 Compiler recognition of Kernighan's algorithm

The native benchmark assembly contained the following scalar loop:

```asm
.L1513:
    mov     rax, QWORD PTR [rdx]
    mov     r8, rbx
    popcnt  r11, rax
    add     rbx, r11
    test    rax, rax
    cmove   rbx, r8
    add     rdx, 8
    cmp     rdx, r10
    jne     .L1513
```

The `POPCNT` instruction counts the set bits in a scalar operand. GCC recognized the original software pattern and replaced its bit-clearing loop with hardware population counting. The zero-input check and conditional move remain in this generated path.

This explains the near-flat native timing for Kernighan across all densities. It also explains why disabling automatic vectorization had little effect on its performance: the inspected native path already uses scalar population counting.

The 0.95× scalar-to-SIMD ratio for Kernighan is a small slowdown, not a speedup. With only median timings and no dispersion data, it should not be treated as a statistically established regression.

### 5.2 Vectorization of the standard implementation

The native assembly contains this vectorized inner loop:

```asm
.L1559:
    vpopcntq zmm1, ZMMWORD PTR [rax]
    add      rax, 64
    vpaddq   zmm0, zmm0, zmm1
    cmp      r11, rax
    jne      .L1559
```

A ZMM register holds 512 bits, divided here into eight 64-bit lanes. The AVX-512 vector population-count instruction `VPOPCNTQ` computes the population count of each lane independently.

```text
512-bit vector
+-----+-----+-----+-----+-----+-----+-----+-----+
| B0  | B1  | B2  | B3  | B4  | B5  | B6  | B7  |
+-----+-----+-----+-----+-----+-----+-----+-----+
                     VPOPCNTQ
+-----+-----+-----+-----+-----+-----+-----+-----+
| PC0 | PC1 | PC2 | PC3 | PC4 | PC5 | PC6 | PC7 |
+-----+-----+-----+-----+-----+-----+-----+-----+

B = 64-bit bitboard; PC = population count
```

| Instruction | Role |
|---|---|
| `vpopcntq` | Computes eight independent 64-bit population counts |
| `add rax, 64` | Advances the input pointer by eight bitboards |
| `vpaddq` | Adds the lane counts to vector accumulators |
| `cmp` and `jne` | Control the iteration over the input array |

After the vector loop, the generated code reduces the accumulated lanes into a scalar checksum. The assembly also contains smaller vector and scalar paths to handle remaining elements when the input length is not a multiple of the vector width.

The surrounding code initializes a repetition counter to ten and preserves an outer decrement-and-branch loop. This confirms that the inspected native standard-library benchmark path does not simply compute the sum once and multiply it by ten.

One vector instruction processing eight bitboards does not imply an eightfold performance improvement: memory accesses, accumulation, instruction throughput, and loop overhead also contribute to execution time.

### 5.3 Vectorization of SWAR

The optimized SWAR benchmark also contains vectorized bitwise and shift operations such as:

```asm
vpsrlq zmm1, zmm2, 2
vpandq zmm2, zmm2, zmm5
vpandq zmm1, zmm1, zmm5
```

The compiler applies the SWAR aggregation stages across several bitboards in parallel. SWAR therefore benefits from two levels of parallelism:

1. Multiple partial counts within each 64-bit word.
2. Multiple independent words in a vector register.

However, SWAR still requires several dependent arithmetic and masking stages, whereas the standard implementation can use a dedicated population-count instruction. This is consistent with its lower measured native throughput.

### 5.4 Effect of automatic vectorization

Disabling vectorization while retaining native CPU targeting caused the following changes:

- Naive iteration became approximately 4.88 times slower.
- SWAR became approximately 3.44 times slower.
- `std::popcount` became approximately 4.62 times slower.
- Kernighan's performance remained broadly similar.

The native vector assembly directly establishes that the standard implementation and SWAR were vectorized. The timing comparison supports attribution of much of their improvement to that optimization. The native scalar and baseline assembly were not independently verified in this report; explanations for those configurations are based on the flags and observed timings rather than direct instruction inspection.

## 6. Discussion and Limitations

### 6.1 Algorithm versus implementation

The source-code complexity of an algorithm is not necessarily an accurate predictor of its optimized runtime. Kernighan's algorithm provides the clearest example: the original work varies with the number of set bits, but the native compiler transformed it into an implementation whose execution time is effectively independent of bit density in these tests.

The C++20 standard-library interface enables the compiler to choose an implementation appropriate for the target architecture without requiring engine code to contain CPU-specific intrinsics.

### 6.2 Throughput versus latency

The measured 0.056 ns/op for native `std::popcount` should not be interpreted as the latency of a single population-count instruction.

The benchmark repeatedly processes contiguous arrays of independent values, allowing the compiler and processor to exploit SIMD, instruction-level parallelism, cached input data, and efficient accumulation.

Chess-engine evaluation often performs population counts on individual bitboards interspersed with other operations. Those accesses and data dependencies may not offer the same opportunity for vectorization.

### 6.3 Other limitations

- Only one CPU, operating system, compiler version, and optimization level were examined.
- The tested distributions are synthetic rather than collected from actual engine positions.
- Repeated traversal of the approximately 0.8 MB dataset may favor cached access. Larger working sets could yield different throughput.
- Median-of-five reporting reduces the influence of individual noisy trials, but raw trial results, confidence intervals, and variance were not retained.
- CPU frequency, temperature, thread placement, and other running processes were not controlled or logged.
- Aggregate checksums cannot replace exhaustive or differential correctness tests.
- The experiment measures compiler-optimized algorithm implementations, not instruction-isolated performance of the original handwritten algorithms.
- Native code can use instructions unavailable on other processors. Such binaries should not be assumed portable.

No claim is made that the complete chess engine will run 27.65 or 54 times faster. Whole-engine performance will depend on move generation, position updates, evaluation, search, memory behavior, and many other factors.

## 7. Final Implementation Decisions

### 7.1 Production population count

The engine will use the C++20 standard-library implementation as its primary population-count operation:

```cpp
#include <bit>

constexpr int countBits(Bitboard board) noexcept {
    return std::popcount(board);
}
```

This choice is based on correctness, maintainability, portability of the source code, and measured performance with native CPU targeting. It also preserves compile-time evaluation.

The engine will not select different population-count algorithms based on bit density. Such selection would introduce extra logic without a demonstrated production benefit.

### 7.2 Alternative algorithms

| Function | Decision | Purpose |
|---|---|---|
| `countBitsNaive` | Retain | Independent reference, education, and benchmarking |
| `countBitsKernighan` | Retain | Educational comparison and compiler-pattern experiments |
| `countBitsSWAR` | Retain | Software parallelism, comparison, and hardware design reference |
| `countBits` | Use in production | Standard population-count interface |

Kernighan's bit-clearing operation remains useful independently of its population-count implementation, particularly for iterating through occupied or attacked squares using least-significant-bit operations.

### 7.3 Core bitboard design

The existing bitboard layer will remain the foundation of the engine:

- A 64-bit unsigned representation with A1 as bit 0.
- Compile-time rank, file, and square masks.
- Directional shifts that prevent horizontal wraparound.
- North and south fills for vertical propagation.
- Bit scanning and iteration through standard-library bit operations and unsigned bit arithmetic.
- Explicit handling of empty-board scans using `NO_SQUARE`.
- `constexpr` and `noexcept` where appropriate.
- Debug assertions and independent correctness tests.

No manual SIMD intrinsics, assembly routines, or architecture-specific algorithm dispatch will be added at this stage.

### 7.4 Build configuration

The project will retain a portable default release configuration. Native optimization will be an optional local build configuration rather than a mandatory global compiler flag.

Recommended build modes:

| Build mode | Purpose |
|---|---|
| Debug | Assertions, correctness testing, and development |
| Baseline release | Optimized, default-target compilation |
| Native release | Host-specific performance experiments |
| Native scalar release | Controlled comparison of automatic vectorization |

The use of a named native-optimization CMake option may be added later if useful; the current experiments use command-line compiler flags.

### 7.5 Benchmark infrastructure

The separate benchmark executable will be retained. Production engine execution should not automatically run microbenchmarks.

The infrastructure includes dataset generation, fixed seeds, repeated timing, median reporting, checksum validation, and throughput calculations. Future benchmarks can extend this approach to bit scanning, attack generation, move generation, and position updates when those components are implemented.

### 7.6 Future optimization policy

Further performance work will be driven by profiling and representative engine workloads rather than isolated bitboard benchmarks alone.

The next development phase will focus on board and position representation. Subsequent optimization should use legal move-generation tests, perft, and eventually search throughput and playing-strength measurements.

## 8. Reproduction Instructions

Run the following commands from the repository root in PowerShell using the configured C++20 toolchain.

### Baseline release

```powershell
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --target chess_benchmarks
```

### Native scalar release

```powershell
cmake -S . -B build/release-scalar -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_CXX_FLAGS=-march=native -fno-tree-vectorize"
cmake --build build/release-scalar --target chess_benchmarks
```

### Native SIMD release

```powershell
cmake -S . -B build/release-native -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_CXX_FLAGS=-march=native"
cmake --build build/release-native --target chess_benchmarks
```

Use fresh build directories if cached compiler flags differ from the intended configuration. If benchmarks are controlled by a CMake option in the repository, enable that option when configuring.

Locate the generated executable rather than assuming CMake places it directly in the build root:

```powershell
Get-ChildItem .\build\release-native -Recurse -Filter chess_benchmarks.exe
```

Run the returned executable path with the default seed of 42. Repeat for the other configurations.

### Generate and inspect assembly

```powershell
c++ -std=c++20 -O3 -DNDEBUG -march=native -Iinclude -S -masm=intel benchmarks/bitboard_benchmark.cpp -o build/benchmark-native.asm
Select-String -Path build/benchmark-native.asm -Pattern "popcnt|vpopcntq|vpaddq"
```

For additional experiments, generate the same assembly without native targeting and with `-fno-tree-vectorize` to directly verify how the compiler transforms each configuration.

### Final correctness checks

```powershell
cmake -S . -B build/debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug
ctest --test-dir build/debug --output-on-failure
```

The final debug test run should be completed before marking the bitboard foundation finished. Benchmark checksum results do not establish the outcome of this separate test run.

## 9. Future Research

Potential investigations include:

1. **Actual engine workloads:** Collect population-count inputs from move generation and evaluation to establish representative density distributions.
2. **Memory and repetition effects:** Vary dataset sizes and repetition counts to distinguish cached throughput from larger working-set performance.
3. **Instruction-level analysis:** Compare latency-sensitive dependency chains with independent, throughput-oriented computations.
4. **Cross-platform evaluation:** Repeat the experiments on other processors and compilers.
5. **Search performance:** Evaluate nodes per second and end-to-end engine behavior once search is implemented.
6. **Hardware acceleration:** Explore FPGA or ASIC designs for 64-bit population count, leading/trailing zero detection, bit scanning, and parallel attack generation. The SWAR reduction stages provide a useful starting point for studying a hardware adder tree. Area, timing, power, and verification would need to be measured separately.

## 10. Conclusion

Population counting provides a useful case study in the relationship between software algorithms and computer architecture. The baseline results demonstrate the effect of data density and software parallelism. The native release results demonstrate the impact of compiler pattern recognition, dedicated hardware instructions, and SIMD vectorization.

All three benchmark configurations passed aggregate checksum validation. SWAR was the fastest average implementation in the baseline release, while `std::popcount` was fastest in both native configurations. Native assembly confirmed scalar and vector population counting, and the scalar comparison showed that automatic vectorization substantially improves bulk throughput.

The final engine design therefore adopts `std::popcount` as the production interface, retains the alternatives as references, keeps architecture-specific compilation optional, and defers additional optimization until representative engine-level measurements are available.

## References and Experimental Evidence

The following project-generated records are the primary evidence for this report.

1. Chess Engine — Bitboard Benchmark: baseline release run, seed 42, December 2026.
2. Chess Engine — Bitboard Benchmark: native SIMD release run, seed 42, December 2026.
3. Chess Engine — Bitboard Benchmark: native scalar release run, seed 42, December 2026.
4. Native benchmark assembly generated from `benchmarks/bitboard_benchmark.cpp`, GCC 13.2.0. Relevant loops include `.L1513` (scalar population count) and `.L1559` (vector population count).
5. Project bitboard implementations and benchmark infrastructure developed during Phase 1.

The numerical tables are transcribed from the supplied benchmark outputs; the cross-configuration means and speedups are calculated from those reported values. No external experiments or whole-engine speed measurements are represented as completed work.
