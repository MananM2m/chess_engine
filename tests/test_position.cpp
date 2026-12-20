#include "engine/core/position.hpp"

#include <type_traits>
#include <utility>

namespace {

using namespace chess;

constexpr bool testDefaultPosition() {
    Position position{};

    return position.board().occupancy() == EMPTY_BOARD &&
           position.board().pieceCount() == 0 &&
           position.sideToMove() == WHITE &&
           position.opponent() == BLACK &&
           position.halfmoveClock() == 0 &&
           position.fullmoveNumber() == 1 &&
           position.isConsistent();
}

constexpr bool testPositionColors() {
    Position position{};

    for (int i = 0; i < NUM_COLORS; ++i) {
        Color color = static_cast<Color>(i);

        position.setSideToMove(color);

        if (position.sideToMove() != color)
            return false;

        if (position.opponent() != oppositeColor(color))
            return false;

        if (!position.isConsistent())
            return false;
    }

    return true;
}

constexpr bool testPositionClocks() {
    Position position{};

    for (int i = 0; i <= 1000; ++i) {
        position.setHalfmoveClock(i);
        position.setFullmoveNumber(i + 1);

        if (position.halfmoveClock() != i)
            return false;

        if (position.fullmoveNumber() != i + 1)
            return false;

        if (!position.isConsistent())
            return false;
    }

    return true;
}

constexpr bool testPositionBoard() {
    Position position{};
    Board board{};

    board.putPiece(W_KING, E1);
    board.putPiece(B_KING, E8);
    board.putPiece(W_PAWN, E4);
    board.putPiece(B_KNIGHT, C6);

    position.setBoard(board);

    if (position.board().pieceCount() != 4)
        return false;

    for (int i = 0; i < NUM_PIECES; ++i) {
        Piece piece = static_cast<Piece>(i);

        if (position.board().pieces(piece) !=
            board.pieces(piece)) {
            return false;
        }
    }

    return position.isConsistent();
}

constexpr bool testAllPositionPieces() {
    for (int p = 0; p < NUM_PIECES; ++p) {
        Piece piece = static_cast<Piece>(p);

        for (int s = 0; s < BOARD_SIZE; ++s) {
            Square square = static_cast<Square>(s);

            Board board{};
            Position position{};

            board.putPiece(piece, square);
            position.setBoard(board);

            if (position.board().pieceAt(square) != piece)
                return false;

            if (position.board().pieceCount() != 1)
                return false;

            if (position.board().occupancy() !=
                squareMask(square)) {
                return false;
            }

            if (!position.isConsistent())
                return false;
        }
    }

    return true;
}

constexpr bool testBoardCopyIndependence() {
    Position position{};
    Board source{};

    source.putPiece(W_PAWN, E2);
    position.setBoard(source);

    source.movePiece(E2, E4);

    return position.board().pieceAt(E2) == W_PAWN &&
           position.board().isEmpty(E4) &&
           source.isEmpty(E2) &&
           source.pieceAt(E4) == W_PAWN;
}

constexpr bool testIndependentStateUpdates() {
    Position position{};
    Board board{};

    board.putPiece(W_ROOK, A1);

    position.setSideToMove(BLACK);
    position.setHalfmoveClock(25);
    position.setFullmoveNumber(30);

    position.setBoard(board);

    if (position.sideToMove() != BLACK ||
        position.halfmoveClock() != 25 ||
        position.fullmoveNumber() != 30) {
        return false;
    }

    position.setSideToMove(WHITE);

    if (position.halfmoveClock() != 25 ||
        position.fullmoveNumber() != 30) {
        return false;
    }

    position.setHalfmoveClock(50);

    return position.sideToMove() == WHITE &&
           position.fullmoveNumber() == 30 &&
           position.board().pieceAt(A1) == W_ROOK &&
           position.isConsistent();
}

constexpr bool testPositionClear() {
    Position position{};
    Board board{};

    board.putPiece(W_KING, E1);
    board.putPiece(B_KING, E8);

    position.setBoard(board);
    position.setSideToMove(BLACK);
    position.setHalfmoveClock(87);
    position.setFullmoveNumber(50);

    position.clear();

    if (position.board().occupancy() != EMPTY_BOARD ||
        position.sideToMove() != WHITE ||
        position.opponent() != BLACK ||
        position.halfmoveClock() != 0 ||
        position.fullmoveNumber() != 1 ||
        !position.isConsistent()) {
        return false;
    }

    // Clearing an already cleared position is safe.
    position.clear();

    return position.board().pieceCount() == 0 &&
           position.sideToMove() == WHITE &&
           position.halfmoveClock() == 0 &&
           position.fullmoveNumber() == 1 &&
           position.isConsistent();
}

constexpr bool testPositionCopy() {
    Position original{};
    Board board{};

    board.putPiece(W_KING, E1);
    board.putPiece(B_KING, E8);

    original.setBoard(board);
    original.setSideToMove(BLACK);
    original.setHalfmoveClock(20);
    original.setFullmoveNumber(15);

    Position copy = original;

    if (copy.board().occupancy() !=
            original.board().occupancy() ||
        copy.sideToMove() != BLACK ||
        copy.halfmoveClock() != 20 ||
        copy.fullmoveNumber() != 15) {
        return false;
    }

    copy.clear();

    return original.board().pieceCount() == 2 &&
           original.sideToMove() == BLACK &&
           original.halfmoveClock() == 20 &&
           original.fullmoveNumber() == 15 &&
           copy.board().pieceCount() == 0;
}

// Default state
static_assert(testDefaultPosition(),
              "Default position initialization failed");

// Game-state queries and mutation
static_assert(testPositionColors(),
              "Side-to-move handling failed");

static_assert(testPositionClocks(),
              "Position clock handling failed");

// Board storage
static_assert(testPositionBoard(),
              "Position board assignment failed");

static_assert(testAllPositionPieces(),
              "Exhaustive position piece storage failed");

static_assert(testBoardCopyIndependence(),
              "Position does not own an independent board");

// State preservation
static_assert(testIndependentStateUpdates(),
              "Independent state mutation failed");

static_assert(testPositionClear(),
              "Position clearing failed");

static_assert(testPositionCopy(),
              "Position copy semantics failed");

// Verify that the board cannot be modified through the accessor.
static_assert(std::is_same_v<
    decltype(std::declval<Position&>().board()),
    const Board&
>);

static_assert(std::is_same_v<
    decltype(std::declval<const Position&>().board()),
    const Board&
>);

} // namespace

