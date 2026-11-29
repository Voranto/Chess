#include "Board.h"
#include "Search.h"
#include "Move.h"
#include "MoveGenerator.h"
#include "Evaluator.h"
#include "TTEntry.h"
#include <iostream>
#include "algorithm"
#include <fstream>
#include "csv.hpp"
#include "MoveTree.h"
#include <chrono>
using namespace std::chrono_literals;
Move qMoves[MAX_QPLY + 1][MAX_MOVES];
int  qScores[MAX_QPLY + 1][MAX_MOVES];

Move parseAlgebraic(std::string notation, Board board) {
    std::string originalNotation = notation;
    // Remove move numbers (e.g., "1.e4") and check/checkmate symbols
    while (!notation.empty() && (isdigit(notation[0]) || notation[0] == '.'))
        notation = notation.substr(1);
    if (!notation.empty() && (notation.back() == '+' || notation.back() == '#'))
        notation.pop_back();

    // Generate all legal moves for current position
    int moveCount = 0;
    MoveGenerator::generateLegalMovesFast(board,moves[0], moveCount);

    // Handle castling
    if (notation == "O-O" || notation == "0-0") {
        for (int i = 0; i < moveCount; i++) {
            Move& m = moves[0][i];
            if (m.pieceType == King && abs(m.to - m.from) == 2) return m;
        }
        
        throw std::runtime_error("No matching kingside castle move found");
    }
    if (notation == "O-O-O" || notation == "0-0-0") {
        for (int i = 0; i < moveCount; i++) {
            Move& m = moves[0][i];
            if (m.pieceType == King && abs(m.to - m.from) == 2) return m;
        }
        throw std::runtime_error("No matching queenside castle move found");
    }

    // Remove capture symbol
    notation.erase(std::remove(notation.begin(), notation.end(), 'x'), notation.end());

    // Extract promotion if present (e.g., e8=Q)
    PieceType promotion = None;
    size_t eqPos = notation.find('=');
    if (eqPos != std::string::npos) {
        char promChar = notation[eqPos + 1];
        switch (promChar) {
            case 'Q': promotion = Queen; break;
            case 'R': promotion = Rook; break;
            case 'B': promotion = Bishop; break;
            case 'N': promotion = Knight; break;
            default: promotion = None;
        }
        notation = notation.substr(0, eqPos); // remove promotion part
    }

    // Destination square: last 2 chars
    if (notation.size() < 2)
        throw std::runtime_error("Invalid SAN: " + notation);
    std::string destSquare = notation.substr(notation.size() - 2);
    int dest = Move::stringToSquare(destSquare);
    notation = notation.substr(0, notation.size() - 2); // remaining part

    // Determine moving piece
    PieceType piece = Pawn;
    if (!notation.empty() && isupper(notation[0])) {
        switch (notation[0]) {
            case 'K': piece = King; break;
            case 'Q': piece = Queen; break;
            case 'R': piece = Rook; break;
            case 'B': piece = Bishop; break;
            case 'N': piece = Knight; break;
        }
        notation = notation.substr(1); // remove piece char
    }

    // Disambiguation: file or rank
    char disambFile = 0;
    char disambRank = 0;
    if (!notation.empty()) {
        if (notation.size() == 2) {
            disambFile = notation[0];
            disambRank = notation[1];
        } else if (isdigit(notation[0])) {
            disambRank = notation[0];
        } else {
            disambFile = notation[0];
        }
    }

    // Determine captured piece at destination
    PieceType eaten = board.getPieceTypeAtBit(dest).first;

    // Search legal moves
    for (int i = 0; i < moveCount; i++) {
        Move& m = moves[0][i];
        if (m.pieceType != piece) continue;
        if (m.to != dest) continue;
        if (m.pieceEatenType != eaten) continue;
        if (promotion != None && m.promotionPiece != promotion) continue;

        std::string fromSq = Move::squareToString(m.from);
        if (disambFile && fromSq[0] != disambFile) continue;
        if (disambRank && fromSq[1] != disambRank) continue;

        return m;
    }

    board.print();
    for (Move& mv : board.moveHistory){
        std::cout << mv.toString() << std::endl;
    }
    throw std::runtime_error("No matching move found for notation: " + originalNotation);
}

