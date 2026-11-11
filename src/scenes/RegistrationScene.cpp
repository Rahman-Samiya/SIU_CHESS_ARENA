// ============================================================================
//  RegistrationScene.cpp - participant registration form (see header).
// ============================================================================
#include "scenes/RegistrationScene.h"
#include "scenes/OfficeScene.h"
#include "core/Game.h"
#include "gfx/Color.h"
#include "gfx/PieceRenderer.h"
#include "world/RegistrationManager.h"
#include <windows.h>
#include <cmath>
#include <algorithm>

namespace {
const int FIELD_X = 300, FIELD_W = 600;
const int FIELD_Y[2] = { 122, 236 };
const int INK = col::rgb(204, 32, 52);
const float PI = 3.14159265f;
const float THUD_AT = 1.15f;
const float CONTINUE_AT = 1.5f;

// --- tiny stroke font for the rubber stamp ---------------------------------
// Letters live on a 4 x 6 grid; each entry is one line segment. Because the
// glyphs are plain geometry they can be scaled and rotated with a Matrix3,
// which BGI's bitmap/stroke text cannot do at arbitrary angles.
struct Seg { signed char x1, y1, x2, y2; };
const Seg GLYPH_R[] = { {0,6,0,0}, {0,0,3,0}, {3,0,4,1}, {4,1,4,2}, {4,2,3,3}, {3,3,0,3}, {2,3,4,6} };
const Seg GLYPH_E[] = { {4,0,0,0}, {0,0,0,6}, {0,6,4,6}, {0,3,3,3} };
const Seg GLYPH_G[] = { {4,1,3,0}, {3,0,1,0}, {1,0,0,1}, {0,1,0,5}, {0,5,1,6}, {1,6,3,6}, {3,6,4,5}, {4,5,4,3}, {4,3,2,3} };
const Seg GLYPH_I[] = { {1,0,3,0}, {2,0,2,6}, {1,6,3,6} };
const Seg GLYPH_S[] = { {4,1,3,0}, {3,0,1,0}, {1,0,0,1}, {0,1,0,2}, {0,2,1,3}, {1,3,3,3}, {3,3,4,4}, {4,4,4,5}, {4,5,3,6}, {3,6,1,6}, {1,6,0,5} };
const Seg GLYPH_T[] = { {0,0,4,0}, {2,0,2,6} };
const Seg GLYPH_D[] = { {0,0,0,6}, {0,0,3,0}, {3,0,4,1}, {4,1,4,5}, {4,5,3,6}, {3,6,0,6} };

const Seg* glyph(char c, int& n) {
    switch (c) {
        case 'R': n = 7; return GLYPH_R;
        case 'E': n = 4; return GLYPH_E;
        case 'G': n = 9; return GLYPH_G;
        case 'I': n = 3; return GLYPH_I;
        case 'S': n = 11; return GLYPH_S;
        case 'T': n = 2; return GLYPH_T;
        case 'D': n = 6; return GLYPH_D;
    }
    n = 0;
    return 0;
}

// Darkens whatever is on screen with a 50% checkerboard of `color`. BGI has
// no alpha blending, so an ordered dither is used: every pixel with an even
// x + y lies on one 45-degree diagonal, and those diagonals are drawn as
// 1-pixel lines.
void ditherOverlay(Renderer& r, int color) {
    for (int k = 0; k < Renderer::W + Renderer::H; k += 2)
        r.line(k, 0, k - Renderer::H, Renderer::H, color, 1);
}}

RegistrationScene::RegistrationScene(Game& g)
    : Scene(g), focus_(0), success_(false), leaving_(false), t_(0), successT_(0), shakeT_(0), thudDone_(false) {
    field_[0].set(FIELD_X, FIELD_Y[0], FIELD_W, "Player 1  -  White pieces   (W A S D + E)", 18);
    field_[1].set(FIELD_X, FIELD_Y[1], FIELD_W, "Player 2  -  Black pieces   (Arrow keys + Enter)", 18);
    field_[0].accent = col::Player1;
    field_[1].accent = col::Player2;
    cancelBtn_.set(340, 522, 220, 54, "Cancel", col::Danger);
    registerBtn_.set(640, 522, 220, 54, "Register", col::Success);
    continueBtn_.set(490, 526, 220, 50, "Continue", col::Gold);
    setupParticipantLooks(avatar_[0], avatar_[1]);
    for (int i = 0; i < 2; ++i) { avatar_[i].showLabel = false; avatar_[i].facing = FACE_DOWN; }
    fx_.gravity = 420.0f;
}

void RegistrationScene::onEnter() {
    backdrop_.release();
    for (int i = 0; i < 2; ++i) {
        field_[i].value.clear();
        field_[i].error.clear();
        field_[i].valid = false;
    }
    setFocus(0);
    success_ = false;
    leaving_ = false;
    t_ = successT_ = shakeT_ = 0;
    thudDone_ = false;
    fx_.clear();
}

void RegistrationScene::setFocus(int i) {
    focus_ = i;
    field_[0].focused = (i == 0);
    field_[1].focused = (i == 1);
}

void RegistrationScene::validateField(int i) {
    if (field_[i].value.empty()) return;          // do not nag about a field not yet filled
    field_[i].error = RegistrationManager::validateName(field_[i].value);
    if (i == 1 && field_[1].error.empty() && RegistrationManager::validateName(field_[0].value).empty())
        field_[1].error = RegistrationManager::validatePair(field_[0].value, field_[1].value);
}

bool RegistrationScene::submit() {
    std::string e0 = RegistrationManager::validateName(field_[0].value);
    std::string e1 = RegistrationManager::validateName(field_[1].value);
    if (e0.empty() && e1.empty()) e1 = RegistrationManager::validatePair(field_[0].value, field_[1].value);
    field_[0].error = e0;
    field_[1].error = e1;
    if (!e0.empty() || !e1.empty()) {
        game_.audio().play(SFX_ILLEGAL);
        shakeT_ = 0.45f;
        setFocus(e0.empty() ? 1 : 0);
        return false;
    }
    RegistrationManager::commit(game_.data(), field_[0].value, field_[1].value);
    game_.audio().play(SFX_SUCCESS);
    success_ = true;
    successT_ = 0;
    thudDone_ = false;
    setFocus(-1);
    return true;
}

void RegistrationScene::cancel() {
    if (leaving_) return;
    game_.audio().play(SFX_CLICK);
    leaving_ = game_.states().changeState(INFORMATION_OFFICE);
}

void RegistrationScene::finish() {
    if (leaving_) return;
    game_.audio().play(SFX_CLICK);
    leaving_ = game_.states().changeState(INFORMATION_OFFICE);
}

void RegistrationScene::update(float dt) {
    InputManager& in = game_.input();
    t_ += dt;
    fx_.update(dt);
    if (leaving_) return;

    if (!success_) {
        if (shakeT_ > 0) shakeT_ = std::max(0.0f, shakeT_ - dt);
        const std::string& typed = in.typed();
        for (size_t k = 0; k < typed.size(); ++k) {
            char c = typed[k];
            if (c == 27) { cancel(); return; }
            if (c == '\t') {
                validateField(focus_);
                setFocus(1 - focus_);
            } else if (c == '\r' || c == '\n') {
                if (focus_ == 0) { validateField(0); setFocus(1); }
                else if (submit()) return;
            } else if (focus_ >= 0) {
                field_[focus_].handleTyping(std::string(1, c));
            }
        }
        if (in.pressed(VK_UP) || in.pressed(VK_DOWN)) {
            validateField(focus_);
            setFocus(1 - focus_);
            game_.audio().play(SFX_DIALOG);
        }
        if (in.mouseClicked()) {
            for (int i = 0; i < 2; ++i)
                if (field_[i].contains(in.mouseX(), in.mouseY()) && focus_ != i) {
                    if (focus_ >= 0) validateField(focus_);
                    setFocus(i);
                }
        }
        // live validity check marks
        for (int i = 0; i < 2; ++i) field_[i].valid = RegistrationManager::validateName(field_[i].value).empty();
        if (field_[0].valid && field_[1].valid &&
            !RegistrationManager::validatePair(field_[0].value, field_[1].value).empty())
            field_[1].valid = false;
        if (cancelBtn_.update(in, dt, &game_.audio())) { cancel(); return; }
        if (registerBtn_.update(in, dt, &game_.audio())) { submit(); return; }
    } else {
        successT_ += dt;
        if (!thudDone_ && successT_ >= THUD_AT) {
            thudDone_ = true;
            game_.audio().play(SFX_CAPTURE);
            fx_.emitConfettiBurst(600, 386, 110, 520);
            fx_.emitSparkle(600, 386, 24, col::GoldLight);
        }
        if (successT_ >= CONTINUE_AT) {
            continueBtn_.focused = true;
            bool go = continueBtn_.update(in, dt, &game_.audio());
            if (go || in.pressed(VK_RETURN) || in.pressed('E') || in.pressed(VK_SPACE) || in.pressed(VK_ESCAPE)) finish();
        }
    }
}

// ---------------------------------------------------------------------------
void RegistrationScene::renderBackdrop(Renderer& r) {
    if (backdrop_.valid()) { backdrop_.draw(0, 0); return; }
    OfficeScene* office = static_cast<OfficeScene*>(game_.states().scene(INFORMATION_OFFICE));
    if (office) office->renderBackdrop(r);
    else r.clear(col::PanelDark);
    ditherOverlay(r, col::rgb(10, 14, 30));
    backdrop_.capture(0, 0, Renderer::W - 1, Renderer::H - 1);
}

void RegistrationScene::renderForm(Renderer& r) {
    ui::panel(r, 190, 34, 1010, 612, "SIU CHESS CHAMPIONSHIP 2026  -  Participant Registration");
    r.text(600, 86, "Sylhet International University   |   Information Office   |   Form CC-01", col::TextDim, 15, ALIGN_CENTER);

    // CG TRANSFORM: translation - an invalid submit shakes the fields left and
    // right with a decaying sine offset.
    float shake = shakeT_ > 0 ? std::sin(shakeT_ * 70.0f) * 12.0f * (shakeT_ / 0.45f) : 0.0f;
    Matrix3 shakeM = Matrix3::translation(shake, 0);
    for (int i = 0; i < 2; ++i) {
        Vec2 p = shakeM.apply(Vec2((float)FIELD_X, (float)FIELD_Y[i]));
        field_[i].x = (int)p.x;
        int iconC = field_[i].focused ? field_[i].accent : col::rgb(60, 70, 100);
        r.fillCircle(250, FIELD_Y[i] + 46, 30, col::PanelDark);
        r.circle(250, FIELD_Y[i] + 46, 30, iconC, 2);
        pieces::draw(r, chess::KING, i == 0, 250, (float)FIELD_Y[i] + 70, 50);
        field_[i].render(r, game_.time());
    }
    for (int i = 0; i < 2; ++i) field_[i].x = FIELD_X;

    // rules box
    int bx1 = 300, by1 = 344, bx2 = 900, by2 = 486;
    r.fillRoundRect(bx1, by1, bx2, by2, 10, col::PanelDark);
    r.roundRect(bx1, by1, bx2, by2, 10, col::rgb(60, 70, 100), 1);
    r.fillRect(bx1 + 1, by1 + 12, bx1 + 5, by2 - 12, col::Gold);
    r.text(bx1 + 20, by1 + 10, "Registration rules", col::Gold, 16, ALIGN_LEFT, FONT_BOLD);
    const char* rules[] = {
        "Full name, 2 - 18 characters: letters, spaces, dots, hyphens, apostrophes",
        "No digits, and at least two letters in every name",
        "The two participants must have different names",
        "Player 1 plays White and moves first; Player 2 plays Black"
    };
    for (int i = 0; i < 4; ++i) {
        r.fillCircle(bx1 + 26, by1 + 46 + i * 24, 3, col::GoldDark);
        r.text(bx1 + 38, by1 + 37 + i * 24, rules[i], col::Text, 15);
    }
    int ready = (field_[0].valid ? 1 : 0) + (field_[1].valid ? 1 : 0);
    std::string st = ready == 2 ? "Both participants ready - press Register!" :
                     (ready == 1 ? "1 of 2 names valid" : "0 of 2 names valid");
    r.text(600, 496, st, ready == 2 ? col::Success : col::TextDim, 15, ALIGN_CENTER, FONT_BOLD);

    cancelBtn_.render(r);
    registerBtn_.render(r);
    ui::hintBar(r, "Tab / Up / Down: switch field     Enter: next field / register     Esc: cancel");
}

void RegistrationScene::drawCard(Renderer& r, int i, float xf, float yf) {
    const TournamentData& d = game_.data();
    int x = (int)xf, y = (int)yf, w = 360, h = 232;
    int pc = i == 0 ? col::Player1 : col::Player2;
    r.fillRoundRect(x + 6, y + 8, x + w + 6, y + h + 8, 14, col::Shadow);
    r.fillRoundRect(x, y, x + w, y + h, 14, col::rgb(250, 248, 240));
    r.fillRoundRect(x, y, x + w, y + 52, 14, col::SiuGreen);
    r.fillRect(x, y + 30, x + w, y + 52, col::SiuGreen);
    r.fillRect(x, y + 52, x + w, y + 55, col::Gold);
    r.text(x + w / 2, y + 7, "SIU CHESS CHAMPIONSHIP 2026", col::White, 16, ALIGN_CENTER, FONT_BOLD);
    r.text(x + w / 2, y + 30, "PARTICIPANT ID CARD", col::GoldLight, 13, ALIGN_CENTER, FONT_BOLD);
    // avatar (the participant character, clipped to the photo box)
    int ax1 = x + 16, ay1 = y + 66, ax2 = x + 108, ay2 = y + 174;
    r.gradientRect(ax1, ay1, ax2, ay2, col::lerp(pc, col::White, 0.55f), col::lerp(pc, col::White, 0.2f), 10);
    avatar_[i].pos = Vec2((float)(ax1 + ax2) / 2, (float)ay2 + 46);
    avatar_[i].scale = 0.95f;
    r.setViewport(ax1, ay1, ax2, ay2);
    avatar_[i].render(r, game_.time());
    r.resetViewport();
    r.rect(ax1, ay1, ax2, ay2, col::rgb(120, 120, 130), 1);
    // details
    int tx = x + 124;
    int dark = col::rgb(30, 34, 50), dim = col::rgb(120, 124, 140);
    r.text(tx, y + 66, "NAME", dim, 12, ALIGN_LEFT, FONT_BOLD);
    r.text(tx, y + 80, d.names[i], dark, 20, ALIGN_LEFT, FONT_BOLD);
    r.text(tx, y + 108, "REGISTRATION ID", dim, 12, ALIGN_LEFT, FONT_BOLD);
    r.text(tx, y + 122, d.ids[i], dark, 17, ALIGN_LEFT, FONT_MONO);
    r.text(tx, y + 148, "PIECES", dim, 12, ALIGN_LEFT, FONT_BOLD);
    pieces::draw(r, chess::KING, i == 0, (float)tx + 10, (float)y + 184, 28);
    r.text(tx + 26, y + 162, i == 0 ? "WHITE" : "BLACK", dark, 17, ALIGN_LEFT, FONT_BOLD);
    // barcode
    for (int k = 0; k < 22; ++k) {
        int bw = 1 + (k * 7 + i * 3) % 3;
        int bxk = x + w - 96 + k * 4;
        r.fillRect(bxk, y + 150, bxk + bw - 1, y + 180, dark);
    }
    // footer
    r.fillRoundRect(x, y + h - 40, x + w, y + h, 14, pc);
    r.fillRect(x, y + h - 40, x + w, y + h - 20, pc);
    r.text(x + 16, y + h - 20, i == 0 ? "PLAYER 1" : "PLAYER 2", col::White, 17, ALIGN_LEFT, FONT_BOLD, VALIGN_MIDDLE);
    r.text(x + w - 16, y + h - 20, i == 0 ? "Controls: W A S D + E" : "Controls: Arrows + Enter", col::White, 14,
           ALIGN_RIGHT, FONT_SANS, VALIGN_MIDDLE);
    r.roundRect(x, y, x + w, y + h, 14, col::shade(pc, 0.7f), 2);
}

void RegistrationScene::drawStamp(Renderer& r, float cx, float cy, float s, float angle) {
    // CG TRANSFORM: composite M = T(center) * R(angle) * S(s) applied to the
    // whole stamp (frame, check mark and stroke-font letters).
    Matrix3 m = Matrix3::translation(cx, cy) * Matrix3::rotation(angle) * Matrix3::scaling(s, s);
    int thick = std::max(2, (int)(4.0f * s));
    std::vector<Vec2> outer(4), inner(4);
    outer[0] = Vec2(-172, -42); outer[1] = Vec2(172, -42); outer[2] = Vec2(172, 42); outer[3] = Vec2(-172, 42);
    inner[0] = Vec2(-162, -32); inner[1] = Vec2(162, -32); inner[2] = Vec2(162, 32); inner[3] = Vec2(-162, 32);
    m.applyTo(outer);
    m.applyTo(inner);
    r.polygon(outer, INK, thick);
    r.polygon(inner, INK, std::max(1, thick / 2));
    // check mark in a circle
    std::vector<Vec2> ring(20);
    for (int k = 0; k < 20; ++k) ring[k] = m.apply(Vec2(-130 + std::cos(k * PI / 10) * 20, std::sin(k * PI / 10) * 20));
    r.polygon(ring, INK, std::max(1, thick / 2 + 1));
    Vec2 c0 = m.apply(Vec2(-141, 0)), c1 = m.apply(Vec2(-133, 10)), c2 = m.apply(Vec2(-118, -11));
    r.line((int)c0.x, (int)c0.y, (int)c1.x, (int)c1.y, INK, thick);
    r.line((int)c1.x, (int)c1.y, (int)c2.x, (int)c2.y, INK, thick);
    // REGISTERED in the stroke font
    const char* word = "REGISTERED";
    const float u = 4.3f;
    for (int j = 0; word[j]; ++j) {
        int n = 0;
        const Seg* g = glyph(word[j], n);
        float ox = -98.0f + j * 25.5f, oy = -13.0f;
        for (int k = 0; k < n; ++k) {
            Vec2 a = m.apply(Vec2(ox + g[k].x1 * u, oy + g[k].y1 * u));
            Vec2 b = m.apply(Vec2(ox + g[k].x2 * u, oy + g[k].y2 * u));
            r.line((int)a.x, (int)a.y, (int)b.x, (int)b.y, INK, thick);
        }
    }
}

void RegistrationScene::renderSuccess(Renderer& r) {
    float t = successT_;
    ui::panel(r, 160, 34, 1040, 612, "REGISTRATION CONFIRMED", col::Success);

    // impact shake after the stamp lands
    float shake = 0;
    if (thudDone_ && t - THUD_AT < 0.35f) shake = std::sin((t - THUD_AT) * 80.0f) * 6.0f * (1.0f - (t - THUD_AT) / 0.35f);

    // CG TRANSFORM: translation - the two ID cards slide in from the sides
    // (easeOutBack gives a small overshoot).
    for (int i = 0; i < 2; ++i) {
        float p = clampf((t - i * 0.15f) / 0.7f, 0, 1);
        float from = i == 0 ? -620.0f : 620.0f;
        Matrix3 slide = Matrix3::translation(from * (1.0f - easeOutBack(p)) + shake, 0);
        Vec2 pos = slide.apply(Vec2(i == 0 ? 205.0f : 635.0f, 100.0f));
        if (p > 0) drawCard(r, i, pos.x, pos.y);
    }

    // CG TRANSFORM: scaling + rotation - the rubber stamp falls from 3.2x
    // size, spinning into place, then bounces slightly after the thud.
    if (t >= 0.8f) {
        float s, a;
        if (t < THUD_AT) {
            float u = (t - 0.8f) / (THUD_AT - 0.8f);
            s = 3.2f - 2.2f * u * u;
            a = -0.95f + 0.83f * u;
        } else {
            float k = t - THUD_AT;
            s = 1.0f + 0.07f * std::sin(k * 30.0f) * std::exp(-k * 7.0f);
            a = -0.12f;
        }
        drawStamp(r, 600 + shake, 386, s, a);
    }

    r.text(600, 458, "Welcome to the SIU Chess Championship 2026!", col::GoldLight, 24, ALIGN_CENTER, FONT_BOLD);
    r.text(600, 492, "Ms. Tahmina Akter will confirm your registration at the desk.", col::TextDim, 17, ALIGN_CENTER);
    if (t >= CONTINUE_AT) {
        continueBtn_.render(r);
        r.text(600, 588, "Press Enter or E to continue", col::TextDim, 14, ALIGN_CENTER);
    }
    fx_.render(r);
}

void RegistrationScene::render(Renderer& r) {
    renderBackdrop(r);
    if (success_) renderSuccess(r);
    else renderForm(r);
}

// ---------------------------------------------------------------------------
void RegistrationScene::debugSetup(const std::string& tag) {
    if (tag == "errors") {
        field_[0].value = "";
        field_[1].value = "A1";
        submit();
    } else if (tag == "typing") {
        field_[0].value = "Arif Hossain";
        field_[1].value = "Nusrat";
        field_[0].valid = true;
        setFocus(1);
    } else if (tag == "success") {
        field_[0].value = "Arif Hossain";
        field_[1].value = "Nusrat Jahan";
        submit();
    }
}
