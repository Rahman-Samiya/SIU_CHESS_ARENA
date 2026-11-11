// ============================================================================
//  Widgets.h - reusable UI elements in one consistent visual style
//  (navy panels, gold borders, rounded corners, drop shadows).
// ============================================================================
#pragma once
#include <string>

class Renderer;
class InputManager;
class AudioManager;

namespace ui {

// Framed panel with shadow and optional title bar.
void panel(Renderer& r, int x1, int y1, int x2, int y2, const std::string& title = "", int accent = -1);
// Small keyboard-key graphic, e.g. keyCap(r, x, y, "E"). Returns its width.
int keyCap(Renderer& r, int x, int y, const std::string& key, int px = 16);
// Floating "[E] Talk" bubble above a world position; bob = animation time.
void interactPrompt(Renderer& r, int x, int y, const std::string& keyLabel, const std::string& action, float time);
// Pill-shaped name label (above characters).
void nameTag(Renderer& r, int x, int y, const std::string& name, int color, int px = 14);
// Bottom-of-screen hint bar with text.
void hintBar(Renderer& r, const std::string& text);
// Objective box (top-left) that tells players what to do next.
void objective(Renderer& r, const std::string& title, const std::string& text);

class Button {
public:
    Button();
    Button(int x, int y, int w, int h, const std::string& label, int accent = -1);
    void set(int x, int y, int w, int h, const std::string& label, int accent = -1);
    // Returns true when clicked this frame. Hover animation is time based.
    bool update(InputManager& in, float dt, AudioManager* audio = 0);
    void render(Renderer& r) const;
    bool hovered() const { return hover_; }

    int x, y, w, h;
    std::string label;
    int accent;
    bool enabled;
    bool focused;     // keyboard focus (menus navigable by arrow keys)
    int fontPx;
private:
    bool hover_;
    float anim_;      // 0..1 hover animation, drives the scaling effect
};

class TextField {
public:
    TextField();
    void set(int x, int y, int w, const std::string& label, int maxLen = 18);
    // Feeds typed characters. Returns true when Enter was typed.
    bool handleTyping(const std::string& typed);
    void render(Renderer& r, float time) const;
    bool contains(int mx, int my) const;

    int x, y, w;
    std::string label;
    std::string value;
    std::string error;
    bool focused;
    bool valid;
    int maxLen;
    int accent;
};

// Dialogue box drawn at the bottom of the screen.
void dialogueBox(Renderer& r, const std::string& speaker, int speakerColor,
                 const std::string& visibleText, bool complete, float time,
                 int index, int total);

} // namespace ui
