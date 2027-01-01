#pragma once

#include "movelist.hpp"
#include "engine/core/move.hpp"
#include "engine/core/position.hpp"
#include <array>
#include <cassert>
#include <array>

namespace chess {

    template<PieceType P>
    constexpr void generatePieceMoves(
        const Position& position,
        MoveList& moves
    ) noexcept {
        static_assert(P > PAWN && P < NO_PIECE_TYPE);

        const Board& board = position.board();
        const Color color = position.sideToMove();

        const Bitboard selfOccupancy = board.occupancy(color);
        const Bitboard opponentOccupancy = board.occupancy(oppositeColor(color));
        const Bitboard occupied = board.occupancy();
        const Bitboard enemyKing = board.pieces(oppositeColor(color), KING);

        Bitboard pieces = board.pieces(color, P);

        while (pieces != EMPTY_BOARD) {
            const Square from = popLSB(pieces);

            Bitboard targets =
                pieceAttacks<P>(from, occupied, color) &
                ~selfOccupancy &
                ~enemyKing;

            while (targets != EMPTY_BOARD) {
                const Square to = popLSB(targets);

                const MoveFlag flag = getBit(opponentOccupancy, to)
                    ? CAPTURE
                    : QUIET_MOVE;

                moves.push(Move(from, to, flag));
            }
        }
    }

    constexpr void generatePawnPushes(
        const Position& position,
        MoveList& moves
    ) noexcept{
        const Board& board = position.board();
        const Color color = position.sideToMove();
        const Bitboard occupancy = board.occupancy();
        const Bitboard maxRank = color ? RANK_2 : RANK_7;
        const Bitboard pushRank = color ? RANK_7 : RANK_2;
        const Bitboard pawns = board.pieces(color,PAWN);
        const Direction push = color ? S : N;

        Bitboard pushablePawns = pawns & ~maxRank;
        Bitboard doublePushablePawns = pushablePawns & pushRank;
        Bitboard promotionPawns = pawns & maxRank;

        while(pushablePawns != EMPTY_BOARD){
            const Square from = popLSB(pushablePawns);
            const Square to = static_cast<Square>(from + push);
            if(!getBit(occupancy, to)){
                moves.push(Move(from,to,QUIET_MOVE));
            }
        }

        while(doublePushablePawns != EMPTY_BOARD){
            const Square from = popLSB(doublePushablePawns);
            const Square to = static_cast<Square>(from + 2*push);
            if(!getBit(occupancy, to) && !getBit(occupancy,static_cast<Square>(from + push))){
                moves.push(Move(from,to,DOUBLE_PAWN_PUSH));
            }
        }

        while(promotionPawns != EMPTY_BOARD){
            const Square from = popLSB(promotionPawns);
            const Square to = static_cast<Square>(from + push);
            if(!getBit(occupancy, to)){
                moves.push(Move(from,to,QUEEN_PROMOTION));
                moves.push(Move(from,to,ROOK_PROMOTION));
                moves.push(Move(from,to,KNIGHT_PROMOTION));
                moves.push(Move(from,to,BISHOP_PROMOTION));
            }
        }

    }

    constexpr void generatePawnCaptures(
        const Position& position,
        MoveList& moves
    ) noexcept{
        const Board& board = position.board();
        const Color color = position.sideToMove();
        const Bitboard enemyOccupancy = board.occupancy(oppositeColor(color)) & ~board.pieces(oppositeColor(color),KING);
        const Bitboard pawns = board.pieces(color,PAWN);
        const Bitboard maxRank = color ? RANK_2 : RANK_7;

        Bitboard capturePawns = pawns & ~maxRank;
        Bitboard promotionCapturePawns = pawns & maxRank;

        while(capturePawns != EMPTY_BOARD){
            const Square from = popLSB(capturePawns);
            Bitboard captureTargets = pawnAttacks(color,from) & enemyOccupancy;
            if(captureTargets == EMPTY_BOARD){continue;}
            while(captureTargets != EMPTY_BOARD){
                const Square to = popLSB(captureTargets);
                moves.push(Move(from,to,CAPTURE));
            }
        }

        while(promotionCapturePawns != EMPTY_BOARD){
            const Square from = popLSB(promotionCapturePawns);
            Bitboard captureTargets = pawnAttacks(color,from) & enemyOccupancy;
            while(captureTargets != EMPTY_BOARD){
                const Square to = popLSB(captureTargets);
                moves.push(Move(from,to,KNIGHT_PROMOTION_CAPTURE));
                moves.push(Move(from,to,BISHOP_PROMOTION_CAPTURE));
                moves.push(Move(from,to,QUEEN_PROMOTION_CAPTURE));
                moves.push(Move(from,to,ROOK_PROMOTION_CAPTURE));
            }
        }
        
    }