namespace {

using namespace chess;

constexpr bool testDefaultCastlingRights() {
    Position position{};

    return position.castlingRights() == NO_CASTLING &&
           !position.hasCastlingRights(WHITE_CASTLING) &&
           !position.hasCastlingRights(BLACK_CASTLING) &&
           !position.hasCastlingRights(ALL_CASTLING) &&
           position.hasCastlingRights(NO_CASTLING) &&
           position.isConsistent();
}


constexpr bool testSetCastlingRights() {
    Position position{};

    for (int i = 0; i < 16; ++i) {
        const auto rights = static_cast<CastlingRights>(i);

        position.setCastlingRights(rights);

        if (position.castlingRights() != rights)
            return false;

        if (!position.isConsistent())
            return false;
    }

    return true;
}


constexpr bool testHasCastlingRights() {
    for (int stored = 0; stored < 16; ++stored) {
        Position position{};

        position.setCastlingRights(
            static_cast<CastlingRights>(stored)
        );

        for (int requested = 0; requested < 16; ++requested) {
            bool expected = true;

            // Independently inspect each requested right.
            for (int bit = 0; bit < 4; ++bit) {
                const int value = 1 << bit;

                const bool requestedBit =
                    (requested / value) % 2 != 0;

                const bool storedBit =
                    (stored / value) % 2 != 0;

                if (requestedBit && !storedBit) {
                    expected = false;
                    break;
                }
            }

            const bool actual = position.hasCastlingRights(
                static_cast<CastlingRights>(requested)
            );

            if (actual != expected)
                return false;
        }
    }

    return true;
}


constexpr bool testAddCastlingRights() {
    for (int initial = 0; initial < 16; ++initial) {
        for (int added = 0; added < 16; ++added) {
            Position position{};

            position.setCastlingRights(
                static_cast<CastlingRights>(initial)
            );

            position.addCastlingRights(
                static_cast<CastlingRights>(added)
            );

            int expected = 0;

            for (int bit = 0; bit < 4; ++bit) {
                const int value = 1 << bit;

                if ((initial / value) % 2 ||
                    (added / value) % 2) {
                    expected += value;
                }
            }

            if (position.castlingRights() != expected)
                return false;
        }
    }

    return true;
}


constexpr bool testRemoveCastlingRights() {
    for (int initial = 0; initial < 16; ++initial) {
        for (int removed = 0; removed < 16; ++removed) {
            Position position{};

            position.setCastlingRights(
                static_cast<CastlingRights>(initial)
            );

            position.removeCastlingRights(
                static_cast<CastlingRights>(removed)
            );

            int expected = 0;

            for (int bit = 0; bit < 4; ++bit) {
                const int value = 1 << bit;

                if ((initial / value) % 2 &&
                    !((removed / value) % 2)) {
                    expected += value;
                }
            }

            if (position.castlingRights() != expected)
                return false;
        }
    }

    return true;
}


constexpr bool testSequentialCastlingRemoval() {
    Position position{};

    position.setCastlingRights(ALL_CASTLING);

    position.removeCastlingRights(
        WHITE_KINGSIDE_CASTLING
    );

    if (position.castlingRights() != 14)
        return false;

    position.removeCastlingRights(
        WHITE_QUEENSIDE_CASTLING
    );

    if (position.castlingRights() != BLACK_CASTLING)
        return false;

    position.removeCastlingRights(
        BLACK_KINGSIDE_CASTLING
    );

    if (position.castlingRights() != BLACK_QUEENSIDE_CASTLING)
        return false;

    position.removeCastlingRights(
        BLACK_QUEENSIDE_CASTLING
    );

    return position.castlingRights() == NO_CASTLING &&
           position.isConsistent();
}


static_assert(testDefaultCastlingRights(),
              "Default castling rights failed");

static_assert(testSetCastlingRights(),
              "Castling rights assignment failed");

static_assert(testHasCastlingRights(),
              "Castling rights query failed");

static_assert(testAddCastlingRights(),
              "Adding castling rights failed");

static_assert(testRemoveCastlingRights(),
              "Removing castling rights failed");

static_assert(testSequentialCastlingRemoval(),
              "Sequential castling rights removal failed");

} // namespace

