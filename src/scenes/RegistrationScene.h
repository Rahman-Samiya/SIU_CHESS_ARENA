// ============================================================================
//  RegistrationScene.h - REGISTRATION state: the participant registration form.
//
//  Drawn over a darkened (dithered) copy of the Information Office. Two text
//  fields collect the players' names; RegistrationManager validates them live
//  (check mark) and on submit (error messages + shake + error sound).
//  A successful registration plays a confirmation animation:
//    * two participant ID cards slide in      (translation)
//    * a "REGISTERED" rubber stamp falls in   (scaling + rotation), the stamp
//      lettering is a stroke font so the whole stamp can be transformed
//    * confetti bursts when the stamp lands   (particle system)
//  Esc cancels (back to the office without registering).
// ============================================================================
#pragma once
#include "core/Scene.h"
#include "gfx/Renderer.h"
#include "gfx/ParticleSystem.h"
#include "ui/Widgets.h"
#include "world/Player.h"
#include <string>

class RegistrationScene : public Scene {
public:
    explicit RegistrationScene(Game& g);
    void onEnter();
    void update(float dt);
    void render(Renderer& r);
    bool pausable() const { return false; }     // Esc means "Cancel" here
    void debugSetup(const std::string& tag);

private:
    void setFocus(int i);
    void validateField(int i);
    bool submit();
    void cancel();
    void finish();
    void renderBackdrop(Renderer& r);
    void renderForm(Renderer& r);
    void renderSuccess(Renderer& r);
    void drawCard(Renderer& r, int i, float x, float y);
    void drawStamp(Renderer& r, float cx, float cy, float s, float angle);

    CachedImage backdrop_;
    ui::TextField field_[2];
    ui::Button registerBtn_, cancelBtn_, continueBtn_;
    int focus_;
    bool success_;
    bool leaving_;
    float t_;            // time since the scene was entered
    float successT_;     // time since successful submit
    float shakeT_;       // remaining "invalid form" shake time
    bool thudDone_;
    ParticleSystem fx_;
    Player avatar_[2];
};
