// ============================================================================
//  GameStateManager.h - the finite-state machine that owns all scenes.
//
//  * changeState() only succeeds when the transition guard for the target
//    state is satisfied (e.g. CHESS_MATCH requires both players registered and
//    the judge's briefing completed). Blocked requests are refused with a
//    reason, so the story can never be skipped.
//  * Scene changes are animated: a rotated square ("diamond") is scaled up from
//    the screen center to cover the old scene, the scene is swapped, then the
//    diamond scales back down (scaling + rotation transformations).
//  * PAUSED is an overlay: the paused scene is still drawn underneath but no
//    longer updated.
// ============================================================================
#pragma once
#include "core/GameState.h"
#include <string>

class Game;
class Scene;
class Renderer;

class GameStateManager {
public:
    explicit GameStateManager(Game& game);
    ~GameStateManager();

    void registerScene(GameState s, Scene* scene);   // takes ownership
    Scene* scene(GameState s) const { return scenes_[s]; }

    bool canEnter(GameState next, std::string* whyNot = 0) const;
    bool changeState(GameState next);                // animated, guarded
    void forceState(GameState next);                 // immediate, unguarded (debug / startup)

    void pause();
    void resume();
    GameState current() const { return current_; }
    GameState pausedFrom() const { return pausedFrom_; }
    bool transitioning() const { return phase_ != 0; }

    void update(float dt);
    void render(Renderer& r);

private:
    void renderTransition(Renderer& r, float coverage);
    void switchNow(GameState next);

    Game& game_;
    Scene* scenes_[STATE_COUNT];
    GameState current_, pending_, pausedFrom_;
    int phase_;      // 0 = idle, 1 = covering old scene, 2 = revealing new scene
    float t_;
};
