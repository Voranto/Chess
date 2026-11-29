#include "Move.h"
#include <bits/stdc++.h>

#pragma once

enum TTFlag { EXACT, LOWERBOUND, UPPERBOUND };

// Compact version of TTEntry to be able to do bigger tables
struct TTEntry {
    uint64_t key = 0;      // 64-bit Zobrist key
    int32_t score = 0;     // evaluation score
    uint16_t move  = 0;
    int8_t depth = -1;     // depth of search (signed to allow -1)
    uint8_t  flag  = 0;
};


constexpr size_t TTSIZE = size_t(1) << 22; 
extern TTEntry TT[TTSIZE];

inline uint16_t packMove(const Move& m) {
    return (uint16_t)(m.from | (m.to << 6) | ((m.promotionPiece == None ? 0 : (int)m.promotionPiece) << 12));
}

inline void clearTT() { std::memset(TT, 0, sizeof(TT)); }

inline TTEntry* probeTT(uint64_t key) {
    size_t idx = key & (TTSIZE - 1);
    TTEntry& e = TT[idx];
    return (e.key == key) ? &e : nullptr;
}

inline void storeTT(uint64_t key, int depth, int score, TTFlag flag, uint16_t move) {
    TTEntry& e = TT[key & (TTSIZE - 1)];
    if (e.key == 0 || depth >= e.depth) {
        e.key = key; e.depth = (int8_t)depth; e.score = score; e.flag = flag; e.move = move;
    }
}