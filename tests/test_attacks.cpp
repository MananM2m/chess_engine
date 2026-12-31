#include "engine/core/attacks.hpp"
#include "engine/core/magics.hpp"

#include <iostream>
#include <random>
#include <stdexcept>

namespace {

using namespace chess;

void requireAttack(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}


// Independent coordinate-based reference implementation

constexpr Bitboard referencePawnAttacks(
    Color color,
    Square square
) noexcept {
    const int rank = rankOf(square);
    const int file = fileOf(square);

    const int targetRank = rank + (color == WHITE ? 1 : -1);

    Bitboard attacks = EMPTY_BOARD;

    if (targetRank < 0 || targetRank >= NUM_RANKS) {
        return EMPTY_BOARD;
    }

    for (int offset : {-1, 1}) {
        const int targetFile = file + offset;

        if (targetFile >= 0 && targetFile < NUM_FILES) {
            const int index = targetRank * 8 + targetFile;

            attacks |= Bitboard{1} << index;
        }
    }

    return attacks;
}


// Independent bulk attack reference

constexpr Bitboard referencePawnAttacks(
    Color color,
    Bitboard pawns
) noexcept {
    Bitboard attacks = EMPTY_BOARD;

    for (int i = 0; i < BOARD_SIZE; ++i) {
        if (pawns & (Bitboard{1} << i)) {
            attacks |= referencePawnAttacks(
                color,
                static_cast<Square>(i)
            );
        }
    }

    return attacks;
}


// Basic attacks

static_assert(
    pawnAttacks(WHITE, E4) ==
    (squareMask(D5) | squareMask(F5))
);

static_assert(
    pawnAttacks(BLACK, E4) ==
    (squareMask(D3) | squareMask(F3))
);


// File boundaries

static_assert(
    pawnAttacks(WHITE, A2) == squareMask(B3)
);

static_assert(
    pawnAttacks(WHITE, H2) == squareMask(G3)
);

static_assert(
    pawnAttacks(BLACK, A7) == squareMask(B6)
);

static_assert(
    pawnAttacks(BLACK, H7) == squareMask(G6)
);


// Rank boundaries

static_assert(pawnAttacks(WHITE, A8) == EMPTY_BOARD);
static_assert(pawnAttacks(WHITE, E8) == EMPTY_BOARD);
static_assert(pawnAttacks(WHITE, H8) == EMPTY_BOARD);

static_assert(pawnAttacks(BLACK, A1) == EMPTY_BOARD);
static_assert(pawnAttacks(BLACK, E1) == EMPTY_BOARD);
static_assert(pawnAttacks(BLACK, H1) == EMPTY_BOARD);


// Empty bitboards

static_assert(
    pawnAttacks(WHITE, EMPTY_BOARD) == EMPTY_BOARD
);

static_assert(
    pawnAttacks(BLACK, EMPTY_BOARD) == EMPTY_BOARD
);


// Starting pawn formations

static_assert(pawnAttacks(WHITE, RANK_2) == RANK_3);
static_assert(pawnAttacks(BLACK, RANK_7) == RANK_6);


// Full bitboards

static_assert(
    pawnAttacks(WHITE, FULL_BOARD) ==
    (FULL_BOARD & ~RANK_1)
);

static_assert(
    pawnAttacks(BLACK, FULL_BOARD) ==
    (FULL_BOARD & ~RANK_8)
);


// Multiple pawns attacking an overlapping square

static_assert(
    pawnAttacks(
        WHITE,
        squareMask(D4) | squareMask(F4)
    ) ==
    (squareMask(C5) |
     squareMask(E5) |
     squareMask(G5))
);


// Exhaustive single-pawn validation

constexpr bool testAllSinglePawnAttacks() {
    for (int c = 0; c < NUM_COLORS; ++c) {
        const Color color = static_cast<Color>(c);

        for (int s = 0; s < BOARD_SIZE; ++s) {
            const Square square = static_cast<Square>(s);

            const Bitboard expected =
                referencePawnAttacks(color, square);

            if (pawnAttacks(color, square) != expected)
                return false;

            if (pawnAttacks(color, squareMask(square)) != expected)
                return false;

            if (countBits(expected) > 2)
                return false;

            if (expected & squareMask(square))
                return false;
        }
    }

    return true;
}

static_assert(
    testAllSinglePawnAttacks(),
    "Exhaustive single-pawn attack validation failed"
);


// Exhaustive two-pawn attack validation

void testAllTwoPawnAttacks() {
    int checked = 0;

    for (int c = 0; c < NUM_COLORS; ++c) {
        const Color color = static_cast<Color>(c);

        for (int a = 0; a < BOARD_SIZE; ++a) {
            for (int b = a + 1; b < BOARD_SIZE; ++b) {
                const Square first = static_cast<Square>(a);
                const Square second = static_cast<Square>(b);

                const Bitboard pawns =
                    squareMask(first) | squareMask(second);

                const Bitboard expected =
                    referencePawnAttacks(color, first) |
                    referencePawnAttacks(color, second);

                requireAttack(
                    pawnAttacks(color, pawns) == expected,
                    "Two-pawn attack generation failed"
                );

                ++checked;
            }
        }
    }

    requireAttack(
        checked == 4032,
        "Incorrect two-pawn test count"
    );

    std::cout << "  Two-pawn combinations checked: "
              << checked << '\n';
}


// Randomized bulk attack validation

void testRandomPawnAttacks() {
    constexpr int ITERATIONS = 10000;

    std::mt19937_64 rng(42);

    for (int i = 0; i < ITERATIONS; ++i) {
        const Bitboard pawns = rng();

        for (int c = 0; c < NUM_COLORS; ++c) {
            const Color color = static_cast<Color>(c);

            const Bitboard expected =
                referencePawnAttacks(color, pawns);

            const Bitboard actual =
                pawnAttacks(color, pawns);

            if (actual != expected) {
                std::cerr
                    << "Random pawn attack test failed\n"
                    << "Color: " << c << '\n'
                    << "Input: " << pawns << '\n'
                    << "Expected: " << expected << '\n'
                    << "Actual: " << actual << '\n';

                throw std::runtime_error(
                    "Bulk pawn attack mismatch"
                );
            }
        }
    }

    std::cout << "  Random color-bitboard combinations checked: "
              << ITERATIONS * NUM_COLORS << '\n';
}


// Bulk attack union property

void testPawnAttackUnion() {
    constexpr int ITERATIONS = 10000;

    std::mt19937_64 rng(42);

    for (int i = 0; i < ITERATIONS; ++i) {
        const Bitboard a = rng();
        const Bitboard b = rng();

        for (int c = 0; c < NUM_COLORS; ++c) {
            const Color color = static_cast<Color>(c);

            requireAttack(
                pawnAttacks(color, a | b) ==
                (pawnAttacks(color, a) |
                 pawnAttacks(color, b)),
                "Pawn attack union property failed"
            );
        }
    }
}


// Reverse attack symmetry

constexpr bool testReversePawnAttacks() {
    for (int c = 0; c < NUM_COLORS; ++c) {
        const Color color = static_cast<Color>(c);

        for (int a = 0; a < BOARD_SIZE; ++a) {
            for (int b = 0; b < BOARD_SIZE; ++b) {
                const Square from = static_cast<Square>(a);
                const Square to = static_cast<Square>(b);

                const bool forward =
                    getBit(pawnAttacks(color, from), to);

                const bool reverse =
                    getBit(
                        pawnAttacks(oppositeColor(color), to),
                        from
                    );

                if (forward != reverse)
                    return false;
            }
        }
    }

    return true;
}

} // namespace


