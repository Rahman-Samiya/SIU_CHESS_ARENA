#include "gfx/Renderer.h"
#include "gfx/Color.h"
#include <graphics.h>
#include <cmath>
#include <cstdlib>
#include <algorithm>

// ---------------------------------------------------------------------------
// CachedImage
// ---------------------------------------------------------------------------
CachedImage::CachedImage() : data_(0) {}
CachedImage::~CachedImage() { release(); }

void CachedImage::capture(int x1, int y1, int x2, int y2) {
    release();
    unsigned size = imagesize(x1, y1, x2, y2);
    data_ = std::malloc(size);
    if (data_) getimage(x1, y1, x2, y2, data_);
}

void CachedImage::draw(int x, int y) const {
    if (data_) putimage(x, y, data_, COPY_PUT);
}

void CachedImage::release() {
    if (data_) std::free(data_);
    data_ = 0;
}

// ---------------------------------------------------------------------------
// Renderer
// ---------------------------------------------------------------------------
Renderer::Renderer()
    : page_(0), frame_(0), curColor_(-1), curThick_(-1), curFontPx_(-1), curFont_(-1), curAlign_(-1), vx_(0), vy_(0) {}

void Renderer::init(const char* title) {
    // Center the window horizontally; keep it near the top so it fits on
    // small laptop screens.
    int sw = GetSystemMetrics(SM_CXSCREEN);
    int left = (sw - W) / 2;
    if (left < 0) left = 0;
    initwindow(W, H, title, left, 0);
    setactivepage(1);
    setvisualpage(0);
    page_ = 1;
}

void Renderer::shutdown() { closegraph(); }

void Renderer::beginFrame() {
    setactivepage(page_);
    resetViewport();
}

void Renderer::endFrame() {
    setvisualpage(page_);
    page_ = 1 - page_;
    ++frame_;
}

void Renderer::saveScreenshot(const std::string& bmpPath) {
    writeimagefile(bmpPath.c_str(), 0, 0, W - 1, H - 1);
}

void Renderer::useColor(int color, int thick) {
    if (thick != curThick_) {
        setlinestyle(SOLID_LINE, 0, thick);
        curThick_ = thick;
        curColor_ = -1;  // setlinestyle recreates the pen
    }
    if (color != curColor_) {
        setcolor(color);
        curColor_ = color;
    }
}

// Picks a BGI font and scales it to roughly `px` pixels tall using
// settextstyle(font, HORIZ_DIR, 0) + setusercharsize() (user-defined size).
void Renderer::useFont(int px, int font) {
    if (px == curFontPx_ && font == curFont_) return;
    int bgiFont, refH;
    switch (font) {
        case FONT_BOLD:  bgiFont = BOLD_FONT;    refH = 32; break;
        case FONT_SERIF: bgiFont = TRIPLEX_FONT; refH = 31; break;
        case FONT_MONO:  bgiFont = COMPLEX_FONT; refH = 32; break;
        default:         bgiFont = GOTHIC_FONT;  refH = 32; break;
    }
    // `px` is the visual text size; Windows font heights include internal
    // leading, so the cell height is 1.25 * px. x-scale 0 lets Windows choose
    // the font's natural character width.
    int cell = (px * 5 + 2) / 4;
    setusercharsize(0, 1, cell, refH);
    settextstyle(bgiFont, HORIZ_DIR, 0);
    curFontPx_ = px;
    curFont_ = font;
}

void Renderer::clear(int color) {
    setfillstyle(SOLID_FILL, color);
    bar(0, 0, W, H);
}

void Renderer::fillRect(int x1, int y1, int x2, int y2, int color) {
    if (x2 < x1) std::swap(x1, x2);
    if (y2 < y1) std::swap(y1, y2);
    setfillstyle(SOLID_FILL, color);
    bar(X(x1), Y(y1), X(x2), Y(y2));
}

void Renderer::rect(int x1, int y1, int x2, int y2, int color, int thick) {
    useColor(color, thick);
    rectangle(X(x1), Y(y1), X(x2), Y(y2));
}

