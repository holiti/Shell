#include "Console.h"

#include "AutoComplete.h"
#include "JobManager.h"
#include "LineEdit.h"
#include "Shell.h"
#include "spdlog/spdlog.h"

#include <cerrno>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <sys/select.h>
#include <sys/signal.h>
#include <unistd.h>

Console::Console() {
    spdlog::debug("Console: initialized");
}

bool Console::IsAnsiiEnd(char ch) const {
    return 0x40 <= ch && ch <= 0x7E;
}

void Console::CharDispatcher(char ch) {
    switch (static_cast<unsigned char>(ch)) {
        case CTRA:  // Ctrl+A
            spdlog::trace("Console: Ctrl+A");
            if (state_ == ConsoleState::kInput) {
                line_.ToBegin();
            }
            break;
        case CTRE:  // Ctrl+E
            spdlog::trace("Console: Ctrl+E");
            if (state_ == ConsoleState::kInput) {
                line_.ToEnd();
            }
            break;
        case DEL:
        case BS:  // Backspace / Ctrl+H
            spdlog::trace("Console: Backspace");
            if (state_ == ConsoleState::kInput) {
                line_.DeleteChar();
                line_.ShowLine();
            }
            break;
        case CTRW:  // Ctrl+W
            spdlog::trace("Console: Ctrl+W");
            if (state_ == ConsoleState::kInput) {
                line_.DeleteWord();
                line_.ShowLine();
            }
            break;
        case CTRC:  // Ctrl+C
            spdlog::debug("Console: Ctrl+C");
            if (state_ == ConsoleState::kInput) {
                line_.SetContent("");
                line_.SetCursorPos(0);
                line_.ShowLine();
            }
            break;
        case TAB:  // HINTS
            spdlog::trace("Console: Tab");
            if (state_ == ConsoleState::kInput) {
                std::vector<std::string> suggestions;
                suggestions = compliter_.FindMatches(line_.GetContent(), line_.GetCursorPos());
                spdlog::debug("Console: {} completion matches", suggestions.size());
                if (suggestions.size() != 1) {
                    line_.ShowHints(suggestions);
                } else {
                    std::string str(line_.GetContent());
                    size_t cursor_pos = AutoComplete::CompleteString(
                        str, line_.GetCursorPos(), suggestions.front());
                    line_.SetContent(str);
                    line_.SetCursorPos(cursor_pos);
                    spdlog::debug("Console: completion applied");
                    line_.ShowLine();
                }
            }
            break;
        case LF:
            if (state_ == ConsoleState::kHistory) {
                spdlog::debug("Console: leaving history mode");
                state_ = ConsoleState::kInput;
            }
            break;
        default:
            if (state_ == ConsoleState::kInput) {
                line_.AddChar(ch);
                line_.ShowLine();
            }
            break;
    }
}

void Console::AnciiDispatcher(std::string_view seq) {
    if (seq == LEFTROW) {
        spdlog::trace("Console: Left arrow");
        if (state_ == ConsoleState::kInput) {
            line_.MoveLeft();
        }
    } else if (seq == RIGHTROW) {
        spdlog::trace("Console: Right arrow");
        if (state_ == ConsoleState::kInput) {
            line_.MoveRight();
        }
    } else if (seq == UPROW) {
        spdlog::debug("Console: history up");
        if (state_ == ConsoleState::kInput) {
            state_ = ConsoleState::kHistory;
            spdlog::debug("Console: entering history mode");
            Shell::Instant().GetHistory().Init();
            Shell::Instant().GetHistory().SaveCmd(line_.GetContent());
        }
        if (state_ == ConsoleState::kHistory) {
            line_.SetContent(Shell::Instant().GetHistory().PrevCmd());
            spdlog::trace("Console: recalled {} characters", line_.GetContent().size());
            line_.ToEnd();
            line_.ShowLine();
        }
    } else if (seq == DOWNROW) {
        spdlog::debug("Console: history down");
        if (state_ != ConsoleState::kHistory) {
            spdlog::trace("Console: history down ignored outside history mode");
            return;
        }
        line_.SetContent(Shell::Instant().GetHistory().NextCmd());
        spdlog::trace("Console: recalled {} characters", line_.GetContent().size());
        line_.ToEnd();
        line_.ShowLine();
    } else if (seq == DELETE) {
        spdlog::trace("Console: Delete");
        if (state_ == ConsoleState::kInput) {
            line_.DeleteChar();
            line_.ShowLine();
        }
    } else {
        spdlog::debug("Console: unhandled ANSI sequence ({} bytes)", seq.size());
    }
}

void Console::AddMessage(const std::string& str) {
    std::cout << "\r\033[2K" << str << "\r\n" << std::flush;
}

std::string Console::ReadString(int code) {
    spdlog::debug("Console: reading command (status {})", code);

    std::string ancii;
    std::filesystem::path path = std::filesystem::current_path();
    state_ = Console::ConsoleState::kInput;
    line_.Init(code);
    line_.ShowLine();

    Shell::Instant().GetHistory().Init();

    char ch;
    int last_error = 0;

    while (true) {
        Shell::Instant().GetJobManager().UpdateJobs();
        if (Shell::Instant().GetJobManager().IsThereMessage()) {
            spdlog::debug("Console: displaying background notifications");
            while (Shell::Instant().GetJobManager().IsThereMessage()) {
                AddMessage(Shell::Instant().GetJobManager().GetMessage());
            }
            line_.ShowLine();
        }

        ssize_t res = read(STDIN_FILENO, &ch, 1);
        if (res == -1) {
            const int error = errno;
            if (error != EINTR && error != EAGAIN && error != EWOULDBLOCK && error != last_error) {
                spdlog::error("Console: read(stdin): {} (errno={})", std::strerror(error), error);
                last_error = error;
            }
            continue;
        }
        last_error = 0;

        if (res > 0) {
            if (ch != LF || state_ != ConsoleState::kInput) {
                if (!ancii.empty()) {
                    ancii.push_back(ch);
                    if (IsAnsiiEnd(ch) && ancii.size() > 2) {
                        spdlog::trace("Console: received ANSI sequence ({} bytes)", ancii.size());
                        AnciiDispatcher(ancii);
                        ancii.clear();
                    }
                } else if (ch == ESC) {
                    ancii.push_back(ch);
                    spdlog::trace("Console: escape sequence started");
                } else {
                    CharDispatcher(ch);
                }

            } else {
                break;
            }
        }
    }

    line_.AddChar('\n');
    line_.ShowLine();
    line_.DeleteChar();

    spdlog::debug("Console: command read ({} characters)", line_.GetContent().size());

    Shell::Instant().GetHistory().WriteCmd(line_.GetContent());
    spdlog::trace("Console: history write requested");
    return std::string(line_.GetContent());
}
