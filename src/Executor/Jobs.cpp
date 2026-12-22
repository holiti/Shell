#include "Jobs.h"

#include "Shell.h"
#include "spdlog/spdlog.h"

#include <cerrno>
#include <string>
#include <sys/wait.h>
#include <system_error>
#include <unistd.h>

[[noreturn]] static void SystemError(const char* operation, pid_t pid) {
    const int error = errno;
    const auto message = std::string(operation) + " (pid=" + std::to_string(pid) + ")";
    throw std::system_error(error, std::generic_category(), message);
}

pid_t JobGroup::AddJob(Job jb) {
    ccode_ = -1;
    jobs_.emplace_back(jb);
    if (pgid_ == 0) {
        pgid_ = jb.pid_;
    }

    if (GetPGid(jb.pid_) == GetPGid(0)) {
        SetPGid(jb.pid_, pgid_);
    }

    SetTerminal(pgid_);
    spdlog::debug("JobGroup: registered pid={} pgid={}", jb.pid_, pgid_);
    return jb.pid_;
}

void JobGroup::AddToGroup() {
    pid_t pid = getpid();
    if (pgid_ != 0) {
        SetPGid(pid, pgid_);
    } else {
        // pgid_ not initialized in main process
        SetPGid(pid, 0);
        pgid_ = pid;
    }
    SetTerminal(pgid_);
}

void JobGroup::AddCompleted(int code) {
    ccode_ = code;
}

int JobGroup::WaitJobs() {
    int code = 0;
    for (const auto& jb : jobs_) {
        pid_t pid;
        do {
            pid = waitpid(jb.pid_, &code, 0);
        } while (pid == -1 && errno == EINTR);

        if (pid == -1) {
            SystemError("waitpid", jb.pid_);
        }
        if (WIFSIGNALED(code)) {
            spdlog::debug("JobGroup: pid={} terminated by signal {}", pid, WTERMSIG(code));
        } else if (WIFEXITED(code)) {
            spdlog::debug("JobGroup: pid={} exited with code {}", pid, WEXITSTATUS(code));
        }
    }
    if (WIFEXITED(code)) {
        code = WEXITSTATUS(code);
    } else if (WIFSIGNALED(code)) {
        code = 128 + WTERMSIG(code);
    }

    if (mode_ == Mode::kForeground) {
        SetTerminal(GetPGid(0));
    }

    if (ccode_ == -1) {
        return code;
    }
    return ccode_;
}

pid_t JobGroup::GetPGid(pid_t pid) {
    pid_t code = getpgid(pid);
    if (code == -1) {
        SystemError("getpgid", pid);
    }
    return code;
}

void JobGroup::SetPGid(pid_t pid, pid_t pgid) {
    pid_t code = setpgid(pid, pgid);
    if (code == -1) {
        SystemError("setpgid", pid);
    }
}

void JobGroup::SetTerminal(pid_t pgid) const {
    if (mode_ == Mode::kForeground) {
        spdlog::trace("JobGroup: requesting terminal for pgid={}", pgid);
        Shell::Instant().GetTerminal().SetGroupPid(pgid);
    }
}
