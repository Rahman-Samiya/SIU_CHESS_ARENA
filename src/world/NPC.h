// ============================================================================
//  NPC.h - computer-controlled character with waypoint navigation.
//
//  The NPC walks along a list of waypoints at constant speed (seek
//  behaviour). Scenes can set `waiting` to make the NPC stop, e.g. the
//  volunteer waits when the players fall too far behind.
// ============================================================================
#pragma once
#include "world/Character.h"
#include <vector>

class NPC : public Character {
public:
    NPC();
    void setPath(const std::vector<Vec2>& waypoints, bool loop = false);
    void walkTo(const Vec2& target);
    void stop();
    // Moves toward the current waypoint; returns true while still travelling.
    bool updatePath(float dt);
    bool arrived() const { return path_.empty() || current_ >= path_.size(); }
    size_t waypointIndex() const { return current_; }
    size_t waypointCount() const { return path_.size(); }
    bool waiting;           // pause path following (e.g. waiting for players)
    Facing idleFacing;      // facing to use when the path is finished
    bool faceIdleWhenDone;
private:
    std::vector<Vec2> path_;
    size_t current_;
    bool loop_;
};

// Ready-made looks for the story NPCs.
Appearance femaleTeacherLook();
Appearance maleJudgeLook();
Appearance volunteerLook();
Appearance randomStudentLook(int seed);
