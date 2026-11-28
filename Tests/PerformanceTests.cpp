// Write here some performance tests
//
//
#include <iostream>
#include <optional>
#include <stdexcept>
#include "Engine/Board.h"
#include <bitset>
#include <chrono>
#include <thread>
#include <math.h>
#include <sstream>
#include <cstdlib>
#include <fstream>
#include "Engine/MoveGenerator.h"
#include <bits/stdc++.h>
#include <chrono>
#include "Engine/Search.h"
#include "Engine/Evaluator.h"
#include "Engine/TTEntry.h"
#include "tbprobe.h"
#include <map>

std::map<std::string, std::string> fenTable = {
  {"startpos","rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"},
  {"kiwipete","r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"},
  {"randomPosition1", "r4rk1/pb2b1p1/4p3/2pq2P1/Pn5P/1pQP1N1R/1P3BB1/1K1R4 w - - 1 26"},
  {"randomPosition2", "r4rk1/ppp1bppp/2n1b3/3n2B1/2Bp4/5N2/PPPN1PPP/R4RK1 w - - 6 12"},
  {"randomPosition3", "2rr2k1/p3bppp/1p2p2q/8/1nBPb3/1P2RPP1/PB2Q2P/2R3K1 w - - 0 25"},
};

std::map<std::tuple<std::string, int>, unsigned long long int> moveCountTable = {
  {{"startpos", 6}, 119060324ULL},
  {{"kiwipete", 5}, 193690690ULL},
  {{"randomPosition1", 5}, 113637574ULL},
  {{"randomPosition2", 5}, 88925224ULL},
  {{"randomPosition3", 5}, 142260067ULL},
};

int main (int argc, char *argv[]) {
  if (argc < 4) {
    std::cerr << "Usage: perf_tests <search> <position> <depth>\n";
    return 1;
  }

  std::string mode = argv[1];
  std::string position = argv[2];
  int depth = std::stoi(argv[3]);

  MoveGenerator::initKnightAttacks();
  MoveGenerator::initKingAttacks();
  MoveGenerator::initSlidingAttacks();
  MoveGenerator::initBetweenAndLine();
  MoveGenerator::initPawnAttacks();
  Search::initOpeningTreeTXT();
  if (!tb_init("../tablebases") ||TB_LARGEST == 0){
      std::exception();
  }

  
  Board board = Board();

  if (!fenTable.contains(position)) {
    std::cerr << "Position name cannot be mapped to a FEN: " << position << std::endl;
    return 1;
  }
  else{
    board.parseFEN(fenTable[position]);
  }

  // Print board for clarity
  board.print();

  // Start clock
  auto start = std::chrono::high_resolution_clock::now();
  uint64_t nodes = 0;

  if (mode == "search") {
    Search search = Search();
    search.nodesSearched = 0;
    search.findBestMove(board, depth);
    nodes = search.nodesSearched;
  }
  else if (mode == "perft") {
    nodes = board.countMoves(depth);
  }

  auto end = std::chrono::high_resolution_clock::now();
  double seconds = std::chrono::duration<double>(end - start).count();
  double mnps = (nodes / 1'000'000.0) / seconds;

  std::cout << "[" << mode << " | " << position << " | depth " << depth << "] "
    << nodes << " nodes in " << seconds << "s (" << mnps << " MNPS)\n";

  if (mode == "perft") {
    if (nodes != moveCountTable[std::make_tuple(position, depth)]) {
      std::cerr << "Node count doesn't match with the predetermined value. Possible bug with move generation. Computed nodes: " << nodes  << " . Predetermined value: " << moveCountTable[std::make_tuple(position, depth)] << std::endl;
      return 1;
    }
  }

  return 0;
}