namespace {

using namespace chess;


// Independent coordinate-based reference

constexpr Bitboard referenceKnightAttacks(Square square) noexcept {
    constexpr int offsets[8][2] = {
        { 2,  1}, { 2, -1},
        {-2,  1}, {-2, -1},
        { 1,  2}, { 1, -2},
        {-1,  2}, {-1, -2}
    };

    const int rank = rankOf(square);
    const int file = fileOf(square);

    Bitboard attacks = EMPTY_BOARD;

    for (const auto& offset : offsets) {
        const int r = rank + offset[0];
        const int f = file + offset[1];

        if (r >= 0 && r < NUM_RANKS &&
            f >= 0 && f < NUM_FILES) {

            attacks |= Bitboard{1} << (r * 8 + f);
        }
    }

    return attacks;
}


// Bulk reference implementation

constexpr Bitboard referenceKnightAttacks(Bitboard knights) noexcept {
    Bitboard attacks = EMPTY_BOARD;

    for (int i = 0; i < BOARD_SIZE; ++i) {
        if (knights & (Bitboard{1} << i)) {
            attacks |= referenceKnightAttacks(
                static_cast<Square>(i)
            );
        }
    }

    return attacks;
}


// Corner attacks

static_assert(
    knightAttacks(A1) ==
    (squareMask(B3) | squareMask(C2))
);

static_assert(
    knightAttacks(H1) ==
    (squareMask(F2) | squareMask(G3))
);

static_assert(
    knightAttacks(A8) ==
    (squareMask(B6) | squareMask(C7))
);

static_assert(
    knightAttacks(H8) ==
    (squareMask(F7) | squareMask(G6))
);


// Edge and center attacks

static_assert(countBits(knightAttacks(B1)) == 3);
static_assert(countBits(knightAttacks(A4)) == 4);
static_assert(countBits(knightAttacks(B4)) == 6);
static_assert(countBits(knightAttacks(E4)) == 8);

static_assert(
    knightAttacks(E4) ==
    (squareMask(C3) | squareMask(C5) |
     squareMask(D2) | squareMask(D6) |
     squareMask(F2) | squareMask(F6) |
     squareMask(G3) | squareMask(G5))
);


// Empty and full bitboards

static_assert(knightAttacksComposed(EMPTY_BOARD) == EMPTY_BOARD);
static_assert(knightAttacksDirect(EMPTY_BOARD) == EMPTY_BOARD);

static_assert(knightAttacksComposed(FULL_BOARD) == FULL_BOARD);
static_assert(knightAttacksDirect(FULL_BOARD) == FULL_BOARD);


// Opposite square-color properties

static_assert(knightAttacks(LIGHT_SQUARES) == DARK_SQUARES);
static_assert(knightAttacks(DARK_SQUARES) == LIGHT_SQUARES);


// Exhaustive single-knight validation

constexpr bool testAllSingleKnightAttacks() {
    int totalAttacks = 0;

    for (int i = 0; i < BOARD_SIZE; ++i) {
        const Square square = static_cast<Square>(i);
        const Bitboard knight = squareMask(square);

        const Bitboard expected =
            referenceKnightAttacks(square);

        if (knightAttacksComposed(knight) != expected)
            return false;

        if (knightAttacksDirect(knight) != expected)
            return false;

        if (knightAttacks(knight) != expected)
            return false;

        if (knightAttacks(square) != expected)
            return false;

        if (expected & knight)
            return false;

        if (countBits(expected) > 8)
            return false;

        // Knights always attack opposite-colored squares.
        const Bitboard sameColor =
            (knight & LIGHT_SQUARES)
                ? LIGHT_SQUARES
                : DARK_SQUARES;

        if (expected & sameColor)
            return false;

        totalAttacks += countBits(expected);
    }

    return totalAttacks == 336;
}

static_assert(
    testAllSingleKnightAttacks(),
    "Exhaustive single-knight validation failed"
);


// Compare both algorithms against an independent reference

void verifyKnightAttacks(Bitboard knights) {
    const Bitboard expected =
        referenceKnightAttacks(knights);

    const Bitboard composed =
        knightAttacksComposed(knights);

    const Bitboard direct =
        knightAttacksDirect(knights);

    requireAttack(
        composed == expected,
        "Composed knight attack mismatch"
    );

    requireAttack(
        direct == expected,
        "Direct knight attack mismatch"
    );

    requireAttack(
        knightAttacks(knights) == expected,
        "Production knight attack mismatch"
    );
}


// Exhaustive two-knight combinations

void testAllTwoKnightAttacks() {
    int checked = 0;

    for (int a = 0; a < BOARD_SIZE; ++a) {
        for (int b = a + 1; b < BOARD_SIZE; ++b) {
            const Bitboard knights =
                (Bitboard{1} << a) |
                (Bitboard{1} << b);

            verifyKnightAttacks(knights);

            ++checked;
        }
    }

    requireAttack(
        checked == 2016,
        "Incorrect two-knight test count"
    );
}


// Randomized tests across different bit densities

void testRandomKnightAttacks() {
    constexpr int ITERATIONS = 10000;

    std::mt19937_64 rng(42);

    for (int i = 0; i < ITERATIONS; ++i) {
        const Bitboard a = rng();
        const Bitboard b = rng();
        const Bitboard c = rng();

        // Random, sparse, and dense inputs.
        verifyKnightAttacks(a);
        verifyKnightAttacks(a & b);
        verifyKnightAttacks(a & b & c);
        verifyKnightAttacks(a | b);
        verifyKnightAttacks(a | b | c);
    }
}


// Knight attack symmetry

void testKnightAttackSymmetry() {
    for (int a = 0; a < BOARD_SIZE; ++a) {
        for (int b = 0; b < BOARD_SIZE; ++b) {
            const Square from = static_cast<Square>(a);
            const Square to = static_cast<Square>(b);

            const bool forward =
                getBit(knightAttacks(from), to);

            const bool reverse =
                getBit(knightAttacks(to), from);

            requireAttack(
                forward == reverse,
                "Knight attack symmetry failed"
            );
        }
    }
}


// Union property

void testKnightAttackUnion() {
    constexpr int ITERATIONS = 10000;

    std::mt19937_64 rng(42);

    for (int i = 0; i < ITERATIONS; ++i) {
        const Bitboard a = rng();
        const Bitboard b = rng();

        requireAttack(
            knightAttacksComposed(a | b) ==
            (knightAttacksComposed(a) |
             knightAttacksComposed(b)),
            "Composed knight attack union failed"
        );

        requireAttack(
            knightAttacksDirect(a | b) ==
            (knightAttacksDirect(a) |
             knightAttacksDirect(b)),
            "Direct knight attack union failed"
        );
    }
}

} // namespace

