// ============================================================================
//  AwardScene.cpp - prize-giving ceremony. See AwardScene.h for the story.
//
//  Stage projection (pseudo-3D): the stage floor is a trapezoid whose back
//  edge (y = 330) is narrower than its front edge (y = 470); world X maps to
//  screen x = 600 + X * s(y), s(y) = (y + 315) / 785, heights shrink with s.
//  The static auditorium (curtains, backdrop, banner, spotlights, balloons,
//  stage, audience silhouettes) is rendered once into a CachedImage.
// ============================================================================
#include "scenes/AwardScene.h"
#include "core/Game.h"
#include "gfx/Color.h"
#include "gfx/Raster.h"
#include "gfx/Transform2D.h"
#include <windows.h>
#include <cmath>
#include <algorithm>
#include <sstream>

namespace {

const float HORIZON = -315.0f;
const float REF_Y = 470.0f;
const float CX = 600.0f;
const float STAGE_BACK = 330.0f, STAGE_FRONT = 470.0f;
const float AWARD_Y = 432.0f;

inline float sc(float y) { return (y - HORIZON) / (REF_Y - HORIZON); }
inline Vec2 P(float X, float yf, float H) { float s = sc(yf); return Vec2(CX + X * s, yf - H * s); }
inline float worldX(const Vec2& p) { return (p.x - CX) / sc(p.y); }
int ivec(float v) { return (int)std::floor(v + 0.5f); }

std::vector<Vec2> quad(Vec2 a, Vec2 b, Vec2 c, Vec2 d) {
    std::vector<Vec2> q(4);
    q[0] = a; q[1] = b; q[2] = c; q[3] = d;
    return q;
}

void box(Renderer& r, float X1, float X2, float yB, float yF, float H1, float H2, int top, int front, int side) {
    if (X2 < 0)      r.fillPolygon(quad(P(X2, yB, H2), P(X2, yF, H2), P(X2, yF, H1), P(X2, yB, H1)), side);
    else if (X1 > 0) r.fillPolygon(quad(P(X1, yB, H2), P(X1, yF, H2), P(X1, yF, H1), P(X1, yB, H1)), side);
    r.fillPolygon(quad(P(X1, yF, H2), P(X2, yF, H2), P(X2, yF, H1), P(X1, yF, H1)), front);
    r.fillPolygon(quad(P(X1, yB, H2), P(X2, yB, H2), P(X2, yF, H2), P(X1, yF, H2)), top);
}

int fitPx(Renderer& r, const std::string& s, int maxW, int px, int font) {
    while (px > 8 && r.textWidth(s, px, font) > maxW) --px;
    return px;
}

std::string lower(const std::string& s) {
    std::string o = s;
    for (size_t i = 0; i < o.size(); ++i) if (o[i] >= 'A' && o[i] <= 'Z') o[i] = (char)(o[i] + 32);
    return o;
}

// Audience silhouettes (shared by the cached background and the clapping hands).
struct Head { int x, y, r; int kind; };
std::vector<Head> audienceHeads() {
    std::vector<Head> h;
    for (int i = 0; i < 16; ++i) { Head a = { 26 + i * 76 + (i % 3) * 4, 588 + (i % 2) * 4, 17, i % 4 }; h.push_back(a); }
    for (int i = 0; i < 13; ++i) { Head a = { 60 + i * 92, 646 + (i % 2) * 3, 22, (i + 2) % 4 }; h.push_back(a); }
    return h;
}

// Certificate (paper with gold frame, seal and ribbon), centre c, scale s.
void drawCertificate(Renderer& r, Vec2 c, float s) {
    int w = ivec(15 * s), h = ivec(11 * s);
    int x = ivec(c.x), y = ivec(c.y);
    r.fillRect(x - w + 2, y - h + 2, x + w + 2, y + h + 2, col::rgb(60, 50, 40));
    r.fillRect(x - w, y - h, x + w, y + h, col::rgb(252, 248, 232));
    r.rect(x - w + 2, y - h + 2, x + w - 2, y + h - 2, col::Gold, 1);
    r.fillRect(x - w + 5, y - h + 5, x + w - 5, y - h + 6, col::rgb(120, 110, 100));
    r.fillRect(x - w + 7, y - 1, x + w - 7, y, col::rgb(160, 150, 140));
    r.fillCircle(x + w - ivec(5 * s), y + h - ivec(4 * s), std::max(2, ivec(3 * s)), col::SiuMaroon);
}

void drawFrontChair(Renderer& r, Vec2 seat, int color) {
    float X = worldX(seat), y = seat.y;
    int legC = col::rgb(50, 40, 34);
    for (int i = 0; i < 4; ++i) {
        float lx = X + ((i & 1) ? 13.0f : -13.0f), ly = y + ((i & 2) ? 7.0f : -9.0f);
        Vec2 a = P(lx, ly, 0), b = P(lx, ly, 26);
        r.line(ivec(a.x), ivec(a.y), ivec(b.x), ivec(b.y), legC, 2);
    }
    box(r, X - 16, X + 16, y - 14, y - 10, 26, 74, col::shade(color, 1.1f), color, col::shade(color, 0.7f));
    box(r, X - 16, X + 16, y - 11, y + 9, 26, 30, col::shade(color, 1.2f), col::shade(color, 0.75f), col::shade(color, 0.6f));
}

bool moveToward(Character& c, const Vec2& target, float speed, float dt) {
    Vec2 d = target - c.pos;
    float dist = d.length();
    float step = speed * c.scale * dt;
    if (dist <= step || dist < 0.5f) { c.pos = target; c.moving = false; return true; }
    Vec2 dir = d * (1.0f / dist);
    c.pos = c.pos + dir * step;
    c.moving = true;
    if (std::fabs(dir.x) > std::fabs(dir.y)) c.facing = dir.x > 0 ? FACE_RIGHT : FACE_LEFT;
    else c.facing = dir.y > 0 ? FACE_DOWN : FACE_UP;
    return false;
}

// Simple waypoint follower for Players (who have no NPC path).
bool followPath(Character& c, std::vector<Vec2>& path, float speed, float dt) {
    while (!path.empty()) {
        if (moveToward(c, path.front(), speed, dt)) { path.erase(path.begin()); continue; }
        return false;
    }
    c.moving = false;
    return true;
}

std::vector<Vec2> gPath[2];   // scripted walking paths of the two players

} // namespace

