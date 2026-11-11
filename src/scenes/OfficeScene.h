// ============================================================================
//  OfficeScene.h - INFORMATION_OFFICE state: the SIU Information Office.
//
//  Story:
//   * ARRIVAL       both players enter through the door and walk to the
//                   registration desk; when BOTH stand at the desk they can talk
//                   to Ms. Tahmina Akter (Registration Coordinator) -> welcome
//                   dialogue -> REGISTRATION (form).
//   * after the form (data.registered): the teacher confirms both names and
//     IDs, the volunteer Rafi walks in through the door, introduces himself and
//     leads the players out -> VOLUNTEER_GUIDE (corridor).
//
//  Rendering: the static room (pseudo-3D perspective floor, walls, furniture,
//  window view, notice board) is drawn once into a CachedImage; animated parts
//  (clock hands, ceiling fan, computer screen, door leaf, characters) are drawn
//  on top every frame, y-sorted (painter's algorithm).
//
//  Also declares `sceneart`, a few drawing helpers shared with the corridor
//  scene (perspective floor, 3D boxes, speech bubbles).
// ============================================================================
#pragma once
#include "core/Scene.h"
#include "gfx/Renderer.h"
#include "gfx/Transform2D.h"
#include "world/Player.h"
#include "world/NPC.h"
#include "world/CollisionManager.h"
#include "world/DialogueManager.h"
#include <string>
#include <vector>

namespace sceneart {
// Pseudo-3D tiled floor converging to the vanishing point `vp`.
// The back edge of the floor lies on y = backY between xb0 and xb1 (split into
// `cols` tiles); rowY lists the screen y of each tile row boundary.
void perspectiveFloor(Renderer& r, Vec2 vp, float backY, float xb0, float xb1, int cols,
                      const std::vector<float>& rowY, int c1, int c2, int grout,
                      float clipX1, float clipY1, float clipX2, float clipY2);
// Box ("bar3d" style) whose near face is the rectangle (x1,y1)-(x2,y2); the far
// corners are pulled toward the vanishing point by `depth` (0..1). Draws the
// visible side and top faces, then the front face.
void perspectiveBox(Renderer& r, Vec2 vp, float x1, float y1, float x2, float y2, float depth,
                    int front, int top, int side);
// Far corner of a point for perspectiveBox().
Vec2 toward(Vec2 vp, Vec2 p, float depth);
// Comic speech bubble whose tail points at (x, y).
void speechBubble(Renderer& r, int x, int y, const std::string& text, int accent, float time);
// Bobbing gold arrow pointing down at (x, y).
void pointerArrow(Renderer& r, int x, int y, float time);
std::vector<Vec2> quad(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4);
}

class OfficeScene : public Scene {
public:
    explicit OfficeScene(Game& g);
    void onEnter();
    void update(float dt);
    void render(Renderer& r);
    void debugSetup(const std::string& tag);
    // Room + characters without any UI (the registration form draws it behind
    // its darkened overlay).
    void renderBackdrop(Renderer& r);

private:
    enum Phase { ARRIVAL, WELCOME_TALK, CONFIRM_TALK, VOLUNTEER_ENTER, VOLUNTEER_TALK, FOLLOW_OUT, LEAVING };

    void buildBackground(Renderer& r);
    void buildCollision();
    void renderWorld(Renderer& r);
    void renderUI(Renderer& r);
    void drawClock(Renderer& r);
    void drawFan(Renderer& r);
    void drawMonitor(Renderer& r);
    void drawDoorLeaf(Renderer& r);
    void drawBench(Renderer& r);
    void drawPlant(Renderer& r);

    void setPhase(Phase p);
    void placeAtDoor();
    void placeAtDesk();
    void startWelcome();
    void startConfirm();
    void startVolunteerTalk();
    std::string playerName(int i) const;
    bool nearDesk(const Player& p) const;
    float distToDoor(const Character& c) const;

    CachedImage bg_;
    CachedImage deskFront_;    // desk front, redrawn over the seated teacher
    Player p_[2];
    NPC teacher_, rafi_;
    CollisionManager cm_;
    DialogueManager dlg_;
    Phase phase_;
    float phaseTime_;
    float doorOpen_, doorTarget_;
    float clockBase_;          // local time of day (seconds) when the game started
    bool wentToForm_;
    bool rafiPathSet_;
};
