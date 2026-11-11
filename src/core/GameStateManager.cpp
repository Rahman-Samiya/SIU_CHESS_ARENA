#include "core/GameStateManager.h"
#include "core/Game.h"
#include "core/Scene.h"
#include "gfx/Renderer.h"
#include "gfx/Color.h"
#include "gfx/Transform2D.h"
#include <cmath>

static const float TRANSITION_TIME = 0.45f;   // seconds for each half

const char* stateName(GameState s) {
    static const char* names[] = {
        "MAIN_MENU", "INSTRUCTIONS", "CAMPUS", "INFORMATION_OFFICE", "REGISTRATION",
        "VOLUNTEER_GUIDE", "CHESS_ROOM", "CHESS_MATCH", "MATCH_RESULT", "AWARD_CEREMONY",
        "PAUSED", "GAME_OVER"
    };
    return (s >= 0 && s < STATE_COUNT) ? names[s] : "?";
}

GameStateManager::GameStateManager(Game& game)
    : game_(game), current_(MAIN_MENU), pending_(MAIN_MENU), pausedFrom_(MAIN_MENU), phase_(0), t_(0) {
    for (int i = 0; i < STATE_COUNT; ++i) scenes_[i] = 0;
}

GameStateManager::~GameStateManager() {
    for (int i = 0; i < STATE_COUNT; ++i) delete scenes_[i];
}

void GameStateManager::registerScene(GameState s, Scene* scene) {
    delete scenes_[s];
    scenes_[s] = scene;
}

// Transition guards: the conditions that must hold before a state is entered.
bool GameStateManager::canEnter(GameState next, std::string* whyNot) const {
    const TournamentData& d = game_.data();
    const char* reason = 0;
    switch (next) {
        case REGISTRATION:
            if (current_ != INFORMATION_OFFICE) reason = "Registration happens at the Information Office desk.";
            break;
        case VOLUNTEER_GUIDE:
            if (!d.registered) reason = "Both players must register first.";
            break;
        case CHESS_ROOM:
            if (!d.registered) reason = "Both players must register first.";
            else if (!d.volunteerMet) reason = "Follow the volunteer to the C Lab.";
            break;
        case CHESS_MATCH:
            if (!d.registered) reason = "Both players must register first.";
            else if (!d.judgeBriefingDone) reason = "The judge has not started the match yet.";
            break;
        case MATCH_RESULT:
            if (!d.matchFinished) reason = "The match is not finished.";
            break;
        case AWARD_CEREMONY:
            if (!d.matchFinished || !d.resultAnnounced) reason = "The judge must announce the result first.";
            break;
        default:
            break;
    }
    if (reason && whyNot) *whyNot = reason;
    return reason == 0 && scenes_[next] != 0;
}

bool GameStateManager::changeState(GameState next) {
    if (phase_ != 0) return false;
    std::string why;
    if (!canEnter(next, &why)) {
        if (!why.empty()) game_.showToast(why, col::Warning);
        return false;
    }
    pending_ = next;
    phase_ = 1;
    t_ = 0;
    return true;
}

void GameStateManager::switchNow(GameState next) {
    if (scenes_[current_] && current_ != PAUSED) scenes_[current_]->onExit();
    if (current_ == PAUSED && scenes_[pausedFrom_]) scenes_[pausedFrom_]->onExit();
    current_ = next;
    if (scenes_[current_]) scenes_[current_]->onEnter();
    game_.input().consume();
}

void GameStateManager::forceState(GameState next) {
    phase_ = 0;
    switchNow(next);
}

void GameStateManager::pause() {
    if (phase_ != 0 || current_ == PAUSED || !scenes_[current_] || !scenes_[current_]->pausable()) return;
    pausedFrom_ = current_;
    current_ = PAUSED;
    if (scenes_[PAUSED]) scenes_[PAUSED]->onEnter();
    game_.input().consume();
}

void GameStateManager::resume() {
    if (current_ != PAUSED) return;
    current_ = pausedFrom_;
    game_.input().consume();
}

void GameStateManager::update(float dt) {
    if (phase_ == 1) {
        t_ += dt;
        if (t_ >= TRANSITION_TIME) {
            switchNow(pending_);
            phase_ = 2;
            t_ = 0;
        }
        return;                      // old scene is frozen while being covered
    }
    if (phase_ == 2) {
        t_ += dt;
        if (t_ >= TRANSITION_TIME) phase_ = 0;
    }
    if (scenes_[current_]) scenes_[current_]->update(dt);
}

void GameStateManager::render(Renderer& r) {
    if (scenes_[current_]) scenes_[current_]->render(r);
    if (phase_ == 1) renderTransition(r, easeInOut(t_ / TRANSITION_TIME));
    else if (phase_ == 2) renderTransition(r, 1.0f - easeInOut(t_ / TRANSITION_TIME));
}

// Draws a square rotated by 45 degrees + coverage * 90 degrees and scaled from
// the screen center. coverage = 1 hides the whole screen.
void GameStateManager::renderTransition(Renderer& r, float coverage) {
    if (coverage <= 0.001f) return;
    const float cx = Renderer::W / 2.0f, cy = Renderer::H / 2.0f;
    const float full = std::sqrt(cx * cx + cy * cy) * 1.45f;   // enough to cover corners
    std::vector<Vec2> sq(4);
    sq[0] = Vec2(-1, -1); sq[1] = Vec2(1, -1); sq[2] = Vec2(1, 1); sq[3] = Vec2(-1, 1);
    float s = full * coverage;
    Matrix3 m = Matrix3::translation(cx, cy) * Matrix3::rotation(0.785f + coverage * 1.57f) * Matrix3::scaling(s, s);
    std::vector<Vec2> outer = sq;
    m.applyTo(outer);
    r.fillPolygon(outer, col::PanelDark, col::Gold, 4);
    // inner gold accent diamond
    if (coverage > 0.2f) {
        std::vector<Vec2> inner = sq;
        Matrix3 m2 = Matrix3::translation(cx, cy) * Matrix3::rotation(0.785f - coverage * 1.57f) *
                     Matrix3::scaling(s * 0.08f, s * 0.08f);
        m2.applyTo(inner);
        r.polygon(inner, col::Gold, 2);
    }
}
