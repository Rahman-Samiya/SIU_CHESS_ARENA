#include "ui/Widgets.h"
#include "gfx/Renderer.h"
#include "gfx/Color.h"
#include "gfx/Transform2D.h"
#include "core/InputManager.h"
#include "core/AudioManager.h"
#include <cmath>
#include <sstream>

namespace ui {

void panel(Renderer& r, int x1, int y1, int x2, int y2, const std::string& title, int accent) {
    if (accent < 0) accent = col::Gold;
    r.fillRoundRect(x1 + 5, y1 + 6, x2 + 5, y2 + 6, 14, col::Shadow);
    r.fillRoundRect(x1, y1, x2, y2, 14, col::Panel);
    r.gradientRect(x1 + 6, y1 + 6, x2 - 6, y1 + 40, col::PanelLight, col::Panel, 8);
    r.roundRect(x1, y1, x2, y2, 14, accent, 2);
    r.roundRect(x1 + 4, y1 + 4, x2 - 4, y2 - 4, 11, col::shade(accent, 0.45f), 1);
    if (!title.empty()) {
        r.text((x1 + x2) / 2, y1 + 12, title, accent, 22, ALIGN_CENTER, FONT_BOLD);
        r.line(x1 + 30, y1 + 42, x2 - 30, y1 + 42, col::shade(accent, 0.6f), 1);
    }
}

int keyCap(Renderer& r, int x, int y, const std::string& key, int px) {
    int w = r.textWidth(key, px, FONT_BOLD) + 14;
    if (w < px + 10) w = px + 10;
    int h = px + 10;
    r.fillRoundRect(x, y + 3, x + w, y + h + 3, 5, col::rgb(120, 120, 135));
    r.fillRoundRect(x, y, x + w, y + h, 5, col::rgb(245, 245, 250));
    r.roundRect(x, y, x + w, y + h, 5, col::rgb(90, 90, 105), 1);
    r.text(x + w / 2, y + h / 2, key, col::rgb(30, 34, 50), px, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    return w;
}

void interactPrompt(Renderer& r, int x, int y, const std::string& keyLabel, const std::string& action, float time) {
    int bob = (int)(std::sin(time * 5.0f) * 4);
    y += bob;
    int kw = r.textWidth(keyLabel, 15, FONT_BOLD) + 14;
    if (kw < 25) kw = 25;
    int tw = r.textWidth(action, 16, FONT_BOLD);
    int w = kw + tw + 26;
    int x1 = x - w / 2, y1 = y - 40;
    r.fillRoundRect(x1 + 3, y1 + 3, x1 + w + 3, y1 + 37, 10, col::Shadow);
    r.fillRoundRect(x1, y1, x1 + w, y1 + 34, 10, col::Panel);
    r.roundRect(x1, y1, x1 + w, y1 + 34, 10, col::Gold, 2);
    std::vector<Vec2> tri(3);
    tri[0] = Vec2((float)x - 8, (float)y1 + 33); tri[1] = Vec2((float)x + 8, (float)y1 + 33); tri[2] = Vec2((float)x, (float)y1 + 44);
    r.fillPolygon(tri, col::Gold);
    keyCap(r, x1 + 8, y1 + 5, keyLabel, 13);
    r.text(x1 + kw + 16, y1 + 17, action, col::Text, 16, ALIGN_LEFT, FONT_BOLD, VALIGN_MIDDLE);
}

void nameTag(Renderer& r, int x, int y, const std::string& name, int color, int px) {
    if (name.empty()) return;
    int w = r.textWidth(name, px, FONT_BOLD) + 16;
    int h = px + 8;
    r.fillRoundRect(x - w / 2 + 2, y - h + 2, x + w / 2 + 2, y + 2, h / 2, col::Shadow);
    r.fillRoundRect(x - w / 2, y - h, x + w / 2, y, h / 2, color);
    r.roundRect(x - w / 2, y - h, x + w / 2, y, h / 2, col::White, 1);
    r.text(x, y - h / 2, name, col::White, px, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
}

void hintBar(Renderer& r, const std::string& text) {
    int w = r.textWidth(text, 16) + 40;
    int x1 = Renderer::W / 2 - w / 2, y1 = Renderer::H - 38;
    r.fillRoundRect(x1, y1, x1 + w, y1 + 28, 14, col::PanelDark);
    r.roundRect(x1, y1, x1 + w, y1 + 28, 14, col::GoldDark, 1);
    r.text(Renderer::W / 2, y1 + 14, text, col::TextDim, 16, ALIGN_CENTER, FONT_SANS, VALIGN_MIDDLE);
}

void objective(Renderer& r, const std::string& title, const std::string& text) {
    std::vector<std::string> lines = r.wrapText(text, 16, 300);
    int h = 40 + (int)lines.size() * 20;
    r.fillRoundRect(16, 16, 352, 16 + h, 10, col::PanelDark);
    r.fillRect(16, 26, 21, 6 + h, col::Gold);
    r.roundRect(16, 16, 352, 16 + h, 10, col::GoldDark, 1);
    r.text(34, 24, title, col::Gold, 16, ALIGN_LEFT, FONT_BOLD);
    for (size_t i = 0; i < lines.size(); ++i)
        r.text(34, 46 + (int)i * 20, lines[i], col::Text, 16);
}

// ---------------------------------------------------------------------------
// Button
// ---------------------------------------------------------------------------
Button::Button() : x(0), y(0), w(0), h(0), accent(-1), enabled(true), focused(false), fontPx(22), hover_(false), anim_(0) {}

Button::Button(int x_, int y_, int w_, int h_, const std::string& l, int a)
    : x(x_), y(y_), w(w_), h(h_), label(l), accent(a), enabled(true), focused(false), fontPx(22), hover_(false), anim_(0) {}

void Button::set(int x_, int y_, int w_, int h_, const std::string& l, int a) {
    x = x_; y = y_; w = w_; h = h_; label = l; accent = a;
}

bool Button::update(InputManager& in, float dt, AudioManager* audio) {
    bool wasHover = hover_;
    hover_ = enabled && in.mouseIn(x, y, x + w, y + h);
    bool active = hover_ || (focused && enabled);
    anim_ += (active ? 1 : -1) * dt * 6.0f;
    anim_ = clampf(anim_, 0, 1);
    if (hover_ && !wasHover && audio) audio->play(SFX_DIALOG);
    if (hover_ && in.mouseClicked()) {
        if (audio) audio->play(SFX_CLICK);
        return true;
    }
    return false;
}

void Button::render(Renderer& r) const {
    int a = accent < 0 ? col::Gold : accent;
    // Hover = scaling about the button center (up to +6%).
    float s = 1.0f + 0.06f * easeInOut(anim_);
    float cx = x + w / 2.0f, cy = y + h / 2.0f;
    Matrix3 m = Matrix3::scalingAbout(cx, cy, s, s);
    Vec2 p1 = m.apply(Vec2((float)x, (float)y)), p2 = m.apply(Vec2((float)(x + w), (float)(y + h)));
    int x1 = (int)p1.x, y1 = (int)p1.y, x2 = (int)p2.x, y2 = (int)p2.y;
    int rad = (y2 - y1) / 2;
    if (!enabled) {
        r.fillRoundRect(x1, y1, x2, y2, rad, col::rgb(50, 55, 70));
        r.text((x1 + x2) / 2, (y1 + y2) / 2, label, col::rgb(110, 115, 130), fontPx, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
        return;
    }
    r.fillRoundRect(x1 + 3, y1 + 5, x2 + 3, y2 + 5, rad, col::Shadow);
    int top = col::lerp(col::PanelLight, a, 0.25f + 0.55f * anim_);
    int bottom = col::lerp(col::Panel, col::shade(a, 0.6f), 0.25f + 0.55f * anim_);
    r.fillRoundRect(x1, y1, x2, y2, rad, bottom);
    r.fillRoundRect(x1 + 2, y1 + 2, x2 - 2, (y1 + y2) / 2 + 2, rad - 2, top);
    r.fillRect(x1 + rad, (y1 + y2) / 2 - 2, x2 - rad, (y1 + y2) / 2 + 2, col::lerp(top, bottom, 0.5f));
    r.roundRect(x1, y1, x2, y2, rad, a, 2);
    int tc = col::lerp(col::Text, col::White, anim_);
    r.textShadow((x1 + x2) / 2, (y1 + y2) / 2 - fontPx / 2 - 1, label, tc, fontPx, ALIGN_CENTER, FONT_BOLD, col::Shadow, 2);
}

// ---------------------------------------------------------------------------
// TextField
// ---------------------------------------------------------------------------
TextField::TextField() : x(0), y(0), w(300), focused(false), valid(false), maxLen(18), accent(-1) {}

void TextField::set(int x_, int y_, int w_, const std::string& l, int m) {
    x = x_; y = y_; w = w_; label = l; maxLen = m;
}

bool TextField::handleTyping(const std::string& typed) {
    bool enter = false;
    for (size_t i = 0; i < typed.size(); ++i) {
        char c = typed[i];
        if (c == '\b') { if (!value.empty()) value.erase(value.size() - 1); error.clear(); }
        else if (c == '\r' || c == '\n') enter = true;
        else if ((unsigned char)c >= 32 && (unsigned char)c < 127) {
            if ((int)value.size() < maxLen) { value += c; error.clear(); }
            else error = "Maximum length reached";
        }
    }
    return enter;
}

bool TextField::contains(int mx, int my) const {
    return mx >= x && mx <= x + w && my >= y + 24 && my <= y + 70;
}

void TextField::render(Renderer& r, float time) const {
    int a = accent < 0 ? col::Gold : accent;
    r.text(x, y, label, focused ? a : col::TextDim, 17, ALIGN_LEFT, FONT_BOLD);
    int y1 = y + 26, y2 = y + 70;
    int border = !error.empty() ? col::Danger : (focused ? a : col::rgb(80, 90, 120));
    r.fillRoundRect(x, y1, x + w, y2, 8, focused ? col::rgb(14, 20, 38) : col::PanelDark);
    r.roundRect(x, y1, x + w, y2, 8, border, focused ? 2 : 1);
    std::string shown = value;
    if (shown.empty() && !focused) r.text(x + 14, (y1 + y2) / 2, "Type your name...", col::rgb(90, 98, 125), 20, ALIGN_LEFT, FONT_SANS, VALIGN_MIDDLE);
    else r.text(x + 14, (y1 + y2) / 2, shown, col::Text, 22, ALIGN_LEFT, FONT_SANS, VALIGN_MIDDLE);
    if (focused && std::fmod(time, 1.0f) < 0.55f) {
        int cx = x + 16 + r.textWidth(shown, 22);
        r.line(cx, y1 + 10, cx, y2 - 10, a, 2);
    }
    if (valid && error.empty()) {
        // green check mark
        r.line(x + w - 34, (y1 + y2) / 2, x + w - 26, (y1 + y2) / 2 + 8, col::Success, 3);
        r.line(x + w - 26, (y1 + y2) / 2 + 8, x + w - 12, (y1 + y2) / 2 - 8, col::Success, 3);
    }
    if (!error.empty()) r.text(x, y2 + 6, error, col::Danger, 15, ALIGN_LEFT, FONT_BOLD);
}

// ---------------------------------------------------------------------------
// Dialogue box
// ---------------------------------------------------------------------------
void dialogueBox(Renderer& r, const std::string& speaker, int speakerColor,
                 const std::string& visibleText, bool complete, float time, int index, int total) {
    const int x1 = 150, x2 = Renderer::W - 150, y1 = Renderer::H - 185, y2 = Renderer::H - 30;
    r.fillRoundRect(x1 + 6, y1 + 8, x2 + 6, y2 + 8, 16, col::Shadow);
    r.fillRoundRect(x1, y1, x2, y2, 16, col::Panel);
    r.gradientRect(x1 + 8, y1 + 8, x2 - 8, y1 + 60, col::PanelLight, col::Panel, 10);
    r.roundRect(x1, y1, x2, y2, 16, col::Gold, 2);
    // speaker name plate
    int nw = r.textWidth(speaker, 18, FONT_BOLD) + 36;
    r.fillRoundRect(x1 + 24, y1 - 18, x1 + 24 + nw, y1 + 14, 14, speakerColor);
    r.roundRect(x1 + 24, y1 - 18, x1 + 24 + nw, y1 + 14, 14, col::White, 1);
    r.text(x1 + 24 + nw / 2, y1 - 2, speaker, col::White, 18, ALIGN_CENTER, FONT_BOLD, VALIGN_MIDDLE);
    // body text (word wrapped)
    std::vector<std::string> lines = r.wrapText(visibleText, 21, x2 - x1 - 70);
    for (size_t i = 0; i < lines.size() && i < 4; ++i)
        r.text(x1 + 30, y1 + 28 + (int)i * 28, lines[i], col::Text, 21);
    // page indicator + continue arrow
    std::ostringstream os;
    os << index + 1 << " / " << total;
    r.text(x2 - 24, y2 - 26, os.str(), col::TextDim, 14, ALIGN_RIGHT);
    if (complete) {
        int bob = (int)(std::sin(time * 6) * 3);
        std::vector<Vec2> tri(3);
        float cx = (float)x2 - 90, cy = (float)y2 - 20 + bob;
        tri[0] = Vec2(cx - 8, cy - 5); tri[1] = Vec2(cx + 8, cy - 5); tri[2] = Vec2(cx, cy + 5);
        r.fillPolygon(tri, col::Gold);
        r.text(x1 + 30, y2 - 26, "E / Enter / Space / Click to continue", col::TextDim, 14);
    }
}

} // namespace ui
