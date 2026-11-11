#include "gfx/Raster.h"
#include <graphics.h>
#include <cmath>
#include <cstdlib>
#include <algorithm>

namespace raster {

static inline int roundi(float v) { return (int)std::floor(v + 0.5f); }

void hspan(int x1, int x2, int y, int color) {
    if (x2 < x1) std::swap(x1, x2);
    setfillstyle(SOLID_FILL, color);
    bar(x1, y, x2 + 1, y + 1);
}

// ---------------------------------------------------------------------------
// DDA: step along the major axis one pixel at a time and increment the other
// coordinate by the (floating point) slope.
// ---------------------------------------------------------------------------
void lineDDA(int x1, int y1, int x2, int y2, int color) {
    int dx = x2 - x1, dy = y2 - y1;
    int steps = std::max(std::abs(dx), std::abs(dy));
    if (steps == 0) { putpixel(x1, y1, color); return; }
    float xInc = dx / (float)steps, yInc = dy / (float)steps;
    float x = (float)x1, y = (float)y1;
    for (int i = 0; i <= steps; ++i) {
        putpixel(roundi(x), roundi(y), color);
        x += xInc;
        y += yInc;
    }
}

// ---------------------------------------------------------------------------
// Bresenham: integer decision variable err = dx - dy decides whether to step
// in x, in y, or both. Works for all eight octants.
// ---------------------------------------------------------------------------
void lineBresenham(int x1, int y1, int x2, int y2, int color) {
    int dx = std::abs(x2 - x1), dy = std::abs(y2 - y1);
    int sx = x1 < x2 ? 1 : -1, sy = y1 < y2 ? 1 : -1;
    int err = dx - dy;
    for (;;) {
        putpixel(x1, y1, color);
        if (x1 == x2 && y1 == y2) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x1 += sx; }
        if (e2 < dx)  { err += dx; y1 += sy; }
    }
}

void thickLineBresenham(int x1, int y1, int x2, int y2, int thickness, int color) {
    int dx = std::abs(x2 - x1), dy = std::abs(y2 - y1);
    int sx = x1 < x2 ? 1 : -1, sy = y1 < y2 ? 1 : -1;
    int err = dx - dy;
    int h = thickness / 2;
    setfillstyle(SOLID_FILL, color);
    for (;;) {
        bar(x1 - h, y1 - h, x1 - h + thickness, y1 - h + thickness);
        if (x1 == x2 && y1 == y2) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x1 += sx; }
        if (e2 < dx)  { err += dx; y1 += sy; }
    }
}

// ---------------------------------------------------------------------------
// Midpoint circle: compute one octant with decision parameter p and mirror
// each point to the other seven octants (8-way symmetry).
// ---------------------------------------------------------------------------
static void plot8(int xc, int yc, int x, int y, int c) {
    putpixel(xc + x, yc + y, c); putpixel(xc - x, yc + y, c);
    putpixel(xc + x, yc - y, c); putpixel(xc - x, yc - y, c);
    putpixel(xc + y, yc + x, c); putpixel(xc - y, yc + x, c);
    putpixel(xc + y, yc - x, c); putpixel(xc - y, yc - x, c);
}

void circleMidpoint(int xc, int yc, int r, int color) {
    int x = 0, y = r;
    int p = 1 - r;
    while (x <= y) {
        plot8(xc, yc, x, y, color);
        ++x;
        if (p < 0) p += 2 * x + 1;
        else { --y; p += 2 * (x - y) + 1; }
    }
}

// Same decision logic, but instead of plotting 8 points we draw the 4
// horizontal spans that connect symmetric points -> a filled disc.
void fillCircleMidpoint(int xc, int yc, int r, int color) {
    int x = 0, y = r;
    int p = 1 - r;
    setfillstyle(SOLID_FILL, color);
    while (x <= y) {
        bar(xc - x, yc + y, xc + x + 1, yc + y + 1);
        bar(xc - x, yc - y, xc + x + 1, yc - y + 1);
        bar(xc - y, yc + x, xc + y + 1, yc + x + 1);
        bar(xc - y, yc - x, xc + y + 1, yc - x + 1);
        ++x;
        if (p < 0) p += 2 * x + 1;
        else { --y; p += 2 * (x - y) + 1; }
    }
}

