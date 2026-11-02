// cards.h - player cards in the top bar and the coin icon
#ifndef CARDS_H
#define CARDS_H
#include "renderer.h"
#include "textures.h"
#include "players.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <string>

// ranged costs 2x melee, defense 3x
const int MELEE_COST = 10;
const int PLAYER_COST[3] = { MELEE_COST, 2 * MELEE_COST, 3 * MELEE_COST };
const int START_COINS = 3 * MELEE_COST;   // 3 melee players

struct Card {
    float x, y, w, h;      // bottom left and size
    PlayerType type;
    std::string name;
};

bool isMouseOverCard(const Card& c, glm::vec2 mouse) {
    return mouse.x >= c.x && mouse.x <= c.x + c.w &&
           mouse.y >= c.y && mouse.y <= c.y + c.h;
}

// coins are emeralds
void drawCoinIcon(float cx, float cy, float size) {
    drawSprite(emeraldTex, cx - size / 2, cy - size / 2, size, size);
}

// lock on locked cards
void drawLockIcon(float cx, float cy) {
    drawRect(cx - 9, cy + 4, 3, 9, glm::vec4(0.165f, 0.165f, 0.165f, 1.0f));        // shackle left
    drawRect(cx + 6, cy + 4, 3, 9, glm::vec4(0.165f, 0.165f, 0.165f, 1.0f));        // shackle right
    drawRect(cx - 9, cy + 12, 18, 3, glm::vec4(0.165f, 0.165f, 0.165f, 1.0f));      // shackle top
    drawRoundRect(cx - 12, cy - 10, 24, 16, 3, glm::vec4(0.165f, 0.165f, 0.165f, 1.0f));   // body
    drawCircle(cx, cy - 2, 3, glm::vec4(0.733f, 0.733f, 0.733f, 1.0f));             // keyhole
}

// locked cards are grey
void drawCard(const Card& c, bool unlocked, bool hovered) {
    if (!unlocked) setGrayscale(true);

    // inventory slot look
    drawRect(c.x - 3, c.y - 3, c.w + 6, c.h + 6, glm::vec4(0.118f, 0.118f, 0.118f, 1.0f));
    drawRect(c.x, c.y, c.w, c.h, (unlocked && hovered) ? glm::vec4(0.776f, 0.776f, 0.776f, 1.0f) : glm::vec4(0.545f, 0.545f, 0.545f, 1.0f));
    drawRect(c.x, c.y + c.h - 3, c.w, 3, glm::vec4(0.216f, 0.216f, 0.216f, 1.0f));     // top edge
    drawRect(c.x + c.w - 3, c.y, 3, c.h, glm::vec4(0.847f, 0.847f, 0.847f, 1.0f));     // right edge

    // small player model on the card
    glm::mat4 icon = glm::translate(glm::mat4(1.0f), glm::vec3(c.x + c.w / 2 - 6, c.y + 20, 0.0f));
    icon = glm::scale(icon, glm::vec3(0.48f, 0.48f, 1.0f));
    drawPlayerModel(icon, c.type);

    // cost
    drawCoinIcon(c.x + 14, c.y + 11, 16);
    drawTextShadow(std::to_string(PLAYER_COST[c.type]), c.x + 24, c.y + 4, 18, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

    setGrayscale(false);

    if (!unlocked) drawLockIcon(c.x + c.w - 16, c.y + c.h - 20);
}

#endif
