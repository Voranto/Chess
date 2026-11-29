#include "Board.h"
#include <cstdint>
#include <random>
#include <iostream>
#include <stdexcept>
#include <immintrin.h>
#include "Util.h"
#include "MoveGenerator.h"

Move moves[MAX_DEPTH][MAX_MOVES];

uint64_t ZobristTable[12][64]; // 12 piece types 64 squares
uint64_t ZobristSide;          // Side to move
uint64_t ZobristCastling[16];  // Castling  rights states
uint64_t ZobristEnPassant[8];  // En passant file

int castlingRightsAfterMove(const Move& m, int rights) {
    if (m.pieceType == King) rights &= (m.pieceColor == white) ? ~3 : ~12;  // WK|WQ, BK|BQ
    if (m.from == 0  || m.to == 0 )  rights &= ~2;   // a1 -> WQ
    if (m.from == 7  || m.to == 7 )  rights &= ~1;   // h1 -> WK
    if (m.from == 56 || m.to == 56)  rights &= ~8;   // a8 -> BQ
    if (m.from == 63 || m.to == 63)  rights &= ~4;   // h8 -> BK
    return rights;
}

int pieceIndex(PieceType type, PieceColor color) {
    int base = (color == white) ? 0 : 6;
    return base + static_cast<int>(type); // assuming Pawn=0..King=5
}

int Board::countPieces() const {
	return _mm_popcnt_u64(this->getCombinedBoard(white) | this->getCombinedBoard(black));
}

void Board::parseFEN(std::string FEN){
	// Clear out existing board
	blackPawns = 0;
	blackRooks = 0;
	blackBishops = 0;
	blackKing = 0;
	blackQueens = 0;
	blackKnights = 0;
	
	whitePawns = 0;
	whiteKing = 0;
	whiteRooks = 0;
	whiteBishops = 0;
	whiteKnights = 0;
	whiteQueens = 0;

	whitePieces = 0;
	blackPieces = 0;
	allPieces = 0;

	// Split into its components
	std::vector<std::string> components = split(FEN, " ");

	std::string board_state = components[0];

	int n = board_state.size();
	int currentX = 0, currentY = 0;
	for (int i = 0; i < n; i++) {
		char currentChar = board_state[i];
		if (currentChar == ' ') {
			i++;
			break;
		}
		else if (currentChar == '/') {
			currentY++;
			currentX = 0;
			continue;
		}
		if (isdigit(currentChar)) {
			currentX += currentChar - '0';
		}
		else {
			int oneDimensionalIndex = (56 - currentY * 8) + currentX;

			switch (currentChar) {
			case 'p': this->blackPawns |= (1ULL << ( oneDimensionalIndex)); break;
			case 'r': this->blackRooks |= (1ULL << (oneDimensionalIndex)); break;
			case 'b': this->blackBishops |= (1ULL << (oneDimensionalIndex)); break;
			case 'n': this->blackKnights |= (1ULL << (oneDimensionalIndex)); break;
			case 'k': this->blackKing |= (1ULL << (oneDimensionalIndex)); break;
			case 'q': this->blackQueens |= (1ULL << (oneDimensionalIndex)); break;
			case 'P': this->whitePawns |= (1ULL << (oneDimensionalIndex)); break;
			case 'R': this->whiteRooks |= (1ULL << (oneDimensionalIndex)); break;
			case 'B': this->whiteBishops |= (1ULL << (oneDimensionalIndex)); break;
			case 'N': this->whiteKnights |= (1ULL << (oneDimensionalIndex)); break;
			case 'K': this->whiteKing |= (1ULL << (oneDimensionalIndex)); break;
			case 'Q': this->whiteQueens |= (1ULL << (oneDimensionalIndex)); break;
			}
			currentX++;
		
		}
	}

	// Parse who is to move
	this->whiteToMove = (components[1] == "w");

	// Parse castling
	this->castlingRights = 0;
	std::string castling = components[2];
	for (char c : castling) {
		if (c == 'K') castlingRights |= 1;
		else if (c == 'Q') castlingRights |= 2;
		else if (c == 'k') castlingRights |= 4;
		else if (c == 'q') castlingRights |= 8;
	}
	// Parse en passant
	if (components[3] == "-") {
		this->enPassantSquare = -1;
	}
	else {
	this->enPassantSquare = Move::stringToSquare(components[3]);
	}


	// Parse half moves and full moves
	this->halfMoveClock = std::stoi(components[4]);
	this->fullMoveNumber = std::stoi(components[5]);

	whitePieces = whitePawns | whiteKnights | whiteBishops | whiteRooks | whiteQueens | whiteKing;
	blackPieces = blackPawns | blackKnights | blackBishops | blackRooks | blackQueens | blackKing;
	allPieces   = whitePieces | blackPieces;
	zobristHash = computeZobrist();
}

