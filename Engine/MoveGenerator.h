#include "Board.h"
#include "Move.h"
#include <vector>
#include <cstdint>

#pragma once

// Squares between King and Rook that must be completely empty
constexpr uint64_t WHITE_OO_EMPTY_MASK  = (1ULL << 5) | (1ULL << 6);               // f1, g1 (0x0000000000000060ULL)
constexpr uint64_t WHITE_OOO_EMPTY_MASK = (1ULL << 1) | (1ULL << 2) | (1ULL << 3); // b1, c1, d1 (0x000000000000000EULL)

constexpr uint64_t BLACK_OO_EMPTY_MASK  = (1ULL << 61) | (1ULL << 62);               // f8, g8 (0x6000000000000000ULL)
constexpr uint64_t BLACK_OOO_EMPTY_MASK = (1ULL << 57) | (1ULL << 58) | (1ULL << 59); // b8, c8, d8 (0x0E00000000000000ULL)

class MoveGenerator{
	public:
		explicit MoveGenerator(Board& board);
		
		static void generateLegalMoves(Board& board, Move* moves, int& moveCount);
		
		static void generatePseudoLegalMoves(Board& board, Move* moves, int& moveCount);
    	void generateCaptures(Move (*moves)[MAX_MOVES], int& moveCount) const;
		static bool isSquareAttacked(const Board& board, int square, PieceColor oppositeColor);

		static bool isLegal(Board& board, Move& move);
		//Initializers for lookups and magic
		static void initKnightAttacks();
		static void initKingAttacks();
		static void initSlidingAttacks();
		static void initPawnAttacks();

		template <bool CheckLegal>
		static void tryToAddMove(Board& board, Move* moves, Move mv, int& moveCount);
		

	private:
    		Board& board;

			static uint64_t knightAttacks[64]; // all squares a knight can jump to
			static uint64_t kingAttacks[64];   // all squares a king can move to
			static uint64_t RookAttackTable[64][4096];
			static uint64_t BishopAttackTable[64][512];
			static uint64_t RookMasks[64];
			static uint64_t BishopMasks[64];
			static uint64_t RookMagics[64];
			static uint64_t BishopMagics[64];
			static int RookRelevantBits[64];
			static int BishopRelevantBits[64];

			static uint64_t WhitePawnPush[64];    // single-square push
			static uint64_t WhitePawnDouble[64];  // double push (only from rank 2)
			static uint64_t WhitePawnAttacks[64]; // diagonal captures

			static uint64_t BlackPawnPush[64];    // single-square push
			static uint64_t BlackPawnDouble[64];  // double push (only from rank 2)
			static uint64_t BlackPawnAttacks[64]; // diagonal captures



    		// Piece-specific helpers
			template <bool CheckLegal>
    		static void generatePawnMoves(Board& board, Move* moves, int& moveCount);

    		template <bool CheckLegal>
			static void generateKnightMoves(Board& board, Move* moves, int& moveCount);

			template <bool CheckLegal>
			static void generateBishopMoves(Board& board, Move* moves, int& moveCount);

    		template <bool CheckLegal>
			static void generateRookMoves(Board& board, Move* moves, int& moveCount);

    		template <bool CheckLegal>
			static void generateQueenMoves(Board& board, Move* moves, int& moveCount);

    		template <bool CheckLegal>
			static void generateKingMoves(Board& board, Move* moves, int& moveCount);

			static void updateCombinedMasks(Board& board);


			static uint64_t generateRookMask(int sq);
			static uint64_t generateBishopMask(int sq);
			static  std::vector<uint64_t> generateOccupancies(uint64_t mask);
			static uint64_t rookAttacksOnTheFly(int square, uint64_t blockers);
			static uint64_t bishopAttacksOnTheFly(int square, uint64_t blockers);

			static uint64_t getRookAttacks(int square, uint64_t occupancy);
			static uint64_t getBishopAttacks(int square, uint64_t occupancy);
			static uint64_t getQueenAttacks(int square, uint64_t occupancy);
			static uint64_t getPawnAttacks(Board& board, int square, uint64_t combinedSame, uint64_t combinedOpposite);

};
