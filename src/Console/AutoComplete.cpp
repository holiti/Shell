#include "AutoComplete.h"

#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <spdlog/spdlog.h>
#include <string_view>
#include <system_error>

AutoComplete::AutoComplete() {
    const char* env = getenv("PATH");
    if (env != nullptr) {
        ParsePATH(std::string_view{env});
    }
    spdlog::info("AutoComplete: Initialized");
}

std::vector<std::string> AutoComplete::FindMatches(std::string_view str, size_t position) const {
    namespace fs = std::filesystem;
    find_result res;

    if (str.empty() || position > str.size()) {
        return res;
    }

    auto [begin, end] = GetBoundOfWord(str, position);
    std::string_view word;
    word = str.substr(begin, end - begin);

    if (IsCommand(str, begin, end)) {
        FindCommand(word, res);
    } else {
        size_t i = word.find_last_of('/');
        fs::path dir = ".";
        std::string_view pattern = word;
        if (i != std::string_view::npos) {
            dir = fs::path{word.substr(0, i + 1)};
            pattern = word.substr(i + 1);
        }

        FindFile(pattern, dir, res);
    }

    spdlog::debug("AutoComplete: Find n={} cases", res.size());
    return res;
}

size_t AutoComplete::CompleteString(std::string& str, size_t pos, std::string_view word) {
    auto [begin, end] = GetBoundOfWord(str, pos);

    if (!IsCommand(str, begin, end)) {
        for (size_t i = begin; (i = str.find('/', begin)) < end;) {
            begin = i + 1;
        }
    }

    str.erase(begin, end - begin);
    str.insert(begin, word);
    return begin + word.size();
}

bool AutoComplete::IsCommand(std::string_view str, size_t begin, size_t end) {
    return begin == 0 && str.find('/', begin) >= end;
}

std::pair<size_t, size_t> AutoComplete::GetBoundOfWord(std::string_view str, size_t position) {
    size_t begin = position;
    size_t end = position;
    while (begin > 0 && str[begin - 1] != ' ') {
        --begin;
    }

    while (end < str.size() && str[end] != ' ') {
        ++end;
    }
    return {begin, end};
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

bool AutoComplete::Compare(std::string_view a, std::string_view b) {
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
    std::string_view str, const std::filesystem::path& dir, find_result& res) {
    namespace fs = std::filesystem;

    try {
        for (auto& entry : fs::directory_iterator(dir)) {
            if (Compare(entry.path().filename().string(), str)) {
                res.emplace_back(entry.path().filename());
            }
        }
    } catch (const fs::filesystem_error& ec) {
        spdlog::info("{}", ec.what());
        return;
    }
}
