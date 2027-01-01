# Development roadmap

The foundational chess core now supports attack detection, pseudo-legal
and legal move generation, and reversible move execution. The next
milestone is search and evaluation, following integration and verification
of the perft regression suite.

## Foundation and Board Implementation Progress

| Milestone | Status |
|---|---|
| **Project Infrastructure** | |
| Repository initialization and build structure | Complete |
| CMake build configuration | Complete |
| Debug and Release build presets | Complete |
| Unit testing infrastructure | Complete |
| Benchmarking infrastructure | Complete |
| Build and CI maintenance | In progress |
| **Core Types and Constants** | |
| Fundamental types and enumerations | Complete |
| Piece and color representations | Complete |
| Square and direction representations | Complete |
| Square coordinate conversion | Complete |
| Board constants and masks | Complete |
| Compile-time mask generation | Complete |
| **Bitboard Operations** | |
| Individual bit manipulation | Complete |
| Bitboard predicates | Complete |
| Directional shifts | Complete |
| Generic directional shifting | Complete |
| Directional fills | Complete |
| Least significant bit isolation | Complete |
| Least and most significant bit scanning | Complete |
| Bit extraction and removal | Complete |
| Efficient set-bit iteration | Complete |
| Bitboard visualization | Complete |
| Exhaustive and randomized bitboard testing | Complete |
| **Population Count Research** | |
| Naive population-count algorithm | Complete |
| Brian Kernighan population-count algorithm | Complete |
| SWAR population-count algorithm | Complete |
| Standard library population-count integration | Complete |
| Population-count differential testing | Complete |
| Population-count performance benchmarking | Complete |
| Compiler optimization analysis | Complete |
| Assembly and instruction analysis | Complete |
| SIMD and vectorization analysis | Complete |
| **Board Representation** | |
| Twelve-bitboard board representation | Complete |
| Piece queries and accessors | Complete |
| Color and piece-type occupancy queries | Complete |
| Combined occupancy queries | Complete |
| Square occupancy queries | Complete |
| Piece counting and king lookup | Complete |
| Piece placement and removal | Complete |
| Physical piece movement | Complete |
| Structural board consistency validation | Complete |
| Board copying and state independence | Complete |
| Exhaustive board testing | Complete |
| Randomized board differential testing | Complete |
| Chessboard visualization | Complete |
| **Position Representation** | |
| Position class and board ownership | Complete |
| Side-to-move management | Complete |
| Halfmove and fullmove clocks | Complete |
| Castling rights representation | Complete |
| Castling rights manipulation | Complete |
| En passant state representation | Complete |
| En passant state manipulation | Complete |
| Structural position consistency checking | Complete |
| Starting position initialization | Complete |
| Starting position factory | Complete |
| Position copying and state independence | Complete |
| **FEN Support** | |
| FEN parsing | Complete |
| FEN serialization | Complete |
| Transactional FEN parsing | Complete |
| FEN round-trip testing | Complete |
| Malformed FEN input testing | Complete |
| **Chess Position Validation** | |
| King count validation | Complete |
| Pawn placement validation | Complete |
| Piece count validation | Complete |
| Promotion budget validation | Complete |
| King separation validation | Complete |
| Castling rights consistency validation | Complete |
| En passant state consistency validation | Complete |
| Exhaustive position validity testing | Complete |
| King-safety position validation | Planned |
| **Move Representation** | |
| Compact 16-bit move representation | Complete |
| Source and destination square encoding | Complete |
| Move flag encoding | Complete |
| Promotion piece encoding | Complete |
| Move classification | Complete |
| Move equality comparison | Complete |
| Move encoding validation | Complete |
| Exhaustive move encoding tests | Complete |
| **Non-Sliding Attack Generation** | |
| Pawn attack generation | Complete |
| Bulk pawn attack generation | Complete |
| Single-square pawn attack generation | Complete |
| Reverse pawn attack relationships | Complete |
| Composed knight attack algorithm | Complete |
| Direct knight attack algorithm | Complete |
| Bulk knight attack generation | Complete |
| Single-square knight attack generation | Complete |
| Direct king attack algorithm | Complete |
| Grouped king attack algorithm | Complete |
| Bulk king attack generation | Complete |
| Single-square king attack generation | Complete |
| Compile-time pawn attack tables | Complete |
| Compile-time knight attack tables | Complete |
| Compile-time king attack tables | Complete |
| Non-sliding attack differential testing | Complete |
| Non-sliding attack performance benchmarking | Planned |
| **Sliding Attack Generation — On-the-Fly** | |
| Directional ray traversal | Complete |
| Occupancy-dependent blocker detection | Complete |
| On-the-fly rook attack generation | Complete |
| On-the-fly bishop attack generation | Complete |
| On-the-fly queen attack generation | Complete |
| **Sliding Attack Generation — Ray Lookup** | |
| Direction-to-index mapping | Complete |
| Positive and negative direction classification | Complete |
| Compile-time directional ray generation | Complete |
| Precomputed directional ray tables | Complete |
| Nearest-blocker detection using bit scans | Complete |
| Directional ray lookup attacks | Complete |
| Rook ray lookup attacks | Complete |
| Bishop ray lookup attacks | Complete |
| **Sliding Attack Generation — Occupancy Lookup** | |
| Relevant directional ray generation | Complete |
| Terminal ray square exclusion | Complete |
| Rook relevant occupancy mask generation | Complete |
| Bishop relevant occupancy mask generation | Complete |
| Compile-time rook occupancy mask tables | Complete |
| Compile-time bishop occupancy mask tables | Complete |
| Occupancy configuration counting | Complete |
| Compact occupancy index expansion | Complete |
| Relevant occupancy compression | Complete |
| Fixed-size rook attack table generation | Complete |
| Fixed-size bishop attack table generation | Complete |
| Rook occupancy-indexed attack lookup | Complete |
| Bishop occupancy-indexed attack lookup | Complete |
| **Magic Bitboards — Metadata and Hashing** | |
| Magic metadata representation | Complete |
| Magic metadata table representation | Complete |
| Magic shift calculation | Complete |
| Multiplicative occupancy hashing | Complete |
| Rook magic metadata generation | Complete |
| Bishop magic metadata generation | Complete |
| **Magic Bitboards — Number Generation** | |
| Deterministic pseudorandom number generation | Complete |
| Sparse random magic candidate generation | Complete |
| Magic search data representation | Complete |
| Reference occupancy configuration preparation | Complete |
| Reference sliding attack preparation | Complete |
| Constructive collision detection | Integrated into validator |
| Destructive collision detection | Complete |
| Exhaustive candidate validation | Complete |
| Bounded randomized magic number search | Complete |
| Search result representation | Complete |
| Candidate attempt counting | Complete |
| Magic search execution time measurement | Complete |
| Complete rook magic generation | Standalone validated |
| Complete bishop magic generation | Standalone validated |
| Hexadecimal constant formatting | Complete |
| Standalone magic generation executable | Implemented |
| Generated magic header output | Implemented |
| Generator integration with engine build | Pending verification |
| Generated magic constant integration | Complete |
| **Magic Bitboards — Attack Lookup** | |
| Rook magic-indexed attack table generation | Complete |
| Bishop magic-indexed attack table generation | Complete |
| Rook magic attack lookup | Complete |
| Bishop magic attack lookup | Complete |
| Queen magic attack generation | Complete |
| Exhaustive magic attack differential testing | Complete |
| Compact sliding attack table storage | Complete |
| Runtime piece-type attack dispatch | Complete |
| Compile-time piece-type attack dispatch | Complete |
| **Attack Generation Performance Research (deferred until playable engine)** | |
| Exhaustive sliding attack algorithm comparison | Complete |
| Randomized sliding attack differential testing | Complete |
| On-the-fly attack benchmarking | Planned |
| Ray lookup attack benchmarking | Planned |
| Occupancy lookup attack benchmarking | Planned |
| Magic lookup attack benchmarking | Planned |
| Attack table memory analysis | Initial analysis complete |
| Cache locality and memory access analysis | Planned |
| Compiler and assembly analysis | Planned |
| Hardware-assisted occupancy compression (PEXT) | Planned |
| Production attack algorithm selection | Planned |
| **Attack Detection and King Safety** | |
| Square attack detection | Complete |
| Attacking piece identification | Complete |
| Check detection | Complete |
| Double-check detection | Complete |
| Pin detection | Planned |
| Discovered attack detection | Planned |
| Check evasion masks | Planned |
| King-safety position validation | Planned |
| **Move Execution and Generation** | |
| Pseudo-legal pawn move generation | Complete |
| Pseudo-legal knight move generation | Complete |
| Pseudo-legal bishop move generation | Complete |
| Pseudo-legal rook move generation | Complete |
| Pseudo-legal queen move generation | Complete |
| Pseudo-legal king move generation | Complete |
| Castling move generation | Complete |
| En passant move generation | Complete |
| Promotion move generation | Complete |
| Compact move-list representation | Complete |
| Move execution | Complete |
| Move reversal and undo state | Complete |
| Automatic castling rights transitions | Complete |
| Automatic en passant state transitions | Complete |
| Automatic move clock transitions | Complete |
| Legal move filtering | Complete |
| Legal move generation | Complete |
| Checkmate detection | No-legal-moves and check primitives complete; game status API planned |
| Stalemate detection | No-legal-moves primitive complete; game status API planned |
| Perft implementation | Implemented; local integration verification pending |
| Published perft position validation | Reference suite passed locally on Linux; CI verification pending |
| UCI move serialization | Implementation task; local verification pending |
| Perft divide | Implementation provided; local verification pending |
| Move generation performance benchmarking | Deferred until playable engine |
| **Evaluation and Search** | |
| Material evaluation | Next |
| Piece-square evaluation | Planned |
| Negamax and alpha-beta pruning | Planned |
| UCI protocol integration | Planned |

