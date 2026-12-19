#pragma once

#include "engine/constants.hpp"
#include <cassert>
#include <bit>
#include <iostream>

namespace chess {

    void printBitboard(Bitboard board, std::ostream& out);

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

    constexpr int countBitsSWAR(Bitboard board) noexcept {
        board -= ((board >> 1) & 0x5555555555555555ULL);

        board = (board & 0x3333333333333333ULL)
            + ((board >> 2) & 0x3333333333333333ULL);

        board = (board & 0x0F0F0F0F0F0F0F0FULL)
            + ((board >> 4) & 0x0F0F0F0F0F0F0F0FULL);

        board = (board & 0x00FF00FF00FF00FFULL)
            + ((board >> 8) & 0x00FF00FF00FF00FFULL);
        
        board = (board & 0x0000FFFF0000FFFFULL)
            + ((board >> 16) & 0x0000FFFF0000FFFFULL);

        board = (board & 0xFFFFFFFFULL)
            + ((board >> 32) & 0xFFFFFFFFULL);

        return static_cast<int>(board);
    }

    constexpr Bitboard shiftNorth(Bitboard board) noexcept{
        return board << N;
    }

    constexpr Bitboard shiftSouth(Bitboard board) noexcept{
        return board >> -S;
    }

    constexpr Bitboard shiftEast(Bitboard board) noexcept{
        return (board & ~FILE_H) << E;
    }

    constexpr Bitboard shiftWest(Bitboard board) noexcept{
        return (board & ~FILE_A) >> -W;
    }

    constexpr Bitboard shiftNorthEast(Bitboard board) noexcept{
        return (board & ~FILE_H) << NE;
    }

    constexpr Bitboard shiftNorthWest(Bitboard board) noexcept{
        return (board & ~FILE_A) << NW;
    }

    constexpr Bitboard shiftSouthEast(Bitboard board) noexcept{
        return (board & ~FILE_H) >> -SE;
    }

    constexpr Bitboard shiftSouthWest(Bitboard board) noexcept{
        return (board & ~FILE_A) >> -SW;
    }
    
    constexpr Bitboard shift(Bitboard board, Direction direction) noexcept{
        switch (direction){
            case N:
                return shiftNorth(board);
            case S:
                return shiftSouth(board);
            case W:
                return shiftWest(board);
            case E:
                return shiftEast(board);
            case NW:
                return shiftNorthWest(board);
            case NE:
                return shiftNorthEast(board);
            case SW:
                return shiftSouthWest(board);
            case SE:
                return shiftSouthEast(board);
            default:
                return EMPTY_BOARD;
        }
    }

    template<Direction D>
    constexpr Bitboard shift(Bitboard board) noexcept {
        static_assert(
            D == N  || D == S  || D == E  || D == W ||
            D == NE || D == NW || D == SE || D == SW
        );
        return shift(board, D);
    }

    constexpr Bitboard northFill(Bitboard board) noexcept{
        board |= board << N;
        board |= board << 2*N;
        board |= board << 4*N;
        return board;
    }

    constexpr Bitboard southFill(Bitboard board) noexcept{
        board |= board >> -S;
        board |= board >> -2*S;
        board |= board >> -4*S;
        return board;
    }

    constexpr Bitboard isolateLSB(Bitboard board) noexcept{
        if(board == 0){return EMPTY_BOARD;}
        return board & (~board + 1);
    }

    constexpr Bitboard clearLSB(Bitboard board) noexcept{
        return board ^ isolateLSB(board);
    }

    constexpr Square lsb(Bitboard board) noexcept{
        return Square(std::countr_zero(board));
    }

    constexpr Square msb(Bitboard board) noexcept{
        if(board == 0){return NO_SQUARE;}
        return Square(BOARD_SIZE-1-std::countl_zero(board));
    
    }

    constexpr bool isEmpty(Bitboard board) noexcept{
        return board == 0;
    }

    constexpr Square popLSB(Bitboard& board) noexcept{
        if(isEmpty(board)){return NO_SQUARE;}
        Square r = lsb(board);
        clearBit(board, r);
        return r;
    }

    constexpr Square popMSB(Bitboard& board) noexcept{
        if(isEmpty(board)){return NO_SQUARE;}
        Square r = msb(board);
        clearBit(board, r);
        return r;
    }

    

    constexpr bool hasSingleBit(Bitboard board) noexcept{
        return std::has_single_bit(board);
    }

    constexpr bool hasMultipleBits(Bitboard board) noexcept{
        return clearLSB(board) != 0;
    }
}
