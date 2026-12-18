#ifndef TERMINAL
#define TERMINAL

#include <memory>
#include <sys/ioctl.h>
#include <termios.h>

class Terminal {
    std::unique_ptr<termios> old_settings_ = nullptr;
    std::unique_ptr<termios> new_settings_ = nullptr;
    winsize ws_;

   public:
    Terminal();

    Terminal(const Terminal&) = delete;
    Terminal(Terminal&&) = delete;

    Terminal& operator=(const Terminal&) = delete;
    Terminal& operator=(Terminal&&) = delete;

    [[nodiscard]] const winsize* GetTerminalSize() const;
    /// Set Canonical mode
    void SetCanonical();

    /// Set UnCanonical mode
    void SetUnCanonical();

    /// Set Leader group of tty
    void SetGroupPid(pid_t pgrp);

    ~Terminal();
};

#endif
