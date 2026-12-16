# Architecture

## Current build

CMake builds the static library `chess_core` and links it into `chess_engine`,
`chess_tests` and `chess_benchmarks`. The library contains empty translation
units paired with public headers under `include/engine/`. Each pair shares the
`chess` namespace. The global entry points belong to their respective executables.
The following design describes future work.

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

## File map for the rules engine

Dependencies point one way. A file may include files earlier in this chain, never later ones:

`types` → `bitboard` → `attacks` → `board` → `position` → `move` → `movegen` → `main`

| File | Contents |
| --- | --- |
| `include/engine/types.hpp` | `Color`, `PieceType`, `Piece`, `Square`. No logic. |
| `include/engine/constants.hpp` | File and rank masks, starting-position bitboards. |
| `core/bitboard` | `Bitboard` type and bit helpers (`setBit`, `testBit`, `popCount`, `lsb`, print). |
| `core/attacks` | Knight, king, pawn and slider attack sets. |
| `core/board` | Twelve piece bitboards, occupancy bitboards, placing and removing pieces. |
| `core/position` | `Board` plus side to move, castling rights, en passant square, clocks. FEN parsing. |
| `core/move` | `Move` (from, to, promotion, flags) and conversion to and from text such as `e2e4`. |
| `core/movegen` | Pseudo-legal generation, legality filter, perft. |
| `src/main.cpp` | Terminal game: print board, read move, apply it. |
| `tests/test_*.cpp` | One test file per module. |
