#include "history.hpp"

#include <fstream>

namespace hsh {

History::History(std::size_t max_entries) : max_entries_(max_entries) {}

void History::add(const std::string& line) {
    if (line.empty()) return;
    if (!entries_.empty() && entries_.back() == line) return;
    if (entries_.size() >= max_entries_) {
        entries_.erase(entries_.begin());
    }
    entries_.push_back(line);
}

const std::vector<std::string>& History::entries() const {
    return entries_;
}

std::vector<std::string> History::search(const std::string& query) const {
    std::vector<std::string> matches;
    for (const auto& entry : entries_) {
        if (entry.find(query) != std::string::npos) {
            matches.push_back(entry);
        }
    }
    return matches;
}

void History::clear() {
    entries_.clear();
}

bool History::save_to_file(const std::string& path) const {
    std::ofstream out(path);
    if (!out) return false;
    for (const auto& entry : entries_) {
        out << entry << '\n';
    }
    return true;
}

bool History::load_from_file(const std::string& path) {
    std::ifstream in(path);
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) {
        add(line);
    }
    return true;
}

} // namespace hsh
