#include "engine/core/bitboard.hpp"
#include <bit>

using namespace chess;

// Test single-square mask generation

constexpr bool checkSquareMasks() {
    for (int i = 0; i < BOARD_SIZE; ++i) {
        Square square = static_cast<Square>(i);
        Bitboard mask = squareMask(square);

        if (std::popcount(mask) != 1)
            return false;

        if (std::countr_zero(mask) != i)
            return false;

        if (mask != (rankMask(rankOf(square)) &
                     fileMask(fileOf(square))))
            return false;
    }

    return true;
}

// Test that every square mask is unique


constexpr bool checkSquareMaskOverlap() {
    for (int i = 0; i < BOARD_SIZE; ++i) {
        for (int j = 0; j < BOARD_SIZE; ++j) {
            if (i == j)
                continue;

            Bitboard a = squareMask(static_cast<Square>(i));
            Bitboard b = squareMask(static_cast<Square>(j));

            if ((a & b) != EMPTY_BOARD)
                return false;
        }
    }

    return true;
}

// Test getBit()

constexpr bool checkGetBit() {
    for (int i = 0; i < BOARD_SIZE; ++i) {
        Bitboard board = Bitboard{1} << i;

        for (int j = 0; j < BOARD_SIZE; ++j) {
            Square square = static_cast<Square>(j);

            if (getBit(board, square) != (i == j))
                return false;
        }
    }

    return true;
}

// Test setBit()

constexpr bool checkSetBit() {
    Bitboard board = EMPTY_BOARD;

    for (int i = 0; i < BOARD_SIZE; ++i) {
        Square square = static_cast<Square>(i);

        setBit(board, square);

        if (!getBit(board, square))
            return false;

        if (std::popcount(board) != i + 1)
            return false;

        Bitboard previous = board;

        setBit(board, square);

        if (board != previous)
            return false;
    }

    return board == FULL_BOARD;
}

// Test clearBit()

constexpr bool checkClearBit() {
    Bitboard board = FULL_BOARD;

    for (int i = 0; i < BOARD_SIZE; ++i) {
        Square square = static_cast<Square>(i);

        clearBit(board, square);

        if (getBit(board, square))
            return false;

        if (std::popcount(board) != BOARD_SIZE - i - 1)
            return false;

        Bitboard previous = board;

        clearBit(board, square);

        if (board != previous)
            return false;
    }

    return board == EMPTY_BOARD;
}

// Test toggleBit()

constexpr bool checkToggleBit() {
    Bitboard board = EMPTY_BOARD;

    for (int i = 0; i < BOARD_SIZE; ++i) {
        Square square = static_cast<Square>(i);

        toggleBit(board, square);

        if (!getBit(board, square))
            return false;

        if (std::popcount(board) != i + 1)
            return false;
    }

    if (board != FULL_BOARD)
        return false;

    for (int i = 0; i < BOARD_SIZE; ++i) {
        Square square = static_cast<Square>(i);

        toggleBit(board, square);

        if (getBit(board, square))
            return false;

        if (std::popcount(board) != BOARD_SIZE - i - 1)
            return false;
    }

    return board == EMPTY_BOARD;
}

// Test operations on existing bitboards

constexpr bool checkBitManipulation() {
    constexpr Bitboard boards[] = {
        EMPTY_BOARD,
        FULL_BOARD,
        CENTER,
        EXTENDED_CENTER,
        CORNERS,
        BOARD_EDGES,
        LIGHT_SQUARES,
        DARK_SQUARES,
        RANK_1,
        RANK_8,
        FILE_A,
        FILE_H,
        WHITE_HALF,
        BLACK_HALF,
        QUEENSIDE,
        KINGSIDE,
        0x123456789ABCDEF0ULL,
        0xFEDCBA9876543210ULL
    };

    for (Bitboard original : boards) {
        for (int i = 0; i < BOARD_SIZE; ++i) {
            Square square = static_cast<Square>(i);
            Bitboard board = original;
            Bitboard mask = Bitboard{1} << i;

            bool originallySet = (original & mask) != 0;

            // Set

            setBit(board, square);

            if (board != (original | mask))
                return false;

            // Clear

            board = original;

            clearBit(board, square);

            if (board != (original & ~mask))
                return false;

            // Toggle

            board = original;

            toggleBit(board, square);

            if (getBit(board, square) == originallySet)
                return false;

            // Verify other bits were not changed

            if ((board & ~mask) != (original & ~mask))
                return false;

            // Toggle twice restores the original

            toggleBit(board, square);

            if (board != original)
                return false;
        }
    }

    return true;
}

// Test population count on known masks