## Current Engineering Decisions

- Use a pure bitboard representation for physical piece placement.
- Calculate occupancy on demand until profiling justifies caching.
- Use `std::popcount` for production population counting.
- Retain alternative algorithms for testing, education, and research.
- Keep Board mutation independent of chess-move legality.
- Use compile-time evaluation wherever practical.
- Combine compile-time tests with exhaustive and randomized runtime tests.
- Maintain portable default builds and optional native optimization.
- Prioritize correctness and maintainability before micro-optimization.
- Separate physical piece placement from historical game state.
- Encode castling rights as a four-bit mask within an eight-bit enumeration.
- Represent en passant targets using the existing Square enumeration.
- Retain double-pawn-push targets independently of immediate capture availability.
- Distinguish structural consistency from full chess position legality.
- Keep position construction independent of legal move execution.
- Validate small game-state domains exhaustively at compile time.
- Separate structural consistency, chess-specific position
  validity, and individual move legality.
- Preserve independent FEN parsing and position construction.
- Validate promoted piece distributions using a minimum
  promotion budget rather than fixed original piece limits.
- Use bitboard shifting to detect adjacent kings.
- Validate historical game-state flags against current
  piece placement.
- Use short-circuit evaluation for position validation.
- Verify bitboard-based validation against independent
  coordinate-based reference implementations.
