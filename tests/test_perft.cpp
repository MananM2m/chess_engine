#include "engine/core/perft.hpp"

#include <array>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

using namespace chess;

struct PerftCase {
    std::string_view name;
    std::string_view fen;
    std::array<std::uint64_t, 5> expected;
    int debugDepth;
    int releaseDepth;
};

constexpr PerftCase CASES[] = {
    {"Starting position",
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        {1, 20, 400, 8902, 197281}, 4, 4},
    {"Kiwipete",
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        {1, 48, 2039, 97862, 4085603}, 3, 4},
    {"Position 3",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        {1, 14, 191, 2812, 43238}, 4, 4},
    {"Position 4",
        "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
        {1, 6, 264, 9467, 422333}, 3, 4},
    {"Position 4 mirrored",
        "r2q1rk1/pP1p2pp/Q4n2/bbp1p3/Np6/1B3NBn/pPPP1PPP/R3K2R b KQ - 0 1",
        {1, 6, 264, 9467, 422333}, 3, 4},
    {"Position 5",
        "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
        {1, 44, 1486, 62379, 2103487}, 3, 4},
    {"Position 6",
        "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
        {1, 46, 2079, 89890, 3894594}, 3, 4},
    {"Checkmate", "7k/6Q1/6K1/8/8/8/8/8 b - - 0 1",
        {1, 0, 0, 0, 0}, 3, 4},
    {"Stalemate", "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1",
        {1, 0, 0, 0, 0}, 3, 4}
};

void verifyPerft(const PerftCase& test) {
    Position position{};
    if (!position.setFEN(test.fen)) {
        throw std::runtime_error("Perft FEN rejected: " + std::string(test.name));
    }

    const std::string original = position.toFEN();

#ifdef NDEBUG
    const int maxDepth = test.releaseDepth;
#else
    const int maxDepth = test.debugDepth;
#endif

    for (int depth = 0; depth <= maxDepth; ++depth) {
        const std::uint64_t actual = perft(position, depth);
        const std::uint64_t expected = test.expected[depth];

        if (actual != expected) {
            throw std::runtime_error(
                std::string(test.name) + " depth " + std::to_string(depth) +
                ": expected " + std::to_string(expected) +
                ", got " + std::to_string(actual));
        }

        if (position.toFEN() != original) {
            throw std::runtime_error(
                "Perft failed to restore " + std::string(test.name));
        }

        std::cout << test.name << " depth " << depth << ": "
                  << actual << " nodes\n";
    }
}

}

void runPerftTests() {
    for (const PerftCase& test : CASES) {
        verifyPerft(test);
    }

    std::cout << "All perft tests passed.\n";
}
