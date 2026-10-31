// cards.h - the 3 player cards in the top bar + the coin icon.
// The card icon is the same player model from players.h, just drawn smaller.
#pragma once
#include "renderer.h"
#include "players.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <string>

// costs from the project description: Ranged = 2x Melee, Defense = 3x Melee
const int MELEE_COST = 10;
const int PLAYER_COST[3] = { MELEE_COST, 2 * MELEE_COST, 3 * MELEE_COST };
const int START_COINS = 3 * MELEE_COST;   // enough to buy 3 Melee players

struct Card {
    float x, y, w, h;      // bottom-left corner + size
    PlayerType type;
    std::string name;
};

bool isMouseOverCard(const Card& c, glm::vec2 mouse) {
    return mouse.x >= c.x && mouse.x <= c.x + c.w &&
           mouse.y >= c.y && mouse.y <= c.y + c.h;
}

// gold coin: outer circle, darker ring, inner circle, small shine
void drawCoinIcon(float cx, float cy, float r) {
    drawCircle(cx, cy, r, rgb(0xA87A1E));
    drawCircle(cx, cy, r * 0.85f, rgb(0xF2C14E));
    drawCircle(cx, cy, r * 0.55f, rgb(0xE0A82E));
    drawCircle(cx - r * 0.35f, cy + r * 0.35f, r * 0.18f, rgb(0xFFF1B8));
}

// small padlock drawn on locked cards
void drawLockIcon(float cx, float cy) {
    drawRect(cx - 9, cy + 4, 3, 9, rgb(0x2A2A2A));        // shackle left
    drawRect(cx + 6, cy + 4, 3, 9, rgb(0x2A2A2A));        // shackle right
    drawRect(cx - 9, cy + 12, 18, 3, rgb(0x2A2A2A));      // shackle top
    drawRoundRect(cx - 12, cy - 10, 24, 16, 3, rgb(0x2A2A2A));   // body
    drawCircle(cx, cy - 2, 3, rgb(0xBBBBBB));             // keyhole
}

// draws one card. locked cards are grey (shader uniform) and never highlighted
void drawCard(const Card& c, bool unlocked, bool hovered, bool selected) {
    if (!unlocked) setGrayscale(true);

    // border: gold when selected, dark otherwise
    glm::vec4 border = selected ? rgb(0xFFD54A) : rgb(0x5A3A14);
    float b = selected ? 4.0f : 2.0f;
    drawRoundRect(c.x - b, c.y - b, c.w + 2 * b, c.h + 2 * b, 10, border);

    // background: lighter when the mouse is over an unlocked card
    glm::vec4 bg = (unlocked && hovered) ? rgb(0xF3DCA8) : rgb(0xE2C48A);
    drawRoundRect(c.x, c.y, c.w, c.h, 8, bg);

    // the player model, moved onto the card with a model matrix
    glm::mat4 icon = glm::translate(glm::mat4(1.0f), glm::vec3(c.x + c.w / 2 - 6, c.y + 26, 0.0f));
    drawPlayerModel(icon, c.type);

    // cost at the bottom of the card
    drawCoinIcon(c.x + 18, c.y + 12, 7);
    drawText(std::to_string(PLAYER_COST[c.type]), c.x + 30, c.y + 6, 18, rgb(0x3A2410));

    setGrayscale(false);

    if (!unlocked) drawLockIcon(c.x + c.w - 16, c.y + c.h - 20);
}
