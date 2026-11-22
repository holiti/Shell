#include "ConsoleField.h"

#include <filesystem>
#include <iostream>
#include <spdlog/spdlog.h>
#include <sstream>
#include <string_view>
#include <sys/ioctl.h>

int GetCursorPosition() {
    std::cout << "\033[6n" << std::flush;

    std::string response;
    char ch;

    while (std::cin.get(ch)) {
        response += ch;
        if (ch == 'R') {
            break;
        }
    }

    int row = 0;
    int column = 0;

    if (std::sscanf(response.c_str(), "\033[%d;%dR", &row, &column) != 2) {
        spdlog::error("Bad terminal response");
    }

    spdlog::debug("Terminal cursor position: row={}, column={}", row, column);

    return row;
}

void Field::SetRowSize(int size) {
    row_size_ = size;
}

void Field::Init(int x) {
    min_x_ = x;
    cur_x_ = cur_y_ = 0;
    size_x_ = 1;
}

void Field::Move(int i, int j) {
    cur_x_ = i;
    cur_y_ = j;

    FocusOn();
}

void Field::FocusOn() const {
    std::cout << kANCIIBEGIN << min_x_ + cur_x_ << ";" << cur_y_ + 1 << "H";
    std::cout.flush();
}

void Field::ReDraw(std::string_view str) {
    int old_x = cur_x_;
    int old_y = cur_y_;

    ClearSpace();

    Move(0, 0);
    std::cout << str;
    size_x_ = GetCursorPosition();
    Move(old_x, old_y);
}

void Field::ClearSpace() {
    for (int i = 0; i < size_x_; ++i) {
        Move(i, 0);
        std::cout << kANCIIBEGIN << "2K";
    }

    cur_x_ = 0;
    cur_y_ = 0;
    size_x_ = 1;
    std::cout.flush();
    FocusOn();
}

// COMMANDFIELD
std::string CommandField::Prompt(int code, std::filesystem::path& path) const {
    // #Mercy# <path> [error-cod]:
    std::stringstream str;
    str << "#Mercy# <" << path.string() << "> [" << code << "]: ";
    std::cout.flush();
    return str.str();
}

void CommandField::Init(int x, int code, std::filesystem::path& path) {
    Field::Init(x);
    buffer_ = Prompt(code, path);
    prompt_len_ = buffer_.size();
    position_ = buffer_.size();
    ReDraw(buffer_);
    UpdateCursor();

    spdlog::info("Command field initialized");
}

void CommandField::AddChar(char ch) {
    buffer_.insert(position_, 1, ch);

    ++position_;
    UpdateCursor();
    ReDraw(buffer_);
}

void CommandField::Move(CommandField::MoveSide side) {
    if (side == CommandField::MoveSide::kLeft) {
        if (position_ != prompt_len_) {
            --position_;
        }
    } else {
        if (position_ != buffer_.size()) {
            ++position_;
        }
    }
    UpdateCursor();
}

void CommandField::DeleteChar() {
    if (position_ == prompt_len_) {
        return;
    }

    --position_;
    buffer_.erase(position_, 1);

    UpdateCursor();
    ReDraw(buffer_);
}

void CommandField::DeleteWord() {
    size_t idx = LastWord();
    size_t len = position_ - idx;
    position_ = idx;
    buffer_.erase(position_, len);

    UpdateCursor();
    ReDraw(buffer_);
}

void CommandField::ToBegin() {
    position_ = prompt_len_;
    UpdateCursor();
}

void CommandField::ToEnd() {
    position_ = buffer_.size();
    UpdateCursor();
}

void CommandField::ClearContent() {
    buffer_.erase(prompt_len_);
    position_ = prompt_len_;
    UpdateCursor();

    ReDraw(buffer_);
}

std::string_view CommandField::GetString() const {
    return std::string_view(buffer_).substr(prompt_len_);
}

size_t CommandField::CursorPosition() const {
    return position_ - prompt_len_;
}

void CommandField::UpdateCursor() {
    Field::Move(position_ / row_size_, position_ % row_size_);
}

size_t CommandField::LastWord() const {
    if (position_ == prompt_len_) {
        return position_;
    }
    size_t idx = position_ - 1;
    while (idx > prompt_len_ && buffer_[idx - 1] == ' ') {
        --idx;
    }

    if (buffer_[idx] == ' ') {
        ++idx;
    }
    return idx;
}

// HINTFIELD

HintField::Hint::Hint(int x, int y, std::string_view str) : x_(x), y_(y), content_(str) {
}

void HintField::Init(int x, std::vector<std::string>& list) {
    Field::Init(x);
    hints_.resize(list.size());
    for (size_t i = 0; i < list.size(); ++i) {
        hints_[i] = Hint(i + x, 0, list[i]);
    }
    ReDraw();
    spdlog::debug("HintField: initialized");
}

void HintField::Next() {
    if (hint_pos_ == hints_.size() - 1) {
        spdlog::debug("HintField: end of list");
        return;
    }

    ++hint_pos_;
    if (frame_pos_ + kMAXHINT == hint_pos_) {
        ++frame_pos_;
        ReDraw();
    }
}

void HintField::Back() {
    if (hint_pos_ == 0) {
        spdlog::debug("HintField: begin of list");
        return;
    }

    --hint_pos_;
    if (hint_pos_ < frame_pos_) {
        --frame_pos_;
        ReDraw();
    }
    Move(hints_[hint_pos_].x_, hints_[hint_pos_].y_);
}

std::string HintField::Select() const {
    return hints_[hint_pos_].content_;
}

void HintField::ReDraw() {
    std::stringstream str;

    for (size_t i = 0; i < std::min(hints_.size() - frame_pos_, kMAXHINT); ++i) {
        str << i + frame_pos_ + 1 << ". " << hints_[i + hint_pos_].content_ << "\n";
    }

    Field::ReDraw(str.str());
}
