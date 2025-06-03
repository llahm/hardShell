#include "executor.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>

namespace hsh {

static std::string quote_arg(const std::string& s) {
