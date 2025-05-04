#include "parser.hpp"

#include <cctype>
#include <cstdlib>
#include <stdexcept>

namespace hsh {

std::vector<std::string> tokenize(const std::string& line) {
    std::vector<std::string> tokens;
    std::string current;
    bool in_single = false;
    bool in_double = false;
    bool has_token = false;

    auto flush = [&]() {
        if (has_token) {
            tokens.push_back(current);
            current.clear();
            has_token = false;
        }
    };

    for (std::size_t i = 0; i < line.size(); ++i) {
        char ch = line[i];

        if (in_single) {
            if (ch == '\'') {
                in_single = false;
            } else {
                current.push_back(ch);
            }
            has_token = true;
            continue;
        }

        if (in_double) {
            if (ch == '"') {
                in_double = false;
            } else if (ch == '\\' && i + 1 < line.size()) {
                char nxt = line[i + 1];
                if (nxt == '"' || nxt == '\\' || nxt == '$') {
                    current.push_back(nxt);
                    ++i;
                } else {
                    current.push_back(ch);
                }
            } else {
                current.push_back(ch);
            }
            has_token = true;
            continue;
        }

        if (std::isspace(static_cast<unsigned char>(ch))) {
            flush();
            continue;
        }

        if (ch == '\'') {
            in_single = true;
            has_token = true;
            continue;
        }

        if (ch == '"') {
            in_double = true;
            has_token = true;
            continue;
        }

        if (ch == '\\' && i + 1 < line.size()) {
            current.push_back(line[++i]);
            has_token = true;
            continue;
        }

        if (ch == ';' || ch == '<') {
            flush();
            tokens.emplace_back(1, ch);
            continue;
        }

        if (ch == '>') {
            flush();
            if (i + 1 < line.size() && line[i + 1] == '>') {
                tokens.emplace_back(">>");
                ++i;
            } else {
                tokens.emplace_back(">");
            }
            continue;
        }

        if (ch == '&' && i + 1 < line.size() && line[i + 1] == '&') {
            flush();
            tokens.emplace_back("&&");
            ++i;
            continue;
        }

        current.push_back(ch);
        has_token = true;
    }

    if (in_single || in_double) {
        throw std::runtime_error("Unterminated quote in command line");
    }

    flush();
    return tokens;
}

static std::string lookup_var(
    const std::string& name,
    const std::unordered_map<std::string, std::string>& env) {
    auto it = env.find(name);
    if (it != env.end()) {
        return it->second;
    }
    const char* sys = std::getenv(name.c_str());
    return sys ? std::string(sys) : std::string();
}

std::string expand_vars(
    const std::string& token,
    const std::unordered_map<std::string, std::string>& env) {
    std::string out;
    for (std::size_t i = 0; i < token.size(); ++i) {
        if (token[i] == '$' && i + 1 < token.size()) {
            if (token[i + 1] == '{') {
                std::size_t end = token.find('}', i + 2);
                if (end != std::string::npos) {
                    out += lookup_var(token.substr(i + 2, end - (i + 2)), env);
                    i = end;
                    continue;
                }
            } else if (std::isalnum(static_cast<unsigned char>(token[i + 1])) || token[i + 1] == '_') {
                std::size_t j = i + 1;
                while (j < token.size() &&
                       (std::isalnum(static_cast<unsigned char>(token[j])) || token[j] == '_')) {
                    ++j;
                }
                out += lookup_var(token.substr(i + 1, j - (i + 1)), env);
                i = j - 1;
                continue;
            }
        }
        out.push_back(token[i]);
    }
    return out;
}

std::vector<Command> parse_line(
    const std::string& line,
    const std::unordered_map<std::string, std::string>& env) {
    auto tokens = tokenize(line);
    std::vector<Command> commands;
    Command current;

    for (std::size_t i = 0; i < tokens.size(); ++i) {
        const std::string& tok = tokens[i];

        if (tok == ";" || tok == "&&") {
            if (!current.args.empty()) {
                current.next_op = (tok == ";") ? ChainOp::Sequence : ChainOp::AndIf;
                commands.push_back(current);
                current = Command{};
            }
            continue;
        }

        if (tok == ">" || tok == ">>") {
            if (i + 1 >= tokens.size()) {
                throw std::runtime_error("Missing output file after redirection");
            }
            current.output_file = expand_vars(tokens[++i], env);
            current.append_output = (tok == ">>");
            continue;
        }

        if (tok == "<") {
            if (i + 1 >= tokens.size()) {
                throw std::runtime_error("Missing input file after '<'");
            }
            current.input_file = expand_vars(tokens[++i], env);
            continue;
        }

        current.args.push_back(expand_vars(tok, env));
    }

    if (!current.args.empty()) {
        commands.push_back(current);
    }

    return commands;
}

} // namespace hsh
