// ============================================================================
//  CampusScene.h - Scene 1: SIU campus entrance.
//
//  Static scenery (sky, SIU main building, Information Office annex, lawns,
//  paths, plaza) is rendered once into a cached image. Dynamic elements are
//  drawn each frame: sun rays (rotation), drifting clouds (translation),
//  flapping birds, a waving flag (sine-deformed polygon), fountain water
//  (particles), walking students (waypoint NPCs) and the two players.
//  Trees, benches, lamps and signs are "props" sorted together with the
//  characters by their ground y (painter's algorithm) so characters can walk
//  behind them.
//
//  Goal: both players walk to the Information Office door and press their
//  interact key; when both are inside, the FSM moves to INFORMATION_OFFICE.
// ============================================================================
#pragma once
#include "core/Scene.h"
#include "gfx/Renderer.h"
#include "gfx/ParticleSystem.h"
#include "world/Player.h"
#include "world/NPC.h"
#include "world/CollisionManager.h"
#include <vector>

class CampusScene : public Scene {
public:
    explicit CampusScene(Game& g);
    void onEnter();
    void update(float dt);
    void render(Renderer& r);
    void debugSetup(const std::string& tag);

private:
    enum PropType { PROP_TREE, PROP_PALM, PROP_BENCH, PROP_LAMP, PROP_SIGN, PROP_FLAG, PROP_FOUNTAIN, PROP_FLOWERS };
    struct Prop { int type; float x, y, s; };
    struct Cloud { float x, y, s, speed; };
    struct Bird { float x, y, speed, phase; };

    void buildBackground(Renderer& r);
    void drawProp(Renderer& r, const Prop& p);
    void drawSky(Renderer& r);
    void setupCollision();
    void spawnStudents();

    CachedImage bg_;
    bool bgReady_;
    CollisionManager collision_;
    Player players_[2];
    int entering_[2];          // 0 outside, 1 walking into the door, 2 inside
    std::vector<NPC> students_;
    std::vector<Prop> props_;
    std::vector<Cloud> clouds_;
    std::vector<Bird> birds_;
    ParticleSystem water_;
    float t_, doorOpen_, waterTimer_, entranceHintCooldown_;
};
