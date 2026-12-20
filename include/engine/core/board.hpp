#pragma once

#include <array>
#include <cassert>
#include "engine/core/bitboard.hpp"

namespace chess {

    class Board{

        private:
        
        std::array<Bitboard, NUM_PIECES> piece_bitboards{};

        public:

        constexpr Bitboard pieces(Piece piece) const noexcept{
            assert(piece < NUM_PIECES);
            return piece_bitboards[piece];
        }
        constexpr Bitboard pieces(Color color, PieceType type) const noexcept{
            assert(color < NUM_COLORS && type < NUM_PIECE_TYPES);
            return pieces(makePiece(color, type));
        }
        constexpr Bitboard pieces(PieceType type) const noexcept{
            assert(type < NUM_PIECE_TYPES);
            return pieces(WHITE,type) | pieces(BLACK,type);
        }

        constexpr Bitboard occupancy(Color color) const noexcept{
            assert(color < NUM_COLORS);
            Bitboard ret = 0;
            for(int i = 0; i < NUM_PIECE_TYPES; i++){
                ret |= pieces(color, PieceType(i));
            }
            return ret;
        }
        constexpr Bitboard occupancy() const noexcept {
            Bitboard ret = EMPTY_BOARD;
            for (Bitboard board : piece_bitboards) {
                ret |= board;
            }
            return ret;
        }
        constexpr Bitboard enemyOccupancy(Color color) const noexcept{
            return occupancy(oppositeColor(color));
        }
        constexpr Bitboard emptySquares() const noexcept{
            return ~occupancy();
        }

        constexpr bool isOccupied(Square square) const noexcept {
            return pieceAt(square) != NO_PIECE;
        }
        constexpr bool isEmpty(Square square) const noexcept{
            return !isOccupied(square);
        }
        constexpr bool isOccupied(Square square, Color color) const noexcept {
            assert(color < NUM_COLORS);
            Piece piece = pieceAt(square);
            return piece != NO_PIECE && colorOf(piece) == color;
        }
        constexpr Piece pieceAt(Square square) const noexcept{
            assert(square < BOARD_SIZE);
            Bitboard mask = squareMask(square);
            for(int i = 0; i < NUM_PIECES; i++){
                if(piece_bitboards[i] & mask){return Piece(i);}
            }
            return NO_PIECE;
        }

        constexpr int pieceCount(Piece piece) const noexcept{
            return countBits(pieces(piece));
        }
        constexpr int pieceCount(Color color) const noexcept{
            return countBits(occupancy(color));
        }
        constexpr int pieceCount(PieceType type) const noexcept{
            return countBits(pieces(type));
        }
        constexpr int pieceCount(Color color, PieceType type) const noexcept{
            return countBits(pieces(color,type));
        }
        constexpr int pieceCount() const noexcept{
            return countBits(occupancy());
        }
        constexpr Square kingSquare(Color color) const noexcept{
            return lsb(pieces(color,KING));
        }

        constexpr void clear() noexcept{
            piece_bitboards.fill(0);
        }
        constexpr void putPiece(Piece piece, Square square) noexcept{
            assert(piece < NUM_PIECES && isValidSquare(square));
            assert(isEmpty(square));

            setBit(piece_bitboards[piece],square);
        }
        constexpr Piece removePiece(Square square) noexcept{
            assert(isValidSquare(square));
            Piece ret = pieceAt(square);
            if(ret != NO_PIECE){
                clearBit(piece_bitboards[ret],square);
            }
            return ret;
        }
        constexpr void movePiece(Square from, Square to) noexcept{
            assert(isValidSquare(from) && isValidSquare(to) && 
            from != to && isOccupied(from) && isEmpty(to));

            putPiece(removePiece(from),to);

        }

        constexpr bool isConsistent() const noexcept{
            Bitboard seen = 0;
            for(Bitboard board : piece_bitboards){
                if((seen & board) != 0){return false;}
                seen |= board;
            }
            return true;
        }
    };

    void printBoard(const Board& board, std::ostream& out);
}
