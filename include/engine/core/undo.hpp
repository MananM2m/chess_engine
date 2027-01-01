#pragma once

#include "position.hpp"

namespace chess{
    struct UndoState {
        Piece capturedPiece = NO_PIECE;
        Square capturedSquare = NO_SQUARE;
        CastlingRights castlingRights = NO_CASTLING;
        Square enPassantSquare = NO_SQUARE;
        int halfmoveClock = 0;
        int fullmoveNumber = 1;
    };
}