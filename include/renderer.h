// renderer.h - 2D batch renderer built on modern OpenGL (VAO + VBO + shaders + textures).
//
// Every shape (rectangle, circle, polygon, text glyph ...) is turned into triangles
// and appended to one big vertex array. The array is uploaded to a VBO and drawn
// with a single glDrawArrays call ("batching") whenever it is full, the texture
// changes or the frame ends.
//
// Hierarchical modelling: a matrix stack (push / translate / rotate / scale / pop)
// transforms vertices, exactly like the model matrix in the "Transformations"
// chapter, so a character's arm can be rotated relative to its body, etc.
#pragma once
#include "gl_includes.h"
#include "shader.h"
#include "math2d.h"
#include "font_data.h"
#include <vector>
#include <string>
#include <cstring>

static const char* RENDER_VS = R"(
#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aUV;
layout (location = 2) in vec4 aColor;
uniform mat4 uProjection;
uniform mat4 uView;
out vec2 vUV;
out vec4 vColor;
void main() {
    vUV = aUV;
    vColor = aColor;
    gl_Position = uProjection * uView * vec4(aPos, 0.0, 1.0);
}
)";

static const char* RENDER_FS = R"(
#version 330 core
in vec2 vUV;
in vec4 vColor;
uniform sampler2D uTexture;
out vec4 FragColor;
void main() {
    FragColor = vColor * texture(uTexture, vUV);
}
)";

enum TextAlign { ALIGN_LEFT, ALIGN_CENTER, ALIGN_RIGHT };

class Renderer {
public:
    struct Vertex { float x, y, u, v, r, g, b, a; };

    GLuint whiteTex = 0, fontTex = 0, sandTex = 0, stoneTex = 0, papyrusTex = 0;