void Renderer::fillRoundRect(int x1, int y1, int x2, int y2, int r, int color) {
    int maxR = std::min(x2 - x1, y2 - y1) / 2;
    if (r > maxR) r = maxR;
    if (r <= 1) { fillRect(x1, y1, x2, y2, color); return; }
    fillRect(x1 + r, y1, x2 - r, y2, color);
    fillRect(x1, y1 + r, x2, y2 - r, color);
    useColor(color, 1);
    setfillstyle(SOLID_FILL, color);
    fillellipse(X(x1 + r), Y(y1 + r), r, r);
    fillellipse(X(x2 - r), Y(y1 + r), r, r);
    fillellipse(X(x1 + r), Y(y2 - r), r, r);
    fillellipse(X(x2 - r), Y(y2 - r), r, r);
}

void Renderer::roundRect(int x1, int y1, int x2, int y2, int r, int color, int thick) {
    int maxR = std::min(x2 - x1, y2 - y1) / 2;
    if (r > maxR) r = maxR;
    useColor(color, thick);
    ::line(X(x1 + r), Y(y1), X(x2 - r), Y(y1));
    ::line(X(x1 + r), Y(y2), X(x2 - r), Y(y2));
    ::line(X(x1), Y(y1 + r), X(x1), Y(y2 - r));
    ::line(X(x2), Y(y1 + r), X(x2), Y(y2 - r));
    ::arc(X(x1 + r), Y(y1 + r), 90, 180, r);
    ::arc(X(x2 - r), Y(y1 + r), 0, 90, r);
    ::arc(X(x1 + r), Y(y2 - r), 180, 270, r);
    ::arc(X(x2 - r), Y(y2 - r), 270, 360, r);
}

void Renderer::gradientRect(int x1, int y1, int x2, int y2, int top, int bottom, int bands) {
    int h = y2 - y1;
    if (h <= 0) return;
    if (bands > h) bands = h;
    for (int i = 0; i < bands; ++i) {
        int ya = y1 + h * i / bands, yb = y1 + h * (i + 1) / bands;
        fillRect(x1, ya, x2, yb, col::lerp(top, bottom, bands > 1 ? i / (float)(bands - 1) : 0));
    }
}

void Renderer::hGradientRect(int x1, int y1, int x2, int y2, int left, int right, int bands) {
    int w = x2 - x1;
    if (w <= 0) return;
    if (bands > w) bands = w;
    for (int i = 0; i < bands; ++i) {
        int xa = x1 + w * i / bands, xb = x1 + w * (i + 1) / bands;
        fillRect(xa, y1, xb, y2, col::lerp(left, right, bands > 1 ? i / (float)(bands - 1) : 0));
    }
}

void Renderer::line(int x1, int y1, int x2, int y2, int color, int thick) {
    useColor(color, thick);
    ::line(X(x1), Y(y1), X(x2), Y(y2));
}

void Renderer::fillCircle(int x, int y, int r, int color) {
    if (r <= 0) return;
    useColor(color, 1);
    setfillstyle(SOLID_FILL, color);
    fillellipse(X(x), Y(y), r, r);
}

void Renderer::circle(int x, int y, int r, int color, int thick) {
    useColor(color, thick);
    ::circle(X(x), Y(y), r);
}

void Renderer::fillEllipse(int x, int y, int rx, int ry, int color) {
    if (rx <= 0 || ry <= 0) return;
    useColor(color, 1);
    setfillstyle(SOLID_FILL, color);
    fillellipse(X(x), Y(y), rx, ry);
}

void Renderer::ellipse(int x, int y, int rx, int ry, int color, int thick) {
    useColor(color, thick);
    ::ellipse(X(x), Y(y), 0, 360, rx, ry);
}

void Renderer::arc(int x, int y, int a0, int a1, int r, int color, int thick) {
    useColor(color, thick);
    ::arc(X(x), Y(y), a0, a1, r);
}

void Renderer::ellipseArc(int x, int y, int a0, int a1, int rx, int ry, int color, int thick) {
    useColor(color, thick);
    ::ellipse(X(x), Y(y), a0, a1, rx, ry);
}

void Renderer::fillPie(int x, int y, int a0, int a1, int r, int color) {
    useColor(color, 1);
    setfillstyle(SOLID_FILL, color);
    pieslice(X(x), Y(y), a0, a1, r);
}

void Renderer::fillPolygon(const std::vector<Vec2>& pts, int color) {
    fillPolygon(pts, color, color, 1);
}

