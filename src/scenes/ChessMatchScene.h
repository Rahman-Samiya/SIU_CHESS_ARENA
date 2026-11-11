// ============================================================================
//  ChessMatchScene.h - Scene 5: the interactive two-player chessboard.
//
//  This class is only the *view + input* layer. Every rule decision (legal
//  moves, check, mate, draws, clocks, undo, save/load) is delegated to
//  chess::ChessGameController, which knows nothing about graphics.
//
//  Player 1 (White) and Player 2 (Black) share the mouse: click one of your
//  own pieces, then click a highlighted square. Clicking the opponent's piece
//  on your turn is refused with a message.
// ============================================================================
#pragma once
#include "core/Scene.h"
#include "chess/ChessGameController.h"
#include "gfx/Renderer.h"
#include "gfx/ParticleSystem.h"
#include "ui/Widgets.h"
#include <vector>

class ChessMatchScene : public Scene {
public:
    explicit ChessMatchScene(Game& g);
    void onEnter();
    void update(float dt);
    void render(Renderer& r);
    void debugSetup(const std::string& tag);

private:
    enum Modal { MODAL_NONE, MODAL_UNDO, MODAL_DRAW, MODAL_RESIGN, MODAL_RESTART, MODAL_PROMOTION };

    // ---- board <-> screen coordinate mapping ----
    Vec2 squareCenter(int sq) const;
    Vec2 squareTopLeft(int sq) const;
    int squareAt(int mx, int my) const;
    Vec2 zoom(const Vec2& p) const;          // intro zoom-in transform
    float zoomScale() const;

    // ---- game flow ----
    void newGame();
    void onSquareClicked(int sq);
    void commitMove(int from, int to, chess::PieceType promo);
    void startAnimation(const chess::Move& m);
    void checkGameEnd();
    void finishMatch();
    void openModal(Modal m);
    void updateModal();
    void clearSelection();
    std::string playerName(chess::Color c) const;
    std::string colorName(chess::Color c) const;
    std::string endTitle() const;

    // ---- rendering ----
    void buildBackground(Renderer& r);
    void renderBoard(Renderer& r);
    void renderPieces(Renderer& r);
    void renderPlayerCard(Renderer& r, chess::Color c, int x1, int y1, int x2, int y2);
    void renderHistory(Renderer& r);
    void renderModal(Renderer& r);
    void renderPromotion(Renderer& r);
    void renderEndBanner(Renderer& r);

    chess::ChessGameController ctrl_;
    CachedImage bg_;
    bool bgReady_;

    int selected_;
    std::vector<chess::Move> legal_;
    int hover_;

    // move animation (translation of the moving piece, scaling of the captured one)
    bool animating_;
    float animT_;
    chess::Move animMove_;
    int rookFrom_, rookTo_;
    chess::Piece capturedPiece_;
    int capturedSq_;

    Modal modal_;
    chess::Color modalAsker_;
    int promoFrom_, promoTo_;
    int promoHover_;

    ui::Button btnUndo_, btnDraw_, btnResign_, btnRestart_, btnSave_, btnLoad_;
    ui::Button modalYes_, modalNo_, btnContinue_;

    float introT_;
    bool ended_;
    float endT_;
    ParticleSystem fx_;
};
