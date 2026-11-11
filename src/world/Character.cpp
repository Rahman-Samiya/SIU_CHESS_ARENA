#include "world/Character.h"
#include "gfx/Renderer.h"
#include "gfx/Color.h"
#include "ui/Widgets.h"
#include <cmath>
#include <algorithm>

Appearance::Appearance()
    : skin(col::rgb(214, 160, 120)), hair(col::rgb(30, 22, 18)), shirt(col::rgb(240, 240, 245)),
      pants(col::rgb(40, 48, 70)), shoes(col::rgb(30, 26, 24)), female(false), longHair(false),
      hijab(false), hijabColor(col::rgb(90, 60, 120)), dupatta(false), dupattaColor(col::rgb(230, 120, 150)),
      glasses(false), tie(false), tieColor(col::rgb(160, 30, 40)), blazer(false),
      blazerColor(col::rgb(40, 44, 60)), beard(false), vest(false), vestColor(col::rgb(255, 140, 0)),
      badgeColor(-1) {}

Character::Character()
    : facing(FACE_DOWN), pose(POSE_STAND), labelColor(col::Accent), showLabel(true), visible(true),
      moving(false), talking(false), scale(1.0f), speed(170.0f), walkPhase(0), poseTime(0),
      seatHeight(16.0f), sitTarget_(false), sitAmount_(0) {}

void Character::update(float dt) {
    if (moving) walkPhase += dt * 9.0f;
    else {
        // Ease the legs back to the neutral position when stopping.
        float target = std::floor(walkPhase / 3.14159f + 0.5f) * 3.14159f;
        walkPhase += (target - walkPhase) * std::min(1.0f, dt * 12.0f);
    }
    poseTime += dt;
    float goal = sitTarget_ ? 1.0f : 0.0f;
    float step = dt * 2.2f;
    if (sitAmount_ < goal) sitAmount_ = std::min(goal, sitAmount_ + step);
    else if (sitAmount_ > goal) sitAmount_ = std::max(goal, sitAmount_ - step);
}

void Character::faceTowards(const Vec2& t) {
    Vec2 d = t - pos;
    if (std::fabs(d.x) > std::fabs(d.y) * 1.2f) facing = d.x > 0 ? FACE_RIGHT : FACE_LEFT;
    else facing = d.y > 0 ? FACE_DOWN : FACE_UP;
}

float Character::depthScale(float y, float yFar, float yNear, float sFar, float sNear) {
    float t = clampf((y - yFar) / (yNear - yFar), 0, 1);
    return sFar + (sNear - sFar) * t;
}

Vec2 Character::headTop() const {
    float u = scale;
    return Vec2(pos.x, pos.y + (-124.0f + sitAmount_ * seatHeight) * u);
}

Vec2 Character::handPosition() const {
    float u = scale;
    float dir = facing == FACE_LEFT ? -1.0f : 1.0f;
    float shoulderY = pos.y + (-82.0f + sitAmount_ * seatHeight) * u;
    if (facing == FACE_LEFT || facing == FACE_RIGHT) return Vec2(pos.x + 22 * u * dir, shoulderY + 14 * u);
    return Vec2(pos.x, shoulderY + 16 * u);
}

void Character::render(Renderer& r, float time) const {
    if (!visible) return;
    float u = scale;
    // soft ground shadow
    r.fillEllipse((int)pos.x, (int)pos.y, (int)(17 * u), (int)(5 * u), col::rgb(40, 40, 40));
    switch (facing) {
        case FACE_DOWN:  drawFront(r, time, false); break;
        case FACE_UP:    drawFront(r, time, true); break;
        case FACE_RIGHT: drawSide(r, time, 1); break;
        case FACE_LEFT:  drawSide(r, time, -1); break;
    }
    if (showLabel && !name.empty()) {
        Vec2 h = headTop();
        ui::nameTag(r, (int)h.x, (int)h.y - 4, name, labelColor, 14);
    }
}

