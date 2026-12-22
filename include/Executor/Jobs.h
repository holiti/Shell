#ifndef JOBS
#define JOBS

/// @file
/// @brief Process groups and terminal control for shell pipelines.
#include <string>
#include <vector>

/// @brief A child process launched for one pipeline command.
struct Job {
    std::string name_;  ///< Command name.
    pid_t pid_ = -1;    ///< Child PID, or -1 if unset.
};

/// @brief Tracks the children of a pipeline in launch order.
class JobGroup {
   public:
    /// @brief Only foreground groups take control of the terminal.
    enum class Mode {
        kBackground,
        kForeground,
    };

    /// @brief Creates an empty foreground group.
    JobGroup() = default;

    /// @brief Creates an empty group with the specified terminal policy.
    JobGroup(Mode mode) : mode_(mode) {
    }

    /// @brief Registers a child in the parent after fork().
    /// The first child sets the process group ID.
    /// @return The registered child PID.
    pid_t AddJob(Job);

    /// @brief Called by the child before exec to create or join the process group.
    void AddToGroup();

    /// @brief Add code of ended command
    void AddCompleted(int code);

    /// @return The number of registered children, including those already reaped.
    size_t Size() const {
        return jobs_.size();
    }

    /// @brief Waits for all children and returns the terminal to the shell in foreground mode.
    /// @pre Call once after registering all pipeline commands.
    /// @return The last registered command's exit status, or 128 plus the signal number
    /// if a signal terminated it. Returns zero for an empty group.
    /// @throws std::system_error If waiting or restoring terminal control fails.
    int WaitJobs();

   private:
    /// @brief Returns the process group ID of the given PID (zero for the caller).
    static pid_t GetPGid(pid_t pid);
    /// @brief Assigns a process to a group. A zero PGID uses the target PID.
    static void SetPGid(pid_t pid, pid_t pgid);
    /// @brief Gives the specified process group the terminal in foreground mode.
    void SetTerminal(pid_t) const;

    pid_t pgid_ = 0;  ///< Process group ID, or zero before the group is established.
    Mode mode_ = Mode::kForeground;
    std::vector<Job> jobs_;
    int ccode_ = -1;
};

#endif
