#include "MoveGenerator.h"
#include "Move.h"
#include <intrin.h>
#include "Board.h"
#include <bits/stdc++.h>

MoveGenerator::MoveGenerator(Board& b) : board(b){
}

bool MoveGenerator::isSquareAttacked(const Board& board, int square, PieceColor oppositeColor) {
    if (oppositeColor == white) {
        if (BlackPawnAttacks[square] & board.whitePawns)   return true;
        if (knightAttacks[square]    & board.whiteKnights) return true;
        if (kingAttacks[square]      & board.whiteKing)    return true;

        uint64_t occ = board.whitePieces | board.blackPieces;

        if (getBishopAttacks(square, occ) & (board.whiteBishops | board.whiteQueens)) return true;

        if (getRookAttacks(square, occ)   & (board.whiteRooks   | board.whiteQueens)) return true;
    } else {
        if (WhitePawnAttacks[square] & board.blackPawns)   return true;
        if (knightAttacks[square]    & board.blackKnights) return true;
        if (kingAttacks[square]      & board.blackKing)    return true;

        uint64_t occ = board.whitePieces | board.blackPieces;

        if (getBishopAttacks(square, occ) & (board.blackBishops | board.blackQueens)) return true;
        if (getRookAttacks(square, occ)   & (board.blackRooks   | board.blackQueens)) return true;
    }

    return false;
}

void MoveGenerator::generatePseudoLegalMoves(Board& board, Move* moves, int& moveCount){
    generateKingMoves<false>(board, moves,moveCount);
    generateKnightMoves<false>(board, moves,moveCount);
    generateRookMoves<false>(board, moves,moveCount);
    generateBishopMoves<false>(board, moves,moveCount);
    generateQueenMoves<false>(board, moves,moveCount);
    generatePawnMoves<false>(board, moves,moveCount);
}

void MoveGenerator::generateLegalMoves(Board& board, Move* moves, int& moveCount){
    generateKingMoves<true>(board, moves,moveCount);
    generateKnightMoves<true>(board, moves,moveCount);
    generateRookMoves<true>(board, moves,moveCount);
    generateBishopMoves<true>(board, moves,moveCount);
    generateQueenMoves<true>(board, moves,moveCount);
    generatePawnMoves<true>(board, moves,moveCount);
}



bool MoveGenerator::isLegal(Board& board, Move& move) {
    board.makeMove(move);
    bool ans = !isSquareAttacked(board, board.getKingPosition(board.whiteToMove ? black : white),board.whiteToMove ? white : black);
    board.unmakeMove(move);
    return ans;
}

//REMEMBER CASTLING
template <bool CheckLegal>
void MoveGenerator::generateKingMoves(Board& board, Move* moves, int& moveCount) {
    PieceColor color = board.whiteToMove == true ? white : black;
    uint64_t kingBoard = color == white ? board.whiteKing : board.blackKing;
    
    while (kingBoard){
        int targetSquare = __builtin_ctzll(kingBoard);
        kingBoard &= kingBoard -1 ;
       //Generate castling moves
        if(board.whiteToMove){
            if((board.castlingRights & (1ULL << 1)) != 0 &&
                (WHITE_OOO_EMPTY_MASK & board.allPieces) == 0 &&
                !isSquareAttacked(board, 4, black) &&
                !isSquareAttacked(board, 3, black)){
                MoveGenerator::tryToAddMove<CheckLegal>(board, moves, Move(King,white,4,2), moveCount);
            }
            if((board.castlingRights & (1ULL << 0)) != 0 &&
                (WHITE_OO_EMPTY_MASK & board.allPieces) == 0 &&
                !isSquareAttacked(board, 4, black) &&
                !isSquareAttacked(board, 5, black)){
                MoveGenerator::tryToAddMove<CheckLegal>(board, moves, Move(King,white,4,6), moveCount);
            }
        }else{
            if((board.castlingRights & (1ULL << 3)) != 0 &&
                (BLACK_OOO_EMPTY_MASK & board.allPieces) == 0 &&
                !isSquareAttacked(board, 60, white) &&
                !isSquareAttacked(board, 59, white)){
                MoveGenerator::tryToAddMove<CheckLegal>(board, moves, Move(King,black,60,58), moveCount);
            }
            if((board.castlingRights & (1ULL << 2)) != 0 &&
                (BLACK_OO_EMPTY_MASK & board.allPieces) == 0 &&
                !isSquareAttacked(board, 60, white) &&
                !isSquareAttacked(board, 61, white)){
                MoveGenerator::tryToAddMove<CheckLegal>(board, moves, Move(King,black,60,62), moveCount);
            }
        }


        uint64_t currentKingAttacks = kingAttacks[targetSquare];
        //Mask for current pieces
        currentKingAttacks &= ~(color == PieceColor::white ? board.whitePieces : board.blackPieces);
        while (currentKingAttacks){
            int targetAttack = __builtin_ctzll(currentKingAttacks);
            currentKingAttacks &= currentKingAttacks -1;
            PieceType pieceEatenType = board.getPieceTypeAtBit(targetAttack).first;

            Move moveToAdd = Move(King,color, targetSquare,targetAttack,None,pieceEatenType,false);
            MoveGenerator::tryToAddMove<CheckLegal>(board, moves, moveToAdd, moveCount);
        }
    }
}

template <bool CheckLegal>
void MoveGenerator::generateKnightMoves(Board& board, Move* moves, int& moveCount) {
    PieceColor color = board.whiteToMove == true ? white : black;
    uint64_t enemyPieces = color == white ? board.blackPieces : board.whitePieces;
    uint64_t knightsBoard = color == white ? board.whiteKnights : board.blackKnights;
    
    while (knightsBoard){
        int targetSquare = __builtin_ctzll(knightsBoard);
        knightsBoard &= knightsBoard -1 ;

        uint64_t currentKnightAttack = knightAttacks[targetSquare];
        //Mask for current pieces
        currentKnightAttack &= ~(color == PieceColor::white ? board.whitePieces : board.blackPieces);
        while (currentKnightAttack){
            int targetAttack = __builtin_ctzll(currentKnightAttack);
            currentKnightAttack &= currentKnightAttack -1;
            PieceType pieceEatenType = None;
            if (((1ULL << targetAttack) & enemyPieces) != 0) {
                pieceEatenType = board.getPieceTypeAtBit(targetAttack).first;
            }

            Move moveToAdd = Move(Knight,color, targetSquare,targetAttack,None,pieceEatenType,false);
            MoveGenerator::tryToAddMove<CheckLegal>(board, moves, moveToAdd,moveCount);
        }


    }
}