std::string parseAlgebraic(Move mv, Board board){
    // Handle castling first
    if (mv.pieceType == King && std::abs(mv.to - mv.from) == 2) {
        int fileDiff = (mv.to > mv.from) ? 1 : -1;
        return (fileDiff > 0) ? "O-O" : "O-O-O";
    }

    std::string notation;

    // Piece letter (pawns have none)
    if (mv.pieceType != Pawn) {
        switch (mv.pieceType) {
            case Knight: notation += 'N'; break;
            case Bishop: notation += 'B'; break;
            case Rook:   notation += 'R'; break;
            case Queen:  notation += 'Q'; break;
            case King:   notation += 'K'; break;
            default: break;
        }
    }

    // Generate all legal moves to detect disambiguation
    int moveCount = 0;
    MoveGenerator::generateLegalMovesFast(board,moves[0], moveCount);

    std::string fromStr = Move::squareToString(mv.from);
    std::string toStr   = Move::squareToString(mv.to);

    bool needsFile = false;
    bool needsRank = false;

    // Check if another piece of same type can reach same square
    for (int i = 0; i < moveCount; i++) {
        const Move& m2 = moves[0][i];
        if (m2.to == mv.to && m2.pieceType == mv.pieceType && m2.from != mv.from) {
            std::string otherFrom = Move::squareToString(m2.from);
            if (otherFrom[0] == fromStr[0])
                needsRank = true;
            if (otherFrom[1] == fromStr[1])
                needsFile = true;
            else {
                needsFile = true; // default to file disambiguation
            }
        }
    }

    // Disambiguation if needed
    if (needsFile) notation += fromStr[0];
    if (needsRank) notation += fromStr[1];

    // Capture handling
    if (mv.pieceEatenType != None) {
        if (mv.pieceType == Pawn && !needsFile) {
            // Pawn captures need file of origin
            notation += fromStr[0];
        }
        notation += 'x';
    }

    // Destination square
    notation += toStr;

    // Promotion
    if (mv.promotionPiece != None) {
        notation += '=';
        switch (mv.promotionPiece) {
            case Queen:  notation += 'Q'; break;
            case Rook:   notation += 'R'; break;
            case Bishop: notation += 'B'; break;
            case Knight: notation += 'N'; break;
            default: break;
        }
    }

    // Optional: detect if move gives check or checkmate
    // (requires making the move on a copy of the board)
    Board temp = board;
    temp.makeMove(mv);
    int nextMoveCount = 0;
    MoveGenerator::generateLegalMovesFast(temp, moves[0], nextMoveCount);
    bool kingInCheck = MoveGenerator::isSquareAttacked(board, board.getKingPosition(board.whiteToMove ? white : black),board.whiteToMove ? black : white);
    if (kingInCheck) {
        if (nextMoveCount == 0)
            notation += '#';
        else
            notation += '+';
    }

    return notation;
}


Search::Search(){
    
}
MoveTree Search::openingTree = {};


std::vector<std::string> parsePythonListString(const std::string& input) {
    std::vector<std::string> moves;

    // Remove [ and ]
    size_t start = input.find('[');
    size_t end = input.rfind(']');
    if (start == std::string::npos || end == std::string::npos || end <= start)
        return moves; // empty vector if invalid

    std::string content = input.substr(start + 1, end - start - 1);
    std::istringstream ss(content);
    std::string token;

    while (std::getline(ss, token, ',')) {
        // Trim whitespace
        token.erase(token.begin(), std::find_if(token.begin(), token.end(), [](unsigned char ch) {
            return !std::isspace(ch);
        }));
        token.erase(std::find_if(token.rbegin(), token.rend(), [](unsigned char ch) {
            return !std::isspace(ch);
        }).base(), token.end());

        // Remove surrounding single quotes if present
        if (!token.empty() && token.front() == '\'') token.erase(0, 1);
        if (!token.empty() && token.back() == '\'') token.pop_back();

        if (!token.empty()) moves.push_back(token);
    }

    return moves;
}


void Search::initOpeningTreeTXT(){
    openingTree.root = MoveNode();

    std::ifstream OpeningFile("Games.txt");

    std::string currentOpening;
    while (getline (OpeningFile, currentOpening)) {

        std::stringstream ss(currentOpening);
	
        // Temporary object to store 
        // the splitted string
        std::string t;
    
        // Delimiter
        char del = ' ';

        MoveNode* currentMoveNode = &openingTree.root;


        // Splitting the str string 
        // by delimiter
        int c = 0;
        while (getline(ss, t, del)){
            if (c == 8){break;}
            if (std::find(t.begin(),t.end(),'-') != t.end()){break;}


            auto it = std::find_if(currentMoveNode->children.begin(), currentMoveNode->children.end(),
                                [&](const MoveNode& node){ return node.value == t; });

            if (it == currentMoveNode->children.end()){
                currentMoveNode->children.push_back(MoveNode(t));
                currentMoveNode = &currentMoveNode->children.back(); // go deeper
            } else {
                currentMoveNode = &(*it);
            }
            c++;

        }
    }

}

