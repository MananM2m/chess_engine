#pragma once

#include "engine/core/board.hpp"
#include "engine/core/attacks.hpp"
#include <array>
#include <string>
#include <string_view>
#include <algorithm>
#include "engine/core/undo.hpp"
#include "engine/core/move.hpp"

namespace chess {
    class Position{
        private:
        Board board_{};
        Color toMove_ = WHITE;
        int halfmoveClock_ = 0;
        int fullmoveNumber_ = 1;
        CastlingRights castlingRights_ = NO_CASTLING;
        Square enPassantSquare_ = NO_SQUARE;

        constexpr bool hasValidKingCount() const noexcept{
            return (board_.pieceCount(WHITE, KING) == 1) &&
                    (board_.pieceCount(BLACK, KING) == 1);
        }
        constexpr bool hasValidPawnPlacement() const noexcept{
            return (board_.pieces(PAWN) & (RANK_1 | RANK_8)) == 0;
        }
        constexpr bool validatePromotions(Color color) const noexcept{
            return std::max(0,board_.pieceCount(color, QUEEN) - 1) +
                    std::max(0,board_.pieceCount(color, ROOK) - 2) +
                    std::max(0,board_.pieceCount(color, BISHOP) - 2) + 
                    std::max(0,board_.pieceCount(color, KNIGHT) - 2) +
                    std::max(0,board_.pieceCount(color, PAWN)) <= 8;
        }
        constexpr bool hasValidPieceCount() const noexcept {
            return board_.pieceCount(WHITE) <= 16 &&
                board_.pieceCount(BLACK) <= 16 &&
                board_.pieceCount(WHITE, PAWN) <= 8 &&
                board_.pieceCount(BLACK, PAWN) <= 8 &&
                validatePromotions(WHITE) &&
                validatePromotions(BLACK);
        }
        constexpr bool hasValidKingSeparation() const noexcept {
            const Bitboard whiteKing = board_.pieces(WHITE, KING);
            const Bitboard blackKing = board_.pieces(BLACK, KING);

            return (kingAttacks(whiteKing) & blackKing) == EMPTY_BOARD;
        }

        constexpr bool hasValidCastlingRights() const noexcept{
            if(hasCastlingRights(WHITE_KINGSIDE_CASTLING)){
                if (board_.pieceAt(E1) != W_KING || board_.pieceAt(H1) != W_ROOK){
                    return false;
                }
            }
            if(hasCastlingRights(WHITE_QUEENSIDE_CASTLING)){
                if (board_.pieceAt(E1) != W_KING || board_.pieceAt(A1) != W_ROOK){
                    return false;
                }
            }
            if(hasCastlingRights(BLACK_KINGSIDE_CASTLING)){
                if (board_.pieceAt(E8) != B_KING || board_.pieceAt(H8) != B_ROOK){
                    return false;
                }
            }
            if(hasCastlingRights(BLACK_QUEENSIDE_CASTLING)){
                if (board_.pieceAt(E8) != B_KING || board_.pieceAt(A8) != B_ROOK){
                    return false;
                }
            }
            return true;
            
        }

        constexpr bool hasValidEnPassantState() const noexcept {
            if (!hasEnPassantSquare()) {
                return true;
            }

            const Square ep = enPassantSquare_;

            const bool whiteToMove = sideToMove() == WHITE;

            if (!board_.isEmpty(ep) || halfmoveClock_ != 0) {
                return false;
            }
            if (rankOf(ep) != (whiteToMove ? 5 : 2)) {
                return false;
            }
            const Square pawnSquare = static_cast<Square>(
                ep + (whiteToMove ? -8 : 8)
            );
            const Square originSquare = static_cast<Square>(
                ep + (whiteToMove ? 8 : -8)
            );
            const Piece expectedPawn = whiteToMove ? B_PAWN : W_PAWN;

            return board_.pieceAt(pawnSquare) == expectedPawn &&
                board_.isEmpty(originSquare);
        }

        public:
        constexpr const Board& board() const noexcept{
            return board_;
        }
        constexpr Color sideToMove() const noexcept{
            return toMove_;
        }
        constexpr Color opponent() const noexcept{
            return oppositeColor(toMove_);
        }
        constexpr int halfmoveClock() const noexcept{
            return halfmoveClock_;
        }
        constexpr int fullmoveNumber() const noexcept{
            return fullmoveNumber_;
        }

        constexpr void setBoard(const Board& board) noexcept{
            assert(board.isConsistent());
            board_ = board;
        }
        constexpr void setSideToMove(Color color) noexcept{
            assert(color < NUM_COLORS);
            toMove_ = color;
        }
        constexpr void setHalfmoveClock(int value) noexcept{
            assert(value > -1);
            halfmoveClock_ = value;
        }
        constexpr void setFullmoveNumber(int value) noexcept{
            assert(value > 0);
            fullmoveNumber_ = value;
        }

        constexpr CastlingRights castlingRights() const noexcept{
            return castlingRights_;
        }

        constexpr void setCastlingRights(CastlingRights rights) noexcept{
            assert(isValidCastlingRights(rights));
            castlingRights_ = rights;
        }