template <bool CheckLegal>
void MoveGenerator::generateRookMoves(Board& board, Move* moves, int& moveCount) {
    PieceColor color = board.whiteToMove == true ? white : black;
    uint64_t enemyPieces = color == white ? board.blackPieces : board.whitePieces;
    uint64_t rookBoard = color == white ? board.whiteRooks : board.blackRooks;
    while (rookBoard){
        
        int targetSquare = __builtin_ctzll(rookBoard);
        rookBoard &= rookBoard -1 ;
        uint64_t currentRookAttacks = getRookAttacks(targetSquare,board.allPieces);
        currentRookAttacks &= ~(color == PieceColor::white ? board.whitePieces : board.blackPieces);
        while (currentRookAttacks){
            int targetAttack = __builtin_ctzll(currentRookAttacks);
            currentRookAttacks &= currentRookAttacks -1;
            PieceType pieceEatenType = None;
            if (((1ULL << targetAttack) & enemyPieces) != 0) {
                pieceEatenType = board.getPieceTypeAtBit(targetAttack).first;
            }

            Move moveToAdd = Move(Rook,color, targetSquare,targetAttack,None,pieceEatenType,false);

            MoveGenerator::tryToAddMove<CheckLegal>(board, moves, moveToAdd, moveCount);
        }
    }
}

template <bool CheckLegal>
void MoveGenerator::generateBishopMoves(Board& board, Move* moves, int& moveCount) {
    PieceColor color = board.whiteToMove == true ? white : black;
    uint64_t enemyPieces = color == white ? board.blackPieces : board.whitePieces;
    uint64_t bishopBoard = color == white ? board.whiteBishops : board.blackBishops;
    while (bishopBoard){
        
        int targetSquare = __builtin_ctzll(bishopBoard);
        bishopBoard &= bishopBoard -1 ;
        uint64_t currentBishopAttacks = getBishopAttacks(targetSquare,board.allPieces);
        currentBishopAttacks &= ~(color == PieceColor::white ? board.whitePieces : board.blackPieces);
        while (currentBishopAttacks){
            int targetAttack = __builtin_ctzll(currentBishopAttacks);
            currentBishopAttacks &= currentBishopAttacks -1;
            PieceType pieceEatenType = None;
            if (((1ULL << targetAttack) & enemyPieces) != 0) {
                pieceEatenType = board.getPieceTypeAtBit(targetAttack).first;
            }

            Move moveToAdd = Move(Bishop,color, targetSquare,targetAttack,None,pieceEatenType,false);

            MoveGenerator::tryToAddMove<CheckLegal>(board, moves, moveToAdd, moveCount);
        }
    }
}

template <bool CheckLegal>
void MoveGenerator::generateQueenMoves(Board& board, Move* moves, int& moveCount) {
    PieceColor color = board.whiteToMove == true ? white : black;
    uint64_t enemyPieces = color == white ? board.blackPieces : board.whitePieces;
    uint64_t queenBoard = color == white ? board.whiteQueens : board.blackQueens;
    while (queenBoard){
        
        int targetSquare = __builtin_ctzll(queenBoard);
        queenBoard &= queenBoard -1 ;
        uint64_t currentQueenAttacks = getBishopAttacks(targetSquare,board.allPieces)
                                        | getRookAttacks(targetSquare,board.allPieces);
        
        currentQueenAttacks &= ~(color == PieceColor::white ? board.whitePieces : board.blackPieces);
        while (currentQueenAttacks){
            int targetAttack = __builtin_ctzll(currentQueenAttacks);
            currentQueenAttacks &= currentQueenAttacks -1;
            PieceType pieceEatenType = None;
            if (((1ULL << targetAttack) & enemyPieces) != 0) {
                pieceEatenType = board.getPieceTypeAtBit(targetAttack).first;
            }

            Move moveToAdd = Move(Queen,color, targetSquare,targetAttack,None,pieceEatenType,false);

            MoveGenerator::tryToAddMove<CheckLegal>(board, moves, moveToAdd, moveCount);
        }
    }
}


