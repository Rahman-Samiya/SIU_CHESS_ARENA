// ============================================================================
//  ResultScene.h - animated match result screen (state MATCH_RESULT).
//
//  Decisive game: rotating golden light rays, trophy + laurel wreath, a ribbon
//  banner ("CHECKMATE!", "VICTORY BY RESIGNATION", "TIME FORFEIT") that pops
//  in with easeOutBack scaling, the winner's name, statistics cards, fireworks
//  and confetti. Draw: a calmer silver/blue design with two kings, "MATCH
//  DRAWN", both names with 1/2 - 1/2 and no winner.
//  Continue -> CHESS_ROOM (the judge then announces the result).
// ============================================================================
#pragma once
#include "core/Scene.h"
#include "gfx/Renderer.h"
#include "gfx/ParticleSystem.h"
#include "ui/Widgets.h"

class ResultScene : public Scene {
public:
    explicit ResultScene(Game& g);
    void onEnter();
    void update(float dt);
    void render(Renderer& r);
    void debugSetup(const std::string& tag);

private:
    void buildBackground(Renderer& r);
    void drawRays(Renderer& r) const;
    void drawTrophyEmblem(Renderer& r) const;
    void drawKingsEmblem(Renderer& r) const;
    void drawBanner(Renderer& r, const std::string& text) const;
    void drawCards(Renderer& r) const;

    CachedImage bg_;
    bool bgValid_;
    bool bgIsDraw_;
    bool draw_;
    ParticleSystem particles_;
    ui::Button btn_;
    float t_;
    float fxTimer_;
    bool leaving_;
};