        constexpr bool hasCastlingRights(CastlingRights rights) const noexcept{
            assert(isValidCastlingRights(rights));
            return (castlingRights_ & rights) == rights;
        }

        constexpr void addCastlingRights(CastlingRights rights) noexcept{
            assert(isValidCastlingRights(rights));
            setCastlingRights(CastlingRights(castlingRights_ | rights));
        }

        constexpr void removeCastlingRights(CastlingRights rights) noexcept{
            assert(isValidCastlingRights(rights));
            setCastlingRights(static_cast<CastlingRights>(castlingRights_ & ~rights));
        }


        constexpr Square enPassantSquare() const noexcept{
            return enPassantSquare_;
        }

        constexpr bool hasEnPassantSquare() const noexcept{
            return enPassantSquare_ != NO_SQUARE;
        }

        constexpr void setEnPassantSquare(Square square) noexcept{
            assert(isValidEnPassantSquare(square));
            enPassantSquare_ = square;
        }

        constexpr void clearEnPassantSquare() noexcept{
            enPassantSquare_ = NO_SQUARE;
        }

        constexpr void clear() noexcept{
            board_.clear();
            toMove_ = WHITE;
            halfmoveClock_ = 0;
            fullmoveNumber_ = 1;
            castlingRights_ = NO_CASTLING;
            enPassantSquare_ = NO_SQUARE;
        }
        constexpr bool isConsistent() const noexcept{
            return (
                board_.isConsistent() && 
                (toMove_ == WHITE || toMove_ == BLACK) && 
                halfmoveClock_ > -1 && 
                fullmoveNumber_ > 0 &&
                isValidCastlingRights(castlingRights_) &&
                isValidEnPassantSquare(enPassantSquare_)
            );
        }

        constexpr void setStartingPosition() noexcept{
            clear();
            setCastlingRights(ALL_CASTLING);
            constexpr std::array<PieceType, NUM_FILES> backRank = {
                ROOK, KNIGHT, BISHOP, QUEEN,
                KING, BISHOP, KNIGHT, ROOK
            };
            for(int i = 0; i < NUM_FILES; i++){
                for(int j = 0; j < NUM_COLORS; j++){
                    board_.putPiece(makePiece(Color(j),backRank[i]),makeSquare(7*j,i));
                    board_.putPiece(makePiece(Color(j),PAWN),makeSquare(1+j*5,i));
                }
            }
        }

        static constexpr Position startingPosition() noexcept{
            Position p{};
            p.setStartingPosition();
            return p;
        }

        bool setFEN(std::string_view fen);

        std::string toFEN() const;

        constexpr bool isValid() const noexcept {
            return isConsistent() &&
                hasValidKingCount() &&
                hasValidPawnPlacement() &&
                hasValidPieceCount() &&
                hasValidKingSeparation() &&
                hasValidCastlingRights() &&
                hasValidEnPassantState();
        }

        constexpr Bitboard attackersTo(
            Square square,
            Color attackingColor
        ) const noexcept {
            assert(isValidSquare(square));
            assert(attackingColor < NUM_COLORS);

            const Bitboard occupied = board_.occupancy();
            const Bitboard queens = board_.pieces(attackingColor, QUEEN);

            return
                (pawnAttacks(oppositeColor(attackingColor), square) &
                board_.pieces(attackingColor, PAWN)) |

                (knightAttacks(square) &
                board_.pieces(attackingColor, KNIGHT)) |

                (kingAttacks(square) &
                board_.pieces(attackingColor, KING)) |

                (rookAttacks(square, occupied) &
                (board_.pieces(attackingColor, ROOK) | queens)) |

                (bishopAttacks(square, occupied) &
                (board_.pieces(attackingColor, BISHOP) | queens));
        }

        constexpr bool isSquareAttacked(
            Square square,
            Color attackingColor
        ) const noexcept {
            return attackersTo(square, attackingColor) != EMPTY_BOARD;
        }

        constexpr bool isInCheck(Color color) const noexcept {
            assert(color < NUM_COLORS);

            const Bitboard king = board_.pieces(color, KING);
            assert(hasSingleBit(king));

            return isSquareAttacked(lsb(king), oppositeColor(color));
        }

        constexpr bool isInCheck() const noexcept {
            return isInCheck(sideToMove());
        }

        constexpr bool isInDoubleCheck(Color color) const noexcept {
            assert(color < NUM_COLORS);

            const Bitboard king = board_.pieces(color, KING);
            assert(hasSingleBit(king));

            return countBits(
                attackersTo(lsb(king), oppositeColor(color))
            ) > 1;
        }

