# Development roadmap

Phase 1 is complete locally. Phases 2 through 16 are planned.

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
