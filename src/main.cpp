// ============================================================================
//  SIU CHESS ARENA - An Interactive Campus-Based Chess Tournament Simulation
//  Computer Graphics Lab Project (C++ / graphics.h - WinBGIm)
//
//  Entry point. All logic lives in Game (src/core/Game.*).
//
//  Command line (optional, for testing):
//    SIU_Chess_Arena.exe --shot <STATE> <seconds> <out.bmp> [tag]
// ============================================================================
#include "core/Game.h"

int main(int argc, char** argv) {
    Game game;
    return game.run(argc, argv);
}