Board::Board() {
	


	blackPawns = 0;
	blackRooks = 0;
	blackBishops = 0;
	blackKing = 0;
	blackQueens = 0;
	blackKnights = 0;
	
	whitePawns = 0;
	whiteKing = 0;
	whiteRooks = 0;
	whiteBishops = 0;
	whiteKnights = 0;
	whiteQueens = 0;

	whiteToMove = true;
	castlingRights = 15;

	halfMoveClock = 0;
	fullMoveNumber = 0;

	enPassantSquare = -1;

	zobristHash = 0;

	this->initZobristKeys();
	
	
	history = {};
	moveHistory = {};
	whitePieces = whitePawns | whiteKnights | whiteBishops | whiteRooks | whiteQueens | whiteKing;
	blackPieces = blackPawns | blackKnights | blackBishops | blackRooks | blackQueens | blackKing;
	allPieces   = whitePieces | blackPieces;
}

void Board::initZobristKeys() {
    static std::once_flag once;
    std::call_once(once, [] { 
		std::mt19937_64 rng(0xDEADBEEF); // fixed seed for reproducibility
		std::uniform_int_distribution<uint64_t> dist;

		// Fill piece-square table
		for (int piece = 0; piece < 12; ++piece) {
			for (int square = 0; square < 64; ++square) {
				ZobristTable[piece][square] = dist(rng);
			}
		}

		// Side to move
		ZobristSide = dist(rng);

		// Castling rights (16 possibilities)
		for (int i = 0; i < 16; ++i) {
			ZobristCastling[i] = dist(rng);
		}

		// En passant files
		for (int file = 0; file < 8; ++file) {
			ZobristEnPassant[file] = dist(rng);
		}
	});
}

