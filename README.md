# Chess Engine

A C++20 project for a portable chess engine that will run as a native UCI program
and eventually power an interactive browser interface.

**Version 0.1.0** establishes the build and module structure. The executable prints
`Chess Engine 0.1.0` and exits. Chess rules, search, evaluation, UCI and the web
interface are planned. There are no performance or playing-strength results yet.

## Objectives and design

- Validate legal moves against known perft counts before building search.
- Keep chess logic independent of terminal input and browser APIs.
- Measure changes with reproducible benchmarks and matches.

The planned core uses 64-bit bitboards. Negamax with alpha-beta pruning will call
a handcrafted evaluator, with a custom NNUE evaluator planned later. A UCI adapter
will serve native clients. A TypeScript interface will use a WebAssembly build of
the same core.

See the [architecture](docs/ARCHITECTURE.md) and [roadmap](docs/ROADMAP.md).

## Build and test

Use CMake 3.21 or newer, a C++20 compiler (MSVC, GCC or Clang) and a compatible
build tool. CMake selects the default generator. No third-party C++ libraries
are required. Run these commands from the repository root.

```sh
cmake --preset debug
cmake --build --preset debug --parallel
ctest --preset debug

cmake --preset release
cmake --build --preset release --parallel
ctest --preset release
```

CTest runs a header and integer-width smoke check and verifies the startup banner.
GitHub Actions is configured to run both presets on Windows, Linux and macOS.

## Run and benchmark

For a single-configuration generator such as Ninja, run the Release executables
from the repository root.

```sh
./build/release/chess_engine
./build/release/benchmarks/chess_benchmarks
```

On Windows append `.exe`. With a multi-configuration generator such as Visual
Studio, add the configuration directory immediately before the executable name.

```powershell
.\build\release\Release\chess_engine.exe
.\build\release\benchmarks\Release\chess_benchmarks.exe
```

The benchmark runner currently reports that no benchmarks are implemented.
Future workloads will measure perft and search separately.

## Repository layout

| Path | Purpose |
| --- | --- |
| `include/engine/` | Public headers and shared definitions |
| `src/` | Native entry point and module sources for the static library |
| `tests/` | Smoke checks and future correctness tests |
| `benchmarks/` | Benchmark runner and workload files |
| `frontend/` | Reserved for the browser client |
| `training/` | Reserved for NNUE training code |
| `scripts/` | Reserved for development automation |
| `docs/` | Design and development milestones |
| `.github/workflows/` | Continuous integration |
