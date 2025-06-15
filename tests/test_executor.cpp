#include "executor.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

int main() {
    hsh::ShellState state;
    fs::path tmp = fs::temp_directory_path() / "hardshell_exec_out.txt";
    fs::remove(tmp);
