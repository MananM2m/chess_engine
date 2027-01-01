#include "engine/core/movelist.hpp"
#include "engine/core/movegen.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {

using namespace chess;

void requireMovegen(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

constexpr Move sampleMove(int index) noexcept {
    const Square from = static_cast<Square>(index % BOARD_SIZE);
    const Square to = static_cast<Square>((index / BOARD_SIZE + index + 1) % BOARD_SIZE);
    return Move(from, to, index % 2 == 0 ? QUIET_MOVE : CAPTURE);
}

constexpr bool testMoveList() {
    MoveList list{};

    if (!list.empty() || list.size() != 0 || list.begin() != list.end()) {
        return false;
    }

    for (int i = 0; i < MAX_MOVES; ++i) {
        list.push(sampleMove(i));
        if (list.size() != i + 1 || list.empty() || list[i] != sampleMove(i)) {
            return false;
        }
    }

    const MoveList& view = list;
    if (view.end() - view.begin() != MAX_MOVES) {
        return false;
    }

    int index = 0;
    for (const Move& move : view) {
        if (move != sampleMove(index++)) {
            return false;
        }
    }

    if (index != MAX_MOVES) {
        return false;
    }

    MoveList copy = list;
    list.clear();

    if (!list.empty() || list.size() != 0 || list.begin() != list.end() ||
        copy.size() != MAX_MOVES) {
        return false;
    }

    list.push(Move(E2, E4, DOUBLE_PAWN_PUSH));

    return list.size() == 1 &&
           list[0] == Move(E2, E4, DOUBLE_PAWN_PUSH) &&
           copy[0] == sampleMove(0);
}

static_assert(testMoveList());

constexpr bool testStartingPieceMoves() {
    Position position = Position::startingPosition();
    MoveList moves{};

    generatePieceMoves<KNIGHT>(position, moves);
    generatePieceMoves<BISHOP>(position, moves);
    generatePieceMoves<ROOK>(position, moves);
    generatePieceMoves<QUEEN>(position, moves);
    generatePieceMoves<KING>(position, moves);

    if (moves.size() != 4) {
        return false;
    }

    const std::array<Move, 4> expected = {
        Move(B1, A3), Move(B1, C3), Move(G1, F3), Move(G1, H3)
    };

    for (const Move& move : expected) {
        if (std::count(moves.begin(), moves.end(), move) != 1) {
            return false;
        }
    }

    return true;
}

static_assert(testStartingPieceMoves());

bool referenceCanReach(
    const Board& board,
    PieceType type,
    Square from,
    Square to
) {
    if (from == to) {
        return false;
    }

    const int dr = rankOf(to) - rankOf(from);
    const int df = fileOf(to) - fileOf(from);
    const int ar = std::abs(dr);
    const int af = std::abs(df);

    if (type == KNIGHT) {
        return (ar == 2 && af == 1) || (ar == 1 && af == 2);
    }

    if (type == KING) {
        return ar <= 1 && af <= 1;
    }

    const bool diagonal = ar == af;
    const bool orthogonal = dr == 0 || df == 0;

    if ((type == BISHOP && !diagonal) ||
        (type == ROOK && !orthogonal) ||
        (type == QUEEN && !diagonal && !orthogonal)) {
        return false;
    }

    const int rankStep = (dr > 0) - (dr < 0);
    const int fileStep = (df > 0) - (df < 0);
    int rank = rankOf(from) + rankStep;
    int file = fileOf(from) + fileStep;

    while (rank != rankOf(to) || file != fileOf(to)) {
        if (!board.isEmpty(makeSquare(rank, file))) {
            return false;
        }

        rank += rankStep;
        file += fileStep;
    }

    return true;
}

std::vector<Move> referenceMoves(const Position& position, PieceType type) {
    std::vector<Move> expected;
    const Board& board = position.board();
    const Color color = position.sideToMove();

    for (int s = 0; s < BOARD_SIZE; ++s) {
        const Square from = static_cast<Square>(s);

        if (board.pieceAt(from) != makePiece(color, type)) {
            continue;
        }

        for (int d = 0; d < BOARD_SIZE; ++d) {
            const Square to = static_cast<Square>(d);
            const Piece target = board.pieceAt(to);

            if (target != NO_PIECE &&
                (colorOf(target) == color || typeOf(target) == KING)) {
                continue;
            }

            if (referenceCanReach(board, type, from, to)) {
                expected.emplace_back(from, to, target == NO_PIECE ? QUIET_MOVE : CAPTURE);
            }
        }
    }

    return expected;
}

template<PieceType P>
void verifyPieceMoves(const Position& position) {
    MoveList actual{};
    const Move sentinel(A1, A2);
    actual.push(sentinel);
    const std::vector<Move> expected = referenceMoves(position, P);

    generatePieceMoves<P>(position, actual);

    requireMovegen(actual[0] == sentinel, "Generator overwrote existing moves");
    requireMovegen(actual.size() == static_cast<int>(expected.size()) + 1,
                   "Incorrect generated move count");

    for (const Move& move : expected) {
        requireMovegen(std::count(actual.begin() + 1, actual.end(), move) == 1,
                       "Missing move, duplicate move, or incorrect move flag");
    }
}

void verifyAllPieceMoves(const Position& position) {
    verifyPieceMoves<KNIGHT>(position);
    verifyPieceMoves<BISHOP>(position);
    verifyPieceMoves<ROOK>(position);
    verifyPieceMoves<QUEEN>(position);
    verifyPieceMoves<KING>(position);
}

void testMovegenPositions() {
    constexpr std::string_view fens[] = {
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq - 0 1",
        "7k/8/2P5/5p2/3N4/8/8/K7 w - - 0 1",
        "7k/8/3p4/8/3R1P2/8/8/K7 w - - 0 1",
        "7k/8/1p3P2/8/3B4/8/1P3p2/K7 w - - 0 1",
        "7k/8/3p4/8/3Q1P2/2p5/8/K7 w - - 0 1",
        "7k/8/8/8/8/5p2/4K3/8 w - - 0 1",
        "k3r3/8/8/8/8/8/4R3/4K3 w - - 0 1",
        "7k/8/8/8/8/8/8/K6R w - - 0 1",
        "4k3/8/8/8/8/8/4r3/K7 b - - 0 1"
    };

    for (const std::string_view fen : fens) {
        Position position{};
        requireMovegen(position.setFEN(fen), "Move generation FEN rejected");
        verifyAllPieceMoves(position);
    }
}

void testPseudoLegalKingSafety() {
    Position pinned{};
    requireMovegen(pinned.setFEN("k3r3/8/8/8/8/8/4R3/4K3 w - - 0 1"),
                   "Pinned test FEN rejected");
    MoveList moves{};
    generatePieceMoves<ROOK>(pinned, moves);

    requireMovegen(std::count(moves.begin(), moves.end(), Move(E2, D2)) == 1,
                   "Pinned rook move excluded prematurely");

    Position king{};
    requireMovegen(king.setFEN("k3r3/8/8/8/8/8/8/4K3 w - - 0 1"),
                   "King safety test FEN rejected");

    moves.clear();
    generatePieceMoves<KING>(king, moves);
    requireMovegen(std::count(moves.begin(), moves.end(), Move(E1, E2)) == 1,
                   "Attacked king destination excluded prematurely");
}

constexpr bool testStartingPawnMoves() {
    Position position = Position::startingPosition();
    MoveList moves{};

    for (const Color color : {WHITE, BLACK}) {
        position.setSideToMove(color);
        moves.clear();
        generatePawnMoves(position, moves);

        if (moves.size() != 16) {
            return false;
        }

        const int rank = color == WHITE ? 1 : 6;
        const int step = color == WHITE ? 1 : -1;

        for (int file = 0; file < NUM_FILES; ++file) {
            const Square from = makeSquare(rank, file);
            const Move single(from, makeSquare(rank + step, file), QUIET_MOVE);
            const Move twice(from, makeSquare(rank + 2 * step, file), DOUBLE_PAWN_PUSH);
            if (std::count(moves.begin(), moves.end(), single) != 1 ||
                std::count(moves.begin(), moves.end(), twice) != 1) {
                return false;
            }
        }
    }

    return true;
}

static_assert(testStartingPawnMoves());

using PawnMoveGroups = std::array<std::vector<Move>, 3>;

void addReferencePawnMove(
    std::vector<Move>& moves,
    Square from,
    Square to,
    bool capture,
    bool promotion
) {
    if (!promotion) {
        moves.emplace_back(from, to, capture ? CAPTURE : QUIET_MOVE);
        return;
    }

    constexpr std::array<MoveFlag, 4> quietFlags = {
        KNIGHT_PROMOTION, BISHOP_PROMOTION, ROOK_PROMOTION, QUEEN_PROMOTION
    };

    constexpr std::array<MoveFlag, 4> captureFlags = {
        KNIGHT_PROMOTION_CAPTURE, BISHOP_PROMOTION_CAPTURE,
        ROOK_PROMOTION_CAPTURE, QUEEN_PROMOTION_CAPTURE
    };

    for (const MoveFlag flag : capture ? captureFlags : quietFlags) {
        moves.emplace_back(from, to, flag);
    }
}

PawnMoveGroups referencePawnMoves(const Position& position) {
    PawnMoveGroups result{};
    const Board& board = position.board();
    const Color color = position.sideToMove();
    const int step = color == WHITE ? 1 : -1;
    const int initialRank = color == WHITE ? 1 : 6;
    const int finalRank = color == WHITE ? 7 : 0;

    for (int s = 0; s < BOARD_SIZE; ++s) {
        const Square from = static_cast<Square>(s);

        if (board.pieceAt(from) != makePiece(color, PAWN)) {
            continue;
        }

        const int rank = rankOf(from);
        const int file = fileOf(from);
        const int nextRank = rank + step;
        const bool promotes = nextRank == finalRank;
        const Square forward = makeSquare(nextRank, file);

        if (isValidSquare(forward) && board.isEmpty(forward)) {
            addReferencePawnMove(result[0], from, forward, false, promotes);

            if (rank == initialRank) {
                const Square twice = makeSquare(rank + 2 * step, file);

                if (board.isEmpty(twice)) {
                    result[0].emplace_back(from, twice, DOUBLE_PAWN_PUSH);
                }
            }
        }

        for (const int df : {-1, 1}) {
            const Square target = makeSquare(nextRank, file + df);

            if (!isValidSquare(target)) {
                continue;
            }

            const Piece victim = board.pieceAt(target);

            if (victim != NO_PIECE &&
                colorOf(victim) != color &&
                typeOf(victim) != KING) {
                addReferencePawnMove(result[1], from, target, true, promotes);
            }

            if (position.hasEnPassantSquare() &&
                target == position.enPassantSquare() &&
                victim == NO_PIECE &&
                board.pieceAt(makeSquare(rank, file + df)) ==
                    makePiece(oppositeColor(color), PAWN)) {
                result[2].emplace_back(from, target, EN_PASSANT);
            }
        }
    }

    return result;
}

void verifyPawnMoveList(
    const MoveList& actual,
    const std::vector<Move>& expected
) {
    requireMovegen(actual.size() == static_cast<int>(expected.size()),
                   "Incorrect pawn move count");
    for (const Move& move : expected) {
        requireMovegen(std::count(actual.begin(), actual.end(), move) == 1,
                       "Missing, duplicate, or incorrectly flagged pawn move");
    }
}

void verifyPawnMoves(const Position& position) {
    const PawnMoveGroups expected = referencePawnMoves(position);
    MoveList pushes{}, captures{}, ep{}, combined{};

    generatePawnPushes(position, pushes);
    generatePawnCaptures(position, captures);
    generateEnPassantMoves(position, ep);
    generatePawnMoves(position, combined);

    verifyPawnMoveList(pushes, expected[0]);
    verifyPawnMoveList(captures, expected[1]);
    verifyPawnMoveList(ep, expected[2]);

    std::vector<Move> all;
    for (const auto& group : expected) {
        all.insert(all.end(), group.begin(), group.end());
    }

    verifyPawnMoveList(combined, all);
}

void testPawnMovePositions() {
    constexpr std::string_view fens[] = {
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq - 0 1",
        "7k/8/8/8/4p3/3P4/3PP3/K7 w - - 0 1",
        "7k/3pp3/3p4/4P3/8/8/8/K7 b - - 0 1",
        "7k/8/8/3n4/2P1P3/8/8/K7 w - - 0 1",
        "7k/8/8/2p1p3/3N4/8/8/K7 b - - 0 1",
        "r1b4k/1P6/8/8/8/8/8/K7 w - - 0 1",
        "7k/8/8/8/8/8/1p6/R1B4K b - - 0 1",
        "1r5k/P6P/8/8/8/8/8/K7 w - - 0 1",
        "7k/8/8/8/8/8/p6p/K5R1 b - - 0 1",
        "1k6/P7/8/8/8/8/8/K7 w - - 0 1",
        "7k/8/8/8/8/8/p7/1K6 b - - 0 1",
        "7k/8/8/2PpP3/8/8/8/K7 w - d6 0 2",
        "7k/8/8/2ppP3/8/8/8/K7 w - d6 0 2",
        "7k/8/8/3p4/8/8/8/K7 w - d6 0 2",
        "7k/8/8/8/2pPp3/8/8/K7 b - d3 0 2",
        "7k/8/8/8/2PPp3/8/8/K7 b - d3 0 2",
        "7k/8/8/8/3P4/8/8/K7 b - d3 0 2",
        "7k/8/8/pP6/8/8/8/K7 w - a6 0 2",
        "7k/8/8/8/6pP/8/8/K7 b - h3 0 2",
        "k3r3/8/8/3pP3/8/8/8/4K3 w - d6 0 2"
    };

    for (const std::string_view fen : fens) {
        Position position{};
        requireMovegen(position.setFEN(fen), "Pawn test FEN rejected");
        verifyPawnMoves(position);
    }

    Position pinned{};
    requireMovegen(pinned.setFEN(fens[20]), "Pinned en passant FEN rejected");
    MoveList moves{};
    generateEnPassantMoves(pinned, moves);
    requireMovegen(moves.size() == 1 && moves[0] == Move(E5, D6, EN_PASSANT),
                   "Pseudo-legal en passant filtered by king safety");
}

void testRandomPieceMoves() {
    std::mt19937_64 rng(42);

    for (int iteration = 0; iteration < 256; ++iteration) {
        Board board{};
        board.putPiece(W_KING, A1);
        board.putPiece(B_KING, H8);

        for (const Color color : {WHITE, BLACK}) {
            for (const PieceType type : {PAWN, KNIGHT, BISHOP, ROOK, QUEEN}) {
                const int count = type == QUEEN ? 1 : 2;

                for (int i = 0; i < count; ++i) {
                    if (rng() % 3 == 0) {
                        continue;
                    }

                    Square square;
                    do {
                        square = static_cast<Square>(rng() % BOARD_SIZE);
                    } while (!board.isEmpty(square) ||
                             (type == PAWN && (rankOf(square) == 0 || rankOf(square) == 7)));

                    board.putPiece(makePiece(color, type), square);
                }
            }
        }

        Position position{};
        position.setBoard(board);

        for (const Color color : {WHITE, BLACK}) {
            position.setSideToMove(color);
            verifyAllPieceMoves(position);
            verifyPawnMoves(position);
        }
    }
}

bool samePositionState(const Position& a, const Position& b) {
    if (a.sideToMove() != b.sideToMove() ||
        a.castlingRights() != b.castlingRights() ||
        a.enPassantSquare() != b.enPassantSquare() ||
        a.halfmoveClock() != b.halfmoveClock() ||
        a.fullmoveNumber() != b.fullmoveNumber()) {
        return false;
    }

    for (int p = 0; p < NUM_PIECES; ++p) {
        if (a.board().pieces(static_cast<Piece>(p)) !=
            b.board().pieces(static_cast<Piece>(p))) {
            return false;
        }
    }

    return true;
}

void testCastlingMoves() {
    struct CastleCase {
        std::string_view fen;
        bool kingside;
        bool queenside;
    };

    constexpr CastleCase cases[] = {
        {"r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1", true, true},
        {"r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1", true, true},
        {"r3k2r/8/8/8/8/8/8/R3K2R w Q - 0 1", false, true},
        {"r3k2r/8/8/8/8/8/8/R3K2R b k - 0 1", true, false},
        {"r3k2r/8/8/8/8/8/8/R3K2R w - - 0 1", false, false},
        {"4k3/8/8/8/8/8/8/RN2KB1R w KQ - 0 1", false, false},
        {"rn2kb1r/8/8/8/8/8/8/4K3 b kq - 0 1", false, false},
        {"k3r3/8/8/8/8/8/8/R3K2R w KQ - 0 1", false, false},
        {"k4r2/8/8/8/8/8/8/R3K2R w KQ - 0 1", false, true},
        {"k5r1/8/8/8/8/8/8/R3K2R w KQ - 0 1", false, true},
        {"k2r4/8/8/8/8/8/8/R3K2R w KQ - 0 1", true, false},
        {"k1r5/8/8/8/8/8/8/R3K2R w KQ - 0 1", true, false},
        {"kr6/8/8/8/8/8/8/R3K2R w KQ - 0 1", true, true},
        {"k6r/8/8/8/8/8/8/R3K2R w KQ - 0 1", true, true},
        {"r3k2r/8/8/8/8/8/8/K4R2 b kq - 0 1", false, true},
        {"r3k2r/8/8/8/8/8/8/K2R4 b kq - 0 1", true, false}
    };

    for (const auto& test : cases) {
        Position position{};
        requireMovegen(position.setFEN(test.fen), "Castling test FEN rejected");
        MoveList moves{};
        generateCastlingMoves(position, moves);
        const bool white = position.sideToMove() == WHITE;
        const Square from = white ? E1 : E8;

        requireMovegen(moves.size() == static_cast<int>(test.kingside) +
                                      static_cast<int>(test.queenside),
                       "Wrong castling move count");
        requireMovegen(std::count(moves.begin(), moves.end(),
                         Move(from, white ? G1 : G8, KING_CASTLE)) ==
                         static_cast<int>(test.kingside), "Wrong kingside castling");
        requireMovegen(std::count(moves.begin(), moves.end(),
                         Move(from, white ? C1 : C8, QUEEN_CASTLE)) ==
                         static_cast<int>(test.queenside), "Wrong queenside castling");
    }

    Position start = Position::startingPosition();
    MoveList moves{};
    moves.push(Move(A1, A2));
    generatePseudoLegalMoves(start, moves);
    requireMovegen(moves.size() == 20, "Unified generator must clear and generate 20 moves");
}

void verifyTransition(std::string_view beforeFen, Move move, std::string_view afterFen) {
    Position position{}, expected{};
    requireMovegen(position.setFEN(beforeFen), "Before FEN rejected");
    requireMovegen(expected.setFEN(afterFen), "After FEN rejected");
    const Position original = position;

    MoveList generated{};
    generatePseudoLegalMoves(position, generated);
    requireMovegen(std::count(generated.begin(), generated.end(), move) == 1,
                   "Transition move was not generated");

    UndoState undo{};
    undo.capturedPiece = B_QUEEN;
    undo.capturedSquare = H8;

    const Square capturedSquare = !move.isCapture() ? NO_SQUARE
        : move.isEnPassant() ? static_cast<Square>(
              position.sideToMove() == WHITE ? move.to() - 8 : move.to() + 8)
        : move.to();
    const Piece captured = capturedSquare == NO_SQUARE ? NO_PIECE
        : position.board().pieceAt(capturedSquare);

    position.makeMove(move, undo);

    requireMovegen(samePositionState(position, expected), "Incorrect post-move position");
    requireMovegen(undo.capturedPiece == captured && undo.capturedSquare == capturedSquare,
                   "Incorrect saved capture state");
    requireMovegen(undo.castlingRights == original.castlingRights() &&
                   undo.enPassantSquare == original.enPassantSquare() &&
                   undo.halfmoveClock == original.halfmoveClock() &&
                   undo.fullmoveNumber == original.fullmoveNumber(),
                   "Incorrect saved game state");

    position.unmakeMove(move, undo);
    requireMovegen(samePositionState(position, original), "Incorrect restored position");
}

void testMakeUnmakeTransitions() {
    verifyTransition("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        Move(E2, E4, DOUBLE_PAWN_PUSH),
        "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1");

    verifyTransition("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1",
        Move(E7, E5, DOUBLE_PAWN_PUSH),
        "rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq e6 0 2");

    verifyTransition("7k/8/8/3p4/8/8/8/K5N1 w - d6 0 2",
        Move(G1, F3), "7k/8/8/3p4/8/5N2/8/K7 b - - 1 2");

    verifyTransition("7k/8/8/3pP3/8/8/8/K7 w - d6 0 2",
        Move(E5, D6, EN_PASSANT), "7k/8/3P4/8/8/8/8/K7 b - - 0 2");
    verifyTransition("7k/8/8/8/3Pp3/8/8/K7 b - d3 0 2",
        Move(E4, D3, EN_PASSANT), "7k/8/8/8/8/3p4/8/K7 w - - 0 3");

    verifyTransition("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 7 4",
        Move(E1, G1, KING_CASTLE), "r3k2r/8/8/8/8/8/8/R4RK1 b kq - 8 4");
    verifyTransition("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 7 4",
        Move(E1, C1, QUEEN_CASTLE), "r3k2r/8/8/8/8/8/8/2KR3R b kq - 8 4");
    verifyTransition("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 7 4",
        Move(E8, G8, KING_CASTLE), "r4rk1/8/8/8/8/8/8/R3K2R w KQ - 8 5");
    verifyTransition("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 7 4",
        Move(E8, C8, QUEEN_CASTLE), "2kr3r/8/8/8/8/8/8/R3K2R w KQ - 8 5");
    verifyTransition("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 7 4",
        Move(A1, A8, CAPTURE), "R3k2r/8/8/8/8/8/8/4K2R b Kk - 0 4");
    verifyTransition("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 7 4",
        Move(H8, H1, CAPTURE), "r3k3/8/8/8/8/8/8/R3K2r w Qq - 0 5");
    verifyTransition("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 7 4",
        Move(H1, H2), "r3k2r/8/8/8/8/8/7R/R3K3 b Qkq - 8 4");
    verifyTransition("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 7 4",
        Move(E8, E7), "r6r/4k3/8/8/8/8/8/R3K2R w KQ - 8 5");
    verifyTransition("r3k3/1P6/8/8/8/8/8/4K3 w q - 3 1",
        Move(B7, A8, QUEEN_PROMOTION_CAPTURE), "Q3k3/8/8/8/8/8/8/4K3 b - - 0 1");
    verifyTransition("4k3/8/8/8/8/8/6p1/4K2R b K - 3 2",
        Move(G2, H1, KNIGHT_PROMOTION_CAPTURE), "4k3/8/8/8/8/8/8/4K2n w - - 0 3");
    verifyTransition("7k/P7/8/8/8/8/8/4K3 w - - 8 1",
        Move(A7, A8, ROOK_PROMOTION), "R6k/8/8/8/8/8/8/4K3 b - - 0 1");
    verifyTransition("4k3/8/8/8/8/8/7p/K7 b - - 8 2",
        Move(H2, H1, BISHOP_PROMOTION), "4k3/8/8/8/8/8/8/K6b w - - 0 3");
}

void testGeneratedMakeUnmake() {
    constexpr std::string_view fens[] = {
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 8 1",
        "r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 8 1",
        "r1b4k/1P6/8/8/8/8/8/K7 w - - 0 1",
        "7k/8/8/8/8/8/1p6/R1B4K b - - 0 1",
        "k3r3/8/8/3pP3/8/8/8/4K3 w - d6 0 2",
        "7k/8/8/8/2pPp3/8/8/K7 b - d3 0 2",
        "k3r3/8/8/8/8/8/4R3/4K3 w - - 0 1"
    };

    for (const auto fen : fens) {
        Position position{};
        requireMovegen(position.setFEN(fen), "Round-trip FEN rejected");
        const Position original = position;
        MoveList moves{};
        generatePseudoLegalMoves(position, moves);

        for (const Move move : moves) {
            UndoState undo{};
            position.makeMove(move, undo);
            requireMovegen(position.board().isConsistent(), "Inconsistent board after move");
            position.unmakeMove(move, undo);
            requireMovegen(samePositionState(position, original), "Generated move failed round trip");
        }
    }
}

void testRandomMoveSequences() {
    std::mt19937_64 rng(42);

    struct HistoryEntry {
        Move move;
        UndoState undo;
        Position before;
    };

    for (int game = 0; game < 32; ++game) {
        Position position = Position::startingPosition();
        std::vector<HistoryEntry> history;

        for (int ply = 0; ply < 32; ++ply) {
            MoveList candidates{}, legal{};
            generatePseudoLegalMoves(position, candidates);
            const Color mover = position.sideToMove();
            const Position original = position;

            for (const Move move : candidates) {
                UndoState undo{};
                position.makeMove(move, undo);
                if (!position.isInCheck(mover)) {
                    legal.push(move);
                }
                position.unmakeMove(move, undo);
                requireMovegen(samePositionState(position, original), "Random candidate failed restoration");
            }

            if (legal.empty()) {
                break;
            }

            const Move selected = legal[static_cast<int>(rng() % legal.size())];
            UndoState undo{};
            position.makeMove(selected, undo);
            history.push_back({selected, undo, original});
            requireMovegen(position.isValid(), "Legal sequence produced invalid position");
        }

        while (!history.empty()) {
            const HistoryEntry& entry = history.back();
            position.unmakeMove(entry.move, entry.undo);
            requireMovegen(samePositionState(position, entry.before), "History restoration failed");
            history.pop_back();
        }

        requireMovegen(samePositionState(position, Position::startingPosition()),
                       "Random game failed to restore starting position");
    }
}

}

void runMovegenTests() {
    requireMovegen(testMoveList(), "MoveList validation failed");
    requireMovegen(testStartingPieceMoves(), "Starting piece move generation failed");
    testMovegenPositions();
    testPseudoLegalKingSafety();
    testRandomPieceMoves();
    requireMovegen(testStartingPawnMoves(), "Incorrect starting pawn moves");
    testPawnMovePositions();
    testCastlingMoves();
    testMakeUnmakeTransitions();
    testGeneratedMakeUnmake();
    testRandomMoveSequences();

    std::cout << "All move generation and make/unmake tests passed.\n";
}
