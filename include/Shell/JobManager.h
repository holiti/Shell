#ifndef JOBMANAGER
#define JOBMANAGER

/// @file
/// @brief Background child tracking and job completion notifications.

#include <csignal>
#include <string>
#include <sys/types.h>
#include <vector>

/// @brief Tracks background children and stores status messages for the console.
/// @details The executor registers a child with AddJob(). The main loop calls
/// UpdateJobs() and retrieves pending messages with GetMessage().
class JobManager {
   public:
    /// @brief Creates a manager with no registered jobs or messages.
    JobManager();

    /// @brief Registers the child responsible for a background command chain.
    /// @param pid Positive child process ID returned to the parent by fork().
    void AddJob(pid_t pid);

    /// @brief Marks child status changes for processing by the main loop.
    /// @details The argument is the delivered signal number (SIGCHLD).
    static void Handler(int);

    /// @brief Checks registered children without waiting for running jobs to finish.
    /// @details Uses waitpid() with WNOHANG. Call from the main loop, outside
    /// the signal handler.
    /// @throws std::system_error If a child status check fails.
    void UpdateJobs();

    /// @return True if at least one notification is available.
    bool IsThereMessage() const {
        return !message_.empty();
    }

    /// @brief Removes and returns the most recently queued notification.
    /// @pre IsThereMessage() returns true.
    /// @return A formatted job status message.
    [[nodiscard]] std::string GetMessage();

   private:
    /// @brief Formats a child status and queues it for display.
    /// @param jobId Job number displayed by the shell.
    /// @param pid Process ID of the child that changed state.
    /// @param status Raw status written by waitpid(), before exit code extraction.
    void SendMessage(size_t jobId, pid_t pid, int status);

    static sig_atomic_t pending_;       ///< Indicates that child statuses need checking.
    std::vector<pid_t> jobs_;           ///< Registered background child process IDs.
    std::vector<std::string> message_;  ///< Notifications awaiting display.
};

#endif
