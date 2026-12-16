#ifndef FDUTILITY
#define FDUTILITY

/// @file
/// @brief File descriptor ownership, pipes and shell redirections.
#include <fcntl.h>
#include <memory>
#include <unistd.h>
#include <utility>
#include <vector>

/// Owns one descriptor. Moving transfers ownership, destruction closes it.
class UniqueFd {
   public:
    explicit UniqueFd(int target = -1) : fd_(target) {
    }

    UniqueFd(const UniqueFd&) = delete;
    UniqueFd(UniqueFd&&);

    UniqueFd& operator=(const UniqueFd&) = delete;
    UniqueFd& operator=(UniqueFd&&);

    ~UniqueFd() {
        Reset();
    }

    /// Returns the borrowed descriptor, or -1 if empty.
    int Get() const {
        return fd_;
    }

    /// Transfers ownership to the caller without closing the descriptor.
    int Release() {
        return std::exchange(fd_, -1);
    }

    /// Closes the current descriptor and adopts fd unless both numbers match.
    void Reset(int fd = -1);

    explicit operator bool() const {
        return fd_ != -1;
    }

   private:
    int fd_ = -1;
};

/// Opens a file with the supplied flags and creation mode.
/// @throws std::system_error if open fails.
UniqueFd OpenFile(const char* name, int flags, int mode = 0666);

/// Temporarily redirects target to fd and restores the original descriptor and flags.
class ScopeRedirect {
   public:
    ScopeRedirect() = default;
    /// @throws std::system_error if saving or redirecting the target fails.
    ScopeRedirect(int target, int fd);

    ~ScopeRedirect();

   private:
    UniqueFd save_{};
    int target_ = -1;
    int flags_ = -1;
};

/// Owns both ends of a pipe.
struct Pipe {
    /// Read end.
    UniqueFd in_{};
    /// Write end.
    UniqueFd out_{};

    Pipe() = default;

    /// Creates a pipe with FD_CLOEXEC set on both ends.
    /// @throws std::system_error if pipe2 fails.
    static Pipe CreatePipe();

    /// Takes ownership of the descriptors returned by pipe or pipe2.
    explicit Pipe(int fd[2]);
};

/// A deferred file descriptor operation.
class FdAction {
   public:
    /// Returns a nonnegative result on success or -1 on failure.
    virtual int Execute() = 0;
    virtual ~FdAction() = default;
};

/// Duplicates from onto to and attempts to copy the source descriptor flags.
class Dup : public FdAction {
   public:
    Dup(int from, int to) : from_(from), to_(to) {
    }

    int Execute() override {
        int code = dup2(from_, to_);
        if (code == -1) {
            return code;
        }
        fcntl(to_, F_SETFD, fcntl(from_, F_GETFD));
        return code;
    }

   private:
    int from_;
    int to_;
};

/// Closes the specified descriptor when executed.
class Close : public FdAction {
   public:
    Close(int fd) : fd_(fd) {
    }

    int Execute() override {
        return close(fd_);
    }

   private:
    int fd_;
};

/// Queues actions in order. The caller keeps their descriptors open until Apply().
class FdManager {
   public:
    template <class T>
    void AddAction(T&& act) {
        using Action = std::remove_cvref_t<T>;
        list_.emplace_back(std::make_unique<Action>(std::forward<T>(act)));
    }

    /// Stops on the first reported failure and returns false. Earlier actions remain in effect.
    bool Apply();

   private:
    std::vector<std::unique_ptr<FdAction>> list_;
};

#endif
