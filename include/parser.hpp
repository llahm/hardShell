#pragma once

#include <string>
#include <unordered_map>
#include <vector>

namespace hsh {

enum class ChainOp {
    None,
    Sequence,   // ;
    AndIf       // &&
};

struct Command {
    std::vector<std::string> args;
    std::string input_file;
    std::string output_file;
    bool append_output = false;
    ChainOp next_op = ChainOp::None;
};

std::vector<std::string> tokenize(const std::string& line);
std::string expand_vars(
    const std::string& token,
    const std::unordered_map<std::string, std::string>& env);
std::vector<Command> parse_line(
    const std::string& line,
    const std::unordered_map<std::string, std::string>& env);

} // namespace hsh