// ---------------------------------------------------------------------------
// Front / back view
// ---------------------------------------------------------------------------
void Character::drawFront(Renderer& r, float time, bool back) const {
    const Appearance& L = look;
    float u = scale, x = pos.x, a = sitAmount_;
    float bob = moving ? -std::fabs(std::sin(walkPhase)) * 2.5f * u : 0;
    float hipY = pos.y - 44 * u + a * seatHeight * u + bob;
    float shoulderY = hipY - 38 * u;
    float s = std::sin(walkPhase);

    // ---- legs ----
    float liftL = moving ? std::max(0.0f, s) * 6 * u : 0;
    float liftR = moving ? std::max(0.0f, -s) * 6 * u : 0;
    for (int side = -1; side <= 1; side += 2) {
        Vec2 hip(x + side * 7 * u, hipY);
        Vec2 foot(x + side * (7 + 2 * a) * u, pos.y - (side < 0 ? liftL : liftR));
        Vec2 kneeStand((hip.x + foot.x) / 2, (hip.y + foot.y) / 2);
        Vec2 kneeSit(x + side * 9 * u, hipY + 7 * u);
        Vec2 knee(lerpf(kneeStand.x, kneeSit.x, a), lerpf(kneeStand.y, kneeSit.y, a));
        r.limb(hip, knee, 11 * u, L.pants);
        r.limb(knee, foot, 9.5f * u, L.pants);
        r.fillEllipse((int)foot.x, (int)(foot.y - 1 * u), (int)(6 * u), (int)(3.5f * u), L.shoes);
    }

    // ---- torso ----
    int top = L.vest ? L.vestColor : L.shirt;
    float tunicLen = L.female ? lerpf(24.0f, 8.0f, a) : 3.0f;
    std::vector<Vec2> torso(6);
    torso[0] = Vec2(x - 11 * u, shoulderY - 1 * u);
    torso[1] = Vec2(x + 11 * u, shoulderY - 1 * u);
    torso[2] = Vec2(x + 16 * u, shoulderY + 5 * u);
    torso[3] = Vec2(x + (L.female ? 17 : 12.5f) * u, hipY + tunicLen * u);
    torso[4] = Vec2(x - (L.female ? 17 : 12.5f) * u, hipY + tunicLen * u);
    torso[5] = Vec2(x - 16 * u, shoulderY + 5 * u);
    r.fillPolygon(torso, L.shirt, col::shade(L.shirt, 0.7f));
    if (L.female) {   // kameez hem decoration
        r.line((int)(x - 16 * u), (int)(hipY + (tunicLen - 3) * u), (int)(x + 16 * u), (int)(hipY + (tunicLen - 3) * u),
               col::shade(L.shirt, 0.75f), std::max(1, (int)(2 * u)));
    } else {
        r.fillRect((int)(x - 12.5f * u), (int)(hipY - 1 * u), (int)(x + 12.5f * u), (int)(hipY + 2 * u), col::rgb(35, 30, 28));
    }
    if (L.blazer) {
        for (int side = -1; side <= 1; side += 2) {
            std::vector<Vec2> half(5);
            half[0] = Vec2(x + side * 4 * u, shoulderY - 1 * u);
            half[1] = Vec2(x + side * 11 * u, shoulderY - 1 * u);
            half[2] = Vec2(x + side * 16 * u, shoulderY + 5 * u);
            half[3] = Vec2(x + side * 13 * u, hipY + 6 * u);
            half[4] = Vec2(x + side * (back ? 0.0f : 2.0f) * u, hipY + 6 * u);
            if (!back) half[0] = Vec2(x + side * 4 * u, shoulderY - 1 * u);
            r.fillPolygon(half, L.blazerColor, col::shade(L.blazerColor, 0.6f));
        }
        if (!back) {
            // V-neck opening shows shirt + lapels
            std::vector<Vec2> v(3);
            v[0] = Vec2(x - 5 * u, shoulderY - 1 * u); v[1] = Vec2(x + 5 * u, shoulderY - 1 * u); v[2] = Vec2(x, shoulderY + 18 * u);
            r.fillPolygon(v, L.shirt);
            r.line((int)(x - 5 * u), (int)(shoulderY), (int)(x - 1 * u), (int)(shoulderY + 19 * u), col::shade(L.blazerColor, 1.6f), 1);
            r.line((int)(x + 5 * u), (int)(shoulderY), (int)(x + 1 * u), (int)(shoulderY + 19 * u), col::shade(L.blazerColor, 1.6f), 1);
            r.fillCircle((int)(x + 2 * u), (int)(shoulderY + 24 * u), std::max(1, (int)(1.3f * u)), col::GoldLight);
        }
    }
    if (L.vest) {
        for (int side = -1; side <= 1; side += 2) {
            std::vector<Vec2> half(4);
            half[0] = Vec2(x + side * 5 * u, shoulderY);
            half[1] = Vec2(x + side * 13 * u, shoulderY + 1 * u);
            half[2] = Vec2(x + side * 12.5f * u, hipY + 2 * u);
            half[3] = Vec2(x + side * (back ? 0.0f : 4.0f) * u, hipY + 2 * u);
            r.fillPolygon(half, top, col::shade(top, 0.7f));
            // reflective stripe
            r.line((int)(x + side * 5 * u), (int)(shoulderY + 22 * u), (int)(x + side * 12.5f * u), (int)(shoulderY + 22 * u),
                   col::rgb(230, 230, 210), std::max(1, (int)(2 * u)));
        }
    }
    if (!back && L.tie) {
        std::vector<Vec2> tie(5);
        tie[0] = Vec2(x - 2 * u, shoulderY + 1 * u); tie[1] = Vec2(x + 2 * u, shoulderY + 1 * u);
        tie[2] = Vec2(x + 3 * u, shoulderY + 20 * u); tie[3] = Vec2(x, shoulderY + 24 * u); tie[4] = Vec2(x - 3 * u, shoulderY + 20 * u);
        r.fillPolygon(tie, L.tieColor);
    }
    if (!back && L.badgeColor >= 0) {
        r.line((int)(x - 6 * u), (int)(shoulderY), (int)(x - 3 * u), (int)(shoulderY + 16 * u), L.badgeColor, 1);
        r.line((int)(x + 6 * u), (int)(shoulderY), (int)(x + 3 * u), (int)(shoulderY + 16 * u), L.badgeColor, 1);
        r.fillRect((int)(x - 5 * u), (int)(shoulderY + 15 * u), (int)(x + 5 * u), (int)(shoulderY + 25 * u), col::White);
        r.fillRect((int)(x - 5 * u), (int)(shoulderY + 15 * u), (int)(x + 5 * u), (int)(shoulderY + 18 * u), L.badgeColor);
    }
    if (L.dupatta) {
        for (int side = -1; side <= 1; side += 2) {
            std::vector<Vec2> band(4);
            band[0] = Vec2(x + side * 6 * u, shoulderY - 2 * u);
            band[1] = Vec2(x + side * 15 * u, shoulderY + 2 * u);
            band[2] = Vec2(x + side * 13 * u, shoulderY + 30 * u);
            band[3] = Vec2(x + side * 7 * u, shoulderY + 28 * u);
            r.fillPolygon(band, L.dupattaColor, col::shade(L.dupattaColor, 0.75f));
        }
    }

    // ---- arms (pose dependent) ----
    int sleeve = L.blazer ? L.blazerColor : L.shirt;
    for (int side = -1; side <= 1; side += 2) {
        Vec2 sh(x + side * 15 * u, shoulderY + 5 * u);
        float swing = moving ? s * side * 3 * u : 0;
        Vec2 hand(x + side * 18 * u, hipY + 2 * u + swing);
        Vec2 elbow(x + side * 18 * u, (sh.y + hand.y) / 2);
        if (a > 0.5f) hand = Vec2(x + side * 11 * u, hipY + 2 * u);       // hands on lap / table
        switch (pose) {
            case POSE_WAVE:
                if (side == 1) {
                    elbow = Vec2(x + 25 * u, shoulderY - 2 * u);
                    hand = Vec2(x + 26 * u + std::sin(poseTime * 10) * 6 * u, shoulderY - 20 * u);
                }
                break;
            case POSE_CLAP: {
                float c = std::fabs(std::sin(poseTime * 9));
                hand = Vec2(x + side * (2 + c * 8) * u, shoulderY + 17 * u);
                elbow = Vec2(x + side * 20 * u, shoulderY + 16 * u);
                break;
            }
            case POSE_HOLD_TROPHY:
            case POSE_GIVE:
                hand = Vec2(x + side * 7 * u, shoulderY + 18 * u);
                elbow = Vec2(x + side * 19 * u, shoulderY + 18 * u);
                break;
            case POSE_RAISE_TROPHY:
                hand = Vec2(x + side * 7 * u, shoulderY - 42 * u);
                elbow = Vec2(x + side * 19 * u, shoulderY - 18 * u);
                break;
            case POSE_POINT:
                if (side == 1) { elbow = Vec2(x + 26 * u, shoulderY + 6 * u); hand = Vec2(x + 38 * u, shoulderY + 4 * u); }
                break;
            default:
                if (talking && side == 1) {
                    hand = Vec2(x + 16 * u, shoulderY + 20 * u + std::sin(time * 6) * 3 * u);
                    elbow = Vec2(x + 21 * u, shoulderY + 20 * u);
                }
                break;
        }
        r.limb(sh, elbow, 7.5f * u, sleeve);
        r.limb(elbow, hand, 6.5f * u, sleeve);
        r.fillCircle((int)hand.x, (int)hand.y, std::max(2, (int)(3.6f * u)), L.skin);
    }

    // ---- head ----
    Vec2 head(x, shoulderY - 14 * u);
    drawHead(r, head, u, back ? 1 : 0, time);

    if (pose == POSE_HOLD_TROPHY || pose == POSE_RAISE_TROPHY) {
        float hy = pose == POSE_RAISE_TROPHY ? shoulderY - 42 * u : shoulderY + 18 * u;
        drawHeldTrophy(r, Vec2(x - 7 * u, hy), Vec2(x + 7 * u, hy), u, time);
    }
}

