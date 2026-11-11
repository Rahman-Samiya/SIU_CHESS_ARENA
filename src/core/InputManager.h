// ============================================================================
//  InputManager.h - keyboard and mouse input for one frame.
//
//  graphics.h only offers getch()/kbhit(), which report one key at a time.
//  Two players moving simultaneously need *held-key* state, so movement keys
//  are polled with the Win32 GetAsyncKeyState() and compared with the previous
//  frame to detect "pressed this frame" edges. Typed characters (for the name
//  registration form) still come from the BGI getch() queue.
// ============================================================================
#pragma once
#include <string>

class InputManager {
public:
    InputManager();
    void update();               // call once per frame

    bool down(int vk) const;     // key is held
    bool pressed(int vk) const;  // key went down this frame
    bool released(int vk) const;

    // Printable characters typed this frame plus control chars:
    // '\b' backspace, '\r' enter, '\t' tab, 27 escape.
    const std::string& typed() const { return typed_; }

    int mouseX() const { return mx_; }
    int mouseY() const { return my_; }
    bool mouseDown() const { return curMouse_; }
    bool mouseClicked() const { return clicked_; }      // left button pressed this frame
    bool rightClicked() const { return rightClicked_; }
    bool mouseIn(int x1, int y1, int x2, int y2) const;

    bool focused() const { return focused_; }
    // Swallows this frame's input (used after a scene change so a key press
    // does not trigger two things).
    void consume();
    bool enabled;                // false during scripted/screenshot runs

private:
    bool cur_[256], prev_[256];
    std::string typed_;
    int mx_, my_;
    bool curMouse_, prevMouse_, clicked_, rightClicked_, prevRight_;
    bool focused_;
};

// Virtual-key helpers for readability.
namespace keys {
const int P1_UP = 'W', P1_DOWN = 'S', P1_LEFT = 'A', P1_RIGHT = 'D', P1_ACT = 'E';
}
