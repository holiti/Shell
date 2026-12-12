

#include "History.h"

#include "spdlog/spdlog.h"

#include <cstdio>
#include <fstream>
#include <string_view>

HistoryLog::HistoryLog(const std::string& file) {
    file_.open(file, std::ios::in | std::ios::out | std::ios::app);
    if (!file_.is_open()) {
        spdlog::error("History: cannot open {}", file);
    }
    file_.seekg(0, std::ios::beg);
    while (file_.peek() != EOF) {
        lines_.push_back(file_.tellg());

        char ch = ' ';
        while (file_.get(ch) && ch != '\n') {
        }
    }
    if (file_.bad() || (!file_.eof() && file_.fail())) {
        spdlog::error("History: scan failed");
    }
    file_.clear();
    spdlog::debug("History: loaded {} lines", lines_.size());
}

void HistoryLog::AddLine(std::string_view line) {
    if (line.empty()) {
        return;
    }

    file_.clear();
    file_.seekg(0, std::ios::end);

    const auto end = file_.tellg();
    if (end == std::streampos(-1)) {
        spdlog::error("History: seek failed");
        return;
    }

    bool need_lf = false;

    if (end != std::streampos(0)) {
        file_.seekg(-1, std::ios::end);
        need_lf = file_.get() != '\n';
        if (!file_) {
            spdlog::error("History: read failed");
            return;
        }
    }

    file_.seekp(0, std::ios::end);

    if (need_lf) {
        file_.put('\n');
    }
    const auto pos = file_.tellp();
    if (pos == std::streampos(-1)) {
        spdlog::error("History: seek failed");
        return;
    }

    file_ << line << '\n';
    file_.flush();
    if (!file_) {
        spdlog::error("History: write failed");
        return;
    }

    lines_.push_back(pos);
    spdlog::debug("History: line added");
}

std::string HistoryLog::GetLine(size_t idx) {
    if (idx >= lines_.size()) {
        spdlog::error("History: invalid index {}", idx);
        return "";
    }

    file_.clear();
    file_.seekg(lines_[lines_.size() - idx - 1]);

    std::string line;
    getline(file_, line);
    if (file_.fail()) {
        spdlog::error("History: read failed at {}", idx);
    }
    return line;
}

size_t HistoryLog::GetSize() const {
    return lines_.size();
}

HistoryLog::~HistoryLog() {
    file_.close();
}

History::History(const std::string& file) : HistoryLog(file) {
}

void History::SaveCmd(std::string_view cmd) {
    current_cmd_ = cmd;
}

void History::WriteCmd(std::string_view cmd) {
    AddLine(cmd);
}

std::string History::NextCmd() {
    if (current_idx_ > 0) {
        --current_idx_;
    }
    return CurrentCmd();
}

std::string History::PrevCmd() {
    if (current_idx_ < GetSize()) {
        ++current_idx_;
    }
    return CurrentCmd();
}

std::string History::CurrentCmd() {
    if (current_idx_ == 0) {
        return std::string(current_cmd_);
    }
    return GetLine(current_idx_ - 1);
}

void History::Init() {
    spdlog::debug("History: inited");
    current_idx_ = 0;
    current_cmd_ = "";
}
