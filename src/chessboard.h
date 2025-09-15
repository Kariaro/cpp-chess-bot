#ifndef CHESSBOARD_H
#define CHESSBOARD_H

#include "chess_util.h"

#include <string>
#include <sstream>

namespace chess
{

struct Chessboard {
	int8_t pieces[64];
	uint64_t pieceMask;
	uint64_t whiteMask;
	uint64_t blackMask;
	int lastCapture;
	int lastPawn;
	int halfMove;
	int flags;

	_ForceInline bool isWhite()
	{
		return (halfMove & 1) == 0;
	}

	_ForceInline bool hasFlags(int a_flags)
	{
		return (flags & a_flags) != 0;
	}

	template <int Piece>
	_ForceInline void setPiece(uint32_t a_index)
	{
		int old = pieces[a_index];
		pieces[a_index] = Piece;

		uint64_t mask = (uint64_t)(1ull) << a_index;
		if(is_black_team(old))
		{
			blackMask &= ~mask;
		}
		else
		{
			// if old is zero this still work
			whiteMask &= ~mask;
		}

		if constexpr (is_white_team(Piece)) whiteMask |= mask;
		if constexpr (is_black_team(Piece)) blackMask |= mask;

		pieceMask = blackMask | whiteMask;
	}

	_ForceInline constexpr void setPiece(uint32_t a_index, int a_piece)
	{
		int old = pieces[a_index];
		pieces[a_index] = a_piece;

		uint64_t mask = (uint64_t)(1ull) << a_index;
		if(is_black_team(old))
		{
			blackMask &= ~mask;
		}
		else
		{
			whiteMask &= ~mask;
		}

		if(is_white_team(a_piece)) whiteMask |= mask;
		if(is_black_team(a_piece)) blackMask |= mask;

		pieceMask = blackMask | whiteMask;
	}

	[[nodiscard]] std::string to_string() const
	{
		std::stringstream ss;

		for(int i = 0; i < 64; i++)
		{
			int x = 7 - (i & 7);
			int y = i >> 3;

			int idx = x + (y << 3);
			char c = get_piece_character(pieces[idx]);

			if(i > 0)
			{
				ss << (char)(((i & 7) == 0) ? '\n' : ' ');
			}

			ss << (char)((c == '\0') ? '.' : c);
		}

		return ss.str();
	}
};

}  // chess

#endif // CHESSBOARD_H
