// ============================================================================
//  Color.h - RGB color helpers and the shared visual theme.
//
//  WinBGIm encodes an RGB color as 0x03BBGGRR (the same value COLOR(r,g,b)
//  returns). We build the value ourselves with a constexpr function so that
//  palette constants can be compile-time constants.
// ============================================================================
#pragma once

namespace col {

constexpr int rgb(int r, int g, int b) {
    return 0x03000000 | ((b & 255) << 16) | ((g & 255) << 8) | (r & 255);
}
inline int red(int c)   { return c & 255; }
inline int green(int c) { return (c >> 8) & 255; }
inline int blue(int c)  { return (c >> 16) & 255; }

// Linear interpolation between two colors, t in [0,1].
int lerp(int a, int b, float t);
// Multiplies brightness by f (f < 1 darker, f > 1 lighter, clamped).
int shade(int c, float f);
// Hue-based rainbow color, h in [0,1). Used for confetti and effects.
int hsv(float h, float s, float v);

// ---- Shared UI theme (navy + gold "tournament" style) ----------------------
const int Black      = rgb(0, 0, 0);
const int White      = rgb(255, 255, 255);
const int Panel      = rgb(20, 28, 50);
const int PanelLight = rgb(34, 46, 78);
const int PanelDark  = rgb(12, 17, 32);
const int Gold       = rgb(222, 180, 64);
const int GoldLight  = rgb(255, 222, 120);
const int GoldDark   = rgb(150, 112, 30);
const int Text       = rgb(240, 242, 248);
const int TextDim    = rgb(165, 175, 198);
const int Accent     = rgb(70, 160, 255);
const int Success    = rgb(80, 200, 120);
const int Danger     = rgb(232, 84, 84);
const int Warning    = rgb(250, 190, 60);
const int Shadow     = rgb(8, 10, 18);

// Player identity colors (used for name labels and UI cards).
const int Player1    = rgb(70, 150, 255);   // White pieces
const int Player2    = rgb(240, 90, 90);    // Black pieces

// SIU brand-inspired colors used on campus signage.
const int SiuGreen   = rgb(0, 112, 74);
const int SiuMaroon  = rgb(128, 24, 40);

} // namespace col
