// ============================================================================
//  CorridorScene.cpp - volunteer guidance through the Level 4 corridor.
// ============================================================================
#include "scenes/CorridorScene.h"
#include "scenes/OfficeScene.h"      // sceneart helpers
#include "core/Game.h"
#include "gfx/Color.h"
#include "gfx/Raster.h"
#include "gfx/PieceRenderer.h"
#include "ui/Widgets.h"
#include <cmath>
#include <cstdio>
#include <algorithm>

using namespace sceneart;

namespace {
const Vec2 VP(560, 200);                 // vanishing point
const float BACK_Y = 330;                // floor line of the back wall
const Vec2 CLAB_PT(1072, 398);           // where Rafi stops in front of the C Lab door
const Vec2 ARRIVE_PT(1040, 430);         // players must gather around here
const float WAIT_DISTANCE = 230.0f;      // Rafi waits when a player is farther than this
const float RESUME_DISTANCE = 160.0f;    // ...and walks on when both are closer than this
const float PI = 3.14159265f;
const int RAFI_COLOR = col::rgb(230, 120, 20);

float corridorScale(float y) { return Character::depthScale(y, 340, 660, 0.78f, 1.06f); }

// Right wall: floor line and ceiling line as functions of x.
float rwFloor(float x) { return BACK_Y + (x - 1000) * (BACK_Y - VP.y) / (1000 - VP.x); }
float rwCeil(float x) { return 70 - (x - 1000) * (VP.y - 70) / (1000 - VP.x); }

void doorWithPlate(Renderer& r, int x1, int x2, int top, const char* label, int doorColor) {
    r.fillRect(x1 - 6, top - 6, x2 + 6, 330, col::rgb(90, 70, 50));
    r.fillRect(x1, top, x2, 328, doorColor);
    r.rect(x1, top, x2, 328, col::shade(doorColor, 0.6f), 1);
    int mid = (x1 + x2) / 2;
    if (x2 - x1 > 100) {
        r.line(mid, top, mid, 328, col::shade(doorColor, 0.55f), 2);
        r.fillRect(mid - 14, 238, mid - 9, 262, col::rgb(200, 200, 205));
        r.fillRect(mid + 9, 238, mid + 14, 262, col::rgb(200, 200, 205));
        r.fillRect(x1 + 14, top + 18, mid - 16, top + 70, col::rgb(170, 200, 220));
        r.fillRect(mid + 16, top + 18, x2 - 14, top + 70, col::rgb(170, 200, 220));
    } else {
        r.fillRect(x1 + 16, top + 18, x2 - 16, top + 66, col::rgb(170, 200, 220));
        r.line(x1 + 20, top + 60, x2 - 30, top + 24, col::rgb(220, 236, 246), 1);
        r.fillCircle(x2 - 12, 252, 4, col::rgb(210, 210, 215));
    }
    int pw = r.textWidth(label, 14, FONT_BOLD) + 20;
    r.fillRoundRect(mid - pw / 2, top - 30, mid + pw / 2, top - 10, 4, col::rgb(30, 50, 90));
    r.roundRect(mid - pw / 2, top - 30, mid + pw / 2, top - 10, 4, col::Gold, 1);
    r.text(mid, top - 20, label, col::White, 14, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
}
}

CorridorScene::CorridorScene(Game& g) : Scene(g), phase_(INTRO), phaseTime_(0), labDoor_(0), chatTimer_(0) {
    setupParticipantLooks(p_[0], p_[1]);
    rafi_.look = volunteerLook();
    rafi_.name = "Rafi";
    rafi_.labelColor = RAFI_COLOR;
    rafi_.speed = 125.0f;
    for (int i = 0; i < 4; ++i) {
        students_[i].look = randomStudentLook(3 + i * 5);
        students_[i].showLabel = false;
        students_[i].speed = 70.0f + i * 10;
    }
    buildCollision();
}

void CorridorScene::buildCollision() {
    cm_.clear();
    cm_.setBounds(RectF(0, 342, 1188, 662));
    cm_.addObstacle(RectF(490, 0, 660, 364), "bench");
    cm_.addObstacle(RectF(928, 0, 996, 362), "water filter");
    cm_.addObstacle(RectF(1000, 0, 1060, 350), "wall");
    cm_.addObstacle(RectF(1060, 0, 1120, 368), "wall");
    cm_.addObstacle(RectF(1120, 0, 1200, 390), "wall");
}

std::string CorridorScene::playerName(int i) const {
    const TournamentData& d = game_.data();
    if (d.registered && !d.names[i].empty()) return d.names[i];
    return i == 0 ? "Player 1" : "Player 2";
}

std::vector<Vec2> CorridorScene::guidePath() const {
    std::vector<Vec2> w;
    w.push_back(Vec2(330, 505));
    w.push_back(Vec2(560, 448));
    w.push_back(Vec2(800, 462));
    w.push_back(Vec2(975, 432));
    w.push_back(CLAB_PT);
    return w;
}

void CorridorScene::onEnter() {
    p_[0].pos = Vec2(70, 505);
    p_[1].pos = Vec2(64, 598);
    for (int i = 0; i < 2; ++i) { p_[i].facing = FACE_RIGHT; p_[i].frozen = true; p_[i].moving = false; }
    rafi_.pos = Vec2(235, 545);
    rafi_.stop();
    rafi_.waiting = false;
    rafi_.facing = FACE_LEFT;
    labDoor_ = 0;
    chatTimer_ = 0;

    std::vector<Vec2> a;
    a.push_back(Vec2(260, 640)); a.push_back(Vec2(940, 640));
    students_[0].pos = Vec2(620, 640);
    students_[0].setPath(a, true);
    std::vector<Vec2> b;
    b.push_back(Vec2(440, 376)); b.push_back(Vec2(130, 376));
    students_[1].pos = Vec2(250, 376);
    students_[1].setPath(b, true);
    students_[2].pos = Vec2(700, 378); students_[2].facing = FACE_RIGHT; students_[2].stop();
    students_[3].pos = Vec2(752, 382); students_[3].facing = FACE_LEFT; students_[3].stop();

    dlg_ = DialogueManager();
    std::vector<DialogueLine> L;
    L.push_back(DialogueLine("Rafi (Student Volunteer)", "Welcome to Level 4 of the academic building! The C Lab is at the far end of this corridor.",
                             RAFI_COLOR, &rafi_));
    L.push_back(DialogueLine("Rafi (Student Volunteer)", "Stay close to me - if you fall behind, I'll wait for you.", RAFI_COLOR, &rafi_));
    dlg_.start(L, 1);
    phase_ = INTRO;
    phaseTime_ = 0;
}

void CorridorScene::startArrival() {
    std::vector<DialogueLine> L;
    L.push_back(DialogueLine("Rafi (Student Volunteer)", "Here we are - the C Lab! The judge is waiting inside.", RAFI_COLOR, &rafi_));
    L.push_back(DialogueLine("Rafi (Student Volunteer)", "Good luck to both of you, " + playerName(0) + " and " + playerName(1) + "!",
                             RAFI_COLOR, &rafi_));
    dlg_.start(L, 2);
    rafi_.facing = FACE_LEFT;
    game_.audio().play(SFX_DOOR);
    phase_ = ARRIVE_TALK;
    phaseTime_ = 0;
}

void CorridorScene::update(float dt) {
    InputManager& in = game_.input();
    phaseTime_ += dt;
    bool control = !dlg_.active() && phase_ == LEAD;
    std::vector<Character*> all;
    all.push_back(&p_[0]); all.push_back(&p_[1]); all.push_back(&rafi_);
    for (int i = 0; i < 4; ++i) all.push_back(&students_[i]);

    for (int i = 0; i < 2; ++i) {
        p_[i].name = playerName(i);
        p_[i].frozen = !control;
        p_[i].scale = corridorScale(p_[i].pos.y);
        p_[i].handleInput(in, cm_, all, dt);
    }
    // ambient students
    for (int i = 0; i < 4; ++i) {
        students_[i].scale = corridorScale(students_[i].pos.y);
        students_[i].updatePath(dt);
    }
    chatTimer_ += dt;
    students_[2].talking = std::fmod(chatTimer_, 4.0f) < 2.0f;
    students_[3].talking = !students_[2].talking;
    students_[2].pose = std::fmod(chatTimer_, 8.0f) < 1.5f ? POSE_WAVE : POSE_STAND;

    rafi_.scale = corridorScale(rafi_.pos.y);
    dlg_.update(dt, in, &game_.audio());

    switch (phase_) {
        case INTRO:
            if (!dlg_.active()) {
                rafi_.setPath(guidePath());
                phase_ = LEAD;
                phaseTime_ = 0;
            }
            break;
        case LEAD: {
            float d0 = (p_[0].pos - rafi_.pos).length(), d1 = (p_[1].pos - rafi_.pos).length();
            float farD = std::max(d0, d1);
            if (!rafi_.arrived()) {
                if (!rafi_.waiting && farD > WAIT_DISTANCE) rafi_.waiting = true;
                else if (rafi_.waiting && farD < RESUME_DISTANCE) rafi_.waiting = false;
            } else {
                rafi_.waiting = false;
            }
            if (rafi_.waiting) rafi_.faceTowards(d0 > d1 ? p_[0].pos : p_[1].pos);
            if (rafi_.arrived()) {
                rafi_.faceTowards((p_[0].pos + p_[1].pos) * 0.5f);
                bool near0 = (p_[0].pos - ARRIVE_PT).length() < 190, near1 = (p_[1].pos - ARRIVE_PT).length() < 190;
                if (near0 && near1) startArrival();
            }
            break;
        }
        case ARRIVE_TALK:
            if (!dlg_.active()) {
                game_.data().volunteerMet = true;
                if (game_.states().changeState(CHESS_ROOM)) { phase_ = DONE; phaseTime_ = 0; }
            }
            break;
        case DONE:
            break;
    }
    rafi_.updatePath(dt);
    if (phase_ == LEAD && rafi_.waiting) rafi_.moving = false;

    float target = (phase_ == ARRIVE_TALK || phase_ == DONE) ? 1.0f : 0.0f;
    if (labDoor_ < target) labDoor_ = std::min(target, labDoor_ + dt * 1.6f);
    else if (labDoor_ > target) labDoor_ = std::max(target, labDoor_ - dt * 1.6f);
}

// ---------------------------------------------------------------------------
void CorridorScene::buildBackground(Renderer& r) {
    r.clear(col::rgb(40, 44, 54));
    // ---- ceiling ----------------------------------------------------------
    std::vector<Vec2> ceil(5);
    ceil[0] = Vec2(0, 0); ceil[1] = Vec2(1200, 0); ceil[2] = Vec2(1200, rwCeil(1200)); ceil[3] = Vec2(1000, 70); ceil[4] = Vec2(0, 70);
    r.fillPolygon(ceil, col::rgb(222, 226, 230));
    // ceiling tile grid (lines toward the vanishing point)
    for (int xb = -400; xb <= 1000; xb += 100) {
        float x1 = (float)xb, y1 = 70, x2 = VP.x + (xb - VP.x) * (200.0f / 130.0f), y2 = 0;
        // CG ALGORITHM: Cohen-Sutherland clipping of the ceiling grid lines to
        // the ceiling viewport, scan-converted with DDA.
        if (raster::clipLineCohenSutherland(x1, y1, x2, y2, 0, 0, 1000, 70))
            raster::lineDDA((int)x1, (int)y1, (int)x2, (int)y2, col::rgb(200, 204, 210));
    }
    for (int k = 0; k < 3; ++k) r.line(0, 70 - 22 * k - 8, 1000, 70 - 22 * k - 8, col::rgb(204, 208, 214), 1);
    // light tubes in the ceiling plane
    const float lightXb[] = { 120, 420, 720 };
    for (int k = 0; k < 3; ++k) {
        float yN = 30, yF = 52;
        float fN = (VP.y - yN) / (VP.y - 70), fF = (VP.y - yF) / (VP.y - 70);
        float a = lightXb[k], b = a + 130;
        std::vector<Vec2> tube = quad(VP.x + (a - VP.x) * fF, yF, VP.x + (b - VP.x) * fF, yF,
                                      VP.x + (b - VP.x) * fN, yN, VP.x + (a - VP.x) * fN, yN);
        r.fillPolygon(tube, col::rgb(255, 255, 240), col::rgb(160, 164, 170), 2);
    }
    r.line(0, 70, 1000, 70, col::rgb(170, 175, 185), 2);

    // ---- back wall ----------------------------------------------------------
    r.gradientRect(0, 70, 1000, 250, col::rgb(232, 236, 240), col::rgb(214, 220, 228), 20);
    r.fillRect(0, 248, 1000, 253, col::Gold);
    r.gradientRect(0, 253, 1000, 322, col::rgb(56, 126, 104), col::rgb(40, 100, 82), 6);
    // CG ALGORITHM: Bresenham lines - glazed wall-tile joints on the dado band.
    for (int y = 270; y < 322; y += 17) raster::lineBresenham(0, y, 999, y, col::rgb(36, 92, 76));
    for (int x = 0; x < 1000; x += 34) raster::lineBresenham(x + ((x / 34) % 2) * 17, 253, x + ((x / 34) % 2) * 17, 321, col::rgb(36, 92, 76));
    r.fillRect(0, 322, 1000, 330, col::rgb(50, 54, 62));

    // ---- right wall -----------------------------------------------------------
    std::vector<Vec2> rw = quad(1000, 70, 1200, rwCeil(1200), 1200, rwFloor(1200), 1000, BACK_Y);
    r.fillPolygon(rw, col::rgb(208, 214, 222));
    float dadoTop0 = 253, dadoTop1 = VP.y + (253 - VP.y) * (1200 - VP.x) / (1000 - VP.x);
    r.fillPolygon(quad(1000, dadoTop0, 1200, dadoTop1, 1200, rwFloor(1200), 1000, BACK_Y), col::rgb(44, 108, 88));
    r.line(1000, (int)dadoTop0, 1200, (int)dadoTop1, col::Gold, 3);
    r.line(1000, 70, 1000, 330, col::rgb(170, 176, 186), 2);

    // ---- floor ----------------------------------------------------------------
    std::vector<float> rows;
    for (int k = 0; k < 7; ++k) rows.push_back(VP.y + 130.0f * std::pow(1.25f, (float)k));
    perspectiveFloor(r, VP, BACK_Y, 0, 1000, 25, rows, col::rgb(196, 200, 206), col::rgb(172, 178, 188),
                     col::rgb(140, 146, 156), 0, BACK_Y, Renderer::W - 1, Renderer::H - 1);
    r.line(1000, 330, 1200, (int)rwFloor(1200), col::rgb(50, 54, 62), 3);
    // light reflections on the polished floor
    for (int k = 0; k < 3; ++k) {
        int cx = (int)(VP.x + (lightXb[k] + 65 - VP.x) * 2.4f);
        r.fillEllipse(cx, 512, 60, 6, col::rgb(212, 216, 222));
    }

    // ---- stairwell ----------------------------------------------------------------
    r.fillRect(12, 140, 146, 330, col::rgb(70, 76, 90));
    for (int i = 0; i < 9; ++i) {
        int y = 322 - i * 19;
        r.fillRect(16 + i * 6, y - 19, 142, y, i % 2 ? col::rgb(150, 154, 164) : col::rgb(130, 134, 146));
        r.line(16 + i * 6, y - 19, 142, y - 19, col::rgb(200, 204, 210), 1);
    }
    r.line(20, 300, 120, 150, col::rgb(200, 170, 80), 3);
    r.rect(12, 140, 146, 330, col::rgb(90, 70, 50), 3);
    r.fillRoundRect(28, 104, 130, 130, 5, col::SiuGreen);
    r.text(79, 117, "STAIRS  -  LEVEL 4", col::White, 12, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);

    // ---- doors -------------------------------------------------------------------
    doorWithPlate(r, 168, 246, 176, "Room 401", col::rgb(150, 98, 58));
    doorWithPlate(r, 672, 750, 176, "Room 402", col::rgb(150, 98, 58));
    doorWithPlate(r, 802, 922, 170, "Seminar Room", col::rgb(120, 78, 50));

    // ---- classroom window (students visible through the glass) --------------
    const int wx1 = 266, wy1 = 140, wx2 = 470, wy2 = 262;
    r.fillRect(wx1 - 6, wy1 - 6, wx2 + 6, wy2 + 6, col::rgb(200, 204, 210));
    r.setViewport(wx1, wy1, wx2, wy2);
    r.fillRect(wx1, wy1, wx2, wy2, col::rgb(244, 232, 196));
    r.fillRect(wx1, 226, wx2, wy2, col::rgb(170, 150, 120));
    r.fillRect(276, 150, 366, 202, col::White);
    r.rect(276, 150, 366, 202, col::rgb(140, 140, 150), 2);
    r.text(321, 156, "C Programming", col::rgb(30, 60, 160), 11, ALIGN_CENTER, FONT_BOLD);
    r.text(282, 172, "int main() {", col::rgb(40, 40, 40), 10, ALIGN_LEFT, FONT_MONO);
    r.text(290, 184, "printf(\"SIU\");", col::rgb(180, 40, 40), 10, ALIGN_LEFT, FONT_MONO);
    {
        Character teacher;
        teacher.look = maleJudgeLook();
        teacher.look.blazerColor = col::rgb(60, 70, 110);
        teacher.showLabel = false;
        teacher.pos = Vec2(386, 236);
        teacher.scale = 0.5f;
        teacher.facing = FACE_LEFT;
        teacher.pose = POSE_POINT;
        teacher.render(r, 0.5f);
        for (int row = 0; row < 2; ++row)
            for (int c = 0; c < 3; ++c) {
                Character s;
                s.look = randomStudentLook(row * 3 + c + 1);
                s.showLabel = false;
                s.scale = 0.42f + row * 0.05f;
                s.pos = Vec2(412.0f + c * 34 - row * 10, 248.0f + row * 16);
                s.facing = FACE_LEFT;
                s.setSitAmount(1.0f);
                s.render(r, 0.3f * c);
                r.fillRect((int)s.pos.x - 24, (int)s.pos.y - 22, (int)s.pos.x - 10, (int)s.pos.y - 18, col::rgb(130, 90, 56));
            }
    }
    r.resetViewport();
    // glass glare, clipped to the window
    for (int i = 0; i < 4; ++i) {
        float x1 = 230.0f + i * 40, y1 = 290, x2 = 330.0f + i * 40, y2 = 110;
        // CG ALGORITHM: Cohen-Sutherland clipping keeps the glare streaks inside the glass.
        if (raster::clipLineCohenSutherland(x1, y1, x2, y2, (float)wx1, (float)wy1, (float)wx2, (float)wy2))
            raster::lineDDA((int)x1, (int)y1, (int)x2, (int)y2, col::rgb(250, 252, 255));
    }
    for (int t = -1; t <= 1; ++t) raster::lineBresenham(368 + t, wy1, 368 + t, wy2, col::rgb(200, 204, 210));
    r.rect(wx1, wy1, wx2, wy2, col::rgb(150, 156, 166), 1);
    perspectiveBox(r, VP, 258, 268, 478, 274, 0.04f, col::rgb(190, 194, 200), col::rgb(226, 230, 236), col::rgb(160, 164, 172));

    // ---- notice board + bench --------------------------------------------------
    r.fillRoundRect(488, 132, 654, 246, 5, col::rgb(110, 72, 42));
    r.fillRect(495, 139, 647, 239, col::rgb(196, 150, 96));
    // posters
    r.fillRect(502, 146, 572, 232, col::rgb(22, 34, 66));
    r.text(537, 150, "CHESS", col::GoldLight, 14, ALIGN_CENTER, FONT_BOLD);
    r.text(537, 166, "FINAL", col::White, 12, ALIGN_CENTER, FONT_BOLD);
    pieces::draw(r, chess::KING, true, 537, 214, 40);
    r.text(537, 218, "C LAB", col::GoldLight, 11, ALIGN_CENTER, FONT_BOLD);
    r.fillRect(580, 146, 640, 186, col::rgb(250, 250, 240));
    r.text(610, 150, "CSE FEST", col::SiuMaroon, 11, ALIGN_CENTER, FONT_BOLD);
    for (int k = 0; k < 3; ++k) r.line(586, 166 + k * 6, 634, 166 + k * 6, col::rgb(150, 150, 150), 1);
    r.fillRect(582, 192, 640, 232, col::rgb(255, 214, 90));
    r.text(611, 196, "EXAM", col::rgb(60, 40, 20), 11, ALIGN_CENTER, FONT_BOLD);
    r.text(611, 210, "ROUTINE", col::rgb(60, 40, 20), 10, ALIGN_CENTER, FONT_BOLD);
    const int pinC[] = { col::Danger, col::Accent, col::Success, col::Danger };
    const int pinX[] = { 537, 610, 611, 640 };
    const int pinY[] = { 146, 146, 192, 192 };
    for (int k = 0; k < 4; ++k) r.fillCircle(pinX[k], pinY[k], 3, pinC[k]);
    // bench against the wall (top face + front face)
    perspectiveBox(r, VP, 500, 300, 648, 312, 0.18f, col::rgb(150, 100, 60), col::rgb(184, 132, 84), col::rgb(120, 80, 48));
    r.fillRect(508, 312, 514, 350, col::rgb(60, 62, 70));
    r.fillRect(634, 312, 640, 350, col::rgb(60, 62, 70));
    r.fillRect(498, 300, 650, 303, col::rgb(200, 150, 100));

    // ---- fire extinguisher ------------------------------------------------------
    r.fillRoundRect(764, 226, 792, 246, 3, col::Danger);
    r.text(778, 236, "FIRE", col::White, 10, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    r.fillRoundRect(770, 262, 788, 318, 6, col::rgb(210, 30, 40));
    r.fillRect(774, 254, 784, 263, col::rgb(40, 40, 46));
    r.line(784, 258, 794, 286, col::rgb(30, 30, 34), 2);
    r.fillRect(771, 280, 787, 292, col::rgb(245, 245, 245));

    // ---- water filter -------------------------------------------------------------
    perspectiveBox(r, VP, 938, 258, 990, 346, 0.103f, col::rgb(236, 238, 242), col::rgb(250, 250, 252), col::rgb(196, 200, 208));
    r.fillRect(946, 290, 982, 300, col::rgb(60, 130, 210));
    r.fillRect(950, 308, 956, 316, col::rgb(80, 80, 90));
    r.fillRect(972, 308, 978, 316, col::Danger);
    // CG ALGORITHM: midpoint ellipse outline + scan-line fill for the water jug.
    std::vector<Vec2> jug = quad(944, 256, 984, 256, 980, 214, 948, 214);
    raster::fillPolygonScanline(jug, col::rgb(120, 190, 240));
    raster::ellipseMidpoint(964, 214, 16, 5, col::rgb(80, 150, 210));
    r.fillRect(958, 202, 970, 210, col::rgb(60, 120, 200));

    // ---- C LAB door on the right wall ---------------------------------------------
    std::vector<Vec2> frame = quad(1034, rwFloor(1034) + 1, 1164, rwFloor(1164) + 1, 1164, 130, 1034, 140);
    r.fillPolygon(frame, col::GoldDark, col::Gold, 3);
    // inside the lab (visible when the door opens)
    std::vector<Vec2> inside = quad(1045, rwFloor(1045), 1150, rwFloor(1150), 1150, 144, 1045, 154);
    r.fillPolygon(inside, col::rgb(250, 240, 200));
    r.fillPolygon(quad(1045, rwFloor(1045) - 30, 1150, rwFloor(1150) - 40, 1150, rwFloor(1150), 1045, rwFloor(1045)),
                  col::rgb(110, 70, 50));
    r.fillRect(1080, 300, 1130, 316, col::rgb(236, 212, 168));
    for (int k = 0; k < 5; ++k) r.fillRect(1080 + k * 10, 300 + (k % 2) * 8, 1090 + k * 10, 308 + (k % 2) * 8, col::rgb(120, 70, 40));
    // C LAB plaque (in the plane of the right wall)
    std::vector<Vec2> plaque = quad(1040, 82, 1158, 58, 1158, 92, 1040, 110);
    r.fillPolygon(plaque, col::rgb(22, 34, 66), col::Gold, 2);
    r.text(1099, 84, "C LAB", col::GoldLight, 20, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);

    // ---- hanging banner ------------------------------------------------------------
    r.line(760, 0, 760, 14, col::rgb(120, 120, 130), 2);
    r.line(1020, 0, 1020, 14, col::rgb(120, 120, 130), 2);
    r.fillRoundRect(700, 12, 1080, 50, 8, col::rgb(22, 34, 66));
    r.roundRect(700, 12, 1080, 50, 8, col::Gold, 2);
    r.text(888, 31, "C LAB  -  Chess Championship Final", col::GoldLight, 16, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    std::vector<Vec2> arrow(3);
    arrow[0] = Vec2(1046, 22); arrow[1] = Vec2(1066, 31); arrow[2] = Vec2(1046, 40);
    r.fillPolygon(arrow, col::Gold);
    // CG ALGORITHM: midpoint circle + boundary fill - the SIU roundel on the banner.
    raster::circleMidpoint(718, 31, 13, col::Gold);
    raster::boundaryFill4(718, 31, col::SiuGreen, col::Gold);
    r.text(718, 31, "SIU", col::White, 9, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);

    bg_.capture(0, 0, Renderer::W - 1, Renderer::H - 1);
}

void CorridorScene::drawLabDoor(Renderer& r) {
    std::vector<Vec2> leaf = quad(1045, rwFloor(1045), 1150, rwFloor(1150), 1150, 144, 1045, 154);
    // CG TRANSFORM: scaling about the hinge (x = 1150) swings the C Lab door open.
    float sx = 1.0f - 0.8f * easeInOut(labDoor_);
    Matrix3 hinge = Matrix3::scalingAbout(1150, 0, sx, 1.0f);
    hinge.applyTo(leaf);
    r.fillPolygon(leaf, col::rgb(130, 40, 50), col::rgb(80, 20, 30), 2);
    if (sx > 0.4f) {
        std::vector<Vec2> win = quad(1062, 196, 1100, 190, 1100, 236, 1062, 240);
        hinge.applyTo(win);
        r.fillPolygon(win, col::rgb(190, 220, 240), col::rgb(80, 20, 30), 1);
        Vec2 knob = hinge.apply(Vec2(1056, 268));
        r.fillCircle((int)knob.x, (int)knob.y, 4, col::GoldLight);
        Vec2 k1 = hinge.apply(Vec2(1068, 292)), k2 = hinge.apply(Vec2(1128, 302));
        pieces::draw(r, chess::KNIGHT, true, (k1.x + k2.x) / 2, k2.y + 18, 34);
    }
}

void CorridorScene::render(Renderer& r) {
    float t = game_.time();
    if (!bg_.valid()) buildBackground(r);
    else bg_.draw(0, 0);
    drawLabDoor(r);
    // glowing gold arrow over the destination
    if (phase_ == LEAD || phase_ == INTRO) pointerArrow(r, 1100, 144, t);

    // y-sorted characters (painter's algorithm)
    std::vector<Character*> list;
    list.push_back(&p_[0]); list.push_back(&p_[1]); list.push_back(&rafi_);
    for (int i = 0; i < 4; ++i) list.push_back(&students_[i]);
    for (size_t a = 1; a < list.size(); ++a)
        for (size_t b = a; b > 0 && list[b]->pos.y < list[b - 1]->pos.y; --b) std::swap(list[b], list[b - 1]);
    for (size_t i = 0; i < list.size(); ++i) list[i]->render(r, t);

    if (game_.showCollision) {
        cm_.debugDraw(r);
        std::vector<Vec2> w = guidePath();
        for (size_t i = 0; i < w.size(); ++i) {
            r.circle((int)w[i].x, (int)w[i].y, 6, col::Accent, 2);
            if (i > 0) r.line((int)w[i - 1].x, (int)w[i - 1].y, (int)w[i].x, (int)w[i].y, col::Accent, 1);
        }
    }

    if (dlg_.active()) { dlg_.render(r, t); return; }
    if (phase_ == LEAD) {
        float d0 = (p_[0].pos - rafi_.pos).length(), d1 = (p_[1].pos - rafi_.pos).length();
        char buf[128];
        std::sprintf(buf, "Distance to Rafi:  P1 %.1f m   |   P2 %.1f m", d0 / 50.0f, d1 / 50.0f);
        ui::objective(r, "FOLLOW RAFI TO THE C LAB", buf);
        Vec2 h = rafi_.headTop();
        if (rafi_.waiting) {
            speechBubble(r, (int)h.x, (int)h.y - 24, "Please keep up!", RAFI_COLOR, t);
            ui::hintBar(r, "Rafi is waiting for you - both players must stay close to him.");
        } else if (rafi_.arrived()) {
            speechBubble(r, (int)h.x - 30, (int)h.y - 24, "Over here - the C Lab!", RAFI_COLOR, t);
            ui::hintBar(r, "Both players: walk up to Rafi at the C Lab door.");
        } else {
            ui::hintBar(r, "Player 1: W A S D     Player 2: Arrow keys     -  stay close to Rafi");
        }
    }
}

// ---------------------------------------------------------------------------
void CorridorScene::debugSetup(const std::string& tag) {
    if (tag == "waiting") {
        dlg_ = DialogueManager();
        std::vector<Vec2> w = guidePath();
        std::vector<Vec2> rest(w.begin() + 2, w.end());
        rafi_.pos = w[1];
        rafi_.setPath(rest);
        p_[0].pos = Vec2(150, 560);
        p_[1].pos = Vec2(96, 620);
        p_[0].facing = p_[1].facing = FACE_RIGHT;
        phase_ = LEAD;
        phaseTime_ = 0;
    } else if (tag == "follow") {
        dlg_ = DialogueManager();
        std::vector<Vec2> w = guidePath();
        std::vector<Vec2> rest(w.begin() + 3, w.end());
        rafi_.pos = Vec2(860, 452);
        rafi_.setPath(rest);
        p_[0].pos = Vec2(740, 470);
        p_[1].pos = Vec2(700, 540);
        p_[0].facing = p_[1].facing = FACE_RIGHT;
        phase_ = LEAD;
        phaseTime_ = 0;
    } else if (tag == "arrived") {
        dlg_ = DialogueManager();
        rafi_.pos = CLAB_PT;
        rafi_.stop();
        p_[0].pos = Vec2(960, 452);
        p_[1].pos = Vec2(900, 520);
        p_[0].facing = p_[1].facing = FACE_RIGHT;
        phase_ = LEAD;
        phaseTime_ = 0;
    }
}
