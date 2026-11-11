#include "scenes/MainMenuScene.h"
#include "core/Game.h"
#include "gfx/Color.h"
#include "gfx/Raster.h"
#include "gfx/PieceRenderer.h"
#include "gfx/ParticleSystem.h"
#include <windows.h>
#include <cmath>
#include <cstdlib>

static const int HORIZON = 430;

MainMenuScene::MainMenuScene(Game& g) : Scene(g), bgReady_(false), focus_(0), t_(0) {
    const char* labels[] = { "Start Tournament", "Quick Match (Demo)", "Instructions", "Exit" };
    int accents[] = { col::Gold, col::Accent, col::Accent, col::Danger };
    for (int i = 0; i < 4; ++i) {
        ui::Button b(Renderer::W / 2 - 160, 300 + i * 66, 320, 54, labels[i], accents[i]);
        buttons_.push_back(b);
    }
    for (int i = 0; i < 9; ++i) {
        Floater f;
        f.x = frand(0, (float)Renderer::W);
        f.y = frand(80, 600);
        f.vx = frand(-18, 18);
        f.vy = frand(-10, 10);
        f.angle = frand(-0.5f, 0.5f);
        f.spin = frand(-0.6f, 0.6f);
        f.size = frand(50, 90);
        f.type = 1 + i % 6;
        f.white = (i % 2) == 0;
        floaters_.push_back(f);
    }
}

void MainMenuScene::onEnter() {
    focus_ = 0;
    t_ = 0;
}

void MainMenuScene::activate(int index) {
    switch (index) {
        case 0:
            game_.data().reset();
            game_.states().changeState(CAMPUS);
            break;
        case 1:
            game_.setupDemoData(false);
            game_.states().changeState(CHESS_MATCH);
            break;
        case 2:
            game_.states().changeState(INSTRUCTIONS);
            break;
        case 3:
            game_.states().changeState(GAME_OVER);
            break;
    }
}

void MainMenuScene::update(float dt) {
    t_ += dt;
    InputManager& in = game_.input();
    if (in.pressed(VK_UP) || in.pressed('W')) { focus_ = (focus_ + 3) % 4; game_.audio().play(SFX_DIALOG); }
    if (in.pressed(VK_DOWN) || in.pressed('S')) { focus_ = (focus_ + 1) % 4; game_.audio().play(SFX_DIALOG); }
    for (size_t i = 0; i < buttons_.size(); ++i) {
        if (buttons_[i].hovered()) focus_ = (int)i;
        buttons_[i].focused = ((int)i == focus_);
        if (buttons_[i].update(in, dt, &game_.audio())) { activate((int)i); return; }
    }
    if (in.pressed(VK_RETURN) || in.pressed('E') || in.pressed(VK_SPACE)) {
        game_.audio().play(SFX_CLICK);
        activate(focus_);
        return;
    }
    for (size_t i = 0; i < floaters_.size(); ++i) {
        Floater& f = floaters_[i];
        f.x += f.vx * dt;
        f.y += f.vy * dt + std::sin(t_ + i) * 6 * dt;
        f.angle += f.spin * dt;
        if (f.x < -80) f.x = Renderer::W + 80;
        if (f.x > Renderer::W + 80) f.x = -80;
        if (f.y < 60 || f.y > 640) f.vy = -f.vy;
    }
}