namespace {

using namespace chess;

constexpr bool testDefaultEnPassant() {
    Position position{};

    return position.enPassantSquare() == NO_SQUARE &&
           !position.hasEnPassantSquare() &&
           position.isConsistent();
}


constexpr bool testEnPassantAssignment() {
    Position position{};

    for (int i = 0; i < BOARD_SIZE; ++i) {
        const Square square = static_cast<Square>(i);

        if (!((i >= A3 && i <= H3) ||
              (i >= A6 && i <= H6))) {
            continue;
        }

        position.setEnPassantSquare(square);

        if (position.enPassantSquare() != square)
            return false;

        if (!position.hasEnPassantSquare())
            return false;

        if (!position.isConsistent())
            return false;
    }

    position.setEnPassantSquare(NO_SQUARE);

    return position.enPassantSquare() == NO_SQUARE &&
           !position.hasEnPassantSquare();
}


constexpr bool testClearEnPassant() {
    Position position{};

    for (int i = 0; i < BOARD_SIZE; ++i) {
        if (!((i >= A3 && i <= H3) ||
              (i >= A6 && i <= H6))) {
            continue;
        }

        position.setEnPassantSquare(
            static_cast<Square>(i)
        );

        position.clearEnPassantSquare();

        if (position.enPassantSquare() != NO_SQUARE)
            return false;

        if (position.hasEnPassantSquare())
            return false;
    }

    // Clearing an already empty target.
    position.clearEnPassantSquare();

    return position.isConsistent();
}


constexpr bool testReplaceEnPassant() {
    Position position{};

    position.setEnPassantSquare(E3);

    if (position.enPassantSquare() != E3)
        return false;

    position.setEnPassantSquare(D6);

    if (position.enPassantSquare() != D6)
        return false;

    position.setEnPassantSquare(NO_SQUARE);

    return position.enPassantSquare() == NO_SQUARE &&
           !position.hasEnPassantSquare();
}


static_assert(testDefaultEnPassant(),
              "Default en passant state failed");

static_assert(testEnPassantAssignment(),
              "En passant assignment failed");

static_assert(testClearEnPassant(),
              "Clearing en passant state failed");

static_assert(testReplaceEnPassant(),
              "Replacing en passant state failed");

} // namespace

