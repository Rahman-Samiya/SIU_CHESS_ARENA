#include "scenes/ChessMatchScene.h"
#include "core/Game.h"
#include "gfx/Color.h"
#include "gfx/Raster.h"
#include "gfx/PieceRenderer.h"
#include "chess/ChessRulesEngine.h"
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <sstream>

// ---- layout -----------------------------------------------------------------
static const int SQ = 64;                         // square size in pixels
static const int BX = (Renderer::W - 8 * SQ) / 2; // board left   (344)
static const int BY = 84;                         // board top
static const int FRAME = 22;                      // wooden frame width
static const float ANIM_TIME = 0.24f;
static const float INTRO_TIME = 0.7f;
static const char* SAVE_PATH = "saves/siu_match.sav";

static const int LIGHT_SQ = col::rgb(240, 217, 181);
static const int DARK_SQ  = col::rgb(181, 136, 99);

ChessMatchScene::ChessMatchScene(Game& g)
    : Scene(g), bgReady_(false), selected_(-1), hover_(-1), animating_(false), animT_(0),
      rookFrom_(-1), rookTo_(-1), capturedSq_(-1), modal_(MODAL_NONE), modalAsker_(chess::WHITE),
      promoFrom_(-1), promoTo_(-1), promoHover_(-1), introT_(0), ended_(false), endT_(0) {
    const int rx = 902, ry = 440, bw = 134, bh = 44;
    btnUndo_.set(rx, ry, bw, bh, "Undo", col::Accent);
    btnDraw_.set(rx + bw + 10, ry, bw, bh, "Offer Draw", col::Accent);
    btnResign_.set(rx, ry + 56, bw, bh, "Resign", col::Danger);
    btnRestart_.set(rx + bw + 10, ry + 56, bw, bh, "Restart", col::Warning);
    btnSave_.set(rx, ry + 112, bw, bh, "Save", col::Success);
    btnLoad_.set(rx + bw + 10, ry + 112, bw, bh, "Load", col::Success);
    ui::Button* all[] = { &btnUndo_, &btnDraw_, &btnResign_, &btnRestart_, &btnSave_, &btnLoad_ };
    for (int i = 0; i < 6; ++i) all[i]->fontPx = 18;
    modalYes_.set(Renderer::W / 2 - 190, 380, 170, 50, "Accept", col::Success);
    modalNo_.set(Renderer::W / 2 + 20, 380, 170, 50, "Decline", col::Danger);
    btnContinue_.set(Renderer::W / 2 - 150, BY + 4 * SQ + 18, 300, 52, "Continue", col::Gold);
}

// ---------------------------------------------------------------------------
// CG: coordinate mapping (window-to-viewport). Board coordinates (file, rank)
// are mapped to screen pixels: x = BX + file*SQ, y = BY + (7-rank)*SQ, i.e.
// rank 1 is at the bottom (White's side). squareAt() is the inverse mapping.
// ---------------------------------------------------------------------------
Vec2 ChessMatchScene::squareTopLeft(int sq) const {
    return Vec2((float)(BX + chess::fileOf(sq) * SQ), (float)(BY + (7 - chess::rankOf(sq)) * SQ));
}

Vec2 ChessMatchScene::squareCenter(int sq) const {
    Vec2 p = squareTopLeft(sq);
    return Vec2(p.x + SQ / 2.0f, p.y + SQ / 2.0f);
}

int ChessMatchScene::squareAt(int mx, int my) const {
    if (mx < BX || my < BY || mx >= BX + 8 * SQ || my >= BY + 8 * SQ) return -1;
    int file = (mx - BX) / SQ;
    int rank = 7 - (my - BY) / SQ;
    return chess::makeSquare(file, rank);
}

float ChessMatchScene::zoomScale() const {
    float t = clampf(introT_ / INTRO_TIME, 0, 1);
    return 0.35f + 0.65f * easeOutBack(t);
}

// CG TRANSFORM: scaling about the board center for the zoom-in intro.
Vec2 ChessMatchScene::zoom(const Vec2& p) const {
    float s = zoomScale();
    if (s >= 0.999f && s <= 1.001f) return p;
    Matrix3 m = Matrix3::scalingAbout(BX + 4.0f * SQ, BY + 4.0f * SQ, s, s);
    return m.apply(p);
}

std::string ChessMatchScene::playerName(chess::Color c) const {
    const TournamentData& d = game_.data();
    std::string n = d.names[c == chess::WHITE ? 0 : 1];
    if (n.empty()) n = (c == chess::WHITE) ? "Player 1" : "Player 2";
    return n;
}

std::string ChessMatchScene::colorName(chess::Color c) const { return c == chess::WHITE ? "White" : "Black"; }

// ---------------------------------------------------------------------------
void ChessMatchScene::newGame() {
    ctrl_.reset();
    ctrl_.setClock(10 * 60 * 1000, 0);
    ctrl_.enableClock(true);
    clearSelection();
    animating_ = false;
    modal_ = MODAL_NONE;
    ended_ = false;
    endT_ = 0;
    fx_.clear();
}

void ChessMatchScene::onEnter() {
    newGame();
    introT_ = 0;
    game_.audio().play(SFX_SUCCESS);
}