// ---------------------------------------------------------------------------
// Midpoint ellipse: region 1 (slope > -1) steps in x, region 2 steps in y.
// ---------------------------------------------------------------------------
void ellipseMidpoint(int xc, int yc, int rx, int ry, int color) {
    long rx2 = (long)rx * rx, ry2 = (long)ry * ry;
    long x = 0, y = ry;
    long px = 0, py = 2 * rx2 * y;
    // Region 1
    long p = (long)(ry2 - rx2 * ry + 0.25 * rx2);
    while (px < py) {
        putpixel(xc + x, yc + y, color); putpixel(xc - x, yc + y, color);
        putpixel(xc + x, yc - y, color); putpixel(xc - x, yc - y, color);
        ++x;
        px += 2 * ry2;
        if (p < 0) p += ry2 + px;
        else { --y; py -= 2 * rx2; p += ry2 + px - py; }
    }
    // Region 2
    p = (long)(ry2 * (x + 0.5) * (x + 0.5) + rx2 * (y - 1) * (y - 1) - rx2 * ry2);
    while (y >= 0) {
        putpixel(xc + x, yc + y, color); putpixel(xc - x, yc + y, color);
        putpixel(xc + x, yc - y, color); putpixel(xc - x, yc - y, color);
        --y;
        py -= 2 * rx2;
        if (p > 0) p += rx2 - py;
        else { ++x; px += 2 * ry2; p += rx2 - py + px; }
    }
}

// ---------------------------------------------------------------------------
// Scan-line polygon fill.
//  1. Build an edge table: for every non-horizontal edge store ymin, ymax,
//     the x at ymin and the inverse slope dx/dy.
//  2. For each scan line y, the active edges are those with ymin <= y < ymax.
//     Compute their x intersections, sort them, and fill between pairs
//     (even-odd rule).
// ---------------------------------------------------------------------------
struct Edge { float ymin, ymax, xAtYmin, invSlope; };

void fillPolygonScanline(const std::vector<Vec2>& pts, int color) {
    size_t n = pts.size();
    if (n < 3) return;
    std::vector<Edge> edges;
    float yLo = pts[0].y, yHi = pts[0].y;
    for (size_t i = 0; i < n; ++i) {
        Vec2 a = pts[i], b = pts[(i + 1) % n];
        yLo = std::min(yLo, a.y);
        yHi = std::max(yHi, a.y);
        if (std::fabs(a.y - b.y) < 1e-4f) continue;  // skip horizontal edges
        if (a.y > b.y) std::swap(a, b);
        Edge e;
        e.ymin = a.y; e.ymax = b.y; e.xAtYmin = a.x;
        e.invSlope = (b.x - a.x) / (b.y - a.y);
        edges.push_back(e);
    }
    setfillstyle(SOLID_FILL, color);
    std::vector<float> xs;
    int yStart = (int)std::ceil(yLo - 0.5f), yEnd = (int)std::floor(yHi - 0.5f);
    for (int y = yStart; y <= yEnd; ++y) {
        float sy = y + 0.5f;                 // sample at pixel centers
        xs.clear();
        for (size_t i = 0; i < edges.size(); ++i) {
            const Edge& e = edges[i];
            if (sy >= e.ymin && sy < e.ymax)
                xs.push_back(e.xAtYmin + (sy - e.ymin) * e.invSlope);
        }
        std::sort(xs.begin(), xs.end());
        for (size_t i = 0; i + 1 < xs.size(); i += 2) {
            int xa = (int)std::ceil(xs[i] - 0.5f), xb = (int)std::floor(xs[i + 1] - 0.5f);
            if (xb >= xa) bar(xa, y, xb + 1, y + 1);
        }
    }
}

