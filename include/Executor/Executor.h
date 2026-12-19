#ifndef EXECUTOR
#define EXECUTOR

/// @file
/// @brief Execution of shell command lists, pipelines, and redirections.

#include "AST.h"
#include "FdUtility.h"
#include "Jobs.h"

#include <memory>
#include <optional>

/// @brief Executes the command tree produced by the shell parser.
/// @details A background command chain runs in a separate child process.
/// That child waits for its pipelines while the shell continues reading commands.
class Executor {
   public:
    /// @brief Creates an executor.
    Executor() = default;

    /// @brief Executes command chains in source order.
    /// @param list Parsed command list. A trailing ampersand backgrounds an entire chain.
    /// @return The status of the last chain, or zero for an empty list.
    /// @see ExecuteAndOr()
    int Execute(const List& list);

    /// @brief Disables copy construction.
    Executor(const Executor&) = delete;
    /// @brief Disables move construction.
    Executor(Executor&&) = delete;

    /// @brief Disables copy assignment.
    Executor& operator=(const Executor&) = delete;
    /// @brief Disables move assignment.
    Executor& operator=(Executor&&) = delete;

    /// @brief Destroys the executor.
    ~Executor() = default;

    /// @return A reference to the shared executor.
    static Executor& Instant();

   private:
    /// @brief Executes a chain of pipelines using short-circuit evaluation.
    /// @details After @c && the next pipeline runs on success. After @c ||
    /// it runs on failure. A skipped pipeline leaves the current status unchanged.
    /// @return The last executed pipeline's status for a foreground chain,
    /// or zero in the parent after starting a background chain.
    int ExecuteAndOr(const AndOr&);

    /// @brief Connects adjacent commands with pipes and waits for the pipeline.
    /// @param is_bg If true, the pipeline leaves terminal control with the shell.
    /// @return The last command's exit status, or 128 plus the signal number
    /// if a signal terminated that command.
    /// @see JobGroup::WaitJobs()
    int ExecutePipeline(const Pipeline&);

    /// @brief Dispatches a command variant to the simple-command or group overload.
    /// @param[in,out] mgr Descriptor actions prepared for this pipeline stage.
    /// @param[in,out] gr Process group for the pipeline.
    /// @return The result of the selected overload.
    pid_t LaunchCommand(const Command&, FdManager& mgr, JobGroup& gr);

    /// @brief Forks a child for a simple command and registers it with the pipeline.
    /// @param[in,out] mgr Descriptor actions applied in the child before execvp().
    /// @param[in,out] gr Group that tracks the child in the parent process.
    /// @pre The command contains a program name.
    /// @return The child PID in the parent on success.
    pid_t LaunchCommand(const Simple&, FdManager& mgr, JobGroup& gr);

    /// @brief Prepares redirections for a parenthesized command group.
    /// @param[in,out] mgr Descriptor actions for the group.
    /// @param[in,out] gr Pipeline process group reserved for the group process.
    /// @return Zero while group execution is unimplemented.
    pid_t LaunchCommand(const Group&, FdManager& mgr, JobGroup& gr);

    /// @brief Opens redirection files and queues descriptor actions in execution order.
    /// @param[out] input Owns the input file descriptor if an input file is specified.
    /// @param[out] output Owns the output file descriptor if an output file is specified.
    /// @param[in] in Optional standard input redirection.
    /// @param[in] out Optional standard output redirection, including append mode.
    /// @param[in,out] mgr Receives the duplication and close actions.
    /// @throws std::system_error If a file cannot be opened.
    /// @throws std::runtime_error If a here-document is requested.
    static void Redirect(
        UniqueFd& input, UniqueFd& output, const std::optional<Redirection>& in,
        const std::optional<Redirection>& out, FdManager& mgr);

    /// @brief Builds the argument vector for execvp() from a simple command.
    /// @return An owned, null-terminated array of pointers into the command strings.
    /// @warning Keep the command alive and its strings unchanged until execvp() is called.
    static std::unique_ptr<char*[]> MakeArgs(const Simple&);

    bool is_bg_ = false;
};

#endif
