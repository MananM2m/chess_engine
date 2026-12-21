#include "engine/types.hpp"
#include <stdexcept>
#include <string>

using namespace chess;

constexpr bool checkSquares() {
    for (int i = 0; i < NO_SQUARE; ++i) {
        Square square = static_cast<Square>(i);

        if (rankOf(square) != i / 8)
            return false;

        if (fileOf(square) != i % 8)
            return false;

        if (!isValidSquare(square))
            return false;

        if (makeSquare(rankOf(square), fileOf(square)) != square)
            return false;
    }

    return true;
}

constexpr bool checkMakeSquare() {
    for (int rank = -1; rank <= 8; ++rank) {
        for (int file = -1; file <= 8; ++file) {

            Square square = makeSquare(rank, file);

            if (rank < 0 || rank >= 8 || file < 0 || file >= 8) {
                if (square != NO_SQUARE)
                    return false;
            } else {
                if (square != rank * 8 + file)
                    return false;
            }
        }
    }

    return true;
}

constexpr bool checkIsValidSquare() {
    for (int i = 0; i <= 255; ++i) {
        Square square = static_cast<Square>(i);

        if (isValidSquare(square) != (i < 64))
            return false;
    }

    return true;
}

constexpr bool checkColors() {
    for (int i = 0; i < 2; ++i) {
        Color color = static_cast<Color>(i);

        if (oppositeColor(color) != 1 - i)
            return false;

        if (oppositeColor(oppositeColor(color)) != color)
            return false;
    }

    return true;
}

constexpr bool checkPieces() {
    for (int i = 0; i < NO_PIECE; ++i) {
        Piece piece = static_cast<Piece>(i);

        if (colorOf(piece) != i / 6)
            return false;

        if (typeOf(piece) != i % 6)
            return false;

        if (makePiece(colorOf(piece), typeOf(piece)) != piece)
            return false;
    }

    return true;
}

constexpr bool checkMakePiece() {
    for (int c = 0; c <= 255; ++c) {
        for (int t = 0; t <= 255; ++t) {

            Color color = static_cast<Color>(c);
            PieceType type = static_cast<PieceType>(t);

            Piece piece = makePiece(color, type);

            if (c >= 2 || t >= 6) {
                if (piece != NO_PIECE)
                    return false;
            } else {
                if (piece != c * 6 + t)
                    return false;
            }
        }
    }

    return true;
}

static_assert(checkSquares());
static_assert(checkMakeSquare());
static_assert(checkIsValidSquare());
static_assert(checkColors());
static_assert(checkPieces());
static_assert(checkMakePiece());

static_assert(sizeof(Bitboard) == 8);
static_assert(sizeof(Square) == 1);
static_assert(sizeof(Piece) == 1);
static_assert(sizeof(PieceType) == 1);
static_assert(sizeof(Color) == 1);

static_assert(NO_SQUARE == 64);
static_assert(NO_PIECE == 12);
static_assert(NO_PIECE_TYPE == 6);

constexpr bool checkPieceCharacterConversions() {
    constexpr char expected[] = "PNBRQKpnbrqk.";

    for (int i = 0; i <= NO_PIECE; ++i) {
        Piece piece = static_cast<Piece>(i);

        if (pieceToChar(piece) != expected[i])
            return false;

        if (charToPiece(expected[i]) != piece)
            return false;

        if (charToPiece(pieceToChar(piece)) != piece)
            return false;
    }

    return true;
}

constexpr bool checkInvalidPieceCharacters() {
    constexpr char invalid[] = {
        'X', 'x', 'A', 'a', 'Z', 'z',
        '0', '1', '8', '9',
        ' ', '\n', '\t', '\0',
        '@', '-', '/', '+'
    };

    for (char character : invalid) {
        if (charToPiece(character) != NO_PIECE)
            return false;
    }

    return true;
}

static_assert(checkPieceCharacterConversions(),
              "Piece-character conversion failed");

