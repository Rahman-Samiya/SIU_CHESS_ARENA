#include "scenes/CampusScene.h"
#include "core/Game.h"
#include "gfx/Color.h"
#include "gfx/Raster.h"
#include "ui/Widgets.h"
#include <algorithm>
#include <cmath>

// ---- layout constants --------------------------------------------------------
static const float GROUND_FAR = 342.0f;      // y of the ground line at the buildings
static const float GROUND_NEAR = 668.0f;
static const float DOOR_X = 172.0f, DOOR_Y = 378.0f;   // Information Office door (ground point)
static const int HORIZON_Y = 330;

CampusScene::CampusScene(Game& g)
    : Scene(g), bgReady_(false), t_(0), doorOpen_(0), waterTimer_(0), entranceHintCooldown_(0) {
    entering_[0] = entering_[1] = 0;
    // props (trees, benches, lamps, signs ...) - sorted with characters by y
    Prop props[] = {
        { PROP_TREE, 70, 470, 1.15f }, { PROP_TREE, 1130, 452, 1.2f }, { PROP_PALM, 330, 400, 1.0f },
        { PROP_PALM, 880, 400, 1.0f }, { PROP_TREE, 1060, 640, 1.3f }, { PROP_TREE, 40, 650, 1.25f },
        { PROP_BENCH, 300, 560, 1.0f }, { PROP_BENCH, 930, 590, 1.0f }, { PROP_LAMP, 470, 560, 1.0f },
        { PROP_LAMP, 730, 560, 1.0f }, { PROP_LAMP, 470, 400, 0.85f }, { PROP_LAMP, 730, 400, 0.85f },
        { PROP_SIGN, 1010, 520, 1.0f }, { PROP_FLAG, 1000, 370, 1.0f }, { PROP_FOUNTAIN, 600, 470, 1.0f },
        { PROP_FLOWERS, 220, 470, 1.0f }, { PROP_FLOWERS, 820, 650, 1.0f }, { PROP_FLOWERS, 1150, 560, 1.0f }
    };
    for (size_t i = 0; i < sizeof(props) / sizeof(props[0]); ++i) props_.push_back(props[i]);
    for (int i = 0; i < 6; ++i) {
        Cloud c = { frand(0, (float)Renderer::W), frand(14, 34), frand(0.5f, 0.75f), frand(10, 26) };   // sky band above the roofs
        clouds_.push_back(c);
    }
    for (int i = 0; i < 5; ++i) {
        Bird b = { frand(0, (float)Renderer::W), frand(40, 160), frand(40, 70), frand(0, 6) };
        birds_.push_back(b);
    }
    water_.gravity = 900.0f;
    setupCollision();
}

void CampusScene::setupCollision() {
    collision_.clear();
    collision_.setBounds(RectF(10, GROUND_FAR, Renderer::W - 10.0f, GROUND_NEAR));
    collision_.addObstacle(RectF(330, 0, 945, 352), "Main building");
    collision_.addObstacle(RectF(20, 0, 135, 386), "Info office");
    collision_.addObstacle(RectF(210, 0, 318, 386), "Info office");
    collision_.addObstacle(RectF(528, 452, 672, 490), "Fountain");
    for (size_t i = 0; i < props_.size(); ++i) {
        const Prop& p = props_[i];
        switch (p.type) {
            case PROP_TREE:  collision_.addObstacle(RectF(p.x - 10 * p.s, p.y - 8, p.x + 10 * p.s, p.y + 2), "Tree"); break;
            case PROP_PALM:  collision_.addObstacle(RectF(p.x - 8, p.y - 6, p.x + 8, p.y + 2), "Palm"); break;
            case PROP_BENCH: collision_.addObstacle(RectF(p.x - 48, p.y - 14, p.x + 48, p.y + 2), "Bench"); break;
            case PROP_LAMP:  collision_.addObstacle(RectF(p.x - 5, p.y - 5, p.x + 5, p.y + 2), "Lamp"); break;
            case PROP_SIGN:  collision_.addObstacle(RectF(p.x - 112, p.y - 14, p.x + 112, p.y + 2), "Nameboard"); break;
            case PROP_FLAG:  collision_.addObstacle(RectF(p.x - 12, p.y - 8, p.x + 12, p.y + 2), "Flag"); break;
            default: break;
        }
    }
}