namespace {

using namespace chess;

constexpr bool testExtendedPositionClear() {
    Position position{};
    Board board{};

    board.putPiece(W_KING, E1);
    board.putPiece(B_KING, E8);
    board.putPiece(W_PAWN, E4);

    position.setBoard(board);
    position.setSideToMove(BLACK);
    position.setHalfmoveClock(12);
    position.setFullmoveNumber(20);
    position.setCastlingRights(ALL_CASTLING);
    position.setEnPassantSquare(E3);

    position.clear();

    return position.board().occupancy() == EMPTY_BOARD &&
           position.board().pieceCount() == 0 &&
           position.sideToMove() == WHITE &&
           position.opponent() == BLACK &&
           position.halfmoveClock() == 0 &&
           position.fullmoveNumber() == 1 &&
           position.castlingRights() == NO_CASTLING &&
           position.enPassantSquare() == NO_SQUARE &&
           !position.hasEnPassantSquare() &&
           position.isConsistent();
}


constexpr bool testExtendedPositionCopy() {
    Position original{};
    Board board{};

    board.putPiece(W_KING, E1);
    board.putPiece(B_KING, E8);

    original.setBoard(board);
    original.setSideToMove(BLACK);
    original.setHalfmoveClock(15);
    original.setFullmoveNumber(30);
    original.setCastlingRights(ALL_CASTLING);
    original.setEnPassantSquare(E3);

    Position copy = original;

    if (copy.castlingRights() != ALL_CASTLING ||
        copy.enPassantSquare() != E3 ||
        copy.sideToMove() != BLACK ||
        copy.halfmoveClock() != 15 ||
        copy.fullmoveNumber() != 30 ||
        copy.board().pieceCount() != 2) {
        return false;
    }

    copy.removeCastlingRights(WHITE_CASTLING);
    copy.clearEnPassantSquare();
    copy.setSideToMove(WHITE);

    return original.castlingRights() == ALL_CASTLING &&
           original.enPassantSquare() == E3 &&
           original.sideToMove() == BLACK &&
           copy.castlingRights() == BLACK_CASTLING &&
           copy.enPassantSquare() == NO_SQUARE &&
           copy.sideToMove() == WHITE &&
           original.isConsistent() &&
           copy.isConsistent();
}


constexpr bool testExtendedStateIndependence() {
    Position position{};
    Board board{};

    board.putPiece(W_KING, E1);
    board.putPiece(B_KING, E8);

    position.setBoard(board);
    position.setSideToMove(BLACK);
    position.setHalfmoveClock(12);
    position.setFullmoveNumber(20);
    position.setCastlingRights(ALL_CASTLING);
    position.setEnPassantSquare(E3);

    position.removeCastlingRights(WHITE_CASTLING);

    if (position.enPassantSquare() != E3)
        return false;

    position.setHalfmoveClock(13);

    if (position.castlingRights() != BLACK_CASTLING ||
        position.enPassantSquare() != E3) {
        return false;
    }

    position.clearEnPassantSquare();

    if (position.castlingRights() != BLACK_CASTLING)
        return false;

    return position.board().pieceCount() == 2 &&
           position.board().pieceAt(E1) == W_KING &&
           position.board().pieceAt(E8) == B_KING &&
           position.sideToMove() == BLACK &&
           position.halfmoveClock() == 13 &&
           position.fullmoveNumber() == 20 &&
           position.isConsistent();
}


static_assert(testExtendedPositionClear(),
              "Extended position reset failed");

static_assert(testExtendedPositionCopy(),
              "Extended position copy failed");

static_assert(testExtendedStateIndependence(),
              "Extended position state independence failed");

} // namespace