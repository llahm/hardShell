#pragma once

#include "builtins.hpp"
#include "parser.hpp"

#include <string>

namespace hsh {

int execute_command(const Command& cmd, ShellState& state);
int execute_line(const std::string& line, ShellState& state);

} // namespace hsh
