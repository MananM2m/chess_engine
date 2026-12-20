#include <iostream>
#include "engine/core/bitboard.hpp"
#include "engine/core/position.hpp"

using namespace chess;

int main() {
    std::cout << "Chess Engine " << CHESS_VERSION << '\n';

    Position position = Position::startingPosition();

    printBoard(position.board(), std::cout);
    return 0;
 }