void Board::makeMove(const Move& move){
	moveHistory.push_back(move);

	BoardState state(this->castlingRights,this->enPassantSquare, this->halfMoveClock, this->
	zobristHash, move.pieceEatenType);
	this->history.push_back(state);
	
	this->updateZobrist(move);

	//Update boards
	uint64_t* currBoard = this->getBoardOfType(move.pieceType, move.pieceColor); 

	//Delete old position
	*currBoard &= ~(1ULL << (move.from));
	allPieces &= ~(1ULL << (move.from));
	if (move.pieceColor == white) {
		whitePieces &= ~(1ULL << (move.from));
	}
	else {
		blackPieces &= ~(1ULL << (move.from));
	}

	//add new Position 
	*currBoard |= (1ULL << (move.to));
	allPieces |= (1ULL << (move.to));	
	if (move.pieceColor == white) {
		whitePieces |= (1ULL << (move.to)); 
	}
	else {
		blackPieces |= (1ULL << (move.to));
	}

	//Update pieceEaten
	if (move.pieceEatenType != None && !move.isEnPassant){
		uint64_t* pieceEatenBoard = this->getBoardOfType(move.pieceEatenType, move.pieceColor == white ? black : white); 
		*pieceEatenBoard &= ~(1ULL << (move.to));
		if (move.pieceColor == white) {
			blackPieces &= ~(1ULL << (move.to)); 
		}
		else {
			whitePieces &= ~(1ULL << (move.to)); 
		}
	}	

	//Update en passant capture
	if(move.isEnPassant){
		//Delete corresponding piece
		uint64_t* pieceEatenBoard = this->getBoardOfType(Pawn, move.pieceColor == white ? black : white); 
		if (move.pieceColor == white){
			*pieceEatenBoard &= ~(1ULL << (move.to - 8));
			allPieces &= ~(1ULL << (move.to - 8));
			blackPieces &= ~(1ULL << (move.to - 8));
		}
		else{
			*pieceEatenBoard &= ~(1ULL << (move.to + 8));
			allPieces &= ~(1ULL << (move.to + 8));
			whitePieces &= ~(1ULL << (move.to + 8));
		}
	}

	//Update new en passant square
	if (move.pieceType == Pawn && std::abs(move.from - move.to) == 16){
		this->enPassantSquare = move.to + (move.pieceColor == white ? -8 : 8);
	}
	else{
		this->enPassantSquare = -1;
	}

	if (move.promotionPiece != None){
		*currBoard &= ~(1ULL << (move.to));

		uint64_t* promotionBoard = this->getBoardOfType(move.promotionPiece,move.pieceColor);
		*promotionBoard |= (1ULL << (move.to)); 
	}



	//Update castling rights
	this->castlingRights = castlingRightsAfterMove(move, this->castlingRights);

	if(move.from == 0 || move.to == 0){this->castlingRights &= ~(1ULL << (1));}
	if(move.from == 7|| move.to == 7){this->castlingRights &= ~(1ULL << (0));}
	if(move.from == 56 || move.to == 56){this->castlingRights &= ~(1ULL << (3));}
	if(move.from == 63 || move.to == 63){this->castlingRights &= ~(1ULL << (2));}

	//Apply castling move
	if(move.pieceType == King && std::abs(move.from-move.to) == 2){
		//Move appropiate rook
		uint64_t* rookBoard = this->getBoardOfType(Rook,move.pieceColor);

		if (move.to == 2){
			*rookBoard &= ~(1ULL << (0));
			*rookBoard |= (1ULL << (3));
			allPieces &= ~(1ULL << (0));
			allPieces |= (1ULL << (3));
			whitePieces &= ~(1ULL << (0));
			whitePieces |= (1ULL << (3));
		}
		else if(move.to == 6){
			*rookBoard &= ~(1ULL << (7));
			*rookBoard |= (1ULL << (5));
			allPieces &= ~(1ULL << (7));
			allPieces |= (1ULL << (5));
			whitePieces &= ~(1ULL << (7));
			whitePieces |= (1ULL << (5));
		}
		else if(move.to == 58){
			*rookBoard &= ~(1ULL << (56));
			*rookBoard |= (1ULL << (59));
			allPieces &= ~(1ULL << (56));
			allPieces |= (1ULL << (59));
			blackPieces &= ~(1ULL << (56));
			blackPieces |= (1ULL << (59));
		}
		else if(move.to == 62){
			*rookBoard &= ~(1ULL << (63));
			*rookBoard |= (1ULL << (61));
			allPieces &= ~(1ULL << (63));
			allPieces |= (1ULL << (61));
			blackPieces &= ~(1ULL << (63));
			blackPieces |= (1ULL << (61));
		}
	}
	if(move.pieceColor == black){
		this->fullMoveNumber += 1;
	}

	if (move.pieceEatenType != None || move.pieceType == Pawn){
		this->halfMoveClock = 0;
	}
	else{
		this->halfMoveClock += 1;
	}

	this->whiteToMove = !this->whiteToMove;

}