// ---------------------------------------------------------------------------
// Side view (dir = +1 facing right, -1 facing left)
// ---------------------------------------------------------------------------
void Character::drawSide(Renderer& r, float time, int dir) const {
    const Appearance& L = look;
    float u = scale, x = pos.x, a = sitAmount_;
    float bob = moving ? -std::fabs(std::sin(walkPhase)) * 2.5f * u : 0;
    float hipY = pos.y - 44 * u + a * seatHeight * u + bob;
    float shoulderY = hipY - 38 * u;
    float s = std::sin(walkPhase);
    float d = (float)dir;
    int sleeve = L.blazer ? L.blazerColor : L.shirt;

    // legs: index 0 = far leg (darker), 1 = near leg
    for (int k = 0; k < 2; ++k) {
        float sw = (k == 0 ? -s : s) * 12 * u * (moving ? 1.0f : 0.0f);
        Vec2 hip(x, hipY);
        Vec2 footStand(x + sw * d, pos.y - (moving ? std::max(0.0f, (k == 0 ? -1 : 1) * std::cos(walkPhase)) * 4 * u : 0));
        Vec2 kneeStand((hip.x + footStand.x) / 2 + 3 * u * d, (hip.y + footStand.y) / 2);
        Vec2 kneeSit(x + 18 * u * d, hipY);
        Vec2 footSit(x + (20 + k * 2) * u * d, pos.y);
        Vec2 knee(lerpf(kneeStand.x, kneeSit.x, a), lerpf(kneeStand.y, kneeSit.y, a));
        Vec2 foot(lerpf(footStand.x, footSit.x, a), lerpf(footStand.y, footSit.y, a));
        int pc = k == 0 ? col::shade(L.pants, 0.78f) : L.pants;
        r.limb(hip, knee, 11 * u, pc);
        r.limb(knee, foot, 9.5f * u, pc);
        r.fillEllipse((int)(foot.x + 3 * u * d), (int)(foot.y - 1 * u), (int)(7 * u), (int)(3.5f * u), L.shoes);
    }

    // far arm (behind torso)
    Vec2 sh(x + 1 * u * d, shoulderY + 5 * u);
    {
        Vec2 hand(x - s * 9 * u * d * (moving ? 1 : 0), hipY + 1 * u);
        if (a > 0.5f) hand = Vec2(x + 14 * u * d, hipY - 2 * u);
        if (pose == POSE_HOLD_TROPHY || pose == POSE_GIVE || pose == POSE_CLAP) hand = Vec2(x + 18 * u * d, shoulderY + 16 * u);
        if (pose == POSE_RAISE_TROPHY) hand = Vec2(x + 6 * u * d, shoulderY - 40 * u);
        Vec2 elbow((sh.x + hand.x) / 2 - 2 * u * d, (sh.y + hand.y) / 2 + 2 * u);
        r.limb(sh, elbow, 7 * u, col::shade(sleeve, 0.75f));
        r.limb(elbow, hand, 6 * u, col::shade(sleeve, 0.75f));
        r.fillCircle((int)hand.x, (int)hand.y, std::max(2, (int)(3.4f * u)), col::shade(L.skin, 0.85f));
    }

    // torso
    float tunicLen = L.female ? lerpf(24.0f, 6.0f, a) : 3.0f;
    std::vector<Vec2> torso(5);
    torso[0] = Vec2(x - 7 * u * d, shoulderY);
    torso[1] = Vec2(x + 7 * u * d, shoulderY);
    torso[2] = Vec2(x + 9 * u * d, shoulderY + 14 * u);
    torso[3] = Vec2(x + (L.female ? lerpf(11.0f, 20.0f, a) : 7.5f) * u * d, hipY + tunicLen * u);
    torso[4] = Vec2(x - (L.female ? 10.0f : 7.5f) * u * d, hipY + tunicLen * u);
    int bodyColor = L.blazer ? L.blazerColor : (L.vest ? L.vestColor : L.shirt);
    r.fillPolygon(torso, bodyColor, col::shade(bodyColor, 0.65f));
    if (L.blazer) {
        std::vector<Vec2> front(3);
        front[0] = Vec2(x + 5 * u * d, shoulderY); front[1] = Vec2(x + 8 * u * d, shoulderY); front[2] = Vec2(x + 8 * u * d, shoulderY + 14 * u);
        r.fillPolygon(front, L.shirt);
    }
    if (L.dupatta) {
        std::vector<Vec2> band(4);
        band[0] = Vec2(x - 6 * u * d, shoulderY - 1 * u); band[1] = Vec2(x + 3 * u * d, shoulderY - 1 * u);
        band[2] = Vec2(x - 3 * u * d, shoulderY + 30 * u); band[3] = Vec2(x - 9 * u * d, shoulderY + 26 * u);
        r.fillPolygon(band, L.dupattaColor, col::shade(L.dupattaColor, 0.75f));
    }
    if (!L.female) r.fillRect((int)std::min(x - 7.5f * u * d, x + 7.5f * u * d), (int)(hipY - 1 * u),
                              (int)std::max(x - 7.5f * u * d, x + 7.5f * u * d), (int)(hipY + 2 * u), col::rgb(35, 30, 28));

    // near arm
    {
        Vec2 hand(x + s * 9 * u * d * (moving ? 1 : 0), hipY + 1 * u);
        Vec2 elbow;
        bool customElbow = false;
        if (a > 0.5f) hand = Vec2(x + 16 * u * d, hipY - 3 * u);
        switch (pose) {
            case POSE_GIVE: case POSE_POINT: case POSE_HOLD_TROPHY:
                elbow = Vec2(x + 9 * u * d, shoulderY + 18 * u); hand = Vec2(x + 22 * u * d, shoulderY + 14 * u); customElbow = true; break;
            case POSE_CLAP:
                elbow = Vec2(x + 8 * u * d, shoulderY + 20 * u);
                hand = Vec2(x + (14 + std::fabs(std::sin(poseTime * 9)) * 6) * u * d, shoulderY + 14 * u); customElbow = true; break;
            case POSE_RAISE_TROPHY:
                elbow = Vec2(x + 8 * u * d, shoulderY - 16 * u); hand = Vec2(x + 6 * u * d, shoulderY - 40 * u); customElbow = true; break;
            case POSE_WAVE:
                elbow = Vec2(x + 10 * u * d, shoulderY - 4 * u);
                hand = Vec2(x + (12 + std::sin(poseTime * 10) * 5) * u * d, shoulderY - 22 * u); customElbow = true; break;
            default:
                if (talking) { hand = Vec2(x + 16 * u * d, shoulderY + 16 * u + std::sin(time * 6) * 3 * u); }
                break;
        }
        if (!customElbow) elbow = Vec2((sh.x + hand.x) / 2 - 1 * u * d, (sh.y + hand.y) / 2 + 2 * u);
        r.limb(sh, elbow, 7.5f * u, sleeve);
        r.limb(elbow, hand, 6.5f * u, sleeve);
        r.fillCircle((int)hand.x, (int)hand.y, std::max(2, (int)(3.6f * u)), L.skin);
        if (pose == POSE_HOLD_TROPHY || pose == POSE_RAISE_TROPHY)
            drawHeldTrophy(r, hand, hand, u, time);
    }

    Vec2 head(x + 1 * u * d, shoulderY - 14 * u);
    drawHead(r, head, u, dir > 0 ? 2 : 3, time);
}

