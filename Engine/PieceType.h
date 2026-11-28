#pragma once
#include <cstdint>
enum PieceType : uint8_t{
	Pawn,Knight,Bishop,Rook,Queen,King,None
};

extern const char* pieceTypeNames[];
