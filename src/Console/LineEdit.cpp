#include "LineEdit.h"

#include <cmath>
#include <filesystem>
#include <iostream>
#include <spdlog/spdlog.h>
#include <sstream>
#include <string_view>

namespace Color {
constexpr inline const char* BLACK = "\x1b[30m";
constexpr inline const char* RED = "\x1b[31m";
constexpr inline const char* GREEN = "\x1b[32m";
constexpr inline const char* YELLOW = "\x1b[33m";
constexpr inline const char* BLUE = "\x1b[34m";
constexpr inline const char* MAGENTA = "\x1b[35m";
constexpr inline const char* CYAN = "\x1b[36m";
constexpr inline const char* WHITE = "\x1b[37m";
};  // namespace Color

void LineEditor::GeneratePrompt(int code, std::filesystem::path path) {
    /* PROMPT
     * #Chuni2# <[path]> [code]: content
     */
    prompt_.clear();
    std::stringstream str;
    str << Color::YELLOW << " <$ Chuni2 $> " << Color::CYAN << " <[" << path.string() << "]> ";
    if (code != 0) {
        str << Color::RED;
    } else {
        str << Color::GREEN;
    }

    str << "[" << code << "]" << Color::WHITE << " : ";
    prompt_ = str.str();
    spdlog::debug("LineEditor: generate prompt");
}

void LineEditor::MoveCursor(int shift) {
    if (shift == 0) {
        return;
    }
    char command = (shift < 0 ? MLEFT : MRIGHT);
    shift = std::abs(shift);

    std::cout << ANCIIBEGIN << shift << command;
    if (command == MLEFT) {
        cursor_pos_ -= shift;
    } else {
        cursor_pos_ += shift;
    }
    std::cout.flush();
}

void LineEditor::Init(int code) {
    GeneratePrompt(code, std::filesystem::current_path());
    content_.clear();
    cursor_pos_ = 0;
    spdlog::info("LineEditor: Initialized");
}

void LineEditor::MoveLeft() {
    if (cursor_pos_ == 0) {
        return;
    }

    MoveCursor(-1);
    spdlog::debug("LineEditor: move cursor left");
}

void LineEditor::MoveRight() {
    if (cursor_pos_ == content_.size()) {
        return;
    }

    MoveCursor(1);
    spdlog::debug("LineEditor: move cursor right");
}

void LineEditor::AddChar(char ch) {
    content_.insert(cursor_pos_, 1, ch);
    ++cursor_pos_;
    spdlog::debug("LineEditor: add char {}", ch);
}

void LineEditor::DeleteWord() {
    size_t begin = cursor_pos_;
    while (begin > 0 && content_[begin - 1] != ' ') {
        --begin;
    }

    content_.erase(begin, cursor_pos_ - begin);
    size_t end = cursor_pos_;
    MoveCursor(-static_cast<int>(cursor_pos_ - begin));
    spdlog::debug("LineEditor: delete world begin = {}, end = {}", begin, end);
}

void LineEditor::DeleteChar() {
    if (cursor_pos_ == 0) {
        return;
    }
    content_.erase(cursor_pos_ - 1, 1);
    MoveLeft();
    spdlog::debug("LineEditor: delete char pos = {}", cursor_pos_);
}

void LineEditor::ToBegin() {
    MoveCursor(-static_cast<int>(cursor_pos_));
    spdlog::debug("LineEditor: move cursor to begin");
}

void LineEditor::ToEnd() {
    MoveCursor(static_cast<int>(content_.size() - cursor_pos_));
    spdlog::debug("LineEditor: move cursor to end");
}

std::string_view LineEditor::GetContent() const {
    return content_;
}

size_t LineEditor::GetCursorPos() const {
    return cursor_pos_;
}

void LineEditor::SetContent(std::string_view content) {
    content_ = content;
    MoveCursor(-static_cast<int>(cursor_pos_));
    spdlog::debug("LineEditor: set content");
}

void LineEditor::SetCursorPos(size_t pos) {
    MoveCursor(static_cast<int>(pos) - static_cast<int>(cursor_pos_));
    cursor_pos_ = pos;
    spdlog::debug("LineEditor: set cursor pos = {}", pos);
}

void LineEditor::ShowLine() const {
    std::cout << CL << ANCIIBEGIN << 'K';
    std::cout << prompt_ << content_;
    if (cursor_pos_ != content_.size()) {
        std::cout << ANCIIBEGIN << content_.size() - cursor_pos_ << MLEFT;
    }
    std::cout.flush();
}

void LineEditor::ShowHints(const std::vector<std::string>& list) const {
    std::cout << LF;
    for (const auto& e : list) {
        std::cout << e << LF;
    }
    ShowLine();
    spdlog::debug("LineEditor: show hints count = {}", list.size());
}