// ---------------------------------------------------------------------------
// Boundary fill (4-connected): paint outward from a seed until pixels of the
// boundary color are reached. An explicit stack replaces recursion so large
// regions cannot overflow the call stack.
// ---------------------------------------------------------------------------
void boundaryFill4(int x, int y, int fillColor, int boundaryColor, int maxPixels) {
    int fillRGB = converttorgb(fillColor) & 0xFFFFFF;
    int bRGB = converttorgb(boundaryColor) & 0xFFFFFF;
    int maxX = getmaxx(), maxY = getmaxy();
    std::vector<std::pair<int, int> > stack;
    stack.push_back(std::make_pair(x, y));
    int painted = 0;
    while (!stack.empty() && painted < maxPixels) {
        std::pair<int, int> p = stack.back();
        stack.pop_back();
        int px = p.first, py = p.second;
        if (px < 0 || py < 0 || px > maxX || py > maxY) continue;
        int cur = converttorgb(getpixel(px, py)) & 0xFFFFFF;
        if (cur == bRGB || cur == fillRGB) continue;
        putpixel(px, py, fillColor);
        ++painted;
        stack.push_back(std::make_pair(px + 1, py));
        stack.push_back(std::make_pair(px - 1, py));
        stack.push_back(std::make_pair(px, py + 1));
        stack.push_back(std::make_pair(px, py - 1));
    }
}

// Flood fill (4-connected): replace the connected region that has the seed's
// original color with the new color.
void floodFill4(int x, int y, int newColor, int maxPixels) {
    int target = converttorgb(getpixel(x, y)) & 0xFFFFFF;
    int newRGB = converttorgb(newColor) & 0xFFFFFF;
    if (target == newRGB) return;
    int maxX = getmaxx(), maxY = getmaxy();
    std::vector<std::pair<int, int> > stack;
    stack.push_back(std::make_pair(x, y));
    int painted = 0;
    while (!stack.empty() && painted < maxPixels) {
        std::pair<int, int> p = stack.back();
        stack.pop_back();
        int px = p.first, py = p.second;
        if (px < 0 || py < 0 || px > maxX || py > maxY) continue;
        if ((converttorgb(getpixel(px, py)) & 0xFFFFFF) != target) continue;
        putpixel(px, py, newColor);
        ++painted;
        stack.push_back(std::make_pair(px + 1, py));
        stack.push_back(std::make_pair(px - 1, py));
        stack.push_back(std::make_pair(px, py + 1));
        stack.push_back(std::make_pair(px, py - 1));
    }
}

// ---------------------------------------------------------------------------
// Cohen-Sutherland clipping. Each endpoint gets a 4-bit region outcode
// (LEFT, RIGHT, BOTTOM, TOP). Trivially accept when both codes are 0, trivially
// reject when (code1 & code2) != 0, otherwise clip one endpoint to the window
// edge indicated by its outcode and repeat.
// ---------------------------------------------------------------------------
enum { CS_INSIDE = 0, CS_LEFT = 1, CS_RIGHT = 2, CS_BOTTOM = 4, CS_TOP = 8 };

static int outcode(float x, float y, float xmin, float ymin, float xmax, float ymax) {
    int code = CS_INSIDE;
    if (x < xmin) code |= CS_LEFT;
    else if (x > xmax) code |= CS_RIGHT;
    if (y < ymin) code |= CS_TOP;
    else if (y > ymax) code |= CS_BOTTOM;
    return code;
}

bool clipLineCohenSutherland(float& x1, float& y1, float& x2, float& y2,
                             float xmin, float ymin, float xmax, float ymax) {
    int c1 = outcode(x1, y1, xmin, ymin, xmax, ymax);
    int c2 = outcode(x2, y2, xmin, ymin, xmax, ymax);
    for (int guard = 0; guard < 16; ++guard) {
        if (!(c1 | c2)) return true;          // trivially accept
        if (c1 & c2) return false;            // trivially reject
        int out = c1 ? c1 : c2;
        float x = 0, y = 0;
        if (out & CS_BOTTOM)      { x = x1 + (x2 - x1) * (ymax - y1) / (y2 - y1); y = ymax; }
        else if (out & CS_TOP)    { x = x1 + (x2 - x1) * (ymin - y1) / (y2 - y1); y = ymin; }
        else if (out & CS_RIGHT)  { y = y1 + (y2 - y1) * (xmax - x1) / (x2 - x1); x = xmax; }
        else                      { y = y1 + (y2 - y1) * (xmin - x1) / (x2 - x1); x = xmin; }
        if (out == c1) { x1 = x; y1 = y; c1 = outcode(x1, y1, xmin, ymin, xmax, ymax); }
        else           { x2 = x; y2 = y; c2 = outcode(x2, y2, xmin, ymin, xmax, ymax); }
    }
    return false;
}

} // namespace raster
