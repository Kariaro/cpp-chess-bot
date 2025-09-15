#include <iostream>

#include "uci_manager.h"
#include "../codec/fen_codec.h"
#include "../codec/str_codec.h"
#include "../generator.h"

void _Debug_options(ChessAnalyser* analyser) {
	for (UciOption* option : analyser->get_options()) {
		std::fprintf(stderr, "info string [%s] ", option->get_key().c_str());

		switch (option->get_type()) {
			case UciOptionType::CHECK: {
				auto* opt = dynamic_cast<UciOption::Check*>(option);
				std::fprintf(stderr, "[check] = %s\n", opt->get_value() ? "true" : "false");
				break;
			}
			case UciOptionType::SPIN: {
				auto* opt = dynamic_cast<UciOption::Spin*>(option);
				std::fprintf(stderr, "[spin] = %lld\n", opt->get_value());
				break;
			}
			case UciOptionType::COMBO: {
				auto* opt = dynamic_cast<UciOption::Combo*>(option);
				std::fprintf(stderr, "[combo] = %s\n", opt->get_list()[opt->get_value()].c_str());
				break;
			}
			case UciOptionType::STRING: {
				auto* opt = dynamic_cast<UciOption::String*>(option);
				std::fprintf(stderr, "[string] = %s\n", opt->get_value().c_str());
				break;
			}
			case UciOptionType::BUTTON: {
				std::fprintf(stderr, "[button]\n");
				break;
			}
			default: {
				std::fprintf(stderr, "Undefined UciOptionType ( %d )\n", (int)option->get_type());
				break;
			}
		}

		option++;
	}
}

UciManager::UciManager(
	const std::string& a_author,
	const std::string& a_name,
	ChessAnalyser* a_analyser)
	: m_author(a_author)
	, m_name(a_name)
	, m_analyser(a_analyser)
{
	m_running = true;

	// Set the default board positions
	chess::codec::fen::import_fen(m_analysis.a_board, "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 0");
}

/*
bool UciManager::process_ponderhit(std::string a_command) {
	return false;
}
*/

template <bool White>
static long goDepth(Chessboard& a_parent, int a_depth) {
	if (a_depth < 2) {
		return 1;
	}

	Chessboard board = a_parent;

	Move moves[MAX_MOVES];
	Move* first = moves;
	Move* last = chess::internal::_Generate_valid_moves<White>(board, moves);

	long count = 0;
	for (; first < last; first++) {
		Move move = *first;
		if (!chess::play_move(board, move)) {
			continue;
		}

		count += goDepth<!White>(board, a_depth - 1);
		board = a_parent;
		// chess::undo_move(board, move);
	}

	// If the vector was empty this is the bottom 
	//if (moves.size() == 0) {
	//	count = 0;
	//}

	return count;
}

template <bool White>
static long computePerft(Chessboard& a_parent, int a_depth) {
	Chessboard board = a_parent;
	auto start = std::chrono::high_resolution_clock::now();
	long totalCount = 0;
	long count;

	Move moves[MAX_MOVES];
	Move* first = moves;
	Move* last = chess::internal::_Generate_valid_moves<White>(board, moves);

	for (; first < last; first++) {
		Move move = *first;

		if (!chess::play_move(board, move)) {
			continue;
		}

		count = goDepth<!White>(board, a_depth);

		std::printf("%s: %d\n", chess::get_move_string(move).c_str(), count);

		totalCount += count;
		board = a_parent;
		//Generator::undo_move(board, move);
	}

	auto finish = std::chrono::high_resolution_clock::now();
	auto timeTook = std::chrono::duration_cast<std::chrono::nanoseconds>(finish - start).count();

	std::printf("\nTotal moves: %d\n", totalCount);
	std::printf("Moves: %d / sec\n", (long)(totalCount / (timeTook / 1000000000.0)));
	std::printf("Time: %.2f / sec\n", (timeTook / 1000000000.0));

	return totalCount;
}