template <bool CheckLegal>
void MoveGenerator::generatePawnMoves(Board& board, Move* moves, int& moveCount) {
    constexpr uint64_t RANK_3     = 0x0000000000FF0000ULL;
    constexpr uint64_t RANK_6     = 0x0000FF0000000000ULL;
    constexpr uint64_t RANK_8     = 0xFF00000000000000ULL;
    constexpr uint64_t RANK_1     = 0x00000000000000FFULL;
    constexpr uint64_t NOT_FILE_A = 0xfefefefefefefefeULL;
    constexpr uint64_t NOT_FILE_H = 0x7f7f7f7f7f7f7f7fULL;

    uint64_t empty = ~(board.whitePieces | board.blackPieces);

    if (board.whiteToMove) {
        uint64_t pawns   = board.whitePawns;
        uint64_t enemies = board.blackPieces;

        // 1. Single & Double Pushes
        uint64_t singlePush = (pawns << 8) & empty;
        uint64_t doublePush = ((singlePush & RANK_3) << 8) & empty;

        uint64_t quietPush = singlePush & ~RANK_8;
        while (quietPush) {
            int to = __builtin_ctzll(quietPush);
            quietPush &= quietPush - 1;
            tryToAddMove<CheckLegal>(board, moves, Move(Pawn, white, to - 8, to, None, None, false), moveCount);
        }

        while (doublePush) {
            int to = __builtin_ctzll(doublePush);
            doublePush &= doublePush - 1;
            tryToAddMove<CheckLegal>(board, moves, Move(Pawn, white, to - 16, to, None, None, false), moveCount);
        }

        // 2. Push Promotions
        uint64_t promoPush = singlePush & RANK_8;
        while (promoPush) {
            int to = __builtin_ctzll(promoPush);
            promoPush &= promoPush - 1;
            for (int p = 1; p < 5; p++) {
                tryToAddMove<CheckLegal>(board, moves, Move(Pawn, white, to - 8, to, static_cast<PieceType>(p), None, false), moveCount);
            }
        }

        // 3. Captures (Left = +7, Right = +9)
        uint64_t capLeft  = ((pawns & NOT_FILE_A) << 7) & enemies;
        uint64_t capRight = ((pawns & NOT_FILE_H) << 9) & enemies;

        uint64_t quietCapLeft = capLeft & ~RANK_8;
        while (quietCapLeft) {
            int to = __builtin_ctzll(quietCapLeft);
            quietCapLeft &= quietCapLeft - 1;
            PieceType captured = board.getPieceTypeAtBit(to).first;
            tryToAddMove<CheckLegal>(board, moves, Move(Pawn, white, to - 7, to, None, captured, false), moveCount);
        }

        uint64_t promoCapLeft = capLeft & RANK_8;
        while (promoCapLeft) {
            int to = __builtin_ctzll(promoCapLeft);
            promoCapLeft &= promoCapLeft - 1;
            PieceType captured = board.getPieceTypeAtBit(to).first;
            for (int p = 1; p < 5; p++) {
                tryToAddMove<CheckLegal>(board, moves, Move(Pawn, white, to - 7, to, static_cast<PieceType>(p), captured, false), moveCount);
            }
        }

        uint64_t quietCapRight = capRight & ~RANK_8;
        while (quietCapRight) {
            int to = __builtin_ctzll(quietCapRight);
            quietCapRight &= quietCapRight - 1;
            PieceType captured = board.getPieceTypeAtBit(to).first;
            tryToAddMove<CheckLegal>(board, moves, Move(Pawn, white, to - 9, to, None, captured, false), moveCount);
        }

        uint64_t promoCapRight = capRight & RANK_8;
        while (promoCapRight) {
            int to = __builtin_ctzll(promoCapRight);
            promoCapRight &= promoCapRight - 1;
            PieceType captured = board.getPieceTypeAtBit(to).first;
            for (int p = 1; p < 5; p++) {
                tryToAddMove<CheckLegal>(board, moves, Move(Pawn, white, to - 9, to, static_cast<PieceType>(p), captured, false), moveCount);
            }
        }

        // 4. En Passant
        if (board.enPassantSquare != -1) {
            uint64_t epAttackers = pawns & BlackPawnAttacks[board.enPassantSquare];
            while (epAttackers) {
                int from = __builtin_ctzll(epAttackers);
                epAttackers &= epAttackers - 1;
                tryToAddMove<CheckLegal>(board, moves, Move(Pawn, white, from, board.enPassantSquare, None, Pawn, true), moveCount);
            }
        }
    } else {
        uint64_t pawns   = board.blackPawns;
        uint64_t enemies = board.whitePieces;

        // 1. Single & Double Pushes (Black pushes down: >> 8)
        uint64_t singlePush = (pawns >> 8) & empty;
        uint64_t doublePush = ((singlePush & RANK_6) >> 8) & empty;

        uint64_t quietPush = singlePush & ~RANK_1;
        while (quietPush) {
            int to = __builtin_ctzll(quietPush);
            quietPush &= quietPush - 1;
            tryToAddMove<CheckLegal>(board, moves, Move(Pawn, black, to + 8, to, None, None, false), moveCount);
        }

        while (doublePush) {
            int to = __builtin_ctzll(doublePush);
            doublePush &= doublePush - 1;
            tryToAddMove<CheckLegal>(board, moves, Move(Pawn, black, to + 16, to, None, None, false), moveCount);
        }

        // 2. Push Promotions (Rank 1)
        uint64_t promoPush = singlePush & RANK_1;
        while (promoPush) {
            int to = __builtin_ctzll(promoPush);
            promoPush &= promoPush - 1;
            for (int p = 1; p < 5; p++) {
                tryToAddMove<CheckLegal>(board, moves, Move(Pawn, black, to + 8, to, static_cast<PieceType>(p), None, false), moveCount);
            }
        }

        // 3. Captures (Toward File H = >> 7, Toward File A = >> 9)
        uint64_t capRight = ((pawns & NOT_FILE_H) >> 7) & enemies; // +1 file, -1 rank
        uint64_t capLeft  = ((pawns & NOT_FILE_A) >> 9) & enemies; // -1 file, -1 rank

        uint64_t quietCapRight = capRight & ~RANK_1;
        while (quietCapRight) {
            int to = __builtin_ctzll(quietCapRight);
            quietCapRight &= quietCapRight - 1;
            PieceType captured = board.getPieceTypeAtBit(to).first;
            tryToAddMove<CheckLegal>(board, moves, Move(Pawn, black, to + 7, to, None, captured, false), moveCount);
        }

        uint64_t promoCapRight = capRight & RANK_1;
        while (promoCapRight) {
            int to = __builtin_ctzll(promoCapRight);
            promoCapRight &= promoCapRight - 1;
            PieceType captured = board.getPieceTypeAtBit(to).first;
            for (int p = 1; p < 5; p++) {
                tryToAddMove<CheckLegal>(board, moves, Move(Pawn, black, to + 7, to, static_cast<PieceType>(p), captured, false), moveCount);
            }
        }

        uint64_t quietCapLeft = capLeft & ~RANK_1;
        while (quietCapLeft) {
            int to = __builtin_ctzll(quietCapLeft);
            quietCapLeft &= quietCapLeft - 1;
            PieceType captured = board.getPieceTypeAtBit(to).first;
            tryToAddMove<CheckLegal>(board, moves, Move(Pawn, black, to + 9, to, None, captured, false), moveCount);
        }

        uint64_t promoCapLeft = capLeft & RANK_1;
        while (promoCapLeft) {
            int to = __builtin_ctzll(promoCapLeft);
            promoCapLeft &= promoCapLeft - 1;
            PieceType captured = board.getPieceTypeAtBit(to).first;
            for (int p = 1; p < 5; p++) {
                tryToAddMove<CheckLegal>(board, moves, Move(Pawn, black, to + 9, to, static_cast<PieceType>(p), captured, false), moveCount);
            }
        }

        // 4. En Passant
        if (board.enPassantSquare != -1) {
            uint64_t epAttackers = pawns & WhitePawnAttacks[board.enPassantSquare];
            while (epAttackers) {
                int from = __builtin_ctzll(epAttackers);
                epAttackers &= epAttackers - 1;
                tryToAddMove<CheckLegal>(board, moves, Move(Pawn, black, from, board.enPassantSquare, None, Pawn, true), moveCount);
            }
        }
    }
}


uint64_t MoveGenerator::knightAttacks[64] = {0};
uint64_t MoveGenerator::kingAttacks[64] = {0};

uint64_t MoveGenerator::RookAttackTable[64][4096] = {0};
uint64_t MoveGenerator::BishopAttackTable[64][512] = {0};


