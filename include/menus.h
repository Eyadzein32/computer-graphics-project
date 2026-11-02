// menus.h - buttons and menu panels
#pragma once
#include "renderer.h"
#include "textures.h"
#include "sound.h"
#include <glm/glm.hpp>
#include <string>

struct Button {
    float x, y, w, h;      // bottom left and size
    std::string label;
};

// mouse inside the button
bool isMouseOver(const Button& b, glm::vec2 mouse) {
    return mouse.x >= b.x && mouse.x <= b.x + b.w &&
           mouse.y >= b.y && mouse.y <= b.y + b.h;
}

// clicked this frame
bool isClicked(const Button& b, glm::vec2 mouse, bool leftClicked) {
    bool clicked = leftClicked && isMouseOver(b, mouse);
    if (clicked) playSound("button_click.ogg");
    return clicked;
}

// stone button, blue when hovered
void drawButton(const Button& b, bool hovered) {
    drawRect(b.x - 2, b.y - 2, b.w + 4, b.h + 4, hovered ? rgb(0xFFFFFF) : rgb(0x000000));   // outline
    drawRect(b.x, b.y, b.w, b.h, hovered ? rgb(0x7B86C2) : rgb(0x6F6F6F));                 // face
    drawRect(b.x, b.y + b.h - 3, b.w, 3, hovered ? rgb(0xA9B1DE) : rgb(0xA0A0A0));          // top edge
    drawRect(b.x, b.y, b.w, 4, hovered ? rgb(0x4A5390) : rgb(0x4A4A4A));                    // bottom edge
    glm::vec4 textColor = hovered ? rgb(0xFFFFA0) : rgb(0xFFFFFF);
    drawTextShadow(b.label, b.x + b.w / 2, b.y + b.h / 2 - 9, 26, textColor, ALIGN_CENTER);
}

// draw all buttons of a menu
void drawButtons(const Button* buttons, int count, glm::vec2 mouse) {
    for (int i = 0; i < count; i++)
        drawButton(buttons[i], isMouseOver(buttons[i], mouse));
}

// sign picture is 16x16, centred on screen
const float SIGN_PIXEL = 38.0f;
const float SIGN_X = 640.0f - 8.5f * SIGN_PIXEL;   // left side
const float SIGN_Y = 0.0f;                         // bottom of the post

// dark layer and the sign with the title
void drawMenuPanel(const std::string& title, glm::vec4 titleColor) {
    drawRect(0, 0, 1280, 720, glm::vec4(0.0f, 0.0f, 0.0f, 0.5f));      // darken the game
    drawSprite(oakSignTex, SIGN_X, SIGN_Y, 16 * SIGN_PIXEL, 16 * SIGN_PIXEL);
    drawTextShadow(title, 640, 462, 48, titleColor, ALIGN_CENTER);
}
