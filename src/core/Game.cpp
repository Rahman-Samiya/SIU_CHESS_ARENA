#include "core/Game.h"
#include "core/Scene.h"
#include "gfx/Color.h"
#include "scenes/MainMenuScene.h"
#include "scenes/InstructionsScene.h"
#include "scenes/CampusScene.h"
#include "scenes/OfficeScene.h"
#include "scenes/RegistrationScene.h"
#include "scenes/CorridorScene.h"
#include "scenes/ChessRoomScene.h"
#include "scenes/ChessMatchScene.h"
#include "scenes/ResultScene.h"
#include "scenes/AwardScene.h"
#include "scenes/PauseScene.h"
#include "scenes/GameOverScene.h"
#include <graphics.h>
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <sstream>

Game::Game()
    : showCollision(false), showFps(false), states_(*this), running_(true),
      time_(0), fps_(60), toastColor_(col::Text), toastTime_(0) {}

void Game::registerScenes() {
    states_.registerScene(MAIN_MENU, new MainMenuScene(*this));
    states_.registerScene(INSTRUCTIONS, new InstructionsScene(*this));
    states_.registerScene(CAMPUS, new CampusScene(*this));
    states_.registerScene(INFORMATION_OFFICE, new OfficeScene(*this));
    states_.registerScene(REGISTRATION, new RegistrationScene(*this));
    states_.registerScene(VOLUNTEER_GUIDE, new CorridorScene(*this));
    states_.registerScene(CHESS_ROOM, new ChessRoomScene(*this));
    states_.registerScene(CHESS_MATCH, new ChessMatchScene(*this));
    states_.registerScene(MATCH_RESULT, new ResultScene(*this));
    states_.registerScene(AWARD_CEREMONY, new AwardScene(*this));
    states_.registerScene(PAUSED, new PauseScene(*this));
    states_.registerScene(GAME_OVER, new GameOverScene(*this));
}

void Game::showToast(const std::string& msg, int color, float seconds) {
    toast_ = msg;
    toastColor_ = color;
    toastTime_ = seconds;
}

void Game::startNewTournament() {
    data_.reset();
    states_.changeState(CAMPUS);
}

void Game::setupDemoData(bool matchDone) {
    data_.reset();
    data_.names[0] = "Arif Hossain";
    data_.names[1] = "Nusrat Jahan";
    data_.ids[0] = "SIU-CC-2026-001";
    data_.ids[1] = "SIU-CC-2026-002";
    data_.registered = true;
    data_.volunteerMet = true;
    data_.judgeBriefingDone = true;
    if (matchDone) {
        data_.result = chess::RESULT_WHITE_WINS;
        data_.reason = chess::REASON_CHECKMATE;
        data_.winnerIndex = 0;
        data_.totalMoves = 37;
        data_.matchFinished = true;
        data_.resultAnnounced = true;
    }
}

void Game::handleGlobalKeys() {
    GameState cur = states_.current();
    bool typing = (cur == REGISTRATION);
    if (input_.pressed(VK_ESCAPE)) {
        if (cur == PAUSED) states_.resume();
        else if (!typing) states_.pause();
    }
    if (input_.pressed(VK_F1)) showCollision = !showCollision;
    if (input_.pressed(VK_F2)) showFps = !showFps;
    if (!typing && input_.pressed('M')) {
        audio_.toggleMute();
        showToast(audio_.muted() ? "Sound muted (M)" : "Sound on (M)", col::TextDim, 1.5f);
    }
}

