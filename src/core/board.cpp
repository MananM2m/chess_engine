#include "engine/core/board.hpp"
#include <iostream>
#include <iomanip>


namespace chess {

    void printBoard(const Board& board, std::ostream& out){
        auto originalFlags = out.flags();
        auto originalFill = out.fill();

        for(int r = NUM_RANKS; r > 0; r--){
            out << std::dec << r << " ";
            for(int f = 0; f < NUM_FILES; f++){
                out << " " << pieceToChar(board.pieceAt(makeSquare(r-1,f)));
            }
            out << "\n";
        }

        out << "   a b c d e f g h\n";

        out.flags(originalFlags);
        out.fill(originalFill);
    }

}
