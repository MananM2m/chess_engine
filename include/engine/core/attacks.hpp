#pragma once

#include "engine/core/bitboard.hpp"
#include "engine/core/magics.hpp"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>

namespace chess {

struct MagicEntry {
    Bitboard mask;
    Bitboard magic;
    int shift;
    std::uint32_t offset = 0;
};

using AttackTable = std::array<Bitboard, BOARD_SIZE>;
using PawnAttackTable = std::array<AttackTable, NUM_COLORS>;
using RayTable = std::array<AttackTable, NUM_DIRECTIONS>;
using MagicTable = std::array<MagicEntry,BOARD_SIZE>;


inline constexpr int MAX_ROOK_RELEVANT_BITS = 12;
inline constexpr int MAX_BISHOP_RELEVANT_BITS = 9;

inline constexpr int MAX_ROOK_CONFIGURATIONS =
    1 << MAX_ROOK_RELEVANT_BITS;

inline constexpr int MAX_BISHOP_CONFIGURATIONS =
    1 << MAX_BISHOP_RELEVANT_BITS;


using RookAttackTable = std::array<
    std::array<Bitboard, MAX_ROOK_CONFIGURATIONS>,
    BOARD_SIZE
>;
using BishopAttackTable = std::array<
    std::array<Bitboard, MAX_BISHOP_CONFIGURATIONS>,
    BOARD_SIZE
>;

inline constexpr std::array<Direction, NUM_DIRECTIONS> ALL_RAY_DIRECTIONS = {
    N, S, E, W, NE, NW, SE, SW
};

constexpr int directionIndex(Direction direction) noexcept {
    switch (direction) {
        case N:  return 0;
        case S:  return 1;
        case E:  return 2;
        case W:  return 3;
        case NE: return 4;
        case NW: return 5;
        case SE: return 6;
        case SW: return 7;
    }

    assert(false && "Invalid direction");
    return -1;
}

constexpr bool isPositiveDirection(Direction direction) noexcept {
    return direction > 0;
}


constexpr Bitboard pawnAttacks(Color color, Bitboard pawns) noexcept {
    assert(color < NUM_COLORS);

    if (color == WHITE) {
        return shiftNorthEast(pawns) | shiftNorthWest(pawns);
    }

    return shiftSouthEast(pawns) | shiftSouthWest(pawns);
}

constexpr Bitboard knightAttacksComposed(Bitboard knights) noexcept {
    const Bitboard east1 = shiftEast(knights);
    const Bitboard west1 = shiftWest(knights);

    const Bitboard east2 = shiftEast(east1);
    const Bitboard west2 = shiftWest(west1);

    const Bitboard horizontal1 = east1 | west1;
    const Bitboard horizontal2 = east2 | west2;

    return shiftNorth(shiftNorth(horizontal1)) |
           shiftSouth(shiftSouth(horizontal1)) |
           shiftNorth(horizontal2) |
           shiftSouth(horizontal2);
}

constexpr Bitboard knightAttacksDirect(Bitboard knights) noexcept {
    const Bitboard east1Sources = knights & ~FILE_H;
    const Bitboard west1Sources = knights & ~FILE_A;
    const Bitboard east2Sources = knights & ~(FILE_G | FILE_H);
    const Bitboard west2Sources = knights & ~(FILE_A | FILE_B);

    return (east1Sources << 17) |
           (west1Sources << 15) |
           (east2Sources << 10) |
           (west2Sources << 6)  |
           (east2Sources >> 6)  |
           (west2Sources >> 10) |
           (east1Sources >> 15) |
           (west1Sources >> 17);
}

constexpr Bitboard kingAttacksDirect(Bitboard kings) noexcept {
    return shiftNorth(kings) |
           shiftSouth(kings) |
           shiftWest(kings) |
           shiftEast(kings) |
           shiftSouthWest(kings) |
           shiftNorthWest(kings) |
           shiftSouthEast(kings) |
           shiftNorthEast(kings);
}

constexpr Bitboard kingAttacksGrouped(Bitboard kings) noexcept {
    const Bitboard horizontal =
        shiftEast(kings) | shiftWest(kings);

    const Bitboard strip = kings | horizontal;

    return horizontal |
           shiftNorth(strip) |
           shiftSouth(strip);
}

consteval PawnAttackTable generatePawnAttackTable() noexcept {
    PawnAttackTable table{};

    for (int c = 0; c < NUM_COLORS; ++c) {
        const Color color = static_cast<Color>(c);

        for (int s = 0; s < BOARD_SIZE; ++s) {
            const Square square = static_cast<Square>(s);
            table[c][s] = pawnAttacks(color, squareMask(square));
        }
    }

    return table;
}

consteval AttackTable generateKnightAttackTable() noexcept {
    AttackTable table{};

    for (int s = 0; s < BOARD_SIZE; ++s) {
        const Square square = static_cast<Square>(s);
        table[s] = knightAttacksComposed(squareMask(square));
    }

    return table;
}

consteval AttackTable generateKingAttackTable() noexcept {
    AttackTable table{};

    for (int s = 0; s < BOARD_SIZE; ++s) {
        const Square square = static_cast<Square>(s);
        table[s] = kingAttacksGrouped(squareMask(square));
    }

    return table;
}

inline constexpr PawnAttackTable PAWN_ATTACKS = generatePawnAttackTable();
inline constexpr AttackTable KNIGHT_ATTACKS = generateKnightAttackTable();
inline constexpr AttackTable KING_ATTACKS = generateKingAttackTable();

constexpr Bitboard pawnAttacks(Color color, Square square) noexcept {
    assert(color < NUM_COLORS);
    assert(isValidSquare(square));

    return PAWN_ATTACKS[color][square];
}

constexpr Bitboard knightAttacks(Bitboard knights) noexcept {
    return knightAttacksComposed(knights);
}

constexpr Bitboard knightAttacks(Square square) noexcept {
    assert(isValidSquare(square));

    return KNIGHT_ATTACKS[square];
}

constexpr Bitboard kingAttacks(Bitboard kings) noexcept {
    return kingAttacksGrouped(kings);
}

constexpr Bitboard kingAttacks(Square square) noexcept {
    assert(isValidSquare(square));

    return KING_ATTACKS[square];
}

constexpr Bitboard rayAttacks(
    Square square,
    Direction direction,
    Bitboard occupied
) noexcept {
    assert(isValidSquare(square));

    Bitboard attacks = EMPTY_BOARD;
    Bitboard current = shift(squareMask(square), direction);

    while (!isEmpty(current)) {
        attacks |= current;

        if ((current & occupied) != EMPTY_BOARD) {
            break;
        }

        current = shift(current, direction);
    }

    return attacks;
}

consteval RayTable generateRayTable() noexcept {
    RayTable table{};

    for (int d = 0; d < NUM_DIRECTIONS; ++d) {
        for (int s = 0; s < BOARD_SIZE; ++s) {
            const Square square = static_cast<Square>(s);
            table[d][s] = rayAttacks(
                square, ALL_RAY_DIRECTIONS[d], EMPTY_BOARD
            );
        }
    }

    return table;
}

inline constexpr RayTable RAYS = generateRayTable();

constexpr Bitboard getRay(Square square, Direction direction) noexcept {
    assert(isValidSquare(square));

    const int index = directionIndex(direction);
    assert(index >= 0 && index < NUM_DIRECTIONS);

    if (index < 0 || index >= NUM_DIRECTIONS) {
        return EMPTY_BOARD;
    }

    return RAYS[index][square];
}

constexpr Bitboard relevantRay(Square square, Direction direction) noexcept {
    Bitboard ray = getRay(square, direction);

    if (ray == EMPTY_BOARD) {
        return EMPTY_BOARD;
    }

    const Square furthest = isPositiveDirection(direction)
        ? msb(ray)
        : lsb(ray);

    clearBit(ray, furthest);

    return ray;
}

constexpr Bitboard rookOccupancyMask(Square square) noexcept {
    return relevantRay(square, N) |
           relevantRay(square, S) |
           relevantRay(square, E) |
           relevantRay(square, W);
}

constexpr Bitboard bishopOccupancyMask(Square square) noexcept {
    return relevantRay(square, NE) |
           relevantRay(square, NW) |
           relevantRay(square, SE) |
           relevantRay(square, SW);
}

consteval AttackTable generateRookOccupancyMasks() noexcept {
    AttackTable table{};

    for (int s = 0; s < BOARD_SIZE; ++s) {
        const Square square = static_cast<Square>(s);
        table[s] = rookOccupancyMask(square);
    }

    return table;
}

consteval AttackTable generateBishopOccupancyMasks() noexcept {
    AttackTable table{};

    for (int s = 0; s < BOARD_SIZE; ++s) {
        const Square square = static_cast<Square>(s);
        table[s] = bishopOccupancyMask(square);
    }

    return table;
}

inline constexpr AttackTable ROOK_OCCUPANCY_MASKS =
    generateRookOccupancyMasks();

inline constexpr AttackTable BISHOP_OCCUPANCY_MASKS =
    generateBishopOccupancyMasks();

constexpr Bitboard rookAttacksOnTheFly(
    Square square,
    Bitboard occupied
) noexcept {
    return rayAttacks(square, N, occupied) |
           rayAttacks(square, S, occupied) |
           rayAttacks(square, E, occupied) |
           rayAttacks(square, W, occupied);
}

constexpr Bitboard bishopAttacksOnTheFly(
    Square square,
    Bitboard occupied
) noexcept {
    return rayAttacks(square, NE, occupied) |
           rayAttacks(square, NW, occupied) |
           rayAttacks(square, SE, occupied) |
           rayAttacks(square, SW, occupied);
}

constexpr Bitboard queenAttacksOnTheFly(
    Square square,
    Bitboard occupied
) noexcept {
    return rookAttacksOnTheFly(square, occupied) |
           bishopAttacksOnTheFly(square, occupied);
}


constexpr Bitboard rayAttacksLookup(
    Square square,
    Direction direction,
    Bitboard occupied
) noexcept {
    const Bitboard ray = getRay(square, direction);
    const Bitboard blockers = ray & occupied;

    if (blockers == EMPTY_BOARD) {
        return ray;
    }

    const Square blocker = isPositiveDirection(direction)
        ? lsb(blockers)
        : msb(blockers);

    return ray ^ getRay(blocker, direction);
}

constexpr Bitboard rookAttacksRayLookup(
    Square square,
    Bitboard occupied
) noexcept {
    return rayAttacksLookup(square, N, occupied) |
           rayAttacksLookup(square, S, occupied) |
           rayAttacksLookup(square, E, occupied) |
           rayAttacksLookup(square, W, occupied);
}

constexpr Bitboard bishopAttacksRayLookup(
    Square square,
    Bitboard occupied
) noexcept {
    return rayAttacksLookup(square, NE, occupied) |
           rayAttacksLookup(square, NW, occupied) |
           rayAttacksLookup(square, SE, occupied) |
           rayAttacksLookup(square, SW, occupied);
}

constexpr Bitboard rookAttacks(Square square, Bitboard occupied) noexcept {
    return rookAttacksOnTheFly(square, occupied);
}

constexpr Bitboard bishopAttacks(Square square, Bitboard occupied) noexcept {
    return bishopAttacksOnTheFly(square, occupied);
}

constexpr Bitboard queenAttacks(Square square, Bitboard occupied) noexcept {
    return rookAttacks(square, occupied) |
           bishopAttacks(square, occupied);
}

template<PieceType P>
constexpr Bitboard pieceAttacks(
    Square square,
    Bitboard occupied,
    Color color
) noexcept {
    static_assert(P < NUM_PIECE_TYPES);
    assert(isValidSquare(square));

    if constexpr (P == PAWN) {
        assert(color < NUM_COLORS);
        return pawnAttacks(color, square);
    } else if constexpr (P == KNIGHT) {
        return knightAttacks(square);
    } else if constexpr (P == BISHOP) {
        return bishopAttacks(square, occupied);
    } else if constexpr (P == ROOK) {
        return rookAttacks(square, occupied);
    } else if constexpr (P == QUEEN) {
        return queenAttacks(square, occupied);
    } else {
        return kingAttacks(square);
    }
}

constexpr Bitboard pieceAttacks(
    PieceType pieceType,
    Square square,
    Bitboard occupied,
    Color color
) noexcept {
    switch (pieceType) {
        case PAWN:
            return pieceAttacks<PAWN>(square, occupied, color);
        case KNIGHT:
            return pieceAttacks<KNIGHT>(square, occupied, color);
        case BISHOP:
            return pieceAttacks<BISHOP>(square, occupied, color);
        case ROOK:
            return pieceAttacks<ROOK>(square, occupied, color);
        case QUEEN:
            return pieceAttacks<QUEEN>(square, occupied, color);
        case KING:
            return pieceAttacks<KING>(square, occupied, color);
        default:
            assert(false && "Invalid piece type");
            return EMPTY_BOARD;
    }
}

constexpr Bitboard occupancyFromIndex(
    Bitboard index,
    Bitboard mask
) noexcept{
    Bitboard occupancy = EMPTY_BOARD;
    Square square;
    while(mask != EMPTY_BOARD){
        square = popLSB(mask);
        if ((index & 1) == 1){
            setBit(occupancy,square);
        }
        index >>= 1;
    }
    assert(index == 0);
    return occupancy;
}

constexpr Bitboard occupancyIndex(
    Bitboard occupied,
    Bitboard mask
) noexcept{
    Bitboard index = 0;
    Bitboard indexBit = 1;
    Square square;
    while(mask != EMPTY_BOARD){
        square = popLSB(mask);

        if(getBit(occupied, square)){
            index = index | indexBit;
        }

        indexBit <<= 1;
    }
    return index;
}

constexpr int occupancyConfigurationCount(
    Bitboard mask
) noexcept{
    int bits = countBits(mask);
    assert(bits <= 12);
    return 1 << bits;
}

constexpr void generateRookAttackTable(
    RookAttackTable& table
) noexcept {
    for (int i = 0; i < BOARD_SIZE; ++i) {
        const Square square = static_cast<Square>(i);
        const Bitboard mask = ROOK_OCCUPANCY_MASKS[i];
        const int occCount = occupancyConfigurationCount(mask);

        for (int j = 0; j < occCount; ++j) {
            table[i][j] = rookAttacksOnTheFly(
                square,
                occupancyFromIndex(j, mask)
            );
        }
    }
}

constexpr void generateBishopAttackTable(
    BishopAttackTable& table
) noexcept {
    for (int i = 0; i < BOARD_SIZE; ++i) {
        const Square square = static_cast<Square>(i);
        const Bitboard mask = BISHOP_OCCUPANCY_MASKS[i];
        const int occCount = occupancyConfigurationCount(mask);

        for (int j = 0; j < occCount; ++j) {
            table[i][j] = bishopAttacksOnTheFly(
                square,
                occupancyFromIndex(j, mask)
            );
        }
    }
}

struct SlidingAttackTables {
    RookAttackTable rook{};
    BishopAttackTable bishop{};

