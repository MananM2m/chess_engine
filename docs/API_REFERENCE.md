
# Chess Engine API Reference

## Overview

This document provides a reference for all the implemented types, enumerations,
constants, and functions.

Everything is under namespace "chess"

---

## Table of Contents

- Core Types
- Enumerations
- Core Type Utilities
- Engine Constants
- Board Masks
- Mask Generation
- Bitboard Manipulation
- Population Counting
- Bitboard Visualization
- Directional Shifting
- Directional Fill Operations
- Bit Scanning and Iteration
- Board Representation and Operations
- Position Representation
- Move Representation
- Attack Generation
- Sliding Piece Attack Generation
- Implementation Conventions

---

# 1. Core Types

Source: `include/engine/types.hpp`

## Type Aliases

| Type | Underlying Type | Description |
|---|---|---|
| `Bitboard` | `std::uint64_t` | A 64-bit unsigned integer representing a set of chessboard squares. |

Each bit in a bitboard corresponds to exactly one square on the chessboard.

A set bit indicates that a square belongs to the represented set.

---

# 2. Enumerations

## 2.1 Color

Underlying type: `std::uint8_t`

| Enumerator | Value | Description |
|---|---:|---|
| `WHITE` | 0 | White |
| `BLACK` | 1 | Black |

The encoding allows the opposite color to be calculated using XOR with 1.

## 2.2 PieceType

Underlying type: `std::uint8_t`

Represents a piece category

| Enumerator | Value |
|---|---:|
| `PAWN` | 0 |
| `KNIGHT` | 1 |
| `BISHOP` | 2 |
| `ROOK` | 3 |
| `QUEEN` | 4 |
| `KING` | 5 |
| `NO_PIECE_TYPE` | 6 |


## 2.3 Square

Underlying type: `std::uint8_t`

Represents the 64 squares of a chessboard and one invalid-square sentinel.

The engine uses little-endian rank-file mapping.

| Rank | A | B | C | D | E | F | G | H |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 8 | 56 | 57 | 58 | 59 | 60 | 61 | 62 | 63 |
| 7 | 48 | 49 | 50 | 51 | 52 | 53 | 54 | 55 |
| 6 | 40 | 41 | 42 | 43 | 44 | 45 | 46 | 47 |
| 5 | 32 | 33 | 34 | 35 | 36 | 37 | 38 | 39 |
| 4 | 24 | 25 | 26 | 27 | 28 | 29 | 30 | 31 |
| 3 | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 |
| 2 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
| 1 | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |

- `A1 = 0`
- `H8 = 63`
- `NO_SQUARE = 64`

Square indices are calculated using:

    square = rank * 8 + file

Both rank and file indices are zero-based.

## 2.4 Piece

Underlying type: `std::uint8_t`

Represents a piece with both its color and piece type encoded.

| White Piece | Value | Black Piece | Value |
|---|---:|---|---:|
| `W_PAWN` | 0 | `B_PAWN` | 6 |
| `W_KNIGHT` | 1 | `B_KNIGHT` | 7 |
| `W_BISHOP` | 2 | `B_BISHOP` | 8 |
| `W_ROOK` | 3 | `B_ROOK` | 9 |
| `W_QUEEN` | 4 | `B_QUEEN` | 10 |
| `W_KING` | 5 | `B_KING` | 11 |

`NO_PIECE = 12` represents the absence of a piece.

The encoding follows:

    piece = color * 6 + pieceType

Piece color and type can therefore be extracted mathematically without
requiring lookup tables or switch statements.

## 2.5 Direction

Source: `include/engine/constants.hpp`

Underlying type: `std::int8_t`

Represents directional offsets between adjacent chessboard squares.

| Enumerator | Value | Direction |
|---|---:|---|
| `N` | 8 | North |
| `S` | -8 | South |
| `E` | 1 | East |
| `W` | -1 | West |
| `NE` | 9 | Northeast |
| `NW` | 7 | Northwest |
| `SE` | -7 | Southeast |
| `SW` | -9 | Southwest |

Direction offsets alone do not guarantee valid movement. Board boundaries
must be considered when applying them to square indices or bitboards.

## 2.6 CastlingRights

Source: `include/engine/types.hpp`

Underlying type: `std::uint8_t`

Represents historical castling eligibility using a four-bit bitmask.
Each individual castling right occupies one independent bit.

| Enumerator | Decimal | Binary |
|---|---:|---|
| `NO_CASTLING` | 0 | `0000` |
| `WHITE_KINGSIDE_CASTLING` | 1 | `0001` |
| `WHITE_QUEENSIDE_CASTLING` | 2 | `0010` |
| `BLACK_KINGSIDE_CASTLING` | 4 | `0100` |
| `BLACK_QUEENSIDE_CASTLING` | 8 | `1000` |
| `WHITE_CASTLING` | 3 | `0011` |
| `BLACK_CASTLING` | 12 | `1100` |
| `ALL_CASTLING` | 15 | `1111` |

The four independent flags permit 16 possible combinations
of castling rights.

Individual rights can be combined, queried, added, and removed
using bitwise operations.

| Operation | Expression |
|---|---|
| Combine rights | `a \| b` |
| Add rights | `a \| mask` |
| Remove rights | `a & ~mask` |
| Check all requested rights | `(a & mask) == mask` |
| Check any requested rights | `(a & mask) != 0` |

Castling rights represent historical eligibility rather than
immediate move legality. Additional conditions such as occupancy,
check, and attacked squares must be evaluated during move generation.

---

# 3. Core Type Utilities

Source: `include/engine/types.hpp`

All functions in this section support compile-time evaluation.

## 3.1 Square Utilities

| Function | Return Type | Description |
|---|---|---|
| `rankOf(Square square)` | `int` | Returns the zero-based rank index of a valid square. |
| `fileOf(Square square)` | `int` | Returns the zero-based file index of a valid square. |
| `makeSquare(int rank, int file)` | `Square` | Constructs a square from zero-based rank and file indices. |
| `isValidSquare(Square square)` | `bool` | Determines whether a square represents a valid chessboard location. |
| `squareToString(Square square)` | `std::string` | Converts a square into algebraic coordinates or returns "-" for NO_SQUARE. |
| `stringToSquare(std::string_view coordinates)` | `Square` | Parses lowercase algebraic coordinates and returns NO_SQUARE for invalid input or "-". |

### Input Contracts

- `rankOf()` and `fileOf()` require a valid square.
- Invalid coordinates passed to `makeSquare()` return `NO_SQUARE`.
- `isValidSquare()` returns false for `NO_SQUARE` and out-of-range values.

### Implementation Details

- Rank extraction uses a right shift by three bits.
- File extraction uses a bitwise AND with the value 7.
- Square construction combines shifted rank bits with file bits.

### Examples

    rankOf(E4)       // 3
    fileOf(E4)       // 4
    makeSquare(3, 4) // E4
    makeSquare(8, 0) // NO_SQUARE

## 3.2 Color Utilities

| Function | Return Type | Description |
|---|---|---|
| `oppositeColor(Color color)` | `Color` | Returns the opposite chess color using XOR with 1. |

Requires a valid color.

## 3.3 Piece Utilities

| Function | Return Type | Description |
|---|---|---|
| `makePiece(Color color, PieceType type)` | `Piece` | Constructs a colored piece from its color and type. |
| `colorOf(Piece piece)` | `Color` | Extracts the color of a valid piece. |
| `typeOf(Piece piece)` | `PieceType` | Extracts the category of a valid piece. |
| `pieceToChar(Piece piece)` | `char` | Converts a piece identifier into its ASCII character representation. Returns `.` for `NO_PIECE`. |
| `charToPiece(char character)` | `Piece` | Converts an ASCII piece character into a piece identifier. Returns `NO_PIECE` for unrecognized characters. |

### Input Contracts

- Invalid colors or piece types passed to `makePiece()` return `NO_PIECE`.
- `colorOf()` and `typeOf()` require a valid colored piece.
- `NO_PIECE` is not a valid input to either extraction function.

### Examples

    makePiece(WHITE, KNIGHT) // W_KNIGHT
    makePiece(BLACK, QUEEN)  // B_QUEEN
    colorOf(B_ROOK)          // BLACK
    typeOf(W_BISHOP)         // BISHOP

## 3.4 Game-State Utilities

| Function | Return Type | Description |
|---|---|---|
| `isValidCastlingRights(CastlingRights rights)` | `bool` | Determines whether the supplied mask contains only supported castling flags. |
| `isValidEnPassantSquare(Square square)` | `bool` | Determines whether a square is a structurally valid en passant target or `NO_SQUARE`. |

### Castling Rights Validation

Only the lowest four bits of the castling rights mask may be set.

Valid values range from 0 through 15, inclusive.
All other representable values are rejected.

### En Passant Square Validation

Valid en passant targets consist of:

- Squares A3 through H3.
- Squares A6 through H6.
- `NO_SQUARE`, representing the absence of a target.

The validation function does not evaluate pawn placement,
side to move, capture availability, or king safety.

Both validation functions support all representable input values
of their respective fixed-width enumeration types and return
false for invalid values.

---

# 4. Engine Constants

Source: `include/engine/constants.hpp`

## 4.1 Board Dimensions

| Constant | Value | Description |
|---|---:|---|
| `NUM_FILES` | 8 | Number of files on the board. |
| `NUM_RANKS` | 8 | Number of ranks on the board. |
| `BOARD_SIZE` | 64 | Total number of squares. |
| `NUM_COLORS` | 2 | Number of chess colors. |
| `NUM_PIECE_TYPES` | 6 | Number of piece categories. |
| `NUM_PIECES` | 12 | Number of colored piece categories. |

Derived relationships:

    BOARD_SIZE = NUM_FILES * NUM_RANKS
    NUM_PIECES = NUM_PIECE_TYPES * NUM_COLORS

## 4.2 Search Configuration Constants

| Constant | Value | Description |
|---|---:|---|
| `MAX_MOVES` | 256 | Planned maximum capacity of a move list. |
| `MAX_PLY` | 128 | Planned maximum search ply limit. |
| `MATE_SCORE` | 30000 | Reserved checkmate evaluation magnitude. |
| `INFINITY_SCORE` | 32000 | Planned search score boundary. |

These constants are defined in preparation for future search and move
generation modules. Their associated functionality is not yet implemented.

---

# 5. Board Masks

Source: `include/engine/constants.hpp`

Board masks are compile-time bitboards representing predefined sets of squares.

## 5.1 Fundamental Masks

| Constant | Hexadecimal Value | Description |
|---|---|---|
| `EMPTY_BOARD` | `0x0000000000000000` | No squares. |
| `FULL_BOARD` | `0xFFFFFFFFFFFFFFFF` | All 64 squares. |

## 5.2 Rank Masks

Each rank mask contains exactly eight set bits.

