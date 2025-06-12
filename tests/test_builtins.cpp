#include "builtins.hpp"

#include <cassert>
#include <filesystem>
#include <iostream>
#include <sstream>

namespace fs = std::filesystem;

int main() {
    hsh::ShellState state;
    std::ostringstream out;
    std::ostringstream err;
