#pragma once

#include <array>
#include <cassert>
#include "engine/constants.hpp"
#include "engine/core/position.hpp"
#include "engine/evaluation/pst.hpp"
#include "engine/evaluation/phase.hpp"


namespace chess {

    inline constexpr std::array<int, NUM_PIECE_TYPES> PIECE_VALUES = {
        100, 320, 330, 500, 900, 0
    };

    constexpr int pieceValue(PieceType type) noexcept{
        assert(type < NO_PIECE_TYPE);
        return PIECE_VALUES[type];
    }

    constexpr int materialScore(
        const Board& board,
        Color color
    ) noexcept{
        assert(board.isConsistent());
        assert(color < NUM_COLORS);
        int score = 0;
        for(int i = 0; i < NUM_PIECE_TYPES; i++){
            const PieceType piece = static_cast<PieceType>(i);
            score += pieceValue(piece) * board.pieceCount(color,piece);
        }
        return score;
    }

    constexpr int evaluateMaterial(
        const Board& board
    ) noexcept{
        return materialScore(board,WHITE) - materialScore(board,BLACK);
    }

    constexpr int evaluate(
        const Position& position
    ) noexcept{
        const Board& board = position.board();

        const int material = evaluateMaterial(board);
        const int middlegame = evaluatePosition(board, MIDDLEGAME_PST);
        const int endgame = evaluatePosition(board, ENDGAME_PST);
        const int phase = gamePhase(board);

        const int score = material + taperScore(middlegame, endgame, phase);

        return position.sideToMove() == WHITE ? score : -score;
    }

}