void Search::initOpeningTreeCSV(){
    openingTree.root = MoveNode();
    

    csv::CSVReader reader("high_elo_opening.csv");
    
    std::vector<std::string> moveList;
    for (auto& row: reader) {
        Board board = Board();
        board.setStartingPosition();
        // Note: Can also use index of column with [] operator
        moveList = parsePythonListString(row["moves_list"].get());
        

        MoveNode* currentMoveNode = &openingTree.root;


        Move convertNotationToMove;
        for (std::string move : moveList){

            auto it = std::find_if(currentMoveNode->children.begin(), currentMoveNode->children.end(),
                                [&](const MoveNode& node){ return node.value == move; });

            if (it == currentMoveNode->children.end()){
                currentMoveNode->children.push_back(MoveNode(move));
                currentMoveNode = &currentMoveNode->children.back(); // go deeper
            } else {
                currentMoveNode = &(*it);
            }
        }
    }
    

}


std::chrono::milliseconds MAX_SEARCH_TIME = std::chrono::milliseconds(2000);

int probeResult(const Board& b) {
    // convert your board to bitboards as Fathom expects
    uint64_t white = b.getCombinedBoard(PieceColor::white);
    uint64_t black = b.getCombinedBoard(PieceColor::black);
    uint64_t kings = b.whiteKing | b.blackKing;
    uint64_t queens = b.whiteQueens | b.blackQueens;
    uint64_t rooks = b.whiteRooks | b.blackRooks;
    uint64_t bishops = b.whiteBishops | b.blackBishops;
    uint64_t knights = b.whiteKnights | b.blackKnights;
    uint64_t pawns = b.whitePawns | b.blackPawns;
    bool sideToMove = b.whiteToMove;

    int wdl = tb_probe_wdl(
        white, black, kings, queens, rooks, bishops, knights, pawns,
        b.halfMoveClock, b.castlingRights, b.enPassantSquare == -1 ? 0: b.enPassantSquare, b.whiteToMove
    );

    return wdl; // 0 = loss, 1 = draw, 2 = win
}

Move Search::findBestMoveEndgame(Board& board, unsigned int score){
    Move move;
    move.from = TB_GET_FROM(score);
    move.to = TB_GET_TO(score);

    move.pieceType = board.getPieceTypeAtBit(move.from).first;
    move.pieceColor = board.getPieceTypeAtBit(move.from).second;

    move.pieceEatenType = board.getPieceTypeAtBit(move.to).first;
    move.promotionPiece = static_cast<PieceType>(TB_GET_PROMOTES(score));
    if(move.promotionPiece == Pawn){move.promotionPiece = None;}
    switch (TB_GET_PROMOTES(score)) {
        case TB_PROMOTES_QUEEN:  move.promotionPiece = Queen;  break;
        case TB_PROMOTES_ROOK:   move.promotionPiece = Rook;   break;
        case TB_PROMOTES_BISHOP: move.promotionPiece = Bishop; break;
        case TB_PROMOTES_KNIGHT: move.promotionPiece = Knight; break;
        default:                 move.promotionPiece = None;
    }
    move.isEnPassant = TB_GET_EP(score) != 0;
    if (move.isEnPassant) move.pieceEatenType = Pawn;
    return move;
}

