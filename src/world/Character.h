// ============================================================================
//  Character.h - procedurally drawn and animated human character.
//
//  Nothing is loaded from image files: every body part is a polygon, ellipse
//  or "limb" quad computed each frame from a few joint positions.
//  * Walking: legs and arms swing with sin(walkPhase) (opposite phase), the
//    body bobs with |sin|.
//  * Facing: front, back and side views (left = mirrored right).
//  * Perspective / pseudo-3D: scenes pass a depth scale so characters further
//    up the screen (further away) are drawn smaller.
//  * Poses: sitting (interpolated with sitAmount), waving, clapping,
//    holding / raising a trophy, giving an item, talking.
// ============================================================================
#pragma once
#include "gfx/Transform2D.h"
#include <string>

class Renderer;

enum Facing { FACE_DOWN = 0, FACE_UP, FACE_LEFT, FACE_RIGHT };
enum Pose { POSE_STAND = 0, POSE_WAVE, POSE_CLAP, POSE_HOLD_TROPHY, POSE_RAISE_TROPHY, POSE_GIVE, POSE_POINT };

struct Appearance {
    int skin, hair, shirt, pants, shoes;
    bool female;        // draws a long kameez-style tunic
    bool longHair;
    bool hijab;
    int hijabColor;
    bool dupatta;       // scarf across the shoulders
    int dupattaColor;
    bool glasses;
    bool tie;
    int tieColor;
    bool blazer;
    int blazerColor;
    bool beard;
    bool vest;          // volunteer vest
    int vestColor;
    int badgeColor;     // ID badge on lanyard, -1 = none
    Appearance();
};

class Character {
public:
    Character();
    virtual ~Character() {}

    // Advances animation timers. `moving` should be set by the controller.
    virtual void update(float dt);
    void render(Renderer& r, float time) const;

    void faceTowards(const Vec2& target);
    void sitDown()  { sitTarget_ = true; }
    void standUp()  { sitTarget_ = false; }
    bool isSeated() const { return sitAmount_ > 0.98f; }
    float sitAmount() const { return sitAmount_; }
    void setSitAmount(float a) { sitAmount_ = a; sitTarget_ = a > 0.5f; }

    Vec2 headTop() const;           // screen position just above the head
    Vec2 handPosition() const;      // front hand (for handing over items)
    float radius() const { return 14.0f * scale; }

    // Utility: linear perspective scale for a y coordinate between yFar/yNear.
    static float depthScale(float y, float yFar, float yNear, float sFar, float sNear);
    // Draws a golden trophy whose base is at (x, y).
    static void drawTrophy(Renderer& r, float x, float y, float s, float shine);

    Vec2 pos;            // feet position (screen space)
    Facing facing;
    Pose pose;
    Appearance look;
    std::string name;
    int labelColor;
    bool showLabel;
    bool visible;
    bool moving;
    bool talking;
    float scale;
    float speed;         // pixels/second at scale 1
    float walkPhase;
    float poseTime;
    float seatHeight;    // how far the hips drop when seated (pixels at scale 1)

private:
    void drawFront(Renderer& r, float time, bool back) const;
    void drawSide(Renderer& r, float time, int dir) const;
    void drawHead(Renderer& r, Vec2 c, float u, int view, float time) const;  // view: 0 front, 1 back, 2 right, 3 left
    void drawHeldTrophy(Renderer& r, Vec2 handL, Vec2 handR, float u, float time) const;
    bool sitTarget_;
    float sitAmount_;
};
