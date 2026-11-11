#include "scenes/GameOverScene.h"
#include "core/Game.h"
#include "gfx/Color.h"
#include "gfx/PieceRenderer.h"
#include <windows.h>
#include <cmath>

GameOverScene::GameOverScene(Game& g) : Scene(g), t_(0), nextFirework_(0) {
    menu_.set(Renderer::W / 2 - 290, 560, 270, 54, "Main Menu", col::Gold);
    quit_.set(Renderer::W / 2 + 20, 560, 270, 54, "Quit Game", col::Danger);
}

void GameOverScene::onEnter() {
    t_ = 0;
    nextFirework_ = 0.2f;
    fx_.clear();
}

void GameOverScene::update(float dt) {
    t_ += dt;
    fx_.update(dt);
    nextFirework_ -= dt;
    if (nextFirework_ <= 0) {
        fx_.emitFirework(frand(150, Renderer::W - 150.0f), frand(80, 260), 36, col::hsv(frand(0, 1), 0.7f, 1));
        nextFirework_ = frand(0.5f, 1.1f);
    }
    InputManager& in = game_.input();
    if (menu_.update(in, dt, &game_.audio())) game_.states().changeState(MAIN_MENU);
    if (quit_.update(in, dt, &game_.audio()) || in.pressed(VK_ESCAPE)) game_.requestQuit();
}

void GameOverScene::render(Renderer& r) {
    r.gradientRect(0, 0, Renderer::W, Renderer::H, col::rgb(10, 12, 30), col::rgb(40, 20, 50), 40);
    fx_.render(r);
    pieces::draw(r, chess::KING, true, Renderer::W / 2 - 60, 200, 120, std::sin(t_) * 0.1f);
    pieces::draw(r, chess::KING, false, Renderer::W / 2 + 60, 200, 120, -std::sin(t_) * 0.1f);
    r.textShadow(Renderer::W / 2, 230, "THANK YOU FOR PLAYING", col::GoldLight, 46, ALIGN_CENTER, FONT_BOLD, col::Black, 3);
    r.text(Renderer::W / 2, 290, "SIU CHESS ARENA", col::Text, 26, ALIGN_CENTER, FONT_SERIF);

    const TournamentData& d = game_.data();
    std::string summary;
    if (d.matchFinished && d.winnerIndex >= 0) summary = "Champion: " + d.winnerName() + "   |   Runner-up: " + d.loserName();
    else if (d.matchFinished) summary = "Final result: draw between " + d.names[0] + " and " + d.names[1];
    if (!summary.empty()) r.text(Renderer::W / 2, 340, summary, col::Gold, 20, ALIGN_CENTER, FONT_BOLD);

    r.text(Renderer::W / 2, 400, "Computer Graphics Lab Project  -  Sylhet International University", col::TextDim, 18, ALIGN_CENTER);
    r.text(Renderer::W / 2, 430, "C++  |  graphics.h (WinBGIm)  |  Hand-written chess rules engine", col::TextDim, 17, ALIGN_CENTER);
    r.text(Renderer::W / 2, 460, "DDA - Bresenham - Midpoint Circle - Scan-line Fill - Boundary Fill - Clipping - 2D Transforms",
           col::rgb(140, 150, 180), 15, ALIGN_CENTER);
    menu_.render(r);
    quit_.render(r);
}