void CampusScene::spawnStudents() {
    students_.clear();
    // Each student loops along a waypoint path on the paved areas.
    float paths[4][8] = {
        { 420, 640, 420, 520, 760, 520, 760, 640 },
        { 860, 430, 1150, 430, 1150, 500, 860, 500 },
        { 250, 600, 520, 600, 520, 640, 250, 640 },
        { 690, 380, 520, 380, 520, 420, 690, 420 }
    };
    const char* names[] = { "Student", "Student", "Student", "Student" };
    for (int i = 0; i < 4; ++i) {
        NPC n;
        n.look = randomStudentLook(i * 3 + 1);
        n.name = names[i];
        n.showLabel = false;
        n.speed = 70.0f + i * 12;
        std::vector<Vec2> wp;
        for (int k = 0; k < 4; ++k) wp.push_back(Vec2(paths[i][2 * k], paths[i][2 * k + 1]));
        n.pos = wp[0];
        n.setPath(wp, true);
        students_.push_back(n);
    }
}

void CampusScene::onEnter() {
    setupParticipantLooks(players_[0], players_[1]);
    const TournamentData& d = game_.data();
    for (int i = 0; i < 2; ++i) {
        Player& p = players_[i];
        p.name = d.names[i].empty() ? (i == 0 ? "Player 1" : "Player 2") : d.names[i];
        p.pos = Vec2(528.0f + i * 144, 640);
        p.facing = FACE_UP;
        p.visible = true;
        p.frozen = false;
        p.moving = false;
        p.pose = POSE_STAND;
        p.setSitAmount(0);
        entering_[i] = 0;
    }
    spawnStudents();
    t_ = 0;
    doorOpen_ = 0;
    water_.clear();
}

void CampusScene::update(float dt) {
    t_ += dt;
    InputManager& in = game_.input();

    // ---- ambient animation ----
    for (size_t i = 0; i < clouds_.size(); ++i) {
        clouds_[i].x += clouds_[i].speed * dt;                   // translation
        if (clouds_[i].x > Renderer::W + 120) clouds_[i].x = -120;
    }
    for (size_t i = 0; i < birds_.size(); ++i) {
        birds_[i].x += birds_[i].speed * dt;
        birds_[i].phase += dt * 8;
        if (birds_[i].x > Renderer::W + 30) { birds_[i].x = -30; birds_[i].y = frand(40, 160); }
    }
    waterTimer_ -= dt;
    if (waterTimer_ <= 0) {
        water_.emitFountain(600, 434, 6, col::rgb(170, 220, 255));
        waterTimer_ = 0.05f;
    }
    water_.update(dt);
    doorOpen_ = std::max(0.0f, doorOpen_ - dt);
    if (entranceHintCooldown_ > 0) entranceHintCooldown_ -= dt;

    for (size_t i = 0; i < students_.size(); ++i) {
        NPC& n = students_[i];
        n.scale = Character::depthScale(n.pos.y, GROUND_FAR, GROUND_NEAR, 0.78f, 1.12f);
        n.updatePath(dt);
    }

    std::vector<Character*> others;
    for (int i = 0; i < 2; ++i) others.push_back(&players_[i]);
    for (size_t i = 0; i < students_.size(); ++i) others.push_back(&students_[i]);

    for (int i = 0; i < 2; ++i) {
        Player& p = players_[i];
        p.scale = Character::depthScale(p.pos.y, GROUND_FAR, GROUND_NEAR, 0.78f, 1.12f);
        if (entering_[i] == 0) {
            p.handleInput(in, collision_, others, dt);
            Vec2 d = p.pos - Vec2(DOOR_X, DOOR_Y);
            if (d.length() < 75 && p.interactPressed(in)) {
                entering_[i] = 1;
                doorOpen_ = 1.2f;
                game_.audio().play(SFX_DOOR);
            }
            // Friendly hint if someone walks to the main building entrance.
            if (std::fabs(p.pos.x - 600) < 60 && p.pos.y < 380 && entranceHintCooldown_ <= 0) {
                game_.showToast("Registration is at the INFORMATION OFFICE (left building)", col::Warning);
                entranceHintCooldown_ = 6.0f;
            }
        } else if (entering_[i] == 1) {
            // Scripted walk through the door: translate toward the doorway.
            Vec2 target(DOOR_X, DOOR_Y - 14);
            Vec2 d = target - p.pos;
            float dist = d.length();
            float step = p.speed * p.scale * dt;
            if (dist <= step) {
                p.visible = false;
                entering_[i] = 2;
                doorOpen_ = 0.6f;
            } else {
                p.pos = p.pos + d * (step / dist);
                p.moving = true;
                p.faceTowards(target);
                if (std::fabs(d.y) > 4) p.facing = FACE_UP;
            }
            p.update(dt);
        }
    }

    if (entering_[0] == 2 && entering_[1] == 2) game_.states().changeState(INFORMATION_OFFICE);
}