// ============================================================================
AwardScene::AwardScene(Game& g)
    : Scene(g), bgBuilt_(false), draw_(false), winner_(-1), phase_(PH_TEACHER_IN), phaseT_(0),
      celebrateT_(0), fxTimer_(0), handIndex_(0), bubbleTime_(0), bubbleWho_(0), leaving_(false) {
    chair_[0] = Vec2(826, 388);
    chair_[1] = Vec2(970, 388);
    received_[0] = received_[1] = false;
}

void AwardScene::onEnter() {
    const TournamentData& d = game_.data();
    draw_ = d.isDraw() || d.winnerIndex < 0;
    winner_ = draw_ ? -1 : d.winnerIndex;
    leaving_ = false;
    particles_.clear();
    celebrateT_ = 0;
    fxTimer_ = 0;
    handIndex_ = 0;
    received_[0] = received_[1] = false;
    bubbleText_.clear();
    bubbleTime_ = 0;
    bubbleWho_ = 0;
    gPath[0].clear(); gPath[1].clear();

    setupParticipantLooks(p1_, p2_);
    p1_.name = d.names[0].empty() ? "Player 1" : d.names[0];
    p2_.name = d.names[1].empty() ? "Player 2" : d.names[1];
    Player* ps[2] = { &p1_, &p2_ };
    for (int i = 0; i < 2; ++i) {
        ps[i]->pos = chair_[i];
        ps[i]->facing = FACE_DOWN;
        ps[i]->pose = POSE_STAND;
        ps[i]->setSitAmount(1);
        ps[i]->frozen = true;
        ps[i]->moving = false;
        ps[i]->showLabel = true;
    }

    teacher_ = NPC();
    teacher_.look = femaleTeacherLook();
    teacher_.name = "Ms. Tahmina Akter";
    teacher_.labelColor = col::SiuGreen;
    teacher_.pos = Vec2(-40, 410);
    teacher_.speed = 130;
    teacher_.pose = draw_ ? POSE_GIVE : POSE_HOLD_TROPHY;
    std::vector<Vec2> path;
    path.push_back(Vec2(330, 410));
    if (draw_) path.push_back(Vec2(600, 400));
    else path.push_back(Vec2(546, AWARD_Y));
    teacher_.setPath(path);
    teacher_.faceIdleWhenDone = true;
    teacher_.idleFacing = draw_ ? FACE_DOWN : FACE_RIGHT;

    judge_ = NPC();
    judge_.look = maleJudgeLook();
    judge_.name = "Mr. Kamal Uddin";
    judge_.labelColor = col::SiuMaroon;
    judge_.pos = Vec2(438, 366);
    judge_.facing = FACE_DOWN;

    rafi_ = NPC();
    rafi_.look = volunteerLook();
    rafi_.name = "Rafi";
    rafi_.labelColor = col::rgb(215, 110, 20);
    rafi_.pos = Vec2(318, 378);
    rafi_.facing = FACE_DOWN;
    rafi_.poseTime = 0.4f;

    setPhase(PH_TEACHER_IN);
    updateScales();
    layoutButtons();
    game_.audio().play(SFX_SUCCESS);
}

void AwardScene::layoutButtons() {
    btnRestart_.set(340, 604, 250, 48, "Restart Tournament", col::Gold);
    btnExit_.set(610, 604, 250, 48, "Exit", col::Danger);
}

void AwardScene::setPhase(Phase p) {
    phase_ = p;
    phaseT_ = 0;
}

void AwardScene::say(const std::string& text, float seconds) {
    bubbleText_ = text;
    bubbleTime_ = seconds;
    bubbleWho_ = &teacher_;
    teacher_.talking = true;
}

void AwardScene::updateScales() {
    Character* cs[5] = { &p1_, &p2_, &teacher_, &judge_, &rafi_ };
    for (int i = 0; i < 5; ++i) cs[i]->scale = sc(cs[i]->pos.y) * 1.22f;
}

void AwardScene::startCelebration() {
    setPhase(PH_CELEBRATE);
    celebrateT_ = 0;
    game_.audio().play(SFX_FANFARE);
    teacher_.facing = FACE_DOWN;
    teacher_.pose = POSE_CLAP;
    // the banner now names the champion(s): hide the floating name tags
    p1_.showLabel = p2_.showLabel = teacher_.showLabel = judge_.showLabel = rafi_.showLabel = false;
    if (!draw_) {
        Player& w = winner_ == 0 ? p1_ : p2_;
        w.facing = FACE_DOWN;
        w.pose = POSE_RAISE_TROPHY;
        particles_.emitConfettiBurst(w.pos.x, w.pos.y - 170, 70, 480);
        particles_.emitConfettiBurst(150, 470, 50, 520);
        particles_.emitConfettiBurst(1050, 470, 50, 520);
        say("A big round of applause for our champion " + w.name + " - and for our runner-up, " +
            (winner_ == 0 ? p2_.name : p1_.name) + "!", 4.5f);
    } else {
        p1_.facing = p2_.facing = FACE_DOWN;
        p1_.pose = p2_.pose = POSE_GIVE;
        particles_.emitConfettiBurst(p1_.pos.x, p1_.pos.y - 160, 40, 380);
        particles_.emitConfettiBurst(p2_.pos.x, p2_.pos.y - 160, 40, 380);
        say("Congratulations to both co-finalists! Well played, " + p1_.name + " and " + p2_.name + "!", 4.5f);
    }
    particles_.emitConfettiRain(0, (float)Renderer::W, 0, 80);
}

