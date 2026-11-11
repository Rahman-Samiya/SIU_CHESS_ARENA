// ============================================================================
//  ResultScene.cpp - animated winner / draw screen. See ResultScene.h.
// ============================================================================
#include "scenes/ResultScene.h"
#include "core/Game.h"
#include "gfx/Color.h"
#include "gfx/Raster.h"
#include "gfx/Transform2D.h"
#include "world/Character.h"
#include <windows.h>
#include <cmath>
#include <sstream>

namespace {

const float EMBLEM_X = 600.0f, EMBLEM_Y = 205.0f;   // centre of the rays

int fitPx(Renderer& r, const std::string& s, int maxW, int px, int font) {
    while (px > 8 && r.textWidth(s, px, font) > maxW) --px;
    return px;
}

// Simple palette per mode.
struct Theme { int top, bottom, glow, ray, accent, accentLight, ribbon, ribbonDark, floorA, floorB; };
Theme theme(bool draw) {
    Theme t;
    if (!draw) {
        t.top = col::rgb(10, 12, 32);     t.bottom = col::rgb(46, 20, 58);
        t.glow = col::rgb(120, 80, 40);   t.ray = col::rgb(255, 210, 110);
        t.accent = col::Gold;             t.accentLight = col::GoldLight;
        t.ribbon = col::rgb(176, 32, 48); t.ribbonDark = col::rgb(110, 16, 28);
        t.floorA = col::rgb(26, 18, 40);  t.floorB = col::rgb(54, 34, 70);
    } else {
        t.top = col::rgb(8, 16, 34);      t.bottom = col::rgb(24, 44, 76);
        t.glow = col::rgb(60, 90, 130);   t.ray = col::rgb(190, 215, 245);
        t.accent = col::rgb(190, 205, 225); t.accentLight = col::rgb(235, 242, 255);
        t.ribbon = col::rgb(52, 86, 140); t.ribbonDark = col::rgb(28, 50, 90);
        t.floorA = col::rgb(16, 28, 50);  t.floorB = col::rgb(34, 54, 86);
    }
    return t;
}

std::string upper(const std::string& s) {
    std::string o = s;
    for (size_t i = 0; i < o.size(); ++i) if (o[i] >= 'a' && o[i] <= 'z') o[i] = (char)(o[i] - 32);
    return o;
}

} // namespace

ResultScene::ResultScene(Game& g)
    : Scene(g), bgValid_(false), bgIsDraw_(false), draw_(false), t_(0), fxTimer_(0), leaving_(false) {}

void ResultScene::onEnter() {
    const TournamentData& d = game_.data();
    draw_ = d.isDraw() || d.winnerIndex < 0;
    t_ = 0;
    fxTimer_ = 0;
    leaving_ = false;
    particles_.clear();
    btn_.set(Renderer::W / 2 - 110, 590, 220, 52, "Continue", draw_ ? col::rgb(150, 190, 240) : col::Gold);
    if (bgIsDraw_ != draw_) bgValid_ = false;
    if (!draw_) {
        game_.audio().play(SFX_FANFARE);
        particles_.emitConfettiRain(0, (float)Renderer::W, 0, 90);
    } else {
        game_.audio().play(SFX_SUCCESS);
    }
}

void ResultScene::update(float dt) {
    t_ += dt;
    fxTimer_ -= dt;
    particles_.update(dt);
    if (!draw_) {
        if (t_ > 0.35f && t_ - dt <= 0.35f) {
            particles_.emitConfettiBurst(120, 640, 60, 520);
            particles_.emitConfettiBurst(1080, 640, 60, 520);
        }
        if (fxTimer_ <= 0) {
            fxTimer_ = 0.55f;
            static const float hues[] = { 0.0f, 0.12f, 0.33f, 0.55f, 0.8f };
            int hue = col::hsv(hues[std::rand() % 5], 0.75f, 1.0f);
            float x = frand(150, 1050);
            if (x > 420 && x < 780) x = x < 600 ? 300 : 900;         // keep the centre readable
            particles_.emitFirework(x, frand(70, 250), 34, hue);
            if (std::rand() % 3 == 0) particles_.emitConfettiRain(0, (float)Renderer::W, 0, 18);
        }
    } else if (fxTimer_ <= 0) {
        fxTimer_ = 0.18f;
        particles_.emitSparkle(frand(100, 1100), frand(60, 300), 2, std::rand() % 2 ? col::rgb(200, 220, 255) : col::White);
    }

    InputManager& in = game_.input();
    if (t_ < 1.2f || leaving_ || game_.states().transitioning()) return;
    bool go = btn_.update(in, dt, &game_.audio());
    if (in.pressed(VK_RETURN) || in.pressed(VK_SPACE) || in.pressed('E')) go = true;
    if (go) {
        leaving_ = true;
        game_.states().changeState(CHESS_ROOM);
    }
}

