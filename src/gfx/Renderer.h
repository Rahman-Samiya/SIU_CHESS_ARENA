// ============================================================================
//  Renderer.h - GraphicsRenderer: the only class that talks to graphics.h for
//  general drawing.
//
//  * Double buffering: we draw into the hidden "active" page and then show it
//    with setvisualpage(); the two pages swap every frame, so the player never
//    sees a half-drawn frame (no flicker).
//  * State caching: setcolor() in WinBGIm creates new GDI pens, so the renderer
//    only calls it when the color/thickness actually changes.
//  * Viewports: setViewport() uses BGI's setviewport() with clipping enabled.
//    The renderer keeps the viewport origin and converts absolute coordinates,
//    so callers never have to think in viewport-relative coordinates.
// ============================================================================
#pragma once
#include "gfx/Transform2D.h"
#include <string>
#include <vector>

enum TextAlign  { ALIGN_LEFT = 0, ALIGN_CENTER = 1, ALIGN_RIGHT = 2 };
enum TextVAlign { VALIGN_TOP = 0, VALIGN_MIDDLE = 1, VALIGN_BOTTOM = 2 };
enum FontStyle  { FONT_SANS = 0, FONT_BOLD = 1, FONT_SERIF = 2, FONT_MONO = 3 };

// A rectangular screenshot of the back buffer that can be blitted again with
// putimage(). Scenes render their static background once, capture it and then
// redraw it every frame with a single fast blit.
class CachedImage {
public:
    CachedImage();
    ~CachedImage();
    void capture(int x1, int y1, int x2, int y2);
    void draw(int x, int y) const;
    void release();
    bool valid() const { return data_ != 0; }
private:
    CachedImage(const CachedImage&);
    CachedImage& operator=(const CachedImage&);
    void* data_;
};

class Renderer {
public:
    static const int W = 1200;
    static const int H = 675;

    Renderer();
    void init(const char* title);
    void shutdown();

    void beginFrame();          // select hidden page for drawing
    void endFrame();            // show it and swap pages
    void saveScreenshot(const std::string& bmpPath);

    // ---- primitives (absolute screen coordinates) --------------------------
    void clear(int color);
    void fillRect(int x1, int y1, int x2, int y2, int color);
    void rect(int x1, int y1, int x2, int y2, int color, int thick = 1);
    void fillRoundRect(int x1, int y1, int x2, int y2, int r, int color);
    void roundRect(int x1, int y1, int x2, int y2, int r, int color, int thick = 1);
    void gradientRect(int x1, int y1, int x2, int y2, int topColor, int bottomColor, int bands = 32);
    void hGradientRect(int x1, int y1, int x2, int y2, int leftColor, int rightColor, int bands = 32);
    void line(int x1, int y1, int x2, int y2, int color, int thick = 1);
    void fillCircle(int x, int y, int r, int color);
    void circle(int x, int y, int r, int color, int thick = 1);
    void fillEllipse(int x, int y, int rx, int ry, int color);
    void ellipse(int x, int y, int rx, int ry, int color, int thick = 1);
    void arc(int x, int y, int startDeg, int endDeg, int r, int color, int thick = 1);
    void ellipseArc(int x, int y, int startDeg, int endDeg, int rx, int ry, int color, int thick = 1);
    void fillPie(int x, int y, int startDeg, int endDeg, int r, int color);
    void fillPolygon(const std::vector<Vec2>& pts, int color);
    void fillPolygon(const std::vector<Vec2>& pts, int color, int outline, int thick = 1);
    void polygon(const std::vector<Vec2>& pts, int color, int thick = 1);
    // Quad "limb" from a to b with the given width and rounded caps.
    void limb(Vec2 a, Vec2 b, float width, int color);
    void putPixel(int x, int y, int color);

    // ---- text --------------------------------------------------------------
    void text(int x, int y, const std::string& s, int color, int px = 18,
              int align = ALIGN_LEFT, int font = FONT_SANS, int valign = VALIGN_TOP);
    void textShadow(int x, int y, const std::string& s, int color, int px = 18,
                    int align = ALIGN_LEFT, int font = FONT_SANS, int shadow = 0x03000000, int off = 2);
    int textWidth(const std::string& s, int px, int font = FONT_SANS);
    int textHeight(int px, int font = FONT_SANS);
    // Splits text into lines that fit within maxWidth pixels.
    std::vector<std::string> wrapText(const std::string& s, int px, int maxWidth, int font = FONT_SANS);

    // ---- viewport / clipping -------------------------------------------
    void setViewport(int x1, int y1, int x2, int y2);
    void resetViewport();

    int frame() const { return frame_; }

private:
    void useColor(int color, int thick);
    void useFont(int px, int font);
    int  X(int x) const { return x - vx_; }
    int  Y(int y) const { return y - vy_; }

    int page_;
    int frame_;
    int curColor_, curThick_;
    int curFontPx_, curFont_;
    int curAlign_;
    int vx_, vy_;
};