| Constant | Hexadecimal Value |
|---|---|
| `RANK_1` | `0x00000000000000FF` |
| `RANK_2` | `0x000000000000FF00` |
| `RANK_3` | `0x0000000000FF0000` |
| `RANK_4` | `0x00000000FF000000` |
| `RANK_5` | `0x000000FF00000000` |
| `RANK_6` | `0x0000FF0000000000` |
| `RANK_7` | `0x00FF000000000000` |
| `RANK_8` | `0xFF00000000000000` |

## 5.3 File Masks

Each file mask contains exactly eight set bits.

| Constant | Hexadecimal Value |
|---|---|
| `FILE_A` | `0x0101010101010101` |
| `FILE_B` | `0x0202020202020202` |
| `FILE_C` | `0x0404040404040404` |
| `FILE_D` | `0x0808080808080808` |
| `FILE_E` | `0x1010101010101010` |
| `FILE_F` | `0x2020202020202020` |
| `FILE_G` | `0x4040404040404040` |
| `FILE_H` | `0x8080808080808080` |

## 5.4 Regional Masks

| Constant | Set Bits | Description |
|---|---:|---|
| `CORNERS` | 4 | A1, H1, A8, and H8. |
| `CENTER` | 4 | D4, E4, D5, and E5. |
| `EXTENDED_CENTER` | 16 | Squares within the C3-F6 region. |
| `BOARD_EDGES` | 28 | All perimeter squares. |
| `LIGHT_SQUARES` | 32 | All light-colored squares. |
| `DARK_SQUARES` | 32 | All dark-colored squares. |
| `QUEENSIDE` | 32 | Files A through D. |
| `KINGSIDE` | 32 | Files E through H. |
| `WHITE_HALF` | 32 | Ranks 1 through 4. |
| `BLACK_HALF` | 32 | Ranks 5 through 8. |

Light squares satisfy:

    (rank + file) % 2 == 1

Dark squares satisfy:

    (rank + file) % 2 == 0

Both expressions use zero-based coordinates.

---

# 6. Mask Generation

Source: `include/engine/constants.hpp`

| Function | Return Type | Description |
|---|---|---|
| `rankMask(int rank)` | `Bitboard` | Generates a mask containing all squares on the specified zero-based rank. |
| `fileMask(int file)` | `Bitboard` | Generates a mask containing all squares on the specified zero-based file. |

Both functions:

- Accept indices from 0 through 7.
- Return `EMPTY_BOARD` for invalid indices.
- Support compile-time evaluation.
- Generate masks through bitwise shifting.
- Run without loops.

### Examples

    rankMask(0) // RANK_1
    rankMask(7) // RANK_8
    fileMask(0) // FILE_A
    fileMask(7) // FILE_H
    rankMask(8) // EMPTY_BOARD

---

# 7. Bitboard Manipulation

Source: `include/engine/core/bitboard.hpp`

## 7.1 Utility Functions

| Function | Return Type | Description |
|---|---|---|
| `squareMask(Square square)` | `Bitboard` | Generates a mask containing exactly one set bit at the specified square. |
| `getBit(Bitboard board, Square square)` | `bool` | Checks whether the bit corresponding to a square is set. |
| `setBit(Bitboard& board, Square square)` | `void` | Sets the specified bit to 1. |
| `clearBit(Bitboard& board, Square square)` | `void` | Clears the specified bit to 0. |
| `toggleBit(Bitboard& board, Square square)` | `void` | Inverts the specified bit. |

All square arguments must represent valid chessboard squares.

Functions accepting a bitboard reference modify the original bitboard.

## 7.2 Bitwise Implementation

| Operation | Expression |
|---|---|
| Generate square mask | `Bitboard{1} << square` |
| Check bit | `board & squareMask(square)` |
| Set bit | `board \|= squareMask(square)` |
| Clear bit | `board &= ~squareMask(square)` |
| Toggle bit | `board ^= squareMask(square)` |

These operations require no loops.

## 7.3 Mathematical Properties

Setting and clearing bits are idempotent operations.

Repeatedly setting an already-set bit or clearing an already-cleared bit
does not change the resulting bitboard.

Toggling the same bit twice restores the original bitboard.

## 7.4 Set Operations

Bitboards can also be manipulated directly as mathematical sets.

| Set Operation | Bitwise Expression |
|---|---|
| Union | `a \| b` |
| Intersection | `a & b` |
| Difference | `a & ~b` |
| Symmetric difference | `a ^ b` |
| Complement | `~a` |
| Subset check | `(a & b) == a` |

---

# 8. Population Counting

Source: `include/engine/core/bitboard.hpp`

Population count determines the number of set bits within a bitboard.

| Function | Return Type | Description |
|---|---|---|
| `countBitsNaive(Bitboard board)` | `int` | Examines each of the 64 bits individually. |
| `countBitsKernighan(Bitboard board)` | `int` | Repeatedly removes the lowest set bit until the board is empty. |
| `countBits(Bitboard board)` | `int` | Uses the C++20 `std::popcount()` function. |
| `countBitsSWAR(Bitboard board)` | `int` | Counts set bits using parallel aggregation of bit groups within a 64-bit integer. |

All functions return a value from 0 through 64 and support compile-time
evaluation.

## 8.1 Naive Algorithm

Examines the least significant bit and shifts the board right by one
position for each iteration.

Iteration count: 64.

Generalized complexity: O(n), where n is the bit width.

## 8.2 Brian Kernighan's Algorithm

Uses the identity:

    board & (board - 1)

This expression removes the lowest set bit from a nonzero integer.

Iteration count: Number of set bits.

Generalized complexity: O(k), where k is the population count.

## 8.3 Standard Library Implementation

Uses `std::popcount()` from the C++20 `<bit>` header.

This is the primary population count implementation used by the engine.

Depending on the compiler, target architecture, and optimization settings,
it may compile to a dedicated hardware population count instruction.

The other implementations are retained for educational and benchmarking
purposes.

## 8.4 SWAR Implementation

SWAR (SIMD Within A Register) performs population counting by progressively
combining partial counts across increasingly large groups of bits.

The algorithm aggregates counts in six stages:

| Stage | Group Width | Maximum Partial Count |
|---|---:|---:|
| 1 | 2 bits | 2 |
| 2 | 4 bits | 4 |
| 3 | 8 bits | 8 |
| 4 | 16 bits | 16 |
| 5 | 32 bits | 32 |
| 6 | 64 bits | 64 |

The first stage uses subtraction and masking to calculate the number
of set bits within each two-bit group. Subsequent stages use masks,
shifts, and additions to aggregate these partial counts.

Generalized complexity: O(log n), where n is the bit width.

For the engine's fixed 64-bit representation, the algorithm performs
six aggregation stages independent of bit density.

The algorithm is retained for educational purposes, correctness
comparison, performance benchmarking, and potential future hardware
acceleration research.

The production population-count interface remains `countBits()`,
which uses `std::popcount()`.

See [Population Count Optimization Study](optimization_studies/pop_count_algo.md)
for experimental results and assembly-level analysis.

---

# 9. Bitboard Visualization

Declaration: `include/engine/core/bitboard.hpp`

Implementation: `src/core/bitboard.cpp`

| Function | Return Type | Description |
|---|---|---|
| `printBitboard(Bitboard board, std::ostream& out)` | `void` | Writes a human-readable bitboard representation to a caller-supplied output stream. |

The output stream interface is intended to support terminal output,
file output, and string streams for testing.

### Example

    printBitboard(RANK_2, std::cout);

The function preserves the stream's formatting flags and fill character
during normal execution.

Output:

    8  . . . . . . . .
    7  . . . . . . . .
    6  . . . . . . . .
    5  . . . . . . . .
    4  . . . . . . . .
    3  . . . . . . . .
    2  1 1 1 1 1 1 1 1
    1  . . . . . . . .

       a b c d e f g h
    Hex: 0x000000000000FF00
    Set bits: 8

This function is intended primarily for development and debugging.

It performs runtime I/O and is not a `constexpr` function.

---

# 10. Directional Shifting

Source: `include/engine/core/bitboard.hpp`

Directional shift functions translate an entire bitboard by one square in
a specified direction.

They prevent horizontal and diagonal edge wrapping. Bits that move beyond
the board boundary are discarded.

## 10.1 Individual Directional Functions

| Function | Return Type | Direction |
|---|---|---|
| `shiftNorth(Bitboard board)` | `Bitboard` | North |
| `shiftSouth(Bitboard board)` | `Bitboard` | South |
| `shiftEast(Bitboard board)` | `Bitboard` | East |
| `shiftWest(Bitboard board)` | `Bitboard` | West |
| `shiftNorthEast(Bitboard board)` | `Bitboard` | Northeast |
| `shiftNorthWest(Bitboard board)` | `Bitboard` | Northwest |
| `shiftSouthEast(Bitboard board)` | `Bitboard` | Southeast |
| `shiftSouthWest(Bitboard board)` | `Bitboard` | Southwest |

## 10.2 Bitwise Operations

| Direction | Source Mask | Shift |
|---|---|---|
| North | None | Left 8 |
| South | None | Right 8 |
| East | `~FILE_H` | Left 1 |
| West | `~FILE_A` | Right 1 |
| Northeast | `~FILE_H` | Left 9 |
| Northwest | `~FILE_A` | Left 7 |
| Southeast | `~FILE_H` | Right 7 |
| Southwest | `~FILE_A` | Right 9 |

Rank masking is unnecessary because unsigned 64-bit shift operations
automatically discard bits that exceed the integer's boundaries.

File masking is necessary to prevent bits from wrapping between adjacent
ranks.

## 10.3 Generic Directional Shift

    constexpr Bitboard shift(Bitboard board,
                             Direction direction) noexcept;

Accepts a direction as a function argument and dispatches to the
corresponding directional shifting function.

Invalid direction values return `EMPTY_BOARD`.

Example:

    shift(CENTER, NE);

## 10.4 Templated Directional Shift

    template<Direction D>
    constexpr Bitboard shift(Bitboard board) noexcept;

Accepts the direction as a non-type template parameter.

The direction is known at compile time, allowing the compiler to
potentially eliminate runtime direction selection.

Invalid template directions are rejected through `static_assert`.

Examples:

    shift<N>(RANK_2);
    shift<SE>(CENTER);
    shift<W>(FILE_H);

## 10.5 Directional Shift Properties

All directional shift functions:

- Accept their bitboards by value.
- Return the resulting bitboard.
- Do not modify the original bitboard.
- Support compile-time evaluation.
- Require no per-square iteration.
- Preserve or decrease the population count.
- Distribute over union, intersection, and symmetric difference.

Directional shifts are geometric operations. They do not account for
piece movement rules, occupancy, blockers, or king safety.

---

# 11. Directional Fill Operations

Source: `include/engine/core/bitboard.hpp`

| Function | Return Type | Description |
|---|---|---|
| `northFill(Bitboard board)` | `Bitboard` | Fills every square north of each set bit, including the original squares. |
| `southFill(Bitboard board)` | `Bitboard` | Fills every square south of each set bit, including the original squares. |

## 11.1 Exponential Propagation

Fill operations use parallel doubling rather than repeated single-rank
iteration.

