// menus.h - buttons and menu panels (Main Menu, Pause, Win/Lose).
// Jana: restyle these draw functions for our theme later; the logic stays in main.cpp.
#pragma once
#include "renderer.h"
#include <glm/glm.hpp>
#include <string>

struct Button {
    float x, y, w, h;      // bottom-left corner + size
    std::string label;
};

// is the mouse inside the button's rectangle?
bool isMouseOver(const Button& b, glm::vec2 mouse) {
    return mouse.x >= b.x && mouse.x <= b.x + b.w &&
           mouse.y >= b.y && mouse.y <= b.y + b.h;
}

// was the button clicked this frame?
bool isClicked(const Button& b, glm::vec2 mouse, bool leftClicked) {
    return leftClicked && isMouseOver(b, mouse);
}

void drawButton(const Button& b, bool hovered) {
    glm::vec4 color  = hovered ? rgb(0xE8B23A) : rgb(0xC48A2C);   // lighter when hovered
    glm::vec4 border = rgb(0x5A3A14);
    drawRoundRect(b.x - 3, b.y - 3, b.w + 6, b.h + 6, 14, border);
    drawRoundRect(b.x, b.y, b.w, b.h, 12, color);
    drawText(b.label, b.x + b.w / 2, b.y + b.h / 2 - 9, 26, rgb(0x2A1A08), ALIGN_CENTER);
}

// draws all the buttons of a menu, highlighting the one under the mouse
void drawButtons(const Button* buttons, int count, glm::vec2 mouse) {
    for (int i = 0; i < count; i++)
        drawButton(buttons[i], isMouseOver(buttons[i], mouse));
}

// dark see-through layer over the (frozen) game + a panel with a title
void drawMenuPanel(const std::string& title, glm::vec4 titleColor) {
    drawRect(0, 0, 1280, 720, glm::vec4(0.0f, 0.0f, 0.0f, 0.6f));      // darken the game behind
    drawRoundRect(440, 170, 400, 400, 20, rgb(0x3A2410));               // panel (solid: see-through pieces would overlap at the corners)
    drawTextShadow(title, 640, 500, 52, titleColor, ALIGN_CENTER);
}
