#include "JobManager.h"

#include "spdlog/spdlog.h"
#include "sys/wait.h"

#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <sstream>
#include <stdexcept>
#include <system_error>

sig_atomic_t JobManager::pending_ = 0;

JobManager::JobManager() {
}

void JobManager::AddJob(pid_t pid) {
    jobs_.push_back(pid);
    spdlog::debug("JobManager: registered job {} (pid={})", jobs_.size(), pid);
}

void JobManager::Handler(int code) {
    pending_ = 1;
}

void JobManager::UpdateJobs() {
    if (!pending_) {
        return;
    }

    pending_ = 0;
    for (size_t i = 0; i < jobs_.size(); ++i) {
        pid_t& pid = jobs_[i];
        if (pid == 0) {
            continue;
        }

        int status = 0;
        int code = waitpid(pid, &status, WNOHANG);

        if (code < 0) {
            const int error = errno;
            throw std::system_error(
                error, std::generic_category(), "waitpid: background pid=" + std::to_string(pid));
        }

        if (code == 0) {
            continue;
        }
        SendMessage(i + 1, pid, status);
        pid = 0;
    }

    while (!jobs_.empty() && jobs_.back() == 0) {
        jobs_.pop_back();
    }
}

std::string JobManager::GetMessage() {
    if (message_.empty()) {
        throw std::logic_error("JobManager: no pending messages");
    }
    std::string str = message_.back();
    message_.pop_back();
    return str;
}

void JobManager::SendMessage(size_t jobId, pid_t pid, int status) {
    std::stringstream ss;
    std::string terminate;
    if (WIFEXITED(status)) {
        terminate = "exited with code";
        status = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        terminate = "signaled by signal";
        status = WTERMSIG(status);
    }
    ss << "Job: " << jobId << ":" << pid << " " << terminate << " " << status;
    message_.emplace_back(ss.str());
    spdlog::debug("JobManager: {}", message_.back());
}
