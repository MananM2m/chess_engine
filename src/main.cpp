#include <iostream>
#include "engine/core/bitboard.hpp"

using namespace chess;

int main() {
     std::cout << "Chess Engine " << CHESS_VERSION << '\n';

        printBitboard(RANK_2,std::cout);
        printBitboard(CENTER,std::cout);
        printBitboard(LIGHT_SQUARES,std::cout);
     return 0;
 }

