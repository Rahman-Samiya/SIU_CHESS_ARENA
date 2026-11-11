// ============================================================================
//  Transform2D.h - 2D homogeneous-coordinate transformations.
//
//  Every point is treated as the column vector [x y 1]^T and transformed by a
//  3x3 matrix. Composite transforms are built by matrix multiplication, e.g.
//  rotation about a pivot = T(pivot) * R(angle) * T(-pivot).
//
//  Used for: character / chess-piece translation, zoom & scene-transition
//  scaling, rotating ceiling fans, clock hands, trophy light rays, confetti.
// ============================================================================
#pragma once
#include <vector>

struct Vec2 {
    float x, y;
    Vec2() : x(0), y(0) {}
    Vec2(float x_, float y_) : x(x_), y(y_) {}
    Vec2 operator+(const Vec2& o) const { return Vec2(x + o.x, y + o.y); }
    Vec2 operator-(const Vec2& o) const { return Vec2(x - o.x, y - o.y); }
    Vec2 operator*(float s) const { return Vec2(x * s, y * s); }
    float length() const;
    Vec2 normalized() const;
};

float lerpf(float a, float b, float t);
float clampf(float v, float lo, float hi);
// Smooth ease-in-out curve for animations (t in [0,1]).
float easeInOut(float t);
float easeOutBack(float t);

class Matrix3 {
public:
    float m[3][3];

    Matrix3();                                   // identity
    static Matrix3 identity();
    static Matrix3 translation(float tx, float ty);
    static Matrix3 scaling(float sx, float sy);
    static Matrix3 rotation(float radians);      // about the origin
    // Composite transforms about an arbitrary pivot point.
    static Matrix3 rotationAbout(float cx, float cy, float radians);
    static Matrix3 scalingAbout(float cx, float cy, float sx, float sy);

    Matrix3 operator*(const Matrix3& o) const;   // matrix composition
    Vec2 apply(const Vec2& p) const;             // transform one point
    void applyTo(std::vector<Vec2>& pts) const;  // transform a polygon
};
