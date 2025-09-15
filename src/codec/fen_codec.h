#ifndef FEN_CODEC_H
#define FEN_CODEC_H

#include <string>
#include "../chessboard.h"

namespace chess::codec::fen
{

enum Status
{
    FEN_CODEC_SUCCESSFUL = 0,
    FEN_CODEC_INVALID_FILE = 1,
    FEN_CODEC_INVALID_CHARACTER = 2,
    FEN_CODEC_INVALID_FILE_OOB = 3,
    FEN_CODEC_INVALID_RANK_OOB = 4,
    FEN_CODEC_INVALID_BOARD = 5,
    FEN_CODEC_INVALID_TURN = 6,
    FEN_CODEC_INVALID_FORMAT = 7,
};

constexpr std::string_view startFEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

Status import_fen(Chessboard& a_board, std::string a_text, int& a_matched_chars);
Status import_fen(Chessboard& a_board, std::string a_text);
std::string export_fen(Chessboard& board);

}  // namespace chess::codec::fen

#endif // FEN_CODEC_H
