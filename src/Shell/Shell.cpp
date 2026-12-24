#include "Shell.h"

#include "AST.h"
#include "ArgParser.h"
#include "Console.h"
#include "History.h"
#include "JobManager.h"
#include "SignalManager.h"
#include "Terminal.h"
#include "Tokenizer.h"
#include "spdlog/sinks/basic_file_sink.h"
#include "spdlog/sinks/stdout_color_sinks.h"
#include "spdlog/spdlog.h"

#include <exception>
#include <optional>

Shell* Shell::this_ = nullptr;

Shell::Shell(const ArgumentParser::Arguments& args) : history_(args.history_file_) {
}

Shell::~Shell() {
    term_.SetCanonical();
    sig_.DefaultSignals();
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

void Shell::Init(int argc, char** argv) {
    // loger
    auto args = ArgumentParser().Parse(argc, argv);
    std::shared_ptr<spdlog::logger> logger;

    if (args.spdlog_file_ == "console") {
        logger = spdlog::stderr_color_mt("Shell");
    } else {
        logger = spdlog::basic_logger_mt("Shell", args.spdlog_file_, true);
    }

    const auto level = args.spdlog_level_.value_or(spdlog::level::info);

    logger->set_level(level);
    logger->flush_on(level);

    logger->set_pattern("[%Y-%m-%d %T.%e] [PID %P] [%^%l%$] %v");

    spdlog::set_default_logger(logger);

    // shell
    static Shell shell_(args);
    this_ = &shell_;

    if (args.cmd_) {
        List tree = Parser(Tokenizer(*args.cmd_)).MakeAst();
        std::exit(shell_.exec_.Execute(tree));
    }
}

Shell& Shell::Instant() {
    return *this_;
}
