#include "generator.h"

namespace chess
{

bool play_move(Chessboard& a_board, Move a_move) {
	uint8_t fromIdx = get_move_from(a_move);
	uint8_t toIdx   = get_move_to(a_move);
	uint8_t special = get_move_special(a_move);
	bool isWhite = a_board.isWhite();
	int mul = isWhite ? 1 : -1;
	int teamMask = (isWhite ? 0 : PIECE_TEAM_MASK);
		
	// Increase moves since last capture
	int nextLastCapture = a_board.lastCapture + 1;
	int nextHalfMove = a_board.halfMove + 1;
	int nextLastPawn = 0;
		
	switch (special & SM_MASK) {
		case SM::NORMAL: {
			int oldFrom = a_board.pieces[fromIdx];
			int oldTo = a_board.pieces[toIdx];
				
			switch (oldFrom & 0b111) {
				case Pieces::ROOK: {
					if (isWhite) {
						if (fromIdx == CastlingFlags::WHITE_ROOK_K) {
							a_board.flags &= ~CastlingFlags::WHITE_CASTLE_K;
						}
							
						if (fromIdx == CastlingFlags::WHITE_ROOK_Q) {
							a_board.flags &= ~CastlingFlags::WHITE_CASTLE_Q;
						}
					} else {
						if (fromIdx == CastlingFlags::BLACK_ROOK_K) {
							a_board.flags &= ~CastlingFlags::BLACK_CASTLE_K;
						}
							
						if (fromIdx == CastlingFlags::BLACK_ROOK_Q) {
							a_board.flags &= ~CastlingFlags::BLACK_CASTLE_Q;
						}
					}
					break;
				}
				case Pieces::KING: {
					if (isWhite) {
						if (fromIdx == CastlingFlags::WHITE_KING) {
							a_board.flags &= ~CastlingFlags::WHITE_CASTLE_ANY;
						}
					} else {
						if (fromIdx == CastlingFlags::BLACK_KING) {
							a_board.flags &= ~CastlingFlags::BLACK_CASTLE_ANY;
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
				
			a_board.setPiece<Pieces::NONE>(fromIdx);
			a_board.setPiece(toIdx, oldFrom);
			break;
		}
			
		case SM::CASTLING: {
			if ((special & CastlingFlags::ANY_CASTLE_K) != 0) {
				a_board.setPiece<Pieces::NONE>(fromIdx + 3);
				a_board.setPiece(fromIdx + 2, Pieces::KING | teamMask);
				a_board.setPiece(fromIdx + 1, Pieces::ROOK | teamMask);
				a_board.setPiece<Pieces::NONE>(fromIdx);
				a_board.flags &= isWhite ? ~CastlingFlags::WHITE_CASTLE_ANY : ~CastlingFlags::BLACK_CASTLE_ANY;
			}
				
			if ((special & CastlingFlags::ANY_CASTLE_Q) != 0) {
				a_board.setPiece<Pieces::NONE>(fromIdx - 4);
				a_board.setPiece(fromIdx - 2, Pieces::KING | teamMask);
				a_board.setPiece(fromIdx - 1, Pieces::ROOK | teamMask);
				a_board.setPiece<Pieces::NONE>(fromIdx);
				a_board.flags &= isWhite ? ~CastlingFlags::WHITE_CASTLE_ANY : ~CastlingFlags::BLACK_CASTLE_ANY;
			}

			break;
		}
			
		case SM::EN_PASSANT: {
			int oldFrom = a_board.pieces[fromIdx];
			int remIdx = toIdx - 8 * mul; // + (isWhite ? -8 : 8);
			
			nextLastCapture = 0;
			a_board.setPiece<Pieces::NONE>(fromIdx);
			a_board.setPiece<Pieces::NONE>(remIdx);
			a_board.setPiece(toIdx, oldFrom);
			break;
		}
			
		case SM::PROMOTION: {
			int piece = (special & 0b111);
				
			switch (piece) {
				case Pieces::QUEEN:
				case Pieces::BISHOP:
				case Pieces::KNIGHT:
				case Pieces::ROOK: {
					int oldFrom = a_board.pieces[fromIdx];
					a_board.setPiece<Pieces::NONE>(fromIdx);
					a_board.setPiece(toIdx, piece | teamMask);
						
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

	if (a_board.flags != 0) {
		// Recalculate the castling flags
		if (isWhite) {
			if (toIdx == CastlingFlags::BLACK_ROOK_K) {
				a_board.flags &= ~CastlingFlags::BLACK_CASTLE_K;
			}

			if (toIdx == CastlingFlags::BLACK_ROOK_Q) {
				a_board.flags &= ~CastlingFlags::BLACK_CASTLE_Q;
			}
		} else {
			if (toIdx == CastlingFlags::WHITE_ROOK_K) {
				a_board.flags &= ~CastlingFlags::WHITE_CASTLE_K;
			}

			if (toIdx == CastlingFlags::WHITE_ROOK_Q) {
				a_board.flags &= ~CastlingFlags::WHITE_CASTLE_Q;
			}
		}
	}
		
	a_board.lastCapture = nextLastCapture;
	a_board.lastPawn = nextLastPawn;
	a_board.halfMove = nextHalfMove;
	return true;
}

bool undo_move(Chessboard& a_board, Move a_move) {
	return false;
}

}  // namespace chess
