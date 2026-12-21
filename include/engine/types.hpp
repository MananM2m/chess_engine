#pragma once

#include <cstdint>
#include <cassert>
#include <string_view>
#include <string>
namespace chess {

    using Bitboard = std::uint64_t;

    enum Color : std::uint8_t{
        WHITE, BLACK
    };

    enum PieceType : std::uint8_t{
        PAWN,
        KNIGHT,
        BISHOP,
        ROOK,
        QUEEN,
        KING,
        NO_PIECE_TYPE
    };

    enum Square : std::uint8_t {
        A1, B1, C1, D1, E1, F1, G1, H1,
        A2, B2, C2, D2, E2, F2, G2, H2,
        A3, B3, C3, D3, E3, F3, G3, H3,
        A4, B4, C4, D4, E4, F4, G4, H4,
        A5, B5, C5, D5, E5, F5, G5, H5,
        A6, B6, C6, D6, E6, F6, G6, H6,
        A7, B7, C7, D7, E7, F7, G7, H7,
        A8, B8, C8, D8, E8, F8, G8, H8,
        NO_SQUARE
    };

    enum Piece : std::uint8_t{
        W_PAWN, W_KNIGHT, W_BISHOP, W_ROOK, W_QUEEN, W_KING,
        B_PAWN, B_KNIGHT, B_BISHOP, B_ROOK, B_QUEEN, B_KING,
        NO_PIECE
    };

    enum CastlingRights:std::uint8_t{
        NO_CASTLING=0,

        WHITE_KINGSIDE_CASTLING=1<<0,
        WHITE_QUEENSIDE_CASTLING=1<<1,
        BLACK_KINGSIDE_CASTLING=1<<2,
        BLACK_QUEENSIDE_CASTLING=1<<3,

        WHITE_CASTLING=WHITE_KINGSIDE_CASTLING | WHITE_QUEENSIDE_CASTLING,
        BLACK_CASTLING=BLACK_KINGSIDE_CASTLING | BLACK_QUEENSIDE_CASTLING,

        ALL_CASTLING = WHITE_CASTLING | BLACK_CASTLING
    };

    inline constexpr std::string_view REPRESENTATIONS =
    "PNBRQKpnbrqk.";

    constexpr int rankOf(Square square) noexcept{
        assert(square < NO_SQUARE);
        return square >> 3;
    }

    constexpr int fileOf(Square square) noexcept{
        assert(square < NO_SQUARE);
        return square & 7;
    }

    constexpr Square makeSquare(int rank, int file) noexcept{
        if(rank > 7 || file > 7 || rank < 0 || file < 0){
            return NO_SQUARE;
        }
        return static_cast<Square>((rank << 3) | file);
    }

    constexpr bool isValidSquare(Square square) noexcept{
        return square < NO_SQUARE;
    }

    constexpr Color oppositeColor(Color c) noexcept{
        assert(c < 2);
        return static_cast<Color>(c^1);
    }

    constexpr Piece makePiece(Color color, PieceType type) noexcept{
        if(color > BLACK || type >= NO_PIECE_TYPE ){
            return NO_PIECE;
        }
        return static_cast<Piece>(type+color*6);
    }

    constexpr Color colorOf(Piece piece) noexcept{
        assert(piece < NO_PIECE);
        return static_cast<Color>(piece > 5);
    }

    constexpr PieceType typeOf(Piece piece) noexcept{
        assert(piece < NO_PIECE);
        return static_cast<PieceType>(piece % 6);
    }

    constexpr char pieceToChar(Piece piece) noexcept {
        assert(piece <= NO_PIECE);
        return REPRESENTATIONS[piece];
    }

    constexpr Piece charToPiece(char character) noexcept {
        const auto index = REPRESENTATIONS.find(character);

        if (index == std::string_view::npos) {
            return NO_PIECE;
        }

        return static_cast<Piece>(index);
    }

    constexpr bool isValidCastlingRights(CastlingRights rights) noexcept{
        return (rights >> 4 == 0);
    }

    constexpr bool isValidEnPassantSquare(Square square) noexcept{
        if(square == NO_SQUARE){return true;}
        if(!isValidSquare(square)){return false;}
        return (rankOf(square) == 2) || rankOf(square) == 5;
    }

    inline std::string squareToString(Square square){
        assert(isValidSquare(square) || square == NO_SQUARE);
        if (square == NO_SQUARE){return "-";}
        std::string ret = "";
        ret += char('a' + fileOf(square));
        ret += char('1' + rankOf(square));
        return ret;
    }
    constexpr Square stringToSquare(std::string_view coordinates) noexcept{
        if(coordinates == "-"){return NO_SQUARE;}
        if (coordinates.size() != 2) {
            return NO_SQUARE;
        }
        return makeSquare(coordinates[1]-1-'0',char(coordinates[0]-'a'));
    }
}