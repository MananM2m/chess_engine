#pragma once

#include "engine/constants.hpp"
#include "engine/core/position.hpp"
#include "engine/core/movelist.hpp"
#include "engine/core/movegen.hpp"
#include "engine/evaluation/evaluation.hpp"

namespace chess {

    struct SearchResult {
        Move bestMove{};
        int score = 0;
        int depth = 0;
    };

    inline int negamax(
        Position& position,
        int depth,
        int ply
    ) noexcept{

        assert(depth >= 0);
        assert(ply >= 0 && ply < MAX_PLY);
        assert(depth < MAX_PLY - ply);

        MoveList moves{};
        generateLegalMoves(position,moves);

        if(moves.size() == 0){
            if(position.isInCheck()){
                return ply - MATE_SCORE;
            }
            return 0;
        }

        if(depth == 0){
            return evaluate(position);
        }

        int max = -INFINITY_SCORE;
        for(Move m : moves){
            UndoState u{};
            position.makeMove(m,u);
            const int e = -negamax(position,depth-1,ply+1);
            if(e > max){
                max = e;
            }
            position.unmakeMove(m,u);
        }

        return max;
    }

    inline SearchResult search(
        Position& position,
        int depth
    ) noexcept{
        assert(depth > 0 && depth < MAX_PLY);
        
        MoveList moves{};
        generateLegalMoves(position, moves);

        if(moves.empty()){
            return SearchResult{
                Move{},
                position.isInCheck() ? -MATE_SCORE : 0,
                depth
            };
        }

        Move best{};
        int max = -INFINITY_SCORE;

        for(Move m : moves){
            UndoState u{};
            position.makeMove(m,u);
            const int n = -negamax(position,depth-1,1);
            if(n > max){
                max = n;
                best = m;
            }
            position.unmakeMove(m,u);
        }
        

        return SearchResult{best,max,depth};
    }


}