    SlidingAttackTables() noexcept {
        generateRookAttackTable(rook);
        generateBishopAttackTable(bishop);
    }
};

inline const SlidingAttackTables SLIDING_ATTACKS{};

inline const RookAttackTable& ROOK_ATTACKS =
    SLIDING_ATTACKS.rook;

inline const BishopAttackTable& BISHOP_ATTACKS =
    SLIDING_ATTACKS.bishop;

inline Bitboard rookAttacksOccupancyLookup(
    Square square,
    Bitboard occupied
) noexcept {
    assert(isValidSquare(square));

    return ROOK_ATTACKS[square][
        occupancyIndex(occupied, ROOK_OCCUPANCY_MASKS[square])
    ];
}

inline Bitboard bishopAttacksOccupancyLookup(
    Square square,
    Bitboard occupied
) noexcept {
    assert(isValidSquare(square));

    return BISHOP_ATTACKS[square][
        occupancyIndex(occupied, BISHOP_OCCUPANCY_MASKS[square])
    ];
}

constexpr int magicShift(Bitboard mask) noexcept{
    const int bits = countBits(mask);
    assert(bits > 0 && bits <= MAX_ROOK_RELEVANT_BITS);
    return 64 - bits;
}

constexpr Bitboard magicIndex(
    Bitboard occupied,
    const MagicEntry& entry
) noexcept{
    assert(entry.shift >= 52 && entry.shift <= 63);
    return ((occupied & entry.mask) * entry.magic) >> entry.shift;
}

consteval std::size_t rookMagicTableSize() noexcept {
    std::size_t size = 0;
    for (const Bitboard mask : ROOK_OCCUPANCY_MASKS) {
        size += occupancyConfigurationCount(mask);
    }
    return size;
}

consteval std::size_t bishopMagicTableSize() noexcept {
    std::size_t size = 0;
    for (const Bitboard mask : BISHOP_OCCUPANCY_MASKS) {
        size += occupancyConfigurationCount(mask);
    }
    return size;
}

inline constexpr std::size_t ROOK_MAGIC_TABLE_SIZE = rookMagicTableSize();
inline constexpr std::size_t BISHOP_MAGIC_TABLE_SIZE = bishopMagicTableSize();

using CompactRookAttackTable = std::array<Bitboard, ROOK_MAGIC_TABLE_SIZE>;
using CompactBishopAttackTable = std::array<Bitboard, BISHOP_MAGIC_TABLE_SIZE>;

consteval MagicTable generateRookMagicMetadata() noexcept {
    MagicTable table{};
    std::uint32_t offset = 0;

    for (int i = 0; i < BOARD_SIZE; ++i) {
        const Bitboard mask = ROOK_OCCUPANCY_MASKS[i];
        table[i] = {mask, ROOK_MAGICS[i], magicShift(mask), offset};
        offset += occupancyConfigurationCount(mask);
    }

    assert(offset == ROOK_MAGIC_TABLE_SIZE);
    return table;
}

consteval MagicTable generateBishopMagicMetadata() noexcept {
    MagicTable table{};
    std::uint32_t offset = 0;

    for (int i = 0; i < BOARD_SIZE; ++i) {
        const Bitboard mask = BISHOP_OCCUPANCY_MASKS[i];
        table[i] = {mask, BISHOP_MAGICS[i], magicShift(mask), offset};
        offset += occupancyConfigurationCount(mask);
    }

    assert(offset == BISHOP_MAGIC_TABLE_SIZE);
    return table;
}

inline constexpr MagicTable ROOK_MAGIC_METADATA = generateRookMagicMetadata();
inline constexpr MagicTable BISHOP_MAGIC_METADATA = generateBishopMagicMetadata();

constexpr void generateRookMagicAttackTable(
    RookAttackTable& table
) noexcept{
    for(int i = 0; i < BOARD_SIZE; i++){
        const Bitboard mask = ROOK_OCCUPANCY_MASKS[i];
        const int configurationCount = occupancyConfigurationCount(mask);
        for(int j = 0; j < configurationCount; j++){
            const Bitboard occupancy = occupancyFromIndex(j,mask);
            const int index = magicIndex(occupancy,ROOK_MAGIC_METADATA[i]);
            assert(index >= 0 && index < configurationCount);
            const Bitboard attack = rookAttacksOnTheFly(static_cast<Square>(i),occupancy);
            if(table[i][index]){
                assert(table[i][index] == attack);
            }
            else{table[i][index] = attack;}
        }
    }
}

constexpr void generateBishopMagicAttackTable(
    BishopAttackTable& table
) noexcept{
    for(int i = 0; i < BOARD_SIZE; i++){
        const Bitboard mask = BISHOP_OCCUPANCY_MASKS[i];
        const int configurationCount = occupancyConfigurationCount(mask);
        for(int j = 0; j < configurationCount; j++){
            const Bitboard occupancy = occupancyFromIndex(j,mask);
            const int index = magicIndex(occupancy,BISHOP_MAGIC_METADATA[i]);
            assert(index >= 0 && index < configurationCount);
            const Bitboard attack = bishopAttacksOnTheFly(static_cast<Square>(i),occupancy);
            if(table[i][index]){
                assert(table[i][index] == attack);
            }
            else{table[i][index] = attack;}
        }
    }
}

struct SlidingMagicAttackTables {
    RookAttackTable rook{};
    BishopAttackTable bishop{};