void ChessMatchScene::clearSelection() {
    selected_ = -1;
    legal_.clear();
}

void ChessMatchScene::onSquareClicked(int sq) {
    const chess::ChessBoard& b = ctrl_.board();
    chess::Color side = ctrl_.sideToMove();
    chess::Piece p = b.at(sq);

    // Clicking a legal destination of the selected piece -> move.
    if (selected_ >= 0) {
        for (size_t i = 0; i < legal_.size(); ++i) {
            if (legal_[i].to == sq) {
                if (ctrl_.isPromotionMove(selected_, sq)) {
                    promoFrom_ = selected_;
                    promoTo_ = sq;
                    openModal(MODAL_PROMOTION);
                } else {
                    commitMove(selected_, sq, chess::NONE);
                }
                return;
            }
        }
    }
    if (!p.empty() && p.color == side) {
        if (selected_ == sq) { clearSelection(); return; }
        selected_ = sq;
        ctrl_.legalMovesFrom(sq, legal_);
        game_.audio().play(SFX_CLICK);
        if (legal_.empty()) game_.showToast("That piece has no legal moves", col::Warning, 1.6f);
        return;
    }
    if (!p.empty() && p.color != side) {
        // Wrong player's piece: refuse and say whose turn it is.
        game_.audio().play(SFX_ILLEGAL);
        game_.showToast("It is " + playerName(side) + "'s turn (" + colorName(side) + ")", col::Warning, 1.8f);
        return;
    }
    if (selected_ >= 0) {
        game_.audio().play(SFX_ILLEGAL);
        game_.showToast("Illegal move", col::Danger, 1.2f);
    }
    clearSelection();
}

void ChessMatchScene::commitMove(int from, int to, chess::PieceType promo) {
    chess::ChessGameController::MoveStatus st = ctrl_.tryMove(from, to, promo);
    if (st != chess::ChessGameController::MOVE_OK) {
        game_.audio().play(SFX_ILLEGAL);
        clearSelection();
        return;
    }
    chess::Move m = ctrl_.lastMove();
    startAnimation(m);
    clearSelection();
    if (ctrl_.inCheck() && !ctrl_.isGameOver()) {
        game_.audio().play(SFX_CHECK);
        game_.showToast("CHECK!  " + playerName(ctrl_.sideToMove()) + " must respond", col::Danger, 1.8f);
    } else {
        game_.audio().play(m.isCapture() ? SFX_CAPTURE : SFX_MOVE);
    }
    if (m.isPromotion()) {
        Vec2 c = squareCenter(m.to);
        fx_.emitSparkle(c.x, c.y, 18, col::GoldLight);
    }
}

void ChessMatchScene::startAnimation(const chess::Move& m) {
    animating_ = true;
    animT_ = 0;
    animMove_ = m;
    rookFrom_ = rookTo_ = -1;
    if (m.flags & chess::MF_CASTLE_KING)  { rookFrom_ = m.to + 1; rookTo_ = m.to - 1; }
    if (m.flags & chess::MF_CASTLE_QUEEN) { rookFrom_ = m.to - 2; rookTo_ = m.to + 1; }
    capturedPiece_ = m.captured;
    capturedSq_ = -1;
    if (m.isCapture()) {
        capturedSq_ = m.to;
        if (m.flags & chess::MF_EN_PASSANT)
            capturedSq_ = m.moved.color == chess::WHITE ? m.to - 8 : m.to + 8;
    }
}

void ChessMatchScene::openModal(Modal m) {
    modal_ = m;
    promoHover_ = -1;
    switch (m) {
        case MODAL_UNDO:    modalYes_.label = "Accept"; modalNo_.label = "Decline"; break;
        case MODAL_DRAW:    modalYes_.label = "Accept Draw"; modalNo_.label = "Decline"; break;
        case MODAL_RESIGN:  modalYes_.label = "Resign"; modalNo_.label = "Cancel"; break;
        case MODAL_RESTART: modalYes_.label = "Both Agree"; modalNo_.label = "Cancel"; break;
        default: break;
    }
}

void ChessMatchScene::checkGameEnd() {
    if (ended_ || !ctrl_.isGameOver()) return;
    ended_ = true;
    endT_ = 0;
    clearSelection();
    modal_ = MODAL_NONE;
    bool decisive = ctrl_.result() != chess::RESULT_DRAW;
    game_.audio().play(decisive ? SFX_FANFARE : SFX_SUCCESS);
    if (decisive) {
        int k = chess::ChessRulesEngine::findKing(ctrl_.board(), ctrl_.result() == chess::RESULT_WHITE_WINS ? chess::WHITE : chess::BLACK);
        if (k >= 0) { Vec2 c = squareCenter(k); fx_.emitConfettiBurst(c.x, c.y, 70, 380); }
    }
}

void ChessMatchScene::finishMatch() {
    TournamentData& d = game_.data();
    d.result = ctrl_.result();
    d.reason = ctrl_.reason();
    d.winnerIndex = d.result == chess::RESULT_WHITE_WINS ? 0 : (d.result == chess::RESULT_BLACK_WINS ? 1 : -1);
    d.totalMoves = (int)ctrl_.moveHistory().size();
    d.matchFinished = true;
    game_.states().changeState(MATCH_RESULT);
}