    void init(float logicalW, float logicalH) {
        W = logicalW; H = logicalH;
        shader.create(RENDER_VS, RENDER_FS);

        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, MAX_VERTS * sizeof(Vertex), nullptr, GL_DYNAMIC_DRAW);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(2 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(4 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glBindVertexArray(0);
        verts.reserve(MAX_VERTS);

        unsigned char white[4] = { 255, 255, 255, 255 };
        whiteTex = makeTexture(1, 1, white, false, false);
        buildFontTexture();
        buildProceduralTextures();

        shader.use();
        shader.setInt("uTexture", 0);
        Mat4 p = Mat4::ortho(0, W, 0, H);
        shader.setMat4("uProjection", p.m);
        setView(Mat4::identity());
        stack.clear();
        cur = Mat3::identity();
        currentTex = whiteTex;
    }

    // ---------------------------------------------------------------- frame
    void begin() {
        shader.use();
        glBindVertexArray(vao);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        cur = Mat3::identity();
        stack.clear();
        resetEffects();
        setView(Mat4::identity());
    }
    void end() { flush(); }

    void flush() {
        if (verts.empty()) return;
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, currentTex);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferSubData(GL_ARRAY_BUFFER, 0, verts.size() * sizeof(Vertex), verts.data());
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)verts.size());
        verts.clear();
    }
    void setView(const Mat4& v) { flush(); shader.use(); shader.setMat4("uView", v.m); }
    void setTexture(GLuint t) { if (t != currentTex) { flush(); currentTex = t; } }

    // ---------------------------------------------------------------- matrix stack
    void push() { stack.push_back(cur); }
    void pop() { if (!stack.empty()) { cur = stack.back(); stack.pop_back(); } }
    void translate(float x, float y) { cur = cur * Mat3::translate(x, y); }
    void rotate(float a) { cur = cur * Mat3::rotate(a); }
    void scale(float sx, float sy) { cur = cur * Mat3::scale(sx, sy); }
    void scale(float s) { scale(s, s); }

    // ---------------------------------------------------------------- colour effects
    // tint: blends every colour towards tintColor (used for the red damage shading)
    void setTint(const Color& c, float amount) { tintColor = c; tintAmt = clampf(amount, 0, 1); }
    void setGrayscale(bool g) { gray = g; }   // used for locked cards
    void setAlpha(float a) { alphaMul = a; }
    void resetEffects() { tintAmt = 0; gray = false; alphaMul = 1; }

    // ---------------------------------------------------------------- primitives
    void tri(Vec2 a, Vec2 b, Vec2 c, const Color& col) { tri3(a, b, c, col, col, col); }
    void tri3(Vec2 a, Vec2 b, Vec2 c, const Color& ca, const Color& cb, const Color& cc) {
        setTexture(whiteTex);
        emit(a, 0.5f, 0.5f, ca); emit(b, 0.5f, 0.5f, cb); emit(c, 0.5f, 0.5f, cc);
    }
    void quad(Vec2 a, Vec2 b, Vec2 c, Vec2 d, const Color& col) { tri(a, b, c, col); tri(a, c, d, col); }
    // axis-aligned rectangle, (x,y) = bottom-left corner
    void rect(float x, float y, float w, float h, const Color& col) {
        quad(Vec2(x, y), Vec2(x + w, y), Vec2(x + w, y + h), Vec2(x, y + h), col);
    }
    void rectC(float cx, float cy, float w, float h, const Color& col) { rect(cx - w / 2, cy - h / 2, w, h, col); }
    // vertical gradient rectangle
    void rectGrad(float x, float y, float w, float h, const Color& bottom, const Color& top) {
        tri3(Vec2(x, y), Vec2(x + w, y), Vec2(x + w, y + h), bottom, bottom, top);
        tri3(Vec2(x, y), Vec2(x + w, y + h), Vec2(x, y + h), bottom, top, top);
    }
    void rectOutline(float x, float y, float w, float h, float t, const Color& col) {
        rect(x, y, w, t, col); rect(x, y + h - t, w, t, col);
        rect(x, y + t, t, h - 2 * t, col); rect(x + w - t, y + t, t, h - 2 * t, col);
    }
    void ellipse(float cx, float cy, float rx, float ry, const Color& col, int seg = 28) {
        for (int i = 0; i < seg; i++) {
            float a0 = 2 * PI * i / seg, a1 = 2 * PI * (i + 1) / seg;
            tri(Vec2(cx, cy), Vec2(cx + cosf(a0) * rx, cy + sinf(a0) * ry), Vec2(cx + cosf(a1) * rx, cy + sinf(a1) * ry), col);
        }
    }
    void circle(float cx, float cy, float r, const Color& col, int seg = 28) { ellipse(cx, cy, r, r, col, seg); }
    // radial gradient disc (glows, shadows)
    void glow(float cx, float cy, float r, const Color& inner, const Color& outer, int seg = 32) {
        for (int i = 0; i < seg; i++) {
            float a0 = 2 * PI * i / seg, a1 = 2 * PI * (i + 1) / seg;
            tri3(Vec2(cx, cy), Vec2(cx + cosf(a0) * r, cy + sinf(a0) * r), Vec2(cx + cosf(a1) * r, cy + sinf(a1) * r), inner, outer, outer);
        }
    }
    // pie slice from angle a0 to a1
    void sector(float cx, float cy, float r, float a0, float a1, const Color& col, int seg = 20) {
        for (int i = 0; i < seg; i++) {
            float t0 = a0 + (a1 - a0) * i / seg, t1 = a0 + (a1 - a0) * (i + 1) / seg;
            tri(Vec2(cx, cy), Vec2(cx + cosf(t0) * r, cy + sinf(t0) * r), Vec2(cx + cosf(t1) * r, cy + sinf(t1) * r), col);
        }
    }
    // thick arc (ring segment)
    void arc(float cx, float cy, float r, float thick, float a0, float a1, const Color& col, int seg = 24) {
        float ri = r - thick / 2, ro = r + thick / 2;
        for (int i = 0; i < seg; i++) {
            float t0 = a0 + (a1 - a0) * i / seg, t1 = a0 + (a1 - a0) * (i + 1) / seg;
            Vec2 p0(cx + cosf(t0) * ri, cy + sinf(t0) * ri), p1(cx + cosf(t0) * ro, cy + sinf(t0) * ro);
            Vec2 p2(cx + cosf(t1) * ro, cy + sinf(t1) * ro), p3(cx + cosf(t1) * ri, cy + sinf(t1) * ri);
            quad(p0, p1, p2, p3, col);
        }
    }
    void line(Vec2 a, Vec2 b, float thick, const Color& col) {
        Vec2 d = b - a; float len = sqrtf(d.x * d.x + d.y * d.y);
        if (len < 1e-5f) return;
        Vec2 n(-d.y / len * thick / 2, d.x / len * thick / 2);
        quad(a + n, b + n, b - n, a - n, col);
    }
    // convex polygon (triangle fan)
    void polygon(const Vec2* p, int n, const Color& col) {
        for (int i = 1; i + 1 < n; i++) tri(p[0], p[i], p[i + 1], col);
    }
    void roundRect(float x, float y, float w, float h, float r, const Color& col) {
        r = fminf(r, fminf(w, h) / 2);
        rect(x + r, y, w - 2 * r, h, col);
        rect(x, y + r, r, h - 2 * r, col);
        rect(x + w - r, y + r, r, h - 2 * r, col);
        sector(x + r, y + r, r, PI, 1.5f * PI, col, 6);
        sector(x + w - r, y + r, r, 1.5f * PI, 2 * PI, col, 6);
        sector(x + w - r, y + h - r, r, 0, 0.5f * PI, col, 6);
        sector(x + r, y + h - r, r, 0.5f * PI, PI, col, 6);
    }
    // textured rectangle (uv in texture space; texture uses GL_REPEAT so uv may exceed 1)
    void texRect(GLuint tex, float x, float y, float w, float h, float u0, float v0, float u1, float v1, const Color& col) {
        setTexture(tex);
        emit(Vec2(x, y), u0, v0, col); emit(Vec2(x + w, y), u1, v0, col); emit(Vec2(x + w, y + h), u1, v1, col);
        emit(Vec2(x, y), u0, v0, col); emit(Vec2(x + w, y + h), u1, v1, col); emit(Vec2(x, y + h), u0, v1, col);
    }

    // ---------------------------------------------------------------- text
    float textWidth(const std::string& s, float size) const {
        float sc = size / FONT_PX, w = 0;
        for (size_t i = 0; i < s.size(); i++) {
            int c = (unsigned char)s[i];
            if (c < 32 || c > 126) c = '?';
            w += FONT_ADVANCE[c - 32] * sc;
        }
        return w;
    }
    // (x,y) = baseline position
    void text(const std::string& s, float x, float y, float size, const Color& col, TextAlign align = ALIGN_LEFT) {
        float sc = size / FONT_PX;
        float w = textWidth(s, size);
        if (align == ALIGN_CENTER) x -= w / 2; else if (align == ALIGN_RIGHT) x -= w;
        float atlasW = (float)(FONT_CELL_W * FONT_COLS), atlasH = (float)(FONT_CELL_H * FONT_ROWS);
        for (size_t i = 0; i < s.size(); i++) {
            int c = (unsigned char)s[i];
            if (c < 32 || c > 126) c = '?';
            int idx = c - 32;
            float adv = FONT_ADVANCE[idx] * sc;
            if (c != ' ') {
                int gcol = idx % FONT_COLS, grow = idx / FONT_COLS;
                float cw = FONT_CELL_W * sc, ch = FONT_CELL_H * sc;
                float gx = x + adv / 2 - cw / 2;
                float gy = y - (FONT_CELL_H - FONT_BASELINE) * sc;
                float u0 = gcol * FONT_CELL_W / atlasW, u1 = (gcol + 1) * FONT_CELL_W / atlasW;
                float vTop = grow * FONT_CELL_H / atlasH, vBot = (grow + 1) * FONT_CELL_H / atlasH;
                texRect(fontTex, gx, gy, cw, ch, u0, vBot, u1, vTop, col);
            }
            x += adv;
        }
    }
    // text with a soft dark shadow for readability
    void textShadow(const std::string& s, float x, float y, float size, const Color& col, TextAlign align = ALIGN_LEFT) {
        Color sh(0, 0, 0, 0.55f * col.a);
        text(s, x + size * 0.06f, y - size * 0.06f, size, sh, align);
        text(s, x, y, size, col, align);
    }