void Game::renderOverlay() {
    Renderer& r = renderer_;
    if (toastTime_ > 0 && !toast_.empty()) {
        int w = r.textWidth(toast_, 18, FONT_BOLD) + 48;
        int x1 = Renderer::W / 2 - w / 2, y1 = 14;
        float slide = toastTime_ < 0.3f ? toastTime_ / 0.3f : 1.0f;
        y1 = (int)(-50 + (y1 + 50) * slide);
        r.fillRoundRect(x1 + 3, y1 + 3, x1 + w + 3, y1 + 43, 20, col::Shadow);
        r.fillRoundRect(x1, y1, x1 + w, y1 + 40, 20, col::Panel);
        r.roundRect(x1, y1, x1 + w, y1 + 40, 20, toastColor_, 2);
        r.text(Renderer::W / 2, y1 + 20, toast_, toastColor_, 18, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    }
    if (showFps) {
        std::ostringstream os;
        os << (int)(fps_ + 0.5f) << " FPS  |  " << stateName(states_.current());
        r.fillRect(4, Renderer::H - 26, 260, Renderer::H - 4, col::PanelDark);
        r.text(10, Renderer::H - 24, os.str(), col::Success, 16, ALIGN_LEFT, FONT_MONO);
    }
}

// --shot STATE SECONDS OUT.bmp [TAG]
// Opens a scene directly with demo data, simulates it for SECONDS of game time
// without user input and saves the final frame. Used to verify every scene.
int Game::runScreenshot(int argc, char** argv) {
    std::string stateArg = argc > 2 ? argv[2] : "MAIN_MENU";
    float seconds = argc > 3 ? (float)std::atof(argv[3]) : 1.0f;
    std::string out = argc > 4 ? argv[4] : "shot.bmp";
    std::string tag = argc > 5 ? argv[5] : "";
    GameState target = MAIN_MENU;
    for (int i = 0; i < STATE_COUNT; ++i)
        if (stateArg == stateName((GameState)i)) target = (GameState)i;

    bool matchDone = target == MATCH_RESULT || target == AWARD_CEREMONY || tag == "after";
    if (target != MAIN_MENU && target != INSTRUCTIONS) setupDemoData(matchDone);
    if (target == REGISTRATION || target == CAMPUS || target == INFORMATION_OFFICE) {
        if (tag != "registered") data_.registered = false, data_.volunteerMet = false, data_.judgeBriefingDone = false;
    }
    if (tag == "draw") {
        data_.result = chess::RESULT_DRAW;
        data_.reason = chess::REASON_STALEMATE;
        data_.winnerIndex = -1;
    }
    input_.enabled = false;
    states_.forceState(target);
    if (target == PAUSED || tag == "paused") {
        states_.forceState(CAMPUS);
        states_.pause();
    }
    Scene* sc = states_.scene(states_.current() == PAUSED ? states_.pausedFrom() : target);
    if (sc) sc->debugSetup(tag);

    // Optional 7th argument "bench": render every frame and record the real
    // update+render time per frame in bench.txt (performance testing).
    bool bench = argc > 6 && std::strcmp(argv[6], "bench") == 0;
    LARGE_INTEGER freq, a, b;
    QueryPerformanceFrequency(&freq);
    double total = 0, worst = 0;
    int measured = 0;

    const float dt = 1.0f / 60.0f;
    int frames = (int)(seconds * 60);
    for (int f = 0; f <= frames; ++f) {
        QueryPerformanceCounter(&a);
        input_.update();
        states_.update(dt);
        time_ += dt;
        if (toastTime_ > 0) toastTime_ -= dt;
        if (bench || f % 15 == 0 || f == frames) {
            renderer_.beginFrame();
            states_.render(renderer_);
            renderOverlay();
            if (f == frames) renderer_.saveScreenshot(out);
            renderer_.endFrame();
        }
        QueryPerformanceCounter(&b);
        if (bench && f > 5) {      // skip warm-up frames (background caching)
            double ms = (b.QuadPart - a.QuadPart) * 1000.0 / freq.QuadPart;
            total += ms;
            if (ms > worst) worst = ms;
            ++measured;
        }
    }
    if (bench && measured > 0) {
        FILE* fp = std::fopen("bench.txt", "a");
        if (fp) {
            // GDI object count reveals handle leaks over long runs.
            std::fprintf(fp, "%-20s %-10s frames=%d avg=%.2f ms worst=%.2f ms (~%.0f FPS possible) gdi=%lu\n",
                         stateArg.c_str(), tag.c_str(), measured, total / measured, worst, 1000.0 / (total / measured),
                         GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS));
            std::fclose(fp);
        }
    }
    renderer_.shutdown();
    return 0;
}

int Game::run(int argc, char** argv) {
    std::srand((unsigned)std::time(0));
    renderer_.init("SIU CHESS ARENA - Interactive Campus Chess Tournament");
    audio_.init();
    registerScenes();

    if (argc > 1 && std::strcmp(argv[1], "--shot") == 0) return runScreenshot(argc, argv);

    states_.forceState(MAIN_MENU);

    LARGE_INTEGER freq, prev, now;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&prev);
    const double targetFrame = 1.0 / 60.0;

    while (running_) {
        QueryPerformanceCounter(&now);
        double dt = (now.QuadPart - prev.QuadPart) / (double)freq.QuadPart;
        prev = now;
        if (dt > 0.05) dt = 0.05;            // avoid huge jumps after a stall
        time_ += (float)dt;
        if (dt > 0) fps_ = fps_ * 0.95f + (float)(1.0 / dt) * 0.05f;

        input_.update();
        handleGlobalKeys();
        states_.update((float)dt);
        if (toastTime_ > 0) toastTime_ -= (float)dt;

        renderer_.beginFrame();
        states_.render(renderer_);
        renderOverlay();
        renderer_.endFrame();

        // Frame limiter: sleep for whatever remains of this 1/60 s frame.
        LARGE_INTEGER end;
        QueryPerformanceCounter(&end);
        double used = (end.QuadPart - now.QuadPart) / (double)freq.QuadPart;
        if (used < targetFrame) delay((int)((targetFrame - used) * 1000));
    }
    renderer_.shutdown();
    return 0;
}