constexpr bool checkPopulationCounts() {
    constexpr Bitboard boards[] = {
        EMPTY_BOARD,
        FULL_BOARD,
        RANK_1,
        RANK_2,
        FILE_A,
        FILE_H,
        CENTER,
        EXTENDED_CENTER,
        CORNERS,
        BOARD_EDGES,
        LIGHT_SQUARES,
        DARK_SQUARES,
        WHITE_HALF,
        BLACK_HALF,
        QUEENSIDE,
        KINGSIDE
    };

    constexpr int expected[] = {
        0, 64, 8, 8, 8, 8,
        4, 16, 4, 28,
        32, 32, 32, 32, 32, 32
    };

    for (int i = 0; i < 16; ++i) {
        if (countBitsNaive(boards[i]) != expected[i])
            return false;

        if (countBitsKernighan(boards[i]) != expected[i])
            return false;

        if (countBits(boards[i]) != expected[i])
            return false;
    }

    return true;
}

// Test every possible population count from 0 to 64

constexpr bool checkAllPopulationCounts() {
    Bitboard board = EMPTY_BOARD;

    for (int i = 0; i <= BOARD_SIZE; ++i) {
        if (countBitsNaive(board) != i)
            return false;

        if (countBitsKernighan(board) != i)
            return false;

        if (countBits(board) != i)
            return false;

        if (i < BOARD_SIZE)
            board |= Bitboard{1} << i;
    }

    return true;
}

// Test population count at every individual bit position

constexpr bool checkSingleBitCounts() {
    for (int i = 0; i < BOARD_SIZE; ++i) {
        Bitboard board = Bitboard{1} << i;

        if (countBitsNaive(board) != 1)
            return false;

        if (countBitsKernighan(board) != 1)
            return false;

        if (countBits(board) != 1)
            return false;

        board = ~board;

        if (countBitsNaive(board) != 63)
            return false;

        if (countBitsKernighan(board) != 63)
            return false;

        if (countBits(board) != 63)
            return false;
    }

    return true;
}

// Test pseudorandom bitboards using xorshift64

constexpr bool checkRandomPopulationCounts() {
    Bitboard board = 0x123456789ABCDEF0ULL;

    for (int i = 0; i < 1024; ++i) {
        board ^= board << 13;
        board ^= board >> 7;
        board ^= board << 17;

        int expected = std::popcount(board);

        if (countBitsNaive(board) != expected)
            return false;

        if (countBitsKernighan(board) != expected)
            return false;

        if (countBits(board) != expected)
            return false;
    }

    return true;
}

// Explicit 32-bit boundary tests

static_assert(squareMask(A1) == 0x0000000000000001ULL);
static_assert(squareMask(H4) == 0x0000000080000000ULL);
static_assert(squareMask(A5) == 0x0000000100000000ULL);
static_assert(squareMask(H8) == 0x8000000000000000ULL);

// Execute compile-time tests

static_assert(checkSquareMasks(), 
              "Square mask generation failed");

static_assert(checkSquareMaskOverlap(), 
              "Square masks overlap");

static_assert(checkGetBit(), 
              "getBit failed");

static_assert(checkSetBit(), 
              "setBit failed");

static_assert(checkClearBit(), 
              "clearBit failed");

static_assert(checkToggleBit(), 
              "toggleBit failed");

static_assert(checkBitManipulation(), 
              "Bit manipulation failed");

static_assert(checkPopulationCounts(), 
              "Population count failed");

static_assert(checkAllPopulationCounts(), 
              "Population count range test failed");

static_assert(checkSingleBitCounts(), 
              "Single-bit population count failed");

static_assert(checkRandomPopulationCounts(), 
              "Random population count failed");

// Directional shifting and fill tests

constexpr Direction testDirections[] = {
    N, S, E, W, NE, NW, SE, SW
};

constexpr Bitboard shiftTestBoards[] = {
    EMPTY_BOARD,
    FULL_BOARD,
    CORNERS,
    CENTER,
    EXTENDED_CENTER,
    BOARD_EDGES,
    LIGHT_SQUARES,
    DARK_SQUARES,
    WHITE_HALF,
    BLACK_HALF,
    QUEENSIDE,
    KINGSIDE,
    RANK_1,
    RANK_8,
    FILE_A,
    FILE_H,
    0x123456789ABCDEF0ULL,
    0xFEDCBA9876543210ULL
};

// Independent reference implementation using coordinates

