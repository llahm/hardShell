cmake_minimum_required(VERSION 3.16)
project(hardShell VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

add_executable(hardShell
    src/parser.cpp
    src/history.cpp
    src/builtins.cpp
    src/executor.cpp
    src/main.cpp
)

enable_testing()
add_executable(test_parser tests/test_parser.cpp src/parser.cpp)
add_test(NAME parser_tests COMMAND test_parser)

add_executable(test_builtins tests/test_builtins.cpp src/builtins.cpp src/history.cpp src/parser.cpp)
add_test(NAME builtins_tests COMMAND test_builtins)
