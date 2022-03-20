#ifndef GENERATOR_H
#define GENERATOR_H

#include <vector>
#include "utils_type.h"
#include "utils.h"
#include "chessboard.h"
#include "codec/fen_codec.h"
#include "serial.h"
#include "pieces.h"
#include "piece_manager.h"

//#define while_bits(a, b)\
//	for(uint64_t _ ## a ## _pick; a != 0;)\
//	for(uint32_t b; a != 0; _ ## a ## _pick = Utils::lowestOneBit(a), a &= ~_ ## a ## _pick, b = Utils::numberOfTrailingZeros(_ ## a ## _pick))

const uint32_t PROMOTION_PIECES[4] {
	KNIGHT,
	BISHOP,
	QUEEN,
	ROOK,
};

namespace Generator {
	template <bool White>
	bool _Is_valid(Chessboard& board, uint8_t fromIdx, uint8_t toIdx) {
		int oldFrom = board.pieces[fromIdx];
		int oldTo = board.pieces[toIdx];

		Board::setPiece<Pieces::NONE>(board, fromIdx);
		Board::setPiece(board, toIdx, oldFrom);

		bool isValid = !PieceManager::_Is_king_attacked<White>(board);

		Board::setPiece(board, fromIdx, oldFrom);
		Board::setPiece(board, toIdx, oldTo);

		return isValid;
	}

	template <bool White, int Type>
	bool _Is_valid(Chessboard& board, const Move m) {
		uint8_t fromIdx = get_move_from(m);
		uint8_t toIdx = get_move_to(m);
		uint8_t special = get_move_special(m);

		if constexpr (Type == SM::NORMAL) {
			int oldFrom = board.pieces[fromIdx];
			int oldTo = board.pieces[toIdx];

			Board::setPiece<Pieces::NONE>(board, fromIdx);
			Board::setPiece(board, toIdx, oldFrom);

			bool isValid = !PieceManager::_Is_king_attacked<White>(board);

			Board::setPiece(board, fromIdx, oldFrom);
			Board::setPiece(board, toIdx, oldTo);

			return isValid;
		} else if constexpr (Type == SM::CASTLING) {
			if ((special & CastlingFlags::ANY_CASTLE_K) != 0) {
				return !(PieceManager::_Is_attacked<White>(board, fromIdx)
					|| PieceManager::_Is_attacked<White>(board, fromIdx + 1)
					|| PieceManager::_Is_attacked<White>(board, fromIdx + 2));
			}

			if ((special & CastlingFlags::ANY_CASTLE_Q) != 0) {
				return !(PieceManager::_Is_attacked<White>(board, fromIdx)
					|| PieceManager::_Is_attacked<White>(board, fromIdx - 1)
					|| PieceManager::_Is_attacked<White>(board, fromIdx - 2));
			}

			return false;
		} else if constexpr (Type == SM::EN_PASSANT) {
			int oldFrom = board.pieces[fromIdx];
			int remIdx = toIdx + (White ? -8 : 8);
			int oldRem = board.pieces[remIdx];
			int oldTo = board.pieces[toIdx];

			Board::setPiece<Pieces::NONE>(board, fromIdx);
			Board::setPiece<Pieces::NONE>(board, remIdx);
			Board::setPiece(board, toIdx, oldFrom);

			bool isValid = !PieceManager::_Is_king_attacked<White>(board);

			Board::setPiece(board, fromIdx, oldFrom);
			Board::setPiece(board, remIdx, oldRem);
			Board::setPiece(board, toIdx, oldTo);

			return isValid;
		} else if constexpr (Type == SM::PROMOTION) {
			int oldFrom = board.pieces[fromIdx];
			int oldTo = board.pieces[toIdx];

			Board::setPiece<Pieces::NONE>(board, fromIdx);
			// We do not need this piece to have the correct value here because it would not change the outcome
			Board::setPiece(board, toIdx, oldFrom);

			bool isValid = !PieceManager::_Is_king_attacked<White>(board);

			Board::setPiece(board, fromIdx, oldFrom);
			Board::setPiece(board, toIdx, oldTo);

			return isValid;
		}

		return false;
	}