constexpr Bitboard referenceShift(Bitboard board,
                                  Direction direction) {
    int dr = 0;
    int df = 0;

    switch (direction) {
        case N:   dr =  1; df =  0; break;
        case S:   dr = -1; df =  0; break;
        case E:   dr =  0; df =  1; break;
        case W:   dr =  0; df = -1; break;
        case NE:  dr =  1; df =  1; break;
        case NW:  dr =  1; df = -1; break;
        case SE:  dr = -1; df =  1; break;
        case SW:  dr = -1; df = -1; break;
        default: return EMPTY_BOARD;
    }

    Bitboard result = EMPTY_BOARD;

    for (int i = 0; i < BOARD_SIZE; ++i) {
        if (!(board & (Bitboard{1} << i)))
            continue;

        int rank = i / NUM_FILES + dr;
        int file = i % NUM_FILES + df;

        if (rank >= 0 && rank < NUM_RANKS &&
            file >= 0 && file < NUM_FILES) {
            result |= Bitboard{1} << (rank * NUM_FILES + file);
        }
    }

    return result;
}

// Test all eight individual directional functions

constexpr bool checkIndividualShifts() {
    for (int i = 0; i < BOARD_SIZE; ++i) {
        Bitboard board = Bitboard{1} << i;

        if (shiftNorth(board) != referenceShift(board, N))
            return false;

        if (shiftSouth(board) != referenceShift(board, S))
            return false;

        if (shiftEast(board) != referenceShift(board, E))
            return false;

        if (shiftWest(board) != referenceShift(board, W))
            return false;

        if (shiftNorthEast(board) != referenceShift(board, NE))
            return false;

        if (shiftNorthWest(board) != referenceShift(board, NW))
            return false;

        if (shiftSouthEast(board) != referenceShift(board, SE))
            return false;

        if (shiftSouthWest(board) != referenceShift(board, SW))
            return false;
    }

    return true;
}

// Test generic shift on all 512 square-direction combinations

constexpr bool checkGenericShifts() {
    for (int i = 0; i < BOARD_SIZE; ++i) {
        Bitboard board = Bitboard{1} << i;

        for (Direction direction : testDirections) {
            if (shift(board, direction) !=
                referenceShift(board, direction))
                return false;
        }
    }

    return true;
}

// Test templated shift on all 512 square-direction combinations

constexpr bool checkTemplateShifts() {
    for (int i = 0; i < BOARD_SIZE; ++i) {
        Bitboard board = Bitboard{1} << i;

        if (shift<N>(board) != referenceShift(board, N))
            return false;

        if (shift<S>(board) != referenceShift(board, S))
            return false;

        if (shift<E>(board) != referenceShift(board, E))
            return false;

        if (shift<W>(board) != referenceShift(board, W))
            return false;

        if (shift<NE>(board) != referenceShift(board, NE))
            return false;

        if (shift<NW>(board) != referenceShift(board, NW))
            return false;

        if (shift<SE>(board) != referenceShift(board, SE))
            return false;

        if (shift<SW>(board) != referenceShift(board, SW))
            return false;
    }

    return true;
}

// Test shifts on bitboards containing multiple set bits

constexpr bool checkMultiSquareShifts() {
    for (Bitboard board : shiftTestBoards) {
        for (Direction direction : testDirections) {
            if (shift(board, direction) !=
                referenceShift(board, direction))
                return false;
        }
    }

    return true;
}

// Test invalid runtime directions

constexpr bool checkInvalidDirections() {
    for (int i = -128; i <= 127; ++i) {
        Direction direction = static_cast<Direction>(i);

        bool valid = false;

        for (Direction d : testDirections) {
            if (direction == d) {
                valid = true;
                break;
            }
        }

        if (!valid && shift(FULL_BOARD, direction) != EMPTY_BOARD)
            return false;
    }

    return true;
}

// Test population count preservation

constexpr bool checkShiftPopulationCounts() {
    for (Bitboard board : shiftTestBoards) {
        for (Direction direction : testDirections) {
            Bitboard result = shift(board, direction);

            if (countBits(result) > countBits(board))
                return false;
        }
    }

    return true;
}

// Test distributive properties of directional shifts

constexpr bool checkShiftDistribution() {
    for (Bitboard a : shiftTestBoards) {
        for (Bitboard b : shiftTestBoards) {
            for (Direction direction : testDirections) {

                Bitboard shiftedA = shift(a, direction);
                Bitboard shiftedB = shift(b, direction);

                if (shift(a | b, direction) !=
                    (shiftedA | shiftedB))
                    return false;

                if (shift(a & b, direction) !=
                    (shiftedA & shiftedB))
                    return false;

                if (shift(a ^ b, direction) !=
                    (shiftedA ^ shiftedB))
                    return false;
            }
        }
    }

    return true;
}

// Test inverse shifts, accounting for discarded edge bits

