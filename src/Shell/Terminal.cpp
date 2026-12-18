#include "Terminal.h"

#include <spdlog/spdlog.h>
#include <sys/ioctl.h>
#include <system_error>
#include <termios.h>
#include <unistd.h>

Terminal::Terminal() {
    spdlog::debug("Terminal: Initializing");

    if (!isatty(0) || !isatty(1)) {
        spdlog::error("Terminal: Shell must start on terminal");
        std::exit(1);
    }

    old_settings_ = std::make_unique<termios>();
    if (tcgetattr(0, old_settings_.get()) != 0) {
        spdlog::error("Terminal: Error when try get terminal settings");
        std::exit(1);
    }

    new_settings_ = std::make_unique<termios>();
    *new_settings_ = *old_settings_;

    new_settings_->c_lflag &= ~(ICANON | ECHO | ISIG);
    new_settings_->c_cc[VMIN] = 1;
    new_settings_->c_cc[VTIME] = 0;
    SetUnCanonical();

    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws_) == -1) {
        spdlog::error("Terminal: Get terminal size: error");
        std::exit(1);
    }
    spdlog::info("Terminal: initilized");
}

const winsize* Terminal::GetTerminalSize() const {
    return &ws_;
}

void Terminal::SetCanonical() {
    spdlog::debug("Terminal: canonical");
    if (tcsetattr(0, TCSANOW, old_settings_.get()) != 0) {
        spdlog::warn("Terminal: Error set old_settings_");
    }
}

void Terminal::SetUnCanonical() {
    spdlog::debug("Terminal: non-canonical");
    if (tcsetattr(0, TCSANOW, new_settings_.get()) != 0) {
        spdlog::warn("Terminal: Error set new_settings_");
    }
}

Terminal::~Terminal() {
    spdlog::debug("Terminal: Destroying");
    SetCanonical();
}

void Terminal::SetGroupPid(pid_t pgrp) {
    int code;
    if (isatty(0)) {
        code = tcsetpgrp(0, pgrp);
    } else if (isatty(1)) {
        code = tcsetpgrp(1, pgrp);
    }
    if (code == -1) {
        throw std::system_error(errno, std::generic_category(), "tcsetpgrp");
    }
}