std::string ChessMatchScene::endTitle() const {
    switch (ctrl_.reason()) {
        case chess::REASON_CHECKMATE:   return "CHECKMATE!";
        case chess::REASON_RESIGNATION: return "RESIGNATION";
        case chess::REASON_TIMEOUT:     return "TIME FORFEIT";
        case chess::REASON_STALEMATE:   return "STALEMATE";
        case chess::REASON_THREEFOLD:   return "DRAW - REPETITION";
        case chess::REASON_FIFTY_MOVE:  return "DRAW - 50 MOVES";
        case chess::REASON_INSUFFICIENT_MATERIAL: return "DRAW - MATERIAL";
        case chess::REASON_AGREEMENT:   return "DRAW AGREED";
        default: return "GAME OVER";
    }
}

// ---------------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------------
void ChessMatchScene::updateModal() {
    InputManager& in = game_.input();
    AudioManager& au = game_.audio();
    chess::Color side = ctrl_.sideToMove();
    if (modal_ == MODAL_PROMOTION) {
        static const chess::PieceType opts[4] = { chess::QUEEN, chess::ROOK, chess::BISHOP, chess::KNIGHT };
        static const char keysP[4] = { 'Q', 'R', 'B', 'N' };
        int x0 = Renderer::W / 2 - 2 * 90 + 5, y0 = 300;
        promoHover_ = -1;
        int choice = -1;
        for (int i = 0; i < 4; ++i) {
            int x = x0 + i * 90;
            if (in.mouseIn(x, y0, x + 80, y0 + 80)) promoHover_ = i;
            if (in.pressed(keysP[i])) choice = i;
        }
        if (in.mouseClicked()) {
            if (promoHover_ >= 0) choice = promoHover_;
            else { modal_ = MODAL_NONE; clearSelection(); return; }   // click outside = cancel
        }
        if (in.rightClicked()) { modal_ = MODAL_NONE; clearSelection(); return; }
        if (choice >= 0) {
            modal_ = MODAL_NONE;
            commitMove(promoFrom_, promoTo_, opts[choice]);
        }
        return;
    }
    bool yes = modalYes_.update(in, 1.0f / 60, &au) || in.pressed('Y');
    bool no = modalNo_.update(in, 1.0f / 60, &au) || in.pressed('N');
    if (no) { modal_ = MODAL_NONE; game_.showToast("Request declined", col::TextDim, 1.4f); return; }
    if (!yes) return;
    switch (modal_) {
        case MODAL_UNDO:
            ctrl_.undo();
            clearSelection();
            animating_ = false;
            game_.showToast("Move taken back by agreement", col::Accent, 1.6f);
            break;
        case MODAL_DRAW:
            ctrl_.agreeDraw();
            break;
        case MODAL_RESIGN:
            ctrl_.resign(side);
            break;
        case MODAL_RESTART:
            newGame();
            game_.showToast("Match restarted", col::Accent, 1.6f);
            break;
        default: break;
    }
    modal_ = MODAL_NONE;
    checkGameEnd();
}

void ChessMatchScene::update(float dt) {
    InputManager& in = game_.input();
    AudioManager& au = game_.audio();
    introT_ += dt;
    fx_.update(dt);
    if (animating_) {
        animT_ += dt / ANIM_TIME;
        if (animT_ >= 1) { animating_ = false; checkGameEnd(); }
    }
    if (ended_) {
        endT_ += dt;
        if (endT_ > 1.0f && (btnContinue_.update(in, dt, &au) || in.pressed(VK_RETURN) || in.pressed(VK_SPACE)))
            finishMatch();
        return;
    }
    if (introT_ < INTRO_TIME) return;

    // The clock starts after White's first move and stops during dialogs.
    if (ctrl_.hasLastMove() && modal_ == MODAL_NONE) {
        ctrl_.tickClock((int)(dt * 1000));
        if (ctrl_.isGameOver()) { checkGameEnd(); return; }
    }

    if (modal_ != MODAL_NONE) { updateModal(); return; }

    hover_ = squareAt(in.mouseX(), in.mouseY());
    if (in.mouseClicked() && hover_ >= 0 && !animating_) onSquareClicked(hover_);
    if (in.rightClicked()) clearSelection();

    btnUndo_.enabled = ctrl_.canUndo();
    if (btnUndo_.update(in, dt, &au)) openModal(MODAL_UNDO);
    if (btnDraw_.update(in, dt, &au)) {
        if (ctrl_.hasLastMove()) { modalAsker_ = ctrl_.sideToMove(); openModal(MODAL_DRAW); }
        else game_.showToast("Make at least one move before offering a draw", col::Warning);
    }
    if (btnResign_.update(in, dt, &au)) { modalAsker_ = ctrl_.sideToMove(); openModal(MODAL_RESIGN); }
    if (btnRestart_.update(in, dt, &au)) openModal(MODAL_RESTART);
    if (btnSave_.update(in, dt, &au)) {
        CreateDirectoryA("saves", NULL);
        if (ctrl_.saveToFile(SAVE_PATH)) game_.showToast("Match saved to saves/siu_match.sav", col::Success);
        else game_.showToast("Could not save the match", col::Danger);
    }
    if (btnLoad_.update(in, dt, &au)) {
        if (ctrl_.loadFromFile(SAVE_PATH)) {
            clearSelection();
            animating_ = false;
            game_.showToast("Saved match loaded", col::Success);
            checkGameEnd();
        } else {
            game_.showToast("No valid saved match found", col::Danger);
        }
    }
}

