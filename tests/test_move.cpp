#include "engine/core/move.hpp"

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <type_traits>

namespace {

using namespace chess;


// Storage and type properties

static_assert(sizeof(MoveFlag) == 1);
static_assert(sizeof(Move) == 2);
static_assert(std::is_trivially_copyable_v<Move>);


// Flag encoding

static_assert(QUIET_MOVE == 0);
static_assert(DOUBLE_PAWN_PUSH == 1);
static_assert(KING_CASTLE == 2);
static_assert(QUEEN_CASTLE == 3);
static_assert(CAPTURE == 4);
static_assert(EN_PASSANT == 5);

static_assert(KNIGHT_PROMOTION == 8);
static_assert(BISHOP_PROMOTION == 9);
static_assert(ROOK_PROMOTION == 10);
static_assert(QUEEN_PROMOTION == 11);

static_assert(KNIGHT_PROMOTION_CAPTURE == 12);
static_assert(BISHOP_PROMOTION_CAPTURE == 13);
static_assert(ROOK_PROMOTION_CAPTURE == 14);
static_assert(QUEEN_PROMOTION_CAPTURE == 15);


// Flag validation

constexpr bool testMoveFlagValidation() {
    for (int i = 0; i < 256; ++i) {
        const MoveFlag flag =
            static_cast<MoveFlag>(i);

        const bool expected =
            i <= 15 && i != 6 && i != 7;

        if (isValidMoveFlag(flag) != expected)
            return false;
    }

    return true;
}

static_assert(testMoveFlagValidation(),
              "Move flag validation failed");


// Null move

constexpr bool testNullMove() {
    const Move move{};

    return move.isNull() &&
           move.raw() == 0 &&
           move.from() == NO_SQUARE &&
           move.to() == NO_SQUARE &&
           move.flag() == QUIET_MOVE &&
           !move.isCapture() &&
           !move.isPromotion() &&
           !move.isCastle() &&
           !move.isEnPassant() &&
           !move.isDoublePawnPush() &&
           move.promotionType() == NO_PIECE_TYPE;
}

static_assert(testNullMove(),
              "Null move representation failed");


// Basic move encoding

constexpr bool testBasicMoveEncoding() {
    const Move move(E2, E4, DOUBLE_PAWN_PUSH);

    return move.from() == E2 &&
           move.to() == E4 &&
           move.flag() == DOUBLE_PAWN_PUSH &&
           move.raw() == 0x170C &&
           !move.isNull();
}

static_assert(testBasicMoveEncoding(),
              "Move encoding failed");


// Default move flag

constexpr bool testDefaultMoveFlag() {
    const Move move(G1, F3);

    return move.from() == G1 &&
           move.to() == F3 &&
           move.flag() == QUIET_MOVE &&
           !move.isCapture() &&
           !move.isPromotion();
}

static_assert(testDefaultMoveFlag(),
              "Default move flag failed");


// Move classification

constexpr bool testSpecialMoves() {
    const Move quiet(G1, F3);
    const Move capture(E4, D5, CAPTURE);
    const Move doublePush(E2, E4, DOUBLE_PAWN_PUSH);
    const Move kingCastle(E1, G1, KING_CASTLE);
    const Move queenCastle(E1, C1, QUEEN_CASTLE);
    const Move enPassant(E5, D6, EN_PASSANT);

    return !quiet.isCapture() &&
           !quiet.isPromotion() &&
           !quiet.isCastle() &&

           capture.isCapture() &&
           !capture.isPromotion() &&
           !capture.isEnPassant() &&

           doublePush.isDoublePawnPush() &&
           !doublePush.isCapture() &&

           kingCastle.isCastle() &&
           queenCastle.isCastle() &&
           !kingCastle.isCapture() &&
           !queenCastle.isPromotion() &&

           enPassant.isCapture() &&
           enPassant.isEnPassant() &&
           !enPassant.isPromotion();
}

static_assert(testSpecialMoves(),
              "Special move classification failed");


// Promotions

constexpr bool testPromotionTypes() {
    constexpr MoveFlag promotions[] = {
        KNIGHT_PROMOTION,
        BISHOP_PROMOTION,
        ROOK_PROMOTION,
        QUEEN_PROMOTION
    };

    constexpr MoveFlag captures[] = {
        KNIGHT_PROMOTION_CAPTURE,
        BISHOP_PROMOTION_CAPTURE,
        ROOK_PROMOTION_CAPTURE,
        QUEEN_PROMOTION_CAPTURE
    };

    constexpr PieceType expected[] = {
        KNIGHT, BISHOP, ROOK, QUEEN
    };

    for (int i = 0; i < 4; ++i) {
        const Move promotion(A7, A8, promotions[i]);
        const Move capture(A7, B8, captures[i]);

        if (!promotion.isPromotion())
            return false;

        if (promotion.isCapture())
            return false;

        if (promotion.promotionType() != expected[i])
            return false;

        if (!capture.isPromotion())
            return false;

        if (!capture.isCapture())
            return false;

        if (capture.promotionType() != expected[i])
            return false;
    }

    return Move(E2, E4).promotionType() ==
           NO_PIECE_TYPE;
}

static_assert(testPromotionTypes(),
              "Promotion classification failed");


// Move equality

constexpr bool testMoveEquality() {
    const Move a(E2, E4, DOUBLE_PAWN_PUSH);
    const Move b(E2, E4, DOUBLE_PAWN_PUSH);
    const Move c(E2, E3, QUIET_MOVE);
    const Move d(E2, E4, QUIET_MOVE);
    const Move e(D2, E4, DOUBLE_PAWN_PUSH);

    const Move queenPromotion(
        A7, A8, QUEEN_PROMOTION
    );

    const Move knightPromotion(
        A7, A8, KNIGHT_PROMOTION
    );

    return a == b &&
           a != c &&
           a != d &&
           a != e &&
           queenPromotion != knightPromotion &&
           Move{} == Move{} &&
           a != Move{};
}

static_assert(testMoveEquality(),
              "Move equality failed");


// Runtime test helper

void requireMove(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}


// Exhaustive encoding and decoding

void testAllMoveEncodings() {
    int checked = 0;

    for (int from = 0; from < 64; ++from) {
        for (int to = 0; to < 64; ++to) {

            if (from == to)
                continue;

            for (int flag = 0; flag < 16; ++flag) {
                if (flag == 6 || flag == 7)
                    continue;

                const Move move(
                    static_cast<Square>(from),
                    static_cast<Square>(to),
                    static_cast<MoveFlag>(flag)
                );

                const auto expectedRaw =
                    static_cast<std::uint16_t>(
                        from + 64 * to + 4096 * flag
                    );

                requireMove(
                    move.raw() == expectedRaw,
                    "Incorrect raw move encoding"
                );

                requireMove(
                    move.from() == static_cast<Square>(from),
                    "Incorrect source square"
                );

                requireMove(
                    move.to() == static_cast<Square>(to),
                    "Incorrect destination square"
                );

                requireMove(
                    move.flag() == static_cast<MoveFlag>(flag),
                    "Incorrect decoded flag"
                );

                requireMove(
                    !move.isNull(),
                    "Valid move incorrectly classified as null"
                );

                const bool expectedCapture =
                    flag == 4 || flag == 5 ||
                    (flag >= 12 && flag <= 15);

                const bool expectedPromotion =
                    flag >= 8 && flag <= 15;

                const bool expectedCastle =
                    flag == 2 || flag == 3;

                requireMove(
                    move.isCapture() == expectedCapture,
                    "Incorrect capture classification"
                );

                requireMove(
                    move.isPromotion() == expectedPromotion,
                    "Incorrect promotion classification"
                );

                requireMove(
                    move.isCastle() == expectedCastle,
                    "Incorrect castle classification"
                );

                requireMove(
                    move.isEnPassant() == (flag == 5),
                    "Incorrect en passant classification"
                );

                requireMove(
                    move.isDoublePawnPush() == (flag == 1),
                    "Incorrect double pawn push classification"
                );

                const PieceType expectedPromotionType =
                    expectedPromotion
                        ? static_cast<PieceType>(
                            KNIGHT + ((flag - 8) % 4)
                          )
                        : NO_PIECE_TYPE;

                requireMove(
                    move.promotionType() == expectedPromotionType,
                    "Incorrect promotion piece"
                );

                ++checked;
            }
        }
    }

    requireMove(
        checked == 56448,
        "Incorrect exhaustive test count"
    );

    std::cout << "  Move encodings checked: "
              << checked << '\n';
}

} // namespace


void runMoveTests() {
    std::cout << "Chess Engine - Move Tests\n";

    testAllMoveEncodings();

    std::cout << "All move tests passed.\n";
}