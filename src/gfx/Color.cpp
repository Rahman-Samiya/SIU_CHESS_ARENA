#include "gfx/Color.h"
#include <cmath>

namespace col {

static int clamp255(float v) {
    if (v < 0) return 0;
    if (v > 255) return 255;
    return (int)(v + 0.5f);
}

int lerp(int a, int b, float t) {
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    return rgb(clamp255(red(a)   + (red(b)   - red(a))   * t),
               clamp255(green(a) + (green(b) - green(a)) * t),
               clamp255(blue(a)  + (blue(b)  - blue(a))  * t));
}

int shade(int c, float f) {
    return rgb(clamp255(red(c) * f), clamp255(green(c) * f), clamp255(blue(c) * f));
}

int hsv(float h, float s, float v) {
    h = h - std::floor(h);
    float i = std::floor(h * 6.0f);
    float f = h * 6.0f - i;
    float p = v * (1 - s), q = v * (1 - f * s), t = v * (1 - (1 - f) * s);
    float r, g, b;
    switch ((int)i % 6) {
        case 0:  r = v; g = t; b = p; break;
        case 1:  r = q; g = v; b = p; break;
        case 2:  r = p; g = v; b = t; break;
        case 3:  r = p; g = q; b = v; break;
        case 4:  r = t; g = p; b = v; break;
        default: r = v; g = p; b = q; break;
    }
    return rgb(clamp255(r * 255), clamp255(g * 255), clamp255(b * 255));
}

} // namespace col
