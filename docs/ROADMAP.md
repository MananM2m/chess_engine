# Development roadmap

The project has completed its foundational types, bitboard operations,
population-count research, and physical board representation.

Development is currently focused on completing board visualization
and position management.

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
| Full position legality validation | Complete |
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
| Pawn attack generation | Next |
| Knight attack generation | Planned |
| King attack generation | Planned |
| Sliding piece attack generation | Planned |
| Compile-time attack lookup tables | Planned |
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
