#include "engine/core/board.hpp"

#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

using namespace chess;

// Our oracle is a simple mailbox, independent of Board's bitboard storage.
using Mailbox = std::array<Piece, BOARD_SIZE>;

constexpr Mailbox emptyMailbox() {
    Mailbox result{};
    result.fill(NO_PIECE);
    return result;
}

constexpr Bitboard expectedMask(int square) {
    return Bitboard{1} << square;
}

// Test all public read-only queries against the mailbox reference.
constexpr bool matches(const Board& board, const Mailbox& mailbox) {
    std::array<Bitboard, NUM_PIECES> expected{};
    std::array<int, NUM_PIECES> counts{};
    std::array<Bitboard, NUM_COLORS> occupied{};
    std::array<int, NUM_COLORS> colorCounts{};
    std::array<Bitboard, NUM_PIECE_TYPES> types{};
    std::array<int, NUM_PIECE_TYPES> typeCounts{};
    std::array<Square, NUM_COLORS> kings{};
    kings.fill(NO_SQUARE);
    int total = 0;

    for (int s = 0; s < BOARD_SIZE; ++s) {
        const Piece p = mailbox[s];
        const Square square = static_cast<Square>(s);
        const bool present = p != NO_PIECE;

        if (board.pieceAt(square) != p ||
            board.isOccupied(square) != present ||
            board.isEmpty(square) == present) {
            return false;
        }

        // Piece encoding: white = 0..5, black = 6..11.
        for (int c = 0; c < NUM_COLORS; ++c) {
            const bool belongs = present && static_cast<int>(p) / NUM_PIECE_TYPES == c;
            if (board.isOccupied(square, static_cast<Color>(c)) != belongs)
                return false;
        }

        if (!present)
            continue;

        const int index = static_cast<int>(p);
        const int c = index / NUM_PIECE_TYPES;
        const int t = index % NUM_PIECE_TYPES;
        const Bitboard mask = expectedMask(s);

        expected[index] |= mask;
        ++counts[index];
        occupied[c] |= mask;
        ++colorCounts[c];
        types[t] |= mask;
        ++typeCounts[t];
        ++total;

        // Board::kingSquare returns the lowest-indexed king if multiple exist.
        if (t == KING && kings[c] == NO_SQUARE)
            kings[c] = square;
    }

    const Bitboard all = occupied[WHITE] | occupied[BLACK];

    if (!board.isConsistent() ||
        board.occupancy() != all ||
        board.emptySquares() != ~all ||
        board.pieceCount() != total) {
        return false;
    }

    for (int c = 0; c < NUM_COLORS; ++c) {
        const Color color = static_cast<Color>(c);
        if (board.occupancy(color) != occupied[c] ||
            board.enemyOccupancy(color) != occupied[1 - c] ||
            board.pieceCount(color) != colorCounts[c] ||
            board.kingSquare(color) != kings[c]) {
            return false;
        }

        for (int t = 0; t < NUM_PIECE_TYPES; ++t) {
            const auto type = static_cast<PieceType>(t);
            const int index = c * NUM_PIECE_TYPES + t;

            if (board.pieces(color, type) != expected[index] ||
                board.pieceCount(color, type) != counts[index]) {
                return false;
            }
        }
    }

    for (int t = 0; t < NUM_PIECE_TYPES; ++t) {
        const auto type = static_cast<PieceType>(t);
        if (board.pieces(type) != types[t] ||
            board.pieceCount(type) != typeCounts[t]) {
            return false;
        }
    }

    for (int p = 0; p < NUM_PIECES; ++p) {
        const auto piece = static_cast<Piece>(p);
        if (board.pieces(piece) != expected[p] ||
            board.pieceCount(piece) != counts[p]) {
            return false;
        }
    }

    return true;
}

constexpr bool testEmptyBoard() {
    Board board{};
    const auto mailbox = emptyMailbox();
    if (!matches(board, mailbox))
        return false;

    for (int s = 0; s < BOARD_SIZE; ++s) {
        if (board.removePiece(static_cast<Square>(s)) != NO_PIECE)
            return false;
    }

    board.clear();
    board.clear();
    return matches(board, mailbox);
}