namespace {

using namespace chess;


// Independent coordinate-based reference

constexpr Bitboard referenceKingAttacks(Square square) noexcept {
    const int rank = rankOf(square);
    const int file = fileOf(square);

    Bitboard attacks = EMPTY_BOARD;

    for (int dr = -1; dr <= 1; ++dr) {
        for (int df = -1; df <= 1; ++df) {
            if (dr == 0 && df == 0)
                continue;

            const int r = rank + dr;
            const int f = file + df;

            if (r >= 0 && r < NUM_RANKS &&
                f >= 0 && f < NUM_FILES) {

                attacks |= Bitboard{1} << (r * 8 + f);
            }
        }
    }

    return attacks;
}


// Independent bulk reference implementation

constexpr Bitboard referenceKingAttacks(Bitboard kings) noexcept {
    Bitboard attacks = EMPTY_BOARD;

    for (int i = 0; i < BOARD_SIZE; ++i) {
        if (kings & (Bitboard{1} << i)) {
            attacks |= referenceKingAttacks(
                static_cast<Square>(i)
            );
        }
    }

    return attacks;
}


// Corner squares

static_assert(
    kingAttacks(A1) ==
    (squareMask(A2) | squareMask(B1) | squareMask(B2))
);

static_assert(
    kingAttacks(H1) ==
    (squareMask(G1) | squareMask(G2) | squareMask(H2))
);

static_assert(
    kingAttacks(A8) ==
    (squareMask(A7) | squareMask(B7) | squareMask(B8))
);

static_assert(
    kingAttacks(H8) ==
    (squareMask(G8) | squareMask(G7) | squareMask(H7))
);


// Interior and edge squares

static_assert(countBits(kingAttacks(E4)) == 8);
static_assert(countBits(kingAttacks(E1)) == 5);
static_assert(countBits(kingAttacks(A4)) == 5);
static_assert(countBits(kingAttacks(H4)) == 5);

static_assert(
    kingAttacks(E4) ==
    (squareMask(D3) | squareMask(E3) | squareMask(F3) |
     squareMask(D4)                  | squareMask(F4) |
     squareMask(D5) | squareMask(E5) | squareMask(F5))
);


// Empty and full bitboards

static_assert(kingAttacksDirect(EMPTY_BOARD) == EMPTY_BOARD);
static_assert(kingAttacksGrouped(EMPTY_BOARD) == EMPTY_BOARD);

static_assert(kingAttacksDirect(FULL_BOARD) == FULL_BOARD);
static_assert(kingAttacksGrouped(FULL_BOARD) == FULL_BOARD);


// Adjacent input kings

constexpr Bitboard ADJACENT_KINGS =
    squareMask(D4) | squareMask(E4);

static_assert(
    (kingAttacksGrouped(ADJACENT_KINGS) & ADJACENT_KINGS)
    == ADJACENT_KINGS
);

static_assert(
    (kingAttacksDirect(ADJACENT_KINGS) & ADJACENT_KINGS)
    == ADJACENT_KINGS
);


// Exhaustive single-king validation

constexpr bool testAllSingleKingAttacks() {
    int totalAttacks = 0;
    int corners = 0;
    int edges = 0;
    int interior = 0;

    for (int i = 0; i < BOARD_SIZE; ++i) {
        const Square square = static_cast<Square>(i);
        const Bitboard king = squareMask(square);

        const Bitboard expected =
            referenceKingAttacks(square);

        if (kingAttacksDirect(king) != expected)
            return false;

        if (kingAttacksGrouped(king) != expected)
            return false;

        if (kingAttacks(square) != expected)
            return false;

        if (kingAttacks(king) != expected)
            return false;

        // A single king cannot attack its own square.
        if (expected & king)
            return false;

        const int count = countBits(expected);

        switch (count) {
            case 3:
                ++corners;
                break;

            case 5:
                ++edges;
                break;

            case 8:
                ++interior;
                break;

            default:
                return false;
        }

        totalAttacks += count;
    }

    return corners == 4 &&
           edges == 24 &&
           interior == 36 &&
           totalAttacks == 420;
}

static_assert(
    testAllSingleKingAttacks(),
    "Exhaustive single-king attack validation failed"
);


// Differential verification helper

void verifyKingAttacks(Bitboard kings) {
    const Bitboard expected =
        referenceKingAttacks(kings);

    requireAttack(
        kingAttacksDirect(kings) == expected,
        "Direct king attack mismatch"
    );

    requireAttack(
        kingAttacksGrouped(kings) == expected,
        "Grouped king attack mismatch"
    );

    requireAttack(
        kingAttacks(kings) == expected,
        "Production king attack mismatch"
    );
}


// Exhaustive two-king combinations

void testAllTwoKingAttacks() {
    int checked = 0;

    for (int a = 0; a < BOARD_SIZE; ++a) {
        for (int b = a + 1; b < BOARD_SIZE; ++b) {
            const Bitboard kings =
                (Bitboard{1} << a) |
                (Bitboard{1} << b);

            verifyKingAttacks(kings);

            ++checked;
        }
    }

    requireAttack(
        checked == 2016,
        "Incorrect two-king test count"
    );
}


// Randomized bulk attack tests

void testRandomKingAttacks() {
    constexpr int ITERATIONS = 10000;

    std::mt19937_64 rng(42);

    for (int i = 0; i < ITERATIONS; ++i) {
        const Bitboard a = rng();
        const Bitboard b = rng();
        const Bitboard c = rng();

        // Random, sparse, and dense bitboards.
        verifyKingAttacks(a);
        verifyKingAttacks(a & b);
        verifyKingAttacks(a & b & c);
        verifyKingAttacks(a | b);
        verifyKingAttacks(a | b | c);
    }
}


// Attack symmetry

void testKingAttackSymmetry() {
    for (int a = 0; a < BOARD_SIZE; ++a) {
        for (int b = 0; b < BOARD_SIZE; ++b) {
            const Square from = static_cast<Square>(a);
            const Square to = static_cast<Square>(b);

            const bool forward =
                getBit(kingAttacks(from), to);

            const bool reverse =
                getBit(kingAttacks(to), from);

            requireAttack(
                forward == reverse,
                "King attack symmetry failed"
            );
        }
    }
}


// Union property

void testKingAttackUnion() {
    constexpr int ITERATIONS = 10000;

    std::mt19937_64 rng(42);

    for (int i = 0; i < ITERATIONS; ++i) {
        const Bitboard a = rng();
        const Bitboard b = rng();

        requireAttack(
            kingAttacksDirect(a | b) ==
            (kingAttacksDirect(a) | kingAttacksDirect(b)),
            "Direct king attack union failed"
        );

        requireAttack(
            kingAttacksGrouped(a | b) ==
            (kingAttacksGrouped(a) | kingAttacksGrouped(b)),
            "Grouped king attack union failed"
        );
    }
}

} // namespace

