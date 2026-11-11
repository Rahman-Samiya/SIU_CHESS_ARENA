#include "world/NPC.h"
#include "gfx/Color.h"
#include <cmath>

NPC::NPC() : waiting(false), idleFacing(FACE_DOWN), faceIdleWhenDone(false), current_(0), loop_(false) {
    speed = 120.0f;
    labelColor = col::rgb(90, 100, 120);
}

void NPC::setPath(const std::vector<Vec2>& waypoints, bool loop) {
    path_ = waypoints;
    current_ = 0;
    loop_ = loop;
}

void NPC::walkTo(const Vec2& target) {
    std::vector<Vec2> p(1, target);
    setPath(p, false);
}

void NPC::stop() {
    path_.clear();
    current_ = 0;
    moving = false;
}

bool NPC::updatePath(float dt) {
    moving = false;
    if (!waiting && current_ < path_.size()) {
        Vec2 target = path_[current_];
        Vec2 d = target - pos;
        float dist = d.length();
        float step = speed * scale * dt;
        if (dist <= step) {
            pos = target;
            ++current_;
            if (current_ >= path_.size() && loop_) current_ = 0;
        } else {
            Vec2 dir = d * (1.0f / dist);
            pos = pos + dir * step;
            moving = true;
            if (std::fabs(dir.x) > std::fabs(dir.y)) facing = dir.x > 0 ? FACE_RIGHT : FACE_LEFT;
            else facing = dir.y > 0 ? FACE_DOWN : FACE_UP;
        }
    }
    if (!moving && arrived() && faceIdleWhenDone) facing = idleFacing;
    update(dt);
    return !arrived();
}

Appearance femaleTeacherLook() {
    Appearance a;
    a.female = true;
    a.skin = col::rgb(210, 158, 118);
    a.shirt = col::rgb(30, 120, 110);         // kameez
    a.pants = col::rgb(240, 230, 210);
    a.hijab = true;
    a.hijabColor = col::rgb(120, 40, 70);
    a.dupatta = true;
    a.dupattaColor = col::rgb(240, 200, 90);
    a.glasses = true;
    a.shoes = col::rgb(90, 50, 40);
    return a;
}

Appearance maleJudgeLook() {
    Appearance a;
    a.skin = col::rgb(190, 140, 100);
    a.hair = col::rgb(90, 90, 95);            // grey hair
    a.shirt = col::rgb(235, 240, 250);
    a.blazer = true;
    a.blazerColor = col::rgb(35, 40, 62);
    a.tie = true;
    a.tieColor = col::rgb(150, 25, 40);
    a.glasses = true;
    a.beard = true;
    a.pants = col::rgb(35, 40, 62);
    return a;
}

Appearance volunteerLook() {
    Appearance a;
    a.skin = col::rgb(200, 145, 105);
    a.hair = col::rgb(20, 18, 16);
    a.shirt = col::rgb(240, 240, 240);
    a.vest = true;
    a.vestColor = col::rgb(255, 140, 20);
    a.pants = col::rgb(50, 60, 90);
    a.badgeColor = col::rgb(0, 112, 74);
    return a;
}

Appearance randomStudentLook(int seed) {
    static const int shirts[] = { col::rgb(90, 160, 90), col::rgb(220, 180, 60), col::rgb(150, 90, 200),
                                  col::rgb(70, 170, 200), col::rgb(230, 120, 80), col::rgb(240, 240, 240),
                                  col::rgb(110, 110, 130), col::rgb(200, 90, 140) };
    static const int skins[] = { col::rgb(205, 150, 110), col::rgb(185, 135, 95), col::rgb(225, 175, 135), col::rgb(170, 120, 85) };
    Appearance a;
    a.shirt = shirts[seed % 8];
    a.skin = skins[(seed / 2) % 4];
    a.pants = (seed % 3 == 0) ? col::rgb(40, 60, 110) : col::rgb(50, 50, 60);
    a.female = (seed % 2 == 1);
    if (a.female) {
        a.longHair = (seed % 4 == 1);
        a.hijab = !a.longHair;
        a.hijabColor = shirts[(seed + 3) % 8];
        a.dupatta = true;
        a.dupattaColor = shirts[(seed + 5) % 8];
    }
    a.glasses = (seed % 5 == 2);
    return a;
}
