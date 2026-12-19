#include "engine/constants.hpp"
#include <bit>
#include <limits>

using namespace chess;

// General engine constants

static_assert(BOARD_SIZE == 64);
static_assert(NUM_FILES == 8);
static_assert(NUM_RANKS == 8);
static_assert(NUM_COLORS == 2);
static_assert(NUM_PIECE_TYPES == 6);
static_assert(NUM_PIECES == 12);
static_assert(MAX_MOVES == 256);
static_assert(MAX_PLY == 128);
static_assert(MATE_SCORE == 30000);
static_assert(INFINITY_SCORE == 32000);

static_assert(BOARD_SIZE == NUM_FILES * NUM_RANKS);
static_assert(NUM_PIECES == NUM_COLORS * NUM_PIECE_TYPES);
static_assert(INFINITY_SCORE > MATE_SCORE);

// Fundamental masks

static_assert(EMPTY_BOARD == 0);
static_assert(FULL_BOARD == 0xFFFFFFFFFFFFFFFFULL);
static_assert(FULL_BOARD == ~EMPTY_BOARD);

// Rank and file constants

constexpr Bitboard rankConstants[8] = {
    RANK_1, RANK_2, RANK_3, RANK_4,
    RANK_5, RANK_6, RANK_7, RANK_8
};

constexpr Bitboard fileConstants[8] = {
    FILE_A, FILE_B, FILE_C, FILE_D,
    FILE_E, FILE_F, FILE_G, FILE_H
};

// Verify named constants against generation functions

constexpr bool checkNamedMasks() {
    for (int i = 0; i < 8; ++i) {
        if (rankConstants[i] != rankMask(i))
            return false;

        if (fileConstants[i] != fileMask(i))
            return false;
    }

    return true;
}

// Verify number of set bits

constexpr bool checkMaskSizes() {
    for (int i = 0; i < 8; ++i) {
        if (std::popcount(rankMask(i)) != 8)
            return false;

        if (std::popcount(fileMask(i)) != 8)
            return false;
    }

    return true;
}

// Verify invalid inputs

constexpr bool checkInvalidMasks() {
    for (int i = -64; i <= 64; ++i) {
        if (i >= 0 && i < 8)
            continue;

        if (rankMask(i) != EMPTY_BOARD)
            return false;

        if (fileMask(i) != EMPTY_BOARD)
            return false;
    }

    return true;
}

static_assert(rankMask(std::numeric_limits<int>::min()) == EMPTY_BOARD);
static_assert(rankMask(std::numeric_limits<int>::max()) == EMPTY_BOARD);
static_assert(fileMask(std::numeric_limits<int>::min()) == EMPTY_BOARD);
static_assert(fileMask(std::numeric_limits<int>::max()) == EMPTY_BOARD);

// Verify that different ranks and files never overlap

constexpr bool checkMaskOverlap() {
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            if (i == j)
                continue;

            if ((rankMask(i) & rankMask(j)) != EMPTY_BOARD)
                return false;

            if ((fileMask(i) & fileMask(j)) != EMPTY_BOARD)
                return false;
        }
    }

    return true;
}

// Verify that all ranks and files cover the entire board

constexpr bool checkMaskCoverage() {
    Bitboard ranks = EMPTY_BOARD;
    Bitboard files = EMPTY_BOARD;

    for (int i = 0; i < 8; ++i) {
        ranks |= rankMask(i);
        files |= fileMask(i);
    }

    return ranks == FULL_BOARD && files == FULL_BOARD;
}

// Verify every rank-file intersection

constexpr bool checkMaskIntersections() {
    for (int rank = 0; rank < 8; ++rank) {
        for (int file = 0; file < 8; ++file) {
            Square square = makeSquare(rank, file);

            Bitboard expected = Bitboard{1} << square;
            Bitboard intersection = rankMask(rank) & fileMask(file);

            if (intersection != expected)
                return false;

            if (std::popcount(intersection) != 1)
                return false;
        }
    }

    return true;
}

// Verify exact rank and file membership

constexpr bool checkMaskMembership() {
    for (int square = 0; square < 64; ++square) {
        Bitboard bit = Bitboard{1} << square;

        int rank = square / 8;
        int file = square % 8;

        for (int i = 0; i < 8; ++i) {
            if (((rankMask(i) & bit) != 0) != (rank == i))
                return false;

            if (((fileMask(i) & bit) != 0) != (file == i))
                return false;
        }
    }

    return true;
}

// Verify board region membership for every square