static_assert(sizeof(AttackTable) == 512);
static_assert(sizeof(PawnAttackTable) == 1024);

constexpr bool testAttackTables() {
    for (int i = 0; i < BOARD_SIZE; ++i) {
        const Square square = static_cast<Square>(i);

        if (KNIGHT_ATTACKS[i] != referenceKnightAttacks(square))
            return false;

        if (KING_ATTACKS[i] != referenceKingAttacks(square))
            return false;

        for (int c = 0; c < NUM_COLORS; ++c) {
            const Color color = static_cast<Color>(c);

            if (PAWN_ATTACKS[c][i] !=
                referencePawnAttacks(color, square)) {
                return false;
            }
        }
    }

    return true;
}

static_assert(
    testAttackTables(),
    "Attack lookup table validation failed"
);

namespace {

using namespace chess;

struct RayDirection {
    Direction direction;
    int dr;
    int df;
};

constexpr RayDirection RAY_DIRECTIONS[] = {
    {N,   1,  0},
    {S,  -1,  0},
    {E,   0,  1},
    {W,   0, -1},
    {NE,  1,  1},
    {NW,  1, -1},
    {SE, -1,  1},
    {SW, -1, -1}
};


// Independent coordinate-based ray generation

constexpr Bitboard referenceRayAttacks(
    Square square,
    int dr,
    int df,
    Bitboard occupied
) noexcept {
    Bitboard attacks = EMPTY_BOARD;

    int rank = rankOf(square) + dr;
    int file = fileOf(square) + df;

    while (rank >= 0 && rank < NUM_RANKS &&
           file >= 0 && file < NUM_FILES) {

        const Bitboard target =
            Bitboard{1} << (rank * 8 + file);

        attacks |= target;

        if (target & occupied)
            break;

        rank += dr;
        file += df;
    }

    return attacks;
}


constexpr Bitboard referenceRookAttacks(
    Square square,
    Bitboard occupied
) noexcept {
    Bitboard attacks = EMPTY_BOARD;

    for (int i = 0; i < 4; ++i) {
        attacks |= referenceRayAttacks(
            square,
            RAY_DIRECTIONS[i].dr,
            RAY_DIRECTIONS[i].df,
            occupied
        );
    }

    return attacks;
}


constexpr Bitboard referenceBishopAttacks(
    Square square,
    Bitboard occupied
) noexcept {
    Bitboard attacks = EMPTY_BOARD;

    for (int i = 4; i < 8; ++i) {
        attacks |= referenceRayAttacks(
            square,
            RAY_DIRECTIONS[i].dr,
            RAY_DIRECTIONS[i].df,
            occupied
        );
    }

    return attacks;
}


constexpr Bitboard referenceQueenAttacks(
    Square square,
    Bitboard occupied
) noexcept {
    return referenceRookAttacks(square, occupied) |
           referenceBishopAttacks(square, occupied);
}

// Unobstructed rays

static_assert(
    rayAttacks(D4, N, EMPTY_BOARD) ==
    (squareMask(D5) | squareMask(D6) |
     squareMask(D7) | squareMask(D8))
);

static_assert(
    rayAttacks(D4, NE, EMPTY_BOARD) ==
    (squareMask(E5) | squareMask(F6) |
     squareMask(G7) | squareMask(H8))
);


// Blocker inclusion

static_assert(
    rayAttacks(D4, N, squareMask(D6)) ==
    (squareMask(D5) | squareMask(D6))
);

static_assert(
    rayAttacks(D4, N, squareMask(D5)) ==
    squareMask(D5)
);


// Nearest blocker takes priority

static_assert(
    rayAttacks(
        D4,
        N,
        squareMask(D6) | squareMask(D7)
    ) ==
    (squareMask(D5) | squareMask(D6))
);


// Board boundaries

static_assert(rayAttacks(H8, NE, EMPTY_BOARD) == EMPTY_BOARD);
static_assert(rayAttacks(A1, SW, EMPTY_BOARD) == EMPTY_BOARD);
static_assert(rayAttacks(H4, E, EMPTY_BOARD) == EMPTY_BOARD);
static_assert(rayAttacks(A4, W, EMPTY_BOARD) == EMPTY_BOARD);
static_assert(rayAttacks(E8, N, EMPTY_BOARD) == EMPTY_BOARD);
static_assert(rayAttacks(E1, S, EMPTY_BOARD) == EMPTY_BOARD);


// Source occupancy independence

static_assert(
    rayAttacks(D4, N, squareMask(D4)) ==
    rayAttacks(D4, N, EMPTY_BOARD)
);


// Unobstructed sliding piece attack counts

static_assert(
    countBits(rookAttacksOnTheFly(D4, EMPTY_BOARD)) == 14
);

static_assert(
    countBits(bishopAttacksOnTheFly(D4, EMPTY_BOARD)) == 13
);

static_assert(
    countBits(queenAttacksOnTheFly(D4, EMPTY_BOARD)) == 27
);


// Fully occupied board

static_assert(
    countBits(rookAttacksOnTheFly(D4, FULL_BOARD)) == 4
);

static_assert(
    countBits(bishopAttacksOnTheFly(D4, FULL_BOARD)) == 4
);

static_assert(
    countBits(queenAttacksOnTheFly(D4, FULL_BOARD)) == 8
);


// Corner attacks

static_assert(
    countBits(rookAttacksOnTheFly(A1, EMPTY_BOARD)) == 14
);

static_assert(
    countBits(bishopAttacksOnTheFly(A1, EMPTY_BOARD)) == 7
);

static_assert(
    countBits(queenAttacksOnTheFly(A1, EMPTY_BOARD)) == 21
);

constexpr bool testAllDirectionalRays() {
    for (int s = 0; s < BOARD_SIZE; ++s) {
        const Square square = static_cast<Square>(s);

        for (const auto& dir : RAY_DIRECTIONS) {
            const Bitboard expectedEmpty =
                referenceRayAttacks(
                    square, dir.dr, dir.df, EMPTY_BOARD
                );

            const Bitboard expectedFull =
                referenceRayAttacks(
                    square, dir.dr, dir.df, FULL_BOARD
                );

            if (rayAttacks(square, dir.direction, EMPTY_BOARD)
                != expectedEmpty) {
                return false;
            }

            if (rayAttacks(square, dir.direction, FULL_BOARD)
                != expectedFull) {
                return false;
            }
        }
    }

    return true;
}

static_assert(
    testAllDirectionalRays(),
    "Directional ray validation failed"
);

void testAllRayBlockerConfigurations() {
    int checked = 0;

    for (int s = 0; s < BOARD_SIZE; ++s) {
        const Square square = static_cast<Square>(s);

        for (const auto& dir : RAY_DIRECTIONS) {
            const Bitboard mask =
                referenceRayAttacks(
                    square, dir.dr, dir.df, EMPTY_BOARD
                );

            Bitboard subset = EMPTY_BOARD;

            do {
                const Bitboard expected =
                    referenceRayAttacks(
                        square,
                        dir.dr,
                        dir.df,
                        subset
                    );

                const Bitboard actual =
                    rayAttacks(
                        square,
                        dir.direction,
                        subset
                    );

                requireAttack(
                    actual == expected,
                    "Exhaustive ray blocker validation failed"
                );

                ++checked;

                subset = (subset - mask) & mask;

            } while (subset != EMPTY_BOARD);
        }
    }

    std::cout << "  Ray blocker configurations checked: "
              << checked << '\n';
}

void verifySlidingAttacks(
    Square square,
    Bitboard occupied
) {
    const Bitboard rook =
        referenceRookAttacks(square, occupied);

    const Bitboard bishop =
        referenceBishopAttacks(square, occupied);

    const Bitboard queen = rook | bishop;

    // Baseline algorithms

    requireAttack(
        rookAttacksOnTheFly(square, occupied) == rook,
        "Baseline rook attack mismatch"
    );

    requireAttack(
        bishopAttacksOnTheFly(square, occupied) == bishop,
        "Baseline bishop attack mismatch"
    );

    requireAttack(
        queenAttacksOnTheFly(square, occupied) == queen,
        "Baseline queen attack mismatch"
    );

    // Production APIs

    requireAttack(
        rookAttacks(square, occupied) == rook,
        "Production rook attack mismatch"
    );

    requireAttack(
        bishopAttacks(square, occupied) == bishop,
        "Production bishop attack mismatch"
    );

    requireAttack(
        queenAttacks(square, occupied) == queen,
        "Production queen attack mismatch"
    );

    requireAttack(
    rookAttacksRayLookup(square, occupied) == rook,
    "Ray lookup rook attack mismatch"
);

requireAttack(
    bishopAttacksRayLookup(square, occupied) == bishop,
    "Ray lookup bishop attack mismatch"
);

requireAttack(
    rookAttacksOccupancyLookup(square, occupied) == rook,
    "Occupancy lookup rook attack mismatch"
);

requireAttack(
    bishopAttacksOccupancyLookup(square, occupied) == bishop,
    "Occupancy lookup bishop attack mismatch"
);

requireAttack(
    rookAttacksMagic(square, occupied) == rook,
    "Rook magic attack mismatch"
);

requireAttack(
    bishopAttacksMagic(square, occupied) == bishop,
    "Bishop magic attack mismatch"
);

requireAttack(
    queenAttacksMagic(square, occupied) == queen,
    "Queen magic attack mismatch"
);
}


// Every possible single-blocker configuration

void testAllSingleBlockerConfigurations() {
    for (int s = 0; s < BOARD_SIZE; ++s) {
        const Square source = static_cast<Square>(s);

        for (int b = 0; b < BOARD_SIZE; ++b) {
            const Bitboard occupied =
                Bitboard{1} << b;

            verifySlidingAttacks(source, occupied);
        }
    }
}


// Randomized occupancies

void testRandomSlidingAttacks() {
    constexpr int ITERATIONS = 10000;

    std::mt19937_64 rng(42);

    for (int i = 0; i < ITERATIONS; ++i) {
        const Square square =
            static_cast<Square>(rng() % BOARD_SIZE);

        const Bitboard a = rng();
        const Bitboard b = rng();
        const Bitboard c = rng();

        // Medium density
        verifySlidingAttacks(square, a);

        // Sparse occupancies
        verifySlidingAttacks(square, a & b);
        verifySlidingAttacks(square, a & b & c);

        // Dense occupancies
        verifySlidingAttacks(square, a | b);
        verifySlidingAttacks(square, a | b | c);
    }
}

void testSlidingAttackProperties() {
    constexpr int ITERATIONS = 10000;

    std::mt19937_64 rng(42);

    for (int i = 0; i < ITERATIONS; ++i) {
        const Square source =
            static_cast<Square>(rng() % BOARD_SIZE);

        const Square target =
            static_cast<Square>(rng() % BOARD_SIZE);

        const Bitboard occupied = rng();
        const Bitboard additional = rng();

        const Bitboard rook =
            rookAttacks(source, occupied);

        const Bitboard bishop =
            bishopAttacks(source, occupied);

        const Bitboard queen =
            queenAttacks(source, occupied);

        // Queen decomposition

        requireAttack(
            queen == (rook | bishop),
            "Queen decomposition failed"
        );

        // Source square must not be attacked

        requireAttack(
            (queen & squareMask(source)) == EMPTY_BOARD,
            "Sliding piece attacks its source square"
        );

        // Rook and bishop attacks do not intersect

        requireAttack(
            (rook & bishop) == EMPTY_BOARD,
            "Rook and bishop attacks overlap"
        );

        // Source occupancy independence

        requireAttack(
            queen == queenAttacks(
                source,
                occupied ^ squareMask(source)
            ),
            "Source occupancy independence failed"
        );

        // Occupancy monotonicity

        const Bitboard moreOccupied =
            occupied | additional;

        requireAttack(
            (rookAttacks(source, moreOccupied) & ~rook)
                == EMPTY_BOARD,
            "Rook occupancy monotonicity failed"
        );

        requireAttack(
            (bishopAttacks(source, moreOccupied) & ~bishop)
                == EMPTY_BOARD,
            "Bishop occupancy monotonicity failed"
        );

        // Attack symmetry

        requireAttack(
            getBit(rook, target) ==
            getBit(rookAttacks(target, occupied), source),
            "Rook attack symmetry failed"
        );

        requireAttack(
            getBit(bishop, target) ==
            getBit(bishopAttacks(target, occupied), source),
            "Bishop attack symmetry failed"
        );
    }
}

} // namespace

