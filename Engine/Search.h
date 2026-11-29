#include "Move.h"
#include "Board.h"
#include "MoveTree.h"
#include "../Engine/MoveGenerator.h"
#include "tbprobe.h"

#pragma once


Move parseAlgebraic(std::string notation, Board board);

std::string parseAlgebraic(Move mv, Board board);

class Search{
	public: 
		static MoveTree openingTree;
		static void initOpeningTreeCSV();
		static void initOpeningTreeTXT();
		int nodesSearched;
		Search();

		Move findBestMove(Board& board, int depth);
		Move findBestMoveIterative(Board& board);

		Move findBestMoveEndgame(Board& board, unsigned int score);

	private:
		int alphaBeta(Board& board, int depth, int alpha, int beta, bool maximizingPlayer);
		static int quiesce(Board& board, int alpha, int beta, int qply);
		static int scoreMove(Board& board, Move move);

};
