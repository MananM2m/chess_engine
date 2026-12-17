#pragma once

#include "engine/constants.hpp"
#include <cassert>
#include <bit>
#include <iostream>

namespace chess {

    constexpr Bitboard squareMask(Square square) noexcept{
        assert(isValidSquare(square));
        return Bitboard(1) << square;
    }

    constexpr bool getBit(Bitboard board, Square square) noexcept{
        return board & squareMask(square);
    }

    constexpr void setBit(Bitboard& board, Square square) noexcept{
        board |= squareMask(square);
    }

    constexpr void clearBit(Bitboard& board, Square square) noexcept{
        board &= ~squareMask(square);
    }

    constexpr void toggleBit(Bitboard& board, Square square) noexcept{
        board ^= squareMask(square);
    }

    constexpr int countBitsNaive(Bitboard board) noexcept {
        int cnt = 0;

        for (int i = 0; i < BOARD_SIZE; ++i) {
            cnt += board & Bitboard{1};
            board >>= 1;
        }

        return cnt;
    }

    constexpr int countBitsKernighan(Bitboard board) noexcept{
        int cnt = 0;
        while(board != 0){
            board &= board-1;
            cnt++;
        }
        return cnt;
    }

    constexpr int countBits(Bitboard board) noexcept{
        return std::popcount(board);
    }

    void printBitboard(Bitboard board, std::ostream& out);

}
