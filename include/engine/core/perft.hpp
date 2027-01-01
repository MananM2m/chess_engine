#pragma once

#include <cstdint>
#include <cassert>
#include <ostream>
#include "engine/core/movelist.hpp"
#include "engine/core/movegen.hpp"
#include "engine/core/position.hpp"


namespace chess{

    inline std::uint64_t perft(
        Position& position,
        int depth
    ) noexcept{
        assert(depth > -1);
        if(depth == 0){
            return 1;
        }

        MoveList legals{};
        generateLegalMoves(position,legals);

        if (depth == 1) {
            return static_cast<std::uint64_t>(legals.size());
        }

        std::uint64_t count = 0;

        for(const Move m : legals){
            UndoState u{};
            position.makeMove(m,u);
            count += perft(position,depth-1);
            position.unmakeMove(m,u);
        }

        return count;
    }   

    inline std::uint64_t perftDivide(
        Position& position,
        int depth,
        std::ostream& out
    ) {
        assert(depth >= 1);

        MoveList moves{};
        generateLegalMoves(position, moves);

        std::uint64_t total = 0;

        for (const Move move : moves) {
            UndoState undo{};
            position.makeMove(move, undo);
            const std::uint64_t nodes = perft(position, depth - 1);
            position.unmakeMove(move, undo);
            out << move.toUCI() << ": " << nodes << '\n';
            total += nodes;
        }

        out << "\nTotal nodes: " << total << '\n';

        return total;
    }
}