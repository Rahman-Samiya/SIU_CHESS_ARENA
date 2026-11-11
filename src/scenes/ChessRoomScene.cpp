// ============================================================================
//  ChessRoomScene.cpp - the C Lab: judge briefing, seating and the result
//  announcement. See ChessRoomScene.h for the story flow.
//
//  Rendering:
//   * The whole static room (walls, windows, whiteboard, banner, desks with
//     monitors, floor) is drawn ONCE into a CachedImage and blitted per frame.
//   * Pseudo-3D: every object is placed in "room space" (world X, floor depth
//     y, height H) and projected with a one-point perspective whose vanishing
//     point lies above the screen: x = CX + X * s(y), yScreen = y - H * s(y),
//     s(y) = (y - HORIZON) / (REF - HORIZON). Boxes draw their top face, front
//     face and the side face that is turned towards the viewer.
//   * Dynamic objects (table, chairs, characters) are sorted by their floor y
//     and drawn back-to-front (painter's algorithm).
// ============================================================================
#include "scenes/ChessRoomScene.h"
#include "core/Game.h"
#include "gfx/Color.h"
#include "gfx/Raster.h"
#include "gfx/Transform2D.h"
#include <windows.h>
#include <cmath>
#include <algorithm>
#include <sstream>
#include <cctype>

namespace {

// ---- room projection ------------------------------------------------------
const float HORIZON = -412.0f;   // y of the vanishing point (above the screen)
const float REF_Y   = 470.0f;    // floor y where the scale is exactly 1
const float CX      = 600.0f;    // x of the vanishing point
const float WALL_Y  = 240.0f;    // floor y of the back wall

inline float sc(float y) { return (y - HORIZON) / (REF_Y - HORIZON); }
inline Vec2 P(float X, float yf, float H) { float s = sc(yf); return Vec2(CX + X * s, yf - H * s); }
inline float worldX(const Vec2& p) { return (p.x - CX) / sc(p.y); }

std::vector<Vec2> quad(Vec2 a, Vec2 b, Vec2 c, Vec2 d) {
    std::vector<Vec2> q(4);
    q[0] = a; q[1] = b; q[2] = c; q[3] = d;
    return q;
}

void fillQ(Renderer& r, std::vector<Vec2> q, int color, const Matrix3* m, int outline = -1) {
    if (m) m->applyTo(q);
    if (outline >= 0) r.fillPolygon(q, color, outline);
    else r.fillPolygon(q, color);
}

// Axis-aligned box in room space: X1..X2, floor depth yB (back) .. yF (front),
// heights H1..H2. Draws the visible side face, the front face and the top.
void box(Renderer& r, float X1, float X2, float yB, float yF, float H1, float H2,
         int top, int front, int side, const Matrix3* m = 0, int outline = -1) {
    if (X2 < 0)       fillQ(r, quad(P(X2, yB, H2), P(X2, yF, H2), P(X2, yF, H1), P(X2, yB, H1)), side, m, outline);
    else if (X1 > 0)  fillQ(r, quad(P(X1, yB, H2), P(X1, yF, H2), P(X1, yF, H1), P(X1, yB, H1)), side, m, outline);
    fillQ(r, quad(P(X1, yF, H2), P(X2, yF, H2), P(X2, yF, H1), P(X1, yF, H1)), front, m, outline);
    fillQ(r, quad(P(X1, yB, H2), P(X2, yB, H2), P(X2, yF, H2), P(X1, yF, H2)), top, m, outline);
}

int ivec(float v) { return (int)std::floor(v + 0.5f); }

// Largest font size <= px for which the text fits into maxW pixels.
int fitPx(Renderer& r, const std::string& s, int maxW, int px, int font) {
    while (px > 8 && r.textWidth(s, px, font) > maxW) --px;
    return px;
}

std::string lower(const std::string& s) {
    std::string o = s;
    for (size_t i = 0; i < o.size(); ++i) o[i] = (char)std::tolower((unsigned char)o[i]);
    return o;
}

// Side chair: the sitter faces dir (+1 right, -1 left). Backrest on the far side.
void drawSideChair(Renderer& r, Vec2 seat, int dir, int color, const Matrix3* m = 0) {
    float X = worldX(seat) - dir * 4.0f, y = seat.y;
    int legC = col::rgb(60, 62, 70);
    for (int i = 0; i < 4; ++i) {
        float lx = X + ((i & 1) ? 11.0f : -11.0f), ly = y + ((i & 2) ? 7.0f : -7.0f);
        Vec2 a = P(lx, ly, 0), b = P(lx, ly, 25);
        if (m) { a = m->apply(a); b = m->apply(b); }
        r.line(ivec(a.x), ivec(a.y), ivec(b.x), ivec(b.y), legC, 2);
    }
    box(r, X - 14, X + 14, y - 10, y + 10, 25, 29, col::shade(color, 1.15f), col::shade(color, 0.8f), col::shade(color, 0.65f), m);
    float bx = X - dir * 14.0f;
    box(r, std::min(bx, bx - dir * 4.0f), std::max(bx, bx - dir * 4.0f), y - 10, y + 10, 29, 68,
        col::shade(color, 1.1f), color, col::shade(color, 0.7f), m);
}

// Office chair seen from behind (pushed to a computer desk).
void drawOfficeChair(Renderer& r, float X, float y, int color) {
    Vec2 base = P(X, y, 0), stem = P(X, y, 22);
    r.fillEllipse(ivec(base.x), ivec(base.y), ivec(15 * sc(y)), ivec(4 * sc(y)), col::rgb(45, 45, 52));
    r.line(ivec(base.x), ivec(base.y), ivec(stem.x), ivec(stem.y), col::rgb(70, 70, 78), 3);
    box(r, X - 13, X + 13, y - 9, y + 9, 22, 26, col::shade(color, 1.2f), col::shade(color, 0.8f), col::shade(color, 0.6f));
    box(r, X - 12, X + 12, y + 8, y + 11, 30, 58, col::shade(color, 1.1f), color, col::shade(color, 0.6f));
}

struct MiniPiece { int rank, file; int type; bool white; bool fallen; };   // type 0 pawn .. 5 king

} // namespace

// ============================================================================
ChessRoomScene::ChessRoomScene(Game& g)
    : Scene(g), bgBuilt_(false), phase_(PH_ENTER), afterMatch_(false), drawResult_(false),
      phaseTime_(0), zoomT_(0), zoomRequested_(false), fanAngle_(0) {
    chair_[0] = Vec2(CX - 186 * sc(455), 455);
    chair_[1] = Vec2(CX + 186 * sc(455), 455);
}

void ChessRoomScene::setupCommon() {
    setupParticipantLooks(p1_, p2_);
    const TournamentData& d = game_.data();
    p1_.name = d.names[0].empty() ? "Player 1" : d.names[0];
    p2_.name = d.names[1].empty() ? "Player 2" : d.names[1];
    p1_.pose = p2_.pose = POSE_STAND;
    p1_.frozen = p2_.frozen = true;
    p1_.talking = p2_.talking = false;
    p1_.visible = p2_.visible = true;

    judge_ = NPC();
    judge_.look = maleJudgeLook();
    judge_.name = "Mr. Kamal Uddin";
    judge_.labelColor = col::SiuMaroon;
    judge_.pos = Vec2(600, 398);
    judge_.facing = FACE_DOWN;

    rafi_ = NPC();
    rafi_.look = volunteerLook();
    rafi_.name = "Rafi";
    rafi_.labelColor = col::rgb(215, 110, 20);
    rafi_.speed = 140;

    // A few audience students: seated on side chairs and standing at the back.
    audience_.clear();
    audienceDir_.clear();
    struct Seat { float x, y; int dir; Facing f; };
    const Seat seats[] = {
        { 100, 590, 1, FACE_RIGHT }, { 196, 636, 1, FACE_RIGHT },
        { 1080, 470, -1, FACE_LEFT }, { 1006, 548, -1, FACE_LEFT },
        { 1000, 372, 0, FACE_DOWN }, { 936, 366, 0, FACE_DOWN }
    };
    for (int i = 0; i < 6; ++i) {
        NPC n;
        n.look = randomStudentLook(i * 3 + 2);
        n.pos = Vec2(seats[i].x, seats[i].y);
        n.facing = seats[i].f;
        n.showLabel = false;
        if (seats[i].dir != 0) n.setSitAmount(1.0f);
        n.poseTime = i * 0.37f;
        audience_.push_back(n);
        audienceDir_.push_back(seats[i].dir);
    }
    dialogue_ = DialogueManager();
    particles_.clear();
    phaseTime_ = 0;
    zoomT_ = 0;
    zoomRequested_ = false;
    buildCollision();
}

