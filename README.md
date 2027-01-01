# Chess Engine

A C++ project for a portable chess engine that will run as a native UCI program
and eventually power an interactive browser interface.

**Version 0.1.0 — In Development**

The project implements a C++20 bitboard chess core with attack detection,
legal move generation, and reversible position transitions. Perft tests
exercise the complete move-generation pipeline. Search, evaluation, and
the interactive protocol are the next development milestones.

## Development Status

### Implemented

- Fixed-width piece, color, square, and direction representations.
- Compile-time board masks and coordinate utilities.
- Bitboard manipulation, directional shifting, and directional fills.
- Bit scanning and efficient set-bit iteration.
- Four population-count implementations.
- Population-count performance benchmarking and assembly analysis.
- Twelve-bitboard board representation.
- Piece placement, removal, movement, and occupancy queries.
- Structural board consistency validation.
- Compile-time, exhaustive, and randomized differential tests.
- Chessboard visualization.
- Position representation and game-state management.
- Castling rights and en passant state management.
- Starting position construction.
- FEN parsing, serialization, and transactional input validation.
- Chess-specific position validation.
- Piece count and promotion budget validation.
- Castling and en passant consistency validation.
- Exhaustive king separation and position validity testing.
- Compact 16-bit move representation.
- Move flag encoding and classification.
- Exhaustive validation of all 56,448 supported move encodings.
- Occupancy-independent pawn, knight, and king attack generation.
- Parallel bulk bitboard attack computation.
- Alternative direct and composed knight attack algorithms.
- Alternative direct and grouped king attack algorithms.
- Compile-time precomputation of 256 attack bitboards using
  immutable 2 KiB lookup tables.
- Exhaustive and randomized differential attack verification.
- Occupancy-dependent rook, bishop, and queen attack generation.
- On-the-fly directional ray traversal.
- Compile-time precomputation of 512 directional rays.
- Nearest-blocker detection using bit scanning.
- Sliding attack generation through ray lookup tables.
- Relevant rook and bishop occupancy masks.
- Occupancy subset enumeration, expansion, and compression.
- Precomputation of 107,648 relevant sliding attack configurations.
- Fixed-size occupancy-indexed sliding attack tables.
- Multiplicative magic bitboard hashing.
- Constructive and destructive hash collision detection.
- Deterministically seeded randomized magic number generation.
- Standalone magic generation executable.
- Compile-time integration of generated magic metadata.
- Magic-indexed rook and bishop attack table generation.
- In-place initialization of large static attack tables.
- Immutable sliding attack table interfaces.
- Constant-time multiplicative magic attack indexing.
- Runtime rook, bishop, and queen magic attack lookup.
- Independent magic collision validation.
- Exhaustive magic attack verification infrastructure.
- Randomized differential testing of four sliding attack algorithms.
- Compact flat magic attack tables with per-square offsets.
- Unified runtime and compile-time piece attack dispatch.
- Reverse attack detection, check detection, and double-check detection.
- Fixed-capacity move lists without dynamic allocation.
- Pseudo-legal generation for every piece type and all special moves.
- Color-aware castling, promotion, and en passant generation.
- Reversible move execution with saved capture and historical state.
- Legal move filtering through make/check/unmake.
- Exact position restoration and randomized move-sequence regression tests.
- Recursive perft and leaf-level bulk counting.

### In Progress

- Integration and cross-platform verification of the perft test suite.
- UCI move serialization and perft divide verification.
- Material and positional evaluation.

### Planned

- Explicit game termination and draw adjudication.
- Negamax and alpha-beta search.
- UCI protocol support.
- Sliding attack benchmarking, production algorithm selection, and PEXT.
- Browser integration and experimental hardware acceleration.

## Objectives and design

- Validate legal moves against known perft counts before building search.
- Keep chess logic independent of terminal input and browser APIs.
- Measure changes with reproducible benchmarks and matches.

The implemented core uses 64-bit bitboards, with position management
and legal move generation built on top of this representation. Negamax with alpha-beta pruning will call
a handcrafted evaluator, with a custom NNUE evaluator planned later. A UCI adapter
will serve native clients. A TypeScript interface will use a WebAssembly build of
the same core.

See the [API reference](docs/API_REFERENCE.md) for a documentation of the entire structure of the project

See the [architecture](docs/ARCHITECTURE.md) and [roadmap](docs/ROADMAP.md).

## Performance Research

The project includes a dedicated benchmark executable for evaluating
low-level operations under controlled input distributions.

An initial population-count study compares:

- Naive bit iteration.
- Brian Kernighan's algorithm.
- SWAR (SIMD Within A Register).
- C++20 `std::popcount`.

The study investigates bit density, compiler optimization,
processor-specific instructions, SIMD vectorization, and the
distinction between instruction latency and aggregate throughput.

Experiments have been performed using an AMD Ryzen 5 7600X3D
with baseline, native scalar, and native vectorized compilation
configurations.

Detailed experimental methodology, results, assembly analysis,
and implementation decisions are available in:

[Population Count Optimization Study](docs/optimization_studies/pop_count_algo.md)

## Build and Test

The move-generation core supports legal chess moves, but the project
does not yet choose moves autonomously or expose a complete UCI session.

Requirements: C++20 and CMake 3.21 or newer.

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```
### Perft validation

The reference suite tests the starting position, Kiwipete, positions 3–6,
the mirrored position 4, checkmate, and stalemate. Debug uses shallower
depths on the larger positions; Release checks depth 4 for every case.
Each run also verifies that the original position is restored.

The reference implementation passed all 11,168,869 depth-four leaf nodes
across these cases in Linux Release. Cross-platform verification of the
new perft suite is pending.

### Magic Number Generation

The project includes a standalone development executable for
discovering valid rook and bishop magic bitboard multipliers.

```sh
cmake --preset release
cmake --build --preset release --target generate_magics
```

The generator uses deterministic randomized search and exhaustive
collision validation to produce 128 reusable magic constants.

Generated constants are formatted as C++ hexadecimal arrays for
integration into the engine.

Magic number searching is performed independently of normal engine
execution.

## Repository layout

| Path | Purpose |
| --- | --- |
| `include/engine/` | Public headers and shared definitions |
| `src/` | Native entry point and module sources for the static library |
| `tests/` | Unit, differential, move generation, restoration, and perft tests |
| `benchmarks/` | Benchmark runner and workload files |
| `frontend/` | Reserved for the browser client |
| `training/` | Reserved for NNUE training code |
| `scripts/` | Reserved for development automation |
| `docs/` | Design and development milestones |
| `.github/workflows/` | Continuous integration |
| `tools/` | Offline development utilities and magic number generation |