// ---------------------------------------------------------------------------
void AwardScene::update(float dt) {
    const TournamentData& d = game_.data();
    phaseT_ += dt;
    if (bubbleTime_ > 0) {
        bubbleTime_ -= dt;
        if (bubbleTime_ <= 0.8f) teacher_.talking = false;
        if (bubbleTime_ <= 0) bubbleText_.clear();
    }
    Player* ps[2] = { &p1_, &p2_ };
    const float HAND_TIME = 1.3f;

    switch (phase_) {
        case PH_TEACHER_IN:
            if (teacher_.arrived() && phaseT_ > 0.3f) {
                setPhase(PH_SPEECH);
                if (draw_) say("Today's final ended in a draw by " + lower(chess::reasonToString(d.reason)) +
                               ". It is my honour to present the awards.", 3.4f);
                else say("It is my honour to present the trophy of SIU Chess Championship 2026...", 3.0f);
            }
            break;
        case PH_SPEECH:
            if (phaseT_ > (draw_ ? 3.4f : 3.0f)) {
                setPhase(PH_CALL);
                if (draw_) {
                    say(p1_.name + " and " + p2_.name + ", please come forward to receive your certificates!", 3.5f);
                    gPath[0].push_back(Vec2(chair_[0].x, 446)); gPath[0].push_back(Vec2(512, 440));
                    gPath[1].push_back(Vec2(chair_[1].x, 452)); gPath[1].push_back(Vec2(688, 440));
                    p1_.standUp(); p2_.standUp();
                } else {
                    Player& w = *ps[winner_];
                    say("...to our champion, " + w.name + "! Please come forward.", 3.5f);
                    gPath[winner_].push_back(Vec2(chair_[winner_].x, 446));
                    gPath[winner_].push_back(Vec2(654, AWARD_Y));
                    p1_.standUp(); p2_.standUp();
                    judge_.pose = rafi_.pose = POSE_CLAP;
                    ps[1 - winner_]->pose = POSE_CLAP;
                }
            }
            break;
        case PH_CALL: {
            bool done = true;
            for (int i = 0; i < 2; ++i) {
                Player& p = *ps[i];
                if (p.sitAmount() > 0.02f || gPath[i].empty()) { p.moving = false; continue; }
                if (draw_ && i == 1 && phaseT_ < 0.9f) { done = false; continue; }   // stagger
                if (!followPath(p, gPath[i], 120, dt)) done = false;
            }
            for (int i = 0; i < 2; ++i) if (ps[i]->sitAmount() > 0.02f && (draw_ || i == winner_)) done = false;
            if (done && phaseT_ > 0.8f) {
                setPhase(PH_HANDOVER);
                game_.audio().play(SFX_CLICK);
                if (draw_) {
                    handIndex_ = 0;
                    teacher_.facing = FACE_LEFT;
                    p1_.facing = FACE_RIGHT; p2_.facing = FACE_LEFT;
                    p1_.pose = POSE_GIVE;
                    judge_.pose = rafi_.pose = POSE_CLAP;
                } else {
                    Player& w = *ps[winner_];
                    teacher_.facing = FACE_RIGHT;
                    teacher_.pose = POSE_GIVE;
                    w.facing = FACE_LEFT;
                    w.pose = POSE_GIVE;
                    say("Congratulations! You played a wonderful final.", 2.6f);
                }
            }
            break;
        }
        case PH_HANDOVER:
            if (phaseT_ >= HAND_TIME) {
                game_.audio().play(SFX_SUCCESS);
                if (draw_) {
                    received_[handIndex_] = true;
                    ps[handIndex_]->pose = POSE_GIVE;
                    if (handIndex_ == 0) {
                        handIndex_ = 1;
                        setPhase(PH_HANDOVER);
                        teacher_.facing = FACE_RIGHT;
                        p2_.pose = POSE_GIVE;
                    } else {
                        teacher_.pose = POSE_STAND;
                        setPhase(PH_TURN);
                    }
                } else {
                    ps[winner_]->pose = POSE_HOLD_TROPHY;
                    teacher_.pose = POSE_STAND;
                    setPhase(PH_TURN);
                }
            }
            break;
        case PH_TURN:
            if (phaseT_ > 0.8f) startCelebration();
            break;
        case PH_CELEBRATE:
            celebrateT_ += dt;
            fxTimer_ -= dt;
            if (fxTimer_ <= 0) {
                fxTimer_ = draw_ ? 0.9f : 0.6f;
                static const float hues[] = { 0.0f, 0.12f, 0.33f, 0.55f, 0.8f };
                float x = frand(200, 1000);
                if (x > 470 && x < 730) x = x < 600 ? 330 : 870;
                if (!draw_ || std::rand() % 2) particles_.emitFirework(x, frand(230, 300), 30, col::hsv(hues[std::rand() % 5], 0.7f, 1.0f));
                particles_.emitConfettiRain(140, 1060, 0, draw_ ? 8 : 14);
            }
            if (celebrateT_ > 2.2f && !leaving_ && !game_.states().transitioning()) {
                InputManager& in = game_.input();
                bool restart = btnRestart_.update(in, dt, &game_.audio());
                bool exitG = btnExit_.update(in, dt, &game_.audio());
                if (in.pressed(VK_RETURN) || in.pressed('R')) restart = true;
                if (in.pressed('X')) exitG = true;
                if (restart) { leaving_ = true; game_.startNewTournament(); }
                else if (exitG) { leaving_ = true; game_.states().changeState(GAME_OVER); }
            }
            break;
    }

    // hand-over endpoints (recomputed every frame from the current hands)
    if (phase_ == PH_HANDOVER) {
        Player& rcv = draw_ ? *ps[handIndex_] : *ps[winner_];
        itemFrom_ = teacher_.handPosition();
        itemTo_ = rcv.handPosition();
    }

    teacher_.updatePath(dt);
    judge_.updatePath(dt);
    rafi_.updatePath(dt);
    p1_.update(dt);
    p2_.update(dt);
    updateScales();
    particles_.update(dt);
}

