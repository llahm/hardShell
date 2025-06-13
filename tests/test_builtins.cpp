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

    assert(hsh::run_builtin({"echo", "hello", "world"}, state, out, err) == 0);
    assert(out.str() == "hello world\n");

    out.str("");
    assert(hsh::run_builtin({"export", "FOO=bar"}, state, out, err) == 0);
    assert(state.env["FOO"] == "bar");

    assert(hsh::run_builtin({"alias", "ll=ls -a"}, state, out, err) == 0);
    assert(state.aliases["ll"] == "ls -a");

    fs::path tmp = fs::temp_directory_path() / "hardshell_test_dir";
    fs::remove_all(tmp);
    assert(hsh::run_builtin({"mkdir", tmp.string()}, state, out, err) == 0);
    assert(fs::exists(tmp));
    assert(hsh::run_builtin({"touch", (tmp / "a.txt").string()}, state, out, err) == 0);
    assert(fs::exists(tmp / "a.txt"));
    assert(hsh::run_builtin({"rm", "-r", tmp.string()}, state, out, err) == 0);
    assert(!fs::exists(tmp));

    std::cout << "All builtins tests passed.\n";
    return 0;
}
