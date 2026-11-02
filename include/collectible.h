// collectible.h - the Emerald an enemy drops when it is defeated.
// Same idea as the PowerUp in learnopengl's 2D game (In Practice -> 2D Game -> Powerups):
// a GameObject that appears where something was destroyed, and when it collides
// with a player it gives its effect (here: coins) and is Destroyed.
#pragma once
#include "renderer.h"
#include "textures.h"
#include "game_object.h"
#include <glm/glm.hpp>
#include <cmath>

const glm::vec2 COLLECTIBLE_SIZE(24.0f, 24.0f);
// coins given by the Emerald of each enemy type: Easy, Medium, Hard
const int COLLECTIBLE_VALUE[3] = { 5, 5, 10 };

class Collectible : public GameObject
{
public:
    int Lane;    // only players in this lane can collect it
    int Value;   // how many coins it gives

    Collectible(int lane, glm::vec2 pos, int value)
        : GameObject(pos, COLLECTIBLE_SIZE), Lane(lane), Value(value) { }

    // the Emerald floats up and down slowly so it is easy to see on the dirt
    void Draw(float t)
    {
        float bob = 4.0f + 4.0f * sinf(t * 3.0f + Position.x);   // + Position.x: not all in step
        drawEllipse(Position.x + Size.x / 2, Position.y, 9, 3, rgb(0x000000, 0.25f));   // shadow
        drawSprite(emeraldTex, Position.x, Position.y + bob, Size.x, Size.y);
    }
};
