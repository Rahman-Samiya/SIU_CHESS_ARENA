#include "scenes/PauseScene.h"
#include "core/Game.h"
#include "gfx/Color.h"
#include "gfx/Transform2D.h"

PauseScene::PauseScene(Game& g) : Scene(g), t_(0) {
    int x = Renderer::W / 2 - 140;
    resume_.set(x, 268, 280, 52, "Resume", col::Success);
    menu_.set(x, 334, 280, 52, "Main Menu", col::Gold);
    exit_.set(x, 400, 280, 52, "Exit Game", col::Danger);
}

void PauseScene::onEnter() { t_ = 0; }

void PauseScene::update(float dt) {
    t_ += dt;
    InputManager& in = game_.input();
    AudioManager* au = &game_.audio();
    if (resume_.update(in, dt, au)) game_.states().resume();
    else if (menu_.update(in, dt, au)) game_.states().changeState(MAIN_MENU);
    else if (exit_.update(in, dt, au)) game_.states().changeState(GAME_OVER);
}

void PauseScene::render(Renderer& r) {
    Scene* under = game_.states().scene(game_.states().pausedFrom());
    if (under) under->render(r);
    // darken: every other row is painted near-black
    for (int y = 0; y < Renderer::H; y += 2) r.fillRect(0, y, Renderer::W, y + 1, col::rgb(6, 8, 16));

    float s = easeOutBack(clampf(t_ / 0.35f, 0, 1));
    int hw = (int)(220 * s), hh = (int)(170 * s);
    int cx = Renderer::W / 2, cy = 330;
    if (hw < 20) return;
    ui::panel(r, cx - hw, cy - hh, cx + hw, cy + hh, s > 0.95f ? "GAME PAUSED" : "");
    if (s < 0.95f) return;
    r.text(cx, cy - hh + 54, std::string("Paused during: ") + stateName(game_.states().pausedFrom()), col::TextDim, 15, ALIGN_CENTER);
    resume_.render(r);
    menu_.render(r);
    exit_.render(r);
    r.text(cx, cy + hh - 28, "Press Esc to resume", col::TextDim, 15, ALIGN_CENTER);
}
