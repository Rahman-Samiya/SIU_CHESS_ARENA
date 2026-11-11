#include "gfx/ParticleSystem.h"
#include "gfx/Renderer.h"
#include "gfx/Color.h"
#include <cstdlib>
#include <cmath>

static const size_t MAX_PARTICLES = 450;

float frand(float lo, float hi) { return lo + (hi - lo) * (std::rand() / (float)RAND_MAX); }

static int confettiColor() {
    static const int palette[] = {
        col::rgb(255, 90, 90), col::rgb(255, 200, 60), col::rgb(80, 200, 120),
        col::rgb(70, 160, 255), col::rgb(190, 110, 255), col::rgb(255, 140, 200),
        col::rgb(255, 255, 255), col::rgb(255, 222, 120)
    };
    return palette[std::rand() % 8];
}

ParticleSystem::ParticleSystem() : gravity(380.0f) {}

void ParticleSystem::clear() { particles_.clear(); }

void ParticleSystem::add(const Particle& p) {
    if (particles_.size() < MAX_PARTICLES) particles_.push_back(p);
}

void ParticleSystem::emitConfettiRain(float x1, float x2, float y, int count) {
    for (int i = 0; i < count; ++i) {
        Particle p;
        p.pos = Vec2(frand(x1, x2), y - frand(0, 60));
        p.vel = Vec2(frand(-40, 40), frand(30, 120));
        p.life = p.maxLife = frand(3.0f, 5.0f);
        p.rot = frand(0, 6.28f);
        p.rotSpeed = frand(-8, 8);
        p.size = frand(5, 9);
        p.color = confettiColor();
        p.shape = 0;
        add(p);
    }
}

void ParticleSystem::emitConfettiBurst(float x, float y, int count, float speed) {
    for (int i = 0; i < count; ++i) {
        float a = frand(-3.0f, -0.14f);   // mostly upwards
        float s = frand(0.35f, 1.0f) * speed;
        Particle p;
        p.pos = Vec2(x, y);
        p.vel = Vec2(std::cos(a) * s, std::sin(a) * s);
        p.life = p.maxLife = frand(2.0f, 3.5f);
        p.rot = frand(0, 6.28f);
        p.rotSpeed = frand(-10, 10);
        p.size = frand(5, 9);
        p.color = confettiColor();
        p.shape = 0;
        add(p);
    }
}

void ParticleSystem::emitFirework(float x, float y, int count, int color) {
    for (int i = 0; i < count; ++i) {
        float a = 6.2832f * i / count;
        float s = frand(150, 230);
        Particle p;
        p.pos = Vec2(x, y);
        p.vel = Vec2(std::cos(a) * s, std::sin(a) * s);
        p.life = p.maxLife = frand(0.9f, 1.4f);
        p.rot = 0; p.rotSpeed = 0;
        p.size = frand(2, 4);
        p.color = color;
        p.shape = 1;
        add(p);
    }
}

void ParticleSystem::emitSparkle(float x, float y, int count, int color) {
    for (int i = 0; i < count; ++i) {
        Particle p;
        p.pos = Vec2(x + frand(-30, 30), y + frand(-30, 30));
        p.vel = Vec2(frand(-20, 20), frand(-60, -10));
        p.life = p.maxLife = frand(0.5f, 1.1f);
        p.rot = 0; p.rotSpeed = 0;
        p.size = frand(3, 6);
        p.color = color;
        p.shape = 2;
        add(p);
    }
}

void ParticleSystem::emitFountain(float x, float y, int count, int color) {
    for (int i = 0; i < count; ++i) {
        float a = frand(-1.95f, -1.19f);      // narrow upward cone
        float s = frand(150, 200);
        Particle p;
        p.pos = Vec2(x, y);
        p.vel = Vec2(std::cos(a) * s, std::sin(a) * s);
        p.life = p.maxLife = 0.62f;
        p.rot = 0; p.rotSpeed = 0;
        p.size = frand(1.5f, 2.5f);
        p.color = color;
        p.shape = 3;
        add(p);
    }
}

void ParticleSystem::update(float dt) {
    for (size_t i = 0; i < particles_.size();) {
        Particle& p = particles_[i];
        p.life -= dt;
        if (p.life <= 0 || p.pos.y > Renderer::H + 40) {
            particles_[i] = particles_.back();
            particles_.pop_back();
            continue;
        }
        float g = (p.shape == 0) ? gravity * 0.35f : (p.shape == 1 ? gravity * 0.25f : (p.shape == 3 ? gravity : 0.0f));
        p.vel.y += g * dt;
        float drag = (p.shape == 0) ? 1.6f : (p.shape == 3 ? 0.0f : 0.8f);   // confetti flutters (high drag)
        p.vel = p.vel * (1.0f - drag * dt);
        if (p.shape == 0) p.vel.x += std::sin(p.rot * 1.3f) * 30.0f * dt;
        p.pos = p.pos + p.vel * dt;
        p.rot += p.rotSpeed * dt;
        ++i;
    }
}

void ParticleSystem::render(Renderer& r) const {
    for (size_t i = 0; i < particles_.size(); ++i) {
        const Particle& p = particles_[i];
        float t = p.life / p.maxLife;
        if (p.shape == 0) {
            // A rectangle whose apparent width oscillates (3D flip illusion),
            // rotated about its center with a rotation matrix.
            float w = p.size * (0.35f + 0.65f * std::fabs(std::cos(p.rot * 1.7f)));
            float h = p.size * 0.55f;
            std::vector<Vec2> q(4);
            q[0] = Vec2(-w, -h); q[1] = Vec2(w, -h); q[2] = Vec2(w, h); q[3] = Vec2(-w, h);
            Matrix3 m = Matrix3::translation(p.pos.x, p.pos.y) * Matrix3::rotation(p.rot);
            m.applyTo(q);
            r.fillPolygon(q, p.color);
        } else if (p.shape == 3) {
            r.fillCircle((int)p.pos.x, (int)p.pos.y, (int)(p.size + 0.5f), p.color);
        } else if (p.shape == 1) {
            int c = col::lerp(col::White, p.color, 1.0f - t * 0.5f);
            r.fillCircle((int)p.pos.x, (int)p.pos.y, (int)(p.size * (0.4f + t)), c);
        } else {
            int s = (int)(p.size * (0.5f + std::sin(t * 3.14159f)));
            r.line((int)p.pos.x - s, (int)p.pos.y, (int)p.pos.x + s, (int)p.pos.y, p.color);
            r.line((int)p.pos.x, (int)p.pos.y - s, (int)p.pos.x, (int)p.pos.y + s, p.color);
        }
    }
}
