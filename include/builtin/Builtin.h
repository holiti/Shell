#ifndef BUILTIN
#define BUILTIN

/// @file
/// @brief Built-in shell commands and command dispatching.

#include <functional>
#include <map>
#include <string>

/// @brief Provides registration and execution of built-in shell commands.
class Builtin {
   public:
    /// @brief Checks whether a command is a built-in command.
    /// @param str Command name.
    /// @return True if the command is registered, false otherwise.
    static bool IsBuiltinCmd(const std::string& str);

    /// @brief Executes a built-in command by name.
    /// @param name Name of the built-in command.
    /// @param argv Null-terminated argument array, including the command name.
    /// @return Exit status of the executed command.
    static int RunBuiltin(const std::string& name, char** argv);

   private:
    /// @brief Function signature of a built-in command handler.
    using Handler = int(char** argv);

    /// @brief Changes the current working directory.
    /// @details Uses the HOME environment variable if no path is specified.
    /// @param argv Null-terminated argument array.
    /// @return Zero on success, nonzero on failure.
    static int Cd(char** argv);

    /// @brief Requests shell termination with an optional exit status.
    /// @param argv Null-terminated argument array.
    /// @return Nonzero status if argument validation fails.
    static int Exit(char** argv);

    /// @brief Handles the chuni2_cave game command.
    /// @param argv Null-terminated argument array.
    /// @return Exit status of the command.
    static int Chuni2_cave(char** argv);

    /// @brief Counts the elements of a null-terminated argument array.
    /// @param argv Argument array or nullptr.
    /// @return Number of arguments, including the command name,
    ///         or zero if argv is nullptr.
    static size_t CountArgument(char** argv);

    /// @brief Reports a built-in command error.
    /// @param msg Null-terminated error message.
    static void PrintError(const char* msg);

    /// @brief Maps built-in command names to their corresponding handlers.
    static const std::map<std::string, std::function<Handler>> builtin_;
};

#endif