int MoveGenerator::RookRelevantBits[64]=
{
	52, 53, 53, 53, 53, 53, 53, 52,
	53, 54, 54, 54, 54, 54, 54, 53,
	53, 54, 54, 54, 54, 54, 54, 53,
	53, 54, 54, 54, 54, 54, 54, 53,
	53, 54, 54, 54, 54, 54, 54, 53,
	53, 54, 54, 54, 54, 54, 54, 53,
	53, 54, 54, 54, 54, 54, 54, 53,
	53, 54, 54, 53, 53, 53, 53, 53
};

uint64_t MoveGenerator::RookMagics[64]=
{
	0x0080001020400080, 0x0040001000200040, 0x0080081000200080, 0x0080040800100080,
	0x0080020400080080, 0x0080010200040080, 0x0080008001000200, 0x0080002040800100,
	0x0000800020400080, 0x0000400020005000, 0x0000801000200080, 0x0000800800100080,
	0x0000800400080080, 0x0000800200040080, 0x0000800100020080, 0x0000800040800100,
	0x0000208000400080, 0x0000404000201000, 0x0000808010002000, 0x0000808008001000,
	0x0000808004000800, 0x0000808002000400, 0x0000010100020004, 0x0000020000408104,
	0x0000208080004000, 0x0000200040005000, 0x0000100080200080, 0x0000080080100080,
	0x0000040080080080, 0x0000020080040080, 0x0000010080800200, 0x0000800080004100,
	0x0000204000800080, 0x0000200040401000, 0x0000100080802000, 0x0000080080801000,
	0x0000040080800800, 0x0000020080800400, 0x0000020001010004, 0x0000800040800100,
	0x0000204000808000, 0x0000200040008080, 0x0000100020008080, 0x0000080010008080,
	0x0000040008008080, 0x0000020004008080, 0x0000010002008080, 0x0000004081020004,
	0x0000204000800080, 0x0000200040008080, 0x0000100020008080, 0x0000080010008080,
	0x0000040008008080, 0x0000020004008080, 0x0000800100020080, 0x0000800041000080,
	0x00FFFCDDFCED714A, 0x007FFCDDFCED714A, 0x003FFFCDFFD88096, 0x0000040810002101,
	0x0001000204080011, 0x0001000204000801, 0x0001000082000401, 0x0001FFFAABFAD1A2
};
uint64_t MoveGenerator::RookMasks[64]=
{	
	0x000101010101017E, 0x000202020202027C, 0x000404040404047A, 0x0008080808080876,
	0x001010101010106E, 0x002020202020205E, 0x004040404040403E, 0x008080808080807E,
	0x0001010101017E00, 0x0002020202027C00, 0x0004040404047A00, 0x0008080808087600,
	0x0010101010106E00, 0x0020202020205E00, 0x0040404040403E00, 0x0080808080807E00,
	0x00010101017E0100, 0x00020202027C0200, 0x00040404047A0400, 0x0008080808760800,
	0x00101010106E1000, 0x00202020205E2000, 0x00404040403E4000, 0x00808080807E8000,
	0x000101017E010100, 0x000202027C020200, 0x000404047A040400, 0x0008080876080800,
	0x001010106E101000, 0x002020205E202000, 0x004040403E404000, 0x008080807E808000,
	0x0001017E01010100, 0x0002027C02020200, 0x0004047A04040400, 0x0008087608080800,
	0x0010106E10101000, 0x0020205E20202000, 0x0040403E40404000, 0x0080807E80808000,
	0x00017E0101010100, 0x00027C0202020200, 0x00047A0404040400, 0x0008760808080800,
	0x00106E1010101000, 0x00205E2020202000, 0x00403E4040404000, 0x00807E8080808000,
	0x007E010101010100, 0x007C020202020200, 0x007A040404040400, 0x0076080808080800,
	0x006E101010101000, 0x005E202020202000, 0x003E404040404000, 0x007E808080808000,
	0x7E01010101010100, 0x7C02020202020200, 0x7A04040404040400, 0x7608080808080800,
	0x6E10101010101000, 0x5E20202020202000, 0x3E40404040404000, 0x7E80808080808000
};

//my original tables for bishops
int MoveGenerator::BishopRelevantBits[64]=
{
	58, 59, 59, 59, 59, 59, 59, 58,
	59, 59, 59, 59, 59, 59, 59, 59,
	59, 59, 57, 57, 57, 57, 59, 59,
	59, 59, 57, 55, 55, 57, 59, 59,
	59, 59, 57, 55, 55, 57, 59, 59,
	59, 59, 57, 57, 57, 57, 59, 59,
	59, 59, 59, 59, 59, 59, 59, 59,
	58, 59, 59, 59, 59, 59, 59, 58
};

uint64_t MoveGenerator::BishopMagics[64]=
{
	0x0002020202020200, 0x0002020202020000, 0x0004010202000000, 0x0004040080000000,
	0x0001104000000000, 0x0000821040000000, 0x0000410410400000, 0x0000104104104000,
	0x0000040404040400, 0x0000020202020200, 0x0000040102020000, 0x0000040400800000,
	0x0000011040000000, 0x0000008210400000, 0x0000004104104000, 0x0000002082082000,
	0x0004000808080800, 0x0002000404040400, 0x0001000202020200, 0x0000800802004000,
	0x0000800400A00000, 0x0000200100884000, 0x0000400082082000, 0x0000200041041000,
	0x0002080010101000, 0x0001040008080800, 0x0000208004010400, 0x0000404004010200,
	0x0000840000802000, 0x0000404002011000, 0x0000808001041000, 0x0000404000820800,
	0x0001041000202000, 0x0000820800101000, 0x0000104400080800, 0x0000020080080080,
	0x0000404040040100, 0x0000808100020100, 0x0001010100020800, 0x0000808080010400,
	0x0000820820004000, 0x0000410410002000, 0x0000082088001000, 0x0000002011000800,
	0x0000080100400400, 0x0001010101000200, 0x0002020202000400, 0x0001010101000200,
	0x0000410410400000, 0x0000208208200000, 0x0000002084100000, 0x0000000020880000,
	0x0000001002020000, 0x0000040408020000, 0x0004040404040000, 0x0002020202020000,
	0x0000104104104000, 0x0000002082082000, 0x0000000020841000, 0x0000000000208800,
	0x0000000010020200, 0x0000000404080200, 0x0000040404040400, 0x0002020202020200
};