static_assert(checkInvalidPieceCharacters(),
              "Invalid character handling failed");

static_assert(pieceToChar(W_PAWN) == 'P');
static_assert(pieceToChar(B_PAWN) == 'p');

static_assert(pieceToChar(W_KNIGHT) == 'N');
static_assert(pieceToChar(B_KNIGHT) == 'n');

static_assert(pieceToChar(W_KING) == 'K');
static_assert(pieceToChar(B_KING) == 'k');

static_assert(pieceToChar(NO_PIECE) == '.');

static_assert(charToPiece('Q') == W_QUEEN);
static_assert(charToPiece('q') == B_QUEEN);

static_assert(charToPiece('.') == NO_PIECE);

// Castling rights encoding

static_assert(sizeof(CastlingRights) == 1);

static_assert(NO_CASTLING == 0);

static_assert(WHITE_KINGSIDE_CASTLING == 1);
static_assert(WHITE_QUEENSIDE_CASTLING == 2);
static_assert(BLACK_KINGSIDE_CASTLING == 4);
static_assert(BLACK_QUEENSIDE_CASTLING == 8);

static_assert(WHITE_CASTLING == 3);
static_assert(BLACK_CASTLING == 12);
static_assert(ALL_CASTLING == 15);


// Exhaustive castling rights validation

constexpr bool checkCastlingRights() {
    for (int i = 0; i < 256; ++i) {
        const auto rights = static_cast<CastlingRights>(i);
        const bool expected = i >= 0 && i <= 15;

        if (isValidCastlingRights(rights) != expected)
            return false;
    }

    return true;
}


// Exhaustive en passant square validation

constexpr bool checkEnPassantSquares() {
    for (int i = 0; i < 256; ++i) {
        const Square square = static_cast<Square>(i);

        const bool expected =
            (i >= A3 && i <= H3) ||
            (i >= A6 && i <= H6) ||
            i == NO_SQUARE;

        if (isValidEnPassantSquare(square) != expected)
            return false;
    }

    return true;
}


static_assert(checkCastlingRights(),
              "Castling rights validation failed");

static_assert(checkEnPassantSquares(),
              "En passant square validation failed");

constexpr bool checkStringToSquare() {
    for (int rank = 0; rank < 8; ++rank) {
        for (int file = 0; file < 8; ++file) {
            const char coordinates[2] = {
                static_cast<char>('a' + file),
                static_cast<char>('1' + rank)
            };

            const std::string_view text{coordinates, 2};

            const Square expected =
                static_cast<Square>(rank * 8 + file);

            if (stringToSquare(text) != expected)
                return false;
        }
    }

    return true;
}


constexpr bool checkInvalidSquareStrings() {
    constexpr std::string_view invalid[] = {
        "",
        "-",
        "a",
        "1",
        "a0",
        "a9",
        "i1",
        "z8",
        "A1",
        "H8",
        "aa",
        "11",
        "a10",
        "a1 ",
        " a1",
        " a1 ",
        "a-",
        "--",
        "/1",
        "a/"
    };

    for (std::string_view text : invalid) {
        if (stringToSquare(text) != NO_SQUARE)
            return false;
    }

    return true;
}


static_assert(checkStringToSquare(),
              "Square coordinate parsing failed");

static_assert(checkInvalidSquareStrings(),
              "Invalid square coordinate handling failed");


void runSquareStringTests() {
    for (int i = 0; i < 64; ++i) {
        const Square square = static_cast<Square>(i);

        std::string expected;

        expected += static_cast<char>('a' + i % 8);
        expected += static_cast<char>('1' + i / 8);

        const std::string actual = squareToString(square);

        if (actual != expected)
            throw std::runtime_error(
                "Square serialization failed"
            );

        if (stringToSquare(actual) != square)
            throw std::runtime_error(
                "Square round-trip conversion failed"
            );
    }

    if (squareToString(NO_SQUARE) != "-")
        throw std::runtime_error(
            "NO_SQUARE serialization failed"
        );
}