constexpr bool testMixedBoard() {
    Board board{};
    auto mailbox = emptyMailbox();

    board.putPiece(W_PAWN, E4); mailbox[E4] = W_PAWN;
    board.putPiece(B_PAWN, D5); mailbox[D5] = B_PAWN;
    board.putPiece(W_KING, E1); mailbox[E1] = W_KING;
    board.putPiece(B_KING, E8); mailbox[E8] = B_KING;
    board.putPiece(W_ROOK, A1); mailbox[A1] = W_ROOK;
    board.putPiece(B_ROOK, H8); mailbox[H8] = B_ROOK;

    if (!matches(board, mailbox))
        return false;

    if (board.removePiece(D5) != B_PAWN)
        return false;
    mailbox[D5] = NO_PIECE;

    board.movePiece(E4, D5);
    mailbox[D5] = W_PAWN;
    mailbox[E4] = NO_PIECE;

    if (!matches(board, mailbox))
        return false;

    // Copy construction and copy assignment preserve value semantics.
    Board copy = board;
    Board assigned{};
    assigned = board;
    if (!matches(copy, mailbox) || !matches(assigned, mailbox))
        return false;

    copy.clear();
    if (!matches(copy, emptyMailbox()) || !matches(board, mailbox))
        return false;

    assigned.movePiece(A1, A8);
    auto assignedMailbox = mailbox;
    assignedMailbox[A1] = NO_PIECE;
    assignedMailbox[A8] = W_ROOK;
    return matches(assigned, assignedMailbox) && matches(board, mailbox);
}

constexpr bool testStartingBoard() {
    Board board{};
    auto mailbox = emptyMailbox();

    constexpr std::array<Piece, NUM_FILES> whiteBack = {
        W_ROOK, W_KNIGHT, W_BISHOP, W_QUEEN,
        W_KING, W_BISHOP, W_KNIGHT, W_ROOK
    };
    constexpr std::array<Piece, NUM_FILES> blackBack = {
        B_ROOK, B_KNIGHT, B_BISHOP, B_QUEEN,
        B_KING, B_BISHOP, B_KNIGHT, B_ROOK
    };

    for (int f = 0; f < NUM_FILES; ++f) {
        mailbox[f] = whiteBack[f];
        mailbox[8 + f] = W_PAWN;
        mailbox[48 + f] = B_PAWN;
        mailbox[56 + f] = blackBack[f];
    }

    for (int s = 0; s < BOARD_SIZE; ++s) {
        if (mailbox[s] != NO_PIECE)
            board.putPiece(mailbox[s], static_cast<Square>(s));
    }

    return matches(board, mailbox) &&
           board.occupancy(WHITE) == 0x000000000000FFFFULL &&
           board.occupancy(BLACK) == 0xFFFF000000000000ULL &&
           board.emptySquares() == 0x0000FFFFFFFF0000ULL &&
           board.pieceCount() == 32 &&
           board.pieceCount(PAWN) == 16 &&
           board.kingSquare(WHITE) == E1 &&
           board.kingSquare(BLACK) == E8;
}

constexpr bool testFullBoard() {
    Board board{};
    auto mailbox = emptyMailbox();

    // Structurally valid, but deliberately not legal chess.
    for (int s = 0; s < BOARD_SIZE; ++s) {
        const Piece p = static_cast<Piece>(s % NUM_PIECES);
        board.putPiece(p, static_cast<Square>(s));
        mailbox[s] = p;
    }

    if (!matches(board, mailbox) ||
        board.occupancy() != FULL_BOARD ||
        board.emptySquares() != EMPTY_BOARD ||
        board.pieceCount() != BOARD_SIZE) {
        return false;
    }

    for (int s = BOARD_SIZE - 1; s >= 0; --s) {
        if (board.removePiece(static_cast<Square>(s)) != mailbox[s])
            return false;
        mailbox[s] = NO_PIECE;
    }

    return matches(board, mailbox);
}

