// ============================================================================
//  PauseScene.h - PAUSED overlay. Draws the frozen scene underneath, darkens
//  it with alternate scanlines (a cheap 50% "transparency" effect, since BGI
//  has no alpha blending), and offers Resume / Main Menu / Exit.
// ============================================================================
#pragma once
#include "core/Scene.h"
#include "ui/Widgets.h"

class PauseScene : public Scene {
public:
    explicit PauseScene(Game& g);
    void onEnter();
    void update(float dt);
    void render(Renderer& r);
    bool pausable() const { return false; }
private:
    ui::Button resume_, menu_, exit_;
    float t_;
};
