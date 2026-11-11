// ============================================================================
//  InstructionsScene.h - controls, story overview and chess rules summary.
// ============================================================================
#pragma once
#include "core/Scene.h"
#include "ui/Widgets.h"

class InstructionsScene : public Scene {
public:
    explicit InstructionsScene(Game& g);
    void update(float dt);
    void render(Renderer& r);
    bool pausable() const { return false; }
private:
    ui::Button back_;
};
