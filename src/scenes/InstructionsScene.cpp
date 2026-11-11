#include "scenes/InstructionsScene.h"
#include "core/Game.h"
#include "gfx/Color.h"
#include <windows.h>

InstructionsScene::InstructionsScene(Game& g) : Scene(g) {
    back_.set(Renderer::W / 2 - 120, Renderer::H - 74, 240, 50, "Back to Menu", col::Gold);
}

void InstructionsScene::update(float dt) {
    InputManager& in = game_.input();
    if (back_.update(in, dt, &game_.audio()) || in.pressed(VK_ESCAPE) || in.pressed(VK_RETURN) || in.pressed(VK_BACK))
        game_.states().changeState(MAIN_MENU);
}

static void keyLine(Renderer& r, int x, int y, const char* keysText, const char* what) {
    int kx = x;
    std::string k(keysText);
    size_t start = 0;
    while (start <= k.size()) {
        size_t sp = k.find(' ', start);
        std::string one = k.substr(start, sp == std::string::npos ? std::string::npos : sp - start);
        if (!one.empty()) kx += ui::keyCap(r, kx, y, one, 13) + 5;
        if (sp == std::string::npos) break;
        start = sp + 1;
    }
    r.text(kx + 8, y + 2, what, col::Text, 16);
}

void InstructionsScene::render(Renderer& r) {
    r.gradientRect(0, 0, Renderer::W, Renderer::H, col::rgb(24, 32, 60), col::rgb(8, 10, 22), 40);
    r.textShadow(Renderer::W / 2, 18, "HOW TO PLAY", col::GoldLight, 40, ALIGN_CENTER, FONT_BOLD, col::Black, 3);

    // ---- story ----
    ui::panel(r, 30, 80, 585, 340, "THE TOURNAMENT STORY");
    const char* steps[] = {
        "1. Campus entrance - walk to the Information Office",
        "2. Talk to Ms. Tahmina and register both players",
        "3. Follow the volunteer Rafi to the C Lab",
        "4. Meet the judge Mr. Kamal and take your seats",
        "5. Play the final: Player 1 = White, Player 2 = Black",
        "6. The judge announces the result",
        "7. Prize-giving ceremony for the champion"
    };
    for (int i = 0; i < 7; ++i) r.text(52, 136 + i * 28, steps[i], col::Text, 17);

    // ---- controls ----
    ui::panel(r, 615, 80, 1170, 340, "CONTROLS");
    r.text(640, 130, "Player 1 (White)", col::Player1, 18, ALIGN_LEFT, FONT_BOLD);
    keyLine(r, 640, 158, "W A S D", "move");
    keyLine(r, 640, 192, "E", "interact / talk / sit");
    r.text(905, 130, "Player 2 (Black)", col::Player2, 18, ALIGN_LEFT, FONT_BOLD);
    keyLine(r, 905, 158, "Up Down Left Right", "");
    r.text(905, 186, "arrow keys move", col::Text, 16);
    keyLine(r, 905, 210, "Enter", "interact / talk");
    r.text(640, 250, "Global", col::Gold, 18, ALIGN_LEFT, FONT_BOLD);
    keyLine(r, 640, 278, "Esc", "pause");
    keyLine(r, 772, 278, "M", "mute");
    keyLine(r, 880, 278, "F1", "collisions");
    keyLine(r, 1040, 278, "F2", "FPS");
    r.text(640, 312, "Dialogue: E / Enter / Space / mouse click to continue", col::TextDim, 15);

    // ---- chess ----
    ui::panel(r, 30, 360, 1170, 590, "CHESS MATCH RULES");
    const char* left[] = {
        "Both players use the mouse on their own turn.",
        "Click your piece, then one of the highlighted squares.",
        "Dots = quiet moves, red corners = captures.",
        "Castling: move the king two squares toward the rook.",
        "En passant and promotion (choose Q, R, B or N) supported."
    };
    const char* right[] = {
        "Checkmate wins. Stalemate is a draw.",
        "Draws: threefold repetition, 50-move rule,",
        "insufficient material, or agreement.",
        "Undo and Restart need BOTH players to agree.",
        "10-minute clock per player. Save / Load the match."
    };
    for (int i = 0; i < 5; ++i) {
        r.text(56, 414 + i * 32, left[i], col::Text, 17);
        r.text(620, 414 + i * 32, right[i], col::Text, 17);
    }
    back_.render(r);
}