uint64_t MoveGenerator::BishopMasks[64]=
{
	0x0040201008040200, 0x0000402010080400, 0x0000004020100A00, 0x0000000040221400,
	0x0000000002442800, 0x0000000204085000, 0x0000020408102000, 0x0002040810204000,
	0x0020100804020000, 0x0040201008040000, 0x00004020100A0000, 0x0000004022140000,
	0x0000000244280000, 0x0000020408500000, 0x0002040810200000, 0x0004081020400000,
	0x0010080402000200, 0x0020100804000400, 0x004020100A000A00, 0x0000402214001400,
	0x0000024428002800, 0x0002040850005000, 0x0004081020002000, 0x0008102040004000,
	0x0008040200020400, 0x0010080400040800, 0x0020100A000A1000, 0x0040221400142200,
	0x0002442800284400, 0x0004085000500800, 0x0008102000201000, 0x0010204000402000,
	0x0004020002040800, 0x0008040004081000, 0x00100A000A102000, 0x0022140014224000,
	0x0044280028440200, 0x0008500050080400, 0x0010200020100800, 0x0020400040201000,
	0x0002000204081000, 0x0004000408102000, 0x000A000A10204000, 0x0014001422400000,
	0x0028002844020000, 0x0050005008040200, 0x0020002010080400, 0x0040004020100800,
	0x0000020408102000, 0x0000040810204000, 0x00000A1020400000, 0x0000142240000000,
	0x0000284402000000, 0x0000500804020000, 0x0000201008040200, 0x0000402010080400,
	0x0002040810204000, 0x0004081020400000, 0x000A102040000000, 0x0014224000000000,
	0x0028440200000000, 0x0050080402000000, 0x0020100804020000, 0x0040201008040200
};



void MoveGenerator::initKnightAttacks(){
    for(int sq=0;sq<64;sq++){
        int r = sq/8, f = sq%8;
        uint64_t attacks = 0;
        // all 8 possible jumps
        int dr[8] = {2,1,-1,-2,-2,-1,1,2};
        int df[8] = {1,2,2,1,-1,-2,-2,-1};
        for(int i=0;i<8;i++){
            int nr=r+dr[i], nf=f+df[i];
            if(nr>=0 && nr<8 && nf>=0 && nf<8) attacks |= 1ULL<<(nr*8+nf);
        }
        knightAttacks[sq] = attacks;
    }
}

void MoveGenerator::initKingAttacks(){
    for(int sq=0;sq<64;sq++){
        int r = sq/8, f = sq%8;
        uint64_t attacks = 0;
        // all 8 possible jumps
        int dr[8] = { 1,  1,  0, -1, -1, -1,  0,  1 };
        int df[8] = { 0,  1,  1,  1,  0, -1, -1, -1 };

        for(int i=0;i<8;i++){
            int nr=r+dr[i], nf=f+df[i];
            if(nr>=0 && nr<8 && nf>=0 && nf<8) attacks |= 1ULL<<(nr*8+nf);
        }
        kingAttacks[sq] = attacks;
    }
}

void MoveGenerator::initSlidingAttacks(){

    for(int sq=0; sq<64; sq++) {
        
        // Masks
        RookMasks[sq] = generateRookMask(sq);
        BishopMasks[sq] = generateBishopMask(sq);
        

        // Rook occupancy
        auto rookOccs = generateOccupancies(RookMasks[sq]);
        for(auto occ : rookOccs) {
            int index = (int)(((occ & RookMasks[sq]) * RookMagics[sq]) >> (RookRelevantBits[sq]));
            if (index >= 4096){std::cerr << index << std::endl;}
            RookAttackTable[sq][index] = rookAttacksOnTheFly(sq, occ);
        }
        
        // Bishop occupancy
        auto bishopOccs = generateOccupancies(BishopMasks[sq]);
        for(auto occ : bishopOccs) {
            int index = (int)(((occ & BishopMasks[sq]) * BishopMagics[sq]) >> (BishopRelevantBits[sq]));
            BishopAttackTable[sq][index] = bishopAttacksOnTheFly(sq, occ);
        }
    }
}

uint64_t MoveGenerator::WhitePawnPush[64] = {};    // single-square push
uint64_t MoveGenerator::WhitePawnDouble[64] = {};  // double push (only from rank 2)
uint64_t MoveGenerator::WhitePawnAttacks[64] = {};

uint64_t MoveGenerator::BlackPawnPush[64] = {};    // single-square push
uint64_t MoveGenerator::BlackPawnDouble[64] = {};  // double push (only from rank 2)
uint64_t MoveGenerator::BlackPawnAttacks[64] = {};

void MoveGenerator::initPawnAttacks(){
    for (int row = 0; row < 8; row++){
        for (int col = 0; col < 8; col++){
            int bitIndex = (7 - row) * 8 + col;

            uint64_t whitePush = 0ULL;
            uint64_t whiteDouble = 0ULL;
            uint64_t whiteAttack = 0ULL;

            // Single push (one rank up)
            if (row > 0) {
                whitePush |= 1ULL << (bitIndex + 8);
            }

            // Double push from rank 2 (row = 6)
            if (row == 6) {
                whiteDouble |= 1ULL << (bitIndex + 16);
            }

            // Diagonal captures
            if (row > 0 && col > 0) {
                whiteAttack |= 1ULL << (bitIndex + 7);  // left capture
            }
            if (row > 0 && col < 7) {
                whiteAttack |= 1ULL << (bitIndex + 9);  // right capture
            }

            uint64_t blackPush = 0ULL;
            uint64_t blackDouble = 0ULL;
            uint64_t blackAttack = 0ULL;

            // Single push (one rank up)
            if (row < 7) {
                blackPush |= 1ULL << (bitIndex - 8);
            }

            // Double push from rank 2 (row = 6)
            if (row == 1) {
                blackDouble |= 1ULL << (bitIndex - 16);
            }

            // Diagonal captures
            if (row < 7  && col < 7) {
                blackAttack |= 1ULL << (bitIndex - 7);  // left capture
            }
            if (row < 7 && col > 0 ) {
                blackAttack |= 1ULL << (bitIndex - 9);  // right capture
            }

            WhitePawnPush[bitIndex] = whitePush;
            WhitePawnDouble[bitIndex] = whiteDouble;  // double push (only from rank 2)
            WhitePawnAttacks[bitIndex] = whiteAttack;

            BlackPawnPush[bitIndex] = blackPush;    // single-square push
            BlackPawnDouble[bitIndex] = blackDouble;  // double push (only from rank 2)
            BlackPawnAttacks[bitIndex] = blackAttack;
            
        }
    }

}

