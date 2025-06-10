#include "parser.hpp"

#include <cassert>
#include <iostream>

int main() {
    std::unordered_map<std::string, std::string> env{{"USER", "daniel"}, {"PORT", "8080"}};
