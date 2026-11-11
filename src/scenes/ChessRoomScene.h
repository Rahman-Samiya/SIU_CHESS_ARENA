// ============================================================================
//  ChessRoomScene.h - the C Lab (state CHESS_ROOM).
//
//  Mode A (before the match): the volunteer Rafi brings both finalists in,
//  introduces them to the Chief Arbiter Mr. Kamal Uddin, the judge explains
//  the tournament rules, the players take their seats at the competition
//  table and the judge starts the match (zoom into the board -> CHESS_MATCH).
//
//  Mode B (after the match): the players are still seated, the judge
//  announces the result (winner + reason, or the draw explanation), the
//  audience applauds, and the players continue to the prize-giving ceremony
//  (or, after a draw, choose a rematch / joint ceremony).
// ============================================================================
#pragma once
#include "core/Scene.h"
#include "gfx/Renderer.h"
#include "gfx/ParticleSystem.h"
#include "world/Player.h"
#include "world/NPC.h"
#include "world/CollisionManager.h"
#include "world/DialogueManager.h"
#include "ui/Widgets.h"
#include <vector>

class ChessRoomScene : public Scene {
public:
    explicit ChessRoomScene(Game& g);
    void onEnter();
    void update(float dt);
    void render(Renderer& r);
    void debugSetup(const std::string& tag);

private:
    enum Phase {
        PH_ENTER,          // players + volunteer walk in from the door
        PH_INTRO,          // volunteer introduces players, judge briefing (dialogue)
        PH_SEATS,          // players control: take your seats
        PH_READY,          // judge: "Players ready? ... Let the match begin!"
        PH_ZOOM,           // zoom into the board, then CHESS_MATCH
        PH_ANNOUNCE_WAIT,  // mode B: short pause before the announcement
        PH_ANNOUNCE,       // mode B: judge announces the result
        PH_CHOICE          // mode B: proceed / rematch / joint ceremony
    };
    enum { DLG_INTRO = 1, DLG_READY = 2, DLG_ANNOUNCE = 3 };

    void setupCommon();
    void setupModeA();
    void setupModeB();
    void buildBackground(Renderer& r);
    void buildCollision();
    std::vector<DialogueLine> briefingLines();
    std::vector<DialogueLine> readyLines();
    std::vector<DialogueLine> announceLines();

    void updateEnter(float dt);
    void updateSeats(float dt);
    void updateChoice(float dt);
    void updateNPCs(float dt);
    void updateScales();
    bool nearChair(int i) const;

    void drawTable(Renderer& r, const Matrix3* m, float time) const;
    void drawFans(Renderer& r, float time) const;
    void drawSeatMarkers(Renderer& r, float time) const;
    void drawHUD(Renderer& r, float time);

    CachedImage bg_;
    bool bgBuilt_;
    CollisionManager collision_;
    DialogueManager dialogue_;
    ParticleSystem particles_;

    Player p1_, p2_;
    NPC judge_, rafi_;
    std::vector<NPC> audience_;
    std::vector<int> audienceDir_;        // chair direction for seated audience (0 = standing)

    Vec2 chair_[2];                        // seat positions (feet) of the two players
    Vec2 enterTarget_[2];
    Phase phase_;
    bool afterMatch_;
    bool drawResult_;
    float phaseTime_;
    float zoomT_;
    bool zoomRequested_;
    float fanAngle_;
    ui::Button btnMain_, btnAlt_;
};