constexpr bool testKingLookup() {
    Board board{};
    if (board.kingSquare(WHITE) != NO_SQUARE ||
        board.kingSquare(BLACK) != NO_SQUARE)
        return false;

    board.putPiece(W_KING, H8);
    board.putPiece(W_KING, A1);
    board.putPiece(B_KING, E4);

    if (board.kingSquare(WHITE) != A1 || board.kingSquare(BLACK) != E4)
        return false;

    if (board.removePiece(A1) != W_KING || board.kingSquare(WHITE) != H8)
        return false;

    if (board.removePiece(H8) != W_KING || board.kingSquare(WHITE) != NO_SQUARE)
        return false;

    return board.isConsistent() && board.kingSquare(BLACK) == E4;
}

static_assert(testEmptyBoard(), "Empty board and empty removal");
static_assert(testMixedBoard(), "Mixed board, capture, movement, and copies");
static_assert(testStartingBoard(), "Starting position and occupancy masks");
static_assert(testFullBoard(), "Full board and complete removal");
static_assert(testKingLookup(), "King lookup and missing/multiple kings");

// Runtime checks remain enabled even when assertions are disabled by NDEBUG.
void require(bool condition, const char* test, int piece = -1,
             int from = -1, int to = -1) {
    if (!condition) {
        std::cerr << "FAIL: " << test
                  << " [piece=" << piece << ", from=" << from
                  << ", to=" << to << "]\n";
        std::exit(EXIT_FAILURE);
    }
}

void testAllPlacementsAndRemovals() {
    for (int p = 0; p < NUM_PIECES; ++p) {
        const auto piece = static_cast<Piece>(p);
        for (int s = 0; s < BOARD_SIZE; ++s) {
            Board board{};
            auto mailbox = emptyMailbox();
            const auto square = static_cast<Square>(s);

            board.putPiece(piece, square);
            mailbox[s] = piece;
            require(matches(board, mailbox), "All placements", p, s);

            require(board.removePiece(square) == piece, "Remove piece identity", p, s);
            mailbox[s] = NO_PIECE;
            require(matches(board, mailbox), "All removals", p, s);

            require(board.removePiece(square) == NO_PIECE, "Repeat removal", p, s);
            require(matches(board, mailbox), "Repeat removal unchanged", p, s);
        }
    }
}

void testAllMovements() {
    for (int p = 0; p < NUM_PIECES; ++p) {
        const auto piece = static_cast<Piece>(p);
        // Use a different piece as an unrelated bystander.
        const int other = (p + 1) % NUM_PIECES;
        const auto bystander = static_cast<Piece>(other);

        for (int from = 0; from < BOARD_SIZE; ++from) {
            for (int to = 0; to < BOARD_SIZE; ++to) {
                if (from == to)
                    continue;

                int guard = (from + 1) % BOARD_SIZE;
                if (guard == to)
                    guard = (guard + 1) % BOARD_SIZE;

                Board board{};
                board.putPiece(piece, static_cast<Square>(from));
                board.putPiece(bystander, static_cast<Square>(guard));

                board.movePiece(static_cast<Square>(from), static_cast<Square>(to));

                const Bitboard target = expectedMask(to);
                const Bitboard guardMask = expectedMask(guard);

                require(board.pieceAt(static_cast<Square>(from)) == NO_PIECE &&
                        board.pieceAt(static_cast<Square>(to)) == piece &&
                        board.pieceAt(static_cast<Square>(guard)) == bystander &&
                        board.pieces(piece) == target &&
                        board.pieces(bystander) == guardMask &&
                        board.occupancy() == (target | guardMask) &&
                        board.pieceCount() == 2 && board.isConsistent(),
                        "All forward movements", p, from, to);

                for (int q = 0; q < NUM_PIECES; ++q) {
                    const Bitboard expected = q == p ? target :
                                             q == other ? guardMask : EMPTY_BOARD;
                    require(board.pieces(static_cast<Piece>(q)) == expected,
                            "Unrelated piece bitboards unchanged", p, from, to);
                }

                // Reverse every movement and verify the original board.
                board.movePiece(static_cast<Square>(to), static_cast<Square>(from));
                require(board.pieces(piece) == expectedMask(from) &&
                        board.pieces(bystander) == guardMask &&
                        board.occupancy() == (expectedMask(from) | guardMask) &&
                        board.pieceAt(static_cast<Square>(to)) == NO_PIECE &&
                        board.pieceCount() == 2 && board.isConsistent(),
                        "Reverse movements", p, from, to);
            }
        }
    }
}

