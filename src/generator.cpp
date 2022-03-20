#include "generator.h"

namespace Generator {
	bool play_move(Chessboard& board, const Move m) {
		uint8_t fromIdx = get_move_from(m);
		uint8_t toIdx   = get_move_to(m);
		uint8_t special = get_move_special(m);
		bool isWhite = Board::isWhite(board);
		int mul = isWhite ? 1 : -1;
		int teamMask = (isWhite ? 0 : PIECE_TEAM_MASK);
		
		// Increase moves since last capture
		int nextLastCapture = board.lastCapture + 1;
		int nextHalfMove = board.halfMove + 1;
		int nextLastPawn = 0;
		
		switch (special & SM_MASK) {
			case SM::NORMAL: {
				int oldFrom = board.pieces[fromIdx];
				int oldTo = board.pieces[toIdx];
				
				switch (oldFrom & 0b111) {
					case Pieces::ROOK: {
						if (isWhite) {
							if (fromIdx == CastlingFlags::WHITE_ROOK_K) {
								board.flags &= ~CastlingFlags::WHITE_CASTLE_K;
							}
							
							if (fromIdx == CastlingFlags::WHITE_ROOK_Q) {
								board.flags &= ~CastlingFlags::WHITE_CASTLE_Q;
							}
						} else {
							if (fromIdx == CastlingFlags::BLACK_ROOK_K) {
								board.flags &= ~CastlingFlags::BLACK_CASTLE_K;
							}
							
							if (fromIdx == CastlingFlags::BLACK_ROOK_Q) {
								board.flags &= ~CastlingFlags::BLACK_CASTLE_Q;
							}
						}
						break;
					}
					case Pieces::KING: {
						if (isWhite) {
							if (fromIdx == CastlingFlags::WHITE_KING) {
								board.flags &= ~CastlingFlags::WHITE_CASTLE_ANY;
							}
						} else {
							if (fromIdx == CastlingFlags::BLACK_KING) {
								board.flags &= ~CastlingFlags::BLACK_CASTLE_ANY;
							}
						}
						break;
					}
					case Pieces::PAWN: {
						// Only double jumps are saved
						int distance = (fromIdx - toIdx) * (fromIdx - toIdx);
						
						// Because double pawns jump two rows they will always have a distance of 256
						if (distance == 256) {
							nextLastPawn = toIdx - 8 * mul; // + (isWhite ? -8 : 8);
						}
						
						nextLastCapture = 0;
						break;
					}
				}
				
				if (oldTo != Pieces::NONE) {
					// Capture
					nextLastCapture = 0;
				}
				
				if (board.flags != 0) {
					// Recalculate the castling flags
					if (isWhite) {
						if (toIdx == CastlingFlags::BLACK_ROOK_K) {
							board.flags &= ~CastlingFlags::BLACK_CASTLE_K;
						}
						
						if (toIdx == CastlingFlags::BLACK_ROOK_Q) {
							board.flags &= ~CastlingFlags::BLACK_CASTLE_Q;
						}
					} else {
						if (toIdx == CastlingFlags::WHITE_ROOK_K) {
							board.flags &= ~CastlingFlags::WHITE_CASTLE_K;
						}
						
						if (toIdx == CastlingFlags::WHITE_ROOK_Q) {
							board.flags &= ~CastlingFlags::WHITE_CASTLE_Q;
						}
					}
				}
				
				//Board::setPiece(board, fromIdx, Pieces::NONE);
				Board::setPiece<Pieces::NONE>(board, fromIdx);
				Board::setPiece(board, toIdx, oldFrom);
				break;
			}
			
			case SM::CASTLING: {
				if ((special & CastlingFlags::ANY_CASTLE_K) != 0) {
					Board::setPiece<Pieces::NONE>(board, fromIdx + 3);
					Board::setPiece(board, fromIdx + 2, Pieces::KING | teamMask);
					Board::setPiece(board, fromIdx + 1, Pieces::ROOK | teamMask);
					Board::setPiece<Pieces::NONE>(board, fromIdx);
					board.flags &= isWhite ? ~CastlingFlags::WHITE_CASTLE_ANY : ~CastlingFlags::BLACK_CASTLE_ANY;
				}
				
				if ((special & CastlingFlags::ANY_CASTLE_Q) != 0) {
					Board::setPiece<Pieces::NONE>(board, fromIdx - 4);
					Board::setPiece(board, fromIdx - 2, Pieces::KING | teamMask);
					Board::setPiece(board, fromIdx - 1, Pieces::ROOK | teamMask);
					Board::setPiece<Pieces::NONE>(board, fromIdx);
					board.flags &= isWhite ? ~CastlingFlags::WHITE_CASTLE_ANY : ~CastlingFlags::BLACK_CASTLE_ANY;
				}

				break;
			}
			
			case SM::EN_PASSANT: {
				int oldFrom = board.pieces[fromIdx];
				int remIdx = toIdx - 8 * mul; // + (isWhite ? -8 : 8);
				
				nextLastCapture = 0;
				Board::setPiece<Pieces::NONE>(board, fromIdx);
				Board::setPiece<Pieces::NONE>(board, remIdx);
				Board::setPiece(board, toIdx, oldFrom);
				break;
			}
			
			case SM::PROMOTION: {
				int piece = (special & 0b111000) >> 3;
				
				switch (piece) {
					case Pieces::QUEEN:
					case Pieces::BISHOP:
					case Pieces::KNIGHT:
					case Pieces::ROOK: {
						int oldFrom = board.pieces[fromIdx];
						Board::setPiece<Pieces::NONE>(board, fromIdx);
						Board::setPiece(board, toIdx, piece | teamMask);
						
						if (oldFrom != 0) {
							nextLastCapture = 0;
						}
						break;
					}
					default: {
						return false;
					}
				}

				break;
			}
		}
		
		board.lastCapture = nextLastCapture;
		board.lastPawn = nextLastPawn;
		board.halfMove = nextHalfMove;
		return true;
	}

	bool undo_move(Chessboard& board, const Move m) {
		return false;
	}
}
