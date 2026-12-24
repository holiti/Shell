#include "Executor.h"

#include "AST.h"
#include "Builtin.h"
#include "FdUtility.h"
#include "Jobs.h"
#include "Shell.h"
#include "spdlog/spdlog.h"

#include <cerrno>
#include <cstdio>
#include <exception>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string.h>
#include <system_error>
#include <unistd.h>
#include <utility>

// Report failed child setup without unwinding into the interactive command loop.
[[noreturn]] static void ChildError(const char* operation) {
    const int error = errno;
    const char* reason = strerror(error);
    spdlog::error("Executor: {} failed: {} (errno={})", operation, reason, error);
    std::fprintf(stderr, "%s: %s\n", operation, reason);
    fflush(stderr);
    _exit(1);
}

[[noreturn]] static void ChildError(const std::exception& ex) {
    spdlog::error("Executor: {}", ex.what());
    std::fprintf(stderr, "%s\n", ex.what());
    _exit(1);
}

int Executor::Execute(const List& list) {
    int code = 0;
    for (const auto& e : list.list_) {
        code = ExecuteAndOr(e);
    }
    return code;
}

int Executor::ExecuteAndOr(const AndOr& list) {
    int code = 0;
    if (list.is_bg_process_) {
        pid_t pid = fork();
        if (pid == -1) {
            throw std::system_error(errno, std::generic_category(), "fork: background chain");
        }
        if (pid != 0) {
            Shell::Instant().GetJobManager().AddJob(pid);
            return 0;
        }
    }
    try {
        for (const auto& [sep, pipe] : list.list_) {
            using Sep = AndOr::Separator;
            if (sep == Sep::kNull || (code != 0 && sep == Sep::kOr) ||
                (code == 0 && sep == Sep::kAnd)) {
                code = ExecutePipeline(pipe, list.is_bg_process_);
            }
        }

    } catch (std::exception& ex) {
        if (list.is_bg_process_) {
            ChildError(ex);
        }
        throw;
    }

    if (list.is_bg_process_) {
        _exit(code);
    }
    return code;
}

int Executor::ExecutePipeline(const Pipeline& list, bool is_bg) {
    spdlog::debug("Executor: starting pipeline (stages={})", list.list_.size());

    int code = 0;
    UniqueFd prev_fd;
    JobGroup gr(is_bg ? JobGroup::Mode::kBackground : JobGroup::Mode::kForeground);

    for (size_t i = 0; i < list.list_.size(); ++i) {
        Pipe pipe;
        if (i + 1 < list.list_.size()) {
            pipe = Pipe::CreatePipe();
        }

        FdManager mgr;
        if (prev_fd) {
            mgr.AddAction(Dup(prev_fd.Get(), 0));
            mgr.AddAction(Close(prev_fd.Get()));
        }
        if (pipe.out_) {
            mgr.AddAction(Dup(pipe.out_.Get(), 1));
            mgr.AddAction(Close(pipe.out_.Get()));
            mgr.AddAction(Close(pipe.in_.Get()));
        }

        pid_t current_pid = LaunchCommand(list.list_[i], mgr, gr);
        prev_fd = std::move(pipe.in_);
    }
    return gr.WaitJobs();
}

pid_t Executor::LaunchCommand(const Command& obj, FdManager& mgr, JobGroup& gr) {
    return std::visit(
        [this, &mgr, &gr](const auto& obj) { return LaunchCommand(obj, mgr, gr); }, obj);
}

pid_t Executor::LaunchCommand(const Simple& cmd, FdManager& mgr, JobGroup& gr) {
    UniqueFd input;
    UniqueFd output;

    std::unique_ptr<char*[]> args = MakeArgs(cmd);

    // костыльчики
    bool builtin_ = false;
    if (Builtin::IsBuiltinCmd(cmd.list_.front()) && cmd.list_.front() != "chuni2-cave") {
        gr.AddCompleted(Builtin::RunBuiltin(cmd.list_.front(), args.get()));
        return 0;
    }

    if (cmd.list_.front() == "chuni2-cave") {
        builtin_ = true;
    }

    pid_t pid = fork();
    if (pid == -1) {
        throw std::system_error(errno, std::generic_category(), "fork: simple command");
    }
    if (pid == 0) {
        try {
            Redirect(input, output, cmd.in_, cmd.out_, mgr);
            if (!mgr.Apply()) {
                ChildError("apply file descriptor actions");
            }
            gr.AddToGroup();
            Shell::Instant().GetSignalManager().DefaultSignals();
        } catch (std::exception& ex) {
            ChildError(ex);
        }

        if (builtin_) {
            Builtin::RunBuiltin(args[0], args.get());
        } else {
            execvp(args[0], args.get());
        }
        ChildError("execvp");
    }
    gr.AddJob(Job(cmd.list_.front(), pid));
    return pid;
}

pid_t Executor::LaunchCommand(const Group& group, FdManager& mgr, JobGroup& gr) {
    UniqueFd input;
    UniqueFd output;

    Redirect(input, output, group.in_, group.out_, mgr);

    pid_t pid = fork();
    if (pid == -1) {
        throw std::system_error(errno, std::generic_category(), "fork: command group");
    }

    if (pid == 0) {
        try {
            if (!mgr.Apply()) {
                ChildError("apply file descriptor actions");
            }
            gr.AddToGroup();
            _exit(Execute(*group.list_));
        } catch (std::exception& ex) {
            ChildError(ex);
        }
    }
    gr.AddJob(Job("group", pid));
    return pid;
}

std::unique_ptr<char*[]> Executor::MakeArgs(const Simple& obj) {
    auto res = std::make_unique<char*[]>(obj.list_.size() + 1);
    res[obj.list_.size()] = nullptr;

    for (size_t i = 0; i < obj.list_.size(); ++i) {
        res[i] = const_cast<char*>(obj.list_[i].c_str());
    }
    return res;
}

void Executor::Redirect(
    UniqueFd& input, UniqueFd& output, const std::optional<Redirection>& in,
    const std::optional<Redirection>& out, FdManager& mgr) {
    using Kind = Redirection::Kind;
    if (in || out) {
        spdlog::trace(
            "Executor: redirections (input={}, output={})", in.has_value(), out.has_value());
    }
    if (in != std::nullopt) {
        if (in.value().dir_ == Kind::kInput) {
            input = OpenFile(in.value().name_.c_str(), O_RDONLY);
        } else {
            spdlog::warn("HereDoc: not implemented.");
            throw std::runtime_error("Not implemented");
        }

        mgr.AddAction(Dup(input.Get(), 0));
        mgr.AddAction(Close(input.Get()));
    }

    if (out != std::nullopt) {
        if (out.value().dir_ == Kind::kOutput) {
            output = OpenFile(out.value().name_.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
        } else {
            output = OpenFile(out.value().name_.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0666);
        }
        mgr.AddAction(Dup(output.Get(), 1));
        mgr.AddAction(Close(output.Get()));
    }
}
