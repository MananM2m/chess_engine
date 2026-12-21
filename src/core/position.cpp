#include "engine/core/position.hpp"
#include <sstream>
#include <string>
#include <charconv>
#include <system_error>

namespace {

    bool parseNonNegativeInteger(
        std::string token,
        int& result
    ){
        if(token.find('-') != std::string::npos){
            return false;
        }
        if(token.find('.') != std::string::npos){
            return false;
        }
        auto r = std::from_chars(
            token.data(),
            token.data() + token.size(),
            result
        );

        return(r.ec == std::errc{} && r.ptr == token.data() + token.size());
    }

}

namespace chess {

    bool Position::setFEN(std::string_view fen){
        
        Position temporary{};

        std::istringstream stream{static_cast<std::string>(fen)};
        std::array<std::string, 6> fields;

        for (int i = 0; i < 6; i++){
            if(stream >> fields[i]){
                continue;
            }
            else{
                return false;
            }
        }
        std::string e;
        if(stream >> e){
            return false;
        }
        
        if(fields[0].back() == '/'){return false;}
        std::istringstream positions{fields[0]};
        std::array<std::string, 8> ranks;

        for (int i = 0; i < 8; i++){
            if(std::getline(positions,ranks[i],'/')){
                continue;
            }
            else{
                return false;
            }
        }
        if(positions >> e){
            return false;
        }
        

        int rank = 7;
        int file = 0;
        int empty;
        Piece piece;

        bool n = false;

        for (std::string r : ranks){
            for (char p : r){ 
                if(file > 7){return false;}
                piece = charToPiece(p);
                if(piece == NO_PIECE){
                    empty = p - '0';
                    if(empty > 0 && empty < 9){
                        if(n){return false;}
                        n = true;
                        file += empty;
                    }
                    else{return false;}
                }
                else{
                    n = false;
                    temporary.board_.putPiece(piece,makeSquare(rank,file));
                    file++;
                }
            }
            if(file != 8){
                return false;
            }
            file = 0;
            rank--;
            n=false;
        }

        if(fields[1] == "w"){temporary.setSideToMove(WHITE);}
        else if(fields[1] == "b"){temporary.setSideToMove(BLACK);}
        else{return false;}

        temporary.setCastlingRights(NO_CASTLING);
        std::string crights = fields[2];
        

        if(fields[2] != "-"){
            if(crights.find('K') != std::string::npos){
                temporary.addCastlingRights(WHITE_KINGSIDE_CASTLING);
                crights.erase(crights.find('K'), 1);
            }
            if(crights.find('Q') != std::string::npos){
                temporary.addCastlingRights(WHITE_QUEENSIDE_CASTLING);
                crights.erase(crights.find('Q'), 1);
            }
            if(crights.find('k') != std::string::npos){
                temporary.addCastlingRights(BLACK_KINGSIDE_CASTLING);
                crights.erase(crights.find('k'), 1);
            }
            if(crights.find('q') != std::string::npos){
                temporary.addCastlingRights(BLACK_QUEENSIDE_CASTLING);
                crights.erase(crights.find('q'), 1);
            }

            if(!crights.empty()){return false;}
        }

        if(fields[3] != "-"){
            Square enP = stringToSquare(fields[3]);
            if(isValidSquare(enP)){
                if(isValidEnPassantSquare(enP)){
                    temporary.setEnPassantSquare(enP);
                }
                else{
                    return false;
                }
            }
            else{return false;}
        }

        int clock;
        if(parseNonNegativeInteger(fields[4],clock)){
            temporary.setHalfmoveClock(clock);
        }
        else{
            return false;
        }
        if(parseNonNegativeInteger(fields[5],clock)){
            if(clock > 0){
                temporary.setFullmoveNumber(clock);
            }
            else{
                return false;
            }
            
        }
        else{
            return false;
        }
        
        *this = temporary;
        return true;
    }

    std::string Position::toFEN() const{
        std::string ret = "";
        int cnt = 0;
        Piece piece;

        for(int r = NUM_RANKS - 1; r > -1; r--){
            for(int f = 0; f < NUM_FILES; f++){
                piece = board_.pieceAt(makeSquare(r,f));
                if(piece == NO_PIECE){
                    cnt++;
                }
                else{
                    if(cnt != 0){ret += std::to_string(cnt);cnt=0;}
                    ret += pieceToChar(piece);
                }
            }
            if(cnt != 0){ret += std::to_string(cnt);}
            cnt = 0;
            ret += "/";
        }
        ret.pop_back();
        ret += " ";
        sideToMove() == 0 ? ret += "w": ret += "b";
        if(hasCastlingRights(ALL_CASTLING)){ret += " KQkq";}
        else if(castlingRights()==NO_CASTLING){ret += " -";}
        else{
            ret += " ";
            if(hasCastlingRights(WHITE_KINGSIDE_CASTLING)){ret += "K";}
            if(hasCastlingRights(WHITE_QUEENSIDE_CASTLING)){ret += "Q";}
            if(hasCastlingRights(BLACK_KINGSIDE_CASTLING)){ret += "k";}
            if(hasCastlingRights(BLACK_QUEENSIDE_CASTLING)){ret += "q";}
        }
        ret += " ";
        ret += squareToString(enPassantSquare());
        ret += " ";
        ret += std::to_string(halfmoveClock());
        ret += " ";
        ret += std::to_string(fullmoveNumber());
        return ret;
    }
}


