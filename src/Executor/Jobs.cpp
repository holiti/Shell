#include "Jobs.h"

#include "Shell.h"
#include "spdlog/spdlog.h"

#include <cerrno>
#include <sys/wait.h>
#include <system_error>
#include <unistd.h>

static void SystemError(const char* msg) {
    int erno = errno;
    spdlog::error("SystemError: {}, {}", msg, strerror(erno));
    throw std::system_error(erno, std::generic_category(), msg);
}

pid_t JobGroup::AddJob(Job jb) {
    jobs_.emplace_back(jb);
    if (pgid_ == 0) {
        pgid_ = jb.pid_;
    }

    if (GetPGid(jb.pid_) == GetPGid(0)) {
        SetPGid(jb.pid_, pgid_);
    }

    SetTerminal(pgid_);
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

int JobGroup::WaitJobs() {
    int code = 0;
    for (const auto& jb : jobs_) {
        pid_t pid = waitpid(jb.pid_, &code, 0);
        if (pid == -1) {
            SystemError("waitpid");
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
    return code;
}

pid_t JobGroup::GetPGid(pid_t pid) {
    pid_t code = getpgid(pid);
    if (code == -1) {
        SystemError("setpgid");
    }
    return code;
}

void JobGroup::SetPGid(pid_t pid, pid_t pgid) {
    pid_t code = setpgid(pid, pgid);
    if (code == -1) {
        SystemError("setpgid");
    }
}

void JobGroup::SetTerminal(pid_t pgid) const {
    if (mode_ == Mode::kForeground) {
        Shell::Instant().GetTerminal().SetGroupPid(pgid);
    }
}