private:
    static const int MAX_VERTS = 120000;
    Shader shader;
    GLuint vao = 0, vbo = 0, currentTex = 0;
    std::vector<Vertex> verts;
    std::vector<Mat3> stack;
    Mat3 cur;
    float W = 1280, H = 720;
    Color tintColor; float tintAmt = 0; bool gray = false; float alphaMul = 1;

    void emit(Vec2 p, float u, float v, Color c) {
        if (verts.size() >= (size_t)MAX_VERTS) flush();   // MAX_VERTS is a multiple of 3 -> always on a triangle boundary
        Vec2 q = cur.apply(p);
        if (tintAmt > 0) { float a = c.a; c = lerpc(c, tintColor, tintAmt); c.a = a; }
        if (gray) { float l = 0.3f * c.r + 0.59f * c.g + 0.11f * c.b; l = 0.25f + l * 0.6f; c.r = c.g = c.b = l; }
        c.a *= alphaMul;
        Vertex vx = { q.x, q.y, u, v, c.r, c.g, c.b, c.a };
        verts.push_back(vx);
    }

    static GLuint makeTexture(int w, int h, const unsigned char* rgba, bool repeat, bool mipmap) {
        GLuint t;
        glGenTextures(1, &t);
        glBindTexture(GL_TEXTURE_2D, t);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mipmap ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
        if (mipmap) glGenerateMipmap(GL_TEXTURE_2D);
        return t;
    }

    void buildFontTexture() {
        int w = FONT_CELL_W * FONT_COLS, h = FONT_CELL_H * FONT_ROWS;
        std::vector<unsigned char> px((size_t)w * h * 4, 0);
        size_t p = 0;
        for (unsigned int i = 0; i < FONT_RLE_SIZE && p < (size_t)w * h; i++) {
            unsigned char b = FONT_RLE[i];
            if (b & 0x80) { p += (b & 0x7F) + 1; continue; }
            px[p * 4 + 0] = 255; px[p * 4 + 1] = 255; px[p * 4 + 2] = 255; px[p * 4 + 3] = (unsigned char)(b * 17);
            p++;
        }
        for (size_t i = 0; i < (size_t)w * h; i++) { px[i * 4] = px[i * 4 + 1] = px[i * 4 + 2] = 255; }
        fontTex = makeTexture(w, h, px.data(), false, true);
    }

    // --- procedural textures (value noise) ------------------------------
    static float hash2(int x, int y, int seed) {
        unsigned int h = (unsigned int)x * 374761393u + (unsigned int)y * 668265263u + (unsigned int)seed * 2246822519u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return ((h ^ (h >> 16)) & 0xFFFF) / 65535.f;
    }
    static float vnoise(float x, float y, int period, int seed) {
        int x0 = (int)floorf(x), y0 = (int)floorf(y);
        float fx = x - x0, fy = y - y0;
        fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
        auto H = [&](int a, int b) { return hash2(((a % period) + period) % period, ((b % period) + period) % period, seed); };
        float a = H(x0, y0), b = H(x0 + 1, y0), c = H(x0, y0 + 1), d = H(x0 + 1, y0 + 1);
        return lerpf(lerpf(a, b, fx), lerpf(c, d, fx), fy);
    }
    static float fbm(float x, float y, int basePeriod, int seed) {
        float s = 0, amp = 0.5f, f = 1; int per = basePeriod;
        for (int o = 0; o < 4; o++) { s += amp * vnoise(x * f, y * f, per, seed + o); amp *= 0.5f; f *= 2; per *= 2; }
        return s;
    }
    void buildProceduralTextures() {
        const int N = 128;
        std::vector<unsigned char> px(N * N * 4);
        // sand: warm noise with tiny grains (multiplied with vertex colour)
        for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
            float n = fbm(x / 16.f, y / 16.f, 8, 11);
            float g = hash2(x, y, 99);
            float v = 0.82f + n * 0.25f + (g > 0.93f ? 0.08f : 0) - (g < 0.05f ? 0.06f : 0);
            v = clampf(v, 0, 1);
            int i = (y * N + x) * 4;
            px[i] = (unsigned char)(255 * v); px[i + 1] = (unsigned char)(255 * v * 0.97f); px[i + 2] = (unsigned char)(255 * v * 0.92f); px[i + 3] = 255;
        }
        sandTex = makeTexture(N, N, px.data(), true, true);
        // sandstone blocks: noise + mortar lines
        for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
            int row = y / 32; int ox = (row % 2) * 32;
            bool mortar = (y % 32) < 2 || ((x + ox) % 64) < 2;
            float n = fbm(x / 12.f, y / 12.f, 10, 5);
            float v = mortar ? 0.62f : 0.85f + n * 0.2f;
            int i = (y * N + x) * 4;
            px[i] = (unsigned char)(255 * clampf(v, 0, 1)); px[i + 1] = (unsigned char)(255 * clampf(v * 0.96f, 0, 1)); px[i + 2] = (unsigned char)(255 * clampf(v * 0.9f, 0, 1)); px[i + 3] = 255;
        }
        stoneTex = makeTexture(N, N, px.data(), true, true);
        // papyrus: horizontal + vertical fibres
        for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
            float fx = vnoise(x / 2.f, y / 24.f, 64, 21), fy = vnoise(x / 24.f, y / 2.f, 64, 22);
            float v = 0.86f + 0.08f * fx + 0.06f * fy - 0.05f * fbm(x / 20.f, y / 20.f, 6, 3);
            int i = (y * N + x) * 4;
            px[i] = (unsigned char)(255 * clampf(v, 0, 1)); px[i + 1] = (unsigned char)(255 * clampf(v * 0.95f, 0, 1)); px[i + 2] = (unsigned char)(255 * clampf(v * 0.85f, 0, 1)); px[i + 3] = 255;
        }
        papyrusTex = makeTexture(N, N, px.data(), true, true);
    }
};