// ---------------------------------------------------------------------------
// Static scenery (cached)
// ---------------------------------------------------------------------------
static void quad(Renderer& r, float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, int c, int outline = -1) {
    std::vector<Vec2> q(4);
    q[0] = Vec2(x1, y1); q[1] = Vec2(x2, y2); q[2] = Vec2(x3, y3); q[3] = Vec2(x4, y4);
    if (outline < 0) r.fillPolygon(q, c);
    else r.fillPolygon(q, c, outline, 1);
}

void CampusScene::buildBackground(Renderer& r) {
    // ---- sky and far scenery ----
    r.gradientRect(0, 0, Renderer::W, HORIZON_Y, col::rgb(90, 160, 235), col::rgb(200, 230, 250), 48);
    // CG ALGORITHM: midpoint circle - the sun (filled spans + outline ring).
    raster::fillCircleMidpoint(1100, 70, 34, col::rgb(255, 236, 140));
    raster::fillCircleMidpoint(1100, 70, 28, col::rgb(255, 248, 200));
    raster::circleMidpoint(1100, 70, 40, col::rgb(255, 225, 120));
    // distant hills (tea-garden hills of Sylhet)
    for (int i = 0; i < 7; ++i) r.fillEllipse(i * 200 - 20, HORIZON_Y + 10, 170, 70, col::rgb(110, 165, 120));
    for (int i = 0; i < 9; ++i) r.fillEllipse(i * 150 + 40, HORIZON_Y + 16, 110, 40, col::rgb(80, 145, 95));

    // ---- lawn ----
    r.gradientRect(0, HORIZON_Y, Renderer::W, Renderer::H, col::rgb(110, 175, 80), col::rgb(70, 140, 55), 40);
    // grass texture with DDA strokes
    std::srand(11);
    for (int i = 0; i < 260; ++i) {
        int x = std::rand() % Renderer::W, y = HORIZON_Y + 20 + std::rand() % (Renderer::H - HORIZON_Y - 20);
        raster::lineDDA(x, y, x + (std::rand() % 5) - 2, y - 4, col::rgb(60, 125, 45));
    }

    // ---- paths (perspective trapezoids) ----
    int pave = col::rgb(214, 196, 168), paveEdge = col::rgb(160, 140, 115);
    // CG ALGORITHM: scan-line polygon fill - main walkway (perspective trapezoid).
    std::vector<Vec2> walk(4);
    walk[0] = Vec2(545, 345); walk[1] = Vec2(655, 345); walk[2] = Vec2(760, Renderer::H); walk[3] = Vec2(440, Renderer::H);
    raster::fillPolygonScanline(walk, pave);
    // plaza ellipse around the fountain + front court
    r.fillEllipse(600, 470, 190, 62, pave);
    r.fillRect(330, 345, 945, 378, pave);
    // branch path to the Information Office
    quad(r, 330, 352, 330, 402, 120, 412, 120, 378, pave);
    quad(r, 330, 452, 430, 452, 430, 492, 330, 470, pave);
    // CG ALGORITHM: Bresenham lines - paving joints on the walkway.
    for (int k = 1; k < 12; ++k) {
        float y = 345 + k * (Renderer::H - 345) / 12.0f;
        float t = (y - 345) / (Renderer::H - 345.0f);
        int xl = (int)(545 - 105 * t), xr = (int)(655 + 105 * t);
        if (y > 405 && y < 535) continue;      // plaza area
        raster::lineBresenham(xl, (int)y, xr, (int)y, paveEdge);
    }
    // CG ALGORITHM: thick Bresenham line (square brush) - walkway kerbs.
    raster::thickLineBresenham(545, 345, 440, Renderer::H - 1, 3, paveEdge);
    raster::thickLineBresenham(655, 345, 760, Renderer::H - 1, 3, paveEdge);
    r.ellipse(600, 470, 190, 62, paveEdge, 1);
    r.ellipse(600, 470, 150, 46, paveEdge, 1);

    // flower hedges along the main building
    for (int i = 0; i < 20; ++i) {
        int x = 345 + i * 30;
        if (x > 520 && x < 680) continue;
        r.fillEllipse(x, 384, 16, 9, col::rgb(50, 120, 50));
        r.fillCircle(x - 5, 380, 3, i % 2 ? col::rgb(240, 80, 110) : col::rgb(255, 210, 60));
        r.fillCircle(x + 6, 383, 3, col::rgb(255, 255, 255));
    }

    // ---- MAIN BUILDING (pseudo-3D: front face + oblique side face + roof) ----
    int brick = col::rgb(184, 92, 64), brickDark = col::rgb(140, 66, 46), cream = col::rgb(240, 228, 205);
    // side face (oblique projection: depth vector = (+70, -30))
    quad(r, 860, 92, 930, 62, 930, 312, 860, 342, brickDark, col::rgb(100, 50, 35));
    // roof top face
    quad(r, 330, 92, 860, 92, 930, 62, 400, 62, col::rgb(200, 190, 175), col::rgb(150, 140, 125));
    // front face
    r.fillRect(340, 92, 860, 342, brick);
    r.rect(340, 92, 860, 342, col::rgb(110, 55, 38), 1);
    // horizontal cream bands (floor slabs)
    for (int f = 0; f < 4; ++f) {
        int y = 150 + f * 50;
        r.fillRect(340, y, 860, y + 6, cream);
        quad(r, 860, (float)y, 930, (float)y - 30, 930, (float)y - 24, 860, (float)y + 6, col::rgb(200, 188, 165));
    }
    // windows
    for (int f = 0; f < 4; ++f)
        for (int c = 0; c < 13; ++c) {
            int x = 352 + c * 39, y = 160 + f * 50;
            if (f == 3 && c >= 5 && c <= 7) continue;      // entrance
            r.fillRect(x, y + 4, x + 26, y + 36, col::rgb(120, 170, 210));
            r.fillRect(x, y + 4, x + 26, y + 14, col::rgb(170, 210, 240));
            r.rect(x, y + 4, x + 26, y + 36, cream, 1);
            r.line(x + 13, y + 4, x + 13, y + 36, cream, 1);
        }
    // side windows (parallelograms on the oblique face)
    for (int f = 0; f < 4; ++f)
        for (int c = 0; c < 2; ++c) {
            float x = 872 + c * 28, y = 160 + f * 50 - (x - 860) * 30 / 70.0f;
            quad(r, x, y + 6, x + 18, y - 2, x + 18, y + 26, x, y + 34, col::rgb(90, 130, 170));
        }
    // nameboard band
    r.fillRect(352, 100, 848, 142, col::SiuGreen);
    r.rect(352, 100, 848, 142, col::GoldLight, 2);
    r.textShadow(600, 109, "SYLHET INTERNATIONAL UNIVERSITY", col::GoldLight, 22, ALIGN_CENTER, FONT_BOLD, col::rgb(0, 50, 30), 2);
    // crest above the roof: circle outline + boundary fill
    r.fillRect(560, 40, 640, 92, cream);
    quad(r, 640, 40, 660, 32, 660, 84, 640, 92, col::rgb(200, 188, 165));
    // CG ALGORITHM: midpoint circle outline + 4-connected boundary fill (SIU crest).
    raster::circleMidpoint(600, 64, 22, col::SiuMaroon);
    raster::circleMidpoint(600, 64, 21, col::SiuMaroon);
    raster::boundaryFill4(600, 64, col::SiuGreen, col::SiuMaroon);
    r.text(600, 64, "SIU", col::GoldLight, 18, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    // entrance: canopy, glass doors, steps
    r.fillRect(540, 292, 660, 342, col::rgb(60, 90, 110));
    for (int k = 0; k < 4; ++k) {
        int x = 546 + k * 28;
        r.fillRect(x, 298, x + 22, 342, col::rgb(130, 190, 220));
        r.line(x + 4, 302, x + 4, 330, col::rgb(220, 240, 255), 1);
    }
    quad(r, 525, 282, 675, 282, 690, 296, 510, 296, col::rgb(230, 222, 205), col::rgb(150, 140, 125));
    r.fillRect(510, 296, 690, 300, col::rgb(170, 160, 145));
    r.fillRect(525, 342, 675, 348, col::rgb(200, 195, 185));
    r.fillRect(518, 348, 682, 354, col::rgb(185, 180, 170));

    // ---- INFORMATION OFFICE annex (left) ----
    int wall = col::rgb(236, 224, 196), wallDark = col::rgb(196, 182, 152);
    quad(r, 300, 230, 330, 214, 330, 368, 300, 384, wallDark, col::rgb(150, 135, 110));     // side face
    quad(r, 22, 230, 300, 230, 330, 214, 52, 214, col::rgb(160, 70, 60), col::rgb(110, 50, 40)); // roof
    r.fillRect(30, 230, 300, 384, wall);
    r.rect(30, 230, 300, 384, col::rgb(150, 135, 110), 1);
    r.fillRect(22, 222, 308, 232, col::rgb(170, 75, 62));
    // windows
    for (int k = 0; k < 2; ++k) {
        int x = 50 + k * 190;
        r.fillRect(x, 286, x + 48, 340, col::rgb(120, 170, 210));
        r.rect(x, 286, x + 48, 340, col::rgb(120, 90, 60), 2);
        r.line(x + 24, 286, x + 24, 340, col::rgb(120, 90, 60), 2);
        r.fillRect(x - 4, 340, x + 52, 346, col::rgb(150, 120, 90));
        r.fillEllipse(x + 12, 344, 10, 5, col::rgb(60, 140, 60));
        r.fillEllipse(x + 36, 344, 10, 5, col::rgb(60, 140, 60));
    }
    // signboard
    r.fillRect(78, 240, 266, 274, col::rgb(25, 70, 140));
    r.rect(78, 240, 266, 274, col::White, 2);
    r.text(172, 249, "INFORMATION OFFICE", col::White, 14, ALIGN_CENTER, FONT_BOLD);
    r.circle(172, 300, 13, col::rgb(25, 70, 140), 2);
    // CG ALGORITHM: 4-connected flood fill - recolours the wall-coloured
    // interior of the "i" badge (only pixels of the seed's original colour).
    raster::floodFill4(172, 300, col::rgb(255, 255, 240));
    r.text(172, 289, "i", col::rgb(25, 70, 140), 20, ALIGN_CENTER, FONT_BOLD);
    // doorstep
    r.fillRect(136, 384, 208, 392, col::rgb(190, 185, 175));
    // poster beside the door
    r.fillRect(214, 300, 236, 334, col::rgb(255, 245, 220));
    r.rect(214, 300, 236, 334, col::GoldDark, 1);
    r.fillRect(217, 304, 233, 314, col::SiuMaroon);
    r.text(225, 318, "Chess", col::rgb(60, 40, 30), 9, ALIGN_CENTER);
}

// ---------------------------------------------------------------------------
// Dynamic props (sorted with characters)
// ---------------------------------------------------------------------------
void CampusScene::drawProp(Renderer& r, const Prop& p) {
    float s = p.s * Character::depthScale(p.y, GROUND_FAR, GROUND_NEAR, 0.8f, 1.1f);
    int x = (int)p.x, y = (int)p.y;
    switch (p.type) {
        case PROP_TREE: {
            r.fillEllipse(x, y, (int)(34 * s), (int)(9 * s), col::rgb(55, 105, 45));
            r.fillRect(x - (int)(7 * s), y - (int)(62 * s), x + (int)(7 * s), y, col::rgb(110, 75, 45));
            int g1 = col::rgb(50, 125, 55), g2 = col::rgb(70, 155, 70), g3 = col::rgb(105, 185, 90);
            float sway = std::sin(t_ * 1.3f + p.x) * 2 * s;
            r.fillCircle(x - (int)(22 * s + sway), y - (int)(78 * s), (int)(26 * s), g1);
            r.fillCircle(x + (int)(22 * s - sway), y - (int)(80 * s), (int)(26 * s), g1);
            r.fillCircle(x + (int)sway, y - (int)(104 * s), (int)(32 * s), g2);
            r.fillCircle(x - (int)(10 * s) + (int)sway, y - (int)(112 * s), (int)(14 * s), g3);
            break;
        }
        case PROP_PALM: {
            r.fillEllipse(x, y, (int)(20 * s), (int)(6 * s), col::rgb(55, 105, 45));
            for (int k = 0; k < 6; ++k)
                r.fillCircle(x + (int)(k * 1.5f * s), y - (int)(k * 14 * s), (int)(6 * s), col::rgb(140, 100, 60));
            float sway = std::sin(t_ * 1.6f + p.x) * 0.08f;
            Vec2 top((float)x + 9 * s, (float)y - 84 * s);
            for (int k = 0; k < 6; ++k) {
                // CG TRANSFORM: rotation - palm fronds rotated about the crown.
                float a = -2.9f + k * 0.55f + sway;
                Matrix3 m = Matrix3::rotationAbout(top.x, top.y, a);
                std::vector<Vec2> leaf(3);
                leaf[0] = m.apply(Vec2(top.x, top.y - 4 * s));
                leaf[1] = m.apply(Vec2(top.x + 46 * s, top.y + 6 * s));
                leaf[2] = m.apply(Vec2(top.x, top.y + 5 * s));
                r.fillPolygon(leaf, k % 2 ? col::rgb(60, 150, 70) : col::rgb(40, 125, 55));
            }
            break;
        }
        case PROP_BENCH: {
            int wood = col::rgb(150, 95, 55), woodD = col::rgb(110, 65, 35);
            r.fillEllipse(x, y, 52, 7, col::rgb(60, 110, 50));
            r.fillRect(x - 44, y - 14, x - 38, y, col::rgb(60, 60, 65));
            r.fillRect(x + 38, y - 14, x + 44, y, col::rgb(60, 60, 65));
            std::vector<Vec2> seat(4);
            seat[0] = Vec2((float)x - 50, (float)y - 22); seat[1] = Vec2((float)x + 50, (float)y - 22);
            seat[2] = Vec2((float)x + 46, (float)y - 14); seat[3] = Vec2((float)x - 46, (float)y - 14);
            r.fillPolygon(seat, wood, woodD);
            r.fillRect(x - 50, y - 44, x + 50, y - 36, wood);
            r.fillRect(x - 50, y - 34, x + 50, y - 28, woodD);
            r.fillRect(x - 46, y - 44, x - 42, y - 22, col::rgb(60, 60, 65));
            r.fillRect(x + 42, y - 44, x + 46, y - 22, col::rgb(60, 60, 65));
            break;
        }
        case PROP_LAMP: {
            int h = (int)(110 * s);
            r.fillRect(x - 3, y - h, x + 3, y, col::rgb(50, 55, 65));
            r.fillRect(x - 7, y - 6, x + 7, y, col::rgb(40, 45, 55));
            r.fillCircle(x, y - h - 6, (int)(9 * s), col::rgb(255, 245, 200));
            r.circle(x, y - h - 6, (int)(9 * s), col::rgb(50, 55, 65), 2);
            break;
        }
        case PROP_SIGN: {
            // stone nameboard: front face + top face (pseudo-3D block)
            r.fillEllipse(x, y + 2, 120, 8, col::rgb(60, 110, 50));
            r.fillRect(x - 112, y - 70, x + 112, y, col::rgb(150, 145, 140));
            std::vector<Vec2> top(4);
            top[0] = Vec2((float)x - 112, (float)y - 70); top[1] = Vec2((float)x + 112, (float)y - 70);
            top[2] = Vec2((float)x + 104, (float)y - 78); top[3] = Vec2((float)x - 104, (float)y - 78);
            r.fillPolygon(top, col::rgb(185, 180, 175));
            r.fillRect(x - 104, y - 64, x + 104, y - 8, col::SiuGreen);
            r.rect(x - 104, y - 64, x + 104, y - 8, col::GoldLight, 1);
            r.text(x, y - 60, "SYLHET INTERNATIONAL", col::GoldLight, 13, ALIGN_CENTER, FONT_BOLD);
            r.text(x, y - 43, "UNIVERSITY", col::GoldLight, 13, ALIGN_CENTER, FONT_BOLD);
            r.text(x, y - 25, "Shamimabad, Sylhet", col::rgb(220, 240, 225), 12, ALIGN_CENTER);
            break;
        }
        case PROP_FLAG: {
            r.fillEllipse(x, y, 16, 5, col::rgb(120, 120, 120));
            r.fillRect(x - 2, y - 190, x + 2, y, col::rgb(200, 200, 205));
            r.fillCircle(x, y - 192, 4, col::Gold);
            // Waving flag: top/bottom edges displaced by a travelling sine wave.
            std::vector<Vec2> flag;
            const int N = 10;
            float fx = (float)x + 2, fy = (float)y - 186, fw = 90, fh = 56;
            for (int k = 0; k <= N; ++k) {
                float u = k / (float)N;
                flag.push_back(Vec2(fx + u * fw, fy + std::sin(t_ * 5 - u * 6) * 5 * u));
            }
            for (int k = N; k >= 0; --k) {
                float u = k / (float)N;
                flag.push_back(Vec2(fx + u * fw, fy + fh + std::sin(t_ * 5 - u * 6) * 5 * u));
            }
            r.fillPolygon(flag, col::rgb(0, 106, 78));
            float cu = 0.45f;
            r.fillCircle((int)(fx + cu * fw), (int)(fy + fh / 2 + std::sin(t_ * 5 - cu * 6) * 5 * cu), 15, col::rgb(244, 42, 65));
            break;
        }
        case PROP_FOUNTAIN: {
            r.fillEllipse(x, y + 4, 74, 24, col::rgb(150, 150, 155));
            r.fillEllipse(x, y, 70, 22, col::rgb(190, 190, 195));
            r.fillEllipse(x, y - 2, 60, 17, col::rgb(80, 150, 210));
            float ripple = std::sin(t_ * 3) * 4;
            r.ellipse(x, y - 2, (int)(40 + ripple), (int)(11 + ripple / 3), col::rgb(170, 215, 245), 1);
            r.fillRect(x - 6, y - 36, x + 6, y - 2, col::rgb(190, 190, 195));
            r.fillEllipse(x, y - 36, 22, 7, col::rgb(170, 170, 178));
            r.fillEllipse(x, y - 38, 18, 5, col::rgb(90, 160, 215));
            water_.render(r);
            break;
        }
        case PROP_FLOWERS: {
            r.fillEllipse(x, y, 46, 14, col::rgb(120, 80, 50));
            r.fillEllipse(x, y - 3, 42, 11, col::rgb(50, 120, 50));
            int cols[] = { col::rgb(240, 80, 110), col::rgb(255, 210, 60), col::rgb(250, 250, 250), col::rgb(190, 90, 220) };
            for (int k = 0; k < 9; ++k) {
                int fx = x - 34 + k * 8 + ((k * 7) % 5), fy = y - 6 - ((k * 5) % 7);
                r.fillCircle(fx, fy, 3, cols[k % 4]);
            }
            break;
        }
    }
}

// Clouds, birds and rotating sun rays.
void CampusScene::drawSky(Renderer& r) {
    // CG TRANSFORM: rotation - sun rays rotated about the sun center.
    Matrix3 m = Matrix3::rotationAbout(1100, 70, t_ * 0.3f);
    for (int k = 0; k < 12; ++k) {
        float a = k * 6.2832f / 12;
        Vec2 p1 = m.apply(Vec2(1100 + std::cos(a) * 46, 70 + std::sin(a) * 46));
        Vec2 p2 = m.apply(Vec2(1100 + std::cos(a) * 60, 70 + std::sin(a) * 60));
        r.line((int)p1.x, (int)p1.y, (int)p2.x, (int)p2.y, col::rgb(255, 225, 120), 3);
    }
    for (size_t i = 0; i < clouds_.size(); ++i) {
        const Cloud& c = clouds_[i];
        int x = (int)c.x, y = (int)c.y;
        float s = c.s;
        r.fillEllipse(x + 4, y + 10, (int)(62 * s), (int)(14 * s), col::rgb(175, 205, 230));
        r.fillEllipse(x, y, (int)(55 * s), (int)(18 * s), col::White);
        r.fillCircle(x - (int)(20 * s), y - (int)(8 * s), (int)(20 * s), col::White);
        r.fillCircle(x + (int)(14 * s), y - (int)(14 * s), (int)(24 * s), col::White);
    }
    for (size_t i = 0; i < birds_.size(); ++i) {
        const Bird& b = birds_[i];
        int flap = (int)(std::sin(b.phase) * 6);
        int x = (int)b.x, y = (int)b.y;
        r.line(x - 9, y - flap, x, y, col::rgb(40, 40, 50), 2);
        r.line(x, y, x + 9, y - flap, col::rgb(40, 40, 50), 2);
    }
}

struct DrawItem { float y; int kind; int index; };
static bool byY(const DrawItem& a, const DrawItem& b) { return a.y < b.y; }

void CampusScene::render(Renderer& r) {
    if (!bgReady_) {
        buildBackground(r);
        bg_.capture(0, 0, Renderer::W - 1, Renderer::H - 1);
        bgReady_ = true;
    } else {
        bg_.draw(0, 0);
    }
    drawSky(r);

    // Information Office door (opens while someone enters)
    float open = clampf(doorOpen_ / 0.3f, 0, 1);
    r.fillRect(142, 318, 202, 384, col::rgb(40, 30, 25));
    int dw = (int)(28 * (1 - open));
    r.fillRect(144, 320, 144 + dw, 384, col::rgb(130, 85, 50));
    r.fillRect(200 - dw, 320, 200, 384, col::rgb(130, 85, 50));
    if (dw > 4) { r.fillCircle(144 + dw - 4, 352, 2, col::Gold); r.fillCircle(200 - dw + 4, 352, 2, col::Gold); }
    r.rect(140, 316, 204, 384, col::rgb(90, 60, 40), 2);

    // Painter's algorithm: props and characters sorted by ground y.
    std::vector<DrawItem> items;
    for (size_t i = 0; i < props_.size(); ++i) { DrawItem d = { props_[i].y, 0, (int)i }; items.push_back(d); }
    for (size_t i = 0; i < students_.size(); ++i) { DrawItem d = { students_[i].pos.y, 1, (int)i }; items.push_back(d); }
    for (int i = 0; i < 2; ++i) { DrawItem d = { players_[i].pos.y, 2, i }; items.push_back(d); }
    std::sort(items.begin(), items.end(), byY);
    float time = game_.time();
    for (size_t i = 0; i < items.size(); ++i) {
        if (items[i].kind == 0) drawProp(r, props_[items[i].index]);
        else if (items[i].kind == 1) students_[items[i].index].render(r, time);
        else players_[items[i].index].render(r, time);
    }

    if (game_.showCollision) collision_.debugDraw(r);

    // ---- UI ----
    int inside = (entering_[0] == 2) + (entering_[1] == 2);
    if (inside == 0)
        ui::objective(r, "OBJECTIVE", "Both players: walk to the INFORMATION OFFICE (left building) and press your interact key at its door.");
    else
        ui::objective(r, "OBJECTIVE", "One participant is inside. The other player must also enter the Information Office.");

    for (int i = 0; i < 2; ++i) {
        const Player& p = players_[i];
        if (entering_[i] != 0) continue;
        if ((p.pos - Vec2(DOOR_X, DOOR_Y)).length() < 75) {
            Vec2 h = p.headTop();
            ui::interactPrompt(r, (int)h.x, (int)h.y - 26, p.controls().interactLabel, "Enter Information Office", game_.time());
        }
    }
    if (t_ < 3.5f) {
        float a = t_ < 3.0f ? 1.0f : (3.5f - t_) / 0.5f;
        int y = 120;
        r.fillRoundRect(Renderer::W / 2 - 260, y, Renderer::W / 2 + 260, y + 64, 18, col::lerp(col::rgb(90, 160, 235), col::PanelDark, a));
        r.text(Renderer::W / 2, y + 8, "SCENE 1", col::lerp(col::rgb(90, 160, 235), col::Gold, a), 16, ALIGN_CENTER, FONT_BOLD);
        r.text(Renderer::W / 2, y + 28, "SIU Campus - Main Entrance", col::lerp(col::rgb(90, 160, 235), col::White, a), 24, ALIGN_CENTER, FONT_BOLD);
    }
    ui::hintBar(r, "P1: W A S D + E      P2: Arrow keys + Enter      Esc: Pause      F1: Collision boxes");
}

void CampusScene::debugSetup(const std::string& tag) {
    if (tag == "door") {
        players_[0].pos = Vec2(180, 430);
        players_[0].facing = FACE_UP;
        players_[1].pos = Vec2(300, 470);
        players_[1].facing = FACE_LEFT;
    } else if (tag == "inside") {
        entering_[0] = 2;
        players_[0].visible = false;
        players_[1].pos = Vec2(400, 520);
        players_[1].facing = FACE_LEFT;
    }
    t_ = 4;
}
