// ============================================================================
//  ParticleSystem.h - simple physics-based particles (confetti, sparkles,
//  fireworks). Each particle has position, velocity, life and rotation; the
//  update step applies gravity + drag (Euler integration) and confetti pieces
//  are drawn as small rectangles rotated with a Matrix3.
// ============================================================================
#pragma once
#include "gfx/Transform2D.h"
#include <vector>
#include <cstddef>

class Renderer;

struct Particle {
    Vec2 pos, vel;
    float life, maxLife;
    float rot, rotSpeed;
    float size;
    int color;
    int shape;   // 0 = confetti rectangle, 1 = round spark, 2 = star twinkle, 3 = water droplet
};

class ParticleSystem {
public:
    ParticleSystem();
    void clear();
    // Confetti falling from the top edge across [x1, x2].
    void emitConfettiRain(float x1, float x2, float y, int count);
    // Radial burst of confetti from a point (party popper).
    void emitConfettiBurst(float x, float y, int count, float speed = 420);
    // Firework-style ring of sparks of a single hue.
    void emitFirework(float x, float y, int count, int color);
    void emitSparkle(float x, float y, int count, int color);
    // Upward water jet (fountains): droplets follow a parabola under gravity.
    void emitFountain(float x, float y, int count, int color);
    void update(float dt);
    void render(Renderer& r) const;
    size_t count() const { return particles_.size(); }
    float gravity;
private:
    void add(const Particle& p);
    std::vector<Particle> particles_;
};

float frand(float lo, float hi);
