#include "builtins.hpp"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <unordered_set>

namespace fs = std::filesystem;

namespace hsh {

ShellState::ShellState() : cwd(fs::current_path()) {
    env["SHELL"] = "hardShell";
    env["VERSION"] = "0.1.0";
}

bool is_builtin(const std::string& cmd) {
    static const std::unordered_set<std::string> kBuiltins{
        "cd", "pwd", "ls", "dir", "mkdir", "rmdir", "touch", "rm",
        "cp", "mv", "cat", "echo", "env", "export", "set", "unset",
        "alias", "unalias", "history", "which", "clear", "help", "exit", "quit"
    };
    return kBuiltins.count(cmd) > 0;
}

static fs::path resolve_path(const ShellState& state, const std::string& raw) {
    fs::path p(raw);
    return p.is_absolute() ? p : (state.cwd / p);
}

static int cmd_cd(const std::vector<std::string>& args, ShellState& state, std::ostream& err) {
    fs::path target;
    if (args.size() < 2) {
        const char* home = std::getenv("USERPROFILE");
        if (!home) home = std::getenv("HOME");
        target = home ? fs::path(home) : state.cwd;
    } else {
        target = resolve_path(state, args[1]);
    }
    std::error_code ec;
    fs::path canonical = fs::weakly_canonical(target, ec);
    if (ec || !fs::exists(canonical, ec) || !fs::is_directory(canonical, ec)) {
        err << "cd: no such directory: " << target.string() << "\n";
        return 1;
    }
    state.cwd = canonical;
    fs::current_path(canonical, ec);
    return 0;
}

static int cmd_ls(const std::vector<std::string>& args, const ShellState& state, std::ostream& out, std::ostream& err) {
    bool show_all = false;
    std::string raw_path;
    for (std::size_t i = 1; i < args.size(); ++i) {
        if (args[i] == "-a" || args[i] == "-la" || args[i] == "-al") {
            show_all = true;
        } else {
            raw_path = args[i];
        }
    }
    fs::path target = raw_path.empty() ? state.cwd : resolve_path(state, raw_path);
    std::error_code ec;
    if (!fs::exists(target, ec)) {
        err << "ls: cannot access '" << target.string() << "'\n";
        return 1;
    }
    if (!fs::is_directory(target, ec)) {
        out << target.filename().string() << "\n";
        return 0;
    }
    std::vector<fs::directory_entry> entries;
    for (const auto& entry : fs::directory_iterator(target, ec)) {
        std::string name = entry.path().filename().string();
        if (!show_all && !name.empty() && name[0] == '.') continue;
        entries.push_back(entry);
    }
    std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) {
        return a.path().filename().string() < b.path().filename().string();
    });
    for (const auto& entry : entries) {
        std::string name = entry.path().filename().string();
        if (entry.is_directory(ec)) name += "/";
        out << name << "\n";
    }
    return 0;
}

static int cmd_mkdir(const std::vector<std::string>& args, const ShellState& state, std::ostream& err) {
    if (args.size() < 2) {
        err << "mkdir: missing operand\n";
        return 1;
    }
    std::error_code ec;
    for (std::size_t i = 1; i < args.size(); ++i) {
        if (!fs::create_directories(resolve_path(state, args[i]), ec) && ec) {
            err << "mkdir: failed for '" << args[i] << "': " << ec.message() << "\n";
            return 1;
        }
    }
    return 0;
}

static int cmd_touch(const std::vector<std::string>& args, const ShellState& state, std::ostream& err) {
    if (args.size() < 2) {
        err << "touch: missing file operand\n";
        return 1;
    }
    for (std::size_t i = 1; i < args.size(); ++i) {
        fs::path p = resolve_path(state, args[i]);
        std::ofstream f(p, std::ios::app);
        if (!f) {
            err << "touch: cannot create '" << args[i] << "'\n";
            return 1;
        }
    }
    return 0;
}

static int cmd_rm(const std::vector<std::string>& args, const ShellState& state, std::ostream& err) {
    bool recursive = false;
    std::vector<std::string> targets;
    for (std::size_t i = 1; i < args.size(); ++i) {
        if (args[i] == "-r" || args[i] == "-rf") recursive = true;
        else targets.push_back(args[i]);
    }
    if (targets.empty()) {
        err << "rm: missing operand\n";
        return 1;
    }
    std::error_code ec;
    for (const auto& t : targets) {
        fs::path p = resolve_path(state, t);
        if (!fs::exists(p, ec)) {
            err << "rm: cannot remove '" << t << "': no such file or directory\n";
            return 1;
        }
        if (recursive) fs::remove_all(p, ec);
        else fs::remove(p, ec);
        if (ec) {
            err << "rm: failed for '" << t << "': " << ec.message() << "\n";
            return 1;
        }
    }
    return 0;
}

static int cmd_cp_or_mv(const std::vector<std::string>& args, const ShellState& state, std::ostream& err, bool move) {
    const char* name = move ? "mv" : "cp";
    if (args.size() < 3) {
        err << name << ": missing source or destination\n";
        return 1;
    }
    fs::path src = resolve_path(state, args[1]);
    fs::path dst = resolve_path(state, args[2]);
    std::error_code ec;
    if (!fs::exists(src, ec)) {
        err << name << ": cannot stat '" << args[1] << "'\n";
        return 1;
    }
    if (fs::is_directory(dst, ec)) {
        dst /= src.filename();
    }
    if (move) {
        fs::rename(src, dst, ec);
    } else {
        fs::copy(src, dst, fs::copy_options::overwrite_existing | fs::copy_options::recursive, ec);
    }
    if (ec) {
        err << name << ": " << ec.message() << "\n";
        return 1;
    }
    return 0;
}

