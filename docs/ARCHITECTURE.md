# Architecture

## Current Build

CMake builds the static library `chess_core` and links it into three
independent executables:

| Target | Responsibility |
|---|---|
| `chess_engine` | Native engine entry point |
| `chess_tests` | Compile-time and runtime correctness testing |
| `chess_benchmarks` | Isolated performance measurements |

```mermaid
flowchart TD
    Core[chess_core] --> Engine[chess_engine]
    Core --> Tests[chess_tests]
    Core --> Benchmarks[chess_benchmarks]
```

The core library remains independent of the application entry point,
test runner, and benchmark runner.

Implemented components currently include fundamental types, board
constants, bitboard operations, bit scanning, population counting,
and physical board representation.

Other modules remain under development.

## Implemented Core Architecture

### Fundamental Representation

The engine represents chessboard squares using an unsigned 8-bit
enumeration and maps them to a 64-bit bitboard using little-endian
rank-file indexing.

The bitboard utility layer provides the primitive operations required
by higher-level board, attack generation, and move generation modules.

### Board Representation

The Board class maintains twelve private piece bitboards.

```mermaid
flowchart TD
    Board[Board] --> Storage[12 Piece Bitboards]
    Storage --> White[6 White Piece Bitboards]
    Storage --> Black[6 Black Piece Bitboards]
    White --> Occupancy[Computed Occupancy]
    Black --> Occupancy
    Occupancy --> Empty[Empty Squares]
```

Occupancy is currently computed on demand rather than maintained as
redundant cached state.

This design minimizes synchronization requirements and simplifies
correctness verification during initial development.

A mailbox representation and cached occupancy may be introduced later
if profiling demonstrates a measurable benefit.

### Separation of Board and Position

The Board class is responsible exclusively for physical piece
placement and structural board consistency.

The Position class extends Board through composition and stores
the additional game state required for chess move generation
and position management.

```mermaid
graph TD
    Position --> Board
    Position --> SideToMove[Side to Move]
    Position --> Castling[Castling Rights]
    Position --> EnPassant[En Passant Target]
    Position --> Halfmove[Halfmove Clock]
    Position --> Fullmove[Fullmove Number]
    Board --> Bitboards[12 Piece Bitboards]
```

The separation prevents historical game-state restrictions from
being embedded inside low-level board mutation operations.

Castling rights are represented using a four-bit mask stored
within an eight-bit enumeration. This permits compact storage
and efficient bitwise state manipulation.

En passant state is represented as a Square containing either
a valid target square or NO_SQUARE.

These representations avoid the need to store complete move history
solely for determining castling eligibility and en passant targets.

Position currently supports independent state construction,
structural validation, copying, and resetting.

Legal state transitions, automatic castling rights updates,
en passant target expiration, and reversible move execution
will be implemented in subsequent development phases.

This architecture also provides the internal representation
required to support all six fields of FEN notation.

### Validation Strategy

Validation is divided into four layers:

| Layer | Responsibility |
|---|---|
| Board consistency | Structural integrity of piece bitboards and storage operations. |
| Position consistency | Structural integrity of stored game-state components. |
| Position validity | Chess-specific constraints on piece placement, piece counts, king separation, castling rights, and en passant state. |
| Move legality | Legal movement, king safety, and rule-compliant game-state transitions. |

The Position class exposes independent isConsistent()
and isValid() functions.

Structural validation remains independent of chess-specific
position validation, permitting intermediate and deliberately
invalid position construction for testing.

Position validity combines zero-allocation bitboard operations,
piece-count constraints, promotion-budget calculations, and
game-state consistency checks.

Validation employs short-circuit evaluation to terminate
immediately when a constraint fails.

King-safety validation will be integrated after the
implementation of attack generation.

Complete historical reachability analysis is outside the
scope of the current validation system.

Board-level mutation methods continue to use assertions
to enforce internal preconditions during development.

External inputs such as FEN strings are explicitly validated
before invoking assertion-protected mutation operations.

### Position Input and Serialization

FEN parsing and serialization provide a textual interface
to the internal Position representation.