void Board::unmakeMove(const Move& move){
	moveHistory.pop_back();
	//Pop history back
	if (this->history.size() == 0){
		throw std::invalid_argument("history is empty");
	}

	BoardState state = this->history[this->history.size() - 1];

	this->history.pop_back(); 
	
	

	//Update boards
	uint64_t* currBoard = this->getBoardOfType(move.pieceType, move.pieceColor); 

	//Delete old position
	*currBoard |= (1ULL << (move.from));
	allPieces |= (1ULL << (move.from));	
	if (move.pieceColor == white) {
		whitePieces |= (1ULL << (move.from)); 
	}
	else {
		blackPieces |= (1ULL << (move.from));
	}

	//add new Position 
	*currBoard &= ~(1ULL << (move.to));
	allPieces &= ~(1ULL << (move.to));	
	if (move.pieceColor == white) {
		whitePieces &= ~(1ULL << (move.to)); 
	}
	else {
		blackPieces &= ~(1ULL << (move.to));
	}

	//Update pieceEaten
	if (move.pieceEatenType != None  && !move.isEnPassant){
		uint64_t* pieceEatenBoard = this->getBoardOfType(move.pieceEatenType, move.pieceColor == white ? black : white); 
		*pieceEatenBoard |= (1ULL << (move.to));
		allPieces |= (1ULL << (move.to));	
		if (move.pieceColor == white) {
			blackPieces |= (1ULL << (move.to)); 
		}
		else {
			whitePieces |= (1ULL << (move.to)); 
		}
	}	

	//Update en passant capture
	if(move.isEnPassant){
		//Delete corresponding piece
		uint64_t* pieceEatenBoard = this->getBoardOfType(Pawn, move.pieceColor == white ? black : white); 
		if (move.pieceColor == white){
			*pieceEatenBoard |= (1ULL << (move.to - 8));
			allPieces |= (1ULL << (move.to - 8));
			blackPieces |= (1ULL << (move.to - 8));
		}
		else{
			*pieceEatenBoard |= (1ULL << (move.to + 8));
			allPieces |= (1ULL << (move.to + 8));
			whitePieces |= (1ULL << (move.to + 8));
		}
	}

	//Update new en passant square
	this->enPassantSquare = state.enPassantSquare;


	if (move.promotionPiece != None){
		uint64_t* promotionBoard = this->getBoardOfType(move.promotionPiece,move.pieceColor);
		*promotionBoard &= ~ (1ULL << (move.to)); 
	}



	if(move.pieceType == King && std::abs(move.from-move.to) == 2){
		//Move appropiate rook
		uint64_t* rookBoard = this->getBoardOfType(Rook,move.pieceColor);

		if (move.to == 2){
			*rookBoard |=(1ULL << (0));
			*rookBoard &= ~ (1ULL << (3));
			allPieces |=(1ULL << (0));
			allPieces &= ~(1ULL << (3));
			whitePieces |=(1ULL << (0));
			whitePieces &= ~(1ULL << (3));
		}
		else if(move.to == 6){
			*rookBoard |=(1ULL << (7));
			*rookBoard &= ~(1ULL << (5));
			allPieces |=(1ULL << (7));
			allPieces &= ~(1ULL << (5));
			whitePieces |=(1ULL << (7));
			whitePieces &= ~(1ULL << (5));
		}
		else if(move.to == 58){
			*rookBoard |=(1ULL << (56));
			*rookBoard &= ~(1ULL << (59));
			allPieces |=(1ULL << (56));
			allPieces &= ~(1ULL << (59));
			blackPieces |=(1ULL << (56));
			blackPieces &= ~(1ULL << (59));
		}
		else if(move.to == 62){
			*rookBoard |= (1ULL << (63));
			*rookBoard &= ~(1ULL << (61));
			allPieces |=(1ULL << (63));
			allPieces &= ~(1ULL << (61));
			blackPieces |=(1ULL << (63));
			blackPieces &= ~(1ULL << (61));
		}
	}
	this->castlingRights = state.castlingRights;

	if(move.pieceColor == black){
		this->fullMoveNumber -= 1;
	}

	this->halfMoveClock = state.halfMoveClock;

	this->whiteToMove = !this->whiteToMove;

	this->zobristHash = state.zobristHash;

	if (this->zobristHash != state.zobristHash){
		throw std::invalid_argument("error with zobrist hash");
	}
}

