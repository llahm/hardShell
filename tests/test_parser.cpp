#include "parser.hpp"

#include <cassert>
#include <iostream>

int main() {
    std::unordered_map<std::string, std::string> env{{"USER", "daniel"}, {"PORT", "8080"}};

    auto toks = hsh::tokenize("echo \"hello world\" 'a b' > out.txt && pwd");
    assert(toks.size() == 7);
    assert(toks[0] == "echo");
    assert(toks[1] == "hello world");
    assert(toks[2] == "a b");
    assert(toks[3] == ">");
    assert(toks[4] == "out.txt");
    assert(toks[5] == "&&");
    assert(toks[6] == "pwd");

    assert(hsh::expand_vars("hi_$USER:${PORT}", env) == "hi_daniel:8080");

    auto cmds = hsh::parse_line("echo $USER >> log.txt; ls", env);
    assert(cmds.size() == 2);
    assert(cmds[0].args[1] == "daniel");
    assert(cmds[0].output_file == "log.txt");
    assert(cmds[0].append_output);
    assert(cmds[0].next_op == hsh::ChainOp::Sequence);

    std::cout << "All parser tests passed.\n";
    return 0;
}