        constexpr void updateCastlingRights(Move move) noexcept {
            const Square from = move.from();
            const Square to = move.to();
            const Piece piece = board_.pieceAt(from);

            if (piece == W_KING) {
                removeCastlingRights(WHITE_CASTLING);
            } else if (piece == B_KING) {
                removeCastlingRights(BLACK_CASTLING);
            }
            if (piece == W_ROOK) {
                if (from == H1) {
                    removeCastlingRights(WHITE_KINGSIDE_CASTLING);
                }
                if (from == A1) {
                    removeCastlingRights(WHITE_QUEENSIDE_CASTLING);
                }
            }
            if (piece == B_ROOK) {
                if (from == H8) {
                    removeCastlingRights(BLACK_KINGSIDE_CASTLING);
                }
                if (from == A8) {
                    removeCastlingRights(BLACK_QUEENSIDE_CASTLING);
                }
            }
            if (!move.isCapture()) {
                return;
            }

            const Piece captured = board_.pieceAt(to);

            if (captured == W_ROOK) {
                if (to == H1) {
                    removeCastlingRights(WHITE_KINGSIDE_CASTLING);
                }
                if (to == A1) {
                    removeCastlingRights(WHITE_QUEENSIDE_CASTLING);
                }
            }
            if (captured == B_ROOK) {
                if (to == H8) {
                    removeCastlingRights(BLACK_KINGSIDE_CASTLING);
                }
                if (to == A8) {
                    removeCastlingRights(BLACK_QUEENSIDE_CASTLING);
                }
            }
        }

        constexpr void makeMove(
            Move move,
            UndoState& undo
        ) noexcept {
            assert(!move.isNull());

            const Square from = move.from();
            const Square to = move.to();
            const Color color = sideToMove();
            const MoveFlag flag = move.flag();

            const Piece movingPiece = board_.pieceAt(from);

            assert(movingPiece != NO_PIECE);
            assert(colorOf(movingPiece) == color);

            undo = UndoState{};
            undo.castlingRights = castlingRights();
            undo.enPassantSquare = enPassantSquare();
            undo.halfmoveClock = halfmoveClock();
            undo.fullmoveNumber = fullmoveNumber();

            if (move.isCastle()) {
                const CastlingRights required = flag == KING_CASTLE
                    ? (color == WHITE
                        ? WHITE_KINGSIDE_CASTLING
                        : BLACK_KINGSIDE_CASTLING)
                    : (color == WHITE
                        ? WHITE_QUEENSIDE_CASTLING
                        : BLACK_QUEENSIDE_CASTLING);

                assert(hasCastlingRights(required));
            }

            updateCastlingRights(move);

            if (move.isCapture()) {
                undo.capturedSquare = move.isEnPassant()
                    ? static_cast<Square>(color == WHITE ? to - 8 : to + 8)
                    : to;

                undo.capturedPiece = board_.pieceAt(undo.capturedSquare);

                assert(undo.capturedPiece != NO_PIECE);
                assert(colorOf(undo.capturedPiece) != color);
                assert(typeOf(undo.capturedPiece) != KING);

                board_.removePiece(undo.capturedSquare);
            }

            if (move.isPromotion()) {
                assert(typeOf(movingPiece) == PAWN);

                board_.removePiece(from);
                board_.putPiece(
                    makePiece(color, move.promotionType()),
                    to
                );
            } else {
                board_.movePiece(from, to);
            }

            if (flag == KING_CASTLE) {
                board_.movePiece(
                    color == WHITE ? H1 : H8,
                    color == WHITE ? F1 : F8
                );
            } else if (flag == QUEEN_CASTLE) {
                board_.movePiece(
                    color == WHITE ? A1 : A8,
                    color == WHITE ? D1 : D8
                );
            }

            clearEnPassantSquare();

            if (move.isDoublePawnPush()) {
                setEnPassantSquare(
                    static_cast<Square>(color == WHITE ? from + 8 : from - 8)
                );
            }

            if (typeOf(movingPiece) == PAWN || move.isCapture()) {
                setHalfmoveClock(0);
            } else {
                setHalfmoveClock(halfmoveClock() + 1);
            }

            if (color == BLACK) {
                setFullmoveNumber(fullmoveNumber() + 1);
            }

            setSideToMove(oppositeColor(color));
        }

        constexpr void unmakeMove(
            Move move,
            const UndoState& undo
        ) noexcept {
            assert(!move.isNull());

            const Square from = move.from();
            const Square to = move.to();
            const Color color = oppositeColor(sideToMove());
            const MoveFlag flag = move.flag();

            if (move.isPromotion()) {
                board_.removePiece(to);
                board_.putPiece(makePiece(color, PAWN), from);
            } else {
                board_.movePiece(to, from);
            }

            if (flag == KING_CASTLE) {
                board_.movePiece(
                    color == WHITE ? F1 : F8,
                    color == WHITE ? H1 : H8
                );
            } else if (flag == QUEEN_CASTLE) {
                board_.movePiece(
                    color == WHITE ? D1 : D8,
                    color == WHITE ? A1 : A8
                );
            }

            if (undo.capturedPiece != NO_PIECE) {
                board_.putPiece(
                    undo.capturedPiece,
                    undo.capturedSquare
                );
            }

            setCastlingRights(undo.castlingRights);

            if (undo.enPassantSquare == NO_SQUARE) {
                clearEnPassantSquare();
            } else {
                setEnPassantSquare(undo.enPassantSquare);
            }

            setHalfmoveClock(undo.halfmoveClock);
            setFullmoveNumber(undo.fullmoveNumber);
            setSideToMove(color);
        }

    };
}
