#include "Shell.h"

int main(int argc, char** argv) {
    Shell::Init(argc, argv);
    Shell::Instant().Run();
    return 0;
}