constexpr bool checkBoardRegions() {
    for (int square = 0; square < 64; ++square) {
        Bitboard bit = Bitboard{1} << square;

        int rank = square / 8;
        int file = square % 8;

        bool edgeRank = rank == 0 || rank == 7;
        bool edgeFile = file == 0 || file == 7;

        bool corner = edgeRank && edgeFile;
        bool edge = edgeRank || edgeFile;

        bool center =
            rank >= 3 && rank <= 4 &&
            file >= 3 && file <= 4;

        bool extendedCenter =
            rank >= 2 && rank <= 5 &&
            file >= 2 && file <= 5;

        bool light = (rank + file) % 2 == 1;
        bool dark = !light;

        bool queenside = file < 4;
        bool kingside = file >= 4;

        bool whiteHalf = rank < 4;
        bool blackHalf = rank >= 4;

        if (((CORNERS & bit) != 0) != corner)
            return false;

        if (((CENTER & bit) != 0) != center)
            return false;

        if (((EXTENDED_CENTER & bit) != 0) != extendedCenter)
            return false;

        if (((BOARD_EDGES & bit) != 0) != edge)
            return false;

        if (((LIGHT_SQUARES & bit) != 0) != light)
            return false;

        if (((DARK_SQUARES & bit) != 0) != dark)
            return false;

        if (((QUEENSIDE & bit) != 0) != queenside)
            return false;

        if (((KINGSIDE & bit) != 0) != kingside)
            return false;

        if (((WHITE_HALF & bit) != 0) != whiteHalf)
            return false;

        if (((BLACK_HALF & bit) != 0) != blackHalf)
            return false;

        if ((FULL_BOARD & bit) == 0)
            return false;

        if ((EMPTY_BOARD & bit) != 0)
            return false;
    }

    return true;
}

// Verify direction offsets

constexpr bool checkDirections() {
    for (int rank = 1; rank < 7; ++rank) {
        for (int file = 1; file < 7; ++file) {
            Square square = makeSquare(rank, file);

            if (square + N != makeSquare(rank + 1, file))
                return false;

            if (square + S != makeSquare(rank - 1, file))
                return false;

            if (square + E != makeSquare(rank, file + 1))
                return false;

            if (square + W != makeSquare(rank, file - 1))
                return false;

            if (square + NE != makeSquare(rank + 1, file + 1))
                return false;

            if (square + NW != makeSquare(rank + 1, file - 1))
                return false;

            if (square + SE != makeSquare(rank - 1, file + 1))
                return false;

            if (square + SW != makeSquare(rank - 1, file - 1))
                return false;
        }
    }

    return true;
}

// Execute exhaustive compile-time tests

static_assert(checkNamedMasks(), "Named mask mismatch");
static_assert(checkMaskSizes(), "Incorrect mask size");
static_assert(checkInvalidMasks(), "Invalid mask input handling failed");
static_assert(checkMaskOverlap(), "Unexpected mask overlap");
static_assert(checkMaskCoverage(), "Incomplete board coverage");
static_assert(checkMaskIntersections(), "Incorrect rank-file intersection");
static_assert(checkMaskMembership(), "Incorrect mask membership");
static_assert(checkBoardRegions(), "Incorrect board region");
static_assert(checkDirections(), "Incorrect direction offset");

// Board region sizes

static_assert(std::popcount(CORNERS) == 4);
static_assert(std::popcount(CENTER) == 4);
static_assert(std::popcount(EXTENDED_CENTER) == 16);
static_assert(std::popcount(BOARD_EDGES) == 28);
static_assert(std::popcount(LIGHT_SQUARES) == 32);
static_assert(std::popcount(DARK_SQUARES) == 32);
static_assert(std::popcount(QUEENSIDE) == 32);
static_assert(std::popcount(KINGSIDE) == 32);
static_assert(std::popcount(WHITE_HALF) == 32);
static_assert(std::popcount(BLACK_HALF) == 32);
static_assert(std::popcount(FULL_BOARD) == 64);
static_assert(std::popcount(EMPTY_BOARD) == 0);

// Complementary masks

static_assert((LIGHT_SQUARES & DARK_SQUARES) == EMPTY_BOARD);
static_assert((LIGHT_SQUARES | DARK_SQUARES) == FULL_BOARD);

static_assert((QUEENSIDE & KINGSIDE) == EMPTY_BOARD);
static_assert((QUEENSIDE | KINGSIDE) == FULL_BOARD);

static_assert((WHITE_HALF & BLACK_HALF) == EMPTY_BOARD);
static_assert((WHITE_HALF | BLACK_HALF) == FULL_BOARD);

// Subset relationships

static_assert((CORNERS & BOARD_EDGES) == CORNERS);
static_assert((CENTER & EXTENDED_CENTER) == CENTER);
static_assert((CENTER & BOARD_EDGES) == EMPTY_BOARD);
static_assert((EXTENDED_CENTER & BOARD_EDGES) == EMPTY_BOARD);

// Direction relationships

static_assert(N == 8);
static_assert(S == -8);
static_assert(E == 1);
static_assert(W == -1);

static_assert(NE == 9);
static_assert(NW == 7);
static_assert(SE == -7);
static_assert(SW == -9);

static_assert(N + S == 0);
static_assert(E + W == 0);
static_assert(NE + SW == 0);
static_assert(NW + SE == 0);

static_assert(sizeof(Direction) == 1);