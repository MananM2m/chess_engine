#include <iostream>
#include "engine/core/bitboard.hpp"
#include "engine/core/position.hpp"

using namespace chess;

int main() {
    std::cout << "Chess Engine " << CHESS_VERSION << '\n';

    Position position{Position::startingPosition()};
    
    assert(position.setFEN("1rb1kbnr/p1q1p1pp/1pnp4/2p2pP1/2P1P3/3P1Q2/PP2NP1P/RNB1KBR1 w Qk f6 0 1"));

    printBoard(position.board(), std::cout);
    std::cout << position.toFEN();
    return 0;
 }

