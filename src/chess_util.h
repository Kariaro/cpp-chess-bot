#ifndef CHESS_UTIL_H
#define CHESS_UTIL_H

#include <cinttypes>
#include <array>
#include <string>
#include <sstream>
#include <bit>

#include "pieces.h"

namespace chess
{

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
using Move = uint32_t;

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

constexpr inline uint64_t lowestOneBit(uint64_t a_mask)
{
	return static_cast<uint64_t>(static_cast<int64_t>(a_mask) & -static_cast<int64_t>(a_mask));
}

constexpr inline uint8_t numberOfTrailingZeros(uint64_t a_mask)
{
	return std::countr_zero(a_mask);
}

constexpr int8_t white_team(int piece)
{
	return piece & (~PIECE_TEAM_MASK);
}

constexpr int8_t black_team(int piece)
{
	return piece | PIECE_TEAM_MASK;
}

constexpr int get_square(const char* square)
{
	return (square[0] - 'a') | ((square[1] - '1') << 3);
}

constexpr int get_piece_value(int a_piece) {
	constexpr std::array<int, 16> lookup {
		0,  100,  500,  300,  300,  900, 0, 0,
		0, -100, -500, -300, -300, -900, 0, 0,
	};
	return lookup[a_piece & 15];
}

constexpr char get_piece_character(int a_piece)
{
	constexpr std::array<char, 16> lookup {
		0, 'P', 'R', 'N', 'B', 'Q', 'K', 0,
		0, 'p', 'r', 'n', 'b', 'q', 'k', 0
	};
	return lookup[a_piece & 15];
}

constexpr int get_piece_from_character(char c)
{
	switch (c)
	{
		case 'p': return Pieces::B_PAWN;
		case 'r': return Pieces::B_ROOK;
		case 'n': return Pieces::B_KNIGHT;
		case 'b': return Pieces::B_BISHOP;
		case 'q': return Pieces::B_QUEEN;
		case 'k': return Pieces::B_KING;
		case 'P': return Pieces::W_PAWN;
		case 'R': return Pieces::W_ROOK;
		case 'N': return Pieces::W_KNIGHT;
		case 'B': return Pieces::W_BISHOP;
		case 'Q': return Pieces::W_QUEEN;
		case 'K': return Pieces::W_KING;
		default: return Pieces::NONE;
	}
}

inline std::string get_move_string(Move m)
{
	// null moves
	uint8_t move_from = get_move_from(m);
	uint8_t move_to = get_move_to(m);
	uint8_t move_special = get_move_special(m);

	if ((move_from == move_to) && move_from == 0) {
		return "0000";
	}

	std::stringstream ss;
	ss << (char)('a' + (move_from & 7))
		<< (char)('1' + ((move_from >> 3) & 7))
		<< (char)('a' + (move_to & 7))
		<< (char)('1' + ((move_to >> 3) & 7));

	if ((move_special & SM_MASK) == SM::PROMOTION) {
		ss << (char)get_piece_character((move_special & SM_DATA) | PIECE_TEAM_MASK);
	}

	return ss.str();
}

}  // namespace chess

#endif // CHESS_UTIL_H
