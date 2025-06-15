#include "history.hpp"

#include <cassert>
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

int main() {
    hsh::History hist(3);
    hist.add("");
    hist.add("pwd");
    hist.add("pwd");
    assert(hist.entries().size() == 1);

    hist.add("ls -a");
    hist.add("cd src");
    hist.add("echo hi");
    assert(hist.entries().size() == 3);
    assert(hist.entries()[0] == "ls -a");

    auto hits = hist.search("cd");
    assert(hits.size() == 1 && hits[0] == "cd src");

    fs::path tmp = fs::temp_directory_path() / "hardshell_hist_test.txt";
    assert(hist.save_to_file(tmp.string()));

    hsh::History loaded(10);
    assert(loaded.load_from_file(tmp.string()));
    assert(loaded.entries() == hist.entries());
    fs::remove(tmp);

    std::cout << "All history tests passed.\n";
    return 0;
}