void testDeterministicMutationSequences() {
    constexpr std::uint64_t seed = 42;
    constexpr int steps = 10000;
    std::mt19937_64 rng(seed);
    Board board{};
    auto mailbox = emptyMailbox();
    std::array<int, 5> applied{};

    for (int step = 0; step < steps; ++step) {
        const int action = static_cast<int>(rng() % 5);
        const auto from = static_cast<Square>(rng() % BOARD_SIZE);
        const auto to = static_cast<Square>(rng() % BOARD_SIZE);
        const auto piece = static_cast<Piece>(rng() % NUM_PIECES);

        switch (action) {
        case 0: // Placements (including occupancy precondition).
            if (mailbox[to] == NO_PIECE) {
                board.putPiece(piece, to);
                mailbox[to] = piece;
                ++applied[action];
            }
            break;
        case 1: // Removal, including empty squares.
            require(board.removePiece(from) == mailbox[from], "Random removal", step, from);
            mailbox[from] = NO_PIECE;
            ++applied[action];
            break;
        case 2: // Ordinary physical movement.
            if (from != to && mailbox[from] != NO_PIECE && mailbox[to] == NO_PIECE) {
                board.movePiece(from, to);
                mailbox[to] = mailbox[from];
                mailbox[from] = NO_PIECE;
                ++applied[action];
            }
            break;
        case 3: // Capture simulation: enemy removal followed by movement.
            if (from != to && mailbox[from] != NO_PIECE && mailbox[to] != NO_PIECE &&
                static_cast<int>(mailbox[from]) / NUM_PIECE_TYPES !=
                static_cast<int>(mailbox[to]) / NUM_PIECE_TYPES) {
                require(board.removePiece(to) == mailbox[to], "Random capture identity", step, from, to);
                board.movePiece(from, to);
                mailbox[to] = mailbox[from];
                mailbox[from] = NO_PIECE;
                ++applied[action];
            }
            break;
        case 4: // Occasionally reset, allowing long populated sequences.
            if (rng() % 32 == 0) {
                board.clear();
                mailbox.fill(NO_PIECE);
                ++applied[action];
            }
            break;
        }

        require(matches(board, mailbox), "Random sequence matches mailbox", step, from, to);
    }

    for (int action = 0; action < 5; ++action)
        require(applied[action] > 0, "Random action coverage", action);

    std::cout << "  Random actions applied: placement=" << applied[0]
              << ", removal=" << applied[1] << ", movement=" << applied[2]
              << ", capture=" << applied[3] << ", clear=" << applied[4] << '\n';
}



} // namespace

void runBoardTests() {
    std::cout << "Chess Engine - Board Tests\n";

    testAllPlacementsAndRemovals();
    testAllMovements();
    testDeterministicMutationSequences();

    std::cout << "All board tests passed.\n";
}

#include <sstream>
#include <stdexcept>

void runBitboardOutputTests() {
    std::ostringstream out;

    chess::printBitboard(chess::squareMask(chess::A1), out);

    const std::string result = out.str();

    if (result.find("1  1 . . . . . . .\n") == std::string::npos) {
        throw std::runtime_error(
            "Bitboard visualization failed to print squares to output stream"
        );
    }

    if (result.find("Hex: 0x0000000000000001") == std::string::npos) {
        throw std::runtime_error("Incorrect hexadecimal output");
    }

    if (result.find("Set bits: 1") == std::string::npos) {
        throw std::runtime_error("Incorrect population count output");
    }
}