void ChessRoomScene::setupModeA() {
    afterMatch_ = false;
    phase_ = PH_ENTER;
    p1_.setSitAmount(0); p2_.setSitAmount(0);
    p1_.pos = Vec2(-30, 430); p2_.pos = Vec2(-90, 462);
    p1_.facing = p2_.facing = FACE_RIGHT;
    rafi_.pos = Vec2(30, 404);
    std::vector<Vec2> path;
    path.push_back(Vec2(250, 392));
    path.push_back(Vec2(468, 384));
    rafi_.setPath(path);
    rafi_.faceIdleWhenDone = true;
    rafi_.idleFacing = FACE_RIGHT;
    enterTarget_[0] = Vec2(440, 540);
    enterTarget_[1] = Vec2(760, 540);
    game_.audio().play(SFX_DOOR);
}

void ChessRoomScene::setupModeB() {
    afterMatch_ = true;
    const TournamentData& d = game_.data();
    drawResult_ = d.isDraw() || d.winnerIndex < 0;
    phase_ = PH_ANNOUNCE_WAIT;
    p1_.pos = chair_[0]; p1_.facing = FACE_RIGHT; p1_.setSitAmount(1); p1_.sitDown();
    p2_.pos = chair_[1]; p2_.facing = FACE_LEFT;  p2_.setSitAmount(1); p2_.sitDown();
    rafi_.pos = Vec2(262, 372);
    rafi_.stop();
    rafi_.facing = FACE_DOWN;
    rafi_.faceIdleWhenDone = true;
    rafi_.idleFacing = FACE_DOWN;
}

void ChessRoomScene::onEnter() {
    setupCommon();
    if (game_.data().matchFinished) setupModeB();
    else setupModeA();
    updateScales();
}

void ChessRoomScene::buildCollision() {
    collision_.clear();
    collision_.setBounds(RectF(22, 356, 1178, 656));
    collision_.addObstacle(RectF(0, 230, 432, 350), "desks");
    collision_.addObstacle(RectF(768, 230, 1200, 350), "desks");
    collision_.addObstacle(RectF(452, 416, 748, 476), "table");
    for (int i = 0; i < 2; ++i)
        collision_.addObstacle(RectF(chair_[i].x - 12, chair_[i].y - 8, chair_[i].x + 12, chair_[i].y + 4), i == 0 ? "chair W" : "chair B");
    // audience chairs
    for (size_t i = 0; i < audience_.size(); ++i)
        if (audienceDir_[i] != 0)
            collision_.addObstacle(RectF(audience_[i].pos.x - 14, audience_[i].pos.y - 8, audience_[i].pos.x + 14, audience_[i].pos.y + 6));
}

void ChessRoomScene::updateScales() {
    p1_.scale = sc(p1_.pos.y);
    p2_.scale = sc(p2_.pos.y);
    judge_.scale = sc(judge_.pos.y);
    rafi_.scale = sc(rafi_.pos.y);
    for (size_t i = 0; i < audience_.size(); ++i) audience_[i].scale = sc(audience_[i].pos.y);
}

// ---------------------------------------------------------------------------
// Dialogue scripts
// ---------------------------------------------------------------------------
std::vector<DialogueLine> ChessRoomScene::briefingLines() {
    const TournamentData& d = game_.data();
    std::string a = p1_.name, b = p2_.name;
    const int J = col::SiuMaroon, R = col::rgb(215, 110, 20);
    std::vector<DialogueLine> L;
    std::string ids = "";
    if (!d.ids[0].empty()) ids = " (" + d.ids[0] + ")";
    std::string idsB = d.ids[1].empty() ? "" : " (" + d.ids[1] + ")";
    L.push_back(DialogueLine("Rafi", "Sir, the finalists are here! This is " + a + ids + " and " + b + idsB + ".", R, &rafi_));
    L.push_back(DialogueLine("Rafi", "Both of them registered at the Information Office. They are ready for the final.", R, &rafi_));
    L.push_back(DialogueLine("Mr. Kamal Uddin", "Welcome to the C Lab, " + a + " and " + b + "! I am Kamal Uddin, Chief Arbiter of SIU Chess Championship 2026.", J, &judge_));
    L.push_back(DialogueLine("Mr. Kamal Uddin", a + " plays White and moves first. " + b + " plays Black. You will share this computer and take turns.", J, &judge_));
    L.push_back(DialogueLine("Mr. Kamal Uddin", "To move, click one of your pieces, then click a highlighted square. Only legal moves are highlighted.", J, &judge_));
    L.push_back(DialogueLine("Mr. Kamal Uddin", "If your king is attacked you are in CHECK and must escape. Checkmate wins the game. Stalemate - no legal move while not in check - is a draw.", J, &judge_));
    L.push_back(DialogueLine("Mr. Kamal Uddin", "The game is also drawn by threefold repetition, the 50-move rule, insufficient material, or when both of you agree to a draw.", J, &judge_));
    L.push_back(DialogueLine("Mr. Kamal Uddin", "An Undo is allowed only when BOTH players agree. You may resign at any time with the Resign button.", J, &judge_));
    L.push_back(DialogueLine("Mr. Kamal Uddin", "Each player has 10 minutes on the clock. If your time runs out, you lose on time.", J, &judge_));
    L.push_back(DialogueLine(a, "Understood, sir. Thank you!", col::Player1, &p1_));
    L.push_back(DialogueLine(b, "All clear. I'm ready!", col::Player2, &p2_));
    L.push_back(DialogueLine("Mr. Kamal Uddin", "Then please take your seats: " + a + " on the left (White), " + b + " on the right (Black).", J, &judge_));
    return L;
}

std::vector<DialogueLine> ChessRoomScene::readyLines() {
    std::string a = p1_.name, b = p2_.name;
    const int J = col::SiuMaroon;
    std::vector<DialogueLine> L;
    L.push_back(DialogueLine("Mr. Kamal Uddin", "Both players are seated. " + a + " has White, " + b + " has Black. The clocks are set to 10 minutes each.", J, &judge_));
    L.push_back(DialogueLine("Mr. Kamal Uddin", "Players ready?", J, &judge_));
    L.push_back(DialogueLine(a, "Ready!", col::Player1, &p1_));
    L.push_back(DialogueLine(b, "Ready!", col::Player2, &p2_));
    L.push_back(DialogueLine("Mr. Kamal Uddin", "Good luck to both of you. Let the match begin!", J, &judge_));
    return L;
}

std::vector<DialogueLine> ChessRoomScene::announceLines() {
    const TournamentData& d = game_.data();
    const int J = col::SiuMaroon, R = col::rgb(215, 110, 20);
    std::string a = p1_.name, b = p2_.name;
    int fullMoves = (d.totalMoves + 1) / 2;
    std::ostringstream mv;
    mv << fullMoves << (fullMoves == 1 ? " move" : " moves");
    std::vector<DialogueLine> L;
    if (!drawResult_) {
        int w = d.winnerIndex;
        std::string win = w == 0 ? a : b, lose = w == 0 ? b : a;
        std::string side = w == 0 ? "White" : "Black";
        std::string reason = lower(chess::reasonToString(d.reason));
        L.push_back(DialogueLine("Mr. Kamal Uddin", "Attention, everyone! The final of SIU Chess Championship 2026 has finished after " + mv.str() + ".", J, &judge_));
        L.push_back(DialogueLine("Mr. Kamal Uddin", win + ", playing " + side + ", wins the game by " + reason + ". The champion of SIU Chess Championship 2026 is " + win + "!", J, &judge_));
        L.push_back(DialogueLine("Mr. Kamal Uddin", "Congratulations, " + win + "! And " + lose + ", you fought brilliantly - congratulations on becoming the runner-up!", J, &judge_));
        L.push_back(DialogueLine("Rafi", "The prize-giving ceremony is ready in the auditorium. Please follow me!", R, &rafi_));
    } else {
        std::string why;
        switch (d.reason) {
            case chess::REASON_STALEMATE: why = "by stalemate: the player to move had no legal move but was not in check"; break;
            case chess::REASON_THREEFOLD: why = "by threefold repetition: the same position appeared three times"; break;
            case chess::REASON_FIFTY_MOVE: why = "by the fifty-move rule: fifty moves passed without a capture or a pawn move"; break;
            case chess::REASON_INSUFFICIENT_MATERIAL: why = "by insufficient material: neither side can deliver checkmate any more"; break;
            case chess::REASON_AGREEMENT: why = "by mutual agreement of both players"; break;
            default: why = "as a draw"; break;
        }
        L.push_back(DialogueLine("Mr. Kamal Uddin", "Attention, everyone! The final of SIU Chess Championship 2026 has finished after " + mv.str() + ".", J, &judge_));
        L.push_back(DialogueLine("Mr. Kamal Uddin", "The game is drawn " + why + ".", J, &judge_));
        L.push_back(DialogueLine("Mr. Kamal Uddin", "So there is no single winner today: " + a + " and " + b + " share the point, 1/2 - 1/2. Well played, both of you!", J, &judge_));
        L.push_back(DialogueLine("Mr. Kamal Uddin", "You may play a rematch now, or we hold a joint prize-giving ceremony for both finalists.", J, &judge_));
    }
    return L;
}