static_assert(sizeof(RayTable) == 4096);

static_assert(countBits(rookOccupancyMask(A1)) == 12);
static_assert(countBits(rookOccupancyMask(D4)) == 10);
static_assert(countBits(rookOccupancyMask(H8)) == 12);

static_assert(countBits(bishopOccupancyMask(A1)) == 6);
static_assert(countBits(bishopOccupancyMask(B1)) == 5);
static_assert(countBits(bishopOccupancyMask(D4)) == 9);

static_assert(
    relevantRay(D4, N) ==
    (squareMask(D5) | squareMask(D6) | squareMask(D7))
);

static_assert(
    relevantRay(D4, S) ==
    (squareMask(D3) | squareMask(D2))
);

static_assert(relevantRay(H8, NE) == EMPTY_BOARD);

void testOccupancyIndexing() {
    int checked = 0;

    for (int s = 0; s < BOARD_SIZE; ++s) {
        const Square square = static_cast<Square>(s);

        const Bitboard masks[] = {
            ROOK_OCCUPANCY_MASKS[square],
            BISHOP_OCCUPANCY_MASKS[square]
        };

        for (const Bitboard mask : masks) {
            const int configurations =
                occupancyConfigurationCount(mask);

            Bitboard subset = EMPTY_BOARD;

            for (int i = 0; i < configurations; ++i) {
                const Bitboard occupied =
                    occupancyFromIndex(i, mask);

                requireAttack(
                    occupied == subset,
                    "Occupancy subset enumeration mismatch"
                );

                requireAttack(
                    (occupied & ~mask) == EMPTY_BOARD,
                    "Occupancy expansion contains irrelevant bits"
                );

                requireAttack(
                    occupancyIndex(occupied, mask)
                        == static_cast<Bitboard>(i),
                    "Occupancy index round-trip failed"
                );

                requireAttack(
                    occupancyIndex(occupied | ~mask, mask)
                        == static_cast<Bitboard>(i),
                    "Occupancy indexing depends on irrelevant bits"
                );

                requireAttack(
                    occupancyFromIndex(
                        occupancyIndex(subset, mask), mask
                    ) == subset,
                    "Occupancy reconstruction failed"
                );

                subset = (subset - mask) & mask;
                ++checked;
            }

            requireAttack(
                subset == EMPTY_BOARD,
                "Occupancy enumeration did not complete"
            );
        }
    }

    requireAttack(
        checked == 107648,
        "Incorrect total occupancy configuration count"
    );

    std::cout << "  Occupancy configurations checked: "
              << checked << '\n';
}

