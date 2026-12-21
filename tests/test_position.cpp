#include "engine/core/position.hpp"
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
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

namespace {

using namespace chess;

constexpr bool testStartingPositionLayout() {
    Position position{};
    position.setStartingPosition();

    // Independent reference representation.
    constexpr char expected[8][9] = {
        "RNBQKBNR",
        "PPPPPPPP",
        "........",
        "........",
        "........",
        "........",
        "pppppppp",
        "rnbqkbnr"
    };

    for (int rank = 0; rank < NUM_RANKS; ++rank) {
        for (int file = 0; file < NUM_FILES; ++file) {
            const Square square = makeSquare(rank, file);
            const Piece piece = position.board().pieceAt(square);

            if (pieceToChar(piece) != expected[rank][file])
                return false;
        }
    }

    return true;
}


constexpr bool testStartingPositionOccupancy() {
    Position position{};
    position.setStartingPosition();

    const Board& board = position.board();

    const Bitboard whiteExpected = RANK_1 | RANK_2;
    const Bitboard blackExpected = RANK_7 | RANK_8;

    return board.occupancy(WHITE) == whiteExpected &&
           board.occupancy(BLACK) == blackExpected &&
           board.occupancy() == (whiteExpected | blackExpected) &&
           board.emptySquares() ==
               ~(whiteExpected | blackExpected) &&
           board.pieceCount() == 32 &&
           countBits(board.emptySquares()) == 32;
}


constexpr bool testStartingPositionPieceCounts() {
    Position position{};
    position.setStartingPosition();

    const Board& board = position.board();

    constexpr int expected[NUM_PIECE_TYPES] = {
        8, // Pawns
        2, // Knights
        2, // Bishops
        2, // Rooks
        1, // Queen
        1  // King
    };

    for (int color = 0; color < NUM_COLORS; ++color) {
        const Color c = static_cast<Color>(color);

        if (board.pieceCount(c) != 16)
            return false;

        for (int type = 0; type < NUM_PIECE_TYPES; ++type) {
            const PieceType t = static_cast<PieceType>(type);

            if (board.pieceCount(c, t) != expected[type])
                return false;
        }
    }

    for (int type = 0; type < NUM_PIECE_TYPES; ++type) {
        const PieceType t = static_cast<PieceType>(type);

        if (board.pieceCount(t) != 2 * expected[type])
            return false;
    }

    return board.pieceCount() == 32;
}


constexpr bool testStartingPositionBitboards() {
    Position position{};
    position.setStartingPosition();

    const Board& board = position.board();

    return
        board.pieces(W_PAWN) == RANK_2 &&
        board.pieces(B_PAWN) == RANK_7 &&

        board.pieces(W_KNIGHT) ==
            (squareMask(B1) | squareMask(G1)) &&
        board.pieces(B_KNIGHT) ==
            (squareMask(B8) | squareMask(G8)) &&

        board.pieces(W_BISHOP) ==
            (squareMask(C1) | squareMask(F1)) &&
        board.pieces(B_BISHOP) ==
            (squareMask(C8) | squareMask(F8)) &&

        board.pieces(W_ROOK) ==
            (squareMask(A1) | squareMask(H1)) &&
        board.pieces(B_ROOK) ==
            (squareMask(A8) | squareMask(H8)) &&

        board.pieces(W_QUEEN) == squareMask(D1) &&
        board.pieces(B_QUEEN) == squareMask(D8) &&

        board.pieces(W_KING) == squareMask(E1) &&
        board.pieces(B_KING) == squareMask(E8);
}


constexpr bool testStartingKingSquares() {
    Position position{};
    position.setStartingPosition();

    return position.board().kingSquare(WHITE) == E1 &&
           position.board().kingSquare(BLACK) == E8;
}


static_assert(testStartingPositionLayout(),
              "Starting position piece placement failed");

static_assert(testStartingPositionOccupancy(),
              "Starting position occupancy failed");

static_assert(testStartingPositionPieceCounts(),
              "Starting position piece counts failed");

static_assert(testStartingPositionBitboards(),
              "Starting position bitboards failed");

static_assert(testStartingKingSquares(),
              "Starting position king locations failed");

} // namespace

