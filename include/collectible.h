// collectible.h - emerald dropped by dead enemies
#ifndef COLLECTIBLE_H
#define COLLECTIBLE_H
#include "renderer.h"
#include "textures.h"
#include "game_object.h"
#include <glm/glm.hpp>
#include <cmath>

const glm::vec2 COLLECTIBLE_SIZE(24.0f, 24.0f);
// coins for easy, medium, hard
const int COLLECTIBLE_VALUE[3] = { 10, 10, 20 };

class Collectible : public GameObject
{
public:
    int Lane;    // only this lane can pick it up
    int Value;   // coins

    Collectible(int lane, glm::vec2 pos, int value)
        : GameObject(pos, COLLECTIBLE_SIZE), Lane(lane), Value(value) { }

    // emerald floats up and down
    void Draw(float t)
    {
        float bob = 4.0f + 4.0f * sinf(t * 3.0f + Position.x);
        drawEllipse(Position.x + Size.x / 2, Position.y, 9, 3, glm::vec4(0.0f, 0.0f, 0.0f, 0.25f));   // shadow
        drawSprite(emeraldTex, Position.x, Position.y + bob, Size.x, Size.y);
    }
};

#endif
