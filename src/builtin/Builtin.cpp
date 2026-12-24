#include "Builtin.h"

#include "spdlog/spdlog.h"

#include <cstdlib>
#include <functional>
#include <iostream>
#include <map>
#include <unistd.h>

const std::map<std::string, std::function<Builtin::Handler>> Builtin::builtin_ = {
  {"cd", Builtin::Cd}, {"exit", Builtin::Exit}, {"chuni2-cave", Builtin::Chuni2_cave}};

bool Builtin::IsBuiltinCmd(const std::string& str) {
    return builtin_.contains(str);
}

int Builtin::RunBuiltin(const std::string& name, char** argv) {
    return builtin_.at(name)(argv);
}

size_t Builtin::CountArgument(char** argv) {
    if (argv == nullptr) {
        return 0;
    }
    size_t res = 0;
    while (argv[res] != nullptr) {
        ++res;
    }
    return res;
}

void Builtin::PrintError(const char* msg) {
    spdlog::error("Builtin: {}", msg);
    std::cerr << msg << '\n';
}

int Builtin::Cd(char** argv) {
    size_t argc = CountArgument(argv);

    if (argc < 1) {
        PrintError("cd: too many arguments");
        return 1;
    }

    if (argc > 2) {
        PrintError("cd: too few arguments");
        return 1;
    }

    const char* path = argv[1];
    if (argc == 1) {
        path = std::getenv("HOME");
    }

    if (argc == 1 && !path) {
        PrintError("cd: HOME not set");
        return 1;
    }

    if (chdir(path) == -1) {
        const int error = errno;

        std::string msg = std::string("cd: ") + path + ": " + std::strerror(error);

        PrintError(msg.c_str());
        return 1;
    }

    spdlog::debug("Builtin: cd: changed directory to '{}'", path);

    return 0;
}

int Builtin::Exit(char** argv) {
    size_t argc = CountArgument(argv);

    if (argc > 1) {
        PrintError("exit: too many arguments");
        return 1;
    }

    exit(0);
}

int Builtin::Chuni2_cave(char** argv) {
    if (chdir(CHUNI2_CAVE_DIR) == -1) {
        spdlog::error("chuni2_cave: chdir failed");
        return 1;
    }

    execv("./main", argv);

    spdlog::error("chuni2_cave: execv failed");
    return 127;
}
