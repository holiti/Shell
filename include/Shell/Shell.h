#ifndef SHELL
#define SHELL

#include "Console.h"

#include <History.h>
#include <Terminal.h>

class Shell {
    Shell();

   public:
    Shell(const Shell&) = delete;
    Shell& operator=(const Shell&) = delete;

    // void Run();

    History& GetHistory();
    Terminal& GetTerminal();
    static Shell& Instant();

   private:
    History history_;
    Terminal term_;

    Console con_;
};

#endif
