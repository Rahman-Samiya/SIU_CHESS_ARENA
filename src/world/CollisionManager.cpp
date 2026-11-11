#include "world/CollisionManager.h"
#include "world/Character.h"
#include "gfx/Renderer.h"
#include "gfx/Color.h"
#include <cmath>

void CollisionManager::clear() {
    obstacles_.clear();
    tags_.clear();
}

void CollisionManager::addObstacle(const RectF& r, const std::string& tag) {
    obstacles_.push_back(r);
    tags_.push_back(tag);
}

// Circle vs AABB: clamp the circle center to the rectangle to find the
// closest point, then compare that distance with the radius.
bool CollisionManager::circleIntersectsRect(float cx, float cy, float rad, const RectF& r) {
    float nx = clampf(cx, r.x1, r.x2);
    float ny = clampf(cy, r.y1, r.y2);
    float dx = cx - nx, dy = cy - ny;
    return dx * dx + dy * dy < rad * rad;
}

bool CollisionManager::blocked(float x, float y, float radius) const {
    // Only the feet need to stay inside the walkable area; use a flattened
    // footprint (the ground is seen at an angle).
    if (x - radius < bounds_.x1 || x + radius > bounds_.x2 || y - radius * 0.4f < bounds_.y1 || y > bounds_.y2)
        return true;
    for (size_t i = 0; i < obstacles_.size(); ++i)
        if (circleIntersectsRect(x, y, radius * 0.7f, obstacles_[i])) return true;
    return false;
}

static bool hitsOther(const Character& c, float x, float y, const std::vector<Character*>& others) {
    for (size_t i = 0; i < others.size(); ++i) {
        const Character* o = others[i];
        if (o == &c || !o->visible) continue;
        float dx = x - o->pos.x, dy = (y - o->pos.y) * 2.0f;     // flattened ellipse footprint
        float minD = (c.radius() + o->radius()) * 0.8f;
        if (dx * dx + dy * dy < minD * minD) {
            // allow moving away if already overlapping
            float cdx = c.pos.x - o->pos.x, cdy = (c.pos.y - o->pos.y) * 2.0f;
            if (dx * dx + dy * dy < cdx * cdx + cdy * cdy) return true;
        }
    }
    return false;
}

void CollisionManager::move(Character& c, float dx, float dy, const std::vector<Character*>& others) const {
    float r = c.radius();
    float nx = c.pos.x + dx;
    if (!blocked(nx, c.pos.y, r) && !hitsOther(c, nx, c.pos.y, others)) c.pos.x = nx;
    float ny = c.pos.y + dy;
    if (!blocked(c.pos.x, ny, r) && !hitsOther(c, c.pos.x, ny, others)) c.pos.y = ny;
}

void CollisionManager::debugDraw(Renderer& r) const {
    r.rect((int)bounds_.x1, (int)bounds_.y1, (int)bounds_.x2, (int)bounds_.y2, col::Success, 2);
    for (size_t i = 0; i < obstacles_.size(); ++i) {
        const RectF& o = obstacles_[i];
        r.rect((int)o.x1, (int)o.y1, (int)o.x2, (int)o.y2, col::Danger, 2);
        r.line((int)o.x1, (int)o.y1, (int)o.x2, (int)o.y2, col::Danger, 1);
        if (!tags_[i].empty()) r.text((int)o.x1 + 3, (int)o.y1 + 2, tags_[i], col::Danger, 13);
    }
}