// ---------------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------------
static bool moveToward(Character& c, const Vec2& target, float speed, float dt) {
    Vec2 d = target - c.pos;
    float dist = d.length();
    float step = speed * c.scale * dt;
    if (dist <= step || dist < 0.5f) {
        c.pos = target;
        c.moving = false;
        return true;
    }
    Vec2 dir = d * (1.0f / dist);
    c.pos = c.pos + dir * step;
    c.moving = true;
    if (std::fabs(dir.x) > std::fabs(dir.y)) c.facing = dir.x > 0 ? FACE_RIGHT : FACE_LEFT;
    else c.facing = dir.y > 0 ? FACE_DOWN : FACE_UP;
    return false;
}

void ChessRoomScene::updateNPCs(float dt) {
    judge_.updatePath(dt);
    rafi_.updatePath(dt);
    for (size_t i = 0; i < audience_.size(); ++i) audience_[i].updatePath(dt);
}

bool ChessRoomScene::nearChair(int i) const {
    const Player& p = i == 0 ? p1_ : p2_;
    Vec2 d = p.pos - chair_[i];
    return d.x * d.x + d.y * d.y * 2.0f < 62.0f * 62.0f;
}

void ChessRoomScene::updateEnter(float dt) {
    bool a = moveToward(p1_, enterTarget_[0], 150, dt);
    // Player 2 follows a slightly lower path to avoid overlapping.
    Vec2 t2 = p2_.pos.x < 300 ? Vec2(300, 520) : enterTarget_[1];
    bool b = moveToward(p2_, t2, 150, dt) && t2.x == enterTarget_[1].x;
    p1_.update(dt);
    p2_.update(dt);
    if (a) p1_.facing = FACE_UP;
    if (b) p2_.facing = FACE_UP;
    if ((a && b && rafi_.arrived()) || phaseTime_ > 9.0f) {
        p1_.pos = enterTarget_[0]; p2_.pos = enterTarget_[1];
        p1_.moving = p2_.moving = false;
        p1_.facing = p2_.facing = FACE_UP;
        rafi_.facing = FACE_RIGHT;
        phase_ = PH_INTRO;
        phaseTime_ = 0;
        dialogue_.start(briefingLines(), DLG_INTRO);
    }
}

void ChessRoomScene::updateSeats(float dt) {
    InputManager& in = game_.input();
    std::vector<Character*> others;
    others.push_back(&p1_); others.push_back(&p2_);
    others.push_back(&judge_); others.push_back(&rafi_);
    for (size_t i = 0; i < audience_.size(); ++i) others.push_back(&audience_[i]);

    Player* ps[2] = { &p1_, &p2_ };
    for (int i = 0; i < 2; ++i) {
        Player& p = *ps[i];
        p.frozen = false;
        p.handleInput(in, collision_, others, dt);
        if (!p.interactPressed(in)) continue;
        bool sitting = p.sitAmount() > 0.01f;
        if (!sitting && nearChair(i)) {
            // Snap onto the chair and face the table.
            p.pos = chair_[i];
            p.facing = i == 0 ? FACE_RIGHT : FACE_LEFT;
            p.moving = false;
            p.sitDown();
            game_.audio().play(SFX_CLICK);
        } else if (sitting && p.isSeated()) {
            p.standUp();
            p.pos = Vec2(chair_[i].x, chair_[i].y + 30);
            p.facing = FACE_DOWN;
        }
    }
    if (p1_.isSeated() && p2_.isSeated()) {
        p1_.frozen = p2_.frozen = true;
        phase_ = PH_READY;
        phaseTime_ = 0;
        game_.audio().play(SFX_SUCCESS);
        dialogue_.start(readyLines(), DLG_READY);
    }
}

void ChessRoomScene::updateChoice(float dt) {
    InputManager& in = game_.input();
    TournamentData& d = game_.data();
    if (game_.states().transitioning()) return;
    bool armed = phaseTime_ > 0.35f;
    if (!drawResult_) {
        btnMain_.set(Renderer::W / 2 - 190, 596, 380, 54, "Proceed to Prize-Giving Ceremony", col::Gold);
        bool go = btnMain_.update(in, dt, &game_.audio());
        if (armed && (in.pressed(VK_RETURN) || in.pressed('E'))) go = true;
        if (go) game_.states().changeState(AWARD_CEREMONY);
    } else {
        btnAlt_.set(Renderer::W / 2 - 250, 596, 220, 54, "Rematch", col::Accent);
        btnMain_.set(Renderer::W / 2 + 10, 596, 240, 54, "Joint Ceremony", col::Gold);
        bool rematch = btnAlt_.update(in, dt, &game_.audio());
        bool joint = btnMain_.update(in, dt, &game_.audio());
        if (armed && in.pressed('R')) rematch = true;
        if (armed && in.pressed('J')) joint = true;
        if (rematch) {
            // Keep registration + briefing flags, only reset the match outcome.
            d.clearResult();
            game_.states().changeState(CHESS_MATCH);
        } else if (joint) {
            game_.states().changeState(AWARD_CEREMONY);
        }
    }
}

void ChessRoomScene::update(float dt) {
    phaseTime_ += dt;
    fanAngle_ += dt * 7.5f;
    InputManager& in = game_.input();

    bool dialogueWasActive = dialogue_.active();
    dialogue_.update(dt, in, &game_.audio());

    switch (phase_) {
        case PH_ENTER:
            updateEnter(dt);
            break;
        case PH_INTRO:
            p1_.update(dt); p2_.update(dt);
            if (dialogue_.finishedThisFrame()) {
                phase_ = PH_SEATS;
                phaseTime_ = 0;
                // Rafi steps aside to the back of the room.
                std::vector<Vec2> path;
                path.push_back(Vec2(420, 372));
                path.push_back(Vec2(262, 372));
                rafi_.setPath(path);
                rafi_.idleFacing = FACE_DOWN;
                game_.showToast("Take your seats at the competition table!", col::Gold);
            }
            break;
        case PH_SEATS:
            if (!dialogueWasActive) updateSeats(dt);
            else { p1_.update(dt); p2_.update(dt); }
            break;
        case PH_READY:
            p1_.update(dt); p2_.update(dt);
            if (dialogue_.finishedThisFrame()) {
                game_.data().judgeBriefingDone = true;
                phase_ = PH_ZOOM;
                phaseTime_ = 0;
                zoomT_ = 0;
                game_.audio().play(SFX_FANFARE);
            }
            break;
        case PH_ZOOM:
            p1_.update(dt); p2_.update(dt);
            zoomT_ += dt;
            if (zoomT_ >= 0.6f && !zoomRequested_) {
                zoomRequested_ = true;
                game_.states().changeState(CHESS_MATCH);
            }
            break;
        case PH_ANNOUNCE_WAIT:
            p1_.update(dt); p2_.update(dt);
            if (phaseTime_ > 0.9f) {
                phase_ = PH_ANNOUNCE;
                phaseTime_ = 0;
                judge_.facing = FACE_DOWN;
                dialogue_.start(announceLines(), DLG_ANNOUNCE);
            }
            break;
        case PH_ANNOUNCE: {
            p1_.update(dt); p2_.update(dt);
            // Applause starts once the result has been announced (line 2).
            if (dialogue_.lineIndex() >= 2 || !dialogue_.active())
                for (size_t i = 0; i < audience_.size(); ++i) audience_[i].pose = POSE_CLAP;
            if (dialogue_.finishedThisFrame()) {
                game_.data().resultAnnounced = true;
                phase_ = PH_CHOICE;
                phaseTime_ = 0;
                judge_.pose = POSE_CLAP;
                rafi_.pose = POSE_CLAP;
                if (!drawResult_) {
                    Player& w = game_.data().winnerIndex == 0 ? p1_ : p2_;
                    Player& l = game_.data().winnerIndex == 0 ? p2_ : p1_;
                    w.standUp();
                    w.pos.y += 22;
                    l.pose = POSE_CLAP;
                    game_.audio().play(SFX_SUCCESS);
                    particles_.emitConfettiBurst(w.pos.x, w.pos.y - 140, 40, 300);
                } else {
                    game_.audio().play(SFX_SUCCESS);
                }
            }
            break;
        }
        case PH_CHOICE: {
            p1_.update(dt); p2_.update(dt);
            if (!drawResult_) {
                Player& w = game_.data().winnerIndex == 0 ? p1_ : p2_;
                if (w.sitAmount() < 0.05f) { w.facing = FACE_DOWN; w.pose = POSE_WAVE; }
            }
            if (!dialogueWasActive) updateChoice(dt);
            break;
        }
    }
    updateNPCs(dt);
    updateScales();
    particles_.update(dt);
    if (afterMatch_ && phase_ == PH_CHOICE && !drawResult_ && std::fmod(phaseTime_, 0.5f) < dt)
        particles_.emitSparkle(game_.data().winnerIndex == 0 ? p1_.pos.x : p2_.pos.x, 300, 3, col::GoldLight);
}

