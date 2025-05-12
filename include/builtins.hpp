#pragma once

#include "history.hpp"

#include <filesystem>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

namespace hsh {

struct ShellState {
    std::filesystem::path cwd;
    std::unordered_map<std::string, std::string> env;
    std::unordered_map<std::string, std::string> aliases;
    History history;
    bool running = true;
    int last_status = 0;

    ShellState();
};

bool is_builtin(const std::string& cmd);
int run_builtin(
    const std::vector<std::string>& args,
    ShellState& state,
    std::ostream& out,
    std::ostream& err);

} // namespace hsh