The bitboard is progressively combined with shifted copies of itself.

| Stage | Shift Distance | Maximum Coverage from One Bit |
|---|---:|---:|
| Initial | 0 bits | 1 rank |
| First | 8 bits | 2 ranks |
| Second | 16 bits | 4 ranks |
| Third | 32 bits | 8 ranks |

Each function performs three shifts and three bitwise OR operations.

## 11.2 Properties

- Original set bits are preserved.
- Population count never decreases.
- Filling an empty board returns an empty board.
- Filling an already-filled board does not change it.
- Fill operations distribute over bitboard union.
- Applying both north and south fills covers every file containing
  at least one original set bit.

Fill operations do not account for blockers or piece movement rules.

## 11.3 Examples

    northFill(squareMask(A1)) // FILE_A
    southFill(squareMask(H8)) // FILE_H
    northFill(RANK_1)        // FULL_BOARD
    southFill(RANK_8)        // FULL_BOARD

---


# 12. Bit Scanning and Iteration

Source: `include/engine/core/bitboard.hpp`

Bit scanning utilities identify, isolate, and remove set bits without
iterating through every square on the chessboard.

## 12.1 Bit Isolation and Removal

| Function | Return Type | Description |
|---|---|---|
| `isolateLSB(Bitboard board)` | `Bitboard` | Returns a mask containing only the least significant set bit. |
| `clearLSB(Bitboard board)` | `Bitboard` | Returns the bitboard with its least significant set bit removed. |

Both functions return `EMPTY_BOARD` when given an empty bitboard and
do not modify the original bitboard.

### Implementation Details

- Least significant bit isolation uses the two's complement identity:
  `board & -board`.
- Least significant bit removal uses Kernighan's identity:
  `board & (board - 1)`.
- Both operations require no loops.

## 12.2 Bit Scanning

| Function | Return Type | Description |
|---|---|---|
| `lsb(Bitboard board)` | `Square` | Returns the square corresponding to the least significant set bit. |
| `msb(Bitboard board)` | `Square` | Returns the square corresponding to the most significant set bit. |

Both functions return `NO_SQUARE` when given an empty bitboard.

### Implementation Details

- `lsb()` uses `std::countr_zero()` to determine the lowest set bit index.
- `msb()` uses `std::countl_zero()` to determine the highest set bit index.
- Neither function modifies the original bitboard.
- Both functions require no loops.

### Examples

    lsb(FULL_BOARD)  // A1
    msb(FULL_BOARD)  // H8
    lsb(CENTER)      // D4
    msb(CENTER)      // E5
    lsb(EMPTY_BOARD) // NO_SQUARE
    msb(EMPTY_BOARD) // NO_SQUARE

## 12.3 Bit Extraction

| Function | Return Type | Description |
|---|---|---|
| `popLSB(Bitboard& board)` | `Square` | Returns and removes the least significant set bit. |
| `popMSB(Bitboard& board)` | `Square` | Returns and removes the most significant set bit. |

Both functions:

- Modify the original bitboard through a reference.
- Remove exactly one set bit from a nonempty bitboard.
- Return `NO_SQUARE` when given an empty bitboard.
- Leave empty bitboards unchanged.
- Require no loops.

### Efficient Iteration

Bit extraction allows iteration through occupied squares rather than
checking every square on the board.

    Bitboard remaining = board;

    while (remaining != EMPTY_BOARD) {
        Square square = popLSB(remaining);

        // Process occupied square
    }

`popLSB()` extracts squares in ascending index order.

`popMSB()` extracts squares in descending index order.

A local copy should be used when the original bitboard must be preserved.

### Computational Complexity

For a generalized bitboard containing n bits and k set bits:

| Iteration Method | Complexity |
|---|---|
| Full-board scanning | O(n) |
| Set-bit extraction | O(k) |

For a fixed 64-bit chessboard, both approaches have a constant upper bound,
but set-bit extraction requires fewer iterations for sparse bitboards.

## 12.4 Bitboard Predicates

| Function | Return Type | Description |
|---|---|---|
| `isEmpty(Bitboard board)` | `bool` | Returns true if the bitboard contains no set bits. |
| `hasSingleBit(Bitboard board)` | `bool` | Returns true if the bitboard contains exactly one set bit. |
| `hasMultipleBits(Bitboard board)` | `bool` | Returns true if the bitboard contains at least two set bits. |

### Behavior

| Population Count | isEmpty | hasSingleBit | hasMultipleBits |
|---:|---|---|---|
| 0 | true | false | false |
| 1 | false | true | false |
| 2 or more | false | false | true |

### Implementation Details

- `isEmpty()` compares the bitboard against zero.
- `hasSingleBit()` uses `std::has_single_bit()`.
- `hasMultipleBits()` checks whether any bits remain after removing
  the least significant set bit.

These functions avoid unnecessary full population counts.

## 12.5 Mathematical Properties

For any bitboard:

- The union of its isolated LSB and cleared-LSB bitboard equals the
  original bitboard.
- Its isolated LSB and cleared-LSB bitboard do not overlap.
- Bit isolation and removal never introduce new set bits.

For any nonempty bitboard:

- Isolating the LSB produces exactly one set bit.
- Clearing the LSB decreases the population count by exactly one.
- Repeated extraction terminates after exactly k iterations, where k
  is the original population count.

## 12.6 Implementation Characteristics

All functions in this section:

- Support compile-time evaluation through `constexpr`.
- Are declared `noexcept`.
- Use fixed-width unsigned bitboard arithmetic.
- Require no internal loops.

Depending on the compiler, target architecture, and optimization settings,
these operations may translate into dedicated CPU instructions such as
BSF, BSR, TZCNT, LZCNT, BLSI, and BLSR.

---


# 13. Board Representation and Operations

Source: `include/engine/core/board.hpp`

## 13.1 Board Class

The `Board` class represents the physical arrangement of chess pieces
independently of game state and move legality.

The class uses a pure bitboard representation consisting of twelve
independent bitboards, one for every combination of piece type and color.

Internal storage:

```cpp
std::array<Bitboard, NUM_PIECES> piece_bitboards{};
```

The piece-bitboard array is private to prevent uncontrolled external
modification and preserve structural invariants.

### Representation Characteristics

| Property | Value |
|---|---|
| Number of colors | 2 |
| Number of piece types | 6 |
| Number of piece bitboards | 12 |
| Width of each bitboard | 64 bits |
| Explicit piece storage | 96 bytes |
| Dynamic allocation | None |
| Default state | Empty board |
| Cached occupancy | Not implemented |
| Mailbox representation | Not implemented |

All occupancy bitboards are calculated on demand.

The storage index corresponds directly to the `Piece` enumeration.
Piece identifiers can be constructed from a color and piece type using
`makePiece()`.

## 13.2 Piece Accessors

| Function | Return Type | Description |
|---|---|---|
| `pieces(Piece piece) const` | `Bitboard` | Returns all squares containing the specified piece. |
| `pieces(Color color, PieceType type) const` | `Bitboard` | Returns all pieces matching the specified color and type. |
| `pieces(PieceType type) const` | `Bitboard` | Returns all pieces of the specified type, regardless of color. |

All piece accessors return bitboards by value.

A mutable reference to internal piece storage is never exposed.

## 13.3 Occupancy Accessors

| Function | Return Type | Description |
|---|---|---|
| `occupancy(Color color) const` | `Bitboard` | Returns all squares occupied by pieces of the specified color. |
| `occupancy() const` | `Bitboard` | Returns all occupied squares. |
| `enemyOccupancy(Color color) const` | `Bitboard` | Returns all squares occupied by the opposite color. |
| `emptySquares() const` | `Bitboard` | Returns all unoccupied squares. |

Occupancy bitboards are calculated by combining the corresponding
piece bitboards using bitwise OR.

The following relationships hold for every structurally consistent board:

    occupancy() = occupancy(WHITE) | occupancy(BLACK)

    occupancy(WHITE) & occupancy(BLACK) = EMPTY_BOARD

    emptySquares() = ~occupancy()

    occupancy() | emptySquares() = FULL_BOARD

## 13.4 Square Queries

| Function | Return Type | Description |
|---|---|---|
| `isOccupied(Square square) const` | `bool` | Determines whether a square contains any piece. |
| `isOccupied(Square square, Color color) const` | `bool` | Determines whether a square contains a piece of the specified color. |
| `isEmpty(Square square) const` | `bool` | Determines whether a square is unoccupied. |
| `pieceAt(Square square) const` | `Piece` | Returns the piece occupying a square, or `NO_PIECE` if empty. |

Square queries require a valid square identifier.

The current `pieceAt()` implementation searches the twelve piece
bitboards for the specified square.

## 13.5 Piece Counting and King Lookup

| Function | Return Type | Description |
|---|---|---|
| `pieceCount(Piece piece) const` | `int` | Counts occurrences of a specific piece. |
| `pieceCount(Color color) const` | `int` | Counts all pieces belonging to a specified color. |
| `pieceCount(PieceType type) const` | `int` | Counts all pieces of the specified type. |
| `pieceCount(Color color, PieceType type) const` | `int` | Counts pieces matching both the specified color and type. |
| `pieceCount() const` | `int` | Counts all pieces on the board. |
| `kingSquare(Color color) const` | `Square` | Returns the lowest-indexed king square for the specified color, or `NO_SQUARE` if absent. |

Piece counts use the engine's primary `countBits()` implementation.

King lookup uses least-significant-bit scanning on the corresponding
king bitboard.

The Board class does not enforce the presence or uniqueness of kings.

## 13.6 Board Mutation

| Function | Return Type | Description |
|---|---|---|
| `clear()` | `void` | Removes every piece from the board. |
| `putPiece(Piece piece, Square square)` | `void` | Places a piece on an empty square. |
| `removePiece(Square square)` | `Piece` | Removes and returns the piece occupying a square. Returns `NO_PIECE` if the square is empty. |
| `movePiece(Square from, Square to)` | `void` | Transfers a piece from an occupied square to an empty destination square. |

### Preconditions

| Function | Requirements |
|---|---|
| `clear()` | None. |
| `putPiece()` | Valid piece identifier, valid square, and empty destination. |
| `removePiece()` | Valid square. Removing from an empty square is permitted. |
| `movePiece()` | Valid and distinct squares, occupied source, and empty destination. |

Preconditions are enforced through debug assertions.

Release builds may disable assertions. Callers are responsible for
satisfying all mutation preconditions.

### Function Composition

The movement operation is implemented using existing mutation functions:

```cpp
putPiece(removePiece(from), to);
```

This approach favors readability, maintainability, and reuse of
centralized mutation logic.

Captures are performed separately by removing the destination piece
before moving the attacking piece.

The Board class does not validate legal chess movement or implement
promotion, castling, or en passant directly.

## 13.7 Structural Consistency

| Function | Return Type | Description |
|---|---|---|
| `isConsistent() const` | `bool` | Determines whether all piece bitboards are mutually disjoint. |

