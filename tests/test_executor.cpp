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

    assert(hsh::execute_line("export NAME=hardShell", state) == 0);
    std::string cmd = "echo hello $NAME > \"" + tmp.string() + "\"";
    assert(hsh::execute_line(cmd, state) == 0);

    std::ifstream in(tmp);
    std::string line;
    std::getline(in, line);
    in.close();
    assert(line == "hello hardShell");

    std::string append_cmd = "echo line2 >> \"" + tmp.string() + "\"";
    assert(hsh::execute_line(append_cmd, state) == 0);

    std::ifstream in2(tmp);
    std::string l1, l2;
    std::getline(in2, l1);
    std::getline(in2, l2);
    in2.close();
    assert(l1 == "hello hardShell" && l2 == "line2");
    fs::remove(tmp);

    std::cout << "All executor tests passed.\n";
    return 0;
}
