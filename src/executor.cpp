#include "executor.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>

namespace hsh {

static std::string quote_arg(const std::string& s) {
    if (s.find_first_of(" \t\"") == std::string::npos) return s;
    std::string out = "\"";
    for (char c : s) {
        if (c == '"') out += "\\\"";
        else out.push_back(c);
    }
    out.push_back('"');
    return out;
}

static std::vector<std::string> expand_alias(
    const std::vector<std::string>& args,
    const ShellState& state) {
    if (args.empty()) return args;
    auto it = state.aliases.find(args[0]);
    if (it == state.aliases.end()) return args;
    auto expanded = tokenize(it->second);
    expanded.insert(expanded.end(), args.begin() + 1, args.end());
    return expanded;
}

int execute_command(const Command& cmd, ShellState& state) {
    if (cmd.args.empty()) return 0;
    auto args = expand_alias(cmd.args, state);

    if (is_builtin(args[0])) {
        if (!cmd.output_file.empty()) {
            std::ios::openmode mode = cmd.append_output ? std::ios::app : std::ios::trunc;
            std::ofstream fout(cmd.output_file, mode);
            if (!fout) {
                std::cerr << "hardShell: cannot open output file: " << cmd.output_file << "\n";
                return 1;
            }
            return run_builtin(args, state, fout, std::cerr);
        }
        return run_builtin(args, state, std::cout, std::cerr);
    }

    std::ostringstream os;
    for (std::size_t i = 0; i < args.size(); ++i) {
        if (i > 0) os << ' ';
        os << quote_arg(args[i]);
    }
    if (!cmd.input_file.empty()) os << " < " << quote_arg(cmd.input_file);
    if (!cmd.output_file.empty()) {
        os << (cmd.append_output ? " >> " : " > ") << quote_arg(cmd.output_file);
    }
    return std::system(os.str().c_str());
}

int execute_line(const std::string& line, ShellState& state) {
    std::vector<Command> cmds;
    try {
        cmds = parse_line(line, state.env);
    } catch (const std::exception& ex) {
        std::cerr << "parse error: " << ex.what() << "\n";
        state.last_status = 2;
        return 2;
    }

    int status = 0;
    for (const auto& cmd : cmds) {
        status = execute_command(cmd, state);
        state.last_status = status;
        if (!state.running) break;
        if (cmd.next_op == ChainOp::AndIf && status != 0) break;
    }
    return status;
}

} // namespace hsh
