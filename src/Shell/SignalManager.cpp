#include "SignalManager.h"

#include "JobManager.h"
#include "spdlog/spdlog.h"

#include <cerrno>
#include <csignal>
#include <cstring>

static void SetSignal(int signal, const struct sigaction& action, struct sigaction& previous) {
    if (sigaction(signal, &action, &previous) == -1) {
        const int error = errno;
        spdlog::warn(
            "SignalManager: sigaction({}) failed: {} (errno={})", signal, std::strerror(error),
            error);
    }
}

SignalManager::SignalManager() : mode_(Mode::Cmd) {
    sigAction new_{0};
    sigAction old_{0};

    new_.sa_handler = JobManager::Handler;
    sigact_[SIGCHLD] = {new_, old_};

    new_.sa_handler = SIG_IGN;
    sigact_[SIGINT] = {new_, old_};
    sigact_[SIGTTOU] = {new_, old_};
    sigact_[SIGTTIN] = {new_, old_};
    sigact_[SIGTSTP] = {new_, old_};
    sigact_[SIGCONT] = {new_, old_};
    ShellSignals();
}

void SignalManager::ShellSignals() {
    if (mode_ == Mode::Shell) {
        spdlog::trace("SignalManager: ShellSignals skipped (mode=Shell)");
        return;
    }

    for (auto& [k, val] : sigact_) {
        SetSignal(k, val.first, val.second);
    }
    mode_ = Mode::Shell;
}

void SignalManager::DefaultSignals() {
    if (mode_ == Mode::Cmd) {
        spdlog::trace("SignalManager: DefaultSignals skipped (mode=Cmd)");
        return;
    }

    for (auto& [k, val] : sigact_) {
        SetSignal(k, val.second, val.first);
    }
    mode_ = Mode::Cmd;
}