// ---------------------------------------------------------------------------
// Static background (rendered once, cached)
// ---------------------------------------------------------------------------
static void windowView(Renderer& r, int x1, int y1, int x2, int y2, int seed) {
    r.gradientRect(x1, y1, x2, y2, col::rgb(96, 160, 228), col::rgb(196, 226, 246), 20);
    // clouds
    r.fillEllipse(x1 + 50 + seed * 30, y1 + 22, 26, 9, col::rgb(245, 248, 252));
    r.fillEllipse(x1 + 72 + seed * 30, y1 + 17, 20, 10, col::rgb(245, 248, 252));
    // far campus building (SIU academic block)
    int bx = x1 + 30 + seed * 60, bw = 110;
    r.fillRect(bx, y1 + 48, bx + bw, y2, col::rgb(196, 160, 132));
    r.fillRect(bx, y1 + 48, bx + bw, y1 + 54, col::rgb(150, 110, 90));
    for (int fy = y1 + 60; fy < y2 - 6; fy += 14)
        for (int fx = bx + 8; fx < bx + bw - 8; fx += 16)
            r.fillRect(fx, fy, fx + 8, fy + 7, col::rgb(110, 150, 190));
    // hill + trees (filled with the midpoint circle algorithm)
    r.fillEllipse((x1 + x2) / 2, y2 + 10, (x2 - x1) / 2 + 30, 26, col::rgb(90, 160, 80));
    for (int i = 0; i < 4; ++i) {
        int tx = x1 + 18 + i * ((x2 - x1 - 30) / 3) + (seed * 13 + i * 7) % 15;
        int ty = y2 - 22 - (i % 2) * 6;
        r.fillRect(tx - 2, ty, tx + 2, y2, col::rgb(90, 60, 40));
        // CG ALGORITHM: midpoint circle (filled with horizontal spans) for tree crowns
        raster::fillCircleMidpoint(tx, ty - 6, 13 + (i % 2) * 3, col::rgb(46 + i * 8, 126 + (i % 3) * 10, 60));
        raster::fillCircleMidpoint(tx - 6, ty - 12, 8, col::rgb(70, 150, 80));
    }
}

static void drawMonitor(Renderer& r, float X, float yd, int variant) {
    Vec2 a = P(X - 18, yd, 60), b = P(X + 18, yd, 88);
    Vec2 s1 = P(X, yd, 52), s2 = P(X, yd, 60);
    r.fillRect(ivec(s1.x) - 2, ivec(s2.y), ivec(s1.x) + 2, ivec(s1.y), col::rgb(50, 52, 60));
    Vec2 f1 = P(X - 7, yd - 2, 52), f2 = P(X + 7, yd + 2, 52);
    r.fillRect(ivec(f1.x), ivec(f1.y) - 1, ivec(f2.x), ivec(f2.y), col::rgb(50, 52, 60));
    int x1 = ivec(a.x), y1 = ivec(b.y), x2 = ivec(b.x), y2 = ivec(a.y);
    r.fillRect(x1 - 2, y1 - 2, x2 + 2, y2 + 2, col::rgb(28, 30, 36));
    if (variant % 3 == 0) {
        // tiny chess board on screen
        r.fillRect(x1, y1, x2, y2, col::rgb(30, 40, 70));
        int cw = (x2 - x1 - 6) / 6, ch = (y2 - y1 - 4) / 4;
        for (int i = 0; i < 6; ++i)
            for (int j = 0; j < 4; ++j)
                r.fillRect(x1 + 3 + i * cw, y1 + 2 + j * ch, x1 + 3 + (i + 1) * cw - 1, y1 + 2 + (j + 1) * ch - 1,
                           (i + j) % 2 ? col::rgb(120, 150, 90) : col::rgb(230, 230, 200));
    } else {
        r.gradientRect(x1, y1, x2, y2, col::rgb(20, 50, 90), col::rgb(10, 24, 50), 6);
        for (int k = 0; k < 4; ++k) {
            int lw = 6 + ((variant * 7 + k * 5) % 14);
            r.fillRect(x1 + 3 + (k % 2) * 3, y1 + 3 + k * 5, x1 + 3 + lw, y1 + 4 + k * 5,
                       k == 0 ? col::rgb(120, 220, 140) : col::rgb(170, 200, 240));
        }
    }
}

static void drawDeskRow(Renderer& r, float X1, float X2, float yB, float yF, int seed) {
    int topC = col::rgb(196, 178, 150), frontC = col::rgb(150, 130, 104), sideC = col::rgb(128, 110, 88);
    // back modesty panel and side panels
    box(r, X1, X2, yB, yB + 2, 8, 48, col::rgb(120, 104, 84), col::rgb(110, 96, 78), col::rgb(100, 86, 70));
    box(r, X1, X1 + 4, yB, yF, 0, 48, topC, frontC, sideC);
    box(r, X2 - 4, X2, yB, yF, 0, 48, topC, frontC, sideC);
    // CPU towers under the desk
    float w = (X2 - X1) / 3.0f;
    for (int i = 0; i < 3; ++i) {
        float cx = X1 + w * (i + 0.5f);
        box(r, cx + 28, cx + 40, yB + 4, yB + 18, 0, 34, col::rgb(70, 72, 80), col::rgb(52, 54, 62), col::rgb(40, 42, 48));
        Vec2 led = P(cx + 34, yB + 18, 28);
        r.fillRect(ivec(led.x) - 1, ivec(led.y) - 1, ivec(led.x) + 1, ivec(led.y) + 1, col::rgb(80, 220, 120));
    }
    // desk top slab
    box(r, X1, X2, yB, yF, 46, 52, topC, frontC, sideC);
    for (int i = 0; i < 3; ++i) {
        float cx = X1 + w * (i + 0.5f);
        drawMonitor(r, cx, yB + 7, seed + i);
        // keyboard + mouse
        std::vector<Vec2> kb = quad(P(cx - 15, yF - 9, 52), P(cx + 15, yF - 9, 52), P(cx + 15, yF - 3, 52), P(cx - 15, yF - 3, 52));
        r.fillPolygon(kb, col::rgb(60, 62, 70), col::rgb(40, 40, 46));
        Vec2 ms = P(cx + 24, yF - 6, 52);
        r.fillEllipse(ivec(ms.x), ivec(ms.y), 3, 2, col::rgb(60, 62, 70));
    }
}

