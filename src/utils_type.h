#ifndef UTILS_TYPE_H
#define UTILS_TYPE_H

#include <cinttypes>

//typedef int8_t   Piece;
//typedef bool     Team;
// TODO: Contain the captured piece


// 0    6 bits: from
// 6    6 bits: to
// 12   8 bits: special
//        00: normal
//        01: en passant
//        10: promotion
//          .... promotion piece
//        11: castling
// 20   1 bit : valid
// 21
typedef uint32_t Move;
constexpr Move NULL_MOVE = 0;
constexpr Move INVALID_MOVE = 0xffffffff;
constexpr int PIECE_TEAM_MASK = 0b1000;
constexpr int MAX_MOVES = 256;



constexpr Move create_move(uint8_t from, uint8_t to, uint8_t special, bool valid) {
//	return (Move)((valid << 24) | (special << 16) | (to << 8) | (from));
	return (Move)(from | (to << 6) | (special << 12) | (valid << 20));
}

constexpr bool is_white_team(int piece) {
	return ((piece & PIECE_TEAM_MASK) == 0) && (piece & 0b111) != 0;
}

constexpr bool is_black_team(int piece) {
	return ((piece & PIECE_TEAM_MASK) != 0) && (piece & 0b111) != 0;
}

// Getters
constexpr uint8_t get_move_from(const Move m) {
	return (uint8_t)(m & 0b111111);
}

constexpr uint8_t get_move_to(const Move m) {
	return (uint8_t)((m >> 6) & 0b111111);
}

constexpr uint8_t get_move_special(const Move m) {
	return (uint8_t)((m >> 12) & 0b11111111);
}

constexpr uint8_t get_move_valid(const Move m) {
	return (uint8_t)((m >> 20) & 0b1);
}

// Setters
constexpr Move set_move_valid(const Move m, bool valid) {
	return (Move)((m & ~(1 << 20)) | (valid << 20));
}

struct Chessboard {
	int8_t pieces[64];
	uint64_t pieceMask;
	uint64_t whiteMask;
	uint64_t blackMask;
	int lastCapture;
	int lastPawn;
	int halfMove;
	int flags;
};

// Chess move hash table
struct HashTable {

};

/*
struct Move {
	uint8_t from;    //  0 -  7 bit
	uint8_t to;      //  8 - 15 bit
	uint8_t special; // 16 - 23 bit
	bool valid;      // 24 - 31 bit
};
*/

#define _ForceInline __forceinline
#define _Inline inline

constexpr bool WHITE = true;
constexpr bool BLACK = false;

constexpr int8_t white_team(int piece) {
	return piece & (~PIECE_TEAM_MASK);
}

constexpr int8_t black_team(int piece) {
	return piece | PIECE_TEAM_MASK;
}

/*
constexpr Move create_move(uint8_t from, uint8_t to, uint8_t special, bool valid) {
	return (Move)((valid << 24) | (special << 16) | (to << 8) | (from));
}

// Getters
constexpr uint8_t get_move_from(const Move m) {
	return (uint8_t)(m & 0xff);
}

constexpr uint8_t get_move_to(const Move m) {
	return (uint8_t)((m >> 8) & 0xff);
}

constexpr uint8_t get_move_special(const Move m) {
	return (uint8_t)((m >> 16) & 0xff);
}

constexpr uint8_t get_move_valid(const Move m) {
	return (uint8_t)((m >> 24) & 0xff);
}

// Setters
constexpr Move set_move_valid(const Move m, bool valid) {
	return (Move)((m & (0x00ffffff)) | (valid * 0x01000000));
}
*/

constexpr int get_square(const char* square) {
	return (square[0] - 'a') | ((square[1] - '1') << 3);
}

#endif // UTILS_TYPE_H
