# Architecture

## Current Build

CMake builds the static library `chess_core` and links it into four
independent executables:

| Target | Responsibility |
|---|---|
| `chess_engine` | Native engine entry point |
| `chess_tests` | Compile-time and runtime correctness testing |
| `chess_benchmarks` | Isolated performance measurements |
| `generate_magics` | Offline generation and exhaustive validation of magic bitboard multipliers |

```mermaid
flowchart TD
    Core[chess_core] --> Engine[chess_engine]
    Core --> Tests[chess_tests]
    Core --> Benchmarks[chess_benchmarks]
```

The core library remains independent of the application entry point,
test runner, and benchmark runner.

Implemented components include fundamental types, bitboards, board and
position representation, move encoding, attack generation, attack
detection, legal move generation, and reversible move execution. Perft
provides integration validation before the evaluation and search phases.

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

Position supports reversible game-state transitions, automatic castling
rights updates, en passant target expiration, and move clock updates.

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

King safety is enforced during legal move generation. Position validity
remains a separate structural check and does not prove historical
reachability or validate each candidate move.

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

### Sliding Piece Attack Generation

The attack module supports occupancy-dependent attack generation
for rooks, bishops, and queens.

Multiple sliding attack implementations are maintained:

- On-the-fly directional traversal.
- Precomputed directional ray lookup.
- Occupancy-indexed attack table lookup.
- Multiplicative magic hashing infrastructure.

The on-the-fly implementations provide reference behavior for
differential testing and optimized table generation.

Attack generation remains independent of board mutation,
individual move legality, and king-safety enforcement.

### Relevant Occupancy Representation

Sliding attacks depend only on occupied squares located along
the corresponding directional rays.

Terminal ray squares are excluded from relevant occupancy masks
because their occupancy cannot change the resulting attacks.

For each square, relevant occupancy configurations are mapped
to compact indices through bitboard expansion and compression.

This reduces the sliding attack precomputation problem from
2^64 possible full-board occupancies to at most 4096 relevant
rook configurations and 512 relevant bishop configurations
per square.

### Sliding Attack Table Architecture

Occupancy-indexed attack tables store precalculated sliding attack
bitboards using the source square and compressed occupancy index.

The fixed-size implementation allocates:

| Table | Storage |
|---|---:|
| Non-sliding attack tables | 2 KiB |
| Directional ray table | 4 KiB |
| Relevant occupancy masks | 1 KiB |
| Rook occupancy attack table | 2048 KiB |
| Bishop occupancy attack table | 256 KiB |

The fixed-size sliding tables require 2304 KiB.

Variable-sized storage could reduce the sliding attack allocation
to 841 KiB before metadata and alignment.

Compact storage will be considered after correctness verification
and performance benchmarking.

Small tables are generated at compile time wherever practical.

Large sliding attack tables may instead be initialized at startup
to avoid excessive compiler constant evaluation complexity.

### Magic Bitboard Architecture

Magic bitboards replace iterative occupancy compression with
multiplicative hashing.

Each square has associated metadata containing:

- Relevant occupancy mask.
- Magic multiplier.
- Right shift.

The hash result identifies the attack table entry corresponding
to the supplied occupancy.

Constructive collisions are permitted when multiple occupancies
produce identical attack results.

Destructive collisions are prohibited.

Magic-indexed attack tables must be populated using the same hash
function employed during runtime lookups.

### Offline Magic Number Generation

Magic number discovery is separated from the normal engine runtime.

The standalone `generate_magics` development executable searches
for 128 valid magic multipliers, consisting of 64 rook multipliers
and 64 bishop multipliers.

The search uses:

- Deterministically seeded pseudorandom generation.
- Sparse random multiplier candidates.
- Precomputed reference occupancy configurations.
- Precomputed reference attack bitboards.
- Exhaustive collision validation.
- Bounded search attempts.
- Early rejection of invalid candidates.
- Candidate count and elapsed-time measurements.

The executable outputs reusable C++ hexadecimal constants.

The generated constants eliminate the need to rediscover magic
numbers during ordinary engine initialization.

### Magic Attack Table Initialization

Generated magic multipliers are integrated into compile-time
per-square metadata tables.