// Static backdrop, drawn once and cached.
void MainMenuScene::buildBackground(Renderer& r) {
    r.gradientRect(0, 0, Renderer::W, HORIZON, col::rgb(14, 18, 48), col::rgb(150, 70, 90), 60);
    // stars
    std::srand(7);
    for (int i = 0; i < 160; ++i) {
        int x = std::rand() % Renderer::W, y = std::rand() % 300;
        r.putPixel(x, y, col::lerp(col::White, col::rgb(255, 230, 160), (std::rand() % 100) / 100.0f));
    }
    // CG ALGORITHM: midpoint circle (filled) - the moon, with a midpoint
    // circle outline as its halo.
    raster::fillCircleMidpoint(980, 110, 42, col::rgb(250, 240, 210));
    raster::fillCircleMidpoint(995, 100, 38, col::rgb(232, 222, 196));
    raster::circleMidpoint(980, 110, 52, col::rgb(110, 90, 120));

    // SIU skyline silhouette (main building with tower + side blocks)
    int sil = col::rgb(30, 22, 48);
    r.fillRect(120, 300, 360, HORIZON, sil);
    r.fillRect(360, 250, 840, HORIZON, sil);
    r.fillRect(840, 290, 1080, HORIZON, sil);
    r.fillRect(560, 190, 640, 250, sil);
    std::vector<Vec2> roof(3);
    roof[0] = Vec2(550, 192); roof[1] = Vec2(650, 192); roof[2] = Vec2(600, 150);
    r.fillPolygon(roof, sil);
    for (int row = 0; row < 3; ++row)
        for (int c = 0; c < 22; ++c) {
            int x = 380 + c * 21, y = 268 + row * 46;
            if ((c * 7 + row * 3) % 5 == 0) continue;
            r.fillRect(x, y, x + 10, y + 18, (c + row) % 3 ? col::rgb(255, 214, 120) : col::rgb(200, 170, 110));
        }
    // trees
    for (int i = 0; i < 9; ++i) {
        int x = 40 + i * 140 + (i % 2) * 30;
        r.fillCircle(x, HORIZON - 22, 30, col::rgb(20, 30, 40));
    }

    // CG ALGORITHM: perspective projection + scan-line polygon fill.
    // The floor is an 8 x 12 chessboard lying on the plane y = -1. Each
    // corner (X, Z) is projected with x' = cx + f*X/Z, y' = horizon + f*1/Z.
    r.fillRect(0, HORIZON, Renderer::W, Renderer::H, col::rgb(20, 16, 30));
    const float f = 260.0f, cx = Renderer::W / 2.0f;
    for (int zi = 0; zi < 12; ++zi)
        for (int xi = -8; xi < 8; ++xi) {
            float z0 = 1.0f + zi * 0.75f, z1 = z0 + 0.75f;
            float x0 = xi * 0.75f, x1 = x0 + 0.75f;
            std::vector<Vec2> q(4);
            q[0] = Vec2(cx + f * x0 / z0, HORIZON + f * 1.0f / z0);
            q[1] = Vec2(cx + f * x1 / z0, HORIZON + f * 1.0f / z0);
            q[2] = Vec2(cx + f * x1 / z1, HORIZON + f * 1.0f / z1);
            q[3] = Vec2(cx + f * x0 / z1, HORIZON + f * 1.0f / z1);
            bool light = ((xi + zi) & 1) != 0;
            float fog = clampf(zi / 12.0f, 0, 1);
            int c = light ? col::rgb(200, 170, 130) : col::rgb(70, 45, 40);
            raster::fillPolygonScanline(q, col::lerp(c, col::rgb(60, 40, 70), fog * 0.85f));
        }
    r.gradientRect(0, HORIZON, Renderer::W, HORIZON + 30, col::rgb(110, 60, 90), col::rgb(60, 40, 70), 6);
}

void MainMenuScene::render(Renderer& r) {
    if (!bgReady_) {
        buildBackground(r);
        bg_.capture(0, 0, Renderer::W - 1, Renderer::H - 1);
        bgReady_ = true;
    } else {
        bg_.draw(0, 0);
    }
    // CG TRANSFORM: rotation + scaling - floating pieces spin while drifting.
    for (size_t i = 0; i < floaters_.size(); ++i) {
        const Floater& f = floaters_[i];
        pieces::silhouette(r, (chess::PieceType)f.type, col::rgb(10, 10, 20), f.x + 6, f.y + 8, f.size, f.angle);
        pieces::draw(r, (chess::PieceType)f.type, f.white, f.x, f.y, f.size, f.angle);
    }

    // Title with a gentle pulsing scale.
    float pulse = 1.0f + 0.03f * std::sin(t_ * 2.0f);
    int px = (int)(70 * pulse);
    r.text(Renderer::W / 2 + 4, 92 + 5, "SIU CHESS ARENA", col::rgb(40, 20, 10), px, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    r.text(Renderer::W / 2, 92, "SIU CHESS ARENA", col::GoldLight, px, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    r.line(Renderer::W / 2 - 300, 140, Renderer::W / 2 + 300, 140, col::Gold, 2);
    r.text(Renderer::W / 2, 160, "An Interactive Campus-Based Chess Tournament Simulation", col::Text, 22, ALIGN_CENTER, FONT_SERIF);
    r.text(Renderer::W / 2, 194, "Sylhet International University  -  Chess Championship 2026", col::TextDim, 17, ALIGN_CENTER);

    // Knight emblem rotating back and forth beside the title.
    float sway = std::sin(t_ * 1.5f) * 0.25f;
    pieces::draw(r, chess::KNIGHT, true, 230, 130, 96, sway);
    pieces::draw(r, chess::KNIGHT, false, Renderer::W - 230, 130, 96, -sway);

    r.fillRoundRect(Renderer::W / 2 - 190, 282, Renderer::W / 2 + 190, 570, 20, col::rgb(12, 14, 30));
    r.roundRect(Renderer::W / 2 - 190, 282, Renderer::W / 2 + 190, 570, 20, col::GoldDark, 2);
    for (size_t i = 0; i < buttons_.size(); ++i) buttons_[i].render(r);

    r.text(Renderer::W / 2, 596, "Mouse or  W/S  Up/Down  +  Enter", col::TextDim, 15, ALIGN_CENTER);
    r.text(Renderer::W / 2, Renderer::H - 30, "Computer Graphics Lab Project   |   C++  &  graphics.h (WinBGIm)",
           col::rgb(150, 140, 170), 15, ALIGN_CENTER);
}
