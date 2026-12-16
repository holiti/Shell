#include "FdUtility.h"

#include "spdlog/spdlog.h"

#include <cerrno>
#include <fcntl.h>
#include <system_error>
#include <unistd.h>

[[noreturn]] static void SystemFail(const char* str) {
    throw std::system_error(errno, std::generic_category(), str);
}

UniqueFd::UniqueFd(UniqueFd&& other) {
    *this = std::move(other);
}

UniqueFd& UniqueFd::operator=(UniqueFd&& other) {
    if (this == &other) {
        return *this;
    }

    Reset();
    fd_ = other.Release();
    return *this;
}

void UniqueFd::Reset(int fd) {
    if (fd == fd_) {
        return;
    }

    if (fd_ != -1) {
        close(fd_);
    }
    fd_ = fd;
}

ScopeRedirect::ScopeRedirect(int target, int fd) : flags_(fcntl(target, F_GETFD)) {
    if (flags_ == -1) {
        spdlog::error("ScopeRedirect: bad fcntl(F_GETFD)");
        SystemFail("fcntl(F_GETFD)");
    }
    save_.Reset(dup(target));
    if (save_.Get() == -1) {
        spdlog::error("ScopeRedirect: error dup.");
        SystemFail("ScopeRedirect: dup");
    }

    target_ = dup2(fd, target);
    if (target_ == -1) {
        spdlog::error("ScopeRedirect: error dup2.");
        SystemFail("ScopeRedirect: dup2");
    }
}

ScopeRedirect::~ScopeRedirect() {
    if (save_) {
        int code = dup2(save_.Get(), target_);
        if (code == -1) {
            spdlog::error("ScopeRedirect: bad dup2({},{})", save_.Get(), target_);
        }
        code = fcntl(target_, F_SETFD, flags_);
        if (code == -1) {
            spdlog::error("ScopeRedirect: bad fcntl");
        }
    }
}

bool FdManager::Apply() {
    for (auto& e : list_) {
        int code = e.get()->Execute();
        if (code < 0) {
            return false;
        }
    }
    return true;
}

Pipe::Pipe(int fd[2]) : in_(fd[0]), out_(fd[1]) {
}

Pipe Pipe::CreatePipe() {
    int fd[2];
    if (pipe2(fd, O_CLOEXEC) == -1) {
        SystemFail("Bad pipe2");
    }

    spdlog::debug("Created pipe (read fd {}, write fd {})", fd[0], fd[1]);
    return Pipe{fd};
}

UniqueFd OpenFile(const char* name, int flags, int mode) {
    int fd = open(name, flags, mode);

    if (fd == -1) {
        spdlog::error("Error when open file {}, errno = {}", name, errno);
        SystemFail(name);
    }

    spdlog::debug("Opened {} as fd {}", name, fd);
    return UniqueFd{fd};
}
