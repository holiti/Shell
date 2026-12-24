#include "EVL.h"
#include "GUI.h"
#include "Game.h"

#include <chrono>
#include <iostream>
#include <thread>

Game game;
GUI window;
EVL evloop;

int32_t main() {
    window.Rander();

    while (1) {
        bool state = evloop.process();
        if (state) {
            window.Rander();
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}