uint64_t MoveGenerator::generateRookMask(int square) {
    uint64_t attacks = 0ULL;
    int rank = square / 8, file = square % 8;

    // horizontal
    for (int f = file + 1; f <= 6; f++) attacks |= 1ULL << (rank*8 + f);
    for (int f = file - 1; f >= 1; f--) attacks |= 1ULL << (rank*8 + f);

    // vertical
    for (int r = rank + 1; r <= 6; r++) attacks |= 1ULL << (r*8 + file);
    for (int r = rank - 1; r >= 1; r--) attacks |= 1ULL << (r*8 + file);
    return attacks;
}

uint64_t MoveGenerator::generateBishopMask(int square) {
    uint64_t attacks = 0ULL;
    int rank = square / 8, file = square % 8;

    // NE
    for (int r=rank+1,f=file+1; r<=6 && f<=6; r++, f++) attacks |= 1ULL << (r*8+f);
    // NW
    for (int r=rank+1,f=file-1; r<=6 && f>=1; r++, f--) attacks |= 1ULL << (r*8+f);
    // SE
    for (int r=rank-1,f=file+1; r>=1 && f<=6; r--, f++) attacks |= 1ULL << (r*8+f);
    // SW
    for (int r=rank-1,f=file-1; r>=1 && f>=1; r--, f--) attacks |= 1ULL << (r*8+f);

    return attacks;
}

std::vector<uint64_t> MoveGenerator::generateOccupancies(uint64_t mask){
    std::vector<uint64_t> occupancies;
    int bits[12]; // maximum relevant squares
    int numBits = 0;

    for (int i=0; i<64; i++)
        if (mask & (1ULL<<i)) bits[numBits++] = i;

    int count = 1 << numBits; // 2^numBits
    for (int index=0; index<count; index++) {
        uint64_t occ = 0;
        for (int j=0; j<numBits; j++)
            if (index & (1<<j)) occ |= 1ULL << bits[j];
        occupancies.push_back(occ);
    }
    return occupancies;
}

uint64_t MoveGenerator::rookAttacksOnTheFly(int square, uint64_t blockers) {
    uint64_t attacks = 0ULL;
    int rank = square / 8, file = square % 8;

    // rays
    for (int r = rank+1; r < 8; r++) { int sq = r*8+file; attacks |= 1ULL<<sq; if (blockers & (1ULL<<sq)) break; }
    for (int r = rank-1; r >= 0; r--) { int sq = r*8+file; attacks |= 1ULL<<sq; if (blockers & (1ULL<<sq)) break; }
    for (int f = file+1; f < 8; f++) { int sq = rank*8+f; attacks |= 1ULL<<sq; if (blockers & (1ULL<<sq)) break; }
    for (int f = file-1; f >= 0; f--) { int sq = rank*8+f; attacks |= 1ULL<<sq; if (blockers & (1ULL<<sq)) break; }

    return attacks;
}

uint64_t MoveGenerator::bishopAttacksOnTheFly(int sq, uint64_t blockers) {
    uint64_t attacks=0ULL;
    int rank=sq/8, file=sq%8;

    for(int r=rank+1,f=file+1; r<8 && f<8; r++,f++){ attacks|=1ULL<<(r*8+f); if(blockers & (1ULL<<(r*8+f))) break; }
    for(int r=rank+1,f=file-1; r<8 && f>=0; r++,f--){ attacks|=1ULL<<(r*8+f); if(blockers & (1ULL<<(r*8+f))) break; }
    for(int r=rank-1,f=file+1; r>=0 && f<8; r--,f++){ attacks|=1ULL<<(r*8+f); if(blockers & (1ULL<<(r*8+f))) break; }
    for(int r=rank-1,f=file-1; r>=0 && f>=0; r--,f--){ attacks|=1ULL<<(r*8+f); if(blockers & (1ULL<<(r*8+f))) break; }

    return attacks;
}

//IMPORTANT
//-------------------------
//STILL HAVE TO MASK OUT OWN PIECES attacks & ~ownPieces
uint64_t MoveGenerator::getRookAttacks(int square, uint64_t occupancy) {
    uint64_t blockers = occupancy & RookMasks[square];
    uint64_t index = (blockers * RookMagics[square]) >> (RookRelevantBits[square]);

    return RookAttackTable[square][index];

}

uint64_t MoveGenerator::getBishopAttacks(int square, uint64_t occupancy) {
    uint64_t blockers = occupancy & BishopMasks[square];
    uint64_t index = (blockers * BishopMagics[square]) >> (BishopRelevantBits[square]);

    return BishopAttackTable[square][index];
}

uint64_t MoveGenerator::getQueenAttacks(int square, uint64_t occupancy) {
    return getBishopAttacks(square,occupancy) | getRookAttacks(square,occupancy);
}

uint64_t MoveGenerator::getPawnAttacks(Board& board, int square, uint64_t combinedSame, uint64_t combinedOpposite) {
    
    if (board.whiteToMove){
        uint64_t ans = 0ULL;
        if (board.enPassantSquare != -1 && (WhitePawnAttacks[square] & (1ULL << board.enPassantSquare))) {
            ans |= 1ULL << board.enPassantSquare;
        }
        
        return ans | ((WhitePawnPush[square] | WhitePawnDouble[square]) &  ~ (combinedSame | combinedOpposite) )|
                (WhitePawnAttacks[square] & (combinedOpposite));
    }
    else{
        uint64_t ans = 0ULL;
        if (board.enPassantSquare != -1 && (BlackPawnAttacks[square] & (1ULL << board.enPassantSquare))) {
            ans |= 1ULL << board.enPassantSquare;
        }
        
        return ans | ((BlackPawnPush[square] | BlackPawnDouble[square]) &  ~ (combinedSame | combinedOpposite) )|
                (BlackPawnAttacks[square] & (combinedOpposite));
    }
}

template <bool CheckLegal>
void MoveGenerator::tryToAddMove(Board& board, Move* moves, Move mv, int& moveCount){
    if constexpr (CheckLegal) {
        if (!isLegal(board, mv)) return;
    }
    moves[moveCount++] = mv;
}

