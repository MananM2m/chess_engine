#pragma once

#include <cassert>
#include <array>
#include "engine/core/position.hpp"

namespace chess{

    using PieceSquareTable = std::array<int, BOARD_SIZE>;

    using PieceSquareTables = std::array<
        PieceSquareTable,
        NUM_PIECE_TYPES
    >;

    inline constexpr PieceSquareTable pawnMiddlegameTable{
        0,   0,   0,   0,   0,   0,   0,   0,
        5,  10,  10, -20, -20,  10,  10,   5,
        5,  -5, -10,   5,   5, -10,  -5,   5,
        0,   0,  10,  25,  25,  10,   0,   0,
        5,   5,  15,  30,  30,  15,   5,   5,
        15,  20,  25,  35,  35,  25,  20,  15,
        50,  50,  50,  50,  50,  50,  50,  50,
        0,   0,   0,   0,   0,   0,   0,   0
    };

    inline constexpr PieceSquareTable pawnEndgameTable{
        0,  0,  0,  0,  0,  0,  0,  0,
        0,  5,  5,  5,  5,  5,  5,  0,
        5, 10, 10, 15, 15, 10, 10,  5,
        15, 20, 20, 25, 25, 20, 20, 15,
        30, 35, 40, 45, 45, 40, 35, 30,
        55, 60, 65, 70, 70, 65, 60, 55,
        90, 90, 95, 95, 95, 95, 90, 90,
        0,  0,  0,  0,  0,  0,  0,  0
    };

    inline constexpr PieceSquareTable knightMiddlegameTable{
        -50, -40, -30, -30, -30, -30, -40, -50,
        -40, -20,   0,   0,   0,   0, -20, -40,
        -30,   0,  10,  15,  15,  10,   0, -30,
        -30,   5,  15,  20,  20,  15,   5, -30,
        -30,   0,  15,  20,  20,  15,   0, -30,
        -30,   5,  10,  15,  15,  10,   5, -30,
        -40, -20,   0,   5,   5,   0, -20, -40,
        -50, -40, -30, -30, -30, -30, -40, -50
    };

    inline constexpr PieceSquareTable knightEndgameTable{
        -50, -40, -30, -30, -30, -30, -40, -50,
        -40, -20,   0,   0,   0,   0, -20, -40,
        -30,   0,  10,  15,  15,  10,   0, -30,
        -30,   5,  15,  20,  20,  15,   5, -30,
        -30,   0,  15,  20,  20,  15,   0, -30,
        -30,   5,  10,  15,  15,  10,   5, -30,
        -40, -20,   0,   5,   5,   0, -20, -40,
        -50, -40, -30, -30, -30, -30, -40, -50
    };

    inline constexpr PieceSquareTable bishopMiddlegameTable{
        -20, -10, -15, -10, -10, -15, -10, -20,
        -10,  10,   5,   5,   5,   5,  10, -10,
        -10,  15,  15,  10,  10,  15,  15, -10,
        -10,   5,  10,  20,  20,  10,   5, -10,
        -10,  10,  15,  20,  20,  15,  10, -10,
        -10,   5,  10,  15,  15,  10,   5, -10,
        -10,   5,   5,   5,   5,   5,   5, -10,
        -20, -10, -10, -10, -10, -10, -10, -20
    };

    inline constexpr PieceSquareTable bishopEndgameTable{
        -20, -10, -15, -10, -10, -15, -10, -20,
        -10,  10,   5,   5,   5,   5,  10, -10,
        -10,  15,  15,  10,  10,  15,  15, -10,
        -10,   5,  10,  20,  20,  10,   5, -10,
        -10,  10,  15,  20,  20,  15,  10, -10,
        -10,   5,  10,  15,  15,  10,   5, -10,
        -10,   5,   5,   5,   5,   5,   5, -10,
        -20, -10, -10, -10, -10, -10, -10, -20
    };

    inline constexpr PieceSquareTable rookMiddlegameTable{
        0,   0,   5,  10,  10,   5,   0,   0,
        -5,   0,   0,   5,   5,   0,   0,  -5,
        -5,   0,   0,   5,   5,   0,   0,  -5,
        -5,   0,   5,  10,  10,   5,   0,  -5,
        0,   5,  10,  10,  10,  10,   5,   0,
        5,  10,  15,  15,  15,  15,  10,   5,
        20,  25,  25,  25,  25,  25,  25,  20,
        5,  10,  10,  15,  15,  10,  10,   5
    };

