// renderer.h - drawing functions
#pragma once
#include <glad/glad.h>
#include "shader.h"
#include "font_data.h"

#define STB_IMAGE_IMPLEMENTATION   // only define this once
#include "stb_image.h"
#include <iostream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <string>
#include <cmath>

// ---- shaders ----
const char* vertexShaderSource = R"(
#version 430 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;

out vec2 TexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec4 texRect;   // which part of the texture to use: xy = offset, zw = scale

void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    TexCoord = texRect.xy + aTexCoord * texRect.zw;
}
)";

const char* fragmentShaderSource = R"(
#version 430 core
out vec4 FragColor;

in vec2 TexCoord;

uniform vec4 color;          // main colour
uniform bool useGradient;    // vertical gradient from color (bottom) to color2 (top)
uniform vec4 color2;
uniform bool useTexture;
uniform sampler2D texture1;
uniform vec4 tintColor;      // red when a character is hurt
uniform float tintAmount;    // 0 = no tint, 1 = fully tintColor
uniform bool grayscale;      // for locked cards

void main()
{
    vec4 c = color;
    if (useGradient)
        c = mix(color, color2, TexCoord.y);
    if (useTexture)
        c = c * texture(texture1, TexCoord);
    c.rgb = mix(c.rgb, tintColor.rgb, tintAmount);
    if (grayscale) {
        float g = dot(c.rgb, vec3(0.299, 0.587, 0.114));
        c.rgb = vec3(g);
    }
    FragColor = c;
}
)";

// ---- helpers ----
// makes a colour from a hex code
inline glm::vec4 rgb(unsigned int hex, float alpha = 1.0f) {
    return glm::vec4(((hex >> 16) & 0xFF) / 255.0f, ((hex >> 8) & 0xFF) / 255.0f, (hex & 0xFF) / 255.0f, alpha);
}

enum TextAlign { ALIGN_LEFT, ALIGN_CENTER, ALIGN_RIGHT };

// ---- renderer state ----
Shader shader;
unsigned int quadVAO, quadVBO, quadEBO;
unsigned int circleVAO, circleVBO;
unsigned int triangleVAO, triangleVBO;
unsigned int polyVAO, polyVBO;          // for custom shapes
const int CIRCLE_SEGMENTS = 48;
const int MAX_POLY_POINTS = 64;
unsigned int fontTexture;

// position and texture coords layout
void setVertexAttributes() {
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
}

// loads an image as a texture
unsigned int loadTexture(const char* path, bool pixelArt = false)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char* data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data)
    {
        GLenum format = GL_RGB;
        if (nrComponents == 1) format = GL_RED;
        else if (nrComponents == 3) format = GL_RGB;
        else if (nrComponents == 4) format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        if (pixelArt) {
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        }
        else {
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        }

        stbi_image_free(data);
    }
    else
    {
        std::cout << "Texture failed to load at path: " << path << std::endl;
        stbi_image_free(data);
    }
    return textureID;
}