- Keep position structural validation independent of move-specific
  king safety. Full historical reachability is not required for FEN parsing.
- Separate attack generation from individual move legality.
- Use parallel bitboard operations for bulk non-sliding
  piece attacks.
- Use compile-time lookup tables for single-square attacks.
- Generate immutable attack tables through consteval functions.
- Preserve alternative attack algorithms for differential
  testing and performance research.
- Centralize king attack logic within the attack module.
- Maintain occupancy-independent non-sliding attack interfaces.
- Evaluate arithmetic computation versus memory lookup costs
  through future representative benchmarks.
- Preserve computed attack algorithms as references for
  future hardware acceleration.
- Preserve on-the-fly sliding attack algorithms as reference implementations.
- Include the first blocker in sliding attack bitboards.
- Separate occupancy-dependent attacks from individual move legality.
- Precompute unobstructed directional rays.
- Use bit scanning to identify nearest ray blockers.
- Exclude terminal ray squares from relevant occupancy masks.
- Enumerate relevant occupancy configurations using compact indices.
- Retain inverse occupancy expansion and compression operations.
- Initially use fixed-size sliding attack tables for implementation simplicity.
- Permit startup initialization of large attack tables when compiler
  constant evaluation limits are exceeded.
- Use unsigned multiplicative hashing for magic bitboard indexing.
- Permit constructive hash collisions while rejecting destructive collisions.
- Separate magic number discovery from the engine runtime.
- Use deterministic random seeds for reproducible magic number searches.
- Precompute invariant search data before evaluating candidate multipliers.
- Validate magic numbers exhaustively across relevant occupancy configurations.
- Preserve compact and fixed-size attack storage as separate reference
  implementations; defer advanced search optimizations.
