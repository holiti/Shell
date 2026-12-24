#ifndef GUI_
#define GUI_

#include "Game.h"
#include "constant.h"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>

extern Game game;

class GUI {
    void drawLine(short);
    void RanderGame(const GInfo&);
    void RanderMenu(const GInfo&);
    void RanderWin(int);

   public:
    GUI() {
        std::cout << "\033[?25l" << std::flush;
    }

    void Rander();

    ~GUI() {
        std::cout << "\033[?25h" << std::flush;
    }
};

#endif
