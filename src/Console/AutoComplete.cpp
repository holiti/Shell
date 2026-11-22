#include "AutoComplete.h"

#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <string_view>
#include <system_error>

AutoComplete::AutoComplete() {
    const char* env = getenv("PATH");
    if (env != nullptr) {
        ParsePATH(std::string_view{env});
    }
}

std::vector<std::string> AutoComplete::FindMatches(
    std::string_view str, size_t position, std::filesystem::path& path) const {
    namespace fs = std::filesystem;
    find_result res;

    if (str.empty() || position > str.size()) {
        return res;
    }

    std::string_view word;
    size_t begin = position;
    while (begin > 0 && str[begin - 1] != ' ') {
        --begin;
    }

    size_t end = begin;
    while (end < str.size() && str[end] != ' ') {
        ++end;
    }

    word = str.substr(begin, end - begin);

    if (begin == 0) {
        FindCommand(word, res);
    } else {
        size_t i = word.find_last_of('/');
        fs::path dir = path;
        std::string_view pattern = word;
        if (i != std::string_view::npos) {
            dir /= fs::path{word.substr(0, i + 1)};
            pattern = word.substr(i + 1);
        }

        FindFile(pattern, dir, res);
    }

    return res;
}

void AutoComplete::ParsePATH(std::string_view str) {
    size_t pos = 0;
    while (pos != std::string_view::npos) {
        size_t next_pos = str.find(':', pos);
        std::string_view dir = str.substr(pos, next_pos - pos);
        PATH.emplace_back(std::filesystem::path{(dir.empty() ? "." : dir)});
        pos = next_pos;

        if (pos == std::string_view::npos) {
            break;
        }
        pos += 1;
    }
}

bool AutoComplete::Compare(std::string_view a, std::string_view b) const {
    if (a.size() < b.size()) {
        return false;
    }

    for (size_t i = 0; i < b.size(); ++i) {
        if (a[i] != b[i]) {
            return false;
        }
    }
    return true;
}

void AutoComplete::FindCommand(std::string_view str, find_result& res) const {
    for (const auto& directory : PATH) {
        FindFile(str, directory.path(), res);
    }
}

void AutoComplete::FindFile(
    std::string_view str, const std::filesystem::path& dir, find_result& res) const {
    namespace fs = std::filesystem;
    std::error_code ec;
    for (auto& entry : fs::directory_iterator(dir, ec)) {
        if (!ec && entry.is_regular_file() && Compare(entry.path().filename().string(), str)) {
            res.emplace_back(entry.path().filename());
        }
    }
}
