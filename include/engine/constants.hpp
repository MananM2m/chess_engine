#pragma once


#include <cstdint>
#include "engine/types.hpp"

namespace chess {

    
    inline constexpr int NUM_FILES = 8;
    inline constexpr int NUM_RANKS = 8;
    inline constexpr int BOARD_SIZE = NUM_FILES*NUM_RANKS;
    inline constexpr int NUM_COLORS = 2;
    inline constexpr int NUM_PIECE_TYPES = 6;
    inline constexpr int NUM_PIECES = NUM_PIECE_TYPES*NUM_COLORS;
    inline constexpr int MAX_MOVES = 256;
    inline constexpr int MAX_PLY = 128;
    inline constexpr int MATE_SCORE = 30000;
    inline constexpr int INFINITY_SCORE = 32000;

    inline constexpr int NUM_DIRECTIONS = 8;

    inline constexpr Bitboard FULL_BOARD = 
    (0xFFFFFFFFFFFFFFFFULL);
    inline constexpr Bitboard EMPTY_BOARD =
    (~FULL_BOARD);

    inline constexpr Bitboard RANK_1 = 0xFFULL;
    inline constexpr Bitboard FILE_A = 0x0101010101010101ULL;

    constexpr Bitboard rankMask(int rank) noexcept{
        if(rank >= NUM_RANKS || rank < 0){
            return EMPTY_BOARD;
        }
        return RANK_1 << NUM_FILES*rank;
    }

    constexpr Bitboard fileMask(int file) noexcept{
        if(file >= NUM_FILES || file < 0){
            return EMPTY_BOARD;
        }
        return FILE_A << file;
    }
    
    inline constexpr Bitboard RANK_2 = rankMask(1);
    inline constexpr Bitboard RANK_3 = rankMask(2);
    inline constexpr Bitboard RANK_4 = rankMask(3);
    inline constexpr Bitboard RANK_5 = rankMask(4);
    inline constexpr Bitboard RANK_6 = rankMask(5);
    inline constexpr Bitboard RANK_7 = rankMask(6);
    inline constexpr Bitboard RANK_8 = rankMask(7);

    
    inline constexpr Bitboard FILE_B = fileMask(1);
    inline constexpr Bitboard FILE_C = fileMask(2);
    inline constexpr Bitboard FILE_D = fileMask(3);
    inline constexpr Bitboard FILE_E = fileMask(4);
    inline constexpr Bitboard FILE_F = fileMask(5);
    inline constexpr Bitboard FILE_G = fileMask(6);
    inline constexpr Bitboard FILE_H = fileMask(7);

    inline constexpr Bitboard CORNERS =
    (RANK_1 | RANK_8) & (FILE_A | FILE_H);

    inline constexpr Bitboard CENTER =
    ((RANK_4 | RANK_5) & (FILE_D | FILE_E));

    inline constexpr Bitboard EXTENDED_CENTER =
    (FILE_C | FILE_D | FILE_E | FILE_F) &
    (RANK_3 | RANK_4 | RANK_5 | RANK_6);

    inline constexpr Bitboard BOARD_EDGES = 
    (RANK_1 | RANK_8 | FILE_A | FILE_H);

    inline constexpr Bitboard LIGHT_SQUARES = 
    (RANK_2 ^ RANK_4 ^ RANK_6 ^ RANK_8 ^ FILE_B ^ FILE_D ^ FILE_F ^ FILE_H);

    inline constexpr Bitboard DARK_SQUARES = 
    (~LIGHT_SQUARES);

    inline constexpr Bitboard QUEENSIDE = 
    (FILE_A | FILE_B | FILE_C | FILE_D);

    inline constexpr Bitboard KINGSIDE = 
    (~QUEENSIDE);

    inline constexpr Bitboard WHITE_HALF = 
    (RANK_1 | RANK_2 | RANK_3 | RANK_4);

    inline constexpr Bitboard BLACK_HALF = 
    (~WHITE_HALF);
    

    enum Direction:std::int8_t{
        N = 8,
        S = -N,
        E = 1,
        W = -E,
        
        NE = N + E,
        NW = N + W,
        SE = S + E,
        SW = S + W
    };

}