uint64_t MoveGenerator::BetweenBB[64][64] = {};
uint64_t MoveGenerator::LineBB[64][64] = {};
void MoveGenerator::initBetweenAndLine() {
    for (int a = 0; a < 64; a++) {
        for (int b = 0; b < 64; b++) {
            if (a == b) continue;
            uint64_t bitA = 1ULL << a, bitB = 1ULL << b;

            if (bishopAttacksOnTheFly(a, 0) & bitB) {
                MoveGenerator::BetweenBB[a][b] = bishopAttacksOnTheFly(a, bitB) & bishopAttacksOnTheFly(b, bitA);
                MoveGenerator::LineBB[a][b]    = (bishopAttacksOnTheFly(a, 0) & bishopAttacksOnTheFly(b, 0)) | bitA | bitB;
            }
            else if (rookAttacksOnTheFly(a, 0) & bitB) {
                MoveGenerator::BetweenBB[a][b] = rookAttacksOnTheFly(a, bitB) & rookAttacksOnTheFly(b, bitA);
                MoveGenerator::LineBB[a][b]    = (rookAttacksOnTheFly(a, 0) & rookAttacksOnTheFly(b, 0)) | bitA | bitB;
            }
        }
    }
}
namespace {
    constexpr uint64_t NOT_FILE_A = 0xfefefefefefefefeULL;
    constexpr uint64_t NOT_FILE_H = 0x7f7f7f7f7f7f7f7fULL;
}

void MoveGenerator::computePinInfo(const Board& board, PinInfo& info) {
    const bool w = board.whiteToMove;

    const uint64_t ours = w ? board.whitePieces : board.blackPieces;
    const uint64_t occ  = board.allPieces;

    const uint64_t ePawns   = w ? board.blackPawns   : board.whitePawns;
    const uint64_t eKnights = w ? board.blackKnights : board.whiteKnights;
    const uint64_t eBQ = w ? (board.blackBishops | board.blackQueens) : (board.whiteBishops | board.whiteQueens);
    const uint64_t eRQ = w ? (board.blackRooks   | board.blackQueens) : (board.whiteRooks   | board.whiteQueens);
    const uint64_t eKing = w ? board.blackKing : board.whiteKing;

    const int kingSquare = __builtin_ctzll(w ? board.whiteKing : board.blackKing);
    info.kingSquare = kingSquare;

    const uint64_t pawnLook = w ? WhitePawnAttacks[kingSquare] : BlackPawnAttacks[kingSquare];
    info.checkers = (pawnLook & ePawns)
                  | (knightAttacks[kingSquare] & eKnights)
                  | (getBishopAttacks(kingSquare, occ) & eBQ)
                  | (getRookAttacks(kingSquare, occ)   & eRQ);

    info.pinned = 0;

    // This implicitly includes queens
    uint64_t snipers = (getRookAttacks(kingSquare, 0) & eRQ) | (getBishopAttacks(kingSquare, 0) & eBQ);
    while (snipers) {
        int s = __builtin_ctzll(snipers);
        snipers &= snipers - 1;

        uint64_t between = BetweenBB[kingSquare][s] & occ;
        // exactly one blocker, and it is ours -> pinned
        if (between && !(between & (between - 1)) && (between & ours)) {
            info.pinned |= between;
            info.pinRay[__builtin_ctzll(between)] = LineBB[kingSquare][s];
        }
    }

    // 3. Check mask
    int numCheckers = __builtin_popcountll(info.checkers);
    if (numCheckers == 0) {
        info.checkMask = ~0ULL;
    } else if (numCheckers == 1) {
        int c = __builtin_ctzll(info.checkers);
        info.checkMask = BetweenBB[kingSquare][c] | (1ULL << c);
    } else {
        info.checkMask = 0;                 // double check: king moves only
    }

    // 4. Danger map, with our king removed so it cannot hide behind itself
    const uint64_t occNoKing = occ ^ (1ULL << kingSquare);
    uint64_t danger = 0;

    if (w) {   // enemy = black, pawns attack downward
        danger |= ((ePawns & NOT_FILE_H) >> 7) | ((ePawns & NOT_FILE_A) >> 9);
    } else {   // enemy = white
        danger |= ((ePawns & NOT_FILE_A) << 7) | ((ePawns & NOT_FILE_H) << 9);
    }

    uint64_t t = eKnights;
    while (t) { danger |= knightAttacks[__builtin_ctzll(t)]; t &= t - 1; }

    danger |= kingAttacks[__builtin_ctzll(eKing)];

    t = eBQ;
    while (t) { danger |= getBishopAttacks(__builtin_ctzll(t), occNoKing); t &= t - 1; }
    t = eRQ;
    while (t) { danger |= getRookAttacks(__builtin_ctzll(t), occNoKing); t &= t - 1; }

    info.danger = danger;
}

void MoveGenerator::generateLegalMovesFast(Board& board, Move* moves, int& moveCount) {
    if (board.whiteToMove) generateLegalFastImpl<true>(board, moves, moveCount);
    else                   generateLegalFastImpl<false>(board, moves, moveCount);
}

template<bool WhiteToMove>
void MoveGenerator::generateLegalFastImpl(Board& board, Move* moves, int& moveCount) {
    PinInfo info;
    computePinInfo(board, info);

    genKingFast<WhiteToMove>(board, info, moves, moveCount);
    if (__builtin_popcountll(info.checkers) >= 2) return;

    genPieceFast<Knight, WhiteToMove>(board, info, moves, moveCount);
    genPieceFast<Bishop, WhiteToMove>(board, info, moves, moveCount);
    genPieceFast<Rook,   WhiteToMove>(board, info, moves, moveCount);
    genPieceFast<Queen,  WhiteToMove>(board, info, moves, moveCount);
    genPawnsFast<WhiteToMove>(board, info, moves, moveCount);
}

namespace {
    constexpr uint64_t RANK_1 = 0x00000000000000FFULL, RANK_3 = 0x0000000000FF0000ULL;
    constexpr uint64_t RANK_6 = 0x0000FF0000000000ULL, RANK_8 = 0xFF00000000000000ULL;
    constexpr uint64_t WHITE_OO_MASK = (1ULL<<5)|(1ULL<<6), WHITE_OOO_MASK = (1ULL<<1)|(1ULL<<2)|(1ULL<<3);
    constexpr uint64_t BLACK_OO_MASK = (1ULL<<61)|(1ULL<<62), BLACK_OOO_MASK = (1ULL<<57)|(1ULL<<58)|(1ULL<<59);
    constexpr uint64_t shiftBy(uint64_t b, int d) { return d > 0 ? b << d : b >> -d; }
}