constexpr bool checkInverseShifts() {
    for (Bitboard board : shiftTestBoards) {

        if (shift<S>(shift<N>(board)) !=
            (board & ~RANK_8))
            return false;

        if (shift<N>(shift<S>(board)) !=
            (board & ~RANK_1))
            return false;

        if (shift<W>(shift<E>(board)) !=
            (board & ~FILE_H))
            return false;

        if (shift<E>(shift<W>(board)) !=
            (board & ~FILE_A))
            return false;

        if (shift<SW>(shift<NE>(board)) !=
            (board & ~RANK_8 & ~FILE_H))
            return false;

        if (shift<SE>(shift<NW>(board)) !=
            (board & ~RANK_8 & ~FILE_A))
            return false;

        if (shift<NW>(shift<SE>(board)) !=
            (board & ~RANK_1 & ~FILE_H))
            return false;

        if (shift<NE>(shift<SW>(board)) !=
            (board & ~RANK_1 & ~FILE_A))
            return false;
    }

    return true;
}

// Test pseudorandom bitboards

constexpr bool checkRandomShifts() {
    Bitboard board = 0x123456789ABCDEF0ULL;

    for (int i = 0; i < 128; ++i) {
        board ^= board << 13;
        board ^= board >> 7;
        board ^= board << 17;

        for (Direction direction : testDirections) {
            if (shift(board, direction) !=
                referenceShift(board, direction))
                return false;
        }
    }

    return true;
}

// Independent reference implementation of north fill

constexpr Bitboard referenceNorthFill(Bitboard board) {
    Bitboard result = EMPTY_BOARD;

    for (int i = 0; i < BOARD_SIZE; ++i) {
        if (!(board & (Bitboard{1} << i)))
            continue;

        int rank = i / NUM_FILES;
        int file = i % NUM_FILES;

        for (int r = rank; r < NUM_RANKS; ++r) {
            result |= Bitboard{1} << (r * NUM_FILES + file);
        }
    }

    return result;
}

// Independent reference implementation of south fill

constexpr Bitboard referenceSouthFill(Bitboard board) {
    Bitboard result = EMPTY_BOARD;

    for (int i = 0; i < BOARD_SIZE; ++i) {
        if (!(board & (Bitboard{1} << i)))
            continue;

        int rank = i / NUM_FILES;
        int file = i % NUM_FILES;

        for (int r = rank; r >= 0; --r) {
            result |= Bitboard{1} << (r * NUM_FILES + file);
        }
    }

    return result;
}

// Test fill operations from every individual square

constexpr bool checkSingleSquareFills() {
    for (int i = 0; i < BOARD_SIZE; ++i) {
        Bitboard board = Bitboard{1} << i;

        if (northFill(board) != referenceNorthFill(board))
            return false;

        if (southFill(board) != referenceSouthFill(board))
            return false;

        int rank = i / NUM_FILES;

        if (countBits(northFill(board)) != NUM_RANKS - rank)
            return false;

        if (countBits(southFill(board)) != rank + 1)
            return false;
    }

    return true;
}

// Test fills on multi-square bitboards

constexpr bool checkMultiSquareFills() {
    for (Bitboard board : shiftTestBoards) {
        if (northFill(board) != referenceNorthFill(board))
            return false;

        if (southFill(board) != referenceSouthFill(board))
            return false;
    }

    return true;
}

// Test mathematical properties of fill operations

constexpr bool checkFillProperties() {
    for (Bitboard board : shiftTestBoards) {

        Bitboard north = northFill(board);
        Bitboard south = southFill(board);

        // Original bits must be preserved

        if ((north & board) != board)
            return false;

        if ((south & board) != board)
            return false;

        // Population count must not decrease

        if (countBits(north) < countBits(board))
            return false;

        if (countBits(south) < countBits(board))
            return false;

        // Fill operations must be idempotent

        if (northFill(north) != north)
            return false;

        if (southFill(south) != south)
            return false;

        // No remaining unfilled squares in the direction

        if ((shiftNorth(north) & ~north) != EMPTY_BOARD)
            return false;

        if ((shiftSouth(south) & ~south) != EMPTY_BOARD)
            return false;

        // Filling in both directions must cover every occupied file

        Bitboard expected = EMPTY_BOARD;

        for (int file = 0; file < NUM_FILES; ++file) {
            if (board & fileMask(file))
                expected |= fileMask(file);
        }

        if (northFill(southFill(board)) != expected)
            return false;

        if (southFill(northFill(board)) != expected)
            return false;
    }

    return true;
}

// Test fill distribution over union