Move Search::findBestMoveIterative(Board& board){
    if (board.countPieces() <= 5){
        std::cout << "Less than 5 pieces" << std::endl;
        uint64_t white = board.getCombinedBoard(PieceColor::white); // e1 + f2
        uint64_t black = board.getCombinedBoard(PieceColor::black);                // h1
        uint64_t kings = board.whiteKing | board.blackKing ;
        uint64_t queens = board.whiteQueens |board.blackQueens;
        uint64_t rooks = board.whiteRooks |board.blackRooks;
        uint64_t bishops = board.whiteBishops | board.blackBishops;
        uint64_t knights = board.whiteKnights | board.blackKnights;
        uint64_t pawns = board.whitePawns |board.blackPawns;
        bool whiteToMove = board.whiteToMove;
        unsigned int* results;
        unsigned res = tb_probe_root(white, black, kings, queens, rooks, bishops, knights, pawns,
                             board.halfMoveClock, board.castlingRights,
                             board.enPassantSquare == -1 ? 0 : board.enPassantSquare,
                             board.whiteToMove, nullptr);
        if (res != TB_RESULT_FAILED && res != TB_RESULT_CHECKMATE && res != TB_RESULT_STALEMATE)
            return findBestMoveEndgame(board, res);
    }


    clearTT();

    int currentDepth = 1;
    std::chrono::time_point start = std::chrono::high_resolution_clock::now();
    Move bestMove;
    while (true){
        bestMove = findBestMove(board,currentDepth);
        std::chrono::time_point now = std::chrono::high_resolution_clock::now();

        if(std::chrono::duration_cast<std::chrono::milliseconds>(now-start) > MAX_SEARCH_TIME
            ||currentDepth == MAX_DEPTH - 1){
            break;
        }
        currentDepth++;
    }
    std::cout << "DEPTH ACHIEVED: " << currentDepth << std::endl;
    return bestMove;
}


Move Search::findBestMove(Board& board, int depth) {
    MoveNode* currNode = &openingTree.root;

    // Try to find opening move, and return one randomly from the opening possibilities
    bool flag = true;
    for (Move& mv : board.moveHistory){
        std::vector<MoveNode>& children = currNode->children;
        std::vector<std::string> moveChildren = {};
        for (MoveNode& mv : children){
            moveChildren.emplace_back(mv.value);
        }
        if (std::find(moveChildren.begin(), moveChildren.end(),parseAlgebraic(mv,board)) != moveChildren.end()){
            for (MoveNode& child : currNode->children) {
                if (child.value == parseAlgebraic(mv, board)) {
                    currNode = &child;
                    break;
                }
            }
        }
        else{
            flag = false;
            break;
        }
    }
    if (board.moveHistory.size() > 0 && flag && currNode->children.size() > 0){
        int randomMove = std::rand() % currNode->children.size();
        return parseAlgebraic(currNode->children[randomMove].value,board);
    }

    // Otherwise, normal move gen logic
    int moveCount = 0;
    MoveGenerator::generateLegalMovesFast(board,moves[depth], moveCount);

    int bestScore = INT_MAX;
    Move bestMove;
    for (int i = 0; i < moveCount; i++) {
        board.makeMove(moves[depth][i]);
        int score = alphaBeta(board, depth - 1, INT_MIN, INT_MAX, true);
        board.unmakeMove(moves[depth][i]);
        if (score < bestScore) {
            bestScore = score;
            bestMove = moves[depth][i];
        }
    }

    return bestMove;
}

int scoreMove(Board& board, Move move) {
    // TODO
    return -1;
}

