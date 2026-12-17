#include "engine/core/bitboard.hpp"
#include <iostream>
#include <iomanip>


namespace chess {

    void printBitboard(Bitboard board, std::ostream& out){
        auto originalFlags = out.flags();
        auto originalFill = out.fill();

        for(int r = NUM_RANKS; r > 0; r--){
            out << std::dec << r << " ";
            for(int f = 0; f < NUM_FILES; f++){
                getBit(board, makeSquare(r-1,f)) ? std::cout << " 1": std::cout << " .";
            }
            out << "\n";
        }

        out << "\n   a b c d e f g h\nHex: 0x" 
        << std::setw(16) << std::noshowbase << std::right << std::setfill('0') << std::hex << std::uppercase << 
        board 
        << std::dec << "\nSet bits: " << countBits(board) << "\n";

        out.flags(originalFlags);
        out.fill(originalFill);
    }

}
