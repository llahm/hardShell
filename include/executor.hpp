#pragma once

#include "builtins.hpp"
#include "parser.hpp"

#include <string>

namespace hsh {

int execute_command(const Command& cmd, ShellState& state);
