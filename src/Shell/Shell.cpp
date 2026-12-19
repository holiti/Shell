#include "Shell.h"

#include "AST.h"
#include "Console.h"
#include "History.h"
#include "JobManager.h"
#include "SignalManager.h"
#include "Terminal.h"
#include "Tokenizer.h"
#include "spdlog/sinks/basic_file_sink.h"
#include "spdlog/spdlog.h"

#include <cstdio>
#include <exception>
#include <utility>

// Configure the log before the Shell members install signal handlers.
static bool ConfigureLogging() {
    try {
        auto logger = spdlog::basic_logger_mt("file_logger", "data/logs/shell.log", false);
        logger->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [pid %P] [%l] %v");
        logger->set_level(spdlog::level::debug);
        // Do not leave buffered records behind across fork(), execvp() or _exit().
        logger->flush_on(spdlog::level::debug);
        spdlog::set_default_logger(std::move(logger));
        return true;
    } catch (const spdlog::spdlog_ex& ex) {
        // Prevent the default console logger from writing into a command's stdout.
        spdlog::set_level(spdlog::level::off);
        std::fprintf(stderr, "Shell: file logging disabled: %s\n", ex.what());
        return false;
    }
}

Shell::Shell() {
    spdlog::info("Shell: initialized");
}

History& Shell::GetHistory() {
    return history_;
}

Terminal& Shell::GetTerminal() {
    return term_;
}

JobManager& Shell::GetJobManager() {
    return jobm_;
}

SignalManager& Shell::GetSignalManager() {
    return sig_;
}

void Shell::Run() {
    int code = 0;
    while (1) {
        try {
            term_.SetUnCanonical();
            std::string s = con_.ReadString(code);
            if (s == "exit") {
                spdlog::info("Shell: exit requested");
                break;
            }
            List tree = Parser(Tokenizer(s)).MakeAst();
            term_.SetCanonical();
            code = exec_.Execute(tree);
        } catch (const std::exception& ex) {
            spdlog::error("Shell: {}", ex.what());
            con_.AddMessage(ex.what());
            code = 1;
        }
    }
}

Shell& Shell::Instant() {
    [[maybe_unused]] static const bool logging_enabled = ConfigureLogging();
    static Shell shell_;
    return shell_;
}