    SlidingMagicAttackTables() noexcept {
        generateRookMagicAttackTable(rook);
        generateBishopMagicAttackTable(bishop);
    }
};

inline const SlidingMagicAttackTables SLIDING_MAGIC_ATTACKS{};

inline const RookAttackTable& ROOK_MAGIC_ATTACKS =
    SLIDING_MAGIC_ATTACKS.rook;

inline const BishopAttackTable& BISHOP_MAGIC_ATTACKS =
    SLIDING_MAGIC_ATTACKS.bishop;

inline Bitboard rookAttacksMagic(
    Square square,
    Bitboard occupied
) noexcept{
    assert(isValidSquare(square));
    return ROOK_MAGIC_ATTACKS[square][magicIndex(occupied,ROOK_MAGIC_METADATA[square])];
}

inline Bitboard bishopAttacksMagic(
    Square square,
    Bitboard occupied
) noexcept{
    assert(isValidSquare(square));
    return BISHOP_MAGIC_ATTACKS[square][magicIndex(occupied,BISHOP_MAGIC_METADATA[square])];
}

inline Bitboard queenAttacksMagic(
    Square square,
    Bitboard occupied
) noexcept{
    assert(isValidSquare(square));
    return rookAttacksMagic(square, occupied) | bishopAttacksMagic(square, occupied);
}

namespace detail {

template <std::size_t Size, typename AttackFunction>
constexpr void generateCompactMagicAttackTable(
    std::array<Bitboard, Size>& table,
    const MagicTable& metadata,
    AttackFunction attacks
) noexcept {
    for (int i = 0; i < BOARD_SIZE; ++i) {
        const Square square = static_cast<Square>(i);
        const MagicEntry& entry = metadata[i];
        const int configurations = occupancyConfigurationCount(entry.mask);

        assert(entry.offset + static_cast<std::size_t>(configurations) <= Size);

        for (int j = 0; j < configurations; ++j) {
            const Bitboard occupied = occupancyFromIndex(j, entry.mask);
            const std::size_t index = magicIndex(occupied, entry);
            assert(index < static_cast<std::size_t>(configurations));

            Bitboard& slot = table[entry.offset + index];
            const Bitboard attack = attacks(square, occupied);
            assert(slot == EMPTY_BOARD || slot == attack);
            slot = attack;
        }
    }
}

}

constexpr void generateCompactRookAttackTable(
    CompactRookAttackTable& table
) noexcept {
    detail::generateCompactMagicAttackTable(
        table, ROOK_MAGIC_METADATA, rookAttacksOnTheFly
    );
}

constexpr void generateCompactBishopAttackTable(
    CompactBishopAttackTable& table
) noexcept {
    detail::generateCompactMagicAttackTable(
        table, BISHOP_MAGIC_METADATA, bishopAttacksOnTheFly
    );
}

struct CompactSlidingMagicAttackTables {
    CompactRookAttackTable rook{};
    CompactBishopAttackTable bishop{};