constexpr bool testMagicMetadata() noexcept {
    for (int i = 0; i < BOARD_SIZE; ++i) {
        const MagicEntry& rook = ROOK_MAGIC_METADATA[i];
        const MagicEntry& bishop = BISHOP_MAGIC_METADATA[i];

        if (rook.mask != ROOK_OCCUPANCY_MASKS[i] ||
            bishop.mask != BISHOP_OCCUPANCY_MASKS[i]) {
            return false;
        }

        if (rook.magic != ROOK_MAGICS[i] ||
            bishop.magic != BISHOP_MAGICS[i]) {
            return false;
        }

        if (rook.magic == EMPTY_BOARD ||
            bishop.magic == EMPTY_BOARD) {
            return false;
        }

        if (rook.shift != 64 - countBits(rook.mask) ||
            bishop.shift != 64 - countBits(bishop.mask)) {
            return false;
        }

        if (magicIndex(EMPTY_BOARD, rook) != 0 ||
            magicIndex(EMPTY_BOARD, bishop) != 0) {
            return false;
        }
    }

    return true;
}

static_assert(testMagicMetadata(),
    "Magic metadata validation failed");

static_assert(magicShift(ROOK_OCCUPANCY_MASKS[A1]) == 52);
static_assert(magicShift(ROOK_OCCUPANCY_MASKS[D4]) == 54);
static_assert(magicShift(BISHOP_OCCUPANCY_MASKS[A1]) == 58);
static_assert(magicShift(BISHOP_OCCUPANCY_MASKS[D4]) == 55);

static_assert(sizeof(ROOK_MAGIC_ATTACKS) == 2097152);
static_assert(sizeof(BISHOP_MAGIC_ATTACKS) == 262144);

// Compact partitions must cover the arrays exactly, without overlap or gaps.
constexpr bool testCompactMagicOffsets() noexcept {
    std::size_t rookOffset = 0;
    std::size_t bishopOffset = 0;

    for (int i = 0; i < BOARD_SIZE; ++i) {
        const MagicEntry& rook = ROOK_MAGIC_METADATA[i];
        const MagicEntry& bishop = BISHOP_MAGIC_METADATA[i];
        if (rook.offset != rookOffset || bishop.offset != bishopOffset) {
            return false;
        }
        rookOffset += occupancyConfigurationCount(rook.mask);
        bishopOffset += occupancyConfigurationCount(bishop.mask);
    }

    return rookOffset == ROOK_MAGIC_TABLE_SIZE &&
           bishopOffset == BISHOP_MAGIC_TABLE_SIZE;
}

static_assert(testCompactMagicOffsets());
static_assert(ROOK_MAGIC_TABLE_SIZE == 102400);
static_assert(BISHOP_MAGIC_TABLE_SIZE == 5248);
static_assert(ROOK_MAGIC_METADATA[A1].offset == 0);
static_assert(ROOK_MAGIC_METADATA[B1].offset == 4096);
static_assert(ROOK_MAGIC_METADATA[C1].offset == 6144);
static_assert(BISHOP_MAGIC_METADATA[B1].offset == 64);
static_assert(sizeof(CompactRookAttackTable) == 819200);
static_assert(sizeof(CompactBishopAttackTable) == 41984);

