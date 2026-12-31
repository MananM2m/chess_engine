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

}

void runMovegenTests() {
    requireMovegen(testMoveList(), "MoveList validation failed");
    requireMovegen(testStartingPieceMoves(), "Starting piece move generation failed");
    testMovegenPositions();
    testPseudoLegalKingSafety();
    testRandomPieceMoves();
    requireMovegen(testStartingPawnMoves(), "Incorrect starting pawn moves");
    testPawnMovePositions();

    std::cout << "All MoveList and pawn/non-pawn pseudo-legal move generation tests passed.\n";
}
