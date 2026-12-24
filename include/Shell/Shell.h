#ifndef SHELL
#define SHELL

/// @file
/// @brief Interactive shell and access to its shared services.

#include "ArgParser.h"
#include "Console.h"
#include "Executor.h"
#include "History.h"
#include "JobManager.h"
#include "SignalManager.h"
#include "Terminal.h"

/// @brief Owns the interactive command loop and the services it uses.
/// @details Use Instant() to access the shell. References returned by the
/// service accessors remain valid for the lifetime of the shell.
class Shell {
    /// @brief Initializes the shell and its services.
    Shell(const ArgumentParser::Arguments&);

   public:
    static void Init(int, char**);
    /// @brief Prevents copying the singleton instance.
    Shell(const Shell&) = delete;
    /// @brief Prevents replacing the singleton through assignment.
    Shell& operator=(const Shell&) = delete;

    /// @brief Reads and executes commands until the shell exits.
    void Run();

    /// @return The command history used by the line editor.
    History& GetHistory();

    /// @return The terminal interface used for input modes and job control.
    Terminal& GetTerminal();

    /// @return The manager that tracks background jobs and their notifications.
    JobManager& GetJobManager();

    /// @return The manager for shell and command signal policies.
    SignalManager& GetSignalManager();

    /// @return The single shell instance in the current process.
    static Shell& Instant();

    ~Shell();

   private:
    History history_;    ///< Command history.
    Terminal term_;      ///< Terminal settings and foreground process group control.
    JobManager jobm_;    ///< Background jobs and pending notifications.
    SignalManager sig_;  ///< Signal policies.

    Console con_;        ///< Interactive input and line editing.
    Executor exec_;      ///< Execution of parsed commands.

    static Shell* this_;
};

#endif