static void drawSiuEmblem(Renderer& r, int cx, int cy, int rad) {
    const int ring = col::rgb(255, 222, 120);
    // CG ALGORITHM: midpoint circle draws the emblem ring, then 4-connected
    // boundary fill floods the inside up to that ring.
    raster::circleMidpoint(cx, cy, rad, ring);
    raster::circleMidpoint(cx, cy, rad - 1, ring);
    raster::boundaryFill4(cx, cy, col::rgb(128, 24, 40), ring, 4000);
    r.text(cx, cy, "SIU", col::White, rad, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
}

void ChessRoomScene::buildBackground(Renderer& r) {
    r.clear(col::rgb(30, 30, 36));
    // ---- ceiling ----
    std::vector<Vec2> ceil = quad(Vec2(0, 0), Vec2(1200, 0), Vec2(1080, 40), Vec2(120, 40));
    r.fillPolygon(ceil, col::rgb(232, 232, 228));
    for (int i = 0; i < 2; ++i) {
        int lx = i == 0 ? 210 : 770;
        r.fillRect(lx - 4, 12, lx + 224, 22, col::rgb(200, 205, 210));
        r.fillRect(lx, 14, lx + 220, 20, col::rgb(255, 255, 246));
    }
    // ---- side walls (oblique) ----
    std::vector<Vec2> lw = quad(Vec2(0, 0), Vec2(120, 40), Vec2(120, 240), Vec2(0, 403));
    std::vector<Vec2> rw = quad(Vec2(1200, 0), Vec2(1080, 40), Vec2(1080, 240), Vec2(1200, 403));
    r.fillPolygon(lw, col::rgb(204, 196, 176));
    r.fillPolygon(rw, col::rgb(212, 204, 184));
    // ---- back wall ----
    r.gradientRect(120, 40, 1080, 240, col::rgb(240, 234, 218), col::rgb(220, 212, 194), 24);
    r.fillRect(120, 196, 1080, 199, col::rgb(190, 176, 150));          // dado rail
    r.fillRect(120, 230, 1080, 240, col::rgb(120, 100, 80));          // skirting
    r.line(120, 40, 120, 240, col::rgb(170, 160, 140), 2);
    r.line(1080, 40, 1080, 240, col::rgb(170, 160, 140), 2);
    r.line(0, 0, 120, 40, col::rgb(190, 186, 176), 1);
    r.line(1200, 0, 1080, 40, col::rgb(190, 186, 176), 1);
    r.line(120, 40, 1080, 40, col::rgb(200, 196, 186), 1);
    // skirting on the side walls
    std::vector<Vec2> ls = quad(Vec2(0, 393), Vec2(120, 231), Vec2(120, 240), Vec2(0, 403));
    std::vector<Vec2> rs = quad(Vec2(1200, 393), Vec2(1080, 231), Vec2(1080, 240), Vec2(1200, 403));
    r.fillPolygon(ls, col::rgb(120, 100, 80));
    r.fillPolygon(rs, col::rgb(120, 100, 80));

    // ---- windows with campus view ----
    const int wins[2][2] = { { 146, 392 }, { 808, 1054 } };
    for (int i = 0; i < 2; ++i) {
        int x1 = wins[i][0], x2 = wins[i][1], y1 = 70, y2 = 188;
        r.fillRect(x1 - 7, y1 - 7, x2 + 7, y2 + 9, col::rgb(245, 245, 245));
        windowView(r, x1, y1, x2, y2, i);
        int mid = (x1 + x2) / 2;
        r.fillRect(mid - 3, y1, mid + 3, y2, col::rgb(235, 235, 235));
        r.fillRect(x1, 124, x2, 128, col::rgb(235, 235, 235));
        r.rect(x1, y1, x2, y2, col::rgb(180, 180, 185), 2);
        r.fillRect(x1 - 12, y2 + 6, x2 + 12, y2 + 12, col::rgb(225, 225, 228));     // sill
        // light blue curtains tied at the sides
        for (int s = 0; s < 2; ++s) {
            int cx = s == 0 ? x1 - 4 : x2 + 4, dir = s == 0 ? 1 : -1;
            std::vector<Vec2> cu = quad(Vec2((float)cx - dir * 6, 62), Vec2((float)cx + dir * 30, 62),
                                        Vec2((float)cx + dir * 8, 150), Vec2((float)cx - dir * 6, 194));
            r.fillPolygon(cu, col::rgb(90, 130, 190), col::rgb(60, 95, 150));
        }
        r.fillRect(x1 - 18, 58, x2 + 18, 62, col::rgb(150, 150, 160));             // curtain rod
    }

    // ---- SIU banner above the whiteboard ----
    r.fillRect(444, 47, 760, 81, col::rgb(0, 80, 54));
    r.fillRect(440, 44, 756, 78, col::SiuGreen);
    r.rect(440, 44, 756, 78, col::Gold, 2);
    {
        const std::string t = "SYLHET INTERNATIONAL UNIVERSITY";
        r.text(598, 61, t, col::White, fitPx(r, t, 290, 18, FONT_BOLD), ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    }
    drawSiuEmblem(r, 424, 61, 15);
    drawSiuEmblem(r, 772, 61, 15);

    // ---- whiteboard ----
    r.fillRect(436, 88, 764, 204, col::rgb(150, 155, 165));
    r.fillRect(440, 92, 760, 198, col::rgb(252, 252, 255));
    r.line(450, 100, 520, 100, col::rgb(235, 238, 245), 2);           // glare
    r.text(600, 104, "SIU CHESS CHAMPIONSHIP 2026", col::rgb(30, 70, 170), fitPx(r, "SIU CHESS CHAMPIONSHIP 2026", 296, 26, FONT_BOLD), ALIGN_CENTER, FONT_BOLD);
    r.text(600, 134, "- FINAL -", col::rgb(200, 40, 50), 24, ALIGN_CENTER, FONT_BOLD);
    r.text(452, 176, "10 min per player", col::rgb(40, 40, 50), fitPx(r, "10 min per player", 120, 16, FONT_SANS), ALIGN_LEFT, FONT_SANS);
    r.text(748, 176, "Arbiter: Mr. Kamal Uddin", col::rgb(40, 40, 50), fitPx(r, "Arbiter: Mr. Kamal Uddin", 165, 16, FONT_SANS), ALIGN_RIGHT, FONT_SANS);
    // marker doodle: a little knight + arrow
    r.circle(476, 146, 12, col::rgb(30, 120, 60), 2);
    r.line(470, 152, 480, 140, col::rgb(30, 120, 60), 2);
    r.line(724, 146, 748, 146, col::rgb(30, 70, 170), 2);
    r.line(742, 140, 748, 146, col::rgb(30, 70, 170), 2);
    r.line(742, 152, 748, 146, col::rgb(30, 70, 170), 2);
    r.fillRect(470, 199, 730, 204, col::rgb(170, 175, 185));          // marker tray
    r.fillRect(520, 196, 540, 199, col::rgb(30, 70, 170));
    r.fillRect(548, 196, 568, 199, col::rgb(200, 40, 50));

    // ---- left wall: door (open) and "C LAB" plate ----
    {
        // points on the oblique wall: bottom y_b(x) = 240 + (120 - x) * 1.359
        float xa = 14, xb = 66;
        float ba = 240 + (120 - xa) * 1.359f, bb = 240 + (120 - xb) * 1.359f;
        std::vector<Vec2> frame = quad(Vec2(xa - 6, ba + 4), Vec2(xa - 6, ba - 162), Vec2(xb + 5, bb - 138), Vec2(xb + 5, bb + 3));
        r.fillPolygon(frame, col::rgb(120, 84, 56));
        std::vector<Vec2> hole = quad(Vec2(xa, ba), Vec2(xa, ba - 154), Vec2(xb, bb - 131), Vec2(xb, bb));
        r.fillPolygon(hole, col::rgb(70, 74, 86));
        std::vector<Vec2> corridorFloor = quad(Vec2(xa, ba), Vec2(xa, ba - 30), Vec2(xb, bb - 24), Vec2(xb, bb));
        r.fillPolygon(corridorFloor, col::rgb(150, 150, 140));
        // door leaf swung open against the wall (front side)
        std::vector<Vec2> leaf = quad(Vec2(xa - 6, ba + 4), Vec2(xa - 6, ba - 162), Vec2(-20, ba - 170), Vec2(-20, ba + 12));
        r.fillPolygon(leaf, col::rgb(150, 104, 66), col::rgb(100, 70, 44));
        // plate
        std::vector<Vec2> plate = quad(Vec2(8, 190), Vec2(80, 166), Vec2(80, 190), Vec2(8, 214));
        r.fillPolygon(plate, col::SiuGreen, col::Gold);
        r.text(44, 190, "C LAB", col::White, fitPx(r, "C LAB", 44, 14, FONT_BOLD), ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
        // chess poster
        std::vector<Vec2> poster = quad(Vec2(82, 84), Vec2(110, 74), Vec2(110, 150), Vec2(82, 166));
        r.fillPolygon(poster, col::rgb(30, 40, 70), col::Gold);
        // pawn silhouette
        r.fillCircle(96, 102, 5, col::rgb(240, 240, 240));
        r.fillRect(92, 108, 100, 110, col::rgb(240, 240, 240));
        std::vector<Vec2> pb = quad(Vec2(93, 110), Vec2(99, 110), Vec2(102, 130), Vec2(90, 130));
        r.fillPolygon(pb, col::rgb(240, 240, 240));
        r.fillRect(87, 130, 105, 136, col::rgb(240, 240, 240));
    }
    // ---- right wall: clock, notice board, AC ----
    {
        // CG ALGORITHM: midpoint ellipse for the (obliquely seen) wall clock rim.
        r.fillEllipse(1140, 108, 17, 22, col::rgb(250, 250, 245));
        raster::ellipseMidpoint(1140, 108, 17, 22, col::rgb(40, 40, 50));
        raster::ellipseMidpoint(1140, 108, 18, 23, col::rgb(40, 40, 50));
        for (int k = 0; k < 12; ++k) {
            float a = k * 0.5236f;
            r.putPixel(1140 + (int)(std::cos(a) * 13), 108 + (int)(std::sin(a) * 17), col::rgb(40, 40, 50));
        }
        r.line(1140, 108, 1140, 94, col::rgb(30, 30, 30), 2);
        r.line(1140, 108, 1150, 112, col::rgb(30, 30, 30), 2);
        std::vector<Vec2> nb = quad(Vec2(1100, 150), Vec2(1180, 176), Vec2(1180, 270), Vec2(1100, 232));
        r.fillPolygon(nb, col::rgb(170, 120, 80), col::rgb(110, 80, 50));
        std::vector<Vec2> paper1 = quad(Vec2(1108, 162), Vec2(1134, 171), Vec2(1134, 205), Vec2(1108, 194));
        std::vector<Vec2> paper2 = quad(Vec2(1142, 174), Vec2(1172, 184), Vec2(1172, 226), Vec2(1142, 214));
        r.fillPolygon(paper1, col::rgb(250, 250, 240));
        r.fillPolygon(paper2, col::rgb(255, 240, 160));
        r.fillCircle(1121, 166, 2, col::Danger);
        r.fillCircle(1157, 178, 2, col::Accent);
        std::vector<Vec2> ac = quad(Vec2(1090, 46), Vec2(1176, 22), Vec2(1176, 50), Vec2(1090, 70));
        r.fillPolygon(ac, col::rgb(245, 245, 248), col::rgb(190, 190, 196));
        r.line(1096, 64, 1170, 44, col::rgb(180, 180, 186), 1);
    }

    // ---- floor (CG ALGORITHM: scan-line polygon fill) ----
    std::vector<Vec2> floor(6);
    floor[0] = Vec2(120, 240); floor[1] = Vec2(1080, 240); floor[2] = Vec2(1199, 402);
    floor[3] = Vec2(1199, 674); floor[4] = Vec2(0, 674); floor[5] = Vec2(0, 402);
    raster::fillPolygonScanline(floor, col::rgb(198, 202, 208));
    // subtle darker band near the back wall (ambient occlusion)
    std::vector<Vec2> band = quad(Vec2(120, 240), Vec2(1080, 240), Vec2(1092, 256), Vec2(108, 256));
    raster::fillPolygonScanline(band, col::rgb(184, 188, 194));
    // tile grid: radiating lines towards the vanishing point (Bresenham, clipped
    // to the floor viewport with Cohen-Sutherland) + depth lines (DDA).
    const int gridC = col::rgb(172, 177, 186);
    for (int X = -640; X <= 640; X += 80) {
        float x1 = P((float)X, WALL_Y, 0).x, y1 = WALL_Y, x2 = P((float)X, 675, 0).x, y2 = 674;
        // CG ALGORITHM: Cohen-Sutherland clipping against the screen, then Bresenham.
        if (raster::clipLineCohenSutherland(x1, y1, x2, y2, 0, WALL_Y, 1199, 674))
            raster::lineBresenham(ivec(x1), ivec(y1), ivec(x2), ivec(y2), gridC);
    }
    for (int k = 1; k < 9; ++k) {
        float z = 1.0f - k * 0.05f;                 // depth (1 = back wall)
        int y = ivec(HORIZON + (WALL_Y - HORIZON) / z);
        if (y >= 674) break;
        float xl = std::max(0.0f, 120.0f - (y - WALL_Y) * 0.7356f);
        float xr = std::min(1199.0f, 1080.0f + (y - WALL_Y) * 0.7356f);
        // CG ALGORITHM: DDA line for the tile rows
        raster::lineDDA(ivec(xl), y, ivec(xr), y, gridC);
    }

    // ---- computer desks (back row first) ----
    drawDeskRow(r, -630, -250, 246, 272, 0);
    drawDeskRow(r, 250, 630, 246, 272, 3);
    const float chairX[3] = { -567, -440, -313 };
    for (int i = 0; i < 3; ++i) {
        drawOfficeChair(r, chairX[i], 284, col::rgb(40, 60, 110));
        drawOfficeChair(r, -chairX[i], 284, col::rgb(40, 60, 110));
    }
    drawDeskRow(r, -630, -250, 294, 320, 1);
    drawDeskRow(r, 250, 630, 294, 320, 4);
    // two students working at the front computers (seen from behind)
    for (int i = 0; i < 2; ++i) {
        Character s;
        s.look = randomStudentLook(i == 0 ? 5 : 8);
        s.pos = P(i == 0 ? chairX[1] : -chairX[0], 336, 0);
        s.scale = sc(336) * 0.98f;
        s.facing = FACE_UP;
        s.setSitAmount(1.0f);
        s.showLabel = false;
        s.render(r, 0);
    }
    for (int i = 0; i < 3; ++i) {
        drawOfficeChair(r, chairX[i], 334, col::rgb(40, 60, 110));
        drawOfficeChair(r, -chairX[i], 334, col::rgb(40, 60, 110));
    }

    bg_.capture(0, 0, Renderer::W - 1, Renderer::H - 1);
    bgBuilt_ = true;
}

// ---------------------------------------------------------------------------
// Dynamic drawing
// ---------------------------------------------------------------------------
void ChessRoomScene::drawFans(Renderer& r, float time) const {
    (void)time;
    const float fx[2] = { 330, 870 };
    for (int f = 0; f < 2; ++f) {
        float cx = fx[f], cy = 26;
        r.line((int)cx, 0, (int)cx, (int)cy, col::rgb(90, 90, 96), 3);
        for (int b = 0; b < 3; ++b) {
            std::vector<Vec2> blade(4);
            blade[0] = Vec2(10, -6); blade[1] = Vec2(84, -10); blade[2] = Vec2(88, 6); blade[3] = Vec2(10, 6);
            // CG TRANSFORM: blade rotated about the hub (rotation), squashed
            // vertically (scaling) to look horizontal in perspective, then
            // translated to the ceiling: M = T(c) * S(1, 0.22) * R(angle).
            Matrix3 m = Matrix3::translation(cx, cy) * Matrix3::scaling(1.0f, 0.22f) *
                        Matrix3::rotation(fanAngle_ + f * 0.4f + b * 2.0944f);
            m.applyTo(blade);
            r.fillPolygon(blade, col::rgb(130, 120, 104), col::rgb(90, 84, 72));
        }
        r.fillEllipse((int)cx, (int)cy, 12, 6, col::rgb(110, 110, 118));
        r.fillEllipse((int)cx, (int)cy - 2, 8, 4, col::rgb(170, 170, 176));
    }
}

void ChessRoomScene::drawTable(Renderer& r, const Matrix3* m, float time) const {
    const float X1 = -150, X2 = 150, yB = 420, yF = 470, H = 54;
    // shadow on the floor
    if (!m) {
        Vec2 c = P(0, 474, 0);
        r.fillEllipse(ivec(c.x), ivec(c.y), 170, 12, col::rgb(170, 174, 180));
    }
    // table cloth (front + top)
    box(r, X1, X2, yB, yF, 0, H - 4, col::rgb(0, 96, 64), col::rgb(0, 96, 64), col::rgb(0, 70, 48), m);
    box(r, X1 - 2, X2 + 2, yB - 2, yF + 2, H - 4, H, col::rgb(132, 92, 58), col::rgb(100, 68, 42), col::rgb(80, 54, 34), m);
    // gold trim + cloth folds on the front face
    {
        std::vector<Vec2> trim = quad(P(X1, yF, H - 6), P(X2, yF, H - 6), P(X2, yF, H - 10), P(X1, yF, H - 10));
        fillQ(r, trim, col::Gold, m);
        for (int k = -2; k <= 2; ++k) {
            Vec2 a = P(k * 60.0f, yF, H - 12), b = P(k * 60.0f, yF, 2);
            if (m) { a = m->apply(a); b = m->apply(b); }
            r.line(ivec(a.x), ivec(a.y), ivec(b.x), ivec(b.y), col::rgb(0, 80, 54), 1);
        }
    }
    if (!m) {
        const TournamentData& d = game_.data();
        Vec2 l = P(-75, yF, 30), rr = P(75, yF, 30);
        r.text(ivec(l.x), ivec(l.y) - 10, "WHITE", col::GoldLight, 15, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
        r.text(ivec(l.x), ivec(l.y) + 9, d.names[0], col::White, fitPx(r, d.names[0], 128, 16, FONT_BOLD), ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
        r.text(ivec(rr.x), ivec(rr.y) - 10, "BLACK", col::GoldLight, 15, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
        r.text(ivec(rr.x), ivec(rr.y) + 9, d.names[1], col::White, fitPx(r, d.names[1], 128, 16, FONT_BOLD), ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
        Vec2 c = P(0, yF, 24);
        r.fillCircle(ivec(c.x), ivec(c.y), 10, col::Gold);
        r.fillCircle(ivec(c.x), ivec(c.y), 8, col::SiuMaroon);
        r.text(ivec(c.x), ivec(c.y), "1", col::White, 14, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    }

    // ---- perspective chessboard on the table top ----
    const float bX1 = -56, bX2 = 56, bY1 = 424, bY2 = 466;
    fillQ(r, quad(P(bX1 - 4, bY1 - 2, H), P(bX2 + 4, bY1 - 2, H), P(bX2 + 4, bY2 + 2, H), P(bX1 - 4, bY2 + 2, H)),
          col::rgb(70, 44, 26), m);
    fillQ(r, quad(P(bX1, bY1, H), P(bX2, bY1, H), P(bX2, bY2, H), P(bX1, bY2, H)), col::rgb(236, 220, 186), m);
    for (int rk = 0; rk < 8; ++rk)
        for (int f = 0; f < 8; ++f) {
            if ((rk + f) % 2 == 0) continue;
            float xa = bX1 + (bX2 - bX1) * rk / 8.0f, xb = bX1 + (bX2 - bX1) * (rk + 1) / 8.0f;
            float ya = bY1 + (bY2 - bY1) * f / 8.0f, yb = bY1 + (bY2 - bY1) * (f + 1) / 8.0f;
            fillQ(r, quad(P(xa, ya, H), P(xb, ya, H), P(xb, yb, H), P(xa, yb, H)), col::rgb(118, 150, 86), m);
        }
    // pieces (silhouettes). rank runs along X (White on the left).
    std::vector<MiniPiece> pieces;
    if (!afterMatch_) {
        const int back[8] = { 3, 1, 2, 4, 5, 2, 1, 3 };
        for (int f = 0; f < 8; ++f) {
            MiniPiece a = { 0, f, back[f], true, false };  pieces.push_back(a);
            MiniPiece b = { 1, f, 0, true, false };        pieces.push_back(b);
            MiniPiece c = { 6, f, 0, false, false };       pieces.push_back(c);
            MiniPiece d = { 7, f, back[f], false, false }; pieces.push_back(d);
        }
    } else {
        bool whiteWon = game_.data().winnerIndex == 0;
        MiniPiece list[] = {
            { 1, 1, 0, true, false }, { 1, 2, 0, true, false }, { 2, 5, 0, true, false }, { 0, 6, 5, true, false },
            { 6, 1, 0, false, false }, { 5, 3, 0, false, false }, { 7, 0, 3, false, false }, { 6, 6, 4, true, false },
            { 7, 6, 5, false, false }, { 4, 4, 1, false, false }, { 3, 2, 2, true, false }
        };
        for (size_t i = 0; i < sizeof(list) / sizeof(list[0]); ++i) pieces.push_back(list[i]);
        if (!drawResult_) {
            // the losing king is tipped over
            for (size_t i = 0; i < pieces.size(); ++i)
                if (pieces[i].type == 5 && pieces[i].white != whiteWon) pieces[i].fallen = true;
        }
    }
    // back-to-front so nearer pieces overlap farther ones
    std::sort(pieces.begin(), pieces.end(), [](const MiniPiece& a, const MiniPiece& b) { return a.file < b.file; });
    for (size_t i = 0; i < pieces.size(); ++i) {
        const MiniPiece& pc = pieces[i];
        float X = bX1 + (bX2 - bX1) * (pc.rank + 0.5f) / 8.0f;
        float yf = bY1 + (bY2 - bY1) * (pc.file + 0.5f) / 8.0f;
        Vec2 b = P(X, yf, H);
        float s = sc(yf);
        float hgt = (pc.type == 0 ? 7.0f : 9.0f + pc.type * 1.2f) * s;
        if (m) { b = m->apply(b); s *= m->m[0][0]; hgt *= m->m[1][1]; }
        int fill = pc.white ? col::rgb(250, 246, 236) : col::rgb(38, 34, 40);
        int edge = pc.white ? col::rgb(150, 140, 120) : col::rgb(10, 10, 12);
        int w = std::max(2, ivec(3.0f * s));
        if (pc.fallen) {
            r.fillEllipse(ivec(b.x + 5 * s), ivec(b.y - 2 * s), ivec(6 * s), ivec(2.5f * s), fill);
            r.fillCircle(ivec(b.x + 11 * s), ivec(b.y - 2 * s), std::max(2, ivec(2.2f * s)), fill);
            continue;
        }
        std::vector<Vec2> body(4);
        body[0] = Vec2(b.x - w, b.y); body[1] = Vec2(b.x + w, b.y);
        body[2] = Vec2(b.x + w * 0.5f, b.y - hgt); body[3] = Vec2(b.x - w * 0.5f, b.y - hgt);
        r.fillPolygon(body, fill, edge);
        r.fillCircle(ivec(b.x), ivec(b.y - hgt), std::max(2, ivec((pc.type == 0 ? 2.2f : 2.6f) * s)), fill);
        if (pc.type == 5) r.line(ivec(b.x), ivec(b.y - hgt - 3 * s), ivec(b.x), ivec(b.y - hgt - 6 * s), edge, 1);
    }

    // ---- chess clock ----
    {
        float cX1 = 72, cX2 = 110, cyB = 432, cyF = 442;
        box(r, cX1, cX2, cyB, cyF, H, H + 18, col::rgb(80, 60, 44), col::rgb(110, 80, 56), col::rgb(70, 50, 36), m);
        for (int k = 0; k < 2; ++k) {
            Vec2 c = P(cX1 + 10 + k * 18, cyF, H + 9);
            Vec2 btn = P(cX1 + 10 + k * 18, (cyB + cyF) / 2, H + 18);
            float s = sc(cyF);
            if (m) { c = m->apply(c); btn = m->apply(btn); s *= m->m[0][0]; }
            r.fillRect(ivec(btn.x - 3 * s), ivec(btn.y - 3 * s), ivec(btn.x + 3 * s), ivec(btn.y), col::rgb(200, 60, 50));
            r.fillCircle(ivec(c.x), ivec(c.y), ivec(6.5f * s), col::rgb(250, 250, 245));
            float ang = time * (k == 0 ? 0.6f : 0.0f) + k * 1.3f;
            r.line(ivec(c.x), ivec(c.y), ivec(c.x + std::sin(ang) * 5 * s), ivec(c.y - std::cos(ang) * 5 * s), col::rgb(20, 20, 20), 1);
        }
    }
}

void ChessRoomScene::drawSeatMarkers(Renderer& r, float time) const {
    const Player* ps[2] = { &p1_, &p2_ };
    for (int i = 0; i < 2; ++i) {
        if (ps[i]->sitAmount() > 0.01f) continue;
        Vec2 c = chair_[i];
        int pc = i == 0 ? col::Player1 : col::Player2;
        float pulse = 0.5f + 0.5f * std::sin(time * 4 + i);
        int rx = 30 + (int)(pulse * 6), ry = 10 + (int)(pulse * 2);
        r.fillEllipse((int)c.x, (int)c.y + 2, rx + 4, ry + 3, col::lerp(col::rgb(198, 202, 208), pc, 0.25f));
        r.fillEllipse((int)c.x, (int)c.y + 2, rx - 4, ry - 2, col::lerp(col::rgb(198, 202, 208), pc, 0.55f));
        r.ellipse((int)c.x, (int)c.y + 2, rx + 4, ry + 3, pc, 2);
    }
}

void ChessRoomScene::drawHUD(Renderer& r, float time) {
    // location plate (top-right)
    r.fillRoundRect(900, 12, 1186, 64, 10, col::PanelDark);
    r.roundRect(900, 12, 1186, 64, 10, col::GoldDark, 1);
    r.text(1043, 17, "C LAB  -  FINAL VENUE", col::Gold, 19, ALIGN_CENTER, FONT_BOLD);
    r.text(1043, 40, afterMatch_ ? "The final has been played" : "SIU Chess Championship 2026", col::TextDim, 16, ALIGN_CENTER);

    if (phase_ == PH_ENTER) {
        ui::objective(r, "THE C LAB", "Rafi brings the finalists to the Chief Arbiter...");
    } else if (phase_ == PH_SEATS && !dialogue_.active()) {
        ui::objective(r, "OBJECTIVE", "Take your seats: " + p1_.name + " (White) on the LEFT chair, " +
                                      p2_.name + " (Black) on the RIGHT chair.");
        const Player* ps[2] = { &p1_, &p2_ };
        for (int i = 0; i < 2; ++i) {
            const Player& p = *ps[i];
            if (p.sitAmount() > 0.01f) continue;
            // floating arrow above the chair
            int bob = (int)(std::sin(time * 5 + i * 1.5f) * 5);
            Vec2 top = P(worldX(chair_[i]) - (i == 0 ? 6 : -6), chair_[i].y, 84);
            int pc = i == 0 ? col::Player1 : col::Player2;
            std::vector<Vec2> arrow(3);
            arrow[0] = Vec2(top.x - 10, top.y - 14 + bob); arrow[1] = Vec2(top.x + 10, top.y - 14 + bob); arrow[2] = Vec2(top.x, top.y + bob);
            r.fillPolygon(arrow, pc, col::White);
            if (nearChair(i)) {
                Vec2 h = p.headTop();
                ui::interactPrompt(r, (int)h.x, (int)h.y - 22, p.controls().interactLabel, "Sit", time);
            }
        }
        std::string st[2];
        for (int i = 0; i < 2; ++i) {
            const Player& p = *ps[i];
            st[i] = p.isSeated() ? "seated  ([" + std::string(p.controls().interactLabel) + "] stand)" : "standing";
        }
        ui::hintBar(r, "P1: WASD + E (" + st[0] + ")     |     P2: Arrows + Enter (" + st[1] + ")");
    } else if (phase_ == PH_CHOICE && !dialogue_.active()) {
        const TournamentData& d = game_.data();
        ui::panel(r, 300, 486, 900, 666, "", drawResult_ ? col::Accent : col::Gold);
        if (!drawResult_) {
            r.text(600, 504, "CHAMPION: " + d.winnerName(), col::GoldLight, 24, ALIGN_CENTER, FONT_BOLD);
            r.text(600, 538, std::string("Won by ") + lower(chess::reasonToString(d.reason)) + "   -   Runner-up: " + d.loserName(),
                   col::TextDim, 16, ALIGN_CENTER);
            btnMain_.render(r);
            r.text(600, 568, "Press Enter / E or click", col::TextDim, 13, ALIGN_CENTER);
        } else {
            r.text(600, 504, "MATCH DRAWN  -  1/2 : 1/2", col::rgb(190, 215, 255), 24, ALIGN_CENTER, FONT_BOLD);
            r.text(600, 538, std::string(chess::reasonToString(d.reason)) + "   -   " + p1_.name + " & " + p2_.name,
                   col::TextDim, 16, ALIGN_CENTER);
            btnAlt_.render(r);
            btnMain_.render(r);
            r.text(600, 568, "[R] Rematch     [J] Joint Ceremony", col::TextDim, 13, ALIGN_CENTER);
        }
    }
}

namespace {
struct DrawItem {
    float y;
    int kind;              // 0 character, 1 table, 2 player chair, 3 audience chair
    int index;
    Character* c;
};
bool byY(const DrawItem& a, const DrawItem& b) { return a.y < b.y; }
}

void ChessRoomScene::render(Renderer& r) {
    if (!bgBuilt_ || !bg_.valid()) buildBackground(r);
    float time = game_.time();
    bg_.draw(0, 0);
    drawFans(r, time);
    if (phase_ == PH_SEATS) drawSeatMarkers(r, time);

    // ---- painter's algorithm: sort by floor y ----
    std::vector<DrawItem> items;
    DrawItem t = { 470.0f, 1, 0, 0 };
    items.push_back(t);
    for (int i = 0; i < 2; ++i) { DrawItem c = { chair_[i].y - 0.5f, 2, i, 0 }; items.push_back(c); }
    for (size_t i = 0; i < audience_.size(); ++i) {
        if (audienceDir_[i] != 0) { DrawItem c = { audience_[i].pos.y - 0.5f, 3, (int)i, 0 }; items.push_back(c); }
        DrawItem a = { audience_[i].pos.y, 0, 0, &audience_[i] };
        items.push_back(a);
    }
    Character* cs[4] = { &p1_, &p2_, &judge_, &rafi_ };
    for (int i = 0; i < 4; ++i) { DrawItem a = { cs[i]->pos.y, 0, 0, cs[i] }; items.push_back(a); }
    std::stable_sort(items.begin(), items.end(), byY);
    for (size_t i = 0; i < items.size(); ++i) {
        const DrawItem& it = items[i];
        switch (it.kind) {
            case 0: it.c->render(r, time); break;
            case 1: drawTable(r, 0, time); break;
            case 2: drawSideChair(r, chair_[it.index], it.index == 0 ? 1 : -1, col::rgb(150, 40, 46)); break;
            case 3: drawSideChair(r, audience_[it.index].pos, audienceDir_[it.index], col::rgb(60, 80, 130)); break;
        }
    }
    particles_.render(r);

    // ---- zoom into the board before the match ----
    if (phase_ == PH_ZOOM) {
        float e = easeInOut(clampf(zoomT_ / 0.6f, 0, 1));
        // CG TRANSFORM: scaling about the board centre (zoom-in), applied to every
        // vertex of the table, board and pieces.
        Vec2 pivot = P(0, 445, 54);
        Matrix3 m = Matrix3::scalingAbout(pivot.x, pivot.y, 1.0f + 2.6f * e, 1.0f + 2.6f * e) *
                    Matrix3::translation(0, -40 * e);
        drawTable(r, &m, time);
        int bar = (int)(70 * e);
        r.fillRect(0, 0, Renderer::W, bar, col::Black);
        r.fillRect(0, Renderer::H - bar, Renderer::W, Renderer::H, col::Black);
        if (bar > 30)
            r.text(600, Renderer::H - bar / 2, "LET THE MATCH BEGIN!", col::GoldLight, 30, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
        return;
    }

    drawHUD(r, time);
    dialogue_.render(r, time);
}

// ---------------------------------------------------------------------------
// --shot debug moments
// ---------------------------------------------------------------------------
void ChessRoomScene::debugSetup(const std::string& tag) {
    TournamentData& d = game_.data();
    if (tag == "afterdraw" || tag == "drawchoice") {
        d.result = chess::RESULT_DRAW;
        d.reason = tag == "afterdraw" ? chess::REASON_STALEMATE : chess::REASON_THREEFOLD;
        d.winnerIndex = -1;
        d.totalMoves = 58;
        d.matchFinished = true;
        d.resultAnnounced = false;
        onEnter();
    }
    if (tag == "choice" && !d.matchFinished) {
        d.result = chess::RESULT_WHITE_WINS; d.reason = chess::REASON_CHECKMATE;
        d.winnerIndex = 0; d.totalMoves = 37; d.matchFinished = true;
        onEnter();
    }
    if (tag == "briefing" || tag == "seats" || tag == "seated") {
        d.matchFinished = false;
        d.judgeBriefingDone = false;
        onEnter();
        rafi_.stop();
        rafi_.pos = Vec2(468, 384);
        rafi_.facing = FACE_RIGHT;
        p1_.pos = enterTarget_[0]; p2_.pos = enterTarget_[1];
        p1_.facing = p2_.facing = FACE_UP;
        if (tag == "briefing") {
            phase_ = PH_INTRO;
            std::vector<DialogueLine> L = briefingLines();
            L.erase(L.begin(), L.begin() + 4);     // jump to the rules explanation
            dialogue_.start(L, DLG_INTRO);
        } else {
            phase_ = PH_SEATS;
            rafi_.pos = Vec2(262, 372);
            rafi_.facing = FACE_DOWN;
            if (tag == "seats") {
                p1_.pos = Vec2(380, 498); p1_.facing = FACE_RIGHT;
                p2_.pos = Vec2(860, 470); p2_.facing = FACE_LEFT;
            } else {
                p1_.pos = chair_[0]; p1_.facing = FACE_RIGHT; p1_.setSitAmount(1);
                p2_.pos = chair_[1]; p2_.facing = FACE_LEFT; p2_.setSitAmount(1);
            }
        }
        updateScales();
    }
    if (tag == "zoom") {
        d.matchFinished = false;
        onEnter();
        p1_.pos = chair_[0]; p1_.facing = FACE_RIGHT; p1_.setSitAmount(1);
        p2_.pos = chair_[1]; p2_.facing = FACE_LEFT; p2_.setSitAmount(1);
        rafi_.stop(); rafi_.pos = Vec2(262, 372); rafi_.facing = FACE_DOWN;
        phase_ = PH_ZOOM;
        zoomT_ = 0;
        zoomRequested_ = true;     // stay in the room for the screenshot
        updateScales();
    }
    if (tag == "after" || tag == "afterdraw") {
        // jump straight to the announcement, at the "champion" / draw line
        phase_ = PH_ANNOUNCE;
        std::vector<DialogueLine> L = announceLines();
        L.erase(L.begin(), L.begin() + 1);
        dialogue_.start(L, DLG_ANNOUNCE);
    }
    if (tag == "choice" || tag == "drawchoice") {
        phase_ = PH_CHOICE;
        phaseTime_ = 0;
        d.resultAnnounced = true;
        judge_.pose = POSE_CLAP;
        rafi_.pose = POSE_CLAP;
        for (size_t i = 0; i < audience_.size(); ++i) audience_[i].pose = POSE_CLAP;
        if (!drawResult_) {
            Player& w = d.winnerIndex == 0 ? p1_ : p2_;
            Player& l = d.winnerIndex == 0 ? p2_ : p1_;
            w.standUp(); w.pos.y += 22; l.pose = POSE_CLAP;
        }
        // lay out the buttons for the first rendered frame
        if (!drawResult_) btnMain_.set(Renderer::W / 2 - 190, 596, 380, 54, "Proceed to Prize-Giving Ceremony", col::Gold);
        else {
            btnAlt_.set(Renderer::W / 2 - 250, 596, 220, 54, "Rematch", col::Accent);
            btnMain_.set(Renderer::W / 2 + 10, 596, 240, 54, "Joint Ceremony", col::Gold);
        }
    }
}