// ---------------------------------------------------------------------------
// Head: neck, hair, hijab, face features and glasses.
// ---------------------------------------------------------------------------
void Character::drawHead(Renderer& r, Vec2 c, float u, int view, float time) const {
    const Appearance& L = look;
    int cx = (int)c.x, cy = (int)c.y;
    int R = std::max(4, (int)(12 * u));
    float d = view == 3 ? -1.0f : 1.0f;
    bool side = view >= 2;

    // neck
    r.fillRect((int)(c.x - 4 * u), (int)(c.y + 8 * u), (int)(c.x + 4 * u), (int)(c.y + 15 * u), col::shade(L.skin, 0.88f));

    if (L.hijab) {
        // hijab: a large wrap around the head with a drape to the shoulders
        std::vector<Vec2> drape(4);
        drape[0] = Vec2(c.x - 14 * u, c.y + 2 * u); drape[1] = Vec2(c.x + 14 * u, c.y + 2 * u);
        drape[2] = Vec2(c.x + 18 * u, c.y + 22 * u); drape[3] = Vec2(c.x - 18 * u, c.y + 22 * u);
        r.fillPolygon(drape, L.hijabColor, col::shade(L.hijabColor, 0.7f));
        r.fillEllipse(cx, cy - (int)(1 * u), (int)(15 * u), (int)(16 * u), L.hijabColor);
        if (view == 1) return;
        if (side) r.fillEllipse((int)(c.x + 5 * u * d), cy + (int)(1 * u), (int)(7.5f * u), (int)(10 * u), L.skin);
        else r.fillEllipse(cx, cy + (int)(1 * u), (int)(9.5f * u), (int)(11 * u), L.skin);
    } else {
        if (L.longHair && view != 1) {
            if (side) {
                r.fillEllipse((int)(c.x - 5 * u * d), (int)(c.y + 9 * u), (int)(12 * u), (int)(17 * u), L.hair);
            } else {
                // hair framing the face with two strands falling on the shoulders
                r.fillCircle(cx, cy, (int)(14 * u), L.hair);
                r.fillRoundRect((int)(c.x - 15 * u), cy, (int)(c.x - 8 * u), (int)(c.y + 26 * u), (int)(3 * u), L.hair);
                r.fillRoundRect((int)(c.x + 8 * u), cy, (int)(c.x + 15 * u), (int)(c.y + 26 * u), (int)(3 * u), L.hair);
            }
        }
        r.fillCircle(cx, cy, R, L.skin);
        if (view == 1) {
            r.fillCircle(cx, cy - (int)(0.5f * u), R + 1, L.hair);
            if (L.longHair) r.fillEllipse(cx, (int)(c.y + 12 * u), (int)(13 * u), (int)(14 * u), L.hair);
            return;
        }
        if (side) {
            r.fillPie(cx, cy - (int)(1 * u), 0, 180, R + 1, L.hair);
            r.fillEllipse((int)(c.x - 5 * u * d), (int)(c.y), (int)(8 * u), (int)(10 * u), L.hair);
            // ear
            r.fillEllipse((int)(c.x - 1 * u * d), (int)(c.y + 2 * u), (int)(2.5f * u), (int)(3.5f * u), col::shade(L.skin, 0.9f));
        } else {
            r.fillPie(cx, cy - (int)(1 * u), 0, 180, R + 1, L.hair);
            // side hair
            r.fillRect((int)(c.x - 12.5f * u), (int)(c.y - 2 * u), (int)(c.x - 9.5f * u), (int)(c.y + 4 * u), L.hair);
            r.fillRect((int)(c.x + 9.5f * u), (int)(c.y - 2 * u), (int)(c.x + 12.5f * u), (int)(c.y + 4 * u), L.hair);
        }
    }

    int eyeC = col::rgb(35, 28, 30);
    int er = std::max(1, (int)(1.7f * u));
    if (!side) {
        r.fillCircle((int)(c.x - 4.5f * u), (int)(c.y + 1 * u), er, eyeC);
        r.fillCircle((int)(c.x + 4.5f * u), (int)(c.y + 1 * u), er, eyeC);
        if (!L.hijab) {
            r.line((int)(c.x - 7 * u), (int)(c.y - 3 * u), (int)(c.x - 2.5f * u), (int)(c.y - 3.5f * u), L.hair, 1);
            r.line((int)(c.x + 2.5f * u), (int)(c.y - 3.5f * u), (int)(c.x + 7 * u), (int)(c.y - 3 * u), L.hair, 1);
        }
        if (L.beard) r.fillPie(cx, (int)(c.y + 3 * u), 180, 360, (int)(10 * u), L.hair);
        bool open = talking && std::sin(time * 16) > 0;
        if (open) r.fillEllipse(cx, (int)(c.y + 6.5f * u), (int)(2.5f * u), (int)(2 * u), col::rgb(120, 40, 40));
        else r.line((int)(c.x - 2.5f * u), (int)(c.y + 6 * u), (int)(c.x + 2.5f * u), (int)(c.y + 6 * u), col::rgb(150, 70, 60), 1);
        if (L.glasses) {
            int gr = std::max(2, (int)(3.6f * u));
            r.circle((int)(c.x - 4.5f * u), (int)(c.y + 1 * u), gr, col::rgb(30, 30, 30));
            r.circle((int)(c.x + 4.5f * u), (int)(c.y + 1 * u), gr, col::rgb(30, 30, 30));
            r.line((int)(c.x - 1 * u), (int)(c.y + 1 * u), (int)(c.x + 1 * u), (int)(c.y + 1 * u), col::rgb(30, 30, 30), 1);
        }
    } else {
        r.fillCircle((int)(c.x + 6 * u * d), (int)(c.y + 1 * u), er, eyeC);
        std::vector<Vec2> nose(3);
        nose[0] = Vec2(c.x + 11 * u * d, c.y + 1 * u); nose[1] = Vec2(c.x + 14 * u * d, c.y + 5 * u); nose[2] = Vec2(c.x + 11 * u * d, c.y + 5 * u);
        r.fillPolygon(nose, L.skin);
        bool open = talking && std::sin(time * 16) > 0;
        r.line((int)(c.x + 8 * u * d), (int)(c.y + 7 * u), (int)(c.x + 11 * u * d), (int)(c.y + (open ? 8 : 7) * u), col::rgb(150, 70, 60), 1);
        if (L.beard) r.fillPie((int)(c.x + 3 * u * d), (int)(c.y + 3 * u), 180, 360, (int)(9 * u), L.hair);
        if (L.glasses) {
            int gr = std::max(2, (int)(3.6f * u));
            r.circle((int)(c.x + 7 * u * d), (int)(c.y + 1 * u), gr, col::rgb(30, 30, 30));
            r.line((int)(c.x + 3 * u * d), (int)(c.y + 1 * u), (int)(c.x - 3 * u * d), (int)(c.y), col::rgb(30, 30, 30), 1);
        }
    }
}

