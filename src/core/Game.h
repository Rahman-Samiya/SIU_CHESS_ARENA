// ============================================================================
//  Game.h - owns every subsystem and runs the main loop:
//
//      while running:
//          input.update()               (poll keyboard/mouse)
//          states.update(dt)            (FSM -> active scene logic)
//          renderer.beginFrame()        (draw into hidden page)
//          states.render(renderer)
//          renderer.endFrame()          (flip pages = double buffering)
//          sleep to hold ~60 FPS
// ============================================================================
#pragma once
#include "core/GameStateManager.h"
#include "core/InputManager.h"
#include "core/AudioManager.h"
#include "core/TournamentData.h"
#include "gfx/Renderer.h"
#include <string>

class Game {
public:
    Game();
    int run(int argc, char** argv);

    Renderer& renderer() { return renderer_; }
    InputManager& input() { return input_; }
    GameStateManager& states() { return states_; }
    TournamentData& data() { return data_; }
    const TournamentData& data() const { return data_; }
    AudioManager& audio() { return audio_; }

    float time() const { return time_; }            // seconds since start
    void requestQuit() { running_ = false; }
    void showToast(const std::string& msg, int color, float seconds = 2.6f);
    // Resets all tournament data and returns to the campus (Restart Tournament).
    void startNewTournament();
    // Fills in demo players so a scene can be opened directly (Quick Match / --shot).
    void setupDemoData(bool matchDone);

    bool showCollision;   // F1: draw collision boxes
    bool showFps;         // F2: frame-rate counter

private:
    void registerScenes();
    void handleGlobalKeys();
    void renderOverlay();
    int runScreenshot(int argc, char** argv);

    Renderer renderer_;
    InputManager input_;
    AudioManager audio_;
    TournamentData data_;
    GameStateManager states_;

    bool running_;
    float time_;
    float fps_;
    std::string toast_;
    int toastColor_;
    float toastTime_;
};