The fundamental Board invariant states that no two distinct piece
bitboards may contain the same square.

The consistency algorithm maintains an accumulated occupancy bitboard
and checks each subsequent piece bitboard for intersection before
adding it to the accumulator.

Generalized complexity: O(n), where n is the number of piece bitboards.

The algorithm terminates immediately when an overlap is detected.

### Structural Consistency versus Position Validity

An empty board, a board containing multiple kings, or a board containing
an otherwise impossible arrangement of pieces may still be structurally
consistent.

Chess-specific validation belongs to the future Position and move
generation modules.

## 13.8 Implementation Characteristics

All current Board member functions are declared `constexpr` and
`noexcept`.

Read-only member functions are additionally declared `const`.

The Board class supports ordinary value semantics, including:

- Default construction.
- Copy construction.
- Copy assignment.
- Independent modification of copied boards.

The Board representation is independent of:

- Side to move.
- Castling rights.
- En passant state.
- Halfmove clock.
- Fullmove number.
- Move history.
- Position hashing.
- Search and evaluation state.

These responsibilities belong to higher-level engine components.

## 13.9 Testing

Source: `tests/test_board.cpp`

The Board implementation is validated using compile-time assertions,
exhaustive runtime tests, and differential testing against an
independent mailbox representation.

| Test Category | Coverage |
|---|---|
| Piece placement | 768 piece-square combinations |
| Piece removal | All piece-square combinations and empty-square removal |
| Piece movement | 48,384 distinct piece-source-destination combinations |
| Reverse movement | Restoration of the original arrangement |
| Randomized mutation | 10,000 deterministic test steps |
| Board copying | Copy construction and copy assignment |
| Occupancy | Color, type, total, and empty-square queries |
| Structural consistency | Verification after valid mutations |
| Boundary cases | Empty board, full board, and missing kings |

Randomized tests use a fixed seed of 42 for reproducibility.

Runtime test checks remain enabled in Release builds independently of
the standard assertion mechanism.

The invalid-overlap branch of `isConsistent()` is not directly exercised
through the public API, because valid board mutation operations prevent
overlapping pieces.

## 13.10 Board Visualization

Declaration: `include/engine/core/board.hpp`

Implementation: `src/core/board.cpp`

| Function | Return Type | Description |
|---|---|---|
| `printBoard(const Board& board, std::ostream& out)` | `void` | Writes a human-readable ASCII representation of the complete board to a supplied output stream. |

The board is displayed from rank 8 to rank 1 and from file A to file H.

White pieces are represented by uppercase characters, black pieces
by lowercase characters, and empty squares by periods.

Visualization does not modify the board and is independent of
position state and move legality.

Output can be directed to terminals, files, or string streams.

---

# 14. Position Representation

Source: `include/engine/core/position.hpp`

## 14.1 Position Class

The Position class represents a chessboard together with its
associated game state.

A Position owns a Board through composition. External callers
receive read-only access to the internal board.

A Position stores six components of chess game state:

| Component | Type | Default Value |
|---|---|---|
| Piece placement | `Board` | Empty board |
| Side to move | `Color` | `WHITE` |
| Halfmove clock | `int` | `0` |
| Fullmove number | `int` | `1` |
| Castling rights | `CastlingRights` | `NO_CASTLING` |
| En passant target | `Square` | `NO_SQUARE` |

The default position is structurally consistent but does not
represent the standard chess starting position.

Position owns its internal Board through composition and provides
read-only access to external callers.

All six components are stored by value. Copying a Position creates
an independent copy of its complete stored game state.

## 14.2 Accessors

| Function | Return Type | Description |
|---|---|---|
| `board() const` | `const Board&` | Returns read-only access to the internal board. |
| `sideToMove() const` | `Color` | Returns the active color. |
| `opponent() const` | `Color` | Returns the inactive color. |
| `halfmoveClock() const` | `int` | Returns the halfmove clock. |
| `fullmoveNumber() const` | `int` | Returns the current fullmove number. |
| `castlingRights() const` | `CastlingRights` | Returns the complete castling rights bitmask. |
| `hasCastlingRights(CastlingRights rights) const` | `bool` | Determines whether all requested castling rights are present. |
| `enPassantSquare() const` | `Square` | Returns the stored en passant target or `NO_SQUARE`. |
| `hasEnPassantSquare() const` | `bool` | Determines whether an en passant target is stored. |

## 14.3 State Mutation

| Function | Return Type | Description |
|---|---|---|
| `setBoard(const Board& board)` | `void` | Copies a structurally consistent board into the position. |
| `setSideToMove(Color color)` | `void` | Sets the active color. |
| `setHalfmoveClock(int value)` | `void` | Sets a nonnegative halfmove clock. |
| `setFullmoveNumber(int value)` | `void` | Sets a positive fullmove number. |
| `clear()` | `void` | Restores the default position state. |
| `setCastlingRights(CastlingRights rights)` | `void` | Replaces the complete castling rights bitmask. |
| `addCastlingRights(CastlingRights rights)` | `void` | Adds the specified rights while preserving existing rights. |
| `removeCastlingRights(CastlingRights rights)` | `void` | Removes the specified rights while preserving unrelated rights. |
| `setEnPassantSquare(Square square)` | `void` | Stores a structurally valid en passant target or `NO_SQUARE`. |
| `clearEnPassantSquare()` | `void` | Removes the stored en passant target. |

These functions support position construction rather than legal
move execution. Individual setters do not automatically update
other position state.

## 14.4 Structural Validation

| Function | Return Type | Description |
|---|---|---|
| `isConsistent() const` | `bool` | Determines whether all stored position components satisfy their structural invariants. |

A structurally consistent Position satisfies the following conditions:

- Its internal Board contains no overlapping pieces.
- The side to move is either WHITE or BLACK.
- The halfmove clock is nonnegative.
- The fullmove number is positive.
- The castling rights mask contains only supported flags.
- The en passant target is a valid rank-three or rank-six square,
  or NO_SQUARE.

Structural consistency does not imply that a position is legal
under the rules of chess.

Relationships between individual position components are
validated separately through Position::isValid().

Structural consistency remains independent of chess-specific
position validity and legal move execution.

## 14.5 Castling Rights Management

Castling rights are stored independently of piece placement because
historical castling eligibility cannot be reconstructed from the
current board alone.

The castling rights API supports:

- Complete mask assignment.
- Queries for individual or combined rights.
- Addition of selected rights.
- Removal of selected rights.
- Resetting through Position::clear().

The hasCastlingRights() function requires all requested bits
to be present in the stored bitmask.

Querying NO_CASTLING returns true because no rights are required.

All functions accepting castling rights require a valid mask.

During legal gameplay, castling rights can be permanently lost
through king movement, rook movement, or capture of an eligible rook.

Automatic updates will be implemented as part of move execution.

The addition and assignment functions currently support position
construction rather than legal gameplay transitions.

## 14.6 En Passant State

The en passant target is represented using the existing Square
enumeration.

The stored target represents the square passed over by a pawn
during a double pawn push, rather than its destination square.

| Previous Move | En Passant Target |
|---|---|
| e2e4 | E3 |
| d7d5 | D6 |
| a2a4 | A3 |
| h7h5 | H6 |
| Non-double-pawn move | NO_SQUARE |

A target may be stored even when no opposing pawn is available
to execute an en passant capture.

The target is temporary and must expire after the opponent's
next move. Automatic target creation and expiration will be
implemented during move execution.

The current API manages stored state only and does not determine
whether an en passant capture is legal.

## 14.7 State Independence

Position construction functions modify only their designated state.

Changing the Board, active color, clocks, castling rights, or
en passant target does not implicitly modify unrelated components.

Position::clear() is the exception and restores all six components
to their default values.

This separation simplifies position construction, future FEN parsing,
and independent validation of individual state components.

## 14.8 Testing

Position state is tested through compile-time assertions and
exhaustive validation of small input domains.

Test coverage includes:

- All 256 representable castling rights values.
- All 16 valid castling rights combinations.
- All 256 combinations of stored and requested rights.
- All 256 combinations of initial and added rights.
- All 256 combinations of initial and removed rights.
- All 256 representable en passant square values.
- All 16 valid en passant target locations.
- Default initialization.
- State replacement and clearing.
- Position copying and independence.
- Full position reset.
- Preservation of unrelated position state.

Invalid assertion-protected setter arguments are not directly
executed by the compile-time test suite.

## 14.9 Starting Position Initialization

| Function | Return Type | Description |
|---|---|---|
| `setStartingPosition()` | `void` | Replaces the current position with the standard chess starting position. |
| `static startingPosition()` | `Position` | Constructs and returns an independent standard starting position. |

Starting position initialization configures all six components
of the Position class:

- Standard placement of all 32 pieces.
- White to move.
- Halfmove clock of zero.
- Fullmove number of one.
- All four castling rights.
- No en passant target.

The default Position constructor remains unchanged and creates
an empty, structurally consistent position.

setStartingPosition() replaces all previous position state
and is idempotent.

startingPosition() is a static factory function that reuses
setStartingPosition() to avoid duplicating initialization logic.

Both functions support compile-time evaluation.

### Testing

Starting position initialization is validated through:

- Exhaustive verification of all 64 square contents.
- Independent verification of all 12 piece bitboards.
- Piece count and occupancy validation.
- King location validation.
- Game-state initialization.
- Resetting previously populated positions.
- Idempotence.
- Factory construction and instance independence.
- Preservation of default construction behavior.

---

## 14.10 FEN Parsing and Serialization

Declaration: `include/engine/core/position.hpp`

Implementation: `src/core/position.cpp`

| Function | Return Type | Description |
|---|---|---|
| `setFEN(std::string_view fen)` | `bool` | Parses a FEN string and replaces the current position upon successful validation. |
| `toFEN() const` | `std::string` | Serializes the complete position into canonical FEN notation. |

### Supported Fields

- Piece placement.
- Active color.
- Castling rights.
- En passant target.
- Halfmove clock.
- Fullmove number.

### Input Validation

The parser requires exactly six whitespace-separated fields.

Validation includes:

- Correct rank count and rank widths.
- Valid piece characters.
- Valid empty-square run lengths.
- Valid active color.
- Unique castling flags.
- Structurally valid en passant targets.
- Valid integer clock values.
- Integer overflow detection.

Noncanonical whitespace, castling flag order, and leading zeroes
in numeric fields are accepted and normalized during serialization.

Consecutive empty-square digits are rejected.

### Transactional Parsing

FEN parsing constructs a temporary Position.

The existing position is replaced only after all fields have
been successfully parsed and structurally validated.

Malformed input returns false without modifying the existing
position.

### Serialization

Serialization outputs ranks from rank eight to rank one and
files from A through H.

Consecutive empty squares are compressed into numeric runs.

Castling rights are emitted in KQkq order, with "-" representing
the absence of rights.

Fields are separated by single spaces.

### Scope

FEN parsing validates syntax and structural consistency.

Chess-specific position constraints are evaluated separately
through Position::isValid().