	template <bool White>
	Move* _Generate_valid_moves(Chessboard& board, Move* moves) {
		uint64_t mask;
		if constexpr (White) {
			mask = board.whiteMask;
		} else {
			mask = board.blackMask;
		}

		bool is_attacked = PieceManager::_Is_king_attacked<White>(board);

		// If the king is attacked all pieces are pinned
		uint64_t pinned_pieces = 0xffffffffffffffffull;
		if (!is_attacked) {
			pinned_pieces = PieceManager::_Get_attack_square<White>(board);
		}

		// If the king is not attacked only pieces the king can see can give check
		while (mask != 0) {
			uint64_t pick = Utils::lowestOneBit(mask);
			mask &= ~pick;
			uint8_t idx = Utils::numberOfTrailingZeros(pick);

			int piece = board.pieces[idx];
			uint64_t moveBits = PieceManager::piece_move(board, piece, idx);

			bool bypassValidCheck = (pick & pinned_pieces) == 0;

			while (moveBits != 0) {
				uint64_t move_bit = Utils::lowestOneBit(moveBits);
				moveBits &= ~move_bit;
				uint8_t move_idx = Utils::numberOfTrailingZeros(move_bit);

				// Only pieces that lay on an attacking position towards the king needs to be checked
				if (bypassValidCheck || _Is_valid<White>(board, idx, move_idx)) {
					*(moves++) = create_move(idx, move_idx, 0, true);
				}
			}

			int pieceSq = piece & 0b111;
			if (pieceSq == Pieces::PAWN || pieceSq == Pieces::KING) {
				uint8_t special = (uint8_t)PieceManager::special_piece_move(board, piece, idx);
				int type = special & SM_MASK;
				if (type == SM::CASTLING) {
					// Split the castling moves up into multiple moves
					uint8_t specialFlag;
					if ((specialFlag = (special & CastlingFlags::ANY_CASTLE_K)) != 0) {
						Move move = create_move(idx, (uint8_t)(idx + 2), (uint8_t)(SM::CASTLING | specialFlag), true);
						if (bypassValidCheck || _Is_valid<White, SM::CASTLING>(board, move)) {
							*(moves++) = move;
						}
					}
					if ((specialFlag = (special & CastlingFlags::ANY_CASTLE_Q)) != 0) {
						Move move = create_move(idx, (uint8_t)(idx - 2), (uint8_t)(SM::CASTLING | specialFlag), true);
						if (bypassValidCheck || _Is_valid<White, SM::CASTLING>(board, move)) {
							*(moves++) = move;
						}
					}

				} else if (type == SM::EN_PASSANT) {
					Move move = create_move(idx, (uint8_t)(special & 0b111111), special, true);
					if (bypassValidCheck || _Is_valid<White, SM::EN_PASSANT>(board, move)) {
						*(moves++) = move;
					}

				} else if (type == SM::PROMOTION) {
					// Split promotion into multiple moves
					uint8_t toIdx = (uint8_t)(idx + (White ? 8 : -8));
					uint8_t specialFlag;
					
					if ((specialFlag = (special & Promotion::LEFT)) != 0) {
						Move move = create_move(idx, (uint8_t)(toIdx - 1), (uint8_t)(SM::PROMOTION | specialFlag), true);

						if (bypassValidCheck || _Is_valid<White, SM::PROMOTION>(board, move)) {
							for (uint32_t promotionPiece : PROMOTION_PIECES) {
								*(moves++) = create_move(idx, (uint8_t)(toIdx - 1), (uint8_t)(SM::PROMOTION | promotionPiece << 3 | specialFlag), true);
							}
						}
					}
					if ((specialFlag = (special & Promotion::MIDDLE)) != 0) {
						Move move = create_move(idx, (uint8_t)(toIdx), (uint8_t)(SM::PROMOTION | specialFlag), true);

						if (bypassValidCheck || _Is_valid<White, SM::PROMOTION>(board, move)) {
							for (uint32_t promotionPiece : PROMOTION_PIECES) {
								*(moves++) = create_move(idx, (uint8_t)(toIdx), (uint8_t)(SM::PROMOTION | promotionPiece << 3 | specialFlag), true);
							}
						}
					}
					if ((specialFlag = (special & Promotion::RIGHT)) != 0) {
						Move move = create_move(idx, (uint8_t)(toIdx + 1), (uint8_t)(SM::PROMOTION | specialFlag), true);

						if (bypassValidCheck || _Is_valid<White, SM::PROMOTION>(board, move)) {
							for (uint32_t promotionPiece : PROMOTION_PIECES) {
								*(moves++) = create_move(idx, (uint8_t)(toIdx + 1), (uint8_t)(SM::PROMOTION | promotionPiece << 3 | specialFlag), true);
							}
						}
					}
				}
			}
		}

		return moves;
	}