void Renderer::fillPolygon(const std::vector<Vec2>& pts, int color, int outline, int thick) {
    size_t n = pts.size();
    if (n < 3) return;
    static std::vector<int> xy;
    xy.resize(n * 2);
    for (size_t i = 0; i < n; ++i) {
        xy[2 * i] = X((int)std::floor(pts[i].x + 0.5f));
        xy[2 * i + 1] = Y((int)std::floor(pts[i].y + 0.5f));
    }
    useColor(outline, thick);
    setfillstyle(SOLID_FILL, color);
    fillpoly((int)n, &xy[0]);
}

void Renderer::polygon(const std::vector<Vec2>& pts, int color, int thick) {
    size_t n = pts.size();
    if (n < 2) return;
    useColor(color, thick);
    for (size_t i = 0; i < n; ++i) {
        const Vec2& a = pts[i];
        const Vec2& b = pts[(i + 1) % n];
        ::line(X((int)a.x), Y((int)a.y), X((int)b.x), Y((int)b.y));
    }
}

void Renderer::limb(Vec2 a, Vec2 b, float width, int color) {
    Vec2 d = (b - a).normalized();
    Vec2 n(-d.y * width * 0.5f, d.x * width * 0.5f);
    std::vector<Vec2> q(4);
    q[0] = a + n; q[1] = b + n; q[2] = b - n; q[3] = a - n;
    fillPolygon(q, color);
    int r = (int)(width * 0.5f);
    if (r >= 2) {
        fillCircle((int)a.x, (int)a.y, r, color);
        fillCircle((int)b.x, (int)b.y, r, color);
    }
}

void Renderer::putPixel(int x, int y, int color) { putpixel(X(x), Y(y), color); }

// ---------------------------------------------------------------------------
// Text
// ---------------------------------------------------------------------------
void Renderer::text(int x, int y, const std::string& s, int color, int px, int align, int font, int valign) {
    if (s.empty()) return;
    useFont(px, font);
    useColor(color, curThick_ < 0 ? 1 : curThick_);
    // The font cell height is known (1.25 * px), so no textheight() query.
    int h = (px * 5 + 2) / 4;
    if (valign == VALIGN_MIDDLE) y -= h / 2;
    else if (valign == VALIGN_BOTTOM) y -= h;
    if (align != curAlign_) {      // settextjustify updates every page DC: only call on change
        settextjustify(align == ALIGN_CENTER ? CENTER_TEXT : (align == ALIGN_RIGHT ? RIGHT_TEXT : LEFT_TEXT), TOP_TEXT);
        curAlign_ = align;
    }
    outtextxy(X(x), Y(y), const_cast<char*>(s.c_str()));
}

void Renderer::textShadow(int x, int y, const std::string& s, int color, int px, int align, int font, int shadow, int off) {
    text(x + off, y + off, s, shadow, px, align, font);
    text(x, y, s, color, px, align, font);
}

int Renderer::textWidth(const std::string& s, int px, int font) {
    if (s.empty()) return 0;
    useFont(px, font);
    return textwidth(const_cast<char*>(s.c_str()));
}

int Renderer::textHeight(int px, int font) {
    useFont(px, font);
    return textheight(const_cast<char*>("Hg"));
}

std::vector<std::string> Renderer::wrapText(const std::string& s, int px, int maxWidth, int font) {
    std::vector<std::string> lines;
    std::string cur, word;
    for (size_t i = 0; i <= s.size(); ++i) {
        char c = i < s.size() ? s[i] : ' ';
        if (c == '\n' || c == ' ') {
            if (!word.empty()) {
                std::string trial = cur.empty() ? word : cur + " " + word;
                if (!cur.empty() && textWidth(trial, px, font) > maxWidth) {
                    lines.push_back(cur);
                    cur = word;
                } else {
                    cur = trial;
                }
                word.clear();
            }
            if (c == '\n') { lines.push_back(cur); cur.clear(); }
        } else {
            word += c;
        }
    }
    if (!cur.empty()) lines.push_back(cur);
    return lines;
}

// ---------------------------------------------------------------------------
// Viewport: BGI clips everything outside (x1,y1)-(x2,y2) when clip = 1.
// ---------------------------------------------------------------------------
void Renderer::setViewport(int x1, int y1, int x2, int y2) {
    setviewport(x1, y1, x2, y2, 1);
    vx_ = x1;
    vy_ = y1;
}

void Renderer::resetViewport() {
    setviewport(0, 0, W - 1, H - 1, 1);
    vx_ = 0;
    vy_ = 0;
}
