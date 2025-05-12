#include "builtins.hpp"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <unordered_set>

namespace fs = std::filesystem;

namespace hsh {

ShellState::ShellState() : cwd(fs::current_path()) {
    env["SHELL"] = "hardShell";
