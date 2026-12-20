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