Successfully parsing a FEN string does not guarantee that
the resulting position satisfies all chess rules.

## 14.11 Chess Position Validation

Source: `include/engine/core/position.hpp`

### Public API

| Function | Return Type | Description |
|---|---|---|
| `isValid() const` | `bool` | Determines whether a position satisfies the currently implemented chess-specific validity constraints. |

### Internal Validation Functions

| Function | Return Type | Description |
|---|---|---|
| `hasValidKingCount() const` | `bool` | Verifies exactly one king of each color. |
| `hasValidPawnPlacement() const` | `bool` | Rejects pawns occupying the first or eighth rank. |
| `validatePromotions(Color color) const` | `bool` | Determines whether the piece distribution satisfies the minimum promotion budget. |
| `hasValidPieceCount() const` | `bool` | Validates total piece counts, pawn counts, and promotion requirements. |
| `hasValidKingSeparation() const` | `bool` | Determines whether the two kings occupy nonadjacent squares. |
| `hasValidCastlingRights() const` | `bool` | Verifies that stored castling rights agree with king and rook placement. |
| `hasValidEnPassantState() const` | `bool` | Validates the stored en passant target against piece placement, active color, and the halfmove clock. |

All validation functions support compile-time evaluation,
are declared `noexcept`, and do not modify position state.

### Validation Order

Position validity is evaluated through short-circuit conjunction
in the following order:

1. Structural consistency.
2. King count.
3. Pawn placement.
4. Piece counts and promotion requirements.
5. King separation.
6. Castling rights consistency.
7. En passant state consistency.

Evaluation terminates immediately when a condition fails.

### King and Pawn Constraints

A valid position must contain exactly one king of each color.

Pawns cannot occupy the first or eighth rank.

Pawn placement is validated using the bitboard expression:

    (pawns & (RANK_1 | RANK_8)) == 0

King separation is validated by combining the eight directional
shifts of the white king bitboard and checking for intersection
with the black king bitboard.

### Piece Counts and Promotion Budget

Each color may have at most 16 pieces and eight pawns.

The minimum required number of promotions is calculated as:

    P = max(0, queens - 1)
      + max(0, rooks - 2)
      + max(0, bishops - 2)
      + max(0, knights - 2)

The following constraint must hold:

    P + remainingPawns <= 8

This permits additional promoted pieces while rejecting
distributions that exceed the available promotion budget.

This calculation establishes a necessary condition rather
than proving historical reachability.

### Castling Rights Consistency

| Castling Right | Required King | Required Rook |
|---|---|---|
| White kingside | E1 | H1 |
| White queenside | E1 | A1 |
| Black kingside | E8 | H8 |
| Black queenside | E8 | A8 |

Each stored castling right requires the corresponding king
and correctly colored rook to occupy their original squares.

Temporary obstacles, attacked squares, and check conditions
are not evaluated by castling rights validation.

### En Passant State Consistency

If the en passant target is NO_SQUARE, the en passant state
is considered valid.

Otherwise, the following conditions must hold:

- The target square is empty.
- The target rank agrees with the active color.
- An opposing pawn occupies the expected destination square.
- The original square of that pawn is empty.
- The halfmove clock is zero.

| Active Color | Target Rank | Pawn Rank | Origin Rank |
|---|---:|---:|---:|
| White | 6 | 5 | 7 |
| Black | 3 | 4 | 2 |

The existence of an opposing pawn capable of capturing
en passant is not required.

### Structural Consistency versus Position Validity

The engine distinguishes three concepts:

| Concept | Responsibility |
|---|---|
| Structural consistency | Correct internal board and game-state representation. |
| Position validity | Compliance with implemented chess-specific position constraints. |
| Move legality | Whether an individual move satisfies all chess rules. |

FEN parsing and position construction remain independent
of chess-specific position validation.

This permits the construction of structurally consistent
but invalid positions for testing and debugging.

### Current Limitations

Position validity does not yet evaluate:

- Whether the inactive player's king is in check.
- Historical reachability from the starting position.
- Bishop-color-specific promotion requirements.
- Legal move availability.
- Checkmate, stalemate, or draw conditions.

King-safety validation will be extended following the
implementation of attack generation.

### Testing

Source: `tests/test_position.cpp`

Validation is tested through compile-time assertions,
reference FEN positions, exhaustive enumeration, and
independent coordinate-based reference implementations.

| Test Category | Coverage |
|---|---|
| King separation | All 4,032 distinct ordered king-square combinations |
| Pawn placement | 124 color-square combinations |
| Castling combinations | All 256 rook-availability and castling-right combinations |
| Castling piece requirements | Missing, displaced, incorrect-color, and incorrect-type pieces |
| En passant validation | All 16 possible target squares and associated invalid states |
| Piece counts | Boundary conditions and excessive piece distributions |
| Promotion validation | Individual and combined promotion requirements |
| Compile-time validation | Starting position, kings-only position, and empty position |


---

# 15. Move Representation

Source: `include/engine/core/move.hpp`

## 15.1 Move Class

The Move class represents a chess move using a packed
16-bit unsigned integer.

| Field | Bit Range | Width |
|---|---|---|
| Source square | 0-5 | 6 bits |
| Destination square | 6-11 | 6 bits |
| Move flag | 12-15 | 4 bits |

The representation occupies two bytes and supports
56,448 non-null combinations of distinct squares
and supported move flags.

An all-zero encoding represents a null move.

Move encoding is independent of board state and does
not imply chess move legality.

## 15.2 MoveFlag

Underlying type: `std::uint8_t`

| Enumerator | Value |
|---|---:|
| `QUIET_MOVE` | 0 |
| `DOUBLE_PAWN_PUSH` | 1 |
| `KING_CASTLE` | 2 |
| `QUEEN_CASTLE` | 3 |
| `CAPTURE` | 4 |
| `EN_PASSANT` | 5 |
| Reserved | 6 |
| Reserved | 7 |
| `KNIGHT_PROMOTION` | 8 |
| `BISHOP_PROMOTION` | 9 |
| `ROOK_PROMOTION` | 10 |
| `QUEEN_PROMOTION` | 11 |
| `KNIGHT_PROMOTION_CAPTURE` | 12 |
| `BISHOP_PROMOTION_CAPTURE` | 13 |
| `ROOK_PROMOTION_CAPTURE` | 14 |
| `QUEEN_PROMOTION_CAPTURE` | 15 |

The third flag bit identifies captures.
The fourth flag bit identifies promotions.

For promotion flags, the lowest two bits identify
the promoted piece type.

## 15.3 Validation

| Function | Return Type | Description |
|---|---|---|
| `isValidMoveFlag(MoveFlag flag)` | `bool` | Checks whether a move flag uses a supported encoding. |

Construction of non-null moves requires valid,
distinct source and destination squares and a valid flag.

## 15.4 Constructors

| Constructor | Description |
|---|---|
| `Move()` | Constructs a null move. |
| `Move(Square from, Square to, MoveFlag flag)` | Encodes a move. Defaults to QUIET_MOVE. |

## 15.5 Accessors

| Function | Return Type | Description |
|---|---|---|
| `from()` | `Square` | Extracts the source square. |
| `to()` | `Square` | Extracts the destination square. |
| `flag()` | `MoveFlag` | Extracts the move classification. |
| `raw()` | `std::uint16_t` | Returns the complete packed encoding. |

Null move square accessors return NO_SQUARE.

## 15.6 Classification

| Function | Return Type | Description |
|---|---|---|
| `isNull()` | `bool` | Checks whether the move represents an absent move. |
| `isCapture()` | `bool` | Identifies captures, including en passant and promotion captures. |
| `isPromotion()` | `bool` | Identifies promotion moves. |
| `isCastle()` | `bool` | Identifies castling moves. |
| `isEnPassant()` | `bool` | Identifies en passant moves. |
| `isDoublePawnPush()` | `bool` | Identifies double pawn pushes. |
| `promotionType()` | `PieceType` | Extracts the promotion piece or returns NO_PIECE_TYPE. |

## 15.7 Equality

Move equality compares complete encoded move values.

Moves with different source squares, destination squares,
or flags are considered distinct.

## 15.8 Testing

Move representation is verified using compile-time
assertions and exhaustive runtime testing.

All 256 representable flag values and all 56,448 supported
non-null move encodings are tested.

Tests cover memory size, encoding, decoding, classification,
promotion extraction, equality, and null move behavior.

---
# 16. Attack Generation

Source: `include/engine/core/attacks.hpp`

The attack generation module computes bitboards representing
the squares controlled by chess pieces.

Non-sliding piece attacks are independent of board occupancy.
Attack generation does not enforce individual move legality,
king safety, or destination occupancy restrictions.

## 16.1 Pawn Attacks

| Function | Return Type | Description |
|---|---|---|
| `pawnAttacks(Color color, Bitboard pawns)` | `Bitboard` | Computes the combined attacks of all pawns of the specified color. |
| `pawnAttacks(Color color, Square square)` | `Bitboard` | Retrieves the precomputed attacks of a pawn on the specified square. |

White pawn attacks are generated through northwest and
northeast shifts.

Black pawn attacks are generated through southwest and
southeast shifts.

Pawn attack generation excludes forward pawn pushes,
promotion handling, and en passant move execution.

Bulk attack generation processes arbitrary bitboards
without iteration or board occupancy information.

The single-square overload requires a valid square and color.

### Reverse Pawn Attacks

Potential pawn attackers of a target square can be identified
by generating pawn attacks in the opposite color direction.

    pawnAttacks(oppositeColor(attacker), target)
        & board.pieces(attacker, PAWN)

This relationship supports future square attack detection
and check detection.

## 16.2 Knight Attacks

| Function | Return Type | Description |
|---|---|---|
| `knightAttacksComposed(Bitboard knights)` | `Bitboard` | Generates attacks using composed directional shifts and shared intermediate bitboards. |
| `knightAttacksDirect(Bitboard knights)` | `Bitboard` | Generates attacks using direct masked bitwise shifts. |
| `knightAttacks(Bitboard knights)` | `Bitboard` | Production bulk knight attack interface. |
| `knightAttacks(Square square)` | `Bitboard` | Retrieves the precomputed attacks of a knight on the specified square. |

### Composed Algorithm

The composed algorithm calculates horizontal displacements
of one and two files.

One-file displacements are shifted two ranks vertically.
Two-file displacements are shifted one rank vertically.

The resulting bitboards are combined using bitwise OR.

### Direct Algorithm

| Direction | Bit Offset | Excluded Source Files |
|---|---:|---|
| NNE | +17 | H |
| NNW | +15 | A |
| NEE | +10 | G, H |
| NWW | +6 | A, B |
| SEE | -6 | G, H |
| SWW | -10 | A, B |
| SSE | -15 | H |
| SSW | -17 | A |

Source masks prevent horizontal wrapping between
opposite board edges.

Both algorithms support arbitrary input bitboards and
require no iteration.

The composed algorithm is currently used for bulk production
attack generation. Alternative implementations are retained
for differential testing and future performance research.