    constexpr void generateEnPassantMoves(
        const Position& position,
        MoveList& moves
    ) noexcept {
        if (!position.hasEnPassantSquare()) {
            return;
        }

        const Color color = position.sideToMove();
        const Square target = position.enPassantSquare();
        const Bitboard pawns = position.board().pieces(color, PAWN);

        Bitboard attackers =
            pawns & pawnAttacks(oppositeColor(color), target);

        while (attackers != EMPTY_BOARD) {
            const Square from = popLSB(attackers);

            assert(rankOf(from) == (color == WHITE ? 4 : 3));

            moves.push(Move(from, target, EN_PASSANT));
        }
    }

    constexpr void generatePawnMoves(
        const Position& position,
        MoveList& moves
    ) noexcept{
        generatePawnPushes(position,moves);
        generatePawnCaptures(position,moves);
        generateEnPassantMoves(position,moves);
    }

    constexpr void generateCastlingMoves(
        const Position& position,
        MoveList& moves
    ) noexcept {
        const Board& board = position.board();
        const Color color = position.sideToMove();
        const Color enemy = oppositeColor(color);
        const bool white = color == WHITE;

        const Square kingFrom = white ? E1 : E8;

        const CastlingRights kingside = white
            ? WHITE_KINGSIDE_CASTLING
            : BLACK_KINGSIDE_CASTLING;

        const CastlingRights queenside = white
            ? WHITE_QUEENSIDE_CASTLING
            : BLACK_QUEENSIDE_CASTLING;

        if (board.pieceAt(kingFrom) != makePiece(color, KING) ||
            position.isSquareAttacked(kingFrom, enemy)) {
            return;
        }

        if (position.hasCastlingRights(kingside)) {
            const Square rookFrom = white ? H1 : H8;
            const Square kingThrough = white ? F1 : F8;
            const Square kingTo = white ? G1 : G8;

            if (board.pieceAt(rookFrom) == makePiece(color, ROOK) &&
                board.isEmpty(kingThrough) &&
                board.isEmpty(kingTo) &&
                !position.isSquareAttacked(kingThrough, enemy) &&
                !position.isSquareAttacked(kingTo, enemy)) {
                moves.push(Move(kingFrom, kingTo, KING_CASTLE));
            }
        }

        if (position.hasCastlingRights(queenside)) {
            const Square rookFrom = white ? A1 : A8;
            const Square extra = white ? B1 : B8;
            const Square kingThrough = white ? D1 : D8;
            const Square kingTo = white ? C1 : C8;

            if (board.pieceAt(rookFrom) == makePiece(color, ROOK) &&
                board.isEmpty(extra) &&
                board.isEmpty(kingThrough) &&
                board.isEmpty(kingTo) &&
                !position.isSquareAttacked(kingThrough, enemy) &&
                !position.isSquareAttacked(kingTo, enemy)) {
                moves.push(Move(kingFrom, kingTo, QUEEN_CASTLE));
            }
        }
    }

    constexpr void generatePseudoLegalMoves(
        const Position& position,
        MoveList& moves
    ) noexcept {
        moves.clear();

        generatePawnMoves(position, moves);
        generatePieceMoves<KNIGHT>(position, moves);
        generatePieceMoves<BISHOP>(position, moves);
        generatePieceMoves<ROOK>(position, moves);
        generatePieceMoves<QUEEN>(position, moves);
        generatePieceMoves<KING>(position, moves);
        generateCastlingMoves(position, moves);
    }

    constexpr void generateLegalMoves(
        Position& position,
        MoveList& moves
    ) noexcept{
        moves.clear();
        const Color color = position.sideToMove();
        MoveList pLegal{};
        generatePseudoLegalMoves(position,pLegal);

        for(Move m : pLegal){
            UndoState u{};
            position.makeMove(m,u);
            if(!position.isInCheck(color)){
                moves.push(m);
            }
                position.unmakeMove(m,u);
        }
    }

}