namespace {

using namespace chess;

constexpr bool testStartingPositionState() {
    Position position{};
    position.setStartingPosition();

    return position.sideToMove() == WHITE &&
           position.opponent() == BLACK &&
           position.halfmoveClock() == 0 &&
           position.fullmoveNumber() == 1 &&
           position.castlingRights() == ALL_CASTLING &&
           position.hasCastlingRights(WHITE_CASTLING) &&
           position.hasCastlingRights(BLACK_CASTLING) &&
           position.enPassantSquare() == NO_SQUARE &&
           !position.hasEnPassantSquare() &&
           position.isConsistent();
}


// Test-only comparison of complete stored position state.
constexpr bool compareCompletePositionState(
    const Position& a,
    const Position& b
) {
    for (int i = 0; i < NUM_PIECES; ++i) {
        const Piece piece = static_cast<Piece>(i);

        if (a.board().pieces(piece) !=
            b.board().pieces(piece)) {
            return false;
        }
    }

    return a.sideToMove() == b.sideToMove() &&
           a.halfmoveClock() == b.halfmoveClock() &&
           a.fullmoveNumber() == b.fullmoveNumber() &&
           a.castlingRights() == b.castlingRights() &&
           a.enPassantSquare() == b.enPassantSquare();
}


constexpr bool testStartingPositionReset() {
    Position position{};
    Board board{};

    board.putPiece(W_QUEEN, E4);
    board.putPiece(B_ROOK, A1);
    board.putPiece(W_KING, H3);
    board.putPiece(B_KING, C6);

    position.setBoard(board);
    position.setSideToMove(BLACK);
    position.setHalfmoveClock(23);
    position.setFullmoveNumber(42);
    position.setCastlingRights(NO_CASTLING);
    position.setEnPassantSquare(E3);

    position.setStartingPosition();

    Position expected{};
    expected.setStartingPosition();

    return compareCompletePositionState(position, expected) &&
           position.isConsistent();
}


constexpr bool testStartingPositionIdempotence() {
    Position position{};
    position.setStartingPosition();

    const Position expected = position;

    for (int i = 0; i < 5; ++i) {
        position.setStartingPosition();

        if (!compareCompletePositionState(position, expected))
            return false;

        if (!position.isConsistent())
            return false;
    }

    return true;
}


constexpr bool testStartingPositionFactory() {
    const Position factoryPosition =
        Position::startingPosition();

    Position initializedPosition{};
    initializedPosition.setStartingPosition();

    return compareCompletePositionState(
               factoryPosition,
               initializedPosition
           ) &&
           factoryPosition.board().pieceCount() == 32 &&
           factoryPosition.isConsistent();
}


constexpr bool testStartingPositionFactoryIndependence() {
    Position first = Position::startingPosition();
    Position second = Position::startingPosition();

    first.clear();

    return first.board().pieceCount() == 0 &&
           first.castlingRights() == NO_CASTLING &&
           second.board().pieceCount() == 32 &&
           second.castlingRights() == ALL_CASTLING &&
           second.board().kingSquare(WHITE) == E1 &&
           second.board().kingSquare(BLACK) == E8;
}


constexpr bool testDefaultPositionRemainsEmpty() {
    const Position position{};

    return position.board().occupancy() == EMPTY_BOARD &&
           position.board().pieceCount() == 0 &&
           position.castlingRights() == NO_CASTLING &&
           position.enPassantSquare() == NO_SQUARE &&
           position.sideToMove() == WHITE &&
           position.halfmoveClock() == 0 &&
           position.fullmoveNumber() == 1 &&
           position.isConsistent();
}


static_assert(testStartingPositionState(),
              "Starting position game state failed");

static_assert(testStartingPositionReset(),
              "Starting position reset failed");

static_assert(testStartingPositionIdempotence(),
              "Starting position initialization is not idempotent");

static_assert(testStartingPositionFactory(),
              "Starting position factory failed");

static_assert(testStartingPositionFactoryIndependence(),
              "Starting position factory independence failed");

static_assert(testDefaultPositionRemainsEmpty(),
              "Default position should remain empty");

} // namespace

