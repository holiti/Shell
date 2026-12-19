#ifndef TERMINAL
#define TERMINAL

/// @file
/// @brief Terminal input modes, window size, and foreground process groups.

#include <memory>
#include <sys/ioctl.h>
#include <termios.h>

/// @brief Manages the terminal used by the interactive shell.
/// @details A single instance owns the saved settings and the settings used
/// for character-by-character input. It cannot be copied or moved.
class Terminal {
    std::unique_ptr<termios> old_settings_ = nullptr;  ///< Original terminal attributes.
    std::unique_ptr<termios> new_settings_ = nullptr;  ///< Attributes for noncanonical input.
    winsize ws_;  ///< Terminal window dimensions.

   public:
    /// @brief Initializes the terminal interface.
    Terminal();

    /// @brief Disables copying of terminal state.
    Terminal(const Terminal&) = delete;
    /// @brief Disables transfer of terminal state.
    Terminal(Terminal&&) = delete;

    /// @brief Disables copy assignment.
    Terminal& operator=(const Terminal&) = delete;
    /// @brief Disables move assignment.
    Terminal& operator=(Terminal&&) = delete;

    /// @brief Gets the terminal window dimensions.
    /// @return A non-owning pointer to the window size. The caller must not free it.
    [[nodiscard]] const winsize* GetTerminalSize() const;

    /// @brief Enables canonical input so the terminal collects a line before delivery.
    void SetCanonical();

    /// @brief Enables noncanonical input for character-by-character line editing.
    void SetUnCanonical();

    /// @brief Assigns foreground control of the terminal to a process group.
    /// @param pgrp Process group ID of the shell or a foreground job.
    /// @pre The process group belongs to the terminal's session.
    void SetGroupPid(pid_t pgrp);

    /// @brief Releases the terminal state owned by this instance.
    ~Terminal();
};

#endif