uint64_t* Board::getBoardOfType(PieceType type, PieceColor color){
	uint64_t* ans; 
	if (type == Pawn){
		ans =  color == white ? &this->whitePawns : &this->blackPawns;
	} 
	else if (type == Knight){
		ans =  color == white ? &this->whiteKnights : &this->blackKnights;
	} 
	else if (type == Bishop){
		ans =  color == white ? &this->whiteBishops : &this->blackBishops;
	} 
	else if (type == Rook){
		ans =  color == white ? &this->whiteRooks : &this->blackRooks;
	} 
	else if (type == Queen){
		ans =  color == white ? &this->whiteQueens : &this->blackQueens;
	} 
	else if (type == King){
		ans =  color == white ? &this->whiteKing : &this->blackKing;
	} 
	else{
		throw std::invalid_argument("type must have a value, cannot be none");
	}
	return ans;
}

//NOTE: HAS TO BE CALLED BEFORE EXECUTING MOVE
void Board::updateZobrist(const Move& m) {
	const PieceColor us = m.pieceColor, them = (us == white) ? black : white;
    uint64_t h = zobristHash;

    h ^= ZobristTable[pieceIndex(m.pieceType, us)][m.from];
    const PieceType placed = (m.promotionPiece != None) ? m.promotionPiece : m.pieceType;
    h ^= ZobristTable[pieceIndex(placed, us)][m.to];

    if (m.isEnPassant) {
        int capSq = (us == white) ? m.to - 8 : m.to + 8;
        h ^= ZobristTable[pieceIndex(Pawn, them)][capSq];
    } else if (m.pieceEatenType != None) {
        h ^= ZobristTable[pieceIndex(m.pieceEatenType, them)][m.to];
    }

    if (m.pieceType == King && std::abs(m.from - m.to) == 2) {          // castling rook
        int rf, rt;
        switch (m.to) { case 2: rf = 0;  rt = 3;  break;
                        case 6: rf = 7;  rt = 5;  break;
                        case 58: rf = 56; rt = 59; break;
                        default: rf = 63; rt = 61; }
        const int r = pieceIndex(Rook, us);
        h ^= ZobristTable[r][rf] ^ ZobristTable[r][rt];
    }

    h ^= ZobristCastling[castlingRights] ^ ZobristCastling[castlingRightsAfterMove(m, castlingRights)];

    if (enPassantSquare != -1) h ^= ZobristEnPassant[enPassantSquare & 7];       // old ep out
    if (m.pieceType == Pawn && std::abs(m.to - m.from) == 16)
        h ^= ZobristEnPassant[((m.from + m.to) / 2) & 7];                        // new ep in

    h ^= ZobristSide;
    zobristHash = h;
}

void Board::setStartingPosition() {
	whiteToMove = true;

	//setting up board (LITTLE ENDIAN)
	whitePawns = 0x000000000000FF00;
	whiteRooks = 0x0000000000000081;
	whiteKnights = 0x0000000000000042;
	whiteBishops = 0x0000000000000024;
	whiteQueens = 0x0000000000000008;
	whiteKing = 0x0000000000000010;
	
	blackPawns = 0x00FF000000000000;
	blackRooks = 0x8100000000000000;
	blackBishops = 0x2400000000000000;
	blackKnights = 0x4200000000000000;
	blackQueens = 0x0800000000000000;
	blackKing = 0x1000000000000000;

	whitePieces = whitePawns | whiteRooks | whiteKnights | whiteBishops | whiteQueens | whiteKing;
	blackPieces = blackPawns | blackRooks | blackKnights | blackBishops | blackQueens | blackKing;
	allPieces = whitePieces | blackPieces;

	whiteToMove = true;
	enPassantSquare = -1;
	castlingRights = 15;
	zobristHash = computeZobrist();

}

