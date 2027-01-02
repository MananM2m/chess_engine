#include <iostream>
#include "engine/core/bitboard.hpp"
#include "engine/core/position.hpp"
#include "engine/search/search.hpp"

using namespace chess;

int main() {
    std::cout << "Chess Engine " << CHESS_VERSION << '\n';

    Position position{Position::startingPosition()};
    
    position.setFEN("r1bqkbnr/pp1p1pp1/n1p4p/4p2Q/2B5/4P3/PPPP1PPP/RNB1K1NR w KQkq e6 0 1");

    printBoard(position.board(), std::cout);
    std::cout << "BEST MOVE: " << (search(position,2).bestMove).toUCI();
    return 0;
 }