void testExhaustiveMagicAttacks(PieceType pieceType) {
    requireAttack(
        pieceType == ROOK || pieceType == BISHOP,
        "Invalid magic test piece type"
    );

    const bool isRook = pieceType == ROOK;

    int checked = 0;
    int constructiveCollisions = 0;

    for (int s = 0; s < BOARD_SIZE; ++s) {
        const Square square = static_cast<Square>(s);

        const MagicEntry& entry = isRook
            ? ROOK_MAGIC_METADATA[square]
            : BISHOP_MAGIC_METADATA[square];

        const int configurations =
            occupancyConfigurationCount(entry.mask);

        std::array<Bitboard, MAX_ROOK_CONFIGURATIONS>
            scratchTable{};

        Bitboard occupied = EMPTY_BOARD;

        do {
            const Bitboard index =
                magicIndex(occupied, entry);

            requireAttack(
                index < static_cast<Bitboard>(configurations),
                "Magic index out of bounds"
            );

            const Bitboard expected = isRook
                ? referenceRookAttacks(square, occupied)
                : referenceBishopAttacks(square, occupied);

            requireAttack(
                expected != EMPTY_BOARD,
                "Reference sliding attack is unexpectedly empty"
            );

            // Independent collision validation.

            if (scratchTable[index] != EMPTY_BOARD) {
                requireAttack(
                    scratchTable[index] == expected,
                    "Destructive magic collision detected"
                );

                ++constructiveCollisions;
            } else {
                scratchTable[index] = expected;
            }

            // Verify the actual generated table entry.

            const Bitboard stored = isRook
                ? ROOK_MAGIC_ATTACKS[square][index]
                : BISHOP_MAGIC_ATTACKS[square][index];

            requireAttack(
                stored == expected,
                "Magic attack table entry mismatch"
            );

            const std::size_t compactIndex = entry.offset + index;
            requireAttack(
                compactIndex < (isRook ? ROOK_MAGIC_TABLE_SIZE
                                       : BISHOP_MAGIC_TABLE_SIZE),
                "Compact magic index out of bounds"
            );

            const Bitboard compactStored = isRook
                ? COMPACT_ROOK_MAGIC_ATTACKS[compactIndex]
                : COMPACT_BISHOP_MAGIC_ATTACKS[compactIndex];

            requireAttack(compactStored == expected,
                "Compact magic attack table entry mismatch");

            const Bitboard compactActual = isRook
                ? rookAttacksMagicCompact(square, occupied)
                : bishopAttacksMagicCompact(square, occupied);

            requireAttack(compactActual == expected,
                "Compact magic attack lookup mismatch");

            // Verify the public lookup interface.

            const Bitboard actual = isRook
                ? rookAttacksMagic(square, occupied)
                : bishopAttacksMagic(square, occupied);

            requireAttack(
                actual == expected,
                "Magic attack lookup mismatch"
            );

            // Set every irrelevant occupancy bit.

            const Bitboard noisyOccupancy =
                occupied | ~entry.mask;

            requireAttack(
                magicIndex(noisyOccupancy, entry) == index,
                "Magic index depends on irrelevant occupancy"
            );

            const Bitboard noisyAttacks = isRook
                ? rookAttacksMagic(square, noisyOccupancy)
                : bishopAttacksMagic(square, noisyOccupancy);

            requireAttack(
                noisyAttacks == expected,
                "Magic attacks depend on irrelevant occupancy"
            );

            const Bitboard compactNoisy = isRook
                ? rookAttacksMagicCompact(square, noisyOccupancy)
                : bishopAttacksMagicCompact(square, noisyOccupancy);

            requireAttack(compactNoisy == expected,
                "Compact attacks depend on irrelevant occupancy");

            ++checked;

            occupied =
                (occupied - entry.mask) & entry.mask;

        } while (occupied != EMPTY_BOARD);
    }

    requireAttack(
        checked == (isRook ? 102400 : 5248),
        "Incorrect magic configuration count"
    );

    std::cout << "  "
              << (isRook ? "Rook" : "Bishop")
              << " magic configurations checked: "
              << checked << '\n';

    std::cout << "  Constructive collisions: "
              << constructiveCollisions << '\n';
}

void testRandomMagicAttacks() {
    constexpr int ITERATIONS = 100000;

    std::mt19937_64 rng(42);

    for (int i = 0; i < ITERATIONS; ++i) {
        const Square square =
            static_cast<Square>(rng() % BOARD_SIZE);

        const Bitboard a = rng();
        const Bitboard b = rng();
        const Bitboard c = rng();

        const Bitboard occupancies[] = {
            a,
            a & b,
            a & b & c,
            a | b,
            a | b | c
        };

        for (const Bitboard occupied : occupancies) {
            const Bitboard rook =
                referenceRookAttacks(square, occupied);

            const Bitboard bishop =
                referenceBishopAttacks(square, occupied);

            const Bitboard queen = rook | bishop;

            requireAttack(rookAttacksMagicCompact(square, occupied) == rook,
                "Random compact rook attack mismatch");
            requireAttack(bishopAttacksMagicCompact(square, occupied) == bishop,
                "Random compact bishop attack mismatch");
            requireAttack(queenAttacksMagicCompact(square, occupied) == queen,
                "Random compact queen attack mismatch");

            requireAttack(
                rookAttacksMagic(square, occupied) == rook,
                "Random rook magic attack mismatch"
            );

            requireAttack(
                bishopAttacksMagic(square, occupied) == bishop,
                "Random bishop magic attack mismatch"
            );

            requireAttack(
                queenAttacksMagic(square, occupied) == queen,
                "Random queen magic attack mismatch"
            );

            requireAttack(
                rookAttacksMagic(square, occupied) ==
                rookAttacksOnTheFly(square, occupied),
                "Rook magic and traversal mismatch"
            );

            requireAttack(
                rookAttacksMagic(square, occupied) ==
                rookAttacksRayLookup(square, occupied),
                "Rook magic and ray lookup mismatch"
            );

            requireAttack(
                rookAttacksMagic(square, occupied) ==
                rookAttacksOccupancyLookup(square, occupied),
                "Rook magic and occupancy lookup mismatch"
            );

            requireAttack(
                bishopAttacksMagic(square, occupied) ==
                bishopAttacksOnTheFly(square, occupied),
                "Bishop magic and traversal mismatch"
            );

            requireAttack(
                bishopAttacksMagic(square, occupied) ==
                bishopAttacksRayLookup(square, occupied),
                "Bishop magic and ray lookup mismatch"
            );

            requireAttack(
                bishopAttacksMagic(square, occupied) ==
                bishopAttacksOccupancyLookup(square, occupied),
                "Bishop magic and occupancy lookup mismatch"
            );
        }
    }

    std::cout << "  Random magic configurations checked: "
              << ITERATIONS * 5 << '\n';
}