// ---- King ----
template <bool White>
void MoveGenerator::genKingFast(Board& board, const PinInfo& info, Move* moves, int& moveCount) {
    constexpr PieceColor color = White ? white : black;
    const uint64_t own   = White ? board.whitePieces : board.blackPieces;
    const uint64_t enemy = White ? board.blackPieces : board.whitePieces;
    const int kingSquare = info.kingSquare;

    uint64_t targets = kingAttacks[kingSquare] & ~own & ~info.danger;
    while (targets) {
        int to = __builtin_ctzll(targets);
        targets &= targets - 1;
        PieceType cap = ((enemy >> to) & 1) ? board.getPieceTypeAtBit(to).first : None;
        moves[moveCount++] = Move(King, color, kingSquare, to, None, cap, false);
    }

    if (info.checkers) return;                     // no castling out of check
    const uint64_t occ = board.allPieces, danger = info.danger;
    if (White) {
        if ((board.castlingRights & 2) && !(occ & WHITE_OOO_MASK) && !(danger & ((1ULL<<3)|(1ULL<<2))))
            moves[moveCount++] = Move(King, white, 4, 2);
        if ((board.castlingRights & 1) && !(occ & WHITE_OO_MASK) && !(danger & ((1ULL<<5)|(1ULL<<6))))
            moves[moveCount++] = Move(King, white, 4, 6);
    } else {
        if ((board.castlingRights & 8) && !(occ & BLACK_OOO_MASK) && !(danger & ((1ULL<<59)|(1ULL<<58))))
            moves[moveCount++] = Move(King, black, 60, 58);
        if ((board.castlingRights & 4) && !(occ & BLACK_OO_MASK) && !(danger & ((1ULL<<61)|(1ULL<<62))))
            moves[moveCount++] = Move(King, black, 60, 62);
    }
}

// ---- Knight / Bishop / Rook / Queen ----
template <PieceType PT, bool White>
void MoveGenerator::genPieceFast(Board& board, const PinInfo& info, Move* moves, int& moveCount) {
    constexpr PieceColor color = White ? white : black;
    const uint64_t own   = White ? board.whitePieces : board.blackPieces;
    const uint64_t enemy = White ? board.blackPieces : board.whitePieces;

    uint64_t pieces = *board.getBoardOfType(PT, color);
    if (PT == Knight) pieces &= ~info.pinned;      // a pinned knight can never move

    while (pieces) {
        int from = __builtin_ctzll(pieces);
        pieces &= pieces - 1;

        uint64_t a;
        if      (PT == Knight) a = knightAttacks[from];
        else if (PT == Bishop) a = getBishopAttacks(from, board.allPieces);
        else if (PT == Rook)   a = getRookAttacks(from, board.allPieces);
        else                   a = getBishopAttacks(from, board.allPieces) | getRookAttacks(from, board.allPieces);

        a &= ~own & info.checkMask;
        if ((info.pinned >> from) & 1) a &= info.pinRay[from];

        while (a) {
            int to = __builtin_ctzll(a);
            a &= a - 1;
            PieceType cap = ((enemy >> to) & 1) ? board.getPieceTypeAtBit(to).first : None;
            moves[moveCount++] = Move(PT, color, from, to, None, cap, false);
        }
    }
}

// ---- Pawns: bulk generator with a destination mask ----
template <bool White>
void MoveGenerator::genPawnsMasked(const Board& board, uint64_t pawns, uint64_t allowed, Move* moves, int& moveCount) {
    constexpr PieceColor color = White ? white : black;
    constexpr int up = White ? 8 : -8;
    constexpr int toA = White ? 7 : -9;            // capture toward file A
    constexpr int toH = White ? 9 : -7;            // capture toward file H
    constexpr uint64_t DOUBLE_RANK = White ? RANK_3 : RANK_6;   // rank reached after one push
    constexpr uint64_t PROMO_RANK  = White ? RANK_8 : RANK_1;
    const uint64_t empty   = ~board.allPieces;
    const uint64_t enemies = White ? board.blackPieces : board.whitePieces;
    constexpr uint64_t NOT_A = 0xfefefefefefefefeULL, NOT_H = 0x7f7f7f7f7f7f7f7fULL;

    auto add = [&](int from, int to, PieceType cap) {
        if ((PROMO_RANK >> to) & 1) {
            for (int p = 1; p < 5; p++)
                moves[moveCount++] = Move(Pawn, color, from, to, static_cast<PieceType>(p), cap, false);
        } else {
            moves[moveCount++] = Move(Pawn, color, from, to, None, cap, false);
        }
    };

    uint64_t single = shiftBy(pawns, up) & empty;
    uint64_t dbl    = shiftBy(single & DOUBLE_RANK, up) & empty & allowed;  // built from the UNMASKED single push
    single &= allowed;
    uint64_t capA = shiftBy(pawns & NOT_A, toA) & enemies & allowed;
    uint64_t capH = shiftBy(pawns & NOT_H, toH) & enemies & allowed;

    while (single) { int to = __builtin_ctzll(single); single &= single - 1; add(to - up, to, None); }
    while (dbl)    { int to = __builtin_ctzll(dbl);    dbl    &= dbl - 1;    add(to - 2*up, to, None); }
    while (capA)   { int to = __builtin_ctzll(capA);   capA   &= capA - 1;   add(to - toA, to, board.getPieceTypeAtBit(to).first); }
    while (capH)   { int to = __builtin_ctzll(capH);   capH   &= capH - 1;   add(to - toH, to, board.getPieceTypeAtBit(to).first); }
}

template <bool White>
void MoveGenerator::genPawnsFast(Board& board, const PinInfo& info, Move* moves, int& moveCount) {
    constexpr PieceColor color = White ? white : black;
    const uint64_t pawns = White ? board.whitePawns : board.blackPawns;

    // Unpinned pawns: one bulk pass
    genPawnsMasked<White>(board, pawns & ~info.pinned, info.checkMask, moves, moveCount);

    // Pinned pawns (rare): same generator, one pawn at a time, destinations also limited to the pin ray
    uint64_t pp = pawns & info.pinned;
    while (pp) {
        int sq = __builtin_ctzll(pp);
        pp &= pp - 1;
        genPawnsMasked<White>(board, 1ULL << sq, info.checkMask & info.pinRay[sq], moves, moveCount);
    }

    // En passant: still verified by make/unmake until Stage 6
    if (board.enPassantSquare != -1) {
        const int ep = board.enPassantSquare;
        uint64_t att = pawns & (White ? BlackPawnAttacks[ep] : WhitePawnAttacks[ep]);
        while (att) {
            int from = __builtin_ctzll(att);
            att &= att - 1;
            Move m(Pawn, color, from, ep, None, Pawn, true);
            if (isLegal(board, m)) moves[moveCount++] = m;
        }
    }
}