constexpr bool checkFillDistribution() {
    for (Bitboard a : shiftTestBoards) {
        for (Bitboard b : shiftTestBoards) {

            if (northFill(a | b) !=
                (northFill(a) | northFill(b)))
                return false;

            if (southFill(a | b) !=
                (southFill(a) | southFill(b)))
                return false;
        }
    }

    return true;
}

// Explicit directional boundary tests

static_assert(shiftNorth(RANK_8) == EMPTY_BOARD);
static_assert(shiftSouth(RANK_1) == EMPTY_BOARD);

static_assert(shiftEast(FILE_H) == EMPTY_BOARD);
static_assert(shiftWest(FILE_A) == EMPTY_BOARD);

static_assert(shiftNorthEast(FILE_H | RANK_8) == EMPTY_BOARD);
static_assert(shiftNorthWest(FILE_A | RANK_8) == EMPTY_BOARD);

static_assert(shiftSouthEast(FILE_H | RANK_1) == EMPTY_BOARD);
static_assert(shiftSouthWest(FILE_A | RANK_1) == EMPTY_BOARD);

// Known directional results

static_assert(shift<N>(squareMask(A1)) == squareMask(A2));
static_assert(shift<E>(squareMask(A1)) == squareMask(B1));
static_assert(shift<NE>(squareMask(A1)) == squareMask(B2));

static_assert(shift<S>(squareMask(H8)) == squareMask(H7));
static_assert(shift<W>(squareMask(H8)) == squareMask(G8));
static_assert(shift<SW>(squareMask(H8)) == squareMask(G7));

static_assert(shift<N>(RANK_2) == RANK_3);
static_assert(shift<S>(RANK_7) == RANK_6);

static_assert(shift<E>(FILE_A) == FILE_B);
static_assert(shift<W>(FILE_H) == FILE_G);

// Full board tests

static_assert(shift<N>(FULL_BOARD) == (FULL_BOARD & ~RANK_1));
static_assert(shift<S>(FULL_BOARD) == (FULL_BOARD & ~RANK_8));
static_assert(shift<E>(FULL_BOARD) == (FULL_BOARD & ~FILE_A));
static_assert(shift<W>(FULL_BOARD) == (FULL_BOARD & ~FILE_H));

static_assert(countBits(shift<NE>(FULL_BOARD)) == 49);
static_assert(countBits(shift<NW>(FULL_BOARD)) == 49);
static_assert(countBits(shift<SE>(FULL_BOARD)) == 49);
static_assert(countBits(shift<SW>(FULL_BOARD)) == 49);

// Known fill results

static_assert(northFill(EMPTY_BOARD) == EMPTY_BOARD);
static_assert(southFill(EMPTY_BOARD) == EMPTY_BOARD);

static_assert(northFill(FULL_BOARD) == FULL_BOARD);
static_assert(southFill(FULL_BOARD) == FULL_BOARD);

static_assert(northFill(RANK_1) == FULL_BOARD);
static_assert(southFill(RANK_8) == FULL_BOARD);

static_assert(northFill(RANK_8) == RANK_8);
static_assert(southFill(RANK_1) == RANK_1);

static_assert(northFill(squareMask(A1)) == FILE_A);
static_assert(southFill(squareMask(H8)) == FILE_H);

static_assert(northFill(CORNERS) == (FILE_A | FILE_H));
static_assert(southFill(CORNERS) == (FILE_A | FILE_H));

static_assert(countBits(northFill(squareMask(D3))) == 6);
static_assert(countBits(southFill(squareMask(D3))) == 3);

static_assert(northFill(FILE_A) == FILE_A);
static_assert(southFill(FILE_H) == FILE_H);

// Execute comprehensive compile-time tests

static_assert(checkIndividualShifts(),
              "Individual directional shift failed");

static_assert(checkGenericShifts(),
              "Generic directional shift failed");

static_assert(checkTemplateShifts(),
              "Templated directional shift failed");

static_assert(checkMultiSquareShifts(),
              "Multi-square directional shift failed");

static_assert(checkInvalidDirections(),
              "Invalid direction handling failed");

static_assert(checkShiftPopulationCounts(),
              "Shift incorrectly increased population count");

static_assert(checkShiftDistribution(),
              "Shift distributive property failed");

static_assert(checkInverseShifts(),
              "Inverse shift property failed");

static_assert(checkRandomShifts(),
              "Random directional shift failed");

static_assert(checkSingleSquareFills(),
              "Single-square fill failed");

static_assert(checkMultiSquareFills(),
              "Multi-square fill failed");

static_assert(checkFillProperties(),
              "Fill mathematical property failed");

static_assert(checkFillDistribution(),
              "Fill distributive property failed");