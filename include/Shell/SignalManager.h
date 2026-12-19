#ifndef SIGNALMANAGER
#define SIGNALMANAGER

/// @file
/// @brief Signal handling policies for the shell and its child processes.

#include <map>
#include <signal.h>
#include <utility>

/// @brief Switches the calling process between shell and command signal policies.
class SignalManager {
    /// @brief POSIX description of a signal handler, its mask, and its flags.
    using sigAction = struct sigaction;

   public:
    /// @brief Initializes the signal policies for the managed signals.
    SignalManager();

    /// @brief Applies the signal dispositions used by the interactive shell.
    void ShellSignals();

    /// @brief Restores the default dispositions for the managed signals.
    /// @note Call in the child before executing an external command.
    void DefaultSignals();

   private:
    /// @brief Selects the signal policy for the current process.
    enum class Mode {
        Shell,   ///< Interactive shell.
        Cmd,     ///< Child executing a command.
    };

    Mode mode_;  ///< Current signal policy.
    /// @brief Signal actions for both policies, indexed by signal number.
    std::map<int, std::pair<sigAction, sigAction>> sigact_;
};

#endif
