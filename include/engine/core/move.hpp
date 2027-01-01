#pragma once

#include <cstdint>
#include <cassert>
#include "engine/types.hpp"

namespace chess {

    enum MoveFlag : std::uint8_t{
        QUIET_MOVE, DOUBLE_PAWN_PUSH, KING_CASTLE, QUEEN_CASTLE,
        CAPTURE, EN_PASSANT, Reserved1, Reserved2, KNIGHT_PROMOTION,
        BISHOP_PROMOTION, ROOK_PROMOTION, QUEEN_PROMOTION, KNIGHT_PROMOTION_CAPTURE,
        BISHOP_PROMOTION_CAPTURE, ROOK_PROMOTION_CAPTURE, QUEEN_PROMOTION_CAPTURE
    };

    constexpr bool isValidMoveFlag(MoveFlag flag) noexcept{
        return ((flag <= QUEEN_PROMOTION_CAPTURE) && (flag != Reserved1) && (flag != Reserved2));
    }

    class Move {
    private:
        std::uint16_t data_ = 0;

    public:
        constexpr bool operator==(const Move& other) const noexcept = default;  
        
        constexpr Move() noexcept = default;

        constexpr Move(
            Square from,
            Square to,
            MoveFlag flag = QUIET_MOVE
        ) noexcept{
            assert(isValidSquare(from) && isValidSquare(to) && (from != to) && isValidMoveFlag(flag));
            data_ = (flag << 12) | (to << 6) | from;
        }


        constexpr bool isNull() const noexcept{
            return data_ == 0;
        }

        constexpr Square from() const noexcept{
            if(isNull()){return NO_SQUARE;}
            return Square(data_ & H8);
        }

        constexpr Square to() const noexcept{
            if(isNull()){return NO_SQUARE;}
            return Square((data_ >> 6) & H8);
        }

        constexpr MoveFlag flag() const noexcept{
            if(isNull()){return QUIET_MOVE;}
            return MoveFlag(data_ >> 12);
        }

        constexpr std::uint16_t raw() const noexcept{
            return data_;
        }

        constexpr bool isCapture() const noexcept{
            return((flag() & CAPTURE) >> 2);
        }

        constexpr bool isPromotion() const noexcept{
            return((flag() & KNIGHT_PROMOTION) >> 3);
        }   

        constexpr bool isCastle() const noexcept{
            return(flag() == KING_CASTLE || flag() == QUEEN_CASTLE);
        }

        constexpr bool isEnPassant() const noexcept{
            return(flag() == EN_PASSANT);
        }

        constexpr bool isDoublePawnPush() const noexcept{
            return(flag() == DOUBLE_PAWN_PUSH);
        }

        constexpr PieceType promotionType() const noexcept{
            if(isNull()){return NO_PIECE_TYPE;}
            if(!isPromotion()){return NO_PIECE_TYPE;}
            return(PieceType((flag() & 3)+1));
        }

        std::string toUCI() const{
            if(isNull()){return "0000";}
            std::string ret = "";
            ret += squareToString(from());
            ret += squareToString(to());

            if(isPromotion()){
                switch(promotionType()){
                    case QUEEN: ret += "q";
                    case ROOK: ret += "r";
                    case KNIGHT: ret += "n";
                    case BISHOP: ret += "b";
                }
            }

            return ret;
        }
    };

}