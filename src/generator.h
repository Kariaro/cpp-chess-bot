#ifndef GENERATOR_H
#define GENERATOR_H

#include <vector>

#include "chess_util.h"
#include "chessboard.h"
#include "pieces.h"
#include "codec/fen_codec.h"
#include "piece_manager.h"


namespace chess
{

constexpr uint32_t PROMOTION_PIECES[4]{
	KNIGHT,
	BISHOP,
	QUEEN,
	ROOK,
};

namespace internal
{

template <bool White>
bool _Is_valid(Chessboard& a_board, uint8_t a_fromIdx, uint8_t a_toIdx) {
	int oldFrom = a_board.pieces[a_fromIdx];
	int oldTo = a_board.pieces[a_toIdx];

	a_board.setPiece<Pieces::NONE>(a_fromIdx);
	a_board.setPiece(a_toIdx, oldFrom);

	bool isValid = !piece_manager::internal::_Is_king_attacked<White>(a_board);

	a_board.setPiece(a_fromIdx, oldFrom);
	a_board.setPiece(a_toIdx, oldTo);

	return isValid;
}

template <bool White, int Type>
bool _Is_valid(Chessboard& a_board, Move a_move) {
	uint8_t fromIdx = get_move_from(a_move);
	uint8_t toIdx = get_move_to(a_move);
	uint8_t special = get_move_special(a_move);

	if constexpr (Type == SM::NORMAL) {
		int oldFrom = a_board.pieces[fromIdx];
		int oldTo = a_board.pieces[toIdx];

		a_board.setPiece<Pieces::NONE>(fromIdx);
		a_board.setPiece(toIdx, oldFrom);

		bool isValid = !piece_manager::internal::_Is_king_attacked<White>(a_board);

		a_board.setPiece(fromIdx, oldFrom);
		a_board.setPiece(toIdx, oldTo);

		return isValid;
	} else if constexpr (Type == SM::CASTLING) {
		if((special & CastlingFlags::ANY_CASTLE_K) != 0) {
			return !(piece_manager::internal::_Is_attacked<White>(a_board, fromIdx)
				|| piece_manager::internal::_Is_attacked<White>(a_board, fromIdx + 1)
				|| piece_manager::internal::_Is_attacked<White>(a_board, fromIdx + 2));
		}

		if((special & CastlingFlags::ANY_CASTLE_Q) != 0) {
			return !(piece_manager::internal::_Is_attacked<White>(a_board, fromIdx)
				|| piece_manager::internal::_Is_attacked<White>(a_board, fromIdx - 1)
				|| piece_manager::internal::_Is_attacked<White>(a_board, fromIdx - 2));
		}

		return false;
	} else if constexpr (Type == SM::EN_PASSANT) {
		int oldFrom = a_board.pieces[fromIdx];
		int remIdx = toIdx + (White ? -8 : 8);
		int oldRem = a_board.pieces[remIdx];
		int oldTo = a_board.pieces[toIdx];

		a_board.setPiece<Pieces::NONE>(fromIdx);
		a_board.setPiece<Pieces::NONE>(remIdx);
		a_board.setPiece(toIdx, oldFrom);

		bool isValid = !piece_manager::internal::_Is_king_attacked<White>(a_board);

		a_board.setPiece(fromIdx, oldFrom);
		a_board.setPiece(remIdx, oldRem);
		a_board.setPiece(toIdx, oldTo);

		return isValid;
	} else if constexpr (Type == SM::PROMOTION) {
		int oldFrom = a_board.pieces[fromIdx];
		int oldTo = a_board.pieces[toIdx];

		a_board.setPiece<Pieces::NONE>(fromIdx);
		// We do not need this piece to have the correct value here because it would not change the outcome
		a_board.setPiece(toIdx, oldFrom);

		bool isValid = !piece_manager::internal::_Is_king_attacked<White>(a_board);

		a_board.setPiece(fromIdx, oldFrom);
		a_board.setPiece(toIdx, oldTo);

		return isValid;
	}

	return false;
}

template <bool White>
Move* _Generate_valid_moves(Chessboard& a_board, Move* a_moves) {
	uint64_t mask;
	if constexpr (White) {
		mask = a_board.whiteMask;
	} else {
		mask = a_board.blackMask;
	}

	bool is_attacked = piece_manager::internal::_Is_king_attacked<White>(a_board);

	// If the king is attacked all pieces are pinned
	uint64_t pinned_pieces = 0xffffffffffffffffull;
	if(!is_attacked) {
		pinned_pieces = piece_manager::internal::_Get_attack_square<White>(a_board);
	}

	// If the king is not attacked only pieces the king can see can give check
	while (mask != 0) {
		uint64_t pick = chess::lowestOneBit(mask);
		mask &= ~pick;
		uint8_t idx = chess::numberOfTrailingZeros(pick);

		int piece = a_board.pieces[idx];
		uint64_t moveBits = piece_manager::piece_move(a_board, piece, idx);

		bool bypassValidCheck = (pick & pinned_pieces) == 0;

		while (moveBits != 0) {
			uint64_t move_bit = chess::lowestOneBit(moveBits);
			moveBits &= ~move_bit;
			uint8_t move_idx = chess::numberOfTrailingZeros(move_bit);

			// Only pieces that lay on an attacking position towards the king needs to be checked
			if(bypassValidCheck || _Is_valid<White>(a_board, idx, move_idx)) {
				*(a_moves++) = create_move(idx, move_idx, 0, true);
			}
		}

		int pieceSq = piece & 0b111;
		if(pieceSq == Pieces::PAWN || pieceSq == Pieces::KING) {
			uint8_t special = (uint8_t)piece_manager::special_piece_move(a_board, piece, idx);
			int type = special & SM_MASK;
			if(type == SM::CASTLING) {
				// Split the castling moves up into multiple moves
				uint8_t specialFlag;
				if((specialFlag = (special & CastlingFlags::ANY_CASTLE_K)) != 0) {
					Move move = create_move(idx, (uint8_t)(idx + 2), (uint8_t)(SM::CASTLING | specialFlag), true);
					if(bypassValidCheck || _Is_valid<White, SM::CASTLING>(a_board, move)) {
						*(a_moves++) = move;
					}
				}
				if((specialFlag = (special & CastlingFlags::ANY_CASTLE_Q)) != 0) {
					Move move = create_move(idx, (uint8_t)(idx - 2), (uint8_t)(SM::CASTLING | specialFlag), true);
					if(bypassValidCheck || _Is_valid<White, SM::CASTLING>(a_board, move)) {
						*(a_moves++) = move;
					}
				}

			} else if(type == SM::EN_PASSANT) {
				Move move = create_move(idx, (uint8_t)(special & 0b111111), special, true);
				if(bypassValidCheck || _Is_valid<White, SM::EN_PASSANT>(a_board, move)) {
					*(a_moves++) = move;
				}

			} else if(type == SM::PROMOTION) {
				// Split promotion into multiple moves
				uint8_t toIdx = (uint8_t)(idx + (White ? 8 : -8));
				uint8_t specialFlag;
					
				if((specialFlag = (special & Promotion::LEFT)) != 0) {
					Move move = create_move(idx, (uint8_t)(toIdx - 1), (uint8_t)(SM::PROMOTION | specialFlag), true);

					if(bypassValidCheck || _Is_valid<White, SM::PROMOTION>(a_board, move)) {
						for(uint32_t promotionPiece : PROMOTION_PIECES) {
							*(a_moves++) = create_move(idx, (uint8_t)(toIdx - 1), (uint8_t)(SM::PROMOTION | promotionPiece), true);
						}
					}
				}
				if((specialFlag = (special & Promotion::MIDDLE)) != 0) {
					Move move = create_move(idx, (uint8_t)(toIdx), (uint8_t)(SM::PROMOTION | specialFlag), true);

					if(bypassValidCheck || _Is_valid<White, SM::PROMOTION>(a_board, move)) {
						for(uint32_t promotionPiece : PROMOTION_PIECES) {
							*(a_moves++) = create_move(idx, (uint8_t)(toIdx), (uint8_t)(SM::PROMOTION | promotionPiece), true);
						}
					}
				}
				if((specialFlag = (special & Promotion::RIGHT)) != 0) {
					Move move = create_move(idx, (uint8_t)(toIdx + 1), (uint8_t)(SM::PROMOTION | specialFlag), true);

					if(bypassValidCheck || _Is_valid<White, SM::PROMOTION>(a_board, move)) {
						for(uint32_t promotionPiece : PROMOTION_PIECES) {
							*(a_moves++) = create_move(idx, (uint8_t)(toIdx + 1), (uint8_t)(SM::PROMOTION | promotionPiece), true);
						}
					}
				}
			}
		}
	}

	return a_moves;
}

template <bool White>
Move* _Generate_valid_quiesce_moves(Chessboard& a_board, Move* a_moves)
{
	uint64_t mask;
	if constexpr (White)
	{
		mask = a_board.whiteMask;
	}
	else
	{
		mask = a_board.blackMask;
	}

	bool is_attacked = piece_manager::internal::_Is_king_attacked<White>(a_board);

	// If the king is attacked all pieces are pinned
	uint64_t pinned_pieces = 0xffffffffffffffffull;
	if(!is_attacked)
	{
		pinned_pieces = piece_manager::internal::_Get_attack_square<White>(a_board);
	}

	// If the king is not attacked only pieces the king can see can give check
	while(mask != 0)
	{
		uint64_t pick = chess::lowestOneBit(mask);
		mask &= ~pick;
		uint8_t idx = chess::numberOfTrailingZeros(pick);

		int piece = a_board.pieces[idx];
		uint64_t moveBits = piece_manager::piece_move(a_board, piece, idx);

		bool bypassValidCheck = (pick & pinned_pieces) == 0;

		while(moveBits != 0)
		{
			uint64_t move_bit = chess::lowestOneBit(moveBits);
			moveBits &= ~move_bit;
			uint8_t move_idx = chess::numberOfTrailingZeros(move_bit);

			// Only pieces that lay on an attacking position towards the king needs to be checked
			if(a_board.pieces[move_idx] != 0 && (bypassValidCheck || _Is_valid<White>(a_board, idx, move_idx)))
			{
				*(a_moves++) = create_move(idx, move_idx, 0, true);
			}
		}

		int pieceSq = piece & 0b111;
		if(pieceSq == Pieces::PAWN || pieceSq == Pieces::KING)
		{
			uint8_t special = (uint8_t)piece_manager::special_piece_move(a_board, piece, idx);
			int type = special & SM_MASK;
			if(type == SM::CASTLING)
			{
				// Split the castling moves up into multiple moves
				uint8_t specialFlag;
				if((specialFlag = (special & CastlingFlags::ANY_CASTLE_K)) != 0)
				{
					Move move = create_move(idx, (uint8_t)(idx + 2), (uint8_t)(SM::CASTLING | specialFlag), true);
					if(bypassValidCheck || _Is_valid<White, SM::CASTLING>(a_board, move))
					{
						*(a_moves++) = move;
					}
				}
				if((specialFlag = (special & CastlingFlags::ANY_CASTLE_Q)) != 0)
				{
					Move move = create_move(idx, (uint8_t)(idx - 2), (uint8_t)(SM::CASTLING | specialFlag), true);
					if(bypassValidCheck || _Is_valid<White, SM::CASTLING>(a_board, move))
					{
						*(a_moves++) = move;
					}
				}
			}
			else if(type == SM::EN_PASSANT)
			{
				Move move = create_move(idx, (uint8_t)(special & 0b111111), special, true);
				if(bypassValidCheck || _Is_valid<White, SM::EN_PASSANT>(a_board, move))
				{
					*(a_moves++) = move;
				}
			}
			else if(type == SM::PROMOTION)
			{
				// Split promotion into multiple moves
				uint8_t toIdx = (uint8_t)(idx + (White ? 8 : -8));
				uint8_t specialFlag;

				if((specialFlag = (special & Promotion::LEFT)) != 0) {
					Move move = create_move(idx, (uint8_t)(toIdx - 1), (uint8_t)(SM::PROMOTION | specialFlag), true);

					if(bypassValidCheck || _Is_valid<White, SM::PROMOTION>(a_board, move))
					{
						for(uint32_t promotionPiece : PROMOTION_PIECES)
						{
							*(a_moves++) = create_move(idx, (uint8_t)(toIdx - 1), (uint8_t)(SM::PROMOTION | promotionPiece), true);
						}
					}
				}
				if((specialFlag = (special & Promotion::MIDDLE)) != 0)
				{
					Move move = create_move(idx, (uint8_t)(toIdx), (uint8_t)(SM::PROMOTION | specialFlag), true);

					if(bypassValidCheck || _Is_valid<White, SM::PROMOTION>(a_board, move))
					{
						for(uint32_t promotionPiece : PROMOTION_PIECES)
						{
							*(a_moves++) = create_move(idx, (uint8_t)(toIdx), (uint8_t)(SM::PROMOTION | promotionPiece), true);
						}
					}
				}
				if((specialFlag = (special & Promotion::RIGHT)) != 0)
				{
					Move move = create_move(idx, (uint8_t)(toIdx + 1), (uint8_t)(SM::PROMOTION | specialFlag), true);

					if(bypassValidCheck || _Is_valid<White, SM::PROMOTION>(a_board, move))
					{
						for(uint32_t promotionPiece : PROMOTION_PIECES)
						{
							*(a_moves++) = create_move(idx, (uint8_t)(toIdx + 1), (uint8_t)(SM::PROMOTION | promotionPiece), true);
						}
					}
				}
			}
		}
	}

	return a_moves;
}

}  // namespace internal

_Inline std::vector<Move> generate_valid_moves(Chessboard& a_board)
{
	Move moves[MAX_MOVES];
	Move* last = a_board.isWhite()
		? internal::_Generate_valid_moves<WHITE>(a_board, moves)
		: internal::_Generate_valid_moves<BLACK>(a_board, moves);

	std::vector<Move> vector_moves;
	vector_moves.assign(moves, last);
	return vector_moves;
}

_Inline std::vector<Move> generate_valid_quiesce_moves(Chessboard& a_board) {
	Move moves[MAX_MOVES];
	Move* last = a_board.isWhite()
		? internal::_Generate_valid_quiesce_moves<WHITE>(a_board, moves)
		: internal::_Generate_valid_quiesce_moves<BLACK>(a_board, moves);

	std::vector<Move> vector_moves;
	vector_moves.assign(moves, last);
	return vector_moves;
}

bool play_move(Chessboard& a_board, Move a_move);
bool undo_move(Chessboard& a_board, Move a_move);

}  // namespace chess

#endif // GENERATOR_H