### Mathematical Properties

- Knight attacks are symmetric.
- Knights attack only squares of the opposite square color.
- A knight attacks at most eight squares.
- The sum of all 64 single-square attack counts is 336.

## 16.3 King Attacks

| Function | Return Type | Description |
|---|---|---|
| `kingAttacksDirect(Bitboard kings)` | `Bitboard` | Generates attacks using all eight directional shifts. |
| `kingAttacksGrouped(Bitboard kings)` | `Bitboard` | Generates attacks using grouped horizontal and vertical expansion. |
| `kingAttacks(Bitboard kings)` | `Bitboard` | Production bulk king attack interface. |
| `kingAttacks(Square square)` | `Bitboard` | Retrieves the precomputed attacks of a king on the specified square. |

### Direct Algorithm

The input bitboard is shifted in all eight directions.
The resulting bitboards are combined using bitwise OR.

### Grouped Algorithm

Horizontal attacks are calculated first:

    horizontal = shiftEast(kings) | shiftWest(kings)

The horizontal strip is constructed as:

    strip = kings | horizontal

Final attacks are calculated as:

    attacks = horizontal
            | shiftNorth(strip)
            | shiftSouth(strip)

This reduces the number of directional shift operations
from eight to four.

The grouped algorithm is currently used for production
bulk attack generation.

Bulk king attack generation must not remove all original
input squares from the resulting bitboard, because one
input king may attack another input king's square.

### Position Validation Integration

Position::hasValidKingSeparation() uses the king attack
generation interface to determine whether the two kings
occupy adjacent squares.

This centralizes king attack logic and avoids duplicated
implementations.

### Mathematical Properties

| Square Category | Number of Squares | Attacks per Square |
|---|---:|---:|
| Corner | 4 | 3 |
| Non-corner edge | 24 | 5 |
| Interior | 36 | 8 |

King attacks are symmetric.

The sum of all 64 single-square attack counts is 420.

## 16.4 Compile-Time Attack Lookup Tables

Non-sliding piece attack bitboards depend only on their
source square and, for pawns, color.

All possible attack configurations are precomputed
during compilation.

### Type Aliases

| Type | Representation |
|---|---|
| `AttackTable` | `std::array<Bitboard, BOARD_SIZE>` |
| `PawnAttackTable` | `std::array<AttackTable, NUM_COLORS>` |

### Table Generation Functions

| Function | Return Type |
|---|---|
| `generatePawnAttackTable()` | `PawnAttackTable` |
| `generateKnightAttackTable()` | `AttackTable` |
| `generateKingAttackTable()` | `AttackTable` |

Table generation functions are declared `consteval`,
requiring compile-time evaluation.

The generators use existing computed attack algorithms
to populate every supported color-square configuration.

Table generation does not depend on the single-square
lookup interfaces, avoiding circular initialization
dependencies.

### Lookup Table Constants

| Constant | Dimensions | Entries | Storage |
|---|---|---:|---:|
| `PAWN_ATTACKS` | 2 x 64 | 128 | 1024 bytes |
| `KNIGHT_ATTACKS` | 64 | 64 | 512 bytes |
| `KING_ATTACKS` | 64 | 64 | 512 bytes |
| Total | | 256 | 2048 bytes |

The tables are declared `inline constexpr` and require
no runtime initialization.

### Lookup Examples

    PAWN_ATTACKS[WHITE][E4]
    KNIGHT_ATTACKS[E4]
    KING_ATTACKS[E4]

Single-square attack interfaces use precomputed table
lookups.

Bulk attack interfaces retain bitwise computation to
process multiple input pieces simultaneously.

The combined attack tables require 2 KiB of storage.

### Performance Considerations

Lookup tables trade arithmetic computation for memory
access.

The performance benefit depends on cache behavior,
instruction scheduling, compiler optimization, and
representative engine workloads.

Alternative algorithms are retained until benchmarking
establishes appropriate production choices.

## 16.5 General Implementation Properties

All computed attack functions:

- Support runtime and compile-time evaluation.
- Are declared constexpr and noexcept.
- Return attack bitboards by value.
- Do not modify board or position state.
- Require no dynamic memory allocation.
- Support arbitrary input bitboards.
- Prevent wrapping across board boundaries.

Non-sliding attack generation remains independent of
Board and Position.

## 16.6 Testing

Source: `tests/test_attacks.cpp`

Attack generation is verified using compile-time
assertions, exhaustive enumeration, randomized
differential testing, and mathematical invariants.

Independent coordinate-based reference implementations
provide expected attack bitboards without using the
production directional shift algorithms.

| Test Category | Coverage |
|---|---|
| Pawn single-square attacks | All 128 color-square configurations |
| Pawn two-piece attacks | 4032 color-square-pair combinations |
| Pawn randomized bulk attacks | 20000 color-bitboard combinations |
| Pawn reverse attack symmetry | 8192 ordered color-square-pair combinations |
| Knight single-square attacks | All 64 squares |
| Knight two-piece attacks | 2016 square-pair combinations |
| Knight randomized bulk attacks | 50000 input bitboards |
| Knight attack symmetry | 4096 ordered square pairs |
| King single-square attacks | All 64 squares |
| King two-piece attacks | 2016 square-pair combinations |
| King randomized bulk attacks | 50000 input bitboards |
| King attack symmetry | 4096 ordered square pairs |
| Attack lookup tables | All 256 precomputed entries |
| Attack union properties | Randomized bitboard combinations |
| Boundary conditions | Empty, full, corner, edge, and interior inputs |

Randomized tests use a fixed seed of 42 for
reproducibility.

Multiple bit densities are generated using combinations
of randomized bitboards through bitwise AND and OR.

Alternative attack algorithms are compared against
independent reference implementations.

Runtime checks remain enabled in Release builds.

---

# 17. Sliding Piece Attack Generation

Source: `include/engine/core/attacks.hpp`

Sliding piece attacks depend on both the source square and board occupancy.

Unlike non-sliding pieces, rooks, bishops, and queens cannot attack squares
beyond intervening pieces.

Sliding attack generation includes:

- The first occupied square along each ray.
- All unobstructed squares preceding the first occupied square.

The source square is excluded from the resulting attack bitboard.

Friendly piece filtering and individual move legality are handled separately
during move generation.

## 17.1 Direction Utilities

| Function | Description |
|---|---|
| `directionIndex(Direction direction)` | Maps a direction to its corresponding ray table index. |
| `isPositiveDirection(Direction direction)` | Determines whether square indices increase along a direction. |

`ALL_RAY_DIRECTIONS` defines the ordering of the eight supported ray directions.

| Direction | Index | Square Offset |
|---|---:|---:|
| N | 0 | +8 |
| S | 1 | -8 |
| E | 2 | +1 |
| W | 3 | -1 |
| NE | 4 | +9 |
| NW | 5 | +7 |
| SE | 6 | -7 |
| SW | 7 | -9 |

## 17.2 On-the-Fly Attack Generation

| Function | Return Type |
|---|---|
| `rayAttacks(Square, Direction, Bitboard)` | `Bitboard` |
| `rookAttacksOnTheFly(Square, Bitboard)` | `Bitboard` |
| `bishopAttacksOnTheFly(Square, Bitboard)` | `Bitboard` |
| `queenAttacksOnTheFly(Square, Bitboard)` | `Bitboard` |

The on-the-fly algorithms construct attack bitboards through directional
traversal and terminate each ray at the first occupied square or board edge.

Rook attacks combine the four orthogonal directions.

Bishop attacks combine the four diagonal directions.

Queen attacks combine rook and bishop attacks.

These implementations provide reference behavior for optimized sliding
attack algorithms and magic number validation.

## 17.3 Precomputed Directional Rays

### Type Alias

```cpp
using RayTable = std::array<AttackTable, NUM_DIRECTIONS>;
```

### Functions

| Function | Description |
|---|---|
| `generateRayTable()` | Generates all unobstructed directional rays at compile time. |
| `getRay(Square, Direction)` | Retrieves a precomputed directional ray. |

### Constants

| Constant | Dimensions | Storage |
|---|---|---:|
| `RAYS` | 8 × 64 | 4096 bytes |

Each precomputed ray excludes its source square and includes all squares
extending toward the corresponding board boundary.

## 17.4 Ray Lookup Attacks

| Function | Description |
|---|---|
| `rayAttacksLookup(Square, Direction, Bitboard)` | Computes a directional attack using precomputed rays and blocker detection. |
| `rookAttacksRayLookup(Square, Bitboard)` | Combines four orthogonal ray lookups. |
| `bishopAttacksRayLookup(Square, Bitboard)` | Combines four diagonal ray lookups. |

Relevant blockers are identified by intersecting the precomputed ray
with board occupancy.

For positive directions, the nearest blocker corresponds to the
least significant set bit.

For negative directions, the nearest blocker corresponds to the
most significant set bit.

Squares beyond the nearest blocker are removed using XOR with the
blocker's corresponding directional ray.

## 17.5 Relevant Occupancy Masks

| Function | Description |
|---|---|
| `relevantRay(Square, Direction)` | Returns a directional ray excluding its terminal square. |
| `rookOccupancyMask(Square)` | Returns the relevant blocker squares for a rook. |
| `bishopOccupancyMask(Square)` | Returns the relevant blocker squares for a bishop. |
| `generateRookOccupancyMasks()` | Generates all rook occupancy masks. |
| `generateBishopOccupancyMasks()` | Generates all bishop occupancy masks. |

Terminal ray squares are excluded because their occupancy does not
change the resulting attack bitboard.

### Precomputed Masks

| Constant | Entries | Storage |
|---|---:|---:|
| `ROOK_OCCUPANCY_MASKS` | 64 | 512 bytes |
| `BISHOP_OCCUPANCY_MASKS` | 64 | 512 bytes |

### Relevant Occupancy Properties

| Property | Rook | Bishop |
|---|---:|---:|
| Minimum relevant bits | 10 | 5 |
| Maximum relevant bits | 12 | 9 |
| Maximum configurations per square | 4096 | 512 |
| Total configurations across all squares | 102400 | 5248 |

## 17.6 Occupancy Subset Indexing

| Function | Description |
|---|---|
| `occupancyFromIndex(Bitboard index, Bitboard mask)` | Expands a compact index into the corresponding occupancy bitboard. |
| `occupancyIndex(Bitboard occupied, Bitboard mask)` | Compresses relevant occupancy bits into a compact index. |
| `occupancyConfigurationCount(Bitboard mask)` | Returns the number of possible occupancy configurations. |

Expansion and compression process relevant mask bits in ascending
square-index order.

Occupancy bits outside the supplied mask are ignored during compression.

For a mask containing n relevant bits, the number of possible
occupancy configurations is 2^n.

### Mathematical Properties

For a supported mask and valid occupancy index:

```cpp
occupancyIndex(occupancyFromIndex(index, mask), mask) == index
```

For arbitrary board occupancy:

```cpp
occupancyFromIndex(occupancyIndex(occupied, mask), mask)
    == (occupied & mask)
```

