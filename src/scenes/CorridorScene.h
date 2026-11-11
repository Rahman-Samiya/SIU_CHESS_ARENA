// ============================================================================
//  CorridorScene.h - VOLUNTEER_GUIDE state: Level 4 corridor of the academic
//  building. The student volunteer Rafi leads both players along a waypoint
//  path to the C Lab. He stops and waits (facing back, "Please keep up!")
//  whenever a player falls more than WAIT_DISTANCE behind, and continues when
//  both are close again. At the C Lab door: short line -> volunteerMet ->
//  CHESS_ROOM.
// ============================================================================
#pragma once
#include "core/Scene.h"
#include "gfx/Renderer.h"
#include "world/Player.h"
#include "world/NPC.h"
#include "world/CollisionManager.h"
#include "world/DialogueManager.h"
#include <string>
#include <vector>

class CorridorScene : public Scene {
public:
    explicit CorridorScene(Game& g);
    void onEnter();
    void update(float dt);
    void render(Renderer& r);
    void debugSetup(const std::string& tag);

private:
    enum Phase { INTRO, LEAD, ARRIVE_TALK, DONE };

    void buildBackground(Renderer& r);
    void buildCollision();
    void drawLabDoor(Renderer& r);
    void startArrival();
    std::string playerName(int i) const;
    std::vector<Vec2> guidePath() const;

    CachedImage bg_;
    Player p_[2];
    NPC rafi_;
    NPC students_[4];        // 0,1 walk around; 2,3 chat near Room 402
    CollisionManager cm_;
    DialogueManager dlg_;
    Phase phase_;
    float phaseTime_;
    float labDoor_;          // 0 closed .. 1 open
    float chatTimer_;
};