// ---------------------------------------------------------------------------
// Static auditorium background
// ---------------------------------------------------------------------------
static void drawEmblem(Renderer& r, int cx, int cy, int rad) {
    const int ring = col::rgb(255, 222, 120);
    r.fillCircle(cx, cy, rad + 4, col::GoldDark);
    // CG ALGORITHM: midpoint circle ring + 4-connected boundary fill inside it
    raster::circleMidpoint(cx, cy, rad, ring);
    raster::circleMidpoint(cx, cy, rad - 1, ring);
    raster::boundaryFill4(cx, cy, col::SiuGreen, ring, 12000);
    raster::circleMidpoint(cx, cy, rad - 6, col::rgb(240, 240, 220));
    r.text(cx, cy - 1, "SIU", col::White, rad * 2 / 3, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
}

static void drawCurtain(Renderer& r, bool right) {
    // inner edge of the gathered curtain
    const float edge[][2] = { { 0, 0 }, { 168, 0 }, { 150, 90 }, { 118, 200 }, { 96, 292 }, { 112, 330 }, { 150, 470 }, { 0, 470 } };
    std::vector<Vec2> poly;
    for (int i = 0; i < 8; ++i) poly.push_back(Vec2(right ? 1199 - edge[i][0] : edge[i][0], edge[i][1]));
    // CG ALGORITHM: scan-line fill of the curtain outline
    raster::fillPolygonScanline(poly, col::rgb(140, 18, 32));
    // folds: polylines from the rod to the tie-back and down to the floor
    for (int i = 1; i < 8; ++i) {
        float fx = i * 160.0f / 8, mx = 20 + i * 76.0f / 8, bx = i * 142.0f / 8;
        int c = i % 2 ? col::rgb(186, 36, 52) : col::rgb(96, 8, 20);
        float pts[3][2] = { { fx, 0 }, { mx, 300 }, { bx, 470 } };
        for (int k = 0; k < 2; ++k) {
            float x1 = pts[k][0], x2 = pts[k + 1][0];
            if (right) { x1 = 1199 - x1; x2 = 1199 - x2; }
            r.line(ivec(x1), ivec(pts[k][1]), ivec(x2), ivec(pts[k + 1][1]), c, 3);
        }
    }
    // gold tie-back rope
    int tx = right ? 1199 - 96 : 96;
    r.fillEllipse(tx, 302, 58, 9, col::GoldDark);
    r.fillEllipse(tx, 300, 56, 7, col::Gold);
    r.fillCircle(tx + (right ? 50 : -50), 312, 6, col::GoldLight);
    r.line(tx + (right ? 50 : -50), 312, tx + (right ? 50 : -50), 336, col::Gold, 2);
}

void AwardScene::buildBackground(Renderer& r) {
    r.clear(col::rgb(14, 12, 20));
    const int backdrop = col::rgb(24, 32, 66);
    // ---- backdrop wall with pleats ----
    r.fillRect(140, 40, 1060, (int)STAGE_BACK, backdrop);
    for (int x = 150; x < 1060; x += 26)
        // CG ALGORITHM: DDA lines for the backdrop pleats
        raster::lineDDA(x, 40, x, (int)STAGE_BACK, col::rgb(18, 25, 54));

    // ---- stage floor (CG ALGORITHM: scan-line polygon fill) ----
    std::vector<Vec2> stage = quad(Vec2(140, STAGE_BACK), Vec2(1060, STAGE_BACK), Vec2(1160, STAGE_FRONT), Vec2(40, STAGE_FRONT));
    const int wood = col::rgb(128, 82, 50);
    raster::fillPolygonScanline(stage, wood);

    // ---- spotlight beams: lighter tint on the backdrop and pools on the floor ----
    const float fx[3] = { 330, 600, 870 }, fy[3] = { 70, 64, 70 };
    const float px[3] = { 420, 600, 800 }, py[3] = { 424, AWARD_Y, 424 };
    for (int i = 0; i < 3; ++i) {
        float rx = i == 1 ? 96.0f : 76.0f;
        float topHalf = 10;
        // split the beam trapezoid where it meets the stage floor (y = STAGE_BACK)
        float t = (STAGE_BACK - fy[i]) / (py[i] - fy[i]);
        float lx = lerpf(fx[i] - topHalf, px[i] - rx, t), rxx = lerpf(fx[i] + topHalf, px[i] + rx, t);
        std::vector<Vec2> upper = quad(Vec2(fx[i] - topHalf, fy[i]), Vec2(fx[i] + topHalf, fy[i]), Vec2(rxx, STAGE_BACK), Vec2(lx, STAGE_BACK));
        std::vector<Vec2> lower = quad(Vec2(lx, STAGE_BACK), Vec2(rxx, STAGE_BACK), Vec2(px[i] + rx, py[i]), Vec2(px[i] - rx, py[i]));
        raster::fillPolygonScanline(upper, col::lerp(backdrop, col::rgb(255, 240, 200), i == 1 ? 0.16f : 0.11f));
        raster::fillPolygonScanline(lower, col::lerp(wood, col::rgb(255, 230, 180), i == 1 ? 0.18f : 0.12f));
        r.fillEllipse(ivec(px[i]), ivec(py[i]), ivec(rx), 20, col::lerp(wood, col::rgb(255, 236, 190), i == 1 ? 0.34f : 0.24f));
        // beam edges, CG ALGORITHM: Cohen-Sutherland clipping to the stage viewport + Bresenham
        for (int s = -1; s <= 1; s += 2) {
            float x1 = fx[i] + s * topHalf, y1 = fy[i], x2 = px[i] + s * rx, y2 = py[i];
            if (raster::clipLineCohenSutherland(x1, y1, x2, y2, 140, 40, 1060, STAGE_BACK))
                raster::lineBresenham(ivec(x1), ivec(y1), ivec(x2), ivec(y2), col::lerp(backdrop, col::rgb(255, 240, 200), 0.3f));
        }
    }
    // plank lines converging to the vanishing point (Bresenham) + seams (DDA)
    for (int X = -540; X <= 540; X += 45) {
        Vec2 a = P((float)X, STAGE_BACK, 0), b = P((float)X, STAGE_FRONT, 0);
        raster::lineBresenham(ivec(a.x), ivec(a.y), ivec(b.x), ivec(b.y), col::rgb(100, 62, 36));
    }
    for (int k = 1; k < 4; ++k) {
        float y = STAGE_BACK + (STAGE_FRONT - STAGE_BACK) * k / 4.0f;
        Vec2 a = P(-560, y, 0), b = P(560, y, 0);
        raster::lineDDA(ivec(a.x), ivec(y), ivec(b.x), ivec(y), col::rgb(110, 70, 42));
    }
    r.fillRect(140, (int)STAGE_BACK - 4, 1060, (int)STAGE_BACK, col::rgb(14, 18, 36));     // skirting
    // award position star decal, CG TRANSFORM: scaling (flattened onto the floor)
    {
        std::vector<Vec2> star;
        for (int k = 0; k < 10; ++k) {
            float a = -1.5708f + k * 0.6283f, rad = k % 2 ? 14.0f : 34.0f;
            star.push_back(Vec2(std::cos(a) * rad, std::sin(a) * rad));
        }
        Matrix3 m = Matrix3::translation(600, AWARD_Y + 4) * Matrix3::scaling(1.4f, 0.32f);
        m.applyTo(star);
        r.fillPolygon(star, col::Gold, col::GoldDark);
    }

    // ---- banner on the backdrop ----
    r.line(300, 40, 300, 92, col::rgb(150, 150, 160), 1);
    r.line(900, 40, 900, 92, col::rgb(150, 150, 160), 1);
    r.fillRect(256, 96, 952, 210, col::rgb(50, 8, 16));
    r.fillRect(250, 90, 946, 204, col::SiuMaroon);
    r.rect(250, 90, 946, 204, col::Gold, 3);
    r.rect(258, 98, 938, 196, col::GoldDark, 1);
    {
        const std::string t1 = "SIU CHESS CHAMPIONSHIP 2026", t2 = "PRIZE GIVING CEREMONY";
        r.textShadow(598, 104, t1, col::GoldLight, fitPx(r, t1, 540, 40, FONT_BOLD), ALIGN_CENTER, FONT_BOLD, col::Shadow, 2);
        r.text(598, 156, t2, col::White, fitPx(r, t2, 460, 30, FONT_SERIF), ALIGN_CENTER, FONT_SERIF);
        r.line(380, 150, 816, 150, col::GoldDark, 1);
    }
    drawEmblem(r, 300, 147, 30);
    drawEmblem(r, 896, 147, 30);

    // ---- balloons ----
    const int bcols[5] = { col::rgb(230, 60, 70), col::Gold, col::rgb(60, 140, 230), col::rgb(80, 190, 110), col::rgb(200, 90, 200) };
    for (int side = 0; side < 2; ++side) {
        int bx = side == 0 ? 196 : 1004;
        for (int k = 0; k < 5; ++k) {
            int x = bx + ((k % 3) - 1) * 24 + (k / 3) * 12, y = 112 + (k / 3) * 34 + (k % 2) * 8;
            r.line(x, y + 20, bx, 290, col::rgb(200, 200, 210), 1);
            r.fillEllipse(x, y, 17, 21, bcols[(k + side) % 5]);
            // CG ALGORITHM: midpoint ellipse outline for the balloons
            raster::ellipseMidpoint(x, y, 17, 21, col::shade(bcols[(k + side) % 5], 0.6f));
            r.fillEllipse(x - 6, y - 8, 4, 6, col::shade(bcols[(k + side) % 5], 1.6f));
        }
    }
    // ---- bunting garland ----
    for (int swag = 0; swag < 2; ++swag) {
        float x0 = 150 + swag * 455.0f, x1 = x0 + 455;
        for (int k = 0; k < 12; ++k) {
            float t0 = k / 12.0f, t1 = (k + 0.7f) / 12.0f;
            float ya = 52 + std::sin(t0 * 3.14159f) * 26, yb = 52 + std::sin(t1 * 3.14159f) * 26;
            Vec2 a(lerpf(x0, x1, t0), ya), b(lerpf(x0, x1, t1), yb);
            std::vector<Vec2> flag(3);
            flag[0] = a; flag[1] = b; flag[2] = Vec2((a.x + b.x) / 2, (a.y + b.y) / 2 + 22);
            r.fillPolygon(flag, bcols[(k + swag) % 5]);
        }
        for (int k = 0; k < 40; ++k) {
            float t0 = k / 40.0f, t1 = (k + 1) / 40.0f;
            r.line(ivec(lerpf(x0, x1, t0)), ivec(52 + std::sin(t0 * 3.14159f) * 26),
                   ivec(lerpf(x0, x1, t1)), ivec(52 + std::sin(t1 * 3.14159f) * 26), col::rgb(230, 230, 230), 1);
        }
    }

    // ---- stage front face ----
    r.fillRect(40, (int)STAGE_FRONT, 1160, 524, col::rgb(78, 46, 28));
    r.fillRect(40, (int)STAGE_FRONT, 1160, (int)STAGE_FRONT + 5, col::Gold);
    for (int x = 80; x < 1160; x += 80) r.line(x, (int)STAGE_FRONT + 8, x, 520, col::rgb(64, 36, 22), 2);
    r.text(600, 497, "SYLHET INTERNATIONAL UNIVERSITY", col::GoldLight, 18, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    // flower pots at the stage corners
    for (int side = 0; side < 2; ++side) {
        int x = side == 0 ? 96 : 1104;
        std::vector<Vec2> pot = quad(Vec2((float)x - 22, 432), Vec2((float)x + 22, 432), Vec2((float)x + 15, 466), Vec2((float)x - 15, 466));
        r.fillPolygon(pot, col::rgb(170, 90, 50), col::rgb(110, 56, 30));
        for (int k = 0; k < 7; ++k) {
            int fxp = x - 24 + k * 8, fyp = 420 - (k % 3) * 9;
            r.fillCircle(fxp, fyp + 8, 8, col::rgb(40, 120, 50));
            r.fillCircle(fxp, fyp, 6, k % 2 ? col::rgb(240, 80, 110) : col::rgb(250, 220, 80));
            r.fillCircle(fxp, fyp, 2, col::rgb(255, 250, 220));
        }
    }

    // ---- curtains + valance ----
    drawCurtain(r, false);
    drawCurtain(r, true);
    r.fillRect(0, 0, 1199, 44, col::rgb(128, 14, 28));
    for (int x = 0; x < 1240; x += 60) {
        r.fillEllipse(x + 30, 44, 32, 16, col::rgb(128, 14, 28));
        r.ellipseArc(x + 30, 44, 180, 360, 32, 16, col::Gold, 2);
        r.fillCircle(x, 58, 4, col::GoldLight);
        r.line(x, 46, x, 56, col::Gold, 1);
    }
    r.fillRect(0, 0, 1199, 6, col::rgb(80, 8, 18));
    r.text(600, 20, "SIU AUDITORIUM", col::GoldLight, 18, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    // spotlight cans hanging under the valance
    for (int i = 0; i < 3; ++i) {
        std::vector<Vec2> can(4);
        can[0] = Vec2(-11, -14); can[1] = Vec2(11, -14); can[2] = Vec2(9, 12); can[3] = Vec2(-9, 12);
        float tilt = (px[i] - fx[i]) / (py[i] - fy[i]);
        // CG TRANSFORM: each spotlight can is rotated to point at its pool
        Matrix3 m = Matrix3::translation(fx[i], fy[i] - 6) * Matrix3::rotation(-std::atan(tilt));
        m.applyTo(can);
        r.line(ivec(fx[i]), 40, ivec(fx[i]), ivec(fy[i] - 14), col::rgb(40, 40, 46), 2);
        r.fillPolygon(can, col::rgb(30, 30, 36), col::rgb(80, 80, 90));
        Vec2 lens = m.apply(Vec2(0, 12));
        r.fillEllipse(ivec(lens.x), ivec(lens.y), 8, 3, col::rgb(255, 250, 220));
    }

    // ---- audience area with silhouettes ----
    r.gradientRect(0, 524, Renderer::W, Renderer::H, col::rgb(26, 22, 34), col::rgb(8, 8, 12), 12);
    std::vector<Head> heads = audienceHeads();
    for (size_t i = 0; i < heads.size(); ++i) {
        const Head& h = heads[i];
        int body = col::rgb(18 + h.kind * 4, 18 + h.kind * 3, 28 + h.kind * 5);
        r.fillEllipse(h.x, h.y + h.r * 2, h.r * 2 + 6, h.r + 8, body);
        if (h.kind == 1) r.fillEllipse(h.x, h.y + 2, h.r + 4, h.r + 6, col::rgb(40, 26, 44));     // hijab
        r.fillCircle(h.x, h.y, h.r, col::rgb(28, 22, 26));
        r.arc(h.x, h.y, 30, 150, h.r, col::rgb(110, 90, 80), 2);                                 // rim light from the stage
    }

    bg_.capture(0, 0, Renderer::W - 1, Renderer::H - 1);
    bgBuilt_ = true;
}

// ---------------------------------------------------------------------------
// Dynamic drawing
// ---------------------------------------------------------------------------
void AwardScene::drawRostrum(Renderer& r) const {
    const float X1 = -440, X2 = -372, yB = 422, yF = 448;
    int wood = col::rgb(110, 66, 36);
    box(r, X1, X2, yB, yF, 0, 70, col::shade(wood, 1.2f), wood, col::shade(wood, 0.7f));
    // slanted reading top
    r.fillPolygon(quad(P(X1 - 4, yB - 2, 82), P(X2 + 4, yB - 2, 82), P(X2 + 4, yF + 3, 70), P(X1 - 4, yF + 3, 70)),
                  col::rgb(140, 90, 52), col::rgb(80, 48, 26));
    Vec2 c = P((X1 + X2) / 2, yF, 38);
    r.fillCircle(ivec(c.x), ivec(c.y), 15, col::Gold);
    r.fillCircle(ivec(c.x), ivec(c.y), 12, col::SiuGreen);
    r.text(ivec(c.x), ivec(c.y), "SIU", col::White, 10, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    Vec2 m0 = P(X2 - 10, yB + 4, 80), m1 = P(X2 + 4, yB + 4, 104);
    r.line(ivec(m0.x), ivec(m0.y), ivec(m1.x), ivec(m1.y), col::rgb(40, 40, 44), 2);
    r.fillEllipse(ivec(m1.x), ivec(m1.y), 4, 5, col::rgb(30, 30, 34));
}

void AwardScene::drawGloryRays(Renderer& r) const {
    if (phase_ != PH_CELEBRATE) return;
    float grow = easeInOut(clampf(celebrateT_ / 0.8f, 0, 1));
    Vec2 c(600, 300);
    r.setViewport(140, 206, 1059, (int)STAGE_BACK - 4);
    for (int i = 0; i < 14; ++i) {
        std::vector<Vec2> tri(3);
        float len = 420 * grow;
        tri[0] = Vec2(0, 0); tri[1] = Vec2(len, -len * 0.07f); tri[2] = Vec2(len, len * 0.07f);
        // CG TRANSFORM: rays rotated about the champion (T * R), angle grows with time
        Matrix3 m = Matrix3::translation(c.x, c.y) * Matrix3::rotation(celebrateT_ * 0.35f + i * 6.2832f / 14);
        m.applyTo(tri);
        r.fillPolygon(tri, col::lerp(col::rgb(24, 32, 66), draw_ ? col::rgb(190, 215, 250) : col::GoldLight, i % 2 ? 0.30f : 0.16f));
    }
    r.resetViewport();
}

void AwardScene::drawBanner(Renderer& r) const {
    if (phase_ != PH_CELEBRATE) return;
    float s = easeOutBack(clampf((celebrateT_ - 0.3f) / 0.7f, 0, 1));
    if (s < 0.03f) return;
    const float cx = 600, cy = 148;
    // CG TRANSFORM: banner scales in about its centre (easeOutBack overshoot)
    Matrix3 m = Matrix3::scalingAbout(cx, cy, s, s);
    Vec2 a = m.apply(Vec2(cx - 380, cy - 66)), b = m.apply(Vec2(cx + 380, cy + 66));
    int accent = draw_ ? col::rgb(170, 200, 245) : col::Gold;
    r.fillRoundRect((int)a.x + 6, (int)a.y + 7, (int)b.x + 6, (int)b.y + 7, 16, col::Shadow);
    r.fillRoundRect((int)a.x, (int)a.y, (int)b.x, (int)b.y, 16, col::Panel);
    r.gradientRect((int)a.x + 8, (int)a.y + 8, (int)b.x - 8, (int)(a.y + 50 * s), col::PanelLight, col::Panel, 8);
    r.roundRect((int)a.x, (int)a.y, (int)b.x, (int)b.y, 16, accent, 3);
    r.roundRect((int)a.x + 6, (int)a.y + 6, (int)b.x - 6, (int)b.y - 6, 12, col::shade(accent, 0.5f), 1);
    if (s < 0.5f) return;
    std::string l1, l2, l3;
    if (!draw_) {
        l1 = "CONGRATULATIONS";
        l2 = winner_ == 0 ? p1_.name : p2_.name;
        l3 = "Champion  -  SIU Chess Championship 2026";
    } else {
        l1 = "MATCH DRAWN  -  CONGRATULATIONS";
        l2 = p1_.name + "  &  " + p2_.name;
        l3 = "Certificate of Excellence  -  Co-Finalists";
    }
    for (size_t i = 0; i < l2.size(); ++i) if (l2[i] >= 'a' && l2[i] <= 'z') l2[i] = (char)(l2[i] - 32);
    int w = (int)(700 * s);
    r.text((int)cx, (int)(cy - 40 * s), l1, accent, fitPx(r, l1, w, (int)(24 * s), FONT_BOLD), ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    r.textShadow((int)cx, (int)(cy + 2 * s) - (int)(19 * s), l2, col::White, fitPx(r, l2, w, (int)(38 * s), FONT_BOLD), ALIGN_CENTER, FONT_BOLD, col::Shadow, 3);
    r.text((int)cx, (int)(cy + 44 * s), l3, col::TextDim, fitPx(r, l3, w, (int)(19 * s), FONT_SANS), ALIGN_CENTER, FONT_SANS, VALIGN_MIDDLE);
}

void AwardScene::drawBubble(Renderer& r) const {
    if (bubbleText_.empty() || !bubbleWho_) return;
    // Speech is shown as a caption above the audience so it never hides the
    // stage or the banner; the speaker's mouth animates (talking).
    if (phase_ == PH_CELEBRATE && celebrateT_ >= 2.2f) return;
    int px = 18;
    int w = std::min(880, r.textWidth(bubbleText_, px) + 60);
    px = fitPx(r, bubbleText_, w - 30, px, FONT_SANS);
    int x1 = 600 - w / 2;
    r.fillRoundRect(x1 + 4, 552, x1 + w + 4, 606, 12, col::Shadow);
    r.fillRoundRect(x1, 548, x1 + w, 602, 12, col::rgb(252, 250, 242));
    r.roundRect(x1, 548, x1 + w, 602, 12, col::SiuGreen, 2);
    int nw = r.textWidth(bubbleWho_->name, 14, FONT_BOLD) + 20;
    r.fillRoundRect(x1 + 16, 538, x1 + 16 + nw, 560, 10, col::SiuGreen);
    r.text(x1 + 16 + nw / 2, 549, bubbleWho_->name, col::White, 14, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    r.text(600, 582, bubbleText_, col::rgb(30, 30, 40), px, ALIGN_CENTER, FONT_SANS, VALIGN_MIDDLE);
}

void AwardScene::drawAudienceHands(Renderer& r, float time) const {
    if (phase_ != PH_CELEBRATE) return;
    std::vector<Head> heads = audienceHeads();
    for (size_t i = 1; i < heads.size(); i += 3) {
        const Head& h = heads[i];
        float c = std::fabs(std::sin(time * 9 + i * 1.7f));
        int arm = col::rgb(44, 40, 58), skin = col::rgb(120, 92, 76);
        int hy = h.y - h.r - 6;
        for (int sd = -1; sd <= 1; sd += 2) {
            int hx = h.x + sd * (3 + (int)(c * 6));
            r.line(h.x + sd * (h.r + 4), h.y + h.r + 6, hx, hy, arm, 6);
            r.fillCircle(hx, hy, 4, skin);
        }
    }
}

void AwardScene::drawEndPanel(Renderer& r) {
    if (phase_ != PH_CELEBRATE || celebrateT_ < 2.2f) return;
    ui::panel(r, 300, 540, 900, 666, "", draw_ ? col::rgb(150, 190, 240) : col::Gold);
    std::string line = draw_ ? "Both finalists receive the Certificate of Excellence"
                             : "Runner-up: " + (winner_ == 0 ? p2_.name : p1_.name) + "  -  Certificate of Excellence";
    r.text(600, 552, line, col::Text, fitPx(r, line, 560, 18, FONT_BOLD), ALIGN_CENTER, FONT_BOLD);
    r.text(600, 578, "Thank you for playing SIU CHESS ARENA!", col::TextDim, 15, ALIGN_CENTER);
    btnRestart_.render(r);
    btnExit_.render(r);
}

namespace {
struct Item { float y; int kind; Character* c; int idx; };
bool itemLess(const Item& a, const Item& b) { return a.y < b.y; }
}

void AwardScene::render(Renderer& r) {
    if (!bgBuilt_ || !bg_.valid()) buildBackground(r);
    float time = game_.time();
    bg_.draw(0, 0);
    drawGloryRays(r);

    // pulsing ring on the award position
    if (phase_ < PH_CELEBRATE) {
        float p = 0.5f + 0.5f * std::sin(time * 4);
        r.ellipse(600, (int)AWARD_Y + 4, 56 + (int)(p * 8), 13 + (int)(p * 2), col::GoldLight, 2);
    }

    std::vector<Item> items;
    Character* cs[5] = { &p1_, &p2_, &teacher_, &judge_, &rafi_ };
    for (int i = 0; i < 5; ++i) { Item it = { cs[i]->pos.y, 0, cs[i], 0 }; items.push_back(it); }
    for (int i = 0; i < 2; ++i) { Item it = { chair_[i].y - 0.5f, 1, 0, i }; items.push_back(it); }
    Item ros = { 448, 2, 0, 0 };
    items.push_back(ros);
    std::stable_sort(items.begin(), items.end(), itemLess);
    for (size_t i = 0; i < items.size(); ++i) {
        const Item& it = items[i];
        if (it.kind == 1) drawFrontChair(r, chair_[it.idx], col::rgb(150, 30, 44));
        else if (it.kind == 2) drawRostrum(r);
        else {
            it.c->render(r, time);
            // certificates held by the receivers / the teacher (draw ceremony)
            if (draw_) {
                if (it.c == &teacher_ && phase_ <= PH_HANDOVER) {
                    int left = 2 - (int)received_[0] - (int)received_[1] - (phase_ == PH_HANDOVER ? 1 : 0);
                    Vec2 hp = teacher_.handPosition();
                    for (int k = 0; k < left; ++k) drawCertificate(r, Vec2(hp.x + k * 4, hp.y + 4 - k * 4), teacher_.scale);
                }
                for (int k = 0; k < 2; ++k)
                    if (it.c == cs[k] && received_[k]) {
                        Vec2 hp = cs[k]->handPosition();
                        drawCertificate(r, Vec2(hp.x, hp.y + 2), cs[k]->scale * 1.1f);
                    }
            }
        }
    }

    // item travelling from the teacher's hands to the receiver
    if (phase_ == PH_HANDOVER) {
        float e = easeInOut(clampf(phaseT_ / 1.3f, 0, 1));
        Vec2 d = itemTo_ - itemFrom_;
        // CG TRANSFORM: translation of the trophy/certificate along the hand-over
        // path, T(dx * e, dy * e - arc), applied to its start point.
        Matrix3 m = Matrix3::translation(d.x * e, d.y * e - std::sin(e * 3.14159f) * 26);
        Vec2 p = m.apply(itemFrom_);
        if (draw_) drawCertificate(r, p, teacher_.scale * 1.1f);
        else Character::drawTrophy(r, p.x, p.y + 8 * teacher_.scale, teacher_.scale * 0.8f, time);
        particles_.emitSparkle(p.x, p.y - 20, 1, col::GoldLight);
    }

    drawAudienceHands(r, time);
    particles_.render(r);
    drawBanner(r);
    drawBubble(r);
    if (phase_ < PH_CELEBRATE) {
        std::string obj = draw_ ? "Prize-giving: both finalists receive the Certificate of Excellence"
                                : "Prize-giving: the champion receives the SIU Chess Championship trophy";
        ui::hintBar(r, obj);
    }
    drawEndPanel(r);
}

// ---------------------------------------------------------------------------
// --shot debug moments
// ---------------------------------------------------------------------------
void AwardScene::debugSetup(const std::string& tag) {
    if (tag.empty()) return;
    if (tag == "drawfull") {
        // whole draw ceremony from the start (for testing the scripted flow)
        TournamentData& d = game_.data();
        d.result = chess::RESULT_DRAW;
        d.reason = chess::REASON_THREEFOLD;
        d.winnerIndex = -1;
        onEnter();
        return;
    }
    Player* ps[2] = { &p1_, &p2_ };
    teacher_.stop();
    teacher_.pos = draw_ ? Vec2(600, 400) : Vec2(546, AWARD_Y);
    teacher_.facing = draw_ ? FACE_DOWN : FACE_RIGHT;
    for (int i = 0; i < 2; ++i) { ps[i]->setSitAmount(0); ps[i]->standUp(); }
    judge_.pose = rafi_.pose = POSE_CLAP;
    if (!draw_) {
        Player& w = *ps[winner_];
        Player& l = *ps[1 - winner_];
        w.pos = Vec2(654, AWARD_Y);
        w.facing = FACE_LEFT;
        l.pose = POSE_CLAP;
        if (tag == "handover") {
            teacher_.pose = POSE_GIVE;
            w.pose = POSE_GIVE;
            setPhase(PH_HANDOVER);
            phaseT_ = -0.45f;     // the shot runs ~1 s: lands mid-way
            say("Congratulations! You played a wonderful final.", 2.6f);
        } else if (tag == "celebrate") {
            w.pose = POSE_HOLD_TROPHY;
            teacher_.pose = POSE_STAND;
            startCelebration();
        }
    } else {
        p1_.pos = Vec2(512, 440); p2_.pos = Vec2(688, 440);
        if (tag == "draw" || tag == "celebrate") {
            received_[0] = received_[1] = true;
            teacher_.pose = POSE_STAND;
            startCelebration();
        } else if (tag == "handover") {
            received_[0] = true;
            handIndex_ = 1;
            teacher_.facing = FACE_RIGHT;
            teacher_.pose = POSE_GIVE;
            p2_.pose = POSE_GIVE;
            p2_.facing = FACE_LEFT;
            p1_.facing = FACE_DOWN; p1_.pose = POSE_GIVE;
            setPhase(PH_HANDOVER);
            phaseT_ = -0.45f;
        }
    }
    updateScales();
}
