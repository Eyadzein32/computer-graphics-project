// menus.h - buttons and menu panels (Main Menu, Pause, Win/Lose).
// Every menu is drawn on a big Oak Sign with Minecraft-style stone buttons.
#pragma once
#include "renderer.h"
#include "textures.h"
#include "sound.h"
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
    bool clicked = leftClicked && isMouseOver(b, mouse);
    if (clicked) playSound("button_click.ogg");   // every menu button clicks
    return clicked;
}

// Minecraft-style button: grey stone face, light top edge, dark bottom edge,
// white outline + blue-ish face when the mouse is over it
void drawButton(const Button& b, bool hovered) {
    drawRect(b.x - 2, b.y - 2, b.w + 4, b.h + 4, hovered ? rgb(0xFFFFFF) : rgb(0x000000));   // outline
    drawRect(b.x, b.y, b.w, b.h, hovered ? rgb(0x7B86C2) : rgb(0x6F6F6F));                 // face
    drawRect(b.x, b.y + b.h - 3, b.w, 3, hovered ? rgb(0xA9B1DE) : rgb(0xA0A0A0));          // light top edge
    drawRect(b.x, b.y, b.w, 4, hovered ? rgb(0x4A5390) : rgb(0x4A4A4A));                    // dark bottom edge
    glm::vec4 textColor = hovered ? rgb(0xFFFFA0) : rgb(0xFFFFFF);
    drawTextShadow(b.label, b.x + b.w / 2, b.y + b.h / 2 - 9, 26, textColor, ALIGN_CENTER);
}

// draws all the buttons of a menu, highlighting the one under the mouse
void drawButtons(const Button* buttons, int count, glm::vec2 mouse) {
    for (int i = 0; i < count; i++)
        drawButton(buttons[i], isMouseOver(buttons[i], mouse));
}

// the Oak Sign picture is 16x16 pixels: the board is pixels 2..14 (x) and rows 2..10
// from the top, the post is under it. Each picture pixel is drawn SIGN_PIXEL screen pixels,
// so the board is 494 x 342 and is centred on the screen (x 393..887, y 190..532).
const float SIGN_PIXEL = 38.0f;
const float SIGN_X = 640.0f - 8.5f * SIGN_PIXEL;   // left side of the picture
const float SIGN_Y = 0.0f;                         // bottom of the post

// dark see-through layer over the (frozen) game + the oak sign with a title on it
void drawMenuPanel(const std::string& title, glm::vec4 titleColor) {
    drawRect(0, 0, 1280, 720, glm::vec4(0.0f, 0.0f, 0.0f, 0.5f));      // darken the game behind
    drawSprite(oakSignTex, SIGN_X, SIGN_Y, 16 * SIGN_PIXEL, 16 * SIGN_PIXEL);
    drawTextShadow(title, 640, 462, 48, titleColor, ALIGN_CENTER);
}
