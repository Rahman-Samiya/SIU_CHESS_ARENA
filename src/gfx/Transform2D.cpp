#include "gfx/Transform2D.h"
#include <cmath>

float Vec2::length() const { return std::sqrt(x * x + y * y); }

Vec2 Vec2::normalized() const {
    float l = length();
    return l > 1e-6f ? Vec2(x / l, y / l) : Vec2(0, 0);
}

float lerpf(float a, float b, float t) { return a + (b - a) * t; }

float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

float easeInOut(float t) {
    t = clampf(t, 0, 1);
    return t * t * (3 - 2 * t);
}

float easeOutBack(float t) {
    t = clampf(t, 0, 1);
    const float c1 = 1.70158f, c3 = c1 + 1;
    float u = t - 1;
    return 1 + c3 * u * u * u + c1 * u * u;
}

Matrix3::Matrix3() {
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c) m[r][c] = (r == c) ? 1.0f : 0.0f;
}

Matrix3 Matrix3::identity() { return Matrix3(); }

//  | 1 0 tx |
//  | 0 1 ty |
//  | 0 0 1  |
Matrix3 Matrix3::translation(float tx, float ty) {
    Matrix3 t;
    t.m[0][2] = tx;
    t.m[1][2] = ty;
    return t;
}

//  | sx 0  0 |
//  | 0  sy 0 |
//  | 0  0  1 |
Matrix3 Matrix3::scaling(float sx, float sy) {
    Matrix3 s;
    s.m[0][0] = sx;
    s.m[1][1] = sy;
    return s;
}

//  | cos -sin 0 |
//  | sin  cos 0 |
//  | 0    0   1 |
Matrix3 Matrix3::rotation(float a) {
    Matrix3 r;
    float c = std::cos(a), s = std::sin(a);
    r.m[0][0] = c;  r.m[0][1] = -s;
    r.m[1][0] = s;  r.m[1][1] = c;
    return r;
}

Matrix3 Matrix3::rotationAbout(float cx, float cy, float a) {
    return translation(cx, cy) * rotation(a) * translation(-cx, -cy);
}

Matrix3 Matrix3::scalingAbout(float cx, float cy, float sx, float sy) {
    return translation(cx, cy) * scaling(sx, sy) * translation(-cx, -cy);
}

Matrix3 Matrix3::operator*(const Matrix3& o) const {
    Matrix3 r;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) {
            float sum = 0;
            for (int k = 0; k < 3; ++k) sum += m[i][k] * o.m[k][j];
            r.m[i][j] = sum;
        }
    return r;
}

Vec2 Matrix3::apply(const Vec2& p) const {
    return Vec2(m[0][0] * p.x + m[0][1] * p.y + m[0][2],
                m[1][0] * p.x + m[1][1] * p.y + m[1][2]);
}

void Matrix3::applyTo(std::vector<Vec2>& pts) const {
    for (size_t i = 0; i < pts.size(); ++i) pts[i] = apply(pts[i]);
}
