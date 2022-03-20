#ifndef SERIAL_H
#define SERIAL_H

#include <string>
#include "utils_type.h"

namespace Serial {
	extern constexpr int get_piece_value(int piece);
	extern constexpr char get_piece_character(int piece);
	extern constexpr int get_piece_from_character(char c);

	extern std::string get_board_string(Chessboard& board);
	extern std::string get_move_string(const Move m);
}

#endif // SERIAL_H