int Search::alphaBeta(Board& board, int depth, int alpha, int beta, bool maximizingPlayer) {
    const int alphaOrig = alpha;
    const int betaOrig  = beta;
    uint64_t key = board.zobristHash;

    auto* tt = probeTT(key);
    const uint16_t ttMove = tt ? tt->move : 0;
    if (tt && tt->depth >= depth) {
        if (tt->flag == EXACT) return tt->score;
        if (tt->flag == LOWERBOUND && tt->score >= beta)  return tt->score;
        if (tt->flag == UPPERBOUND && tt->score <= alpha) return tt->score;
    }
    
    if (depth == 0) {
        return quiesce(board, alpha, beta, 0);
    }

    int moveCount = 0;
    MoveGenerator::generateLegalMovesFast(board,moves[depth], moveCount);

    // If no legal moves → checkmate or stalemate
    if (moveCount == 0) {
        // Convention: high negative if checkmated, 0 for stalemate
        if (MoveGenerator::isSquareAttacked(board,board.getKingPosition(board.whiteToMove ? white : black), board.whiteToMove ? black : white) ){
            return maximizingPlayer ? -100000 - depth: 100000 + depth; 
        }
        return 0; 
    }

    uint16_t bestMove = 0;

    
    std::sort(moves[depth], moves[depth] + moveCount, [](const Move& a, const Move& b) {
        int scoreA = 0, scoreB = 0;
        if (a.pieceEatenType != None) scoreA = PIECE_VALUES[a.pieceEatenType]- PIECE_VALUES[a.pieceType];
        if (b.pieceEatenType != None) scoreB = PIECE_VALUES[b.pieceEatenType] - PIECE_VALUES[b.pieceType];
        if (a.promotionPiece != None) scoreA += 1000;
        if (b.promotionPiece != None) scoreB += 1000;
        return scoreA > scoreB; // higher-score first
    });

    if (ttMove) {
        for (int i = 0; i < moveCount; i++) {
            if (packMove(moves[depth][i]) == ttMove) {
                std::rotate(moves[depth], moves[depth] + i, moves[depth] + i + 1);
                break;
            }
        }
    }

    if (maximizingPlayer) {
        int value = INT_MIN;
        for (int i = 0; i < moveCount; i++) {
            board.makeMove(moves[depth][i]);

            int childValue = alphaBeta(board, depth - 1, alpha, beta, false);

            board.unmakeMove(moves[depth][i]);

            if (childValue > value) { value = childValue; bestMove = packMove(moves[depth][i]); }
            alpha = std::max(alpha, value);
            if (alpha >= beta) {
                break; // beta cutoff
            }
        }
        TTFlag flag;
        if (value <= alphaOrig) flag = UPPERBOUND;
        else if (value >= betaOrig) flag = LOWERBOUND;
        else flag = EXACT;
        
        const bool cut = alpha >= beta; 
        storeTT(key, depth, value, flag, (cut || flag == EXACT) ? bestMove : ttMove);
        return value;
    } else {
        int value = INT_MAX;
        for (int i = 0; i < moveCount; i++) {
            board.makeMove(moves[depth][i]);

            int childValue = alphaBeta(board, depth - 1, alpha, beta, true);

            board.unmakeMove(moves[depth][i]);

            if (childValue < value) { value = childValue; bestMove = packMove(moves[depth][i]); }
            beta = std::min(beta, value);
            if (beta <= alpha) {
                break; // alpha cutoff
            }
        }

        TTFlag flag;
        if (value <= alphaOrig) flag = UPPERBOUND;
        else if (value >= betaOrig) flag = LOWERBOUND;
        else flag = EXACT;

        const bool cut = alpha >= beta; 
        storeTT(key, depth, value, flag, (cut || flag == EXACT) ? bestMove : ttMove);
        return value;
    }
}

int Search::quiesce(Board& board, int alpha, int beta, int qply) {
    const bool maximizing = board.whiteToMove;     
    const int  INF = 1'000'000;

    if (qply >= MAX_QPLY) return Evaluator::evaluate(board);

    const bool inCheck = MoveGenerator::isSquareAttacked(
        board, board.getKingPosition(maximizing ? white : black), maximizing ? black : white);

    int value = maximizing ? -INF : INF;

    if (!inCheck) {
        int standPat = Evaluator::evaluate(board);
        if (maximizing) {
            if (standPat >= beta)  return standPat;
            alpha = std::max(alpha, standPat);
        } else {
            if (standPat <= alpha) return standPat;
            beta = std::min(beta, standPat);
        }
        value = standPat;
    }   

    Move* mv = qMoves[qply];  int* sc = qScores[qply];

    int  total = 0;
    MoveGenerator::generateLegalMovesFast(board, mv, total);

    if (inCheck && total == 0)   
        return maximizing ? -(100000 - qply) : (100000 - qply);

    int  n = 0;
    for (int i = 0; i < total; i++) {
        const Move& m = mv[i];
        const bool capture = m.pieceEatenType != None;
        const bool queenPromo = m.promotionPiece == Queen;
        if (!inCheck && !capture && !queenPromo) continue;

        int s = 0;
        if (capture)    s += PIECE_VALUES[m.pieceEatenType] * 16 - PIECE_VALUES[m.pieceType];
        if (queenPromo) s += 9000;
        mv[n] = m;
        sc[n] = s;
        n++;
    }

    for (int i = 0; i < n; i++) {
        int best = i;
        for (int j = i + 1; j < n; j++)
            if (sc[j] > sc[best]) best = j;
        std::swap(mv[i], mv[best]);
        std::swap(sc[i], sc[best]);

        board.makeMove(mv[i]);
        int score = quiesce(board, alpha, beta, qply + 1);
        board.unmakeMove(mv[i]);

        if (maximizing) {
            value = std::max(value, score);
            alpha = std::max(alpha, value);
            if (alpha >= beta) break;
        } else {
            value = std::min(value, score);
            beta = std::min(beta, value);
            if (beta <= alpha) break;
        }
    }
    return value;

}