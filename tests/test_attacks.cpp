#include "engine/core/attacks.hpp"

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

void runAttackTests() {
    std::cout << "Chess Engine - Attack Tests\n";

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
}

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