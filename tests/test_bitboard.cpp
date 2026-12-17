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