// ============================================================================
//  MainMenuScene.h - animated title screen.
//  Background: dusk sky, SIU skyline silhouette and a chessboard floor drawn
//  with a perspective projection (x' = f*x/z), filled by the scan-line
//  algorithm. Foreground: drifting, rotating chess pieces and menu buttons
//  (mouse or Up/Down + Enter).
// ============================================================================
#pragma once
#include "core/Scene.h"
#include "gfx/Renderer.h"
#include "ui/Widgets.h"
#include <vector>

class MainMenuScene : public Scene {
public:
    explicit MainMenuScene(Game& g);
    void onEnter();
    void update(float dt);
    void render(Renderer& r);
    bool pausable() const { return false; }
private:
    struct Floater { float x, y, vx, vy, angle, spin, size; int type; bool white; };
    void buildBackground(Renderer& r);
    void activate(int index);
    CachedImage bg_;
    bool bgReady_;
    std::vector<ui::Button> buttons_;
    std::vector<Floater> floaters_;
    int focus_;
    float t_;
};
