#include "executor.hpp"

#include <iostream>
#include <string>

int main() {
    hsh::ShellState state;
    const std::string history_path = ".hardshell_history";
    state.history.load_from_file(history_path);

    std::cout << "hardShell v" << state.env["VERSION"] << " — type 'help' for commands, 'exit' to quit.\n";

    std::string line;
    while (state.running) {
        std::cout << "hardShell:" << state.cwd.filename().string() << "> ";
        if (!std::getline(std::cin, line)) {
            std::cout << "\n";
            break;
        }
        if (line.find_first_not_of(" \t\r\n") == std::string::npos) {
            continue;
        }
        state.history.add(line);
        hsh::execute_line(line, state);
    }

    state.history.save_to_file(history_path);
    return state.last_status;
}
