#include "Shell.h"

#include "History.h"
#include "Terminal.h"

Shell::Shell() {
}

History& Shell::GetHistory() {
    return history_;
}

Terminal& Shell::GetTerminal() {
    return term_;
}

Shell& Shell::Instant() {
    static Shell shell_;
    return shell_;
}
