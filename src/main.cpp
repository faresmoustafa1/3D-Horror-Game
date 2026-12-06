// =============================================================================
// main.cpp - Program entry point. Picks the project root (for assets and
// shaders), creates the Game and runs it.
//
// Command line options:
//   --root <dir>   folder that contains assets/ and shaders/
//   --fps <n>      start with a frame cap (0 = VSync, -1 = unlimited, e.g. 30)
// =============================================================================
#include "core/Game.h"
#include "core/Paths.h"

#include <iostream>

int main(int argc, char** argv)
{
    // Print log lines immediately (even when output is redirected to a file).
    std::cout.setf(std::ios::unitbuf);

    Paths::init(argc, argv);

    Game game(argc, argv);
    if (!game.init()) {
        std::cerr << "[main] Initialization failed. See the messages above.\n";
        return 1;
    }
    game.run();
    return 0;
}
