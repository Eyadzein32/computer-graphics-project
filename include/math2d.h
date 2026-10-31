// math2d.h - tiny vector / matrix library (we don't depend on GLM so the code
// compiles in every course template). Matrices are column-major like OpenGL.
#pragma once
#include <cmath>
#include <cstdlib>
#include <cstdint>

static const float PI = 3.14159265358979f;

struct Vec2 {
    float x, y;
    Vec2() : x(0), y(0) {}
    Vec2(float X, float Y) : x(X), y(Y) {}
    Vec2 operator+(const Vec2& o) const { return Vec2(x + o.x, y + o.y); }
    Vec2 operator-(const Vec2& o) const { return Vec2(x - o.x, y - o.y); }
    Vec2 operator*(float s) const { return Vec2(x * s, y * s); }
    Vec2& operator+=(const Vec2& o) { x += o.x; y += o.y; return *this; }
};

struct Color {
    float r, g, b, a;
    Color() : r(1), g(1), b(1), a(1) {}
    Color(float R, float G, float B, float A = 1.f) : r(R), g(G), b(B), a(A) {}
    Color withA(float A) const { return Color(r, g, b, A); }
};
// Hex helper: rgb(0xRRGGBB)
inline Color rgb(unsigned int hex, float a = 1.f) {
    return Color(((hex >> 16) & 255) / 255.f, ((hex >> 8) & 255) / 255.f, (hex & 255) / 255.f, a);
}
inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline Color lerpc(const Color& a, const Color& b, float t) {
    return Color(lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t));
}
inline Color shade(const Color& c, float k) { return Color(clampf(c.r * k, 0, 1), clampf(c.g * k, 0, 1), clampf(c.b * k, 0, 1), c.a); }
inline float smooth01(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }
inline float frand() { return (float)rand() / (float)RAND_MAX; }
inline float frand(float a, float b) { return a + (b - a) * frand(); }

// 3x3 affine matrix for 2D transformations (translate / rotate / scale).
struct Mat3 {
    float m[9]; // column-major: m[col*3+row]
    static Mat3 identity() { Mat3 r; for (int i = 0; i < 9; i++) r.m[i] = (i % 4 == 0) ? 1.f : 0.f; return r; }
    static Mat3 translate(float tx, float ty) { Mat3 r = identity(); r.m[6] = tx; r.m[7] = ty; return r; }
    static Mat3 scale(float sx, float sy) { Mat3 r = identity(); r.m[0] = sx; r.m[4] = sy; return r; }
    static Mat3 rotate(float a) {
        Mat3 r = identity(); float c = cosf(a), s = sinf(a);
        r.m[0] = c; r.m[1] = s; r.m[3] = -s; r.m[4] = c; return r;
    }
    Mat3 operator*(const Mat3& b) const {
        Mat3 r;
        for (int c = 0; c < 3; c++)
            for (int rr = 0; rr < 3; rr++) {
                float s = 0;
                for (int k = 0; k < 3; k++) s += m[k * 3 + rr] * b.m[c * 3 + k];
                r.m[c * 3 + rr] = s;
            }
        return r;
    }
    Vec2 apply(const Vec2& p) const { return Vec2(m[0] * p.x + m[3] * p.y + m[6], m[1] * p.x + m[4] * p.y + m[7]); }
};

// 4x4 matrix, only what we need for the projection / view uniforms.
struct Mat4 {
    float m[16];
    static Mat4 identity() { Mat4 r; for (int i = 0; i < 16; i++) r.m[i] = (i % 5 == 0) ? 1.f : 0.f; return r; }
    // Same as glm::ortho(l, r, b, t, -1, 1)
    static Mat4 ortho(float l, float r, float b, float t) {
        Mat4 o = identity();
        o.m[0] = 2.f / (r - l); o.m[5] = 2.f / (t - b); o.m[10] = -1.f;
        o.m[12] = -(r + l) / (r - l); o.m[13] = -(t + b) / (t - b);
        return o;
    }
    // View matrix for a 2D camera: zoom around a point then translate
    static Mat4 camera2D(float camX, float camY, float zoom, float cx, float cy) {
        Mat4 v = identity();
        v.m[0] = zoom; v.m[5] = zoom;
        v.m[12] = cx - zoom * camX; v.m[13] = cy - zoom * camY;
        return v;
    }
};
