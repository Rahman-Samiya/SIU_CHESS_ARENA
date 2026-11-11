// ============================================================================
//  GameOverScene.h - closing credits / thank-you screen (GAME_OVER state).
// ============================================================================
#pragma once
#include "core/Scene.h"
#include "gfx/ParticleSystem.h"
#include "ui/Widgets.h"

class GameOverScene : public Scene {
public:
    explicit GameOverScene(Game& g);
    void onEnter();
    void update(float dt);
    void render(Renderer& r);
    bool pausable() const { return false; }
private:
    ui::Button menu_, quit_;
    ParticleSystem fx_;
    float t_, nextFirework_;
};