	template <bool White>
	Move* _Generate_valid_quiesce_moves(Chessboard& board, Move* moves) {
		uint64_t mask;
		if constexpr (White) {
			mask = board.whiteMask;
		} else {
			mask = board.blackMask;
		}

		bool is_attacked = PieceManager::_Is_king_attacked<White>(board);

		// If the king is attacked all pieces are pinned
		uint64_t pinned_pieces = 0xffffffffffffffffull;
		if (!is_attacked) {
			pinned_pieces = PieceManager::_Get_attack_square<White>(board);
		}

		// If the king is not attacked only pieces the king can see can give check
		while (mask != 0) {
			uint64_t pick = Utils::lowestOneBit(mask);
			mask &= ~pick;
			uint8_t idx = Utils::numberOfTrailingZeros(pick);

			int piece = board.pieces[idx];
			uint64_t moveBits = PieceManager::piece_move(board, piece, idx);

			bool bypassValidCheck = (pick & pinned_pieces) == 0;

			while (moveBits != 0) {
				uint64_t move_bit = Utils::lowestOneBit(moveBits);
				moveBits &= ~move_bit;
				uint8_t move_idx = Utils::numberOfTrailingZeros(move_bit);

				// Only pieces that lay on an attacking position towards the king needs to be checked
				if (board.pieces[move_idx] != 0 && (bypassValidCheck || _Is_valid<White>(board, idx, move_idx))) {
					*(moves++) = create_move(idx, move_idx, 0, true);
				}
			}

			int pieceSq = piece & 0b111;
			if (pieceSq == Pieces::PAWN || pieceSq == Pieces::KING) {
				uint8_t special = (uint8_t)PieceManager::special_piece_move(board, piece, idx);
				int type = special & SM_MASK;
				if (type == SM::CASTLING) {
					// Split the castling moves up into multiple moves
					uint8_t specialFlag;
					if ((specialFlag = (special & CastlingFlags::ANY_CASTLE_K)) != 0) {
						Move move = create_move(idx, (uint8_t)(idx + 2), (uint8_t)(SM::CASTLING | specialFlag), true);
						if (bypassValidCheck || _Is_valid<White, SM::CASTLING>(board, move)) {
							*(moves++) = move;
						}
					}
					if ((specialFlag = (special & CastlingFlags::ANY_CASTLE_Q)) != 0) {
						Move move = create_move(idx, (uint8_t)(idx - 2), (uint8_t)(SM::CASTLING | specialFlag), true);
						if (bypassValidCheck || _Is_valid<White, SM::CASTLING>(board, move)) {
							*(moves++) = move;
						}
					}

				} else if (type == SM::EN_PASSANT) {
					Move move = create_move(idx, (uint8_t)(special & 0b111111), special, true);
					if (bypassValidCheck || _Is_valid<White, SM::EN_PASSANT>(board, move)) {
						*(moves++) = move;
					}

				} else if (type == SM::PROMOTION) {
					// Split promotion into multiple moves
					uint8_t toIdx = (uint8_t)(idx + (White ? 8 : -8));
					uint8_t specialFlag;

					if ((specialFlag = (special & Promotion::LEFT)) != 0) {
						Move move = create_move(idx, (uint8_t)(toIdx - 1), (uint8_t)(SM::PROMOTION | specialFlag), true);

						if (bypassValidCheck || _Is_valid<White, SM::PROMOTION>(board, move)) {
							for (uint32_t promotionPiece : PROMOTION_PIECES) {
								*(moves++) = create_move(idx, (uint8_t)(toIdx - 1), (uint8_t)(SM::PROMOTION | promotionPiece << 3 | specialFlag), true);
							}
						}
					}
					if ((specialFlag = (special & Promotion::MIDDLE)) != 0) {
						Move move = create_move(idx, (uint8_t)(toIdx), (uint8_t)(SM::PROMOTION | specialFlag), true);

						if (bypassValidCheck || _Is_valid<White, SM::PROMOTION>(board, move)) {
							for (uint32_t promotionPiece : PROMOTION_PIECES) {
								*(moves++) = create_move(idx, (uint8_t)(toIdx), (uint8_t)(SM::PROMOTION | promotionPiece << 3 | specialFlag), true);
							}
						}
					}
					if ((specialFlag = (special & Promotion::RIGHT)) != 0) {
						Move move = create_move(idx, (uint8_t)(toIdx + 1), (uint8_t)(SM::PROMOTION | specialFlag), true);

						if (bypassValidCheck || _Is_valid<White, SM::PROMOTION>(board, move)) {
							for (uint32_t promotionPiece : PROMOTION_PIECES) {
								*(moves++) = create_move(idx, (uint8_t)(toIdx + 1), (uint8_t)(SM::PROMOTION | promotionPiece << 3 | specialFlag), true);
							}
						}
					}
				}
			}
		}

		return moves;
	}
}

namespace Generator {
	_Inline std::vector<Move> generate_valid_moves(Chessboard& board) {
		Move moves[MAX_MOVES];
		Move* last = Board::isWhite(board)
			? _Generate_valid_moves<WHITE>(board, moves)
			: _Generate_valid_moves<BLACK>(board, moves);

		std::vector<Move> vector_moves;
		vector_moves.assign(moves, last);
		return vector_moves;
	}

	_Inline std::vector<Move> generate_valid_quiesce_moves(Chessboard& board) {
		Move moves[MAX_MOVES];
		Move* last = Board::isWhite(board)
			? _Generate_valid_quiesce_moves<WHITE>(board, moves)
			: _Generate_valid_quiesce_moves<BLACK>(board, moves);

		std::vector<Move> vector_moves;
		vector_moves.assign(moves, last);
		return vector_moves;
	}

	bool play_move(Chessboard& board, const Move m);
	bool undo_move(Chessboard& board, const Move m);
}

#endif // GENERATOR_H
