# Development roadmap

The project has completed its foundational types, bitboard operations,
population-count research, and physical board representation.

Development is currently focused on occupancy-dependent
sliding piece attack generation.

The foundational board representation, position management,
move encoding, non-sliding attack generation, and compile-time
attack lookup tables have been implemented.

## Foundation and Board Implementation Progress

| Milestone | Status |
|---|---|
| Repository initialization and build structure | Complete |
| Fundamental types and enumerations | Complete |
| Board constants and masks | Complete |
| Bitboard manipulation | Complete |
| Directional shifts and fills | Complete |
| Bit scanning and iteration | Complete |
| Population-count algorithms | Complete |
| Population-count benchmarking | Complete |
| Compiler and assembly analysis | Complete |
| Board representation | Complete |
| Board queries and accessors | Complete |
| Board mutation | Complete |
| Structural consistency checking | Complete |
| Exhaustive board testing | Complete |
| Build and CI maintenance | In progress |
| Board visualization | Complete |
| Position representation | Complete |
| Side-to-move management | Complete |
| Halfmove and fullmove clocks | Complete |
| Castling rights representation and manipulation | Complete |
| En passant state representation and manipulation | Complete |
| Structural position consistency checking | Complete |
| Starting position initialization | Complete |
| Starting position factory | Complete |
| Square coordinate conversion | Complete |
| FEN parsing | Complete |
| FEN serialization | Complete |
| FEN round-trip and malformed input testing | Complete |
| Move representation | Complete |
| Move flag encoding | Complete |
| Exhaustive move encoding tests | Complete |
| Chess-specific position validation | Complete |
| King count validation | Complete |
| Pawn placement validation | Complete |
| Piece count validation | Complete |
| Promotion budget validation | Complete |
| King separation validation | Complete |
| Castling rights consistency validation | Complete |
| En passant state consistency validation | Complete |
| Exhaustive position validity testing | Complete |
| Pawn attack generation | Complete |
| Bulk pawn attack generation | Complete |
| Reverse pawn attack relationships | Complete |
| Knight attack generation | Complete |
| Composed knight attack algorithm | Complete |
| Direct knight attack algorithm | Complete |
| King attack generation | Complete |
| Direct king attack algorithm | Complete |
| Grouped king attack algorithm | Complete |
| Compile-time attack lookup tables | Complete |
| Non-sliding attack differential testing | Complete |
| Non-sliding attack performance benchmarking | Planned |
| Sliding piece attack generation | Next |
| Directional ray generation | Planned |
| Occupancy-dependent blocker detection | Planned |
| Rook attack generation | Planned |
| Bishop attack generation | Planned |
| Queen attack generation | Planned |
| Magic bitboards | Planned |
| Sliding attack lookup tables | Planned |
| Square attack detection | Planned |
| Check detection | Planned |
| King-safety position validation | Planned |
| Move representation | Planned |
| Automatic game-state transitions | Planned |
| Pseudo-legal move generation | Planned |
| Legal move generation | Planned |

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
- Defer king-safety validation until attack generation
  is available.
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


| Phase | Milestone | Verification |
| ---: | --- | --- |
| 1 | Project initialization | Build all four targets and run smoke tests in Debug and Release. |
| 2 | Board representation and FEN parsing | Round-trip reference positions and reject malformed input. |
| 3 | Pseudo-legal move generation | Compare candidate moves against hand-checked positions. |
| 4 | Legal move generation and chess rules | Test pins, checks, castling, promotion, en passant and draw conditions. |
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
