// ============================================================================
//  OfficeScene.cpp - the SIU Information Office (see OfficeScene.h).
// ============================================================================
#include "scenes/OfficeScene.h"
#include "core/Game.h"
#include "gfx/Color.h"
#include "gfx/Raster.h"
#include "gfx/PieceRenderer.h"
#include "ui/Widgets.h"
#include <cmath>
#include <ctime>
#include <cstdlib>
#include <algorithm>

// ============================================================================
//  Shared scenery helpers
// ============================================================================
namespace sceneart {

std::vector<Vec2> quad(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4) {
    std::vector<Vec2> q(4);
    q[0] = Vec2(x1, y1); q[1] = Vec2(x2, y2); q[2] = Vec2(x3, y3); q[3] = Vec2(x4, y4);
    return q;
}

// x on the line from the vanishing point through the back-edge point (xb, backY).
static float radialX(Vec2 vp, float backY, float xb, float y) {
    return vp.x + (xb - vp.x) * (y - vp.y) / (backY - vp.y);
}

static unsigned hash2(int a, int b) {
    unsigned h = ((unsigned)a * 73856093u) ^ ((unsigned)b * 19349663u);
    h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    return h;
}

void perspectiveFloor(Renderer& r, Vec2 vp, float backY, float xb0, float xb1, int cols,
                      const std::vector<float>& rowY, int c1, int c2, int grout,
                      float clipX1, float clipY1, float clipX2, float clipY2) {
    (void)r;
    int nRows = (int)rowY.size() - 1;
    for (int k = 0; k < nRows; ++k) {
        float ya = rowY[k], yb = rowY[k + 1];
        float depthShade = 0.86f + 0.14f * k / (float)(nRows > 1 ? nRows - 1 : 1);
        for (int i = 0; i < cols; ++i) {
            float xa = xb0 + (xb1 - xb0) * i / cols, xc = xb0 + (xb1 - xb0) * (i + 1) / cols;
            std::vector<Vec2> tile = quad(radialX(vp, backY, xa, ya), ya, radialX(vp, backY, xc, ya), ya,
                                          radialX(vp, backY, xc, yb), yb, radialX(vp, backY, xa, yb), yb);
            int base = ((i + k) % 2) ? c2 : c1;
            float marble = 0.95f + 0.07f * (hash2(i, k) % 100) / 100.0f;
            // CG ALGORITHM: scan-line polygon fill (edge table + active edges)
            // paints every perspective floor tile.
            raster::fillPolygonScanline(tile, col::shade(base, marble * depthShade));
        }
    }
    float yEnd = rowY.back();
    // Grout lines: radial lines toward the vanishing point and horizontal
    // row lines.
    for (int i = 0; i <= cols; ++i) {
        float xb = xb0 + (xb1 - xb0) * i / cols;
        float x1 = xb, y1 = backY, x2 = radialX(vp, backY, xb, yEnd), y2 = yEnd;
        // CG ALGORITHM: Cohen-Sutherland line clipping of the converging grout
        // lines against the floor viewport, then Bresenham scan conversion.
        if (raster::clipLineCohenSutherland(x1, y1, x2, y2, clipX1, clipY1, clipX2, clipY2))
            raster::lineBresenham((int)x1, (int)y1, (int)x2, (int)y2, grout);
    }
    for (int k = 0; k <= nRows; ++k) {
        float y = rowY[k];
        float x1 = radialX(vp, backY, xb0, y), y1 = y, x2 = radialX(vp, backY, xb1, y), y2 = y;
        if (raster::clipLineCohenSutherland(x1, y1, x2, y2, clipX1, clipY1, clipX2, clipY2))
            raster::lineBresenham((int)x1, (int)y1, (int)x2, (int)y2, grout);
    }
}

Vec2 toward(Vec2 vp, Vec2 p, float depth) {
    return Vec2(vp.x + (p.x - vp.x) * (1.0f - depth), vp.y + (p.y - vp.y) * (1.0f - depth));
}

void perspectiveBox(Renderer& r, Vec2 vp, float x1, float y1, float x2, float y2, float depth,
                    int front, int top, int side) {
    Vec2 a(x1, y1), b(x2, y1), c(x2, y2), d(x1, y2);
    Vec2 ab = toward(vp, a, depth), bb = toward(vp, b, depth), cb = toward(vp, c, depth), db = toward(vp, d, depth);
    int edge = col::shade(front, 0.6f);
    if (x2 < vp.x) r.fillPolygon(quad(b.x, b.y, bb.x, bb.y, cb.x, cb.y, c.x, c.y), side, edge);        // right side
    else if (x1 > vp.x) r.fillPolygon(quad(a.x, a.y, ab.x, ab.y, db.x, db.y, d.x, d.y), side, edge);   // left side
    if (y1 > vp.y) r.fillPolygon(quad(a.x, a.y, b.x, b.y, bb.x, bb.y, ab.x, ab.y), top, edge);         // top face
    else if (y2 < vp.y) r.fillPolygon(quad(d.x, d.y, c.x, c.y, cb.x, cb.y, db.x, db.y), side, edge);   // underside
    r.fillRect((int)x1, (int)y1, (int)x2, (int)y2, front);
    r.rect((int)x1, (int)y1, (int)x2, (int)y2, edge, 1);
}

void speechBubble(Renderer& r, int x, int y, const std::string& text, int accent, float time) {
    int bob = (int)(std::sin(time * 4.0f) * 3);
    y += bob;
    int w = r.textWidth(text, 16, FONT_BOLD) + 28;
    int x1 = x - w / 2, y1 = y - 48, y2 = y - 12;
    if (x1 < 8) x1 = 8;
    if (x1 + w > Renderer::W - 8) x1 = Renderer::W - 8 - w;
    r.fillRoundRect(x1 + 3, y1 + 4, x1 + w + 3, y2 + 4, 12, col::Shadow);
    std::vector<Vec2> tail = quad((float)x - 9, (float)y2 - 2, (float)x + 9, (float)y2 - 2, (float)x + 1, (float)y, (float)x, (float)y);
    r.fillPolygon(tail, col::White, accent, 2);
    r.fillRoundRect(x1, y1, x1 + w, y2, 12, col::White);
    r.roundRect(x1, y1, x1 + w, y2, 12, accent, 2);
    r.fillRect(x - 7, y2 - 2, x + 7, y2 + 1, col::White);
    r.text(x1 + w / 2, (y1 + y2) / 2, text, col::rgb(30, 34, 50), 16, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
}

void pointerArrow(Renderer& r, int x, int y, float time) {
    float bob = std::sin(time * 5.0f) * 6.0f;
    // CG TRANSFORM: translation (bobbing) + scaling (pulse) of the arrow.
    float s = 1.0f + 0.08f * std::sin(time * 10.0f);
    Matrix3 m = Matrix3::translation((float)x, (float)y + bob) * Matrix3::scaling(s, s);
    std::vector<Vec2> a(7);
    a[0] = Vec2(-7, -34); a[1] = Vec2(7, -34); a[2] = Vec2(7, -16); a[3] = Vec2(16, -16);
    a[4] = Vec2(0, 0); a[5] = Vec2(-16, -16); a[6] = Vec2(-7, -16);
    m.applyTo(a);
    r.fillPolygon(a, col::GoldLight, col::GoldDark, 2);
}

} // namespace sceneart

using namespace sceneart;

// ============================================================================
//  Office layout constants (screen space)
// ============================================================================
namespace {
const Vec2 VP(600, 190);                 // vanishing point (eye level y = 190)
const float BACK_Y = 310;                // floor line of the back wall
const Vec2 DOOR_PT(95, 352);             // doorway (left wall)
const Vec2 DESK_SPOT0(540, 455), DESK_SPOT1(712, 455);
const Vec2 TEACHER_POS(612, 322);
const Vec2 CLOCK_C(640, 112);
const float PI = 3.14159265f;

float officeScale(float y) { return Character::depthScale(y, 320, 660, 0.82f, 1.08f); }

std::vector<Vec2> poly(const float* xy, int n) {
    std::vector<Vec2> p(n);
    for (int i = 0; i < n; ++i) p[i] = Vec2(xy[2 * i], xy[2 * i + 1]);
    return p;
}
}

OfficeScene::OfficeScene(Game& g)
    : Scene(g), phase_(ARRIVAL), phaseTime_(0), doorOpen_(0), doorTarget_(0), clockBase_(0),
      wentToForm_(false), rafiPathSet_(false) {
    setupParticipantLooks(p_[0], p_[1]);
    teacher_.look = femaleTeacherLook();
    teacher_.name = "Ms. Tahmina Akter";
    teacher_.labelColor = col::SiuGreen;
    teacher_.pos = TEACHER_POS;
    teacher_.facing = FACE_DOWN;
    teacher_.scale = officeScale(TEACHER_POS.y);
    rafi_.look = volunteerLook();
    rafi_.name = "Rafi";
    rafi_.labelColor = col::rgb(230, 120, 20);
    rafi_.visible = false;
    rafi_.speed = 135.0f;
    placeAtDesk();
    buildCollision();
    // Wall clock shows the real local time of day.
    std::time_t now = std::time(0);
    std::tm* lt = std::localtime(&now);
    if (lt) clockBase_ = (float)(lt->tm_hour * 3600 + lt->tm_min * 60 + lt->tm_sec);
}

void OfficeScene::buildCollision() {
    cm_.clear();
    cm_.setBounds(RectF(20, 312, 1180, 662));
    cm_.addObstacle(RectF(0, 0, 60, 372), "wall");
    cm_.addObstacle(RectF(60, 0, 130, 352), "wall");
    cm_.addObstacle(RectF(130, 0, 200, 333), "wall");
    cm_.addObstacle(RectF(1140, 0, 1200, 372), "wall");
    cm_.addObstacle(RectF(1070, 0, 1140, 352), "wall");
    cm_.addObstacle(RectF(200, 0, 350, 345), "bookshelf");
    cm_.addObstacle(RectF(440, 0, 812, 414), "desk");
    cm_.addObstacle(RectF(765, 0, 990, 340), "cabinet");
    cm_.addObstacle(RectF(990, 0, 1070, 362), "plant");
    cm_.addObstacle(RectF(898, 455, 1112, 505), "bench");
    cm_.addObstacle(RectF(1112, 596, 1170, 640), "plant");
}

std::string OfficeScene::playerName(int i) const {
    const TournamentData& d = game_.data();
    if (d.registered && !d.names[i].empty()) return d.names[i];
    return i == 0 ? "Player 1" : "Player 2";
}

bool OfficeScene::nearDesk(const Player& p) const {
    return p.pos.x > 415 && p.pos.x < 840 && p.pos.y < 505;
}

float OfficeScene::distToDoor(const Character& c) const { return (c.pos - DOOR_PT).length(); }

void OfficeScene::placeAtDoor() {
    p_[0].pos = Vec2(128, 405);
    p_[1].pos = Vec2(185, 462);
    p_[0].facing = p_[1].facing = FACE_RIGHT;
}

void OfficeScene::placeAtDesk() {
    p_[0].pos = DESK_SPOT0;
    p_[1].pos = DESK_SPOT1;
    p_[0].facing = p_[1].facing = FACE_UP;
}

void OfficeScene::setPhase(Phase p) {
    phase_ = p;
    phaseTime_ = 0;
}

void OfficeScene::onEnter() {
    dlg_ = DialogueManager();
    rafi_.visible = false;
    rafi_.stop();
    rafi_.waiting = false;
    rafiPathSet_ = false;
    doorOpen_ = doorTarget_ = 0;
    teacher_.talking = false;
    for (int i = 0; i < 2; ++i) { p_[i].frozen = false; p_[i].moving = false; p_[i].pose = POSE_STAND; }
    if (!game_.data().registered) {
        if (wentToForm_) {
            game_.showToast("Registration cancelled - talk to Ms. Tahmina when you are ready.", col::Warning, 3.0f);
        } else {
            placeAtDoor();
            doorOpen_ = 0.9f;            // the door swings shut behind the players
            game_.audio().play(SFX_DOOR);
        }
        wentToForm_ = false;
        setPhase(ARRIVAL);
    } else {
        wentToForm_ = false;
        if (!nearDesk(p_[0]) || !nearDesk(p_[1])) placeAtDesk();
        startConfirm();
    }
}

void OfficeScene::startWelcome() {
    std::vector<DialogueLine> L;
    int tc = col::SiuGreen;
    L.push_back(DialogueLine("Ms. Tahmina Akter", "Assalamu Alaikum, and welcome to the Information Office! I am Tahmina Akter, "
                             "the Registration Coordinator of the SIU Chess Championship 2026.", tc, &teacher_));
    L.push_back(DialogueLine(playerName(0), "Walaikum Assalam, Ma'am! We'd like to register for the chess championship!", col::Player1, &p_[0]));
    L.push_back(DialogueLine(playerName(1), "We are both ready to play in the final match.", col::Player2, &p_[1]));
    L.push_back(DialogueLine("Ms. Tahmina Akter", "Wonderful! Please fill in the registration form with your full names. "
                             "Player 1 will play with the White pieces and Player 2 with the Black pieces.", tc, &teacher_));
    dlg_.start(L, 1);
    p_[0].facing = p_[1].facing = FACE_UP;
    setPhase(WELCOME_TALK);
}

void OfficeScene::startConfirm() {
    const TournamentData& d = game_.data();
    std::vector<DialogueLine> L;
    int tc = col::SiuGreen;
    L.push_back(DialogueLine("Ms. Tahmina Akter", "Registration successful! " + d.names[0] + " (" + d.ids[0] +
                             ") will play White, and " + d.names[1] + " (" + d.ids[1] + ") will play Black.", tc, &teacher_));
    L.push_back(DialogueLine("Ms. Tahmina Akter", "The final will be held in the C Lab. Our student volunteer Rafi will guide you there "
                             "- he is coming right now.", tc, &teacher_));
    dlg_.start(L, 2);
    game_.audio().play(SFX_SUCCESS);
    p_[0].facing = p_[1].facing = FACE_UP;
    setPhase(CONFIRM_TALK);
}

void OfficeScene::startVolunteerTalk() {
    const TournamentData& d = game_.data();
    std::vector<DialogueLine> L;
    int vc = col::rgb(230, 120, 20);
    L.push_back(DialogueLine("Rafi (Student Volunteer)", "Hi " + d.names[0] + ", hi " + d.names[1] +
                             "! I'm Rafi, a student volunteer of the SIU Chess Club. Congratulations on registering!", vc, &rafi_));
    L.push_back(DialogueLine("Rafi (Student Volunteer)", "I'll guide you to the C Lab where the final will be held - please follow me!", vc, &rafi_));
    L.push_back(DialogueLine(playerName(0), "Thank you, Rafi! Lead the way.", col::Player1, &p_[0]));
    dlg_.start(L, 3);
    setPhase(VOLUNTEER_TALK);
}

// ---------------------------------------------------------------------------
void OfficeScene::update(float dt) {
    InputManager& in = game_.input();
    phaseTime_ += dt;

    bool control = !dlg_.active() && (phase_ == ARRIVAL || phase_ == FOLLOW_OUT);
    for (int i = 0; i < 2; ++i) {
        p_[i].name = playerName(i);
        p_[i].frozen = !control;
        p_[i].scale = officeScale(p_[i].pos.y);
    }
    for (int i = 0; i < 2; ++i) {
        std::vector<Character*> others;
        others.push_back(&p_[1 - i]);
        if (rafi_.visible) others.push_back(&rafi_);
        p_[i].handleInput(in, cm_, others, dt);
    }
    teacher_.updatePath(dt);
    if (rafi_.visible) {
        rafi_.scale = officeScale(rafi_.pos.y);
        rafi_.updatePath(dt);
    }
    dlg_.update(dt, in, &game_.audio());

    // Door leaf animation (eased toward its target).
    float ds = dt * 2.6f;
    if (doorOpen_ < doorTarget_) doorOpen_ = std::min(doorTarget_, doorOpen_ + ds);
    else if (doorOpen_ > doorTarget_) doorOpen_ = std::max(doorTarget_, doorOpen_ - ds);

    switch (phase_) {
        case ARRIVAL: {
            bool n0 = nearDesk(p_[0]), n1 = nearDesk(p_[1]);
            if (n0 && n1 && (p_[0].interactPressed(in) || p_[1].interactPressed(in))) {
                game_.audio().play(SFX_CLICK);
                startWelcome();
            } else if ((n0 && p_[0].interactPressed(in)) || (n1 && p_[1].interactPressed(in))) {
                game_.showToast("Both participants must be at the desk to register together.", col::Warning);
            }
            break;
        }
        case WELCOME_TALK:
            if (!dlg_.active()) {
                wentToForm_ = true;
                if (!game_.states().changeState(REGISTRATION) && !game_.states().transitioning()) {
                    wentToForm_ = false;
                    setPhase(ARRIVAL);
                }
            }
            break;
        case CONFIRM_TALK:
            if (!dlg_.active()) {
                setPhase(VOLUNTEER_ENTER);
                rafi_.visible = true;
                rafi_.pos = DOOR_PT;
                rafi_.facing = FACE_RIGHT;
                rafi_.waiting = false;
                rafiPathSet_ = false;
                doorTarget_ = 1.0f;
                game_.audio().play(SFX_DOOR);
            }
            break;
        case VOLUNTEER_ENTER:
            if (!rafiPathSet_ && phaseTime_ > 0.4f) {
                float px = std::min(p_[0].pos.x, p_[1].pos.x) - 100.0f;
                float py = (p_[0].pos.y + p_[1].pos.y) * 0.5f + 22.0f;
                px = clampf(px, 170, 900);
                py = clampf(py, 430, 640);
                std::vector<Vec2> path;
                path.push_back(Vec2(150, 412));
                path.push_back(Vec2(px, py));
                rafi_.setPath(path);
                rafiPathSet_ = true;
            }
            if (rafiPathSet_ && rafi_.pos.x > 190) doorTarget_ = 0.0f;
            for (int i = 0; i < 2; ++i) if (rafiPathSet_) p_[i].faceTowards(rafi_.pos);
            if (rafiPathSet_ && rafi_.arrived()) {
                rafi_.facing = FACE_RIGHT;
                startVolunteerTalk();
            }
            break;
        case VOLUNTEER_TALK:
            if (!dlg_.active()) {
                std::vector<Vec2> path;
                path.push_back(Vec2(210, 425));
                path.push_back(Vec2(DOOR_PT.x + 8, DOOR_PT.y + 6));
                rafi_.setPath(path);
                setPhase(FOLLOW_OUT);
            }
            break;
        case FOLLOW_OUT: {
            if (distToDoor(rafi_) < 80) doorTarget_ = 1.0f;
            if (rafi_.arrived()) rafi_.faceTowards((p_[0].pos + p_[1].pos) * 0.5f);
            bool bothNear = distToDoor(p_[0]) < 190 && distToDoor(p_[1]) < 190;
            if (rafi_.arrived() && bothNear) {
                if (game_.states().changeState(VOLUNTEER_GUIDE)) {
                    game_.audio().play(SFX_DOOR);
                    setPhase(LEAVING);
                }
            }
            break;
        }
        case LEAVING:
            break;
    }
}

// ---------------------------------------------------------------------------
//  Static background (drawn once, cached)
// ---------------------------------------------------------------------------
void OfficeScene::buildBackground(Renderer& r) {
    r.clear(col::rgb(40, 40, 50));

    // ---- ceiling ----------------------------------------------------------
    const float ceil[] = { 0, 0, 1200, 0, 1200, 10, 1000, 70, 200, 70, 0, 10 };
    r.fillPolygon(poly(ceil, 6), col::rgb(238, 236, 228));
    r.line(200, 70, 1000, 70, col::rgb(190, 180, 160), 2);
    r.line(0, 10, 200, 70, col::rgb(200, 192, 175), 1);
    r.line(1000, 70, 1200, 10, col::rgb(200, 192, 175), 1);
    // ceiling light panels (lying in the ceiling plane -> trapezoids)
    for (int k = 0; k < 2; ++k) {
        float xb0 = k == 0 ? 330.0f : 770.0f, xb1 = xb0 + 100;
        float yN = 34, yF = 58;      // near / far edge
        float fN = (VP.y - yN) / (VP.y - 70), fF = (VP.y - yF) / (VP.y - 70);
        std::vector<Vec2> panel = quad(VP.x + (xb0 - VP.x) * fF, yF, VP.x + (xb1 - VP.x) * fF, yF,
                                       VP.x + (xb1 - VP.x) * fN, yN, VP.x + (xb0 - VP.x) * fN, yN);
        r.fillPolygon(panel, col::rgb(255, 252, 232), col::rgb(170, 170, 170), 2);
        r.line((int)panel[0].x + 4, (int)(yF + yN) / 2, (int)panel[1].x - 4, (int)(yF + yN) / 2, col::rgb(230, 228, 210), 1);
    }

    // ---- back wall ----------------------------------------------------------
    r.gradientRect(200, 70, 1000, 250, col::rgb(246, 238, 214), col::rgb(232, 220, 192), 24);
    r.fillRect(200, 238, 1000, 244, col::SiuMaroon);
    r.gradientRect(200, 250, 1000, 300, col::rgb(158, 108, 68), col::rgb(132, 88, 54), 6);
    for (int x = 220; x < 1000; x += 52) r.line(x, 252, x, 298, col::rgb(120, 78, 46), 1);
    r.fillRect(200, 300, 1000, 310, col::rgb(88, 56, 34));

    // ---- side walls (oblique polygons toward the vanishing point) ---------
    const float lw[] = { 0, 10, 200, 70, 200, 250, 0, 280 };
    const float lwain[] = { 0, 280, 200, 250, 200, 310, 0, 370 };
    const float rw[] = { 1000, 70, 1200, 10, 1200, 280, 1000, 250 };
    const float rwain[] = { 1000, 250, 1200, 280, 1200, 370, 1000, 310 };
    r.fillPolygon(poly(lw, 4), col::rgb(226, 214, 186));
    r.fillPolygon(poly(lwain, 4), col::rgb(130, 88, 54));
    r.fillPolygon(poly(rw, 4), col::rgb(222, 210, 182));
    r.fillPolygon(poly(rwain, 4), col::rgb(126, 84, 52));
    r.fillPolygon(sceneart::quad(0, 274, 200, 238, 200, 244, 0, 283), col::SiuMaroon);
    r.fillPolygon(sceneart::quad(1000, 238, 1200, 274, 1200, 283, 1000, 244), col::SiuMaroon);
    r.line(200, 70, 200, 310, col::rgb(170, 150, 120), 2);
    r.line(1000, 70, 1000, 310, col::rgb(170, 150, 120), 2);

    // ---- floor ------------------------------------------------------------
    std::vector<float> rows;
    for (int k = 0; k < 8; ++k) rows.push_back(VP.y + 120.0f * std::pow(1.25f, (float)k));
    perspectiveFloor(r, VP, BACK_Y, 200, 1000, 16, rows, col::rgb(226, 210, 184), col::rgb(198, 178, 150),
                     col::rgb(168, 146, 118), 0, BACK_Y, Renderer::W - 1, Renderer::H - 1);
    // baseboard shadow lines along the side walls
    r.line(0, 370, 200, 310, col::rgb(70, 46, 28), 3);
    r.line(1000, 310, 1200, 370, col::rgb(70, 46, 28), 3);
    // a soft rug in front of the desk
    std::vector<Vec2> rug = sceneart::quad(470, 425, 780, 425, 820, 520, 430, 520);
    r.fillPolygon(rug, col::rgb(128, 32, 48), col::rgb(220, 180, 90), 2);
    std::vector<Vec2> rugIn = sceneart::quad(484, 433, 766, 433, 800, 512, 450, 512);
    r.polygon(rugIn, col::rgb(220, 180, 90), 1);

    // ---- door on the left wall (frame + dark doorway; leaf is animated) ----
    const float frame[] = { 28, 365, 162, 324, 162, 146, 28, 136 };
    r.fillPolygon(poly(frame, 4), col::rgb(96, 62, 38));
    const float opening[] = { 40, 360, 150, 327, 150, 158, 40, 150 };
    r.fillPolygon(poly(opening, 4), col::rgb(170, 182, 196));
    r.fillPolygon(sceneart::quad(40, 330, 150, 310, 150, 327, 40, 360), col::rgb(150, 154, 160));   // corridor floor
    r.fillRoundRect(62, 116, 128, 134, 4, col::rgb(20, 140, 70));
    r.text(95, 125, "EXIT", col::White, 13, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    r.fillRect(172, 196, 182, 212, col::rgb(245, 245, 240));
    r.rect(172, 196, 182, 212, col::rgb(150, 150, 150), 1);

    // ---- bookshelf (pseudo-3D box against the back wall) -------------------
    perspectiveBox(r, VP, 205, 118, 318, 330, 0.143f, col::rgb(112, 72, 42), col::rgb(140, 96, 60), col::rgb(92, 58, 34));
    r.fillRect(213, 126, 310, 322, col::rgb(64, 40, 24));
    const int bookCols[] = { col::rgb(180, 40, 50), col::rgb(40, 90, 160), col::rgb(220, 170, 60), col::rgb(40, 130, 90),
                             col::rgb(120, 60, 140), col::rgb(230, 230, 220), col::rgb(200, 100, 40) };
    for (int s = 0; s < 4; ++s) {
        int sy = 126 + s * 49, by = sy + 45;
        if (s == 0) {
            Character::drawTrophy(r, 238, (float)by, 0.55f, 0.6f);
            int x = 262;
            for (int b = 0; x < 304; ++b) { int w = 7 + (b * 5) % 6; r.fillRect(x, by - 32 - (b % 3) * 3, x + w, by, bookCols[(b + 2) % 7]); x += w + 1; }
        } else {
            int x = 216;
            for (int b = 0; x < 300; ++b) {
                int w = 7 + (b * 7 + s * 3) % 7, h = 30 + (b * 11 + s * 5) % 12;
                if ((b + s) % 6 == 5) { x += 4; continue; }
                r.fillRect(x, by - h, x + w, by, bookCols[(b + s * 3) % 7]);
                r.line(x + 1, by - h + 5, x + w - 1, by - h + 5, col::rgb(240, 220, 160), 1);
                x += w + 1;
            }
        }
        r.fillRect(213, by, 310, by + 4, col::rgb(140, 96, 60));
        // CG ALGORITHM: DDA line - highlight on the front edge of each shelf board.
        raster::lineDDA(213, by, 310, by, col::rgb(186, 140, 96));
    }

    // ---- registration notice board ----------------------------------------
    r.fillRoundRect(372, 90, 584, 252, 6, col::rgb(110, 70, 40));
    r.fillRect(380, 98, 576, 244, col::rgb(22, 34, 66));
    r.text(478, 103, "SIU CHESS", col::GoldLight, 20, ALIGN_CENTER, FONT_BOLD);
    r.text(478, 128, "CHAMPIONSHIP 2026", col::White, 12, ALIGN_CENTER, FONT_BOLD);
    pieces::draw(r, chess::KNIGHT, true, 536, 240, 30);
    pieces::draw(r, chess::KNIGHT, false, 558, 240, 30);
    r.fillRect(388, 150, 568, 172, col::SiuGreen);
    r.fillPolygon(sceneart::quad(380, 150, 388, 150, 388, 172, 384, 161), col::rgb(0, 80, 52));
    r.fillPolygon(sceneart::quad(568, 150, 576, 150, 572, 161, 568, 172), col::rgb(0, 80, 52));
    r.text(478, 161, "REGISTRATION OPEN", col::White, 12, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    r.text(390, 180, "Date:  15 November 2026", col::Text, 12);
    r.text(390, 197, "Venue: C Lab, Level 4", col::Text, 12);
    r.text(390, 214, "Two players - one final!", col::GoldLight, 12);
    for (int i = 0; i < 4; ++i) {
        int px = i % 2 ? 570 : 386, py = i < 2 ? 104 : 238;
        r.fillCircle(px, py, 3, col::rgb(220, 50, 50));
    }

    // ---- wall clock face (hands are animated) ------------------------------
    // CG ALGORITHM: midpoint circle - filled clock face and its rims.
    raster::fillCircleMidpoint((int)CLOCK_C.x, (int)CLOCK_C.y, 31, col::rgb(70, 52, 40));
    raster::fillCircleMidpoint((int)CLOCK_C.x, (int)CLOCK_C.y, 26, col::rgb(252, 250, 242));
    raster::circleMidpoint((int)CLOCK_C.x, (int)CLOCK_C.y, 27, col::Gold);
    raster::circleMidpoint((int)CLOCK_C.x, (int)CLOCK_C.y, 28, col::GoldDark);
    for (int i = 0; i < 12; ++i) {
        // CG TRANSFORM: each hour tick is the same segment rotated about the
        // clock center by i * 30 degrees.
        Matrix3 m = Matrix3::rotationAbout(CLOCK_C.x, CLOCK_C.y, i * PI / 6);
        Vec2 a = m.apply(Vec2(CLOCK_C.x, CLOCK_C.y - 23)), b = m.apply(Vec2(CLOCK_C.x, CLOCK_C.y - (i % 3 == 0 ? 17.0f : 20.0f)));
        r.line((int)a.x, (int)a.y, (int)b.x, (int)b.y, col::rgb(40, 40, 50), i % 3 == 0 ? 2 : 1);
    }
    r.text((int)CLOCK_C.x, (int)CLOCK_C.y + 8, "SIU", col::SiuGreen, 10, ALIGN_CENTER, FONT_BOLD);

    // ---- window with a view of the campus ---------------------------------
    const int wx1 = 706, wy1 = 98, wx2 = 974, wy2 = 246;
    r.fillRect(696, 88, 984, 256, col::rgb(246, 246, 244));
    r.gradientRect(wx1, wy1, wx2, 205, col::rgb(96, 168, 236), col::rgb(196, 228, 250), 20);
    raster::fillCircleMidpoint(930, 124, 14, col::rgb(255, 236, 140));
    for (int i = 0; i < 12; ++i) {
        float a = i * PI / 6 + 0.2f;
        float x1 = 930 + std::cos(a) * 20, y1 = 124 + std::sin(a) * 20;
        float x2 = 930 + std::cos(a) * 64, y2 = 124 + std::sin(a) * 64;
        // CG ALGORITHM: Cohen-Sutherland clipping - sun rays are clipped to
        // the window pane so they never spill onto the wall.
        if (raster::clipLineCohenSutherland(x1, y1, x2, y2, (float)wx1, (float)wy1, (float)wx2, 204.0f))
            raster::lineBresenham((int)x1, (int)y1, (int)x2, (int)y2, col::rgb(255, 244, 190));
    }
    r.fillEllipse(760, 120, 26, 9, col::White);
    r.fillEllipse(784, 114, 20, 9, col::White);
    r.fillEllipse(860, 132, 22, 7, col::rgb(245, 248, 252));
    r.fillEllipse(840, 205, 160, 22, col::rgb(110, 170, 110));
    // SIU academic building
    r.fillRect(752, 140, 906, 212, col::rgb(232, 222, 200));
    r.fillRect(748, 134, 910, 142, col::SiuMaroon);
    r.fillRect(812, 120, 846, 140, col::rgb(232, 222, 200));
    r.fillRect(808, 116, 850, 122, col::SiuMaroon);
    r.fillRect(818, 124, 840, 136, col::SiuGreen);
    for (int row = 0; row < 3; ++row)
        for (int c = 0; c < 9; ++c)
            r.fillRect(758 + c * 16, 147 + row * 18, 768 + c * 16, 158 + row * 18, col::rgb(110, 160, 210));
    r.fillRect(818, 196, 840, 212, col::rgb(90, 60, 40));
    r.fillRect(wx1, 210, wx2, wy2, col::rgb(96, 172, 82));
    r.fillPolygon(sceneart::quad(818, 212, 840, 212, 880, wy2, 790, wy2), col::rgb(214, 200, 170));
    const int treeX[] = { 722, 740, 930, 955 };
    for (int i = 0; i < 4; ++i) {
        r.fillRect(treeX[i] - 2, 196, treeX[i] + 2, 214, col::rgb(100, 70, 40));
        r.fillCircle(treeX[i], 190 - (i % 2) * 6, 14 + (i % 2) * 3, col::rgb(46 + i * 8, 128, 60));
    }
    // glass reflection streaks, clipped to the pane
    for (int i = 0; i < 3; ++i) {
        float x1 = 690.0f + i * 22, y1 = 260, x2 = 790.0f + i * 22, y2 = 80;
        if (raster::clipLineCohenSutherland(x1, y1, x2, y2, (float)wx1, (float)wy1, (float)wx2, (float)wy2))
            r.line((int)x1, (int)y1, (int)x2, (int)y2, col::rgb(225, 240, 252), 2);
    }
    // CG ALGORITHM: DDA lines - window mullions (cross bars) of the frame.
    for (int t = -2; t <= 2; ++t) {
        raster::lineDDA(840 + t, wy1, 840 + t, wy2, col::rgb(246, 246, 244));
        raster::lineDDA(wx1, 170 + t, wx2, 170 + t, col::rgb(246, 246, 244));
    }
    r.rect(wx1, wy1, wx2, wy2, col::rgb(200, 200, 200), 1);
    perspectiveBox(r, VP, 690, 254, 990, 262, 0.05f, col::rgb(236, 236, 232), col::rgb(250, 250, 248), col::rgb(210, 210, 206));
    // curtains
    for (int s = 0; s < 2; ++s) {
        float x0 = s == 0 ? 684.0f : 996.0f, dir = s == 0 ? 1.0f : -1.0f;
        std::vector<Vec2> c(4);
        c[0] = Vec2(x0, 84); c[1] = Vec2(x0 + dir * 34, 84); c[2] = Vec2(x0 + dir * 22, 262); c[3] = Vec2(x0 - dir * 4, 266);
        r.fillPolygon(c, col::rgb(150, 36, 58), col::rgb(110, 24, 40), 1);
        for (int f = 1; f < 3; ++f)
            r.line((int)(x0 + dir * f * 10), 88, (int)(x0 + dir * f * 7), 260, col::rgb(120, 28, 46), 1);
    }
    r.fillRect(676, 80, 1004, 85, col::rgb(120, 100, 80));

    // ---- low cabinet with printer under the window ------------------------
    perspectiveBox(r, VP, 800, 266, 985, 330, 0.143f, col::rgb(122, 80, 50), col::rgb(170, 124, 84), col::rgb(96, 62, 38));
    r.line(892, 270, 892, 326, col::rgb(90, 58, 34), 1);
    r.fillRect(880, 290, 884, 304, col::GoldLight);
    r.fillRect(900, 290, 904, 304, col::GoldLight);
    perspectiveBox(r, VP, 830, 236, 912, 262, 0.06f, col::rgb(210, 212, 218), col::rgb(236, 238, 242), col::rgb(170, 172, 180));
    r.fillRect(842, 248, 900, 252, col::rgb(60, 62, 70));
    r.fillRect(846, 230, 896, 236, col::White);
    r.fillCircle(904, 243, 2, col::Success);
    // small plant on the cabinet
    r.fillPolygon(sceneart::quad(940, 246, 964, 246, 960, 264, 944, 264), col::rgb(190, 90, 50));
    for (int i = 0; i < 5; ++i) r.fillEllipse(944 + i * 4, 236 - (i % 2) * 6, 6, 11, col::rgb(50, 140 + i * 10, 70));

    // ---- corner plant (back right) -----------------------------------------
    for (int i = 0; i < 7; ++i) {
        float a = -PI / 2 + (i - 3) * 0.32f;
        Vec2 tip(1028 + std::cos(a) * 60, 318 + std::sin(a) * 70);
        r.limb(Vec2(1028, 318), tip, 13, col::rgb(40, 120 + i * 12, 60));
    }
    r.fillPolygon(sceneart::quad(1008, 316, 1048, 316, 1042, 356, 1014, 356), col::rgb(196, 98, 56), col::rgb(150, 70, 40));
    r.fillRect(1005, 312, 1051, 318, col::rgb(170, 84, 46));

    // ---- right wall: chess poster drawn in perspective ---------------------
    Vec2 TL(1060, 100), TR(1160, 82), BR(1160, 230), BL(1060, 222);
    r.fillPolygon(sceneart::quad(TL.x - 5, TL.y - 6, TR.x + 5, TR.y - 7, BR.x + 5, BR.y + 6, BL.x - 5, BL.y + 6), col::rgb(70, 48, 30));
    for (int i = 0; i < 6; ++i)
        for (int j = 0; j < 6; ++j) {
            // bilinear interpolation of the poster corners -> each checker cell
            float u0 = i / 6.0f, u1 = (i + 1) / 6.0f, v0 = j / 6.0f, v1 = (j + 1) / 6.0f;
            Vec2 c[4];
            float us[4] = { u0, u1, u1, u0 }, vs[4] = { v0, v0, v1, v1 };
            for (int q = 0; q < 4; ++q) {
                Vec2 top = TL + (TR - TL) * us[q], bot = BL + (BR - BL) * us[q];
                c[q] = top + (bot - top) * vs[q];
            }
            r.fillPolygon(sceneart::quad(c[0].x, c[0].y, c[1].x, c[1].y, c[2].x, c[2].y, c[3].x, c[3].y),
                          (i + j) % 2 ? col::rgb(120, 70, 40) : col::rgb(236, 212, 168));
        }
    pieces::draw(r, chess::KING, true, 1100, 190, 62);
    pieces::draw(r, chess::QUEEN, false, 1132, 188, 56);

    // ---- registration desk -------------------------------------------------
    perspectiveBox(r, VP, 445, 352, 805, 410, 0.136f, col::rgb(118, 74, 44), col::rgb(190, 146, 100), col::rgb(96, 60, 36));
    r.fillRect(455, 358, 795, 404, col::rgb(134, 88, 54));
    r.rect(455, 358, 795, 404, col::rgb(166, 118, 76), 1);
    r.fillRect(445, 350, 805, 354, col::rgb(150, 104, 66));
    // CG ALGORITHM: midpoint circle boundary + 4-connected boundary fill -
    // the SIU emblem on the desk front is filled pixel by pixel up to its
    // gold ring.
    raster::circleMidpoint(490, 381, 19, col::Gold);
    raster::circleMidpoint(490, 381, 20, col::Gold);
    raster::boundaryFill4(490, 381, col::SiuGreen, col::Gold);
    raster::circleMidpoint(490, 381, 14, col::GoldLight);
    r.text(490, 381, "SIU", col::White, 12, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    r.text(652, 362, "INFORMATION & REGISTRATION", col::rgb(255, 236, 190), 15, ALIGN_CENTER, FONT_BOLD);
    r.text(652, 383, "Sylhet International University", col::rgb(230, 206, 160), 13, ALIGN_CENTER);
    // things on the desk top
    for (int i = 0; i < 6; ++i)
        r.fillRect(468 + (i % 2) * 2, 337 - i * 3, 514 + (i % 2) * 2, 340 - i * 3, i % 2 ? col::rgb(250, 250, 244) : col::rgb(232, 230, 220));
    r.rect(468, 322, 516, 340, col::rgb(180, 176, 166), 1);
    r.fillRect(522, 337, 556, 343, col::rgb(40, 110, 200));
    r.fillRect(525, 333, 553, 337, col::rgb(230, 190, 60));
    r.fillRect(564, 322, 574, 340, col::rgb(60, 60, 70));
    r.line(566, 322, 563, 312, col::rgb(30, 80, 200), 2);
    r.line(571, 322, 574, 314, col::rgb(200, 40, 40), 2);
    r.fillPolygon(sceneart::quad(684, 338, 758, 338, 764, 347, 678, 347), col::rgb(52, 54, 62), col::rgb(30, 30, 36));
    for (int k = 0; k < 3; ++k) r.line(686 - k * 2, 340 + k * 2, 756 + k * 2, 340 + k * 2, col::rgb(110, 112, 120), 1);
    r.fillEllipse(778, 343, 6, 4, col::rgb(60, 62, 70));
    r.fillRect(450, 410, 800, 414, col::rgb(80, 60, 44));      // desk shadow on the floor

    deskFront_.capture(440, 331, 810, 414);
    bg_.capture(0, 0, Renderer::W - 1, Renderer::H - 1);
}

// ---------------------------------------------------------------------------
//  Animated parts
// ---------------------------------------------------------------------------
void OfficeScene::drawClock(Renderer& r) {
    float secs = clockBase_ + game_.time();
    float sec = std::fmod(secs, 60.0f), mins = std::fmod(secs / 60.0f, 60.0f), hrs = std::fmod(secs / 3600.0f, 12.0f);
    // CG TRANSFORM: rotation about the clock center - hour, minute and second
    // hands are rotated by angles computed from the real local time.
    struct Hand { float len, w; int color; float angle; };
    Hand hands[3] = { { 14, 3.0f, col::rgb(30, 30, 40), hrs / 12.0f * 2 * PI },
                      { 21, 2.2f, col::rgb(30, 30, 40), mins / 60.0f * 2 * PI },
                      { 23, 0.8f, col::Danger, sec / 60.0f * 2 * PI } };
    for (int i = 0; i < 3; ++i) {
        std::vector<Vec2> h = quad(CLOCK_C.x - hands[i].w, CLOCK_C.y + 4, CLOCK_C.x + hands[i].w, CLOCK_C.y + 4,
                                   CLOCK_C.x + hands[i].w * 0.5f, CLOCK_C.y - hands[i].len, CLOCK_C.x - hands[i].w * 0.5f, CLOCK_C.y - hands[i].len);
        Matrix3::rotationAbout(CLOCK_C.x, CLOCK_C.y, hands[i].angle).applyTo(h);
        if (i == 2) r.line((int)((h[0].x + h[1].x) / 2), (int)((h[0].y + h[1].y) / 2), (int)((h[2].x + h[3].x) / 2), (int)((h[2].y + h[3].y) / 2), hands[i].color, 1);
        else r.fillPolygon(h, hands[i].color);
    }
    r.fillCircle((int)CLOCK_C.x, (int)CLOCK_C.y, 3, col::Danger);
}

void OfficeScene::drawFan(Renderer& r) {
    const float hx = 600, hy = 46;
    r.fillEllipse((int)hx, 16, 11, 4, col::rgb(200, 200, 205));
    r.line((int)hx, 16, (int)hx, (int)hy, col::rgb(150, 150, 158), 3);
    float angle = game_.time() * 7.5f;
    for (int k = 0; k < 3; ++k) {
        std::vector<Vec2> blade(6);
        blade[0] = Vec2(8, -4); blade[1] = Vec2(64, -9); blade[2] = Vec2(76, -4);
        blade[3] = Vec2(76, 4); blade[4] = Vec2(64, 9); blade[5] = Vec2(8, 4);
        // CG TRANSFORM: composite matrix T(hub) * S(1, 0.22) * R(angle) - each
        // blade is rotated in the fan's plane, then squashed vertically
        // (the fan is seen from below at an angle) and moved to the hub.
        Matrix3 m = Matrix3::translation(hx, hy) * Matrix3::scaling(1.0f, 0.22f) * Matrix3::rotation(angle + k * 2 * PI / 3);
        m.applyTo(blade);
        r.fillPolygon(blade, col::rgb(120, 82, 52), col::rgb(80, 52, 32));
    }
    r.fillEllipse((int)hx, (int)hy, 11, 6, col::rgb(210, 210, 216));
    r.ellipse((int)hx, (int)hy, 11, 6, col::rgb(130, 130, 140));
}

void OfficeScene::drawMonitor(Renderer& r) {
    float t = game_.time();
    r.fillEllipse(720, 336, 20, 4, col::rgb(40, 42, 50));
    r.fillRect(715, 318, 725, 336, col::rgb(56, 58, 66));
    r.fillRoundRect(672, 266, 768, 322, 4, col::rgb(36, 38, 46));
    int sx1 = 677, sy1 = 271, sx2 = 763, sy2 = 316;
    r.fillRect(sx1, sy1, sx2, sy2, col::rgb(18, 30, 62));
    r.fillRect(sx1, sy1, sx2, sy1 + 7, col::Accent);
    r.fillCircle(sx2 - 4, sy1 + 3, 2, col::Danger);
    bool done = game_.data().registered;
    for (int i = 0; i < 4; ++i) {
        int y = sy1 + 12 + i * 8;
        int full = 40 - (i * 7) % 15;
        float prog = std::fmod(t * 0.7f + i * 0.35f, 2.2f);
        int w = done ? full : (int)(full * clampf(prog, 0, 1));
        r.fillRect(sx1 + 5, y, sx1 + 5 + w, y + 3, i == 0 ? col::GoldLight : col::rgb(150, 170, 210));
    }
    if (std::fmod(t, 1.0f) < 0.5f) r.fillRect(sx1 + 5, sy2 - 8, sx1 + 10, sy2 - 4, col::White);
    if (done) {
        r.fillCircle(sx2 - 16, sy2 - 14, 9, col::Success);
        r.line(sx2 - 21, sy2 - 14, sx2 - 17, sy2 - 10, col::White, 2);
        r.line(sx2 - 17, sy2 - 10, sx2 - 11, sy2 - 18, col::White, 2);
    } else {
        // CG TRANSFORM: the knight logo on the screen rocks (rotation about its base).
        pieces::draw(r, chess::KNIGHT, true, (float)sx2 - 16, (float)sy2 - 4, 26, std::sin(t * 2.5f) * 0.35f);
    }
}

void OfficeScene::drawDoorLeaf(Renderer& r) {
    std::vector<Vec2> leaf = quad(40, 360, 150, 327, 150, 158, 40, 150);
    // CG TRANSFORM: scaling about the hinge line (x = 150) - shrinking the
    // leaf horizontally makes it look like it swings open around its hinge.
    float sx = 1.0f - 0.82f * easeInOut(doorOpen_);
    Matrix3::scalingAbout(150, 0, sx, 1.0f).applyTo(leaf);
    r.fillPolygon(leaf, col::rgb(150, 98, 58), col::rgb(90, 58, 34), 2);
    if (sx > 0.35f) {
        std::vector<Vec2> pane = quad(60, 300, 130, 280, 130, 186, 60, 180);
        Matrix3::scalingAbout(150, 0, sx, 1.0f).applyTo(pane);
        r.fillPolygon(pane, col::rgb(170, 116, 72), col::rgb(110, 72, 42), 1);
        Vec2 knob = Matrix3::scalingAbout(150, 0, sx, 1.0f).apply(Vec2(52, 262));
        r.fillCircle((int)knob.x, (int)knob.y, 4, col::GoldLight);
    }
}

void OfficeScene::drawBench(Renderer& r) {
    int legC = col::rgb(70, 74, 84), seat = col::rgb(40, 110, 180);
    r.fillRect(912, 470, 918, 503, legC);
    r.fillRect(1092, 470, 1098, 503, legC);
    r.fillRect(1004, 470, 1008, 500, legC);
    r.fillPolygon(quad(916, 456, 1094, 456, 1106, 468, 904, 468), col::shade(seat, 1.25f), col::shade(seat, 0.7f));
    r.fillRect(904, 468, 1106, 476, col::shade(seat, 0.75f));
    for (int i = 0; i < 3; ++i) {
        int x = 914 + i * 64;
        r.fillRoundRect(x, 418, x + 56, 454, 8, seat);
        r.roundRect(x, 418, x + 56, 454, 8, col::shade(seat, 0.6f), 1);
        r.line(x + 6, 424, x + 50, 424, col::shade(seat, 1.4f), 1);
        r.fillRect(x + 25, 454, x + 31, 458, legC);
    }
    r.fillRect(904, 446, 910, 470, legC);
    r.fillRect(1100, 446, 1106, 470, legC);
}

void OfficeScene::drawPlant(Renderer& r) {
    float t = game_.time();
    const float bx = 1141, by = 600;
    for (int i = 0; i < 8; ++i) {
        std::vector<Vec2> leaf(4);
        leaf[0] = Vec2(0, 0); leaf[1] = Vec2(-9, -30); leaf[2] = Vec2(0, -62); leaf[3] = Vec2(9, -30);
        // CG TRANSFORM: rotation about the pot center - leaves fan out and sway.
        float a = (i - 3.5f) * 0.36f + std::sin(t * 1.3f + i) * 0.04f;
        Matrix3 m = Matrix3::translation(bx, by) * Matrix3::rotation(a);
        m.applyTo(leaf);
        r.fillPolygon(leaf, col::rgb(40 + i * 6, 120 + (i % 3) * 20, 56), col::rgb(30, 90, 40));
    }
    r.fillPolygon(quad(1118, 598, 1164, 598, 1157, 638, 1125, 638), col::rgb(200, 102, 58), col::rgb(150, 70, 40));
    r.fillRect(1115, 594, 1167, 601, col::rgb(176, 86, 48));
}

// ---------------------------------------------------------------------------
void OfficeScene::renderWorld(Renderer& r) {
    if (!bg_.valid()) buildBackground(r);
    else bg_.draw(0, 0);

    drawDoorLeaf(r);
    drawClock(r);
    drawFan(r);
    // teacher on her chair behind the desk, then the desk front over her legs
    r.fillRoundRect(590, 262, 636, 318, 8, col::rgb(44, 48, 62));
    r.line(596, 268, 630, 268, col::rgb(80, 86, 104), 1);
    teacher_.render(r, game_.time());
    deskFront_.draw(440, 331);
    drawMonitor(r);

    // y-sorted characters and free-standing furniture (painter's algorithm)
    struct Item { float y; int id; };
    std::vector<Item> items;
    Item it;
    for (int i = 0; i < 2; ++i) { it.y = p_[i].pos.y; it.id = i; items.push_back(it); }
    if (rafi_.visible) { it.y = rafi_.pos.y; it.id = 2; items.push_back(it); }
    it.y = 503; it.id = 3; items.push_back(it);
    it.y = 638; it.id = 4; items.push_back(it);
    for (size_t a = 1; a < items.size(); ++a)
        for (size_t b = a; b > 0 && items[b].y < items[b - 1].y; --b) std::swap(items[b], items[b - 1]);
    for (size_t i = 0; i < items.size(); ++i) {
        switch (items[i].id) {
            case 0: case 1: p_[items[i].id].render(r, game_.time()); break;
            case 2: rafi_.render(r, game_.time()); break;
            case 3: drawBench(r); break;
            case 4: drawPlant(r); break;
        }
    }
}

void OfficeScene::renderBackdrop(Renderer& r) {
    for (int i = 0; i < 2; ++i) {
        p_[i].name = playerName(i);
        p_[i].scale = officeScale(p_[i].pos.y);
    }
    renderWorld(r);
}

void OfficeScene::renderUI(Renderer& r) {
    float t = game_.time();
    if (game_.showCollision) cm_.debugDraw(r);
    if (dlg_.active()) { dlg_.render(r, t); return; }
    switch (phase_) {
        case ARRIVAL: {
            ui::objective(r, "OBJECTIVE", "Go to the registration desk together and talk to Ms. Tahmina Akter.");
            bool n0 = nearDesk(p_[0]), n1 = nearDesk(p_[1]);
            if (n0 && n1) {
                Vec2 th = teacher_.headTop();
                ui::interactPrompt(r, (int)th.x + 70, (int)th.y - 30, "E / Enter", "Talk to Ms. Tahmina", t);
                ui::hintBar(r, "Either player can press their interact key to talk.");
            } else if (n0 || n1) {
                const Player& waiting = n0 ? p_[1] : p_[0];
                Vec2 h = waiting.headTop();
                speechBubble(r, (int)h.x, (int)h.y - 26, "Coming!", waiting.labelColor, t);
                ui::hintBar(r, "Both participants must come to the registration desk to register together.");
            } else {
                pointerArrow(r, (int)TEACHER_POS.x, (int)teacher_.headTop().y - 32, t);
                ui::hintBar(r, "Player 1: W A S D  (E to interact)     Player 2: Arrow keys  (Enter to interact)");
            }
            break;
        }
        case VOLUNTEER_ENTER:
            ui::objective(r, "REGISTERED", "Your registration is complete. The volunteer is on his way.");
            break;
        case FOLLOW_OUT:
        case LEAVING: {
            ui::objective(r, "OBJECTIVE", "Follow Rafi, the student volunteer, out of the office.");
            if (rafi_.arrived()) {
                Vec2 h = rafi_.headTop();
                speechBubble(r, (int)h.x + 40, (int)h.y - 24, "This way, please!", rafi_.labelColor, t);
                bool n0 = distToDoor(p_[0]) < 190, n1 = distToDoor(p_[1]) < 190;
                if (n0 != n1) ui::hintBar(r, "Both players must follow Rafi to the door.");
                else ui::hintBar(r, "Walk to the door to follow Rafi.");
            } else {
                ui::hintBar(r, "Walk to the door to follow Rafi.");
            }
            break;
        }
        default:
            break;
    }
}

void OfficeScene::render(Renderer& r) {
    renderWorld(r);
    renderUI(r);
}

// ---------------------------------------------------------------------------
void OfficeScene::debugSetup(const std::string& tag) {
    TournamentData& d = game_.data();
    if (tag == "desk") {
        d.registered = false;
        placeAtDesk();
        doorOpen_ = doorTarget_ = 0;
        setPhase(ARRIVAL);
    } else if (tag == "one") {
        d.registered = false;
        placeAtDesk();
        p_[1].pos = Vec2(330, 560);
        p_[1].facing = FACE_RIGHT;
        doorOpen_ = doorTarget_ = 0;
        setPhase(ARRIVAL);
    } else if (tag == "dialogue") {
        d.registered = false;
        placeAtDesk();
        doorOpen_ = doorTarget_ = 0;
        startWelcome();
    } else if (tag == "volunteer") {
        d.registered = true;
        d.volunteerMet = false;
        placeAtDesk();
        dlg_ = DialogueManager();
        rafi_.visible = true;
        rafi_.pos = Vec2(460, 474);
        rafi_.stop();
        rafi_.facing = FACE_RIGHT;
        p_[0].facing = FACE_LEFT;
        p_[1].facing = FACE_LEFT;
        doorOpen_ = doorTarget_ = 0;
        startVolunteerTalk();
    } else if (tag == "leave") {
        d.registered = true;
        dlg_ = DialogueManager();
        rafi_.visible = true;
        rafi_.pos = Vec2(260, 440);
        std::vector<Vec2> path;
        path.push_back(Vec2(210, 425));
        path.push_back(Vec2(DOOR_PT.x + 8, DOOR_PT.y + 6));
        rafi_.setPath(path);
        p_[0].pos = Vec2(420, 470);
        p_[1].pos = Vec2(520, 540);
        p_[0].facing = p_[1].facing = FACE_LEFT;
        setPhase(FOLLOW_OUT);
    }
}
