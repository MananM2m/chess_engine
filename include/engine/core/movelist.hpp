#pragma once

#include "engine/core/move.hpp"
#include "engine/constants.hpp"
#include <array>
#include <cassert>
#include <array>

namespace chess {

    class MoveList {
        private:
        std::array<Move, MAX_MOVES> movelist_{};
        int size_ = 0;

        public:
        constexpr void push(Move move) noexcept{
            assert(size_ < MAX_MOVES);
            movelist_[size_] = move;
            size_++;
        }

        constexpr void clear() noexcept{
            size_ = 0;
        }
        constexpr int size() const noexcept{
            return size_;
        }
        constexpr bool empty() const noexcept{
            return size_ == 0;
        }

        constexpr const Move& operator[](int index) const noexcept{
            assert(index >= 0 && index < size_);
            return movelist_[index];
        }

        constexpr const Move* begin() const noexcept {
            return movelist_.data();
        }

        constexpr const Move* end() const noexcept {
            return movelist_.data() + size_;
        }
    };
    
}
