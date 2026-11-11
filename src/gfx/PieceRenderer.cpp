#include "gfx/PieceRenderer.h"
#include "gfx/Renderer.h"
#include "gfx/Color.h"
#include "gfx/Transform2D.h"
#include <cmath>
#include <algorithm>

namespace pieces {

namespace {

typedef std::vector<Vec2> Poly;

Poly P(const float* xy, int n) {
    Poly p;
    for (int i = 0; i < n; ++i) p.push_back(Vec2(xy[2 * i], xy[2 * i + 1]));
    return p;
}

// Ellipse approximated by a polygon so it transforms exactly like the rest.
Poly ellipsePoly(float cx, float cy, float rx, float ry, int n = 16) {
    Poly p;
    for (int i = 0; i < n; ++i) {
        float a = 6.2832f * i / n;
        p.push_back(Vec2(cx + std::cos(a) * rx, cy + std::sin(a) * ry));
    }
    return p;
}

// Each shape: polygon + flag whether it is a "detail" drawn in the outline
// color (eye, slit, ...).
struct Shape { Poly poly; bool detail; Shape(const Poly& p, bool d = false) : poly(p), detail(d) {} };

void buildBase(std::vector<Shape>& s, float w) {
    const float base[] = { -w, 0, w, 0, w - 2, -10, -(w - 2), -10 };
    s.push_back(Shape(P(base, 4)));
}

std::vector<Shape> model(chess::PieceType t) {
    std::vector<Shape> s;
    switch (t) {
        case chess::PAWN: {
            buildBase(s, 30);
            const float foot[] = { -24, -10, 24, -10, 17, -19, -17, -19 };
            const float stem[] = { -12, -19, 12, -19, 8, -48, -8, -48 };
            s.push_back(Shape(P(foot, 4)));
            s.push_back(Shape(P(stem, 4)));
            s.push_back(Shape(ellipsePoly(0, -50, 17, 5)));
            s.push_back(Shape(ellipsePoly(0, -66, 15, 15)));
            break;
        }
        case chess::ROOK: {
            buildBase(s, 33);
            const float body[] = { -23, -10, 23, -10, 19, -62, -19, -62 };
            const float top[] = { -26, -60, 26, -60, 26, -84, 16, -84, 16, -75, 6, -75, 6, -84, -6, -84,
                                  -6, -75, -16, -75, -16, -84, -26, -84 };
            s.push_back(Shape(P(body, 4)));
            s.push_back(Shape(P(top, 12)));
            const float line1[] = { -19, -40, 19, -40, 19, -42, -19, -42 };
            s.push_back(Shape(P(line1, 4), true));
            break;
        }
        case chess::KNIGHT: {
            buildBase(s, 31);
            const float head[] = { -22, -10, 26, -10, 26, -30, 22, -52, 15, -68, 5, -82, -1, -90, -5, -82,
                                   -12, -80, -27, -68, -36, -57, -34, -48, -25, -45, -14, -50, -6, -52,
                                   -15, -36, -23, -22 };
            s.push_back(Shape(P(head, 17)));
            s.push_back(Shape(ellipsePoly(-11, -68, 3.5f, 3.5f, 8), true));
            const float mane[] = { 6, -78, 23, -48, 20, -46, 3, -74 };
            s.push_back(Shape(P(mane, 4), true));
            break;
        }
        case chess::BISHOP: {
            buildBase(s, 30);
            const float foot[] = { -21, -10, 21, -10, 11, -32, -11, -32 };
            const float mitre[] = { -14, -37, 14, -37, 18, -52, 14, -66, 6, -76, 0, -80, -6, -76, -14, -66, -18, -52 };
            s.push_back(Shape(P(foot, 4)));
            s.push_back(Shape(ellipsePoly(0, -34, 16, 5)));
            s.push_back(Shape(P(mitre, 9)));
            const float slit[] = { 3, -68, 6, -70, 12, -56, 9, -54 };
            s.push_back(Shape(P(slit, 4), true));
            s.push_back(Shape(ellipsePoly(0, -86, 6, 6, 10)));
            break;
        }
        case chess::QUEEN: {
            buildBase(s, 33);
            const float body[] = { -23, -10, 23, -10, 12, -52, -12, -52 };
            const float crown[] = { -14, -56, 14, -56, 26, -84, 12, -70, 6, -92, 0, -72, -6, -92, -12, -70, -26, -84 };
            s.push_back(Shape(P(body, 4)));
            s.push_back(Shape(ellipsePoly(0, -54, 19, 5)));
            s.push_back(Shape(P(crown, 9)));
            s.push_back(Shape(ellipsePoly(26, -86, 4.5f, 4.5f, 8)));
            s.push_back(Shape(ellipsePoly(6, -94, 4.5f, 4.5f, 8)));
            s.push_back(Shape(ellipsePoly(-6, -94, 4.5f, 4.5f, 8)));
            s.push_back(Shape(ellipsePoly(-26, -86, 4.5f, 4.5f, 8)));
            break;
        }
        case chess::KING: {
            buildBase(s, 33);
            const float body[] = { -23, -10, 23, -10, 13, -54, -13, -54 };
            const float cup[] = { -15, -58, 15, -58, 21, -78, -21, -78 };
            const float crossV[] = { -3.5f, -100, 3.5f, -100, 3.5f, -78, -3.5f, -78 };
            const float crossH[] = { -10, -94, 10, -94, 10, -87, -10, -87 };
            s.push_back(Shape(P(body, 4)));
            s.push_back(Shape(ellipsePoly(0, -56, 19, 5)));
            s.push_back(Shape(P(cup, 4)));
            s.push_back(Shape(ellipsePoly(0, -78, 21, 5)));
            s.push_back(Shape(P(crossV, 4)));
            s.push_back(Shape(P(crossH, 4)));
            break;
        }
        default:
            break;
    }
    return s;
}

// Models are built once and cached per piece type.
const std::vector<Shape>& cachedModel(chess::PieceType t) {
    static std::vector<Shape> cache[7];
    static bool built[7] = { false, false, false, false, false, false, false };
    int i = (int)t;
    if (!built[i]) { cache[i] = model(t); built[i] = true; }
    return cache[i];
}

void drawShapes(Renderer& r, chess::PieceType type, int fill, int outline, int detail,
                float x, float baseY, float size, float angle) {
    if (type == chess::NONE) return;
    // CG TRANSFORM: composite matrix  T(x, baseY) * R(angle) * S(k)
    float k = size / 110.0f;
    Matrix3 m = Matrix3::translation(x, baseY) * Matrix3::rotation(angle) * Matrix3::scaling(k, k);
    int thick = std::max(1, (int)(size / 42.0f));
    const std::vector<Shape>& shapes = cachedModel(type);
    for (size_t i = 0; i < shapes.size(); ++i) {
        Poly p = shapes[i].poly;
        m.applyTo(p);
        if (shapes[i].detail) r.fillPolygon(p, detail);
        else r.fillPolygon(p, fill, outline, thick);
    }
}

} // namespace

void draw(Renderer& r, chess::PieceType type, bool white, float x, float baseY, float size, float angle) {
    int fill = white ? col::rgb(246, 240, 226) : col::rgb(52, 48, 58);
    int outline = white ? col::rgb(60, 50, 40) : col::rgb(16, 14, 20);
    int detail = white ? col::rgb(70, 60, 50) : col::rgb(200, 190, 175);
    drawShapes(r, type, fill, outline, detail, x, baseY, size, angle);
}

void silhouette(Renderer& r, chess::PieceType type, int color, float x, float baseY, float size, float angle) {
    drawShapes(r, type, color, color, color, x, baseY, size, angle);
}

int value(chess::PieceType type) {
    switch (type) {
        case chess::PAWN: return 1;
        case chess::KNIGHT: return 3;
        case chess::BISHOP: return 3;
        case chess::ROOK: return 5;
        case chess::QUEEN: return 9;
        default: return 0;
    }
}

} // namespace pieces
