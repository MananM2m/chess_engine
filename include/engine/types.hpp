#pragma once
#include <cstdint>

namespace chess {
enum class Color { White, Black };

enum class PieceType { None, Pawn, Knight, Bishop, Rook, Queen, King };

using Square = int;

struct Piece {
    Color color;
    PieceType type;
};

} // namespace chess
