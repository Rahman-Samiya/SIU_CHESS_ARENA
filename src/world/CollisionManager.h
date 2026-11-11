// ============================================================================
//  CollisionManager.h - ground-plane collision detection.
//
//  Characters are treated as circles at their feet; walls, desks, trees and
//  buildings are axis-aligned rectangles (AABB) on the ground. Movement is
//  resolved one axis at a time (move X, test, undo if blocked; then Y), which
//  lets characters slide along walls instead of sticking to them.
// ============================================================================
#pragma once
#include "gfx/Transform2D.h"
#include <vector>
#include <string>

class Character;
class Renderer;

struct RectF {
    float x1, y1, x2, y2;
    RectF() : x1(0), y1(0), x2(0), y2(0) {}
    RectF(float a, float b, float c, float d) : x1(a), y1(b), x2(c), y2(d) {}
    bool contains(float x, float y) const { return x >= x1 && x <= x2 && y >= y1 && y <= y2; }
};

class CollisionManager {
public:
    void clear();
    void setBounds(const RectF& walkable) { bounds_ = walkable; }
    void addObstacle(const RectF& r, const std::string& tag = "");
    const RectF& bounds() const { return bounds_; }

    // True if a circle (x, y, radius) overlaps an obstacle or leaves bounds.
    bool blocked(float x, float y, float radius) const;
    // Moves c by (dx, dy) with axis-separated collision response. `others`
    // are other characters that must not be walked through.
    void move(Character& c, float dx, float dy, const std::vector<Character*>& others) const;
    void debugDraw(Renderer& r) const;

    static bool circleIntersectsRect(float cx, float cy, float rad, const RectF& r);

private:
    RectF bounds_;
    std::vector<RectF> obstacles_;
    std::vector<std::string> tags_;
};
