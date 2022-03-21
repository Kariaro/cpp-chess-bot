#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <sstream>

#include "pieces.h"
#include "serial.h"

constexpr int VALUES[16] = {
	0,  100,  500,  300,  300,  900, 0, 0,
	0, -100, -500, -300, -300, -900, 0, 0,
};

constexpr char PIECES_CHARS[16] = "\0PRNBQK\0"
								  "\0prnbqk";


namespace Serial {
	constexpr int get_piece_value(int piece) {
		return VALUES[piece & 0b1111];
	}

	constexpr char get_piece_character(int piece) {
		return PIECES_CHARS[piece & 0b1111];
	}

	constexpr int get_piece_from_character(char c) {
		switch (c) {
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

	/*
	// TODO: Remove
	char* getFancyMoveString(int piece, uint32_t from, uint32_t to, uint32_t special) {
		char* buffer = (char*)calloc(32, sizeof(char));
		if (!buffer) {
			return 0;
		}
		char* ptr = buffer;

		uint32_t type = special & SM_MASK;

		switch (type) {
			case NORMAL: {
				char pieceChar = get_piece_character(piece);
				if (pieceChar != '\0') {
					*ptr = pieceChar;
					ptr++;
				}
				
				*(ptr    ) = 'h' - (from & 7);
				*(ptr + 1) = '1' + ((from >> 3) & 7);
				*(ptr + 2) = 'h' - (to & 7);
				*(ptr + 3) = '1' + ((to >> 3) & 7);
				*(ptr + 4) = '\0';
				break;
			}
			case CASTLING: {
				appendChars(ptr, (special & ANY_CASTLE_K) ? "O-O\0" : "O-O-O\0");
				break;
			}
			case EN_PASSANT: {
				*(ptr    ) = 'h' - (from & 7);
				*(ptr + 1) = '1' + ((from >> 3) & 7);
				*(ptr + 2) = 'h' - (to & 7);
				*(ptr + 3) = '1' + ((to >> 3) & 7);
				appendChars(ptr + 4, " (en passant)\0");
				break;
			}
			case PROMOTION: {
				*(ptr + 0) = 'h' - (to & 7);
				*(ptr + 1) = '1' + ((to >> 3) & 7);
				*(ptr + 2) = '=';
				*(ptr + 3) = get_piece_character(special & SM_DATA);
				*(ptr + 4) = '\0';
				break;
			}
		}

		return buffer;
	}
	*/

	std::string get_move_string(const Move m) {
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

	std::string get_board_string(Chessboard& board) {
		std::stringstream ss;

		for (int i = 0; i < 64; i++) {
			int x = 7 - (i & 7);
			int y = i >> 3;

			int idx = x + (y << 3);
			char c = get_piece_character(board.pieces[idx]);

			if (i > 0) {
				ss << (char)(((i & 7) == 0) ? '\n' : ' ');
			}

			ss << (char)((c == '\0') ? '.' : c);
		}

		return ss.str();
	}
}
