#pragma once

#include "engine/core/board.hpp"

namespace chess {
    class Position{
        private:
        Board board_{};
        Color toMove_ = WHITE;
        int halfmoveClock_ = 0;
        int fullmoveNumber_ = 1;

        public:
        constexpr const Board& board() const noexcept{
            return board_;
        }
        constexpr Color sideToMove() const noexcept{
            return toMove_;
        }
        constexpr Color opponent() const noexcept{
            return oppositeColor(toMove_);
        }
        constexpr int halfmoveClock() const noexcept{
            return halfmoveClock_;
        }
        constexpr int fullmoveNumber() const noexcept{
            return fullmoveNumber_;
        }

        constexpr void setBoard(const Board& board) noexcept{
            assert(board.isConsistent());
            board_ = board;
        }
        constexpr void setSideToMove(Color color) noexcept{
            assert(color < NUM_COLORS);
            toMove_ = color;
        }
        constexpr void setHalfmoveClock(int value) noexcept{
            assert(value > -1);
            halfmoveClock_ = value;
        }
        constexpr void setFullmoveNumber(int value) noexcept{
            assert(value > 0);
            fullmoveNumber_ = value;
        }
        constexpr void clear() noexcept{
            board_.clear();
            toMove_ = WHITE;
            halfmoveClock_ = 0;
            fullmoveNumber_ = 1;
        }
        
        constexpr bool isConsistent() const noexcept{
            return (board_.isConsistent() && (toMove_ == WHITE || toMove_ == BLACK) && halfmoveClock_ > -1 && fullmoveNumber_ > 0);
        }
    };
}
