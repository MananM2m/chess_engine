#pragma once

#include "engine/core/bitboard.hpp"
#include <array>

namespace chess {
    using AttackTable = std::array<Bitboard, BOARD_SIZE>;

    using PawnAttackTable = std::array<
        AttackTable,
        NUM_COLORS
    >;


    constexpr Bitboard pawnAttacks(Color color, Bitboard pawns) noexcept{
        assert(color < NUM_COLORS);
        if(color == WHITE){
            return shiftNorthEast(pawns) | shiftNorthWest(pawns);
        }
        return shiftSouthEast(pawns) | shiftSouthWest(pawns);
    }

    constexpr Bitboard knightAttacksComposed(
        Bitboard knights
    ) noexcept{
        const Bitboard east1 = shiftEast(knights);
        const Bitboard west1 = shiftWest(knights);

        const Bitboard east2 = shiftEast(east1);
        const Bitboard west2 = shiftWest(west1);

        return(shiftNorth(shiftNorth(east1 | west1)) | shiftSouth(shiftSouth(east1 | west1)) |
                shiftNorth(east2 | west2) | shiftSouth(east2 | west2));
    }

    constexpr Bitboard knightAttacksDirect(
        Bitboard knights
    ) noexcept{
        return(((knights & ~FILE_H) << 17) | ((knights & ~FILE_A) << 15) | ((knights & ~FILE_H & ~FILE_G) << 10) |
                ((knights & ~FILE_A & ~FILE_B) << 6) | ((knights & ~FILE_H & ~FILE_G) >> 6) | ((knights & ~FILE_A & ~FILE_B) >> 10) |
                ((knights & ~FILE_H) >> 15) | ((knights & ~FILE_A) >> 17));
    }


    constexpr Bitboard kingAttacksDirect(Bitboard kings) noexcept{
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

        const Bitboard kingstrip = kings | horizontal;

        return horizontal |
            shiftNorth(kingstrip) |
            shiftSouth(kingstrip);
    }

    consteval PawnAttackTable generatePawnAttackTable() noexcept{
        PawnAttackTable table{};

        for (int i = 0; i < NUM_COLORS; i++) {
            for (int j = 0; j < BOARD_SIZE; j++){
                const Square square = static_cast<Square>(j);
                table[i][j] = pawnAttacks(Color(i), squareMask(square));
            }
        }

        return table;
    }

    consteval AttackTable generateKnightAttackTable() noexcept {
        AttackTable table{};

        for (int i = 0; i < BOARD_SIZE; ++i) {
            const Square square = static_cast<Square>(i);
            table[i] = knightAttacksComposed(
                squareMask(square)
            );
        }

        return table;
    }
    consteval AttackTable generateKingAttackTable() noexcept{
        AttackTable table{};

        for (int i = 0; i < BOARD_SIZE; ++i) {
            const Square square = static_cast<Square>(i);
            table[i] = kingAttacksGrouped(
                squareMask(square)
            );
        }

        return table;
    }

    inline constexpr PawnAttackTable PAWN_ATTACKS =
        generatePawnAttackTable();

    inline constexpr AttackTable KNIGHT_ATTACKS =
        generateKnightAttackTable();

    inline constexpr AttackTable KING_ATTACKS =
        generateKingAttackTable();

    
    constexpr Bitboard kingAttacks(Bitboard kings) noexcept {
        return kingAttacksGrouped(kings);
    }

    constexpr Bitboard knightAttacks(Bitboard knights) noexcept {
        return knightAttacksComposed(knights);
    }

    constexpr Bitboard pawnAttacks(Color color, Square square) noexcept {
        assert(color < NUM_COLORS);
        assert(isValidSquare(square));

        return PAWN_ATTACKS[color][square];
    }

    constexpr Bitboard knightAttacks(Square square) noexcept {
        assert(isValidSquare(square));

        return KNIGHT_ATTACKS[square];
    }

    constexpr Bitboard kingAttacks(Square square) noexcept {
        assert(isValidSquare(square));

        return KING_ATTACKS[square];
    }
    
}
