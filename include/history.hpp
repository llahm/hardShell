#pragma once

#include <string>
#include <vector>

namespace hsh {

class History {
public:
    explicit History(std::size_t max_entries = 500);

    void add(const std::string& line);
    const std::vector<std::string>& entries() const;
    std::vector<std::string> search(const std::string& query) const;
    void clear();
    bool save_to_file(const std::string& path) const;
    bool load_from_file(const std::string& path);

private:
    std::size_t max_entries_;
    std::vector<std::string> entries_;
};

} // namespace hsh