- Benchmark all sliding attack implementations before selecting
  production algorithms.
- Integrate generated magic multipliers into immutable
  compile-time metadata tables.
- Maintain separate occupancy-indexed and magic-indexed
  attack tables for comparative benchmarking.
- Initialize large sliding attack tables directly in static storage.
- Avoid large temporary stack allocations during table generation.
- Use read-only references to expose initialized attack tables.
- Ensure attack table generation and retrieval use identical
  indexing functions.
- Validate magic table contents independently of runtime lookups.
- Exhaustively verify all relevant sliding occupancy configurations.
- Preserve runtime correctness checks in Release configurations.
- Defer production sliding attack implementation selection until
  comparative benchmarking is complete.
- Use fixed-capacity move lists to avoid heap allocation in the search path.
- Generate attacks in reverse from the queried square and group queens
  with orthogonal and diagonal sliders.
- Generate pseudo-legal candidates before enforcing king safety.
- Save irreversible state in UndoState and restore it after every trial move.
- Check castling start, transit, and destination squares for enemy attacks.
- Use make/check/unmake rather than specialized pin or check-evasion masks.
- Validate legal move sequences with published perft counts before search.
- Count depth-zero perft as one leaf and use 64-bit node totals.
- Keep draw adjudication outside perft.


| Phase | Milestone | Verification |
| ---: | --- | --- |
| 1 | Project initialization | Build all four targets and run smoke tests in Debug and Release. |
| 2 | Board representation and FEN parsing | Round-trip reference positions and reject malformed input. |
| 3 | Pseudo-legal move generation | Compare candidate moves against hand-checked positions. |
| 4 | Legal move generation and chess rules | Test pins, checks, castling, promotion and en passant; draw adjudication remains planned. |
| 5 | Perft validation | Match published node counts at multiple depths and check state restoration. |
| 6 | Material and positional evaluation | Check material differences and score symmetry. |
| 7 | Negamax and alpha-beta pruning | Compare shallow results with exhaustive search. |
| 8 | Move ordering and quiescence search | Check tactical positions and record node counts. |
| 9 | Zobrist hashing and transposition tables | Compare incremental keys with recomputed keys and verify cached bounds. |
| 10 | Iterative deepening and time management | Test time limits and interrupted searches. |
| 11 | Advanced search optimizations | Measure each change against a fixed baseline and rerun tactical tests. |
| 12 | UCI integration | Exercise handshake, position setup, search and stop in a GUI. |
| 13 | Multithreading and performance optimization | Check for data races and measure scaling by thread count. |
| 14 | WebAssembly and graphical interface | Compare browser and native move lists and play a game in the UI. |
| 15 | NNUE evaluation and automated tuning | Validate inference against the training implementation and compare evaluators. |
| 16 | Engine tournaments and Elo benchmarking | Record opponents, hardware, time controls, game counts and uncertainty. |
