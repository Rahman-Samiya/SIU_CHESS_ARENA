// ============================================================================
//  Scene.h - base class for every screen of the game (one per FSM state).
// ============================================================================
#pragma once
#include <string>

class Game;
class Renderer;

class Scene {
public:
    explicit Scene(Game& game) : game_(game) {}
    virtual ~Scene() {}

    virtual void onEnter() {}                 // called when the FSM switches to this scene
    virtual void onExit() {}                  // called when the FSM leaves this scene
    virtual void update(float dt) = 0;        // dt = seconds since the previous frame
    virtual void render(Renderer& r) = 0;
    // Gameplay scenes can be paused with Esc; menus cannot.
    virtual bool pausable() const { return true; }
    // Debug hook used by the --shot command line mode to jump to a specific
    // moment of a scene (e.g. "form" or "ceremony") for screenshots/tests.
    virtual void debugSetup(const std::string& /*tag*/) {}

protected:
    Game& game_;
};