These properties establish the inverse relationship between occupancy
expansion and compression.

## 17.7 Sliding Attack Lookup Tables

### Constants

| Constant | Value |
|---|---:|
| `MAX_ROOK_RELEVANT_BITS` | 12 |
| `MAX_BISHOP_RELEVANT_BITS` | 9 |
| `MAX_ROOK_CONFIGURATIONS` | 4096 |
| `MAX_BISHOP_CONFIGURATIONS` | 512 |

### Type Aliases

```cpp
using RookAttackTable = std::array<
    std::array<Bitboard, MAX_ROOK_CONFIGURATIONS>,
    BOARD_SIZE
>;

using BishopAttackTable = std::array<
    std::array<Bitboard, MAX_BISHOP_CONFIGURATIONS>,
    BOARD_SIZE
>;
```

### Functions

| Function | Description |
|---|---|
| `generateRookAttackTable(RookAttackTable&)` | Populates the rook occupancy attack table in place. |
| `generateBishopAttackTable(BishopAttackTable&)` | Populates the bishop occupancy attack table in place. |
| `rookAttacksOccupancyLookup(Square, Bitboard)` | Retrieves rook attacks using occupancy compression. |
| `bishopAttacksOccupancyLookup(Square, Bitboard)` | Retrieves bishop attacks using occupancy compression. |

### Lookup Tables

| Constant | Dimensions | Allocated Entries | Storage |
|---|---|---:|---:|
| `ROOK_ATTACKS` | 64 × 4096 | 262144 | 2048 KiB |
| `BISHOP_ATTACKS` | 64 × 512 | 32768 | 256 KiB |
| Total | | 294912 | 2304 KiB |

The fixed-size table layout simplifies indexing but allocates unused
entries for squares with fewer than the maximum relevant occupancy bits.

The actual number of relevant configurations requires 841 KiB of
attack data before metadata and alignment considerations.

Large sliding attack tables may exceed compiler constant evaluation
limits. Startup initialization is supported as an alternative to
compile-time generation.

# 18. Magic Bitboards

Sources:
- `include/engine/core/attacks.hpp`
- `tools/generate_magics.cpp`
- `include/engine/core/magics.hpp` (generated output)

Magic bitboards use multiplicative hashing to map relevant occupancy
configurations to compact attack table indices.

The technique replaces iterative occupancy compression with masking,
unsigned multiplication, and right shifting.

## 18.1 Magic Metadata

```cpp
struct MagicEntry {
    Bitboard mask;
    Bitboard magic;
    int shift;
    std::uint32_t offset = 0;
};
```

| Member | Description |
|---|---|
| `mask` | Relevant occupancy mask. |
| `magic` | Unsigned 64-bit hash multiplier. |
| `shift` | Number of lower product bits discarded. |
| `offset` | Starting index of the square’s partition in its compact attack table. |

`MagicTable` stores one metadata entry for each board square.

Separate metadata tables are maintained for rooks and bishops.

## 18.2 Magic Indexing

| Function | Description |
|---|---|
| `magicShift(Bitboard mask)` | Calculates the right shift required to retain the desired number of index bits. |
| `magicIndex(Bitboard occupied, const MagicEntry& entry)` | Computes a multiplicative hash index. |
| `generateRookMagicMetadata()` | Generates initial rook magic metadata. |
| `generateBishopMagicMetadata()` | Generates initial bishop magic metadata. |

The magic shift is defined as:

```text
shift = 64 - popcount(mask)
```

The magic index is defined as:

```text
index = ((occupied & mask) * magic) >> shift
```

Unsigned 64-bit multiplication overflow is intentional and follows
modulo-2^64 arithmetic.

A valid magic multiplier must preserve all distinct attack results
across the supported occupancy configurations.

## 18.3 Hash Collisions

Magic hashing permits constructive collisions.

A constructive collision occurs when two different occupancy
configurations produce the same hash index and identical attack bitboards.

A destructive collision occurs when two occupancy configurations
produce the same hash index but different attack bitboards.

Valid magic numbers must produce zero destructive collisions.

## 18.4 Magic Number Generation

Magic number generation is implemented in a separate development
executable to avoid randomized searching during normal engine startup.

The search uses sparse random 64-bit candidates and exhaustive
collision validation.

### Search Data

```cpp
struct MagicSearchData {
    Bitboard mask;
    int shift;
    int configurationCount;

    std::array<Bitboard, MAX_ROOK_CONFIGURATIONS> occupancies;
    std::array<Bitboard, MAX_ROOK_CONFIGURATIONS> attacks;
};
```

The reference occupancy configurations and corresponding attacks
are calculated once per square and reused across candidate searches.

### Search Results

```cpp
struct MagicSearchResult {
    Bitboard magic;
    std::uint64_t attempts;
    bool found;
};
```

### Search Functions

| Function | Description |
|---|---|
| `randomSparseBitboard(std::mt19937_64&)` | Generates a sparse random 64-bit candidate. |
| `prepareMagicSearch(Square, PieceType)` | Precomputes relevant occupancies and reference attacks. |
| `isValidMagic(Bitboard, const MagicSearchData&)` | Exhaustively validates a candidate against destructive collisions. |
| `findMagic(const MagicSearchData&, std::mt19937_64&, std::uint64_t)` | Searches for a valid magic within a bounded number of attempts. |
| `generateMagicNumbers(PieceType, std::mt19937_64&, std::uint64_t)` | Generates one valid magic multiplier for each square. |
| `printMagicNumbers(const char*, const MagicNumberTable&)` | Formats magic numbers as C++ hexadecimal constants. |

Sparse candidates are produced by combining three independent
pseudorandom 64-bit samples using bitwise AND.

This produces approximately eight set bits per candidate on average.

Candidate validation terminates immediately upon detecting a
destructive collision.

## 18.5 Generated Constants

```cpp
using MagicNumberTable = std::array<Bitboard, BOARD_SIZE>;
```

| Constant | Entries | Storage |
|---|---:|---:|
| `ROOK_MAGICS` | 64 | 512 bytes |
| `BISHOP_MAGICS` | 64 | 512 bytes |

The generation tool produces reusable hexadecimal magic constants
in board-square enumeration order.

A fixed PRNG seed provides reproducible candidate sequences.

Generated constants must be validated against the engine's actual
occupancy masks, attack functions, and shift values.

Magic-indexed attack table initialization and production magic
lookup interfaces remain subsequent integration tasks.

## 18.6 Magic Metadata Integration

Generated magic multipliers are integrated into the per-square
magic metadata tables.

| Constant | Type | Entries |
|---|---|---:|
| `ROOK_MAGIC_METADATA` | `MagicTable` | 64 |
| `BISHOP_MAGIC_METADATA` | `MagicTable` | 64 |

Each metadata entry contains:

- The relevant occupancy mask.
- The generated magic multiplier.
- The corresponding right shift.

The metadata tables are generated at compile time and remain
immutable throughout engine execution.

## 18.7 Magic Attack Table Generation

| Function | Return Type |
|---|---|
| `generateRookMagicAttackTable(RookAttackTable& table)` | `void` |
| `generateBishopMagicAttackTable(BishopAttackTable& table)` | `void` |

Magic attack table generation precomputes the attack bitboards
associated with every relevant occupancy configuration.

Attack bitboards are stored according to their multiplicative
magic hash indices.

The on-the-fly sliding attack algorithms provide reference
attack results during initialization.

Constructive collisions are permitted when multiple occupancy
configurations produce identical attack bitboards.

Destructive collisions are prohibited and checked through
development assertions and exhaustive runtime validation.

### Storage Representation

```cpp
struct SlidingMagicAttackTables {
    RookAttackTable rook;
    BishopAttackTable bishop;
};
```

The structure owns the persistent rook and bishop magic attack tables.

| Constant | Type | Storage |
|---|---|---:|
| `SLIDING_MAGIC_ATTACKS` | `SlidingMagicAttackTables` | 2304 KiB |
| `ROOK_MAGIC_ATTACKS` | `const RookAttackTable&` | References existing storage |
| `BISHOP_MAGIC_ATTACKS` | `const BishopAttackTable&` | References existing storage |

The tables are initialized directly in static storage.

In-place generation avoids large temporary stack allocations
and reliance on compiler copy elision.

The resulting tables are exposed through read-only references.

## 18.8 Runtime Magic Attack Lookup

| Function | Return Type |
|---|---|
| `rookAttacksMagic(Square square, Bitboard occupied)` | `Bitboard` |
| `bishopAttacksMagic(Square square, Bitboard occupied)` | `Bitboard` |
| `queenAttacksMagic(Square square, Bitboard occupied)` | `Bitboard` |

The magic lookup interfaces retrieve precomputed attack bitboards
using the source square and multiplicative occupancy hash.

Runtime rook and bishop attack retrieval requires:

- Relevant occupancy masking.
- Unsigned 64-bit multiplication.
- Right shifting.
- Attack table access.

Iterative occupancy compression and directional ray traversal
are eliminated from the runtime lookup path.

Queen magic attacks combine the corresponding rook and bishop
magic attack bitboards.

### General Properties

- The first occupied square along each ray is included.
- Squares beyond the first occupied square are excluded.
- The source square is excluded.
- Irrelevant occupancy bits do not affect attack results.
- Friendly and enemy blockers are treated identically.
- Individual move legality is handled separately.

## 18.9 Magic Attack Verification

Magic attack verification uses compile-time assertions,
exhaustive occupancy enumeration, randomized differential testing,
and independent coordinate-based reference implementations.

| Test Function | Responsibility |
|---|---|
| `testMagicMetadata()` | Validates magic masks, multipliers, and shifts. |
| `testCompactMagicOffsets()` | Validates partition offsets, coverage, and table sizes. |
| `testOccupancyIndexing()` | Validates occupancy expansion, compression, and subset enumeration. |
| `testExhaustiveMagicAttacks(PieceType)` | Validates magic collisions, table entries, and runtime lookup results. |
| `testRandomMagicAttacks()` | Compares sliding attack algorithms under randomized occupancies. |
| `testMagicAttackBoundaries()` | Verifies boundary conditions and occupancy independence. |

### Test Coverage

| Category | Configurations |
|---|---:|
| Rook magic metadata | 64 |
| Bishop magic metadata | 64 |
| Rook occupancy configurations | 102400 |
| Bishop occupancy configurations | 5248 |
| Total exhaustive occupancy configurations | 107648 |
| Randomized occupancy configurations | 500000 |
| Boundary occupancy configurations | 512 |

The exhaustive tests independently verify that no destructive
magic collisions occur.

Randomized tests compare magic lookups with:

- Independent coordinate-based reference algorithms.
- On-the-fly directional traversal.
- Ray lookup attacks.
- Occupancy-indexed attack lookup.

Runtime correctness checks remain enabled in both Debug
and Release configurations.

## 18.10 Compact Magic Attack Tables