// makes the font texture from font_data.h
void createFontTexture() {
    int w = FONT_CELL_W * FONT_COLS, h = FONT_CELL_H * FONT_ROWS;
    std::vector<unsigned char> px((size_t)w * h * 4, 255);
    size_t p = 0;
    for (unsigned int i = 0; i < FONT_RLE_SIZE && p < (size_t)w * h; i++) {
        unsigned char b = FONT_RLE[i];
        if (b & 0x80) {                         // empty pixels
            for (int k = 0; k <= (b & 0x7F) && p < (size_t)w * h; k++) px[p++ * 4 + 3] = 0;
        } else {                                // one filled pixel
            px[p++ * 4 + 3] = (unsigned char)(b * 17);
        }
    }
    for (; p < (size_t)w * h; p++) px[p * 4 + 3] = 0;

    glGenTextures(1, &fontTexture);
    glBindTexture(GL_TEXTURE_2D, fontTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

// ---- setup ----
void initRenderer(float screenWidth, float screenHeight) {
    shader.compile(vertexShaderSource, fragmentShaderSource);

    // rectangle
    float quadVertices[] = {
        // positions          // texture coords
         0.5f,  0.5f, 0.0f,   1.0f, 1.0f,   // top right
         0.5f, -0.5f, 0.0f,   1.0f, 0.0f,   // bottom right
        -0.5f, -0.5f, 0.0f,   0.0f, 0.0f,   // bottom left
        -0.5f,  0.5f, 0.0f,   0.0f, 1.0f    // top left
    };
    unsigned int quadIndices[] = { 0, 1, 3,   1, 2, 3 };
    glGenVertexArrays(1, &quadVAO);
    glGenBuffers(1, &quadVBO);
    glGenBuffers(1, &quadEBO);
    glBindVertexArray(quadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, quadEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(quadIndices), quadIndices, GL_STATIC_DRAW);
    setVertexAttributes();

    // circle
    std::vector<float> circleVertices;
    circleVertices.insert(circleVertices.end(), { 0.0f, 0.0f, 0.0f, 0.5f, 0.5f });
    for (int i = 0; i <= CIRCLE_SEGMENTS; i++) {
        float angle = 2.0f * 3.14159265f * i / CIRCLE_SEGMENTS;
        float x = 0.5f * cosf(angle), y = 0.5f * sinf(angle);
        circleVertices.insert(circleVertices.end(), { x, y, 0.0f, x + 0.5f, y + 0.5f });
    }
    glGenVertexArrays(1, &circleVAO);
    glGenBuffers(1, &circleVBO);
    glBindVertexArray(circleVAO);
    glBindBuffer(GL_ARRAY_BUFFER, circleVBO);
    glBufferData(GL_ARRAY_BUFFER, circleVertices.size() * sizeof(float), circleVertices.data(), GL_STATIC_DRAW);
    setVertexAttributes();

    // triangle
    float triangleVertices[] = {
        -0.5f, -0.5f, 0.0f,   0.0f, 0.0f,
         0.5f, -0.5f, 0.0f,   1.0f, 0.0f,
         0.0f,  0.5f, 0.0f,   0.5f, 1.0f
    };
    glGenVertexArrays(1, &triangleVAO);
    glGenBuffers(1, &triangleVBO);
    glBindVertexArray(triangleVAO);
    glBindBuffer(GL_ARRAY_BUFFER, triangleVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(triangleVertices), triangleVertices, GL_STATIC_DRAW);
    setVertexAttributes();

    // custom polygon buffer
    glGenVertexArrays(1, &polyVAO);
    glGenBuffers(1, &polyVBO);
    glBindVertexArray(polyVAO);
    glBindBuffer(GL_ARRAY_BUFFER, polyVBO);
    glBufferData(GL_ARRAY_BUFFER, MAX_POLY_POINTS * 5 * sizeof(float), NULL, GL_DYNAMIC_DRAW);
    setVertexAttributes();

    glBindVertexArray(0);

    createFontTexture();

    // turn on transparency
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    stbi_set_flip_vertically_on_load(true);   // flip images

    shader.use();
    shader.setInt("texture1", 0);
    shader.setMat4("projection", glm::ortho(0.0f, screenWidth, 0.0f, screenHeight, -1.0f, 1.0f));
    shader.setMat4("view", glm::mat4(1.0f));
    shader.setVec4("tintColor", glm::vec4(1.0f, 0.0f, 0.0f, 1.0f));
    shader.setFloat("tintAmount", 0.0f);
    shader.setBool("grayscale", false);
}

// call at the start of every frame
void beginFrame() {
    shader.use();
    shader.setMat4("view", glm::mat4(1.0f));
    shader.setFloat("tintAmount", 0.0f);
    shader.setBool("grayscale", false);
}

// ---- effects ----
void setCamera(const glm::mat4& view) { shader.setMat4("view", view); }
void setTint(const glm::vec4& color, float amount) { shader.setVec4("tintColor", color); shader.setFloat("tintAmount", amount); }
void setGrayscale(bool on) { shader.setBool("grayscale", on); }

// ---- core draw call ----
// draws one basic shape
enum ShapeType { SHAPE_QUAD, SHAPE_CIRCLE, SHAPE_TRIANGLE };

void drawShape(ShapeType shape, const glm::mat4& model, const glm::vec4& color,
                      unsigned int texture = 0, glm::vec4 texRect = glm::vec4(0, 0, 1, 1),
                      bool gradient = false, glm::vec4 color2 = glm::vec4(0)) {
    shader.setMat4("model", model);
    shader.setVec4("color", color);
    shader.setBool("useGradient", gradient);
    shader.setVec4("color2", color2);
    shader.setBool("useTexture", texture != 0);
    shader.setVec4("texRect", texRect);
    if (texture != 0) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
    }
    if (shape == SHAPE_QUAD) {
        glBindVertexArray(quadVAO);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    } else if (shape == SHAPE_CIRCLE) {
        glBindVertexArray(circleVAO);
        glDrawArrays(GL_TRIANGLE_FAN, 0, CIRCLE_SEGMENTS + 2);
    } else {
        glBindVertexArray(triangleVAO);
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }
}

// moves and scales a shape to its place
glm::mat4 placeShape(const glm::mat4& parent, float cx, float cy, float w, float h) {
    glm::mat4 model = glm::translate(parent, glm::vec3(cx, cy, 0.0f));
    return glm::scale(model, glm::vec3(w, h, 1.0f));
}

// ---- shapes ----

void drawRect(const glm::mat4& parent, float x, float y, float w, float h, const glm::vec4& color) {
    drawShape(SHAPE_QUAD, placeShape(parent, x + w / 2, y + h / 2, w, h), color);
}
void drawRect(float x, float y, float w, float h, const glm::vec4& color) { drawRect(glm::mat4(1.0f), x, y, w, h, color); }

// rectangle with a gradient
void drawGradientRect(const glm::mat4& parent, float x, float y, float w, float h, const glm::vec4& bottom, const glm::vec4& top) {
    drawShape(SHAPE_QUAD, placeShape(parent, x + w / 2, y + h / 2, w, h), bottom, 0, glm::vec4(0, 0, 1, 1), true, top);
}
void drawGradientRect(float x, float y, float w, float h, const glm::vec4& bottom, const glm::vec4& top) { drawGradientRect(glm::mat4(1.0f), x, y, w, h, bottom, top); }

// rectangle outline
void drawRectOutline(float x, float y, float w, float h, float thickness, const glm::vec4& color) {
    drawRect(x, y, w, thickness, color);
    drawRect(x, y + h - thickness, w, thickness, color);
    drawRect(x, y, thickness, h, color);
    drawRect(x + w - thickness, y, thickness, h, color);
}

// ellipse and circle
void drawEllipse(const glm::mat4& parent, float cx, float cy, float rx, float ry, const glm::vec4& color) {
    drawShape(SHAPE_CIRCLE, placeShape(parent, cx, cy, rx * 2, ry * 2), color);
}
void drawEllipse(float cx, float cy, float rx, float ry, const glm::vec4& color) { drawEllipse(glm::mat4(1.0f), cx, cy, rx, ry, color); }
void drawCircle(const glm::mat4& parent, float cx, float cy, float r, const glm::vec4& color) { drawEllipse(parent, cx, cy, r, r, color); }
void drawCircle(float cx, float cy, float r, const glm::vec4& color) { drawEllipse(glm::mat4(1.0f), cx, cy, r, r, color); }

// triangle pointing up
void drawTriangle(const glm::mat4& parent, float cx, float cy, float w, float h, const glm::vec4& color) {
    drawShape(SHAPE_TRIANGLE, placeShape(parent, cx, cy, w, h), color);
}
void drawTriangle(float cx, float cy, float w, float h, const glm::vec4& color) { drawTriangle(glm::mat4(1.0f), cx, cy, w, h, color); }

// shape from a list of points
void drawPolygon(const glm::mat4& parent, const std::vector<glm::vec2>& points, const glm::vec4& color) {
    if (points.size() < 3 || points.size() > (size_t)MAX_POLY_POINTS) return;
    std::vector<float> data;
    for (size_t i = 0; i < points.size(); i++)
        data.insert(data.end(), { points[i].x, points[i].y, 0.0f, 0.5f, 0.5f });
    glBindBuffer(GL_ARRAY_BUFFER, polyVBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, data.size() * sizeof(float), data.data());
    shader.setMat4("model", parent);
    shader.setVec4("color", color);
    shader.setBool("useGradient", false);
    shader.setBool("useTexture", false);
    shader.setVec4("texRect", glm::vec4(0, 0, 1, 1));
    glBindVertexArray(polyVAO);
    glDrawArrays(GL_TRIANGLE_FAN, 0, (GLsizei)points.size());
}
void drawPolygon(const std::vector<glm::vec2>& points, const glm::vec4& color) { drawPolygon(glm::mat4(1.0f), points, color); }

// thick line between two points
void drawLine(const glm::mat4& parent, float x1, float y1, float x2, float y2, float thickness, const glm::vec4& color) {
    float dx = x2 - x1, dy = y2 - y1;
    float length = sqrtf(dx * dx + dy * dy);
    glm::mat4 model = glm::translate(parent, glm::vec3((x1 + x2) / 2, (y1 + y2) / 2, 0.0f));
    model = glm::rotate(model, atan2f(dy, dx), glm::vec3(0.0f, 0.0f, 1.0f));
    model = glm::scale(model, glm::vec3(length, thickness, 1.0f));
    drawShape(SHAPE_QUAD, model, color);
}
void drawLine(float x1, float y1, float x2, float y2, float thickness, const glm::vec4& color) { drawLine(glm::mat4(1.0f), x1, y1, x2, y2, thickness, color); }

// rectangle with round corners
void drawRoundRect(float x, float y, float w, float h, float r, const glm::vec4& color) {
    r = fminf(r, fminf(w, h) / 2);
    drawRect(x + r, y, w - 2 * r, h, color);
    drawRect(x, y + r, r, h - 2 * r, color);
    drawRect(x + w - r, y + r, r, h - 2 * r, color);
    drawCircle(x + r, y + r, r, color);
    drawCircle(x + w - r, y + r, r, color);
    drawCircle(x + r, y + h - r, r, color);
    drawCircle(x + w - r, y + h - r, r, color);
}

// rectangle with a repeating texture
void drawTexturedRect(unsigned int texture, float x, float y, float w, float h, float repeatX, float repeatY, const glm::vec4& color) {
    drawShape(SHAPE_QUAD, placeShape(glm::mat4(1.0f), x + w / 2, y + h / 2, w, h), color, texture, glm::vec4(0, 0, repeatX, repeatY));
}

// draws a picture on a rectangle
void drawSprite(const glm::mat4& parent, unsigned int texture, float x, float y, float w, float h,
                bool flipX = false, const glm::vec4& color = glm::vec4(1.0f)) {
    glm::vec4 texRect = flipX ? glm::vec4(1, 0, -1, 1) : glm::vec4(0, 0, 1, 1);
    drawShape(SHAPE_QUAD, placeShape(parent, x + w / 2, y + h / 2, w, h), color, texture, texRect);
}
void drawSprite(unsigned int texture, float x, float y, float w, float h, bool flipX = false, const glm::vec4& color = glm::vec4(1.0f)) {
    drawSprite(glm::mat4(1.0f), texture, x, y, w, h, flipX, color);
}

// draws only part of a picture
void drawSpritePart(unsigned int texture, float x, float y, float w, float h, glm::vec4 texRect, const glm::vec4& color = glm::vec4(1.0f)) {
    drawShape(SHAPE_QUAD, placeShape(glm::mat4(1.0f), x + w / 2, y + h / 2, w, h), color, texture, texRect);
}

// ---- text ----
// width of a text in pixels
float textWidth(const std::string& text, float size) {
    float scale = size / FONT_PX, width = 0;
    for (size_t i = 0; i < text.size(); i++) {
        int c = (unsigned char)text[i];
        if (c < 32 || c > 126) c = '?';
        width += FONT_ADVANCE[c - 32] * scale;
    }
    return width;
}

// draws text
void drawText(const std::string& text, float x, float y, float size, const glm::vec4& color, TextAlign align = ALIGN_LEFT) {
    float scale = size / FONT_PX;
    if (align == ALIGN_CENTER) x -= textWidth(text, size) / 2;
    if (align == ALIGN_RIGHT)  x -= textWidth(text, size);
    float atlasW = (float)(FONT_CELL_W * FONT_COLS), atlasH = (float)(FONT_CELL_H * FONT_ROWS);
    float cellW = FONT_CELL_W * scale, cellH = FONT_CELL_H * scale;
    for (size_t i = 0; i < text.size(); i++) {
        int c = (unsigned char)text[i];
        if (c < 32 || c > 126) c = '?';
        int index = c - 32;
        float advance = FONT_ADVANCE[index] * scale;
        if (c != ' ') {
            int col = index % FONT_COLS, row = index / FONT_COLS;
            // this letter in the font texture
            glm::vec4 cell(col * FONT_CELL_W / atlasW, (row + 1) * FONT_CELL_H / atlasH,
                           FONT_CELL_W / atlasW, -FONT_CELL_H / atlasH);
            float centerX = x + advance / 2;
            float centerY = y - (FONT_CELL_H - FONT_BASELINE) * scale + cellH / 2;
            drawShape(SHAPE_QUAD, placeShape(glm::mat4(1.0f), centerX, centerY, cellW, cellH), color, fontTexture, cell);
        }
        x += advance;
    }
}

// text with a shadow
void drawTextShadow(const std::string& text, float x, float y, float size, const glm::vec4& color, TextAlign align = ALIGN_LEFT) {
    drawText(text, x + size * 0.06f, y - size * 0.06f, size, glm::vec4(0, 0, 0, 0.55f * color.a), align);
    drawText(text, x, y, size, color, align);
}