void testMagicAttackBoundaries() {
    for (int s = 0; s < BOARD_SIZE; ++s) {
        const Square square = static_cast<Square>(s);
        const Bitboard source = squareMask(square);

        const Bitboard occupancies[] = {
            EMPTY_BOARD,
            FULL_BOARD,
            source,
            FULL_BOARD ^ source,
            ROOK_OCCUPANCY_MASKS[square],
            BISHOP_OCCUPANCY_MASKS[square],
            ~ROOK_OCCUPANCY_MASKS[square],
            ~BISHOP_OCCUPANCY_MASKS[square]
        };

        for (const Bitboard occupied : occupancies) {
            requireAttack(rookAttacksMagicCompact(square, occupied) ==
                referenceRookAttacks(square, occupied),
                "Compact rook boundary mismatch");
            requireAttack(bishopAttacksMagicCompact(square, occupied) ==
                referenceBishopAttacks(square, occupied),
                "Compact bishop boundary mismatch");
            requireAttack(queenAttacksMagicCompact(square, occupied) ==
                referenceQueenAttacks(square, occupied),
                "Compact queen boundary mismatch");

            requireAttack(
                rookAttacksMagic(square, occupied) ==
                referenceRookAttacks(square, occupied),
                "Rook magic boundary mismatch"
            );

            requireAttack(
                bishopAttacksMagic(square, occupied) ==
                referenceBishopAttacks(square, occupied),
                "Bishop magic boundary mismatch"
            );

            requireAttack(
                queenAttacksMagic(square, occupied) ==
                referenceQueenAttacks(square, occupied),
                "Queen magic boundary mismatch"
            );

            requireAttack(
                (queenAttacksMagic(square, occupied) & source)
                    == EMPTY_BOARD,
                "Magic attack includes source square"
            );

            requireAttack(
                queenAttacksMagic(square, occupied) ==
                queenAttacksMagic(square, occupied ^ source),
                "Magic attacks depend on source occupancy"
            );
        }
    }

    requireAttack(
        countBits(rookAttacksMagic(A1, EMPTY_BOARD)) == 14,
        "Empty-board rook attack count mismatch"
    );

    requireAttack(
        countBits(bishopAttacksMagic(A1, EMPTY_BOARD)) == 7,
        "Empty-board bishop attack count mismatch"
    );

    requireAttack(
        countBits(queenAttacksMagic(D4, EMPTY_BOARD)) == 27,
        "Empty-board queen attack count mismatch"
    );

    requireAttack(
        countBits(queenAttacksMagic(D4, FULL_BOARD)) == 8,
        "Full-board queen attack count mismatch"
    );
}

static_assert(pieceAttacks<PAWN>(E4, EMPTY_BOARD, WHITE) ==
              referencePawnAttacks(WHITE, E4));
static_assert(pieceAttacks<KNIGHT>(A1, FULL_BOARD, BLACK) ==
              referenceKnightAttacks(A1));
static_assert(pieceAttacks<BISHOP>(D4, FULL_BOARD, WHITE) ==
              referenceBishopAttacks(D4, FULL_BOARD));
static_assert(pieceAttacks<ROOK>(D4, EMPTY_BOARD, BLACK) ==
              referenceRookAttacks(D4, EMPTY_BOARD));
static_assert(pieceAttacks<QUEEN>(H8, FULL_BOARD, WHITE) ==
              referenceQueenAttacks(H8, FULL_BOARD));
static_assert(pieceAttacks<KING>(E1, FULL_BOARD, BLACK) ==
              referenceKingAttacks(E1));
static_assert(pieceAttacks(PAWN, E4, EMPTY_BOARD, BLACK) ==
              referencePawnAttacks(BLACK, E4));

void testPieceAttacks() {
    std::mt19937_64 rng(42);

    for (int s = 0; s < BOARD_SIZE; ++s) {
        const Square square = static_cast<Square>(s);

        for (int i = 0; i < 102; ++i) {
            const Bitboard occupied = i == 0 ? EMPTY_BOARD
                                    : i == 1 ? FULL_BOARD
                                             : rng();

            for (const Color color : {WHITE, BLACK}) {
                const std::array<Bitboard, NUM_PIECE_TYPES> expected = {
                    referencePawnAttacks(color, square),
                    referenceKnightAttacks(square),
                    referenceBishopAttacks(square, occupied),
                    referenceRookAttacks(square, occupied),
                    referenceQueenAttacks(square, occupied),
                    referenceKingAttacks(square)
                };

                const std::array<Bitboard, NUM_PIECE_TYPES> actual = {
                    pieceAttacks<PAWN>(square, occupied, color),
                    pieceAttacks<KNIGHT>(square, occupied, color),
                    pieceAttacks<BISHOP>(square, occupied, color),
                    pieceAttacks<ROOK>(square, occupied, color),
                    pieceAttacks<QUEEN>(square, occupied, color),
                    pieceAttacks<KING>(square, occupied, color)
                };

                for (int p = 0; p < NUM_PIECE_TYPES; ++p) {
                    requireAttack(actual[p] == expected[p],
                        "Template piece attack mismatch");
                    requireAttack(
                        pieceAttacks(static_cast<PieceType>(p),
                                     square, occupied, color) == expected[p],
                        "Runtime piece attack mismatch");
                }
            }
        }
    }
}

void runAttackTests() {
    std::cout << "Chess Engine - Attack Tests\n";

    testPieceAttacks();
    std::cout << "All unified piece attack tests passed.\n";

    // Pawn attacks
    testAllTwoPawnAttacks();
    testRandomPawnAttacks();
    testPawnAttackUnion();

    requireAttack(
        testReversePawnAttacks(),
        "Reverse pawn attack symmetry failed"
    );

    std::cout << "All pawn attack tests passed.\n";

    // Knight attacks
    testAllTwoKnightAttacks();
    testRandomKnightAttacks();
    testKnightAttackSymmetry();
    testKnightAttackUnion();

    std::cout << "All knight attack tests passed.\n";

    // King attacks
    testAllTwoKingAttacks();
    testRandomKingAttacks();
    testKingAttackSymmetry();
    testKingAttackUnion();

    std::cout << "All king attack tests passed.\n";

    // Sliding piece attacks

    testAllRayBlockerConfigurations();
    testAllSingleBlockerConfigurations();
    testRandomSlidingAttacks();
    testSlidingAttackProperties();

    std::cout << "All sliding attack tests passed.\n";

    // Magic bitboard tests

    testOccupancyIndexing();
    testExhaustiveMagicAttacks(ROOK);
    testExhaustiveMagicAttacks(BISHOP);
    testRandomMagicAttacks();
    testMagicAttackBoundaries();

    std::cout << "All fixed and compact magic bitboard tests passed.\n";
}