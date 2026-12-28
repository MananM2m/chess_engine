#include "engine/core/attacks.hpp"

#include <array>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
namespace chess{

using MagicNumberTable = std::array<Bitboard, BOARD_SIZE>;

struct MagicSearchData {
    Bitboard mask;
    int shift;
    int configurationCount;

    std::array<Bitboard, MAX_ROOK_CONFIGURATIONS> occupancies;
    std::array<Bitboard, MAX_ROOK_CONFIGURATIONS> attacks;
};

struct MagicSearchResult {
    Bitboard magic;
    std::uint64_t attempts;
    bool found;
};

Bitboard randomSparseBitboard(
    std::mt19937_64& rng
) noexcept{
    return rng() & rng() & rng();
}

MagicSearchData prepareMagicSearch(
    Square square,
    PieceType pieceType
) noexcept {
    assert(pieceType == ROOK || pieceType == BISHOP);
    assert(isValidSquare(square));

    MagicSearchData data{};

    data.mask = (pieceType == ROOK)
        ? ROOK_OCCUPANCY_MASKS[square]
        : BISHOP_OCCUPANCY_MASKS[square];

    data.shift = magicShift(data.mask);
    data.configurationCount = occupancyConfigurationCount(data.mask);

    for (int i = 0; i < data.configurationCount; ++i) {
        data.occupancies[i] = occupancyFromIndex(i, data.mask);

        data.attacks[i] = (pieceType == ROOK)
            ? rookAttacksOnTheFly(square, data.occupancies[i])
            : bishopAttacksOnTheFly(square, data.occupancies[i]);
    }

    return data;
}

bool isValidMagic(
    Bitboard candidate,
    const MagicSearchData& data
) noexcept{
    MagicEntry entry = {data.mask, candidate, data.shift};
    int c = data.configurationCount;
    std::array<Bitboard,MAX_ROOK_CONFIGURATIONS> scratchTable{};

    for(int i = 0; i < data.configurationCount; i++){
        const int hashIndex = magicIndex(data.occupancies[i],entry);
        if(scratchTable[hashIndex]){
            if(scratchTable[hashIndex] != data.attacks[i]){
                return false;
            }
        }else{
            scratchTable[hashIndex] = data.attacks[i];
        }
    }

    return true;
}

MagicSearchResult findMagic(
    const MagicSearchData& data,
    std::mt19937_64& rng,
    std::uint64_t maxAttempts
) noexcept{
    for(std::uint64_t i = 0; i < maxAttempts; i++){
        const Bitboard magic = randomSparseBitboard(rng);
        if(isValidMagic(magic,data)){
            return MagicSearchResult{magic,i,true};
        }
    }
    return MagicSearchResult{EMPTY_BOARD,maxAttempts,false};
}

MagicNumberTable generateMagicNumbers(
    PieceType pieceType,
    std::mt19937_64& rng,
    std::uint64_t maxAttempts
) {
    if (pieceType != ROOK && pieceType != BISHOP) {
        throw std::invalid_argument("Expected ROOK or BISHOP");
    }

    MagicNumberTable table{};
    const char* pieceName = (pieceType == ROOK) ? "Rook" : "Bishop";

    for (int i = 0; i < BOARD_SIZE; ++i) {
        const Square square = static_cast<Square>(i);
        const MagicSearchData data = prepareMagicSearch(square, pieceType);

        const auto start = std::chrono::steady_clock::now();
        const MagicSearchResult result = findMagic(data, rng, maxAttempts);
        const auto end = std::chrono::steady_clock::now();

        const double elapsedMs =
            std::chrono::duration<double, std::milli>(end - start).count();

        const char file = static_cast<char>('a' + i % 8);
        const char rank = static_cast<char>('1' + i / 8);
        const std::string squareName{file, rank};

        if (!result.found) {
            throw std::runtime_error(
                std::string(pieceName) + " " + squareName +
                ": no valid magic after " +
                std::to_string(result.attempts) + " attempts"
            );
        }

        table[i] = result.magic;

        std::cerr << pieceName << ' ' << squareName
                  << " [" << i + 1 << '/' << BOARD_SIZE << "]"
                  << " magic=0x" << std::hex << std::setw(16)
                  << std::setfill('0') << result.magic
                  << std::dec << std::setfill(' ')
                  << " attempts=" << result.attempts
                  << " time=" << std::fixed << std::setprecision(3)
                  << elapsedMs << " ms\n";
    }

    return table;
}

void printMagicNumbers(
    const char* name,
    const MagicNumberTable& table
) {
    std::cout << "inline constexpr MagicNumberTable "
              << name << " = {\n";

    for (int i = 0; i < BOARD_SIZE; ++i) {
        if (i % 4 == 0) {
            std::cout << "    ";
        }

        std::cout << "0x" << std::hex << std::uppercase
                  << std::setw(16) << std::setfill('0')
                  << table[i] << "ULL";

        if (i + 1 < BOARD_SIZE) {
            std::cout << ',';
        }

        std::cout << ((i % 4 == 3 || i + 1 == BOARD_SIZE) ? "\n" : " ");
    }

    std::cout << std::dec << std::nouppercase << std::setfill(' ')
              << "};\n\n";
}

}

int main() {
    constexpr std::uint64_t SEED = 42;
    constexpr std::uint64_t MAX_ATTEMPTS = 10'000'000;

    std::mt19937_64 rng{SEED};

    try {
        const auto rookMagics =
            chess::generateMagicNumbers(chess::ROOK, rng, MAX_ATTEMPTS);

        const auto bishopMagics =
            chess::generateMagicNumbers(chess::BISHOP, rng, MAX_ATTEMPTS);

        std::cout << "#pragma once\n\n"
                  << "#include \"engine/core/bitboard.hpp\"\n"
                  << "#include <array>\n\n"
                  << "namespace chess {\n\n"
                  << "using MagicNumberTable = "
                     "std::array<Bitboard, BOARD_SIZE>;\n\n";

        chess::printMagicNumbers("ROOK_MAGICS", rookMagics);
        chess::printMagicNumbers("BISHOP_MAGICS", bishopMagics);

        std::cout << "}\n";

        return std::cout ? EXIT_SUCCESS : EXIT_FAILURE;
    } catch (const std::exception& error) {
        std::cerr << "Magic generation failed: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}