static long computePerft(Chessboard parent, int depth) {
	return parent.isWhite()
		? computePerft<WHITE>(parent, depth)
		: computePerft<BLACK>(parent, depth);
}

void UciManager::print_perft(int depth) {
	computePerft(m_analysis.a_board, depth);
}

bool UciManager::process_go(std::string command) {
	// http://wbec-ridderkerk.nl/html/UCIProtocol.html
	// TODO: Implement this method
	// TODO: Implement 'searchmoves'
	// TODO: Implement 'ponder'
	// TODO: Implement 'movestogo'

	// Remove 'go'
	command = command.substr(2);

	uint64_t wtime{0xffffffffffffffffull};
	uint64_t btime{0xffffffffffffffffull};
	uint64_t winc{};
	uint64_t binc{};
	bool infinite{};

	if (command._Starts_with(" perft ")) {
		command = command.substr(7);
		uint64_t depth = 1;
		command = chess::codec::str::read_integer<uint64_t>(command, depth);
		print_perft((int)depth);
		return true;
	}

	if (command._Starts_with(" infinite")) {
		infinite = true;
		command = command.substr(9);
	}

	if (command._Starts_with(" movetime ")) {
		command = command.substr(10);
		command = chess::codec::str::read_integer<uint64_t>(command, wtime);
		btime = wtime;
	}

	if (command._Starts_with(" wtime ")) {
		command = command.substr(7);
		command = chess::codec::str::read_integer<uint64_t>(command, wtime);
	}

	if (command._Starts_with(" btime ")) {
		command = command.substr(7);
		command = chess::codec::str::read_integer<uint64_t>(command, btime);
	}

	if (command._Starts_with(" winc ")) {
		command = command.substr(6);
		command = chess::codec::str::read_integer<uint64_t>(command, winc);
	}

	if (command._Starts_with(" binc ")) {
		command = command.substr(6);
		command = chess::codec::str::read_integer<uint64_t>(command, binc);
	}

	if (!command.empty()) {
		std::fprintf(stderr, "Failed to fully parse the go command\n");
	}

	bool is_white = m_analysis.a_board.isWhite();
	uint64_t turn_inc = is_white ? winc : binc;
	uint64_t turn_time = is_white ? wtime : btime;

	if (infinite) {
		m_analysis.m_max_time = (uint32_t)(100000000);
	} else {
		m_analysis.m_max_time = (uint32_t)(turn_time > 100000 ? 10000 : ((turn_time / 10) + 1));
	}
	m_analyser->start_analysis(m_analysis);

	return true;
}

bool UciManager::process_position_moves(std::string command) {
	// std::fprintf(stderr, "Remaining: [%s]\n", command.c_str());

	while (!command.empty()) {
		size_t first_space = command.find_first_of(' ');

		std::string move_str = (first_space == -1) ? command : command.substr(0, first_space);
		if (first_space != -1) {
			command = command.substr((size_t)first_space + 1ull);
		} else {
			command = "";
		}

		// std::fprintf(stderr, "info string [%s]\n", move_str.c_str());
		bool found = false;
		std::vector<Move> moves = chess::generate_valid_moves(m_analysis.a_board);
		for (Move move : moves) {
			// std::fprintf(stderr, "info string [%s] <=> [%s]\n", move_str.c_str(), Serial::get_move_string(move).c_str());

			if (move_str == chess::get_move_string(move)) {
				found = chess::play_move(m_analysis.a_board, move);
				break;
			}
		}

		if (!found) {
			std::fprintf(stderr, "into string Could not play the move [%s]\n", move_str.c_str());
			return false;
		}
	}

	return true;
}