| API | Description |
|---|---|
| `rookMagicTableSize()` | Compile-time sum of rook occupancy configuration counts. |
| `bishopMagicTableSize()` | Compile-time sum of bishop occupancy configuration counts. |
| `ROOK_MAGIC_TABLE_SIZE` | 102400 entries. |
| `BISHOP_MAGIC_TABLE_SIZE` | 5248 entries. |
| `CompactRookAttackTable` | Flat rook attack array. |
| `CompactBishopAttackTable` | Flat bishop attack array. |
| `generateCompactRookAttackTable(table)` | Populates a zero-initialized rook table in place. |
| `generateCompactBishopAttackTable(table)` | Populates a zero-initialized bishop table in place. |
| `COMPACT_ROOK_MAGIC_ATTACKS` | Immutable view of the compact rook table. |
| `COMPACT_BISHOP_MAGIC_ATTACKS` | Immutable view of the compact bishop table. |
| `rookAttacksMagicCompact(square, occupied)` | Returns rook attacks using the compact magic table. |
| `bishopAttacksMagicCompact(square, occupied)` | Returns bishop attacks using the compact magic table. |
| `queenAttacksMagicCompact(square, occupied)` | Union of compact rook and bishop attacks. |

The absolute table index is `entry.offset + magicIndex(occupied, entry)`.
Each square receives exactly as many slots as its relevant occupancy
configuration count. Existing fixed-size attack tables and public
production attack wrappers are retained.

# 19. Unified Attack Dispatch and Attack Detection

## 19.1 Piece Attack Dispatch

File: `include/engine/core/attacks.hpp`

| API | Description |
|---|---|
| `pieceAttacks(PieceType, Square, Bitboard, Color)` | Runtime dispatch to the appropriate piece attack function. |
| `pieceAttacks<P>(Square, Bitboard, Color)` | Compile-time dispatch using a piece-type template argument. |

Occupancy is required for sliding pieces. Color determines pawn direction
and is otherwise unused. The template rejects invalid piece types at
compile time. The existing attack functions remain the implementation
and return attacks, not legal destinations.

## 19.2 Position Attack Queries

File: `include/engine/core/position.hpp`

| API | Description |
|---|---|
| `attackersTo(Square, Color) const` | Returns source squares of all pieces of the specified color attacking a target. |
| `isSquareAttacked(Square, Color) const` | Tests whether at least one such attacker exists. |
| `isInCheck(Color) const` | Tests whether the specified color's king is attacked. |
| `isInCheck() const` | Tests the current side to move. |
| `isInDoubleCheck(Color) const` | Tests whether at least two enemy pieces attack the specified king. |

Attack queries use total occupancy, reversed pawn attack directions,
and orthogonal/diagonal slider groups that include queens. Querying
empty targets is supported. Pinned pieces still count as attackers.
King-check queries require a valid color and exactly one king of that color.

# 20. Move Lists and Pseudo-Legal Moves

## 20.1 MoveList

File: `include/engine/core/movelist.hpp`

`MoveList` owns a fixed-capacity `std::array<Move, MAX_MOVES>`
and an active-element count. No dynamic allocation is required.

| API | Description |
|---|---|
| `push(Move)` | Appends a move; requires unused capacity. |
| `clear()` | Resets the active count without overwriting storage. |
| `size() const` | Returns the number of active moves. |
| `empty() const` | Tests whether the active count is zero. |
| `operator[](int) const` | Returns a const reference to an active move; requires a valid index. |
| `begin() const` | Returns a pointer to the first active element. |
| `end() const` | Returns a pointer one past the final active element. |

## 20.2 Move Generation

File: `include/engine/core/movegen.hpp`

| API | Description |
|---|---|
| `generatePieceMoves<P>(const Position&, MoveList&)` | Appends pseudo-legal moves for non-pawn piece type P. |
| `generatePawnPushes(const Position&, MoveList&)` | Appends single pushes, double pushes, and quiet promotions. |
| `generatePawnCaptures(const Position&, MoveList&)` | Appends diagonal captures and capture promotions. |
| `generateEnPassantMoves(const Position&, MoveList&)` | Appends en passant candidates for friendly pawns. |
| `generatePawnMoves(const Position&, MoveList&)` | Combines pawn pushes, captures, and en passant. |
| `generateCastlingMoves(const Position&, MoveList&)` | Appends valid castling candidates for both sides of the board. |
| `generatePseudoLegalMoves(const Position&, MoveList&)` | Clears the output and generates all candidate moves for the side to move. |

Individual generators append without clearing the supplied list.
The unified generator clears the output. Non-pawn destinations exclude
friendly pieces and enemy king captures. Promotion destinations
generate four moves with distinct flags.

Castling additionally checks rights, piece placement, empty path squares,
and enemy attacks along the king's path. Other candidates may expose
their own king to check and are filtered by the legal generator.

# 21. Reversible Move Execution and Legal Move Generation

## 21.1 UndoState

File: `include/engine/core/undo.hpp`

| Member | Type | Stored information |
|---|---|---|
| `capturedPiece` | `Piece` | Captured piece or NO_PIECE. |
| `capturedSquare` | `Square` | Actual capture square or NO_SQUARE. |
| `castlingRights` | `CastlingRights` | Previous castling rights. |
| `enPassantSquare` | `Square` | Previous en passant target. |
| `halfmoveClock` | `int` | Previous halfmove clock. |
| `fullmoveNumber` | `int` | Previous fullmove number. |

## 21.2 Position State Transitions

| API | Description |
|---|---|
| `updateCastlingRights(Move)` | Removes affected rights using pre-move piece placement. |
| `makeMove(Move, UndoState&)` | Saves historical state and executes a generated pseudo-legal move. |
| `unmakeMove(Move, const UndoState&)` | Exactly reverses a previously made move using the matching undo record. |

Move execution handles quiet moves, captures, double pawn pushes,
both castling types, en passant, and all promotions. It also updates
castling rights, en passant targets, clocks, and side to move.

Callers must supply a generated pseudo-legal move and the matching
undo record. These functions do not independently validate arbitrary
external moves or check the moving king's safety.

## 21.3 Legal Generation

```cpp
constexpr void generateLegalMoves(
    Position& position,
    MoveList& moves
) noexcept;
```

Clears the output, generates pseudo-legal moves, applies each move,
checks the original moving color's king, and restores the position.
Only candidates that leave their own king safe are retained.
The original position is preserved on return.

A position with no legal moves is checkmate if the side to move is in
check, otherwise stalemate. A dedicated game-status and draw-adjudication
interface remains planned.

# 22. Perft and Move Serialization

## 22.1 Perft

File: `include/engine/core/perft.hpp`

```cpp
inline std::uint64_t perft(Position& position, int depth) noexcept;
```

Counts legal move sequences reaching exactly the specified depth.
Depth must be nonnegative; depth zero returns one. Depth one may
return the legal move-list size directly. Every explored move is
undone before returning. A checkmated or stalemated position contributes
zero nodes at positive depth. Draw rules are deliberately excluded.

## 22.2 Reference Test Coverage

File: `tests/test_perft.cpp`

| Reference position | Depth 3 | Depth 4 |
|---|---:|---:|
| Starting position | 8,902 | 197,281 |
| Kiwipete | 97,862 | 4,085,603 |
| Position 3 | 2,812 | 43,238 |
| Position 4 | 9,467 | 422,333 |
| Position 4 mirrored | 9,467 | 422,333 |
| Position 5 | 62,379 | 2,103,487 |
| Position 6 | 89,890 | 3,894,594 |
| Checkmate | 0 | 0 |
| Stalemate | 0 | 0 |

Reference: [Chess Programming Wiki perft results](https://www.chessprogramming.org/Perft_Results).

The suite compares expected and actual node counts and verifies FEN
restoration after each call. Debug uses reduced depths for the larger
positions. Release checks all depth-four cases, totaling 11,168,869
leaf nodes. Both configurations passed with the corrected development
implementation on Linux; cross-platform integration remains pending.

## 22.3 Move Serialization and Perft Divide

Interfaces prepared during the perft development milestone:

| API | Description |
|---|---|
| `Move::toUCI() const` | Serializes source and destination in lowercase coordinate notation, appends a lowercase promotion character when needed, and uses 0000 for a null move. |
| `perftDivide(Position&, int, std::ostream&)` | Prints descendant counts for each legal root move and returns the total. Requires positive depth and preserves the position. |

Castling is serialized using the king's source and destination squares.
En passant and ordinary captures use normal source/destination notation.
The serializer does not include internal capture or special-move flags.
Local integration and testing of these interfaces remain pending.

# Implementation Conventions

## Coordinate System

- Square indices range from 0 through 63.
- A1 corresponds to the least significant bit.
- H8 corresponds to the most significant bit.
- Rank and file indices are zero-based.
- Displayed chess ranks are one-based.

## Input Validation

Functions that explicitly support invalid inputs return appropriate
sentinel values.

Internal operations requiring valid squares, colors, or pieces use
assertions to detect programming errors during development.

Assertions may be disabled in Release builds. Callers must therefore
respect the documented function preconditions.

## Compile-Time Evaluation

Small utility functions are implemented using `constexpr` where appropriate.

This permits:

- Compile-time mask generation.
- Compile-time correctness testing.
- Constant-expression evaluation.
- Header-based utility implementations.

Compile-time evaluation is required when these functions are used in
constant-expression contexts, but ordinary runtime calls are also supported.

## Memory and Integer Types

- Bitboards use unsigned 64-bit integers.
- Core enumerations use fixed-width 8-bit underlying types.
- Directions use a signed underlying type to support negative offsets.
- Bitwise shifts use appropriately sized unsigned operands.
- Mutable bitboard utilities accept references.
- Non-mutating bitboard utilities generally accept values.

## Testing

The implemented utility modules are validated through compile-time assertions,
exhaustive tests over small input domains, and independent reference
implementations.

| Test File | Responsibility |
|---|---|
| `tests/test_types.cpp` | Type encodings, coordinate conversion, and piece utilities. |
| `tests/test_constants.cpp` | Board masks, mask generation, constants, and direction offsets. |
| `tests/test_bitboard.cpp` | Bit manipulation, population counting, directional shifts, fill operations, bit scanning, isolation, extraction, reconstruction, and predicate validation |
| `tests/test_board.cpp` | Board representation, piece accessors, occupancy, mutation, consistency, copying, exhaustive movement testing, and randomized differential testing. |
| `tests/test_position.cpp` | Position initialization, game-state access and mutation, castling rights, en passant state, copying, resetting, and state independence. |
| `tests/test_attacks.cpp` | Attack generation, alternative algorithms, lookup tables, boundary tests, differential testing, and unified dispatch. |
| `tests/test_movegen.cpp` | MoveList, pawn and non-pawn generation, castling, make/unmake, and randomized restoration tests. |
| `tests/test_perft.cpp` | Published node counts, terminal positions, and recursive state restoration. |

Runtime visualization is used to verify bitboard display output.

Independent coordinate-based reference implementations are used to validate
optimized directional shifts and fill operations.

---
