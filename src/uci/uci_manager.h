#ifndef UCI_MANAGER_H
#define UCI_MANAGER_H

#include <string>
#include "../analyser/chess_analyser.h"

class UciManager {
public:
	UciManager(
		const std::string& a_author,
		const std::string& a_name,
		ChessAnalyser* a_analyser);

	/// Process a uci command
	/// @return `false` if the command was not processed
	bool process_command(std::string a_command);

	/// Process std::cin until the process is closed
	void run();

	/// Returns if this manager is active
	bool running();
private:
	void print_perft(int a_depth);
	bool process_go(std::string a_command);
	bool process_position_moves(std::string a_command);
	bool process_position(std::string a_command);
	bool process_setoption(std::string a_command);
	bool process_debug_command(std::string a_command);

	std::string m_author;
	std::string m_name;
	ChessAnalyser* m_analyser;
	ChessAnalysis  m_analysis;
	bool m_running;
};

#endif // UCI_MANAGER_H