    CompactSlidingMagicAttackTables() noexcept {
        generateCompactRookAttackTable(rook);
        generateCompactBishopAttackTable(bishop);
    }
};

inline const CompactSlidingMagicAttackTables COMPACT_SLIDING_MAGIC_ATTACKS{};

inline const CompactRookAttackTable& COMPACT_ROOK_MAGIC_ATTACKS =
    COMPACT_SLIDING_MAGIC_ATTACKS.rook;

inline const CompactBishopAttackTable& COMPACT_BISHOP_MAGIC_ATTACKS =
    COMPACT_SLIDING_MAGIC_ATTACKS.bishop;

inline Bitboard rookAttacksMagicCompact(
    Square square,
    Bitboard occupied
) noexcept {
    assert(isValidSquare(square));
    const MagicEntry& entry = ROOK_MAGIC_METADATA[square];
    return COMPACT_ROOK_MAGIC_ATTACKS[entry.offset + magicIndex(occupied, entry)];
}

inline Bitboard bishopAttacksMagicCompact(
    Square square,
    Bitboard occupied
) noexcept {
    assert(isValidSquare(square));
    const MagicEntry& entry = BISHOP_MAGIC_METADATA[square];
    return COMPACT_BISHOP_MAGIC_ATTACKS[entry.offset + magicIndex(occupied, entry)];
}

inline Bitboard queenAttacksMagicCompact(
    Square square,
    Bitboard occupied
) noexcept {
    return rookAttacksMagicCompact(square, occupied) |
           bishopAttacksMagicCompact(square, occupied);
}

}
