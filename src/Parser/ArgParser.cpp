#include "ArgParser.h"

#include "spdlog/common.h"

#include <stdexcept>
#include <string_view>
#include <unordered_set>

const std::vector<std::string_view> ArgumentParser::one_arg = {
  "-c", "--history", "--log-file", "--log-level"};

const std::vector<std::string_view> ArgumentParser::zero_arg = {"--history-binary"};

ArgumentParser::Arguments ArgumentParser::Parse(int argc, char** argv) {
    Arguments arg;
    std::unordered_set<std::string> used;
    for (int i = 1; i < argc; ++i) {
        std::string key = argv[i];
        if (used.contains(key)) {
            throw std::invalid_argument("duplicate argument");
        }

        std::string content = "";
        if (IsOneArg(key)) {
            if (i + 1 >= argc) {
                throw std::invalid_argument("no content");
            }
            content = argv[i + 1];
        }

        if (key == "-c") {
            arg.cmd_ = content;
        } else if (key == "--history") {
            arg.history_file_ = content;
        } else if (key == "--history-binary") {
            arg.history_binary_ = true;
        } else if (key == "--log-file") {
            arg.spdlog_file_ = content;
        } else if (key == "--log-level") {
            arg.spdlog_level_ = spdlog::level::from_str(content);
            if (arg.spdlog_level_ == spdlog::level::off) {
                throw std::invalid_argument("Unknown log level");
            }
        } else {
            throw std::invalid_argument("Unknown arg");
        }

        i += IsOneArg(key);
    }
    return {arg};
}

bool ArgumentParser::IsOneArg(std::string_view str) {
    for (const auto& s : one_arg) {
        if (str == s) {
            return true;
        }
    }
    return false;
}