static int cmd_cat(const std::vector<std::string>& args, const ShellState& state, std::ostream& out, std::ostream& err) {
    if (args.size() < 2) {
        err << "cat: missing file operand\n";
        return 1;
    }
    for (std::size_t i = 1; i < args.size(); ++i) {
        std::ifstream in(resolve_path(state, args[i]));
        if (!in) {
            err << "cat: cannot open '" << args[i] << "'\n";
            return 1;
        }
        out << in.rdbuf();
    }
    return 0;
}

static int cmd_which(const std::vector<std::string>& args, const ShellState& state, std::ostream& out) {
    if (args.size() < 2) return 1;
    const std::string& target = args[1];
    if (state.aliases.count(target)) {
        out << target << ": aliased to '" << state.aliases.at(target) << "'\n";
        return 0;
    }
    if (is_builtin(target)) {
        out << target << ": hardShell built-in command\n";
        return 0;
    }
    const char* path_env = std::getenv("PATH");
    if (!path_env) return 1;
    std::stringstream ss(path_env);
    std::string dir;
    while (std::getline(ss, dir, ';')) {
        for (const std::string& ext : {"", ".exe", ".cmd", ".bat"}) {
            fs::path candidate = fs::path(dir) / (target + ext);
            std::error_code ec;
            if (fs::exists(candidate, ec) && !fs::is_directory(candidate, ec)) {
                out << candidate.string() << "\n";
                return 0;
            }
        }
    }
    return 1;
}

int run_builtin(
    const std::vector<std::string>& args,
    ShellState& state,
    std::ostream& out,
    std::ostream& err) {
    if (args.empty()) return 0;
    const std::string& cmd = args[0];

    if (cmd == "exit" || cmd == "quit") {
        state.running = false;
        return args.size() > 1 ? std::atoi(args[1].c_str()) : 0;
    }
    if (cmd == "pwd") {
        out << state.cwd.string() << "\n";
        return 0;
    }
    if (cmd == "cd") return cmd_cd(args, state, err);
    if (cmd == "ls" || cmd == "dir") return cmd_ls(args, state, out, err);
    if (cmd == "mkdir") return cmd_mkdir(args, state, err);
    if (cmd == "rmdir") return cmd_rm({"rm", "-r", args.size() > 1 ? args[1] : ""}, state, err);
    if (cmd == "touch") return cmd_touch(args, state, err);
    if (cmd == "rm") return cmd_rm(args, state, err);
    if (cmd == "cp") return cmd_cp_or_mv(args, state, err, false);
    if (cmd == "mv") return cmd_cp_or_mv(args, state, err, true);
    if (cmd == "cat") return cmd_cat(args, state, out, err);
    if (cmd == "echo") {
        for (std::size_t i = 1; i < args.size(); ++i) {
            if (i > 1) out << ' ';
            out << args[i];
        }
        out << "\n";
        return 0;
    }
    if (cmd == "env") {
        for (const auto& kv : state.env) {
            out << kv.first << "=" << kv.second << "\n";
        }
        return 0;
    }
    if (cmd == "export" || cmd == "set") {
        for (std::size_t i = 1; i < args.size(); ++i) {
            auto eq = args[i].find('=');
            if (eq != std::string::npos) {
                state.env[args[i].substr(0, eq)] = args[i].substr(eq + 1);
            }
        }
        return 0;
    }
    if (cmd == "unset") {
        for (std::size_t i = 1; i < args.size(); ++i) state.env.erase(args[i]);
        return 0;
    }
    if (cmd == "alias") {
        if (args.size() == 1) {
            for (const auto& kv : state.aliases) {
                out << "alias " << kv.first << "='" << kv.second << "'\n";
            }
            return 0;
        }
        for (std::size_t i = 1; i < args.size(); ++i) {
            auto eq = args[i].find('=');
            if (eq != std::string::npos) {
                state.aliases[args[i].substr(0, eq)] = args[i].substr(eq + 1);
            }
        }
        return 0;
    }
    if (cmd == "unalias") {
        for (std::size_t i = 1; i < args.size(); ++i) state.aliases.erase(args[i]);
        return 0;
    }
    if (cmd == "history") {
        const auto& entries = state.history.entries();
        for (std::size_t i = 0; i < entries.size(); ++i) {
            out << std::setw(4) << (i + 1) << "  " << entries[i] << "\n";
        }
        return 0;
    }
    if (cmd == "which") return cmd_which(args, state, out);
    if (cmd == "clear") {
        out << "\033[2J\033[H";
        return 0;
    }
    if (cmd == "help") {
        out << "hardShell built-in commands:\n"
            << "  cd, pwd, ls, dir, mkdir, rmdir, touch, rm, cp, mv, cat, echo\n"
            << "  env, export, set, unset, alias, unalias, history, which, clear, help, exit\n";
        return 0;
    }
    return 1;
}

} // namespace hsh