namespace {

using namespace chess;

constexpr std::string_view STARTING_FEN =
    "rnbqkbnr/pppppppp/8/8/8/8/"
    "PPPPPPPP/RNBQKBNR w KQkq - 0 1";

constexpr std::string_view EMPTY_FEN =
    "8/8/8/8/8/8/8/8 w - - 0 1";

constexpr std::string_view E4_FEN =
    "rnbqkbnr/pppppppp/8/8/4P3/8/"
    "PPPP1PPP/RNBQKBNR b KQkq e3 0 1";

constexpr std::string_view EN_PASSANT_FEN =
    "4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 2";


void checkFEN(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}


void testStartingFEN() {
    Position position = Position::startingPosition();

    checkFEN(
        position.toFEN() == STARTING_FEN,
        "Starting position serialization failed"
    );

    Position parsed{};

    checkFEN(
        parsed.setFEN(STARTING_FEN),
        "Starting position parsing failed"
    );

    checkFEN(
        compareCompletePositionState(position, parsed),
        "Starting position parsing produced incorrect state"
    );
}


void testEmptyFEN() {
    Position position{};

    checkFEN(
        position.toFEN() == EMPTY_FEN,
        "Empty position serialization failed"
    );

    position.setStartingPosition();

    checkFEN(
        position.setFEN(EMPTY_FEN),
        "Empty position parsing failed"
    );

    checkFEN(
        position.board().occupancy() == EMPTY_BOARD &&
        position.castlingRights() == NO_CASTLING &&
        position.enPassantSquare() == NO_SQUARE &&
        position.sideToMove() == WHITE &&
        position.halfmoveClock() == 0 &&
        position.fullmoveNumber() == 1,
        "Empty position state incorrect"
    );
}


void testE4FEN() {
    Position position{};

    checkFEN(position.setFEN(E4_FEN),
             "E4 position parsing failed");

    checkFEN(
        position.board().pieceAt(E4) == W_PAWN &&
        position.board().pieceAt(E2) == NO_PIECE &&
        position.board().pieceCount() == 32 &&
        position.sideToMove() == BLACK &&
        position.enPassantSquare() == E3 &&
        position.castlingRights() == ALL_CASTLING &&
        position.halfmoveClock() == 0 &&
        position.fullmoveNumber() == 1 &&
        position.isConsistent(),
        "E4 position state incorrect"
    );

    checkFEN(position.toFEN() == E4_FEN,
             "E4 position serialization failed");
}


void testEnPassantFEN() {
    Position position{};

    checkFEN(position.setFEN(EN_PASSANT_FEN),
             "En passant position parsing failed");

    checkFEN(
        position.board().pieceAt(E5) == W_PAWN &&
        position.board().pieceAt(D5) == B_PAWN &&
        position.board().kingSquare(WHITE) == E1 &&
        position.board().kingSquare(BLACK) == E8 &&
        position.board().pieceCount() == 4 &&
        position.enPassantSquare() == D6 &&
        position.sideToMove() == WHITE &&
        position.fullmoveNumber() == 2,
        "En passant position state incorrect"
    );

    checkFEN(position.toFEN() == EN_PASSANT_FEN,
             "En passant serialization failed");
}

} // namespace

namespace {

void testAllFENCastingCombinations() {
    constexpr std::string_view rightsStrings[] = {
        "-", "K", "Q", "KQ",
        "k", "Kk", "Qk", "KQk",
        "q", "Kq", "Qq", "KQq",
        "kq", "Kkq", "Qkq", "KQkq"
    };

    for (int i = 0; i < 16; ++i) {
        const std::string fen =
            "r3k2r/8/8/8/8/8/8/R3K2R w " +
            std::string(rightsStrings[i]) +
            " - 0 1";

        Position position{};

        checkFEN(position.setFEN(fen),
                 "Castling FEN parsing failed");

        checkFEN(
            position.castlingRights() ==
                static_cast<CastlingRights>(i),
            "Castling FEN produced incorrect mask"
        );

        checkFEN(position.toFEN() == fen,
                 "Castling FEN serialization failed");
    }
}


void testAllFENEnPassantSquares() {
    for (int rank = 0; rank < 8; ++rank) {
        if (rank != 2 && rank != 5)
            continue;

        for (int file = 0; file < 8; ++file) {
            const Square square = makeSquare(rank, file);
            const char side = rank == 2 ? 'b' : 'w';

            std::string coordinates;
            coordinates += static_cast<char>('a' + file);
            coordinates += static_cast<char>('1' + rank);

            const std::string fen =
                std::string("4k3/8/8/8/8/8/8/4K3 ") +
                side + " - " + coordinates + " 0 1";

            Position position{};

            checkFEN(position.setFEN(fen),
                     "En passant target parsing failed");

            checkFEN(position.enPassantSquare() == square,
                     "Incorrect en passant target");

            checkFEN(position.toFEN() == fen,
                     "En passant target serialization failed");
        }
    }
}

} // namespace

