// cards.h - the 3 player cards in the top bar + the coin (Emerald) icon.
// The card icon is the same player model from players.h, just drawn smaller.
#pragma once
#include "renderer.h"
#include "textures.h"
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

// our coins are Minecraft Emeralds. (cx, cy) = centre of the icon
void drawCoinIcon(float cx, float cy, float size) {
    drawSprite(emeraldTex, cx - size / 2, cy - size / 2, size, size);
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
void drawCard(const Card& c, bool unlocked, bool hovered) {
    if (!unlocked) setGrayscale(true);

    // Minecraft inventory slot: dark border, grey inside (lighter when the mouse is over it)
    drawRect(c.x - 3, c.y - 3, c.w + 6, c.h + 6, rgb(0x1E1E1E));
    drawRect(c.x, c.y, c.w, c.h, (unlocked && hovered) ? rgb(0xC6C6C6) : rgb(0x8B8B8B));
    drawRect(c.x, c.y + c.h - 3, c.w, 3, rgb(0x373737));     // dark top edge
    drawRect(c.x + c.w - 3, c.y, 3, c.h, rgb(0xD8D8D8));     // light right edge

    // the player model, moved onto the card and made smaller with a model matrix
    glm::mat4 icon = glm::translate(glm::mat4(1.0f), glm::vec3(c.x + c.w / 2 - 6, c.y + 20, 0.0f));
    icon = glm::scale(icon, glm::vec3(0.48f, 0.48f, 1.0f));
    drawPlayerModel(icon, c.type);

    // cost at the bottom of the card
    drawCoinIcon(c.x + 14, c.y + 11, 16);
    drawTextShadow(std::to_string(PLAYER_COST[c.type]), c.x + 24, c.y + 4, 18, rgb(0xFFFFFF));

    setGrayscale(false);

    if (!unlocked) drawLockIcon(c.x + c.w - 16, c.y + c.h - 20);
}