    inline constexpr PieceSquareTable rookEndgameTable{
        0,   0,   5,  10,  10,   5,   0,   0,
        -5,   0,   0,   5,   5,   0,   0,  -5,
        -5,   0,   0,   5,   5,   0,   0,  -5,
        -5,   0,   5,  10,  10,   5,   0,  -5,
        0,   5,  10,  10,  10,  10,   5,   0,
        5,  10,  15,  15,  15,  15,  10,   5,
        20,  25,  25,  25,  25,  25,  25,  20,
        5,  10,  10,  15,  15,  10,  10,   5
    };

    inline constexpr PieceSquareTable queenMiddlegameTable{
        -20, -10, -10,   0,   0, -10, -10, -20,
        -10,   0,   0,   5,   5,   0,   0, -10,
        -10,   0,   5,   5,   5,   5,   0, -10,
        -5,   0,   5,  10,  10,   5,   0,  -5,
        -5,   0,   5,  10,  10,   5,   0,  -5,
        -10,   0,   5,   5,   5,   5,   0, -10,
        -10,   0,   0,   5,   5,   0,   0, -10,
        -20, -10, -10,  -5,  -5, -10, -10, -20
    };

    inline constexpr PieceSquareTable queenEndgameTable{
        -20, -10, -10,   0,   0, -10, -10, -20,
        -10,   0,   0,   5,   5,   0,   0, -10,
        -10,   0,   5,   5,   5,   5,   0, -10,
        -5,   0,   5,  10,  10,   5,   0,  -5,
        -5,   0,   5,  10,  10,   5,   0,  -5,
        -10,   0,   5,   5,   5,   5,   0, -10,
        -10,   0,   0,   5,   5,   0,   0, -10,
        -20, -10, -10,  -5,  -5, -10, -10, -20
    };

    inline constexpr PieceSquareTable kingMiddlegameTable{
        20,  30,  40, -10,   0, -10,  40,  20,
        10,  15,   0, -20, -20,   0,  15,  10,
        -10, -15, -20, -30, -30, -20, -15, -10,
        -20, -25, -35, -45, -45, -35, -25, -20,
        -30, -35, -45, -50, -50, -45, -35, -30,
        -30, -40, -50, -60, -60, -50, -40, -30,
        -40, -45, -55, -60, -60, -55, -45, -40,
        -40, -45, -55, -60, -60, -55, -45, -40
    };

    inline constexpr PieceSquareTable kingEndgameTable{
        -50, -30, -20, -15, -15, -20, -30, -50,
        -30, -15,   0,   5,   5,   0, -15, -30,
        -20,   0,  15,  25,  25,  15,   0, -20,
        -15,   5,  25,  40,  40,  25,   5, -15,
        -15,   5,  25,  40,  40,  25,   5, -15,
        -20,   0,  15,  25,  25,  15,   0, -20,
        -30, -15,   0,   5,   5,   0, -15, -30,
        -50, -30, -20, -15, -15, -20, -30, -50
    };

    inline constexpr PieceSquareTables MIDDLEGAME_PST{
        pawnMiddlegameTable,
        knightMiddlegameTable,
        bishopMiddlegameTable,
        rookMiddlegameTable,
        queenMiddlegameTable,
        kingMiddlegameTable
    };

    inline constexpr PieceSquareTables ENDGAME_PST{
        pawnEndgameTable,
        knightEndgameTable,
        bishopEndgameTable,
        rookEndgameTable,
        queenEndgameTable,
        kingEndgameTable
    };

    constexpr Square mirrorSquare(
        Square square
    ) noexcept{
        assert(isValidSquare(square));
        return static_cast<Square>(square ^ 56);
    }

    constexpr int pieceSquareValue(
        PieceType type,
        Color color,
        Square square,
        const PieceSquareTables& tables
    ) noexcept{
        assert(type < NUM_PIECE_TYPES);
        assert(color < NUM_COLORS);
        assert(isValidSquare(square));
        if(color == BLACK){square = mirrorSquare(square);}

        return tables[type][square];
    }

    constexpr int positionalScore(
        const Board& board,
        Color color,
        const PieceSquareTables& tables
    ) noexcept{
        
        assert(board.isConsistent());
        assert(color < NUM_COLORS);
        int score = 0;
        for(int i = 0; i < NUM_PIECE_TYPES; i++){
            const PieceType piece = static_cast<PieceType>(i);
            Bitboard occupancy = board.pieces(color,piece);

            while(occupancy != 0){
                score += pieceSquareValue(piece,color,popLSB(occupancy),tables);
            }
        }
        return score;
    }

    constexpr int evaluatePosition(
        const Board& board,
        const PieceSquareTables& tables
    ) noexcept{
        return positionalScore(board,WHITE,tables) - positionalScore(board,BLACK,tables);
    }


}