namespace {

using namespace chess;

std::string getBoardOutput(const Board& board) {
    std::ostringstream out;

    printBoard(board, out);

    return out.str();
}

void checkBoardOutput(
    const Board& board,
    const std::string& expected,
    const char* testName
) {
    const std::string actual = getBoardOutput(board);

    if (actual != expected) {
        std::cerr << testName << " failed\n"
                  << "Expected:\n" << expected
                  << "Actual:\n" << actual;

        throw std::runtime_error(testName);
    }
}

void testEmptyBoardOutput() {
    Board board{};

    const std::string expected =
        "8  . . . . . . . .\n"
        "7  . . . . . . . .\n"
        "6  . . . . . . . .\n"
        "5  . . . . . . . .\n"
        "4  . . . . . . . .\n"
        "3  . . . . . . . .\n"
        "2  . . . . . . . .\n"
        "1  . . . . . . . .\n"
        "   a b c d e f g h\n";

    checkBoardOutput(board, expected, "Empty board output");
}

void testStartingBoardOutput() {
    Board board{};

    constexpr Piece whiteBackRank[] = {
        W_ROOK, W_KNIGHT, W_BISHOP, W_QUEEN,
        W_KING, W_BISHOP, W_KNIGHT, W_ROOK
    };

    constexpr Piece blackBackRank[] = {
        B_ROOK, B_KNIGHT, B_BISHOP, B_QUEEN,
        B_KING, B_BISHOP, B_KNIGHT, B_ROOK
    };

    for (int file = 0; file < NUM_FILES; ++file) {
        board.putPiece(
            whiteBackRank[file], makeSquare(0, file)
        );

        board.putPiece(W_PAWN, makeSquare(1, file));
        board.putPiece(B_PAWN, makeSquare(6, file));

        board.putPiece(
            blackBackRank[file], makeSquare(7, file)
        );
    }

    const std::string expected =
        "8  r n b q k b n r\n"
        "7  p p p p p p p p\n"
        "6  . . . . . . . .\n"
        "5  . . . . . . . .\n"
        "4  . . . . . . . .\n"
        "3  . . . . . . . .\n"
        "2  P P P P P P P P\n"
        "1  R N B Q K B N R\n"
        "   a b c d e f g h\n";

    checkBoardOutput(board, expected, "Starting board output");
}

void testCornerBoardOutput() {
    Board board{};

    board.putPiece(W_ROOK, A1);
    board.putPiece(W_QUEEN, H1);
    board.putPiece(B_BISHOP, A8);
    board.putPiece(B_KNIGHT, H8);

    const std::string expected =
        "8  b . . . . . . n\n"
        "7  . . . . . . . .\n"
        "6  . . . . . . . .\n"
        "5  . . . . . . . .\n"
        "4  . . . . . . . .\n"
        "3  . . . . . . . .\n"
        "2  . . . . . . . .\n"
        "1  R . . . . . . Q\n"
        "   a b c d e f g h\n";

    checkBoardOutput(board, expected, "Corner board output");
}

void testBoardOutputAfterMutation() {
    Board board{};

    board.putPiece(W_PAWN, E2);
    board.putPiece(B_KNIGHT, D5);
    board.putPiece(W_KING, E1);
    board.putPiece(B_KING, E8);

    board.movePiece(E2, E4);
    board.removePiece(D5);
    board.movePiece(E4, D5);

    const std::string expected =
        "8  . . . . k . . .\n"
        "7  . . . . . . . .\n"
        "6  . . . . . . . .\n"
        "5  . . . P . . . .\n"
        "4  . . . . . . . .\n"
        "3  . . . . . . . .\n"
        "2  . . . . . . . .\n"
        "1  . . . . K . . .\n"
        "   a b c d e f g h\n";

    checkBoardOutput(
        board, expected, "Board output after mutation"
    );
}

void testVisualizationDoesNotModifyBoard() {
    Board board{};

    board.putPiece(W_ROOK, A1);
    board.putPiece(B_KING, E8);
    board.putPiece(W_PAWN, D4);

    Board before = board;

    getBoardOutput(board);

    for (int i = 0; i < NUM_PIECES; ++i) {
        Piece piece = static_cast<Piece>(i);

        if (board.pieces(piece) != before.pieces(piece))
            throw std::runtime_error(
                "Visualization modified board"
            );
    }

    if (!board.isConsistent())
        throw std::runtime_error(
            "Visualization corrupted board"
        );
}

} // namespace

void runBoardVisualizationTests() {
    testEmptyBoardOutput();
    testStartingBoardOutput();
    testCornerBoardOutput();
    testBoardOutputAfterMutation();
    testVisualizationDoesNotModifyBoard();

    std::cout << "Board visualization tests passed.\n";
}