namespace {

void testFENRoundTrips() {
    constexpr std::string_view positions[] = {
        STARTING_FEN,
        EMPTY_FEN,
        E4_FEN,
        EN_PASSANT_FEN,

        "8/8/4k3/8/3K4/8/4P3/8 w - - 12 40",

        "r3k2r/8/8/8/8/8/8/R3K2R b Kq - 19 50",

        "4k3/8/2n5/3pP3/8/2N5/8/4K3 "
        "w - d6 0 25",

        "QQQQQQQQ/QQQQQQQQ/QQQQQQQQ/QQQQQQQQ/"
        "qqqqqqqq/qqqqqqqq/qqqqqqqq/qqqqqqqq "
        "b - - 0 1"
    };

    for (std::string_view fen : positions) {
        Position original{};

        checkFEN(original.setFEN(fen),
                 "Reference FEN parsing failed");

        checkFEN(original.isConsistent(),
                 "Parsed position inconsistent");

        const std::string serialized = original.toFEN();

        checkFEN(serialized == fen,
                 "FEN round trip failed");

        Position restored{};

        checkFEN(restored.setFEN(serialized),
                 "Serialized position reparsing failed");

        checkFEN(
            compareCompletePositionState(original, restored),
            "FEN round trip changed position state"
        );
    }
}


void testSinglePieceFENRoundTrips() {
    for (int piece = 0; piece < NUM_PIECES; ++piece) {
        for (int square = 0; square < BOARD_SIZE; ++square) {
            Board board{};

            board.putPiece(
                static_cast<Piece>(piece),
                static_cast<Square>(square)
            );

            Position original{};
            original.setBoard(board);

            Position restored{};

            checkFEN(
                restored.setFEN(original.toFEN()),
                "Single-piece FEN parsing failed"
            );

            checkFEN(
                compareCompletePositionState(original, restored),
                "Single-piece FEN round trip failed"
            );
        }
    }
}


void testFENNormalization() {
    Position position{};

    checkFEN(
        position.setFEN(
            "  4k3/8/8/8/8/8/8/4K3   w   qK   -   000   001  "
        ),
        "FEN normalization input rejected"
    );

    checkFEN(
        position.toFEN() ==
            "4k3/8/8/8/8/8/8/4K3 w Kq - 0 1",
        "FEN normalization failed"
    );
}

} // namespace