void Character::drawHeldTrophy(Renderer& r, Vec2 handL, Vec2 handR, float u, float time) const {
    float cx = (handL.x + handR.x) / 2;
    drawTrophy(r, cx, handL.y + 8 * u, u * 0.8f, time);
}

// Golden cup trophy: wooden base, stem, cup polygon, handles and a rotating
// shine (rotation transform about the cup center).
void Character::drawTrophy(Renderer& r, float x, float y, float s, float shine) {
    int base = col::rgb(70, 40, 25);
    r.fillRect((int)(x - 12 * s), (int)(y - 8 * s), (int)(x + 12 * s), (int)y, base);
    r.fillRect((int)(x - 9 * s), (int)(y - 12 * s), (int)(x + 9 * s), (int)(y - 8 * s), col::GoldDark);
    r.fillRect((int)(x - 2.5f * s), (int)(y - 22 * s), (int)(x + 2.5f * s), (int)(y - 12 * s), col::Gold);
    std::vector<Vec2> cup(6);
    cup[0] = Vec2(x - 15 * s, y - 46 * s); cup[1] = Vec2(x + 15 * s, y - 46 * s);
    cup[2] = Vec2(x + 12 * s, y - 32 * s); cup[3] = Vec2(x + 4 * s, y - 22 * s);
    cup[4] = Vec2(x - 4 * s, y - 22 * s); cup[5] = Vec2(x - 12 * s, y - 32 * s);
    r.fillPolygon(cup, col::Gold, col::GoldDark);
    int hw = std::max(1, (int)(2.5f * s));
    r.ellipseArc((int)(x - 15 * s), (int)(y - 38 * s), 90, 270, (int)(6 * s), (int)(7 * s), col::Gold, hw);
    r.ellipseArc((int)(x + 15 * s), (int)(y - 38 * s), 270, 450, (int)(6 * s), (int)(7 * s), col::Gold, hw);
    r.fillEllipse((int)x, (int)(y - 46 * s), (int)(15 * s), (int)(3 * s), col::GoldLight);
    // highlight stripe
    r.line((int)(x - 8 * s), (int)(y - 42 * s), (int)(x - 6 * s), (int)(y - 31 * s), col::rgb(255, 245, 200), std::max(1, (int)(2 * s)));
    // rotating sparkle
    Matrix3 m = Matrix3::rotationAbout(x + 9 * s, y - 40 * s, shine * 2.0f);
    for (int i = 0; i < 2; ++i) {
        Vec2 a = m.apply(Vec2(x + 9 * s + (i ? 0 : -5 * s), y - 40 * s + (i ? -5 * s : 0)));
        Vec2 b = m.apply(Vec2(x + 9 * s + (i ? 0 : 5 * s), y - 40 * s + (i ? 5 * s : 0)));
        r.line((int)a.x, (int)a.y, (int)b.x, (int)b.y, col::White, 1);
    }
}