bool UciManager::process_position(std::string a_command) {
	if (a_command._Starts_with("position fen ")) {
		a_command = a_command.substr(13);
		int matched;
		if (codec::fen::import_fen(m_analysis.a_board, a_command, matched) != codec::fen::FEN_CODEC_SUCCESSFUL) {
			std::fprintf(stderr, "Invalid usage of 'position fen'. Invalid fen [%s]\n", a_command.c_str());
			return false;
		}

		a_command = a_command.substr(matched);
	} else if (a_command._Starts_with("position startpos")) {
		a_command = a_command.substr(17);
		int matched;
		if (codec::fen::import_fen(m_analysis.a_board, "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 0", matched) != codec::fen::FEN_CODEC_SUCCESSFUL) {
			std::fprintf(stderr, "Invalid usage of 'position fen'. Invalid fen [%s]\n", a_command.c_str());
			return false;
		}
	} else {
		std::fprintf(stderr, "Invalid usage of 'position'. Expected 'fen' or 'startpos' but got [%s]\n", a_command.c_str());
		return false;
	}

	// Check if there is more data to parse
	if (a_command.empty()) {
		return true;
	} else if (a_command[0] != ' ') {
		std::fprintf(stderr, "Invalid usage of 'position'. Expected space after fen [%s]\n", a_command.c_str());
		return false;
	}

	if (a_command._Starts_with(" moves ")) {
		a_command = a_command.substr(7);
		return process_position_moves(a_command);
	}

	return false;
}

bool UciManager::process_setoption(std::string command) {
	if (!command._Starts_with("setoption name ")) {
		std::fprintf(stderr, "Invalid usage of 'setoption' [%s]\n", command.c_str());
		return false;
	}

	// Remove the alias from the command
	command = command.substr(15);

	// Match the longest command
	UciOption* option = nullptr;
	for (UciOption* item : m_analyser->get_options()) {
		if (command._Starts_with(item->get_key()) && (option == nullptr || (item->get_key().length() > option->get_key().length()))) {
			option = item;
		}
	}

	if (option == nullptr) {
		std::fprintf(stderr, "Invalid usage of 'setoption'. The option [%s] does not exist\n", command.c_str());
		return false;
	}

	// Removed the matched name from the command
	command = command.substr(option->get_key().length());

	if (option->get_type() != UciOptionType::BUTTON) {
		if (!command._Starts_with(" value ")) {
			std::fprintf(stderr, "Invalid usage of 'setoption'. Value tag was missing\n");
			return false;
		}

		// Remove ' value ' text
		command = command.substr(7);
	}

	return m_analyser->set_option(option->get_key(), command);
}

bool UciManager::process_debug_command(std::string command) {
	if (command == "@debugoptions") {
		_Debug_options(m_analyser);
	} else if (command == "@debugboard") {
		std::fprintf(stderr, "%s\n", m_analysis.a_board.to_string().c_str());
	} else if (command == "@debugfen") {
		std::fprintf(stderr, "%s\n", codec::fen::export_fen(m_analysis.a_board).c_str());
	}

	return true;
}

bool UciManager::process_command(std::string command) {
	if (command == "uci") {
		std::printf("id name %s\n", m_name.c_str());
		std::printf("id author %s\n", m_author.c_str());

		for (UciOption* option : m_analyser->get_options()) {
			std::printf("%s\n", option->to_string().c_str());
		}

		std::printf("uciok\n");
		return true;
	} else if (command == "ucinewgame") {
		return true;
	} else if (command == "stop") {
		m_analyser->stop_analysis();
		return true;
	} else if (command == "quit") {
		m_running = false;
		return true;
	} else if (command == "isready") {
		std::printf("readyok\n");
		return true;
	}

	if (command._Starts_with("go")) { 
		return process_go(command);
	}

	if (command._Starts_with("setoption")) {
		return process_setoption(command);
	} else if (command._Starts_with("position")) {
		// TODO: calulate the hash of each board and store them to check for threefold repetition
		return process_position(command);
	} else if (command._Starts_with("@")) {
		return process_debug_command(command);
	}
	
	/*
	if (alias == "ponderhit") {
		return process_ponderhit(command);
	}
	*/

	return false;
}

void UciManager::run() {
	std::string line;
	while (m_running) {
		std::getline(std::cin, line);
		if (!process_command(line)) {
			// Invalid command
			std::fprintf(stderr, "Unknown uci command [%s]\n", line.c_str());
		}
	}
}

bool UciManager::running() {
	return m_running;
}
