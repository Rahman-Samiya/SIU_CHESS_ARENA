#include "core/InputManager.h"
#include <graphics.h>
#include <windows.h>
#include <cstring>

InputManager::InputManager()
    : enabled(true), mx_(0), my_(0), curMouse_(false), prevMouse_(false),
      clicked_(false), rightClicked_(false), prevRight_(false), focused_(true) {
    std::memset(cur_, 0, sizeof(cur_));
    std::memset(prev_, 0, sizeof(prev_));
}

// True when the foreground window belongs to this process (the BGI window).
static bool appHasFocus() {
    HWND fg = GetForegroundWindow();
    if (!fg) return false;
    DWORD pid = 0;
    GetWindowThreadProcessId(fg, &pid);
    return pid == GetCurrentProcessId();
}

void InputManager::update() {
    std::memcpy(prev_, cur_, sizeof(cur_));
    prevMouse_ = curMouse_;
    typed_.clear();
    clicked_ = false;
    rightClicked_ = false;

    // Drain the BGI keyboard queue every frame so it never backs up.
    while (kbhit()) {
        int c = getch();
        if (c == 0 || c == 224) { getch(); continue; }   // extended key: ignore 2nd byte
        if (enabled) typed_ += (char)c;
    }
    // Drain mouse click queues (positions are read live below).
    int cx, cy;
    bool bgiClick = false, bgiRight = false;
    while (ismouseclick(WM_LBUTTONDOWN)) { getmouseclick(WM_LBUTTONDOWN, cx, cy); bgiClick = true; }
    while (ismouseclick(WM_RBUTTONDOWN)) { getmouseclick(WM_RBUTTONDOWN, cx, cy); bgiRight = true; }
    while (ismouseclick(WM_LBUTTONUP)) getmouseclick(WM_LBUTTONUP, cx, cy);
    while (ismouseclick(WM_MOUSEMOVE)) getmouseclick(WM_MOUSEMOVE, cx, cy);

    focused_ = appHasFocus();
    if (!enabled || !focused_) {
        std::memset(cur_, 0, sizeof(cur_));
        curMouse_ = false;
        typed_.clear();
        return;
    }
    for (int vk = 1; vk < 256; ++vk) cur_[vk] = (GetAsyncKeyState(vk) & 0x8000) != 0;
    // mousex()/mousey() only change on WM_MOUSEMOVE inside the window, so a
    // cursor that has left the window would keep "hovering" a button. Read the
    // live cursor position instead and report (-1,-1) when it is outside.
    POINT pt;
    HWND wnd = GetForegroundWindow();       // our BGI window (focus checked above)
    RECT rc;
    if (GetCursorPos(&pt) && ScreenToClient(wnd, &pt) && GetClientRect(wnd, &rc) &&
        pt.x >= 0 && pt.y >= 0 && pt.x < rc.right && pt.y < rc.bottom) {
        mx_ = pt.x;
        my_ = pt.y;
    } else {
        mx_ = my_ = -1;
    }
    curMouse_ = cur_[VK_LBUTTON];
    // Clicks come only from the BGI event queue (WM_LBUTTONDOWN inside our
    // window), so one physical click is reported exactly once.
    clicked_ = bgiClick;
    rightClicked_ = bgiRight;
}

bool InputManager::down(int vk) const { return vk > 0 && vk < 256 && cur_[vk]; }
bool InputManager::pressed(int vk) const { return vk > 0 && vk < 256 && cur_[vk] && !prev_[vk]; }
bool InputManager::released(int vk) const { return vk > 0 && vk < 256 && !cur_[vk] && prev_[vk]; }

bool InputManager::mouseIn(int x1, int y1, int x2, int y2) const {
    return mx_ >= x1 && mx_ <= x2 && my_ >= y1 && my_ <= y2;
}

void InputManager::consume() {
    // Mark all currently held keys as "already down" so pressed() is false.
    std::memcpy(prev_, cur_, sizeof(cur_));
    typed_.clear();
    clicked_ = false;
    rightClicked_ = false;
}