void Board::setTestingPosition(){

    whiteToMove = true;

    whitePawns   = 0;
    whiteKnights = 0;
    whiteBishops = 0;
    whiteRooks   = 0;
    whiteQueens  = 0;
    whiteKing    = (1ULL << 4);

    blackPawns   = 0;
    blackKnights = 0;
    blackBishops = 0;
    blackRooks   = (1ULL << 56);
    blackQueens  = 0;
    blackKing    = (1ULL << 63);
	castlingRights = 0;
	enPassantSquare = 0;
	halfMoveClock = 0,

    whitePieces = whitePawns | whiteKnights | whiteBishops | whiteRooks | whiteQueens | whiteKing;
    blackPieces = blackPawns | blackKnights | blackBishops | blackRooks | blackQueens | blackKing;
    allPieces   = whitePieces | blackPieces;

}

//helper functions
char Board::getLetterOfPieceType(PieceType type) const {
	if (type == None) { return '.'; }
	if (type == Knight){return 'N';}
	return pieceTypeNames[type][0];
}

uint64_t Board::getCombinedBoard(PieceColor color) const{
	if (color == white){
		return whitePawns | whiteKnights | whiteBishops | whiteRooks | whiteQueens | whiteKing;
	}
	else{
		return blackPawns | blackKnights | blackBishops | blackRooks | blackQueens | blackKing;
	}
}

int Board::getKingPosition(PieceColor color) const{
	uint64_t kingBoard = color == white ? this->whiteKing : this->blackKing;
    
    while (kingBoard){
        int targetSquare = __builtin_ctzll(kingBoard);
		return targetSquare;
	}
	throw std::invalid_argument("No king position found");
	return -1;
}

uint64_t Board::countMoves(int depth){
	if (depth == 0){return 1;}
	
	int moveCount = 0;
	MoveGenerator::generateLegalMovesFast(*this, moves[depth],moveCount);

	if (depth == 1) {
        return static_cast<uint64_t>(moveCount);
    }

	uint64_t c = 0;
	
	for (int i = 0; i < moveCount; i++){
		this->makeMove(moves[depth][i]);
		c+= countMoves(depth - 1);
		this->unmakeMove(moves[depth][i]);
	}

	return c;
}

//using little endian, bit 0 is a1
std::pair<PieceType, PieceColor> Board::getPieceTypeAtBit( int bit) const {
	uint64_t mask = 1ULL << bit;
	if ((blackPawns & mask) != 0) {
		return { Pawn,black };
	}
	if ((blackRooks & mask) != 0) {
		return { Rook,black };
	}
	if ((blackQueens & mask) != 0) {
		return { Queen,black };
	}
	if ((blackBishops & mask) != 0) {
		return { Bishop,black };
	}
	if ((blackKnights & mask) != 0) {
		return { Knight,black };
	}
	if ((blackKing & mask) != 0) {
		return { King,black };
	}
	if ((whitePawns & mask) != 0) {
		return { Pawn,white };
	}
	if ((whiteRooks & mask) != 0) {
		return { Rook,white };
	}
	if ((whiteQueens & mask) != 0) {
		return { Queen,white };
	}
	if ((whiteBishops & mask) != 0) {
		return { Bishop,white };
	}
	if ((whiteKnights & mask) != 0) {
		return { Knight,white };
	}
	if ((whiteKing & mask) != 0) {
		return { King,white };
	}

	return { None,white };
}
uint64_t Board::computeZobrist() const{
	uint64_t h = 0;
	auto add = [&](uint64_t bb, PieceType t, PieceColor c) {
		while (bb) { int sq = __builtin_ctzll(bb); bb &= bb - 1; h ^= ZobristTable[pieceIndex(t, c)][sq]; }
	};
	add(whitePawns, Pawn, white); add(whiteKnights, Knight, white); add(whiteBishops, Bishop, white);
	add(whiteRooks, Rook, white); add(whiteQueens, Queen, white);   add(whiteKing, King, white);
	add(blackPawns, Pawn, black); add(blackKnights, Knight, black); add(blackBishops, Bishop, black);
	add(blackRooks, Rook, black); add(blackQueens, Queen, black);   add(blackKing, King, black);
	if (!whiteToMove) h ^= ZobristSide;
	h ^= ZobristCastling[castlingRights];
	if (enPassantSquare != -1) h ^= ZobristEnPassant[enPassantSquare & 7];
	return h;
}