Magic attack tables are initialized using exhaustive relevant
occupancy configurations and existing on-the-fly sliding
attack algorithms.

The resulting attack bitboards are stored according to their
multiplicative magic hash indices.

Constructive collisions allow multiple occupancy configurations
with identical attack results to share a table entry.

The initialization process verifies that conflicting attack
results do not share a magic index.

### Static Attack Table Storage

Large sliding attack tables are initialized directly in
persistent static storage.

Separate storage structures own the occupancy-indexed and
magic-indexed attack tables:

- `SlidingAttackTables`
- `SlidingMagicAttackTables`

Table generation functions populate existing objects through
references rather than returning large arrays by value.

This approach avoids excessive stack allocation and ensures
initialization does not depend on compiler copy elision.

The storage objects are exposed through read-only references
for runtime attack retrieval.

### Runtime Magic Lookup

Magic lookup combines square-specific metadata with the
current board occupancy to compute an attack table index.

The runtime lookup path consists of:

1. Masking irrelevant occupancy bits.
2. Multiplying by the square-specific magic multiplier.
3. Extracting the relevant upper product bits.
4. Retrieving the corresponding precomputed attack bitboard.

The lookup path requires no directional traversal, iterative
occupancy compression, or bit scanning.

Queen attacks combine rook and bishop magic lookup results.

### Sliding Attack Memory Footprint

Multiple sliding attack implementations coexist to support
correctness verification and comparative performance research.

| Table | Storage |
|---|---:|
| Non-sliding attack tables | 2 KiB |
| Directional ray tables | 4 KiB |
| Relevant occupancy mask tables | 1 KiB |
| Rook occupancy attack tables | 2048 KiB |
| Bishop occupancy attack tables | 256 KiB |
| Rook magic attack tables | 2048 KiB |
| Bishop magic attack tables | 256 KiB |
| Total attack bitboard storage | 4615 KiB |

Additional memory is required for magic metadata, generated
multipliers, and implementation-specific alignment.

Fixed-size sliding attack tables prioritize implementation
simplicity and independent algorithm comparison.

Future compact storage will allocate square-specific table
segments based on their relevant occupancy configuration counts.

### Sliding Attack Correctness Strategy

The attack subsystem maintains independent coordinate-based
reference implementations for differential verification.

Magic validation covers:

- Metadata consistency.
- Occupancy expansion and compression.
- Hash index bounds.
- Constructive and destructive collisions.
- Precomputed table contents.
- Runtime attack lookups.
- Irrelevant occupancy independence.
- Source square independence.
- Empty-board and full-board conditions.

Exhaustive verification covers all 107648 relevant rook and
bishop occupancy configurations.

Randomized testing compares alternative attack generation
algorithms across multiple occupancy densities.

Production algorithm selection will follow correctness
verification and performance benchmarking.

### Compact Magic Attack Storage

Each square owns a contiguous partition of a flat attack table,
sized according to its relevant occupancy mask. Compile-time
metadata stores the starting offset of each partition, and runtime
lookups add that offset to the local magic index.

| Storage | Fixed magic tables | Compact magic tables |
|---|---:|---:|
| Rook | 2048 KiB | 800 KiB |
| Bishop | 256 KiB | 41 KiB |
| Total | 2304 KiB | 841 KiB |

The compact attack payload is approximately 63.5% smaller.
Tables are initialized directly in static storage to avoid large
stack temporaries. Fixed-size and occupancy-indexed implementations
remain available for future benchmarking, so the reduction describes
the compact representation rather than total engine allocation.

Exhaustive differential tests validate every relevant configuration,
partition boundaries, and independence from irrelevant occupancy bits.
Further performance research is deferred until a playable engine exists.

### Sliding Attack Performance Engineering

The sliding attack implementations enable comparative evaluation
of several computation and memory-access strategies.

| Implementation | Primary Operations |
|---|---|
| On-the-fly traversal | Directional shifts and conditional branching |
| Ray lookup | Table access, masking, and bit scanning |
| Occupancy lookup | Iterative bit compression and table access |
| Magic lookup | Masking, multiplication, shifting, and table access |

