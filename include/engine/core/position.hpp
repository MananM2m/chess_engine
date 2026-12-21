#pragma once

#include "engine/core/board.hpp"
#include <array>
#include <string>
#include <string_view>

namespace chess {
    class Position{
        private:
        Board board_{};
        Color toMove_ = WHITE;
        int halfmoveClock_ = 0;
        int fullmoveNumber_ = 1;
        CastlingRights castlingRights_ = NO_CASTLING;
        Square enPassantSquare_ = NO_SQUARE;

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

        constexpr CastlingRights castlingRights() const noexcept{
            return castlingRights_;
        }

        constexpr void setCastlingRights(CastlingRights rights) noexcept{
            assert(isValidCastlingRights(rights));
            castlingRights_ = rights;
        }

        constexpr bool hasCastlingRights(CastlingRights rights) const noexcept{
            assert(isValidCastlingRights(rights));
            return (castlingRights_ & rights) == rights;
        }

        constexpr void addCastlingRights(CastlingRights rights) noexcept{
            assert(isValidCastlingRights(rights));
            setCastlingRights(CastlingRights(castlingRights_ | rights));
        }

        constexpr void removeCastlingRights(CastlingRights rights) noexcept{
            assert(isValidCastlingRights(rights));
            setCastlingRights(static_cast<CastlingRights>(castlingRights_ & ~rights));
        }


        constexpr Square enPassantSquare() const noexcept{
            return enPassantSquare_;
        }

        constexpr bool hasEnPassantSquare() const noexcept{
            return enPassantSquare_ != NO_SQUARE;
        }

        constexpr void setEnPassantSquare(Square square) noexcept{
            assert(isValidEnPassantSquare(square));
            enPassantSquare_ = square;
        }

        constexpr void clearEnPassantSquare() noexcept{
            enPassantSquare_ = NO_SQUARE;
        }

        constexpr void clear() noexcept{
            board_.clear();
            toMove_ = WHITE;
            halfmoveClock_ = 0;
            fullmoveNumber_ = 1;
            castlingRights_ = NO_CASTLING;
            enPassantSquare_ = NO_SQUARE;
        }
        constexpr bool isConsistent() const noexcept{
            return (
                board_.isConsistent() && 
                (toMove_ == WHITE || toMove_ == BLACK) && 
                halfmoveClock_ > -1 && 
                fullmoveNumber_ > 0 &&
                isValidCastlingRights(castlingRights_) &&
                isValidEnPassantSquare(enPassantSquare_)
            );
        }

        constexpr void setStartingPosition() noexcept{
            clear();
            setCastlingRights(ALL_CASTLING);
            constexpr std::array<PieceType, NUM_FILES> backRank = {
                ROOK, KNIGHT, BISHOP, QUEEN,
                KING, BISHOP, KNIGHT, ROOK
            };
            for(int i = 0; i < NUM_FILES; i++){
                for(int j = 0; j < NUM_COLORS; j++){
                    board_.putPiece(makePiece(Color(j),backRank[i]),makeSquare(7*j,i));
                    board_.putPiece(makePiece(Color(j),PAWN),makeSquare(1+j*5,i));
                }
            }
        }

        static constexpr Position startingPosition() noexcept{
            Position p{};
            p.setStartingPosition();
            return p;
        }

        bool setFEN(std::string_view fen);

        std::string toFEN() const;

    };
}