External input is explicitly validated before invoking
assertion-protected board and position mutation functions.

Parsing follows a transactional construction model:
a temporary Position is constructed and validated before
being assigned to the destination object.

Invalid input therefore does not partially modify an
existing position.

String processing is kept outside performance-critical
move generation and search operations.

### Compact Move Representation

Chess moves are represented using packed 16-bit integers.

The encoding stores source and destination squares in
six-bit fields and a four-bit move classification.

This representation reduces memory requirements for
move lists, search stacks, and future transposition tables.

Move representation is independent of Position and Board.

Movement rules and legality checks remain responsibilities
of move generation and position management.

### Non-Sliding Piece Attack Generation

The attack module provides occupancy-independent attack
generation for pawns, knights, and kings.

Attack generation operates independently of the Board and
Position classes and consumes fundamental bitboard types,
square identifiers, and directional shift operations.

Single-square and bulk attack interfaces serve different
computational requirements.

| Interface | Implementation |
|---|---|
| Single-square attacks | Compile-time precomputed lookup tables |
| Bulk attacks | Parallel bitboard operations |
| Table generation | Existing constexpr computation algorithms |
| Reference testing | Independent coordinate-based algorithms |

The non-sliding attack tables contain 256 precomputed
64-bit bitboards, requiring a combined 2 KiB of storage.

Table generation is performed through consteval functions.
The resulting tables are immutable inline constexpr objects.

Alternative attack algorithms are maintained for correctness
verification and future performance benchmarking.

Position validation consumes the king attack interface
rather than independently implementing directional attack
generation.

The attack module will subsequently provide occupancy-dependent
sliding piece attacks and square attack detection.

## Performance Engineering Strategy

The engine prioritizes correctness, modularity, and maintainability
before introducing architecture-specific optimizations.

Population-count algorithms have been evaluated through controlled
microbenchmarks, compiler configuration comparisons, and assembly
inspection.

Production population counting uses `std::popcount()`.

Processor-specific compiler optimizations remain optional to preserve
the portability of default builds.

Future optimization decisions will be based on profiling,
representative engine workloads, perft performance, and search
throughput rather than isolated instruction counts alone.

Non-sliding attack generation provides a foundation for
evaluating computation-versus-memory-access trade-offs.

Direct shifts, grouped bitboard operations, and precomputed
lookup tables will be compared using representative workloads,
multiple compiler configurations, and assembly inspection.

These implementations will also provide reference behavior
for future FPGA-based attack generation experiments.

## Planned responsibilities

| Module | Responsibility |
| --- | --- |
| Shared headers | Keep common value types in `types.hpp` and fixed definitions in `constants.hpp`. |
| Core | Bitboards represent sets of squares. Board tracks piece placement. Position adds the side to move, castling rights, en passant state and clocks. Position will handle FEN and reversible state changes. |
| Moves | Move describes a transition. Attacks computes controlled squares. Move generation builds candidates and enforces legality. |
| Search | Negamax explores legal continuations with alpha-beta bounds. Move ordering prioritizes candidates. Quiescence extends tactical lines. The transposition table caches search results by position key. |
| Evaluation | Combine material and piece-square tables into a score for search. Keep scoring independent of tree traversal so NNUE can later use the same score convention. |
| Utilities | Zobrist keys identify positions for caching. A monotonic timer supports search budgets and benchmarks. |
| Protocol | Translate UCI commands into position and search requests, then format progress and best moves. Keep stream handling outside the search loop. |

## Planned data flow

1. A native UCI client or browser adapter supplies a starting position and moves.
2. The adapter validates input through the core and passes the resulting position and limits to search.
3. Search generates legal moves, applies each move and restores the previous state after exploring it. Evaluation scores leaf positions. Search owns its cache and timing decisions.
4. The adapter translates search results for the client.

The core should remain usable without a protocol session. Perft tests will drive
move generation directly, bypassing search and evaluation. The browser build will
expose a small WebAssembly boundary to TypeScript. Training tools and datasets
will stay outside the runtime library.
