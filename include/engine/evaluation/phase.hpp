#pragma once

#include <array>
#include <algorithm>
#include <cassert>
#include <engine/core/position.hpp>

namespace chess{
    inline constexpr int MAX_GAME_PHASE = 24;

    inline constexpr std::array<int, NUM_PIECE_TYPES> PHASE_WEIGHTS{
        0, 1, 1, 2, 4, 0
    };

    constexpr int gamePhase(
        const Board& board
    ) noexcept{
        assert(board.isConsistent());
        int phase = 0;
        for(int i = 0; i < NUM_PIECE_TYPES; i++){
            const Bitboard pieces = board.pieces(static_cast<PieceType>(i));
            phase += PHASE_WEIGHTS[i] * countBits(pieces);
        }
        return std::min(phase, MAX_GAME_PHASE);
    }

    constexpr int taperScore(
        int middlegameScore,
        int endgameScore,
        int phase
    ) noexcept{
        assert(phase >= 0 && phase <= MAX_GAME_PHASE);
        return (middlegameScore*phase+endgameScore*(MAX_GAME_PHASE-phase))/MAX_GAME_PHASE;
    }
}