// ---------------------------------------------------------------------------
void ResultScene::buildBackground(Renderer& r) {
    Theme th = theme(draw_);
    r.gradientRect(0, 0, Renderer::W, Renderer::H, th.top, th.bottom, 48);
    // soft spotlight glow behind the emblem: concentric circles
    for (int i = 0; i < 14; ++i) {
        int rad = 300 - i * 20;
        float k = (i + 1) / 14.0f;
        int c = col::lerp(col::lerp(th.top, th.bottom, 0.35f), th.glow, k * k * 0.9f);
        // CG ALGORITHM: midpoint circle with span filling for the glow rings
        raster::fillCircleMidpoint((int)EMBLEM_X, (int)EMBLEM_Y, rad, c);
    }
    // perspective chequered floor (vanishing point at (600, 300))
    const float vpY = 300, y0 = 470, y1 = 675;
    r.fillRect(0, (int)y0, Renderer::W, Renderer::H, th.floorA);
    for (int k = 0; k < 6; ++k) {
        float ya = y0 + (y1 - y0) * std::pow(k / 6.0f, 1.5f);
        float yb = y0 + (y1 - y0) * std::pow((k + 1) / 6.0f, 1.5f);
        for (int c = -9; c < 9; ++c) {
            if ((c + k) % 2 == 0) continue;
            float wa = (ya - vpY) / (y1 - vpY), wb = (yb - vpY) / (y1 - vpY);
            std::vector<Vec2> q(4);
            q[0] = Vec2(600 + c * 120 * wa, ya);       q[1] = Vec2(600 + (c + 1) * 120 * wa, ya);
            q[2] = Vec2(600 + (c + 1) * 120 * wb, yb); q[3] = Vec2(600 + c * 120 * wb, yb);
            // CG ALGORITHM: scan-line polygon fill for the floor tiles
            raster::fillPolygonScanline(q, th.floorB);
        }
    }
    // horizon line with a glow
    r.fillRect(0, (int)y0 - 2, Renderer::W, (int)y0 + 1, col::shade(th.accent, 0.55f));
    bg_.capture(0, 0, Renderer::W - 1, Renderer::H - 1);
    bgValid_ = true;
    bgIsDraw_ = draw_;
}

void ResultScene::drawRays(Renderer& r) const {
    Theme th = theme(draw_);
    int base = col::lerp(th.top, th.glow, 0.5f);
    const int N = 16;
    float spin = t_ * (draw_ ? 0.12f : 0.3f);
    float grow = easeInOut(clampf(t_ / 0.8f, 0, 1));
    r.setViewport(0, 0, Renderer::W - 1, 466);
    for (int i = 0; i < N; ++i) {
        std::vector<Vec2> tri(3);
        float half = 0.075f;
        float len = 560 * grow;
        tri[0] = Vec2(0, 0);
        tri[1] = Vec2(std::cos(-half) * len, std::sin(-half) * len);
        tri[2] = Vec2(std::cos(half) * len, std::sin(half) * len);
        // CG TRANSFORM: each ray is rotated about the emblem centre
        // (T(c) * R(theta)); theta grows with time -> spinning light rays.
        Matrix3 m = Matrix3::translation(EMBLEM_X, EMBLEM_Y) * Matrix3::rotation(spin + i * 6.2832f / N);
        m.applyTo(tri);
        float k = draw_ ? 0.6f : 1.0f;
        r.fillPolygon(tri, col::lerp(base, th.ray, ((i % 2) ? 0.2f : 0.1f) * k));
    }
    r.resetViewport();
    // header (drawn over the rays)
    const std::string head = "SIU CHESS CHAMPIONSHIP 2026  -  FINAL RESULT";
    int hw = 0;
    {
        Renderer& rr = r;
        hw = rr.textWidth(head, 18, FONT_BOLD) / 2 + 24;
        rr.fillRoundRect(600 - hw, 12, 600 + hw, 44, 14, col::shade(th.top, 0.8f));
        rr.roundRect(600 - hw, 12, 600 + hw, 44, 14, col::shade(th.accent, 0.6f), 1);
        rr.text(600, 28, head, th.accent, 18, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    }
    // CG ALGORITHM: Bresenham lines for the header rules
    raster::lineBresenham(140, 28, 600 - hw - 10, 28, col::shade(th.accent, 0.6f));
    raster::lineBresenham(600 + hw + 10, 28, 1060, 28, col::shade(th.accent, 0.6f));
}

void ResultScene::drawTrophyEmblem(Renderer& r) const {
    float e = easeOutBack(clampf(t_ / 0.7f, 0, 1));
    if (e <= 0.01f) return;
    // laurel wreath: leaves placed on two arcs
    for (int side = -1; side <= 1; side += 2) {
        for (int k = 0; k < 9; ++k) {
            float a = 1.5708f + side * (0.45f + k * 0.2f);      // from bottom up both sides
            float R = 112;
            std::vector<Vec2> leaf(4);
            leaf[0] = Vec2(-13, 0); leaf[1] = Vec2(0, -5); leaf[2] = Vec2(13, 0); leaf[3] = Vec2(0, 5);
            // CG TRANSFORM: leaf = T(centre) * S(e) * T(on arc) * R(tangent) * leafShape
            Matrix3 m = Matrix3::translation(EMBLEM_X, EMBLEM_Y + 18) * Matrix3::scaling(e, e) *
                        Matrix3::translation(std::cos(a) * R, std::sin(a) * R) *
                        Matrix3::rotation(a + 1.5708f + side * 0.35f);
            m.applyTo(leaf);
            r.fillPolygon(leaf, k % 2 ? col::Gold : col::GoldDark, col::GoldDark);
        }
    }
    // crown above the trophy
    {
        std::vector<Vec2> crown(7);
        crown[0] = Vec2(-26, 0); crown[1] = Vec2(-30, -26); crown[2] = Vec2(-13, -12); crown[3] = Vec2(0, -32);
        crown[4] = Vec2(13, -12); crown[5] = Vec2(30, -26); crown[6] = Vec2(26, 0);
        float bob = std::sin(t_ * 2.5f) * 4;
        Matrix3 m = Matrix3::translation(EMBLEM_X, EMBLEM_Y - 92 + bob) * Matrix3::scaling(e, e);
        m.applyTo(crown);
        r.fillPolygon(crown, col::GoldLight, col::GoldDark, 2);
        Vec2 c = m.apply(Vec2(0, -4));
        r.fillCircle((int)c.x, (int)c.y, (int)(4 * e), col::Danger);
        Vec2 c1 = m.apply(Vec2(-15, -4)), c2 = m.apply(Vec2(15, -4));
        r.fillCircle((int)c1.x, (int)c1.y, (int)(3 * e), col::Accent);
        r.fillCircle((int)c2.x, (int)c2.y, (int)(3 * e), col::Success);
    }
    Character::drawTrophy(r, EMBLEM_X, EMBLEM_Y + 78, 2.6f * e, t_);
}

// King silhouette (local coords, base at y = 0, height ~150).
static std::vector<Vec2> kingShape() {
    const float half[][2] = {
        { 0, 0 }, { 40, 0 }, { 40, -10 }, { 30, -16 }, { 30, -22 }, { 20, -26 }, { 16, -70 },
        { 26, -74 }, { 26, -80 }, { 16, -84 }, { 30, -104 }, { 22, -116 }, { 6, -118 }, { 6, -126 }
    };
    const int n = sizeof(half) / sizeof(half[0]);
    std::vector<Vec2> pts;
    for (int i = 1; i < n; ++i) pts.push_back(Vec2(half[i][0], half[i][1]));
    for (int i = n - 1; i >= 1; --i) pts.push_back(Vec2(-half[i][0], half[i][1]));
    return pts;
}

void ResultScene::drawKingsEmblem(Renderer& r) const {
    float e = easeOutBack(clampf(t_ / 0.8f, 0, 1));
    if (e <= 0.01f) return;
    for (int k = 0; k < 2; ++k) {
        float dir = k == 0 ? -1.0f : 1.0f;
        std::vector<Vec2> king = kingShape();
        std::vector<Vec2> cross(4), crossH(4);
        cross[0] = Vec2(-4, -122); cross[1] = Vec2(4, -122); cross[2] = Vec2(4, -148); cross[3] = Vec2(-4, -148);
        crossH[0] = Vec2(-12, -134); crossH[1] = Vec2(12, -134); crossH[2] = Vec2(12, -141); crossH[3] = Vec2(-12, -141);
        // CG TRANSFORM: composite T * R * S - each king is scaled in, then
        // tilted towards the other one (rotation about its base).
        float tilt = dir * 0.14f + std::sin(t_ * 1.6f + k) * 0.02f;
        Matrix3 m = Matrix3::translation(EMBLEM_X + dir * 70, EMBLEM_Y + 88) * Matrix3::rotation(tilt) * Matrix3::scaling(e, e);
        m.applyTo(king); m.applyTo(cross); m.applyTo(crossH);
        int fill = k == 0 ? col::rgb(244, 244, 250) : col::rgb(30, 34, 46);
        int edge = k == 0 ? col::rgb(140, 150, 170) : col::rgb(170, 190, 220);
        r.fillPolygon(cross, fill, edge);
        r.fillPolygon(crossH, fill, edge);
        r.fillPolygon(king, fill, edge, 2);
    }
    // "=" sign between the kings (equal result)
    if (t_ > 0.5f) {
        r.fillRoundRect(578, (int)EMBLEM_Y + 20, 622, (int)EMBLEM_Y + 28, 4, col::rgb(235, 242, 255));
        r.fillRoundRect(578, (int)EMBLEM_Y + 38, 622, (int)EMBLEM_Y + 46, 4, col::rgb(235, 242, 255));
    }
}

void ResultScene::drawBanner(Renderer& r, const std::string& text) const {
    Theme th = theme(draw_);
    float s = easeOutBack(clampf((t_ - 0.35f) / 0.6f, 0, 1));
    if (s <= 0.02f) return;
    const float cx = 600, cy = 338;
    // CG TRANSFORM: the whole ribbon is scaled about its centre (pop-in with easeOutBack).
    Matrix3 m = Matrix3::scalingAbout(cx, cy, s, s);
    std::vector<Vec2> tailL(5), tailR(5), foldL(3), foldR(3), body(4);
    tailL[0] = Vec2(cx - 330, cy - 18); tailL[1] = Vec2(cx - 250, cy - 18); tailL[2] = Vec2(cx - 250, cy + 44);
    tailL[3] = Vec2(cx - 330, cy + 44); tailL[4] = Vec2(cx - 306, cy + 13);
    for (int i = 0; i < 5; ++i) tailR[i] = Vec2(2 * cx - tailL[i].x, tailL[i].y);
    foldL[0] = Vec2(cx - 270, cy + 30); foldL[1] = Vec2(cx - 250, cy + 44); foldL[2] = Vec2(cx - 250, cy + 30);
    for (int i = 0; i < 3; ++i) foldR[i] = Vec2(2 * cx - foldL[i].x, foldL[i].y);
    body[0] = Vec2(cx - 270, cy - 32); body[1] = Vec2(cx + 270, cy - 32); body[2] = Vec2(cx + 270, cy + 30); body[3] = Vec2(cx - 270, cy + 30);
    m.applyTo(tailL); m.applyTo(tailR); m.applyTo(foldL); m.applyTo(foldR); m.applyTo(body);
    r.fillPolygon(tailL, th.ribbonDark, th.accent);
    r.fillPolygon(tailR, th.ribbonDark, th.accent);
    r.fillPolygon(foldL, col::shade(th.ribbonDark, 0.6f));
    r.fillPolygon(foldR, col::shade(th.ribbonDark, 0.6f));
    r.fillPolygon(body, th.ribbon, th.accent, 3);
    // inner stitched border
    Vec2 a = m.apply(Vec2(cx - 260, cy - 24)), b = m.apply(Vec2(cx + 260, cy + 22));
    r.rect((int)a.x, (int)a.y, (int)b.x, (int)b.y, col::shade(th.accent, 0.7f), 1);
    if (s > 0.3f) {
        int px = fitPx(r, text, (int)(500 * s), (int)(40 * s), FONT_BOLD);
        r.textShadow((int)cx, (int)cy - 1 - px / 2, text, th.accentLight, px, ALIGN_CENTER, FONT_BOLD, col::Shadow, 3);
    }
}

void ResultScene::drawCards(Renderer& r) const {
    const TournamentData& d = game_.data();
    Theme th = theme(draw_);
    std::ostringstream mv;
    mv << (d.totalMoves + 1) / 2;
    std::string labels[3] = { "RESULT", "DECIDED BY", "MOVES PLAYED" };
    std::string values[3];
    values[0] = draw_ ? "1/2 - 1/2" : (d.winnerIndex == 0 ? "1 - 0" : "0 - 1");
    values[1] = chess::reasonToString(d.reason);
    values[2] = mv.str();
    for (int i = 0; i < 3; ++i) {
        float e = easeInOut(clampf((t_ - 1.0f - i * 0.15f) / 0.5f, 0, 1));
        if (e <= 0) continue;
        // CG TRANSFORM: cards slide up into place (translation).
        Matrix3 m = Matrix3::translation(0, 50 * (1 - e));
        Vec2 p1 = m.apply(Vec2(330.0f + i * 190, 474)), p2 = m.apply(Vec2(510.0f + i * 190, 552));
        int x1 = (int)p1.x, y1 = (int)p1.y, x2 = (int)p2.x, y2 = (int)p2.y;
        r.fillRoundRect(x1 + 4, y1 + 5, x2 + 4, y2 + 5, 12, col::Shadow);
        r.fillRoundRect(x1, y1, x2, y2, 12, col::PanelDark);
        r.roundRect(x1, y1, x2, y2, 12, col::shade(th.accent, 0.8f), 2);
        r.text((x1 + x2) / 2, y1 + 10, labels[i], col::TextDim, 14, ALIGN_CENTER, FONT_BOLD);
        int px = fitPx(r, values[i], x2 - x1 - 20, 26, FONT_BOLD);
        r.text((x1 + x2) / 2, y1 + 46, values[i], th.accentLight, px, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    }
}

void ResultScene::render(Renderer& r) {
    if (!bgValid_ || !bg_.valid() || bgIsDraw_ != draw_) buildBackground(r);
    bg_.draw(0, 0);
    const TournamentData& d = game_.data();
    Theme th = theme(draw_);
    drawRays(r);

    std::string a = d.names[0].empty() ? "Player 1" : d.names[0];
    std::string b = d.names[1].empty() ? "Player 2" : d.names[1];
    float nameFade = clampf((t_ - 0.8f) / 0.5f, 0, 1);
    if (!draw_) {
        drawTrophyEmblem(r);
        std::string banner;
        switch (d.reason) {
            case chess::REASON_CHECKMATE:   banner = "CHECKMATE!"; break;
            case chess::REASON_RESIGNATION: banner = "VICTORY BY RESIGNATION"; break;
            case chess::REASON_TIMEOUT:     banner = "TIME FORFEIT"; break;
            default:                        banner = "VICTORY!"; break;
        }
        drawBanner(r, banner);
        if (nameFade > 0) {
            std::string win = d.winnerIndex == 0 ? a : b;
            int px = fitPx(r, upper(win), 900, 54, FONT_BOLD);
            int c = col::lerp(th.bottom, th.accentLight, nameFade);
            r.textShadow(600, 374, upper(win), c, px, ALIGN_CENTER, FONT_BOLD, col::lerp(th.bottom, col::Shadow, nameFade), 3);
            std::string side = d.winnerIndex == 0 ? "White" : "Black";
            std::string sub = "is the CHAMPION  -  wins with " + side;
            r.text(600, 434, sub, col::lerp(th.bottom, col::Text, nameFade), 20, ALIGN_CENTER, FONT_SANS);
            // little piece-colour badge left of the subtitle
            int sw = r.textWidth(sub, 20, FONT_SANS);
            int bx = 600 - sw / 2 - 18;
            r.fillCircle(bx, 446, 8, d.winnerIndex == 0 ? col::White : col::rgb(25, 25, 30));
            r.circle(bx, 446, 8, th.accent, 1);
        }
    } else {
        drawKingsEmblem(r);
        drawBanner(r, "MATCH DRAWN");
        if (nameFade > 0) {
            int c = col::lerp(th.bottom, th.accentLight, nameFade);
            int px = 40;
            while (px > 20 && r.textWidth(a, px, FONT_BOLD) + r.textWidth(b, px, FONT_BOLD) + 200 > 1080) --px;
            r.textShadow(510, 384, a, c, px, ALIGN_RIGHT, FONT_BOLD, col::Shadow, 2);
            r.textShadow(690, 384, b, c, px, ALIGN_LEFT, FONT_BOLD, col::Shadow, 2);
            r.text(600, 386, "1/2 - 1/2", col::lerp(th.bottom, col::GoldLight, nameFade), 26, ALIGN_CENTER, FONT_BOLD);
            r.text(600, 440, "DRAW  -  no winner, the point is shared", col::lerp(th.bottom, col::TextDim, nameFade), 20, ALIGN_CENTER);
        }
    }
    drawCards(r);
    particles_.render(r);
    if (t_ > 1.2f) {
        btn_.render(r);
        r.text(600, 652, "Press Enter or click Continue - the Chief Arbiter will announce the result", col::TextDim, 15, ALIGN_CENTER);
    }
}

void ResultScene::debugSetup(const std::string& tag) {
    TournamentData& d = game_.data();
    if (tag == "resign" || tag == "timeout") {
        d.result = chess::RESULT_BLACK_WINS;
        d.winnerIndex = 1;
        d.reason = tag == "resign" ? chess::REASON_RESIGNATION : chess::REASON_TIMEOUT;
        d.totalMoves = 64;
        onEnter();
    }
}