Future experiments will investigate:

- Instruction count.
- Branch prediction.
- Cache utilization.
- Table memory requirements.
- Compiler optimization.
- Attack generation latency and throughput.
- Hardware-assisted occupancy compression using PEXT.
- Potential FPGA implementation of sliding attack generation.

Production implementation selection will follow correctness
verification and representative benchmarking.

### Unified Attack Dispatch and Attack Detection

Runtime piece dispatch and compile-time templated dispatch expose a
common attack interface without duplicating specialized attack algorithms.
Pawn attacks depend on color; sliding attacks depend on occupancy.

`Position::attackersTo` identifies attacking source squares by generating
reverse attacks from the target and intersecting them with the selected
color's piece bitboards. Pawn attack directions are reversed. Queens
participate in both orthogonal and diagonal attack sets.

Attack detection includes pinned pieces and may query empty squares.
`isSquareAttacked`, `isInCheck`, and `isInDoubleCheck` reuse the same
attacker set rather than duplicating attack logic.

### Move List and Pseudo-Legal Generation

`MoveList` stores up to MAX_MOVES moves in a fixed-size array with a
separate active count. Insertion, clearing, indexing, and iteration
require no heap allocation.

Non-pawn generators use the existing piece-specific attack functions,
exclude friendly destinations and enemy king captures, and classify
the remaining destinations as quiet moves or captures.

Pawn generation separately handles single and double pushes, diagonal
captures, four promotion choices per promotion destination, and en passant.
The current implementation iterates individual pawns for clarity.

Castling validates rights, original king and rook placement, intervening
empty squares, and enemy attacks on the king's starting, transit, and
destination squares. Attacks on the queenside b-file square or rook
alone do not prevent castling.

Individual generators append to a move list. The unified pseudo-legal
generator clears its output list before invoking them.

### Reversible Move Execution

`Position::makeMove` accepts generated pseudo-legal moves and updates
the board and game state without enforcing king safety. `UndoState`
records the captured piece and its square, previous castling rights,
en passant target, halfmove clock, and fullmove number.

Captures remove the victim before relocating the moving piece. En passant
records a capture square different from the destination. Promotions
replace the pawn; castling relocates the rook as well as the king.

Castling rights are removed when the king or an original rook moves,
or when an original rook is captured. Double pushes establish en passant
targets; other moves clear them. Pawn moves and captures reset the
halfmove clock. Black moves increment the fullmove number.

`unmakeMove` restores pieces and all recorded state, including the
original side to move. It handles all move flags and permits the same
position object to be reused during recursive search.

### Legal Move Generation

```mermaid
flowchart TD
    A[Generate pseudo-legal candidates] --> B[Save moving color and make candidate]
    B --> C{Moving king is attacked?}
    C -->|No| D[Append legal move]
    C -->|Yes| E[Reject move]
    D --> F[Unmake candidate]
    E --> F
    F --> G{More candidates?}
    G -->|Yes| B
    G -->|No| H[Return legal list]
```

This approach correctly handles pins, checks, double checks, discovered
checks, and illegal en passant discovered attacks without specialized
pin masks. Castling path safety is checked during candidate generation.
Every candidate is undone, whether legal or illegal.

### Perft Validation

Perft recursively counts legal move sequences at exactly the requested
depth, using a 64-bit node count. Depth zero returns one leaf. At depth
one, the size of the legal move list is the node count.

The regression suite checks published reference counts, mirrored
positions, checkmate, stalemate, and preservation of the original
position after traversal. Perft deliberately does not adjudicate
repetition or the fifty-move rule.

Perft divide is a diagnostic extension that reports each root move
in UCI notation with its descendant count. This isolates mismatches
to a particular branch and prepares reusable move serialization for
the future UCI adapter.

The reference perft suite passed in Linux Debug and Release using the
corrected development implementations. Cross-platform verification
of the new perft suite is pending.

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
| Core | Bitboards represent sets of squares. Board tracks piece placement. Position handles FEN, historical game state, and reversible state changes. |
| Moves | Move describes a transition. Attacks computes controlled squares. MoveList stores candidates; move generation enforces legality through make/check/unmake. |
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
