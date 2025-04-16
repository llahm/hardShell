# hardShell

A lightweight, modular C++17 command-line shell supporting built-in filesystem/environment commands, quotes, variable expansion, I/O redirection, command chaining, aliases, and history.

## Features
- **Built-ins:** `cd`, `pwd`, `ls`, `mkdir`, `rmdir`, `touch`, `rm`, `cp`, `mv`, `cat`, `echo`, `env`, `export`, `unset`, `alias`, `unalias`, `history`, `which`, `clear`, `help`, `exit`
- **Parsing:** single/double quotes, backslash escapes, `$VAR` / `%VAR%` expansion
- **Execution:** `>` / `>>` output redirection, `<` input redirection, `;` and `&&` chaining, external process execution

## Build
```bash
g++ -std=c++17 -O2 -Iinclude src/parser.cpp src/history.cpp src/builtins.cpp src/executor.cpp src/main.cpp -o hardShell
```
