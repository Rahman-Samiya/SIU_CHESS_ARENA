// ============================================================================
//  AwardScene.h - prize-giving ceremony on the auditorium stage
//  (state AWARD_CEREMONY).
//
//  Decisive result: Ms. Tahmina Akter walks in from the wing carrying the
//  trophy, calls the champion forward, the trophy is handed over (translation
//  animation from her hands to the winner's hands), the winner raises it while
//  everybody claps; confetti, fireworks and a "CONGRATULATIONS" banner.
//  Draw: both finalists come forward and each receives a "Certificate of
//  Excellence - Co-Finalist". No trophy winner is declared.
//  End: "Restart Tournament" / "Exit" buttons.
//  The ceremony is a scripted cutscene (no input needed until the buttons).
// ============================================================================
#pragma once
#include "core/Scene.h"
#include "gfx/Renderer.h"
#include "gfx/ParticleSystem.h"
#include "world/Player.h"
#include "world/NPC.h"
#include "ui/Widgets.h"
#include <vector>

class AwardScene : public Scene {
public:
    explicit AwardScene(Game& g);
    void onEnter();
    void update(float dt);
    void render(Renderer& r);
    void debugSetup(const std::string& tag);

private:
    enum Phase {
        PH_TEACHER_IN,   // teacher walks to the award position
        PH_SPEECH,       // opening words
        PH_CALL,         // finalist(s) called forward and walking
        PH_HANDOVER,     // trophy / certificate travelling to the receiver
        PH_TURN,         // short pause before the celebration
        PH_CELEBRATE     // trophy raised, confetti, banner, buttons
    };

    void buildBackground(Renderer& r);
    void setPhase(Phase p);
    void say(const std::string& text, float seconds);
    void startCelebration();
    void updateScales();
    void layoutButtons();

    void drawRostrum(Renderer& r) const;
    void drawGloryRays(Renderer& r) const;
    void drawBanner(Renderer& r) const;
    void drawBubble(Renderer& r) const;
    void drawEndPanel(Renderer& r);
    void drawAudienceHands(Renderer& r, float time) const;

    CachedImage bg_;
    bool bgBuilt_;
    ParticleSystem particles_;
    Player p1_, p2_;
    NPC teacher_, judge_, rafi_;
    Vec2 chair_[2];

    bool draw_;
    int winner_;              // 0/1, -1 for a draw
    Phase phase_;
    float phaseT_;            // time in the current phase
    float celebrateT_;
    float fxTimer_;
    int handIndex_;           // draw: which player receives the next certificate
    bool received_[2];
    Vec2 itemFrom_, itemTo_;  // hand-over path

    std::string bubbleText_;
    float bubbleTime_;
    Character* bubbleWho_;

    ui::Button btnRestart_, btnExit_;
    bool leaving_;
};