// ---------------------------------------------------------------------------
// Rendering
// ---------------------------------------------------------------------------
void ChessMatchScene::buildBackground(Renderer& r) {
    r.gradientRect(0, 0, Renderer::W, Renderer::H, col::rgb(28, 36, 62), col::rgb(10, 13, 26), 48);
    // CG ALGORITHM: DDA lines - faint diagonal pattern on the backdrop.
    for (int k = -Renderer::H; k < Renderer::W; k += 46)
        raster::lineDDA(k, Renderer::H - 1, k + Renderer::H - 1, 0, col::rgb(30, 40, 68));
    // title bar
    r.fillRect(0, 0, Renderer::W, 56, col::PanelDark);
    r.fillRect(0, 56, Renderer::W, 59, col::Gold);
    r.textShadow(Renderer::W / 2, 14, "SIU CHESS CHAMPIONSHIP 2026  -  FINAL MATCH", col::GoldLight, 24,
                 ALIGN_CENTER, FONT_BOLD, col::Black, 2);
    r.text(20, 20, "C Lab, Sylhet International University", col::TextDim, 15);
    r.text(Renderer::W - 20, 20, "Arbiter: Mr. Kamal Uddin", col::TextDim, 15, ALIGN_RIGHT);
    // side panels
    ui::panel(r, 900, 74, 1182, 424, "MOVE HISTORY");
    r.fillRoundRect(900, 432, 1182, 610, 12, col::PanelDark);
    // VS emblem between cards
    r.fillCircle(160, 341, 26, col::Gold);
    r.fillCircle(160, 341, 22, col::Panel);
    r.text(160, 341, "VS", col::GoldLight, 20, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    r.line(30, 341, 128, 341, col::GoldDark, 2);
    r.line(192, 341, 290, 341, col::GoldDark, 2);
}

void ChessMatchScene::renderBoard(Renderer& r) {
    float s = zoomScale();
    // wooden frame
    Vec2 f1 = zoom(Vec2((float)BX - FRAME, (float)BY - FRAME));
    Vec2 f2 = zoom(Vec2((float)BX + 8 * SQ + FRAME, (float)BY + 8 * SQ + FRAME));
    r.fillRect((int)f1.x + 6, (int)f1.y + 8, (int)f2.x + 6, (int)f2.y + 8, col::Shadow);
    r.gradientRect((int)f1.x, (int)f1.y, (int)f2.x, (int)f2.y, col::rgb(110, 66, 38), col::rgb(70, 40, 22), 12);
    r.rect((int)f1.x, (int)f1.y, (int)f2.x, (int)f2.y, col::GoldDark, 2);

    const chess::ChessBoard& b = ctrl_.board();
    int checkKing = ctrl_.inCheck() ? chess::ChessRulesEngine::findKing(b, ctrl_.sideToMove()) : -1;
    chess::Move last;
    bool hasLast = ctrl_.hasLastMove();
    if (hasLast) last = ctrl_.lastMove();

    for (int sq = 0; sq < 64; ++sq) {
        bool light = ((chess::fileOf(sq) + chess::rankOf(sq)) % 2) == 1;
        int c = light ? LIGHT_SQ : DARK_SQ;
        if (hasLast && (sq == last.from || sq == last.to)) c = col::lerp(c, col::rgb(246, 226, 90), 0.45f);
        if (sq == selected_) c = col::lerp(c, col::rgb(90, 200, 255), 0.55f);
        if (sq == checkKing) c = col::lerp(c, col::rgb(230, 40, 40), 0.55f + 0.2f * std::sin(game_.time() * 8));
        Vec2 tl = zoom(squareTopLeft(sq));
        int sz = (int)(SQ * s + 0.99f);
        r.fillRect((int)tl.x, (int)tl.y, (int)tl.x + sz, (int)tl.y + sz, c);
    }
    // coordinates in the frame
    if (s > 0.99f) {
        for (int i = 0; i < 8; ++i) {
            char file[2] = { (char)('a' + i), 0 }, rank[2] = { (char)('1' + i), 0 };
            r.text(BX + i * SQ + SQ / 2, BY + 8 * SQ + 3, file, col::rgb(240, 210, 160), 15, ALIGN_CENTER, FONT_BOLD);
            r.text(BX - FRAME / 2, BY + (7 - i) * SQ + SQ / 2, rank, col::rgb(240, 210, 160), 15, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
        }
    }
    // legal move markers
    for (size_t i = 0; i < legal_.size(); ++i) {
        int to = legal_[i].to;
        Vec2 c = squareCenter(to), tl = squareTopLeft(to);
        bool light = ((chess::fileOf(to) + chess::rankOf(to)) % 2) == 1;
        int mark = col::shade(light ? LIGHT_SQ : DARK_SQ, 0.62f);
        if (legal_[i].isCapture()) {
            // capture: four corner triangles
            int x = (int)tl.x, y = (int)tl.y, k = 16;
            int corners[4][6] = { { x, y, x + k, y, x, y + k },
                                  { x + SQ, y, x + SQ - k, y, x + SQ, y + k },
                                  { x, y + SQ, x + k, y + SQ, x, y + SQ - k },
                                  { x + SQ, y + SQ, x + SQ - k, y + SQ, x + SQ, y + SQ - k } };
            for (int t = 0; t < 4; ++t) {
                std::vector<Vec2> tri(3);
                for (int v = 0; v < 3; ++v) tri[v] = Vec2((float)corners[t][2 * v], (float)corners[t][2 * v + 1]);
                r.fillPolygon(tri, col::rgb(200, 60, 50));
            }
        } else {
            r.fillCircle((int)c.x, (int)c.y, 10, mark);
        }
    }
    // hover outline
    if (hover_ >= 0 && modal_ == MODAL_NONE && !ended_) {
        Vec2 tl = squareTopLeft(hover_);
        chess::Piece hp = b.at(hover_);
        bool own = !hp.empty() && hp.color == ctrl_.sideToMove();
        bool target = false;
        for (size_t i = 0; i < legal_.size(); ++i) if (legal_[i].to == hover_) target = true;
        if (own || target)
            r.rect((int)tl.x + 1, (int)tl.y + 1, (int)tl.x + SQ - 2, (int)tl.y + SQ - 2, target ? col::Success : col::White, 3);
    }
}

void ChessMatchScene::renderPieces(Renderer& r) {
    const chess::ChessBoard& b = ctrl_.board();
    float s = zoomScale();
    float t = easeInOut(animT_);
    for (int sq = 0; sq < 64; ++sq) {
        chess::Piece p = b.at(sq);
        if (p.empty()) continue;
        if (animating_ && (sq == animMove_.to || sq == rookTo_)) continue;
        Vec2 tl = zoom(squareTopLeft(sq));
        float cx = tl.x + SQ * s / 2, base = tl.y + SQ * s - 6 * s;
        bool light = ((chess::fileOf(sq) + chess::rankOf(sq)) % 2) == 1;
        r.fillEllipse((int)cx, (int)(base - 1), (int)(SQ * 0.27f * s), (int)(SQ * 0.06f * s),
                      col::shade(light ? LIGHT_SQ : DARK_SQ, 0.72f));
        // lift the selected piece slightly
        float lift = (sq == selected_) ? 5 + 2 * std::sin(game_.time() * 6) : 0;
        pieces::draw(r, p.type, p.color == chess::WHITE, cx, base - lift, SQ * 0.86f * s);
    }
    if (!animating_) return;
    // CG TRANSFORM: scaling - the captured piece shrinks away.
    if (capturedSq_ >= 0 && !capturedPiece_.empty() && t < 1) {
        Vec2 c = squareCenter(capturedSq_);
        float k = 1.0f - t;
        pieces::draw(r, capturedPiece_.type, capturedPiece_.color == chess::WHITE, c.x, c.y + SQ / 2 - 6 - (1 - k) * 10,
                     SQ * 0.86f * k, t * 1.5f);
    }
    // CG TRANSFORM: translation - the moving piece glides from square to square
    // along a small arc (y offset = -sin(pi*t) * 14).
    Vec2 a = squareCenter(animMove_.from), bpos = squareCenter(animMove_.to);
    Vec2 p(lerpf(a.x, bpos.x, t), lerpf(a.y, bpos.y, t) - std::sin(t * 3.14159f) * 14);
    chess::Piece moving = b.at(animMove_.to);
    pieces::draw(r, moving.type, moving.color == chess::WHITE, p.x, p.y + SQ / 2 - 6, SQ * 0.86f * (1 + 0.12f * std::sin(t * 3.14159f)));
    if (rookFrom_ >= 0) {
        Vec2 ra = squareCenter(rookFrom_), rb = squareCenter(rookTo_);
        chess::Piece rook = b.at(rookTo_);
        pieces::draw(r, rook.type, rook.color == chess::WHITE, lerpf(ra.x, rb.x, t), lerpf(ra.y, rb.y, t) + SQ / 2 - 6, SQ * 0.86f);
    }
}

static std::string clockText(int ms) {
    if (ms < 0) ms = 0;
    int total = (ms + 999) / 1000;
    char buf[16];
    std::sprintf(buf, "%02d:%02d", total / 60, total % 60);
    return buf;
}

void ChessMatchScene::renderPlayerCard(Renderer& r, chess::Color c, int x1, int y1, int x2, int y2) {
    bool white = c == chess::WHITE;
    bool active = !ended_ && ctrl_.sideToMove() == c;
    int accent = white ? col::Player1 : col::Player2;
    float pulse = 0.5f + 0.5f * std::sin(game_.time() * 4);
    if (active) r.fillRoundRect(x1 - 5, y1 - 5, x2 + 5, y2 + 5, 18, col::lerp(col::PanelDark, accent, 0.35f + 0.25f * pulse));
    r.fillRoundRect(x1 + 4, y1 + 6, x2 + 4, y2 + 6, 14, col::Shadow);
    r.fillRoundRect(x1, y1, x2, y2, 14, col::Panel);
    r.hGradientRect(x1 + 8, y1 + 8, x2 - 8, y1 + 54, col::shade(accent, 0.55f), col::Panel, 16);
    r.roundRect(x1, y1, x2, y2, 14, active ? accent : col::rgb(60, 70, 100), active ? 3 : 1);

    // king emblem in a disc
    r.fillCircle(x1 + 46, y1 + 88, 30, white ? col::rgb(70, 80, 110) : col::rgb(200, 190, 170));
    pieces::draw(r, chess::KING, white, (float)x1 + 46, (float)y1 + 112, 52);

    std::string nm = playerName(c);
    int px = r.textWidth(nm, 22, FONT_BOLD) > (x2 - x1 - 30) ? 18 : 22;
    r.text(x1 + 16, y1 + 14, nm, col::White, px, ALIGN_LEFT, FONT_BOLD);
    const std::string& id = game_.data().ids[white ? 0 : 1];
    std::string sub = white ? "Player 1 - White" : "Player 2 - Black";
    if (!id.empty()) sub += "   " + id;
    r.text(x1 + 16, y1 + 38, sub, col::TextDim, 13);

    // clock
    int ms = ctrl_.timeLeftMs(c);
    bool low = ms < 30000;
    int cbg = active ? (low && pulse > 0.5f ? col::rgb(120, 20, 20) : col::rgb(14, 18, 34)) : col::rgb(24, 30, 50);
    r.fillRoundRect(x1 + 92, y1 + 64, x2 - 14, y1 + 110, 10, cbg);
    r.roundRect(x1 + 92, y1 + 64, x2 - 14, y1 + 110, 10, active ? col::Gold : col::rgb(60, 70, 100), 1);
    r.text((x1 + 92 + x2 - 14) / 2, y1 + 87, clockText(ms), active ? (low ? col::rgb(255, 120, 120) : col::GoldLight) : col::TextDim,
           32, ALIGN_CENTER, FONT_MONO, VALIGN_MIDDLE);

    // captured pieces (taken BY this player) + material advantage
    const std::vector<chess::Piece>& cap = ctrl_.capturedBy(c);
    int mat = 0, oppMat = 0;
    for (size_t i = 0; i < cap.size(); ++i) mat += pieces::value(cap[i].type);
    const std::vector<chess::Piece>& opp = ctrl_.capturedBy(white ? chess::BLACK : chess::WHITE);
    for (size_t i = 0; i < opp.size(); ++i) oppMat += pieces::value(opp[i].type);
    r.text(x1 + 16, y1 + 126, "Captured:", col::TextDim, 14);
    for (size_t i = 0; i < cap.size(); ++i) {
        int col_ = (int)i % 9, row = (int)i / 9;
        pieces::draw(r, cap[i].type, cap[i].color == chess::WHITE, (float)x1 + 30 + col_ * 28, (float)y1 + 182 + row * 36, 36);
    }
    if (mat > oppMat) {
        std::ostringstream os;
        os << "+" << (mat - oppMat);
        r.text(x2 - 16, y1 + 126, os.str(), col::Success, 16, ALIGN_RIGHT, FONT_BOLD);
    }
    if (active) {
        bool chk = ctrl_.inCheck();
        std::string tag = chk ? "CHECK!  YOUR MOVE" : "YOUR TURN";
        int tc = chk ? col::Danger : accent;
        int tw = r.textWidth(tag, 15, FONT_BOLD) + 24;
        r.fillRoundRect(x2 - 14 - tw, y2 - 30, x2 - 14, y2 - 8, 11, col::lerp(tc, col::White, 0.15f * pulse));
        r.text(x2 - 14 - tw / 2, y2 - 19, tag, col::White, 15, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    }
}

void ChessMatchScene::renderHistory(Renderer& r) {
    const std::vector<std::string>& san = ctrl_.sanHistory();
    const int x1 = 914, y1 = 124, x2 = 1168, y2 = 412, rowH = 24;
    int rows = ((int)san.size() + 1) / 2;
    int visible = (y2 - y1) / rowH;
    int first = rows > visible ? rows - visible : 0;
    if (san.empty()) {
        r.text((x1 + x2) / 2, y1 + 30, "No moves yet", col::TextDim, 16, ALIGN_CENTER);
        r.text((x1 + x2) / 2, y1 + 56, "White starts the game", col::TextDim, 15, ALIGN_CENTER);
        return;
    }
    // CG: viewport clipping - rows are drawn inside a BGI viewport so the
    // partially visible top row is clipped to the list area.
    r.setViewport(x1, y1, x2, y2);
    for (int row = first; row < rows; ++row) {
        int y = y1 + (row - first) * rowH + ((rows > visible) ? -6 : 0);
        if (row % 2 == 0) r.fillRect(x1, y, x2, y + rowH, col::rgb(26, 35, 60));
        std::ostringstream num;
        num << row + 1 << ".";
        r.text(x1 + 8, y + 4, num.str(), col::TextDim, 16, ALIGN_LEFT, FONT_MONO);
        bool lastW = (size_t)(row * 2) == san.size() - 1, lastB = (size_t)(row * 2 + 1) == san.size() - 1;
        r.text(x1 + 58, y + 4, san[row * 2], lastW ? col::GoldLight : col::Text, 17, ALIGN_LEFT, FONT_MONO);
        if ((size_t)(row * 2 + 1) < san.size())
            r.text(x1 + 156, y + 4, san[row * 2 + 1], lastB ? col::GoldLight : col::Text, 17, ALIGN_LEFT, FONT_MONO);
    }
    r.resetViewport();
}

void ChessMatchScene::renderModal(Renderer& r) {
    if (modal_ == MODAL_NONE || modal_ == MODAL_PROMOTION) return;
    chess::Color side = ctrl_.sideToMove();
    std::string title, l1, l2;
    switch (modal_) {
        case MODAL_UNDO: {
            chess::Color asker = chess::opposite(side);
            title = "TAKE-BACK REQUEST";
            l1 = playerName(asker) + " (" + colorName(asker) + ") wants to undo the last move.";
            l2 = playerName(side) + ", do you agree?  (Y / N)";
            break;
        }
        case MODAL_DRAW:
            title = "DRAW OFFER";
            l1 = playerName(modalAsker_) + " (" + colorName(modalAsker_) + ") offers a draw.";
            l2 = playerName(chess::opposite(modalAsker_)) + ", do you accept?  (Y / N)";
            break;
        case MODAL_RESIGN:
            title = "RESIGN THE GAME?";
            l1 = playerName(modalAsker_) + " (" + colorName(modalAsker_) + "), do you really want to resign?";
            l2 = "Your opponent will be declared the winner.";
            break;
        case MODAL_RESTART:
            title = "RESTART MATCH?";
            l1 = "The current game will be lost.";
            l2 = "Both players must agree to restart.";
            break;
        default: break;
    }
    int x1 = Renderer::W / 2 - 300, y1 = 210, x2 = Renderer::W / 2 + 300, y2 = 452;
    ui::panel(r, x1, y1, x2, y2, title, modal_ == MODAL_RESIGN ? col::Danger : col::Gold);
    r.text(Renderer::W / 2, y1 + 70, l1, col::Text, 19, ALIGN_CENTER);
    r.text(Renderer::W / 2, y1 + 102, l2, col::TextDim, 18, ALIGN_CENTER);
    modalYes_.render(r);
    modalNo_.render(r);
}

void ChessMatchScene::renderPromotion(Renderer& r) {
    if (modal_ != MODAL_PROMOTION) return;
    static const chess::PieceType opts[4] = { chess::QUEEN, chess::ROOK, chess::BISHOP, chess::KNIGHT };
    static const char* labels[4] = { "Q", "R", "B", "N" };
    bool white = ctrl_.sideToMove() == chess::WHITE;
    int x0 = Renderer::W / 2 - 2 * 90 + 5, y0 = 300;
    ui::panel(r, x0 - 30, y0 - 70, x0 + 4 * 90 + 20, y0 + 130, "PAWN PROMOTION");
    for (int i = 0; i < 4; ++i) {
        int x = x0 + i * 90;
        bool h = promoHover_ == i;
        r.fillRoundRect(x, y0, x + 80, y0 + 80, 10, h ? col::GoldLight : col::rgb(222, 205, 175));
        r.roundRect(x, y0, x + 80, y0 + 80, 10, h ? col::Gold : col::GoldDark, 2);
        pieces::draw(r, opts[i], white, (float)x + 40, (float)y0 + 74, h ? 74.0f : 66.0f);
        r.text(x + 40, y0 + 88, labels[i], col::TextDim, 15, ALIGN_CENTER, FONT_BOLD);
    }
}

void ChessMatchScene::renderEndBanner(Renderer& r) {
    if (!ended_) return;
    float t = clampf(endT_ / 0.6f, 0, 1);
    // CG TRANSFORM: banner scales in with an overshoot (easeOutBack).
    float s = easeOutBack(t);
    int cx = BX + 4 * SQ, cy = BY + 4 * SQ - 30;
    int hw = (int)(300 * s), hh = (int)(118 * s);
    if (hw < 4) return;
    bool decisive = ctrl_.result() != chess::RESULT_DRAW;
    int accent = decisive ? col::Gold : col::rgb(170, 190, 220);
    r.fillRoundRect(cx - hw + 6, cy - hh + 8, cx + hw + 6, cy + hh + 8, 16, col::Shadow);
    r.fillRoundRect(cx - hw, cy - hh, cx + hw, cy + hh, 16, col::Panel);
    r.roundRect(cx - hw, cy - hh, cx + hw, cy + hh, 16, accent, 3);
    if (t < 1) return;
    r.textShadow(cx, cy - 92, endTitle(), accent, 40, ALIGN_CENTER, FONT_BOLD, col::Black, 3);
    std::string sub;
    if (decisive) {
        chess::Color w = ctrl_.result() == chess::RESULT_WHITE_WINS ? chess::WHITE : chess::BLACK;
        sub = playerName(w) + " (" + colorName(w) + ") wins!";
    } else {
        sub = std::string("The game is drawn - ") + chess::reasonToString(ctrl_.reason());
    }
    r.text(cx, cy - 26, sub, col::Text, 22, ALIGN_CENTER, FONT_BOLD);
    if (endT_ > 1.0f) btnContinue_.render(r);
}

void ChessMatchScene::render(Renderer& r) {
    if (!bgReady_) {
        buildBackground(r);
        bg_.capture(0, 0, Renderer::W - 1, Renderer::H - 1);
        bgReady_ = true;
    } else {
        bg_.draw(0, 0);
    }
    renderBoard(r);
    renderPieces(r);
    renderPlayerCard(r, chess::BLACK, 18, 74, 302, 306);
    renderPlayerCard(r, chess::WHITE, 18, 378, 302, 610);
    renderHistory(r);
    btnUndo_.render(r); btnDraw_.render(r); btnResign_.render(r);
    btnRestart_.render(r); btnSave_.render(r); btnLoad_.render(r);

    // status line under the board
    std::string status;
    chess::Color side = ctrl_.sideToMove();
    std::ostringstream os;
    if (ended_) os << "Game over  -  " << chess::reasonToString(ctrl_.reason());
    else {
        os << "Move " << ctrl_.board().fullmoveNumber() << "   |   " << colorName(side) << " to move: " << playerName(side);
        if (ctrl_.inCheck()) os << "   |   CHECK!";
    }
    int sc = ctrl_.inCheck() && !ended_ ? col::Danger : col::Text;
    r.fillRoundRect(BX - FRAME, 630, BX + 8 * SQ + FRAME, 662, 14, col::PanelDark);
    r.text(BX + 4 * SQ, 646, os.str(), sc, 17, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    r.text(1041, 624, "Click piece, then target square", col::TextDim, 13, ALIGN_CENTER);
    r.text(1041, 643, "Right-click deselect  |  Esc pause", col::TextDim, 13, ALIGN_CENTER);

    if (introT_ < 2.4f && !ended_) {
        float a = introT_ < 2.0f ? 1.0f : 1.0f - (introT_ - 2.0f) / 0.4f;
        int y = 300;
        r.fillRoundRect(BX + 56, y - 34, BX + 8 * SQ - 56, y + 34, 16, col::lerp(col::Panel, col::PanelDark, 1 - a));
        r.roundRect(BX + 56, y - 34, BX + 8 * SQ - 56, y + 34, 16, col::lerp(col::PanelDark, col::Gold, a), 2);
        r.text(BX + 4 * SQ, y - 12, "Let the match begin!", col::lerp(col::PanelDark, col::GoldLight, a), 26, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
        r.text(BX + 4 * SQ, y + 16, playerName(chess::WHITE) + " (White) to move first", col::lerp(col::PanelDark, col::Text, a), 17, ALIGN_CENTER, FONT_SANS, VALIGN_MIDDLE);
    }
    renderEndBanner(r);
    renderModal(r);
    renderPromotion(r);
    fx_.render(r);
}

// ---------------------------------------------------------------------------
// Debug setups for screenshots / demonstrations.
// ---------------------------------------------------------------------------
void ChessMatchScene::debugSetup(const std::string& tag) {
    newGame();
    introT_ = 5;
    const char* moves[][2] = { {"e2","e4"}, {"e7","e5"}, {"g1","f3"}, {"b8","c6"}, {"f1","c4"}, {"g8","f6"},
                               {"d2","d4"}, {"e5","d4"}, {"e1","g1"}, {"f6","e4"}, {"f1","e1"}, {"d7","d5"} };
    if (tag == "midgame" || tag == "undo") {
        for (int i = 0; i < 12; ++i) ctrl_.tryMove(chess::parseSquare(moves[i][0]), chess::parseSquare(moves[i][1]));
        if (tag == "midgame") { selected_ = chess::parseSquare("c4"); ctrl_.legalMovesFrom(selected_, legal_); hover_ = chess::parseSquare("d5"); }
        else openModal(MODAL_UNDO);
    } else if (tag == "check") {
        ctrl_.startFromFEN("rnbqkbnr/ppp2ppp/8/1B1pp3/4P3/8/PPPP1PPP/RNBQK1NR b KQkq - 1 3");
    } else if (tag == "promotion") {
        ctrl_.startFromFEN("8/4P1k1/8/8/8/8/5K2/8 w - - 0 1");
        promoFrom_ = chess::parseSquare("e7");
        promoTo_ = chess::parseSquare("e8");
        openModal(MODAL_PROMOTION);
    } else if (tag == "mate") {
        const char* fool[][2] = { {"f2","f3"}, {"e7","e5"}, {"g2","g4"}, {"d8","h4"} };
        for (int i = 0; i < 4; ++i) ctrl_.tryMove(chess::parseSquare(fool[i][0]), chess::parseSquare(fool[i][1]));
        checkGameEnd();
        endT_ = 1.5f;
    }
}