namespace {

void testInvalidFEN() {
    constexpr std::string_view invalid[] = {

        // Incorrect field count
        "",
        "8/8/8/8/8/8/8/8",
        "8/8/8/8/8/8/8/8 w - - 0",
        "8/8/8/8/8/8/8/8 w - - 0 1 extra",

        // Incorrect number of ranks
        "8/8/8/8/8/8/8 w - - 0 1",
        "8/8/8/8/8/8/8/8/8 w - - 0 1",

        // Incorrect rank widths
        "7/8/8/8/8/8/8/8 w - - 0 1",
        "8P/8/8/8/8/8/8/8 w - - 0 1",
        "P8/8/8/8/8/8/8/8 w - - 0 1",
        "0/8/8/8/8/8/8/8 w - - 0 1",
        "9/8/8/8/8/8/8/8 w - - 0 1",
        "44/8/8/8/8/8/8/8 w - - 0 1",

        // Invalid characters and separators
        "X7/8/8/8/8/8/8/8 w - - 0 1",
        ".7/8/8/8/8/8/8/8 w - - 0 1",
        "8//8/8/8/8/8/8 w - - 0 1",
        "/8/8/8/8/8/8/8/8 w - - 0 1",
        "8/8/8/8/8/8/8/8/ w - - 0 1",

        // Invalid side to move
        "8/8/8/8/8/8/8/8 x - - 0 1",
        "8/8/8/8/8/8/8/8 W - - 0 1",
        "8/8/8/8/8/8/8/8 white - - 0 1",

        // Invalid castling rights
        "8/8/8/8/8/8/8/8 w KK - 0 1",
        "8/8/8/8/8/8/8/8 w KQK - 0 1",
        "8/8/8/8/8/8/8/8 w K- - 0 1",
        "8/8/8/8/8/8/8/8 w X - 0 1",
        "8/8/8/8/8/8/8/8 w -- - 0 1",

        // Invalid en passant
        "8/8/8/8/8/8/8/8 w - e4 0 1",
        "8/8/8/8/8/8/8/8 w - i3 0 1",
        "8/8/8/8/8/8/8/8 w - e9 0 1",
        "8/8/8/8/8/8/8/8 w - E3 0 1",
        "8/8/8/8/8/8/8/8 w - e 0 1",
        "8/8/8/8/8/8/8/8 w - -- 0 1",

        // Invalid halfmove clocks
        "8/8/8/8/8/8/8/8 w - - -1 1",
        "8/8/8/8/8/8/8/8 w - - +1 1",
        "8/8/8/8/8/8/8/8 w - - 1.5 1",
        "8/8/8/8/8/8/8/8 w - - 12x 1",

        // Invalid fullmove numbers
        "8/8/8/8/8/8/8/8 w - - 0 0",
        "8/8/8/8/8/8/8/8 w - - 0 -1",
        "8/8/8/8/8/8/8/8 w - - 0 +1",
        "8/8/8/8/8/8/8/8 w - - 0 1.5",
        "8/8/8/8/8/8/8/8 w - - 0 abc"
    };

    Position position{};

    checkFEN(position.setFEN(E4_FEN),
             "Initial test position parsing failed");

    const Position original = position;

    for (std::string_view fen : invalid) {
        if (position.setFEN(fen)) {
            std::cerr << "Incorrectly accepted FEN: "
                      << fen << '\n';

            throw std::runtime_error(
                "Invalid FEN accepted"
            );
        }

        checkFEN(
            compareCompletePositionState(position, original),
            "Failed FEN parsing modified original position"
        );
    }
}


void testFENClockBoundaries() {
    const std::string maxValue =
        std::to_string(std::numeric_limits<int>::max());

    const std::string prefix =
        "4k3/8/8/8/8/8/8/4K3 w - - ";

    Position position{};

    const std::string valid =
        prefix + maxValue + " " + maxValue;

    checkFEN(position.setFEN(valid),
             "Maximum clock values rejected");

    checkFEN(
        position.halfmoveClock() ==
            std::numeric_limits<int>::max() &&
        position.fullmoveNumber() ==
            std::numeric_limits<int>::max(),
        "Maximum clock values parsed incorrectly"
    );

    const Position original = position;

    const std::string overflow = maxValue + "0";

    checkFEN(
        !position.setFEN(prefix + overflow + " 1"),
        "Halfmove clock overflow accepted"
    );

    checkFEN(
        compareCompletePositionState(position, original),
        "Halfmove overflow modified position"
    );

    checkFEN(
        !position.setFEN(prefix + "0 " + overflow),
        "Fullmove number overflow accepted"
    );

    checkFEN(
        compareCompletePositionState(position, original),
        "Fullmove overflow modified position"
    );
}

} // namespace

void runFENTests() {
    testStartingFEN();
    testEmptyFEN();
    testE4FEN();
    testEnPassantFEN();

    testAllFENCastingCombinations();
    testAllFENEnPassantSquares();

    testFENRoundTrips();
    testSinglePieceFENRoundTrips();
    testFENNormalization();

    testInvalidFEN();
    testFENClockBoundaries();

    std::cout << "All FEN tests passed.\n";
}