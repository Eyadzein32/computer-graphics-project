// projectile.h - arrows and enemy shots. A Projectile is a GameObject that
// moves with its Velocity, like the ball in learnopengl's 2D game (BallObject).
// When it hits something we set Destroyed = true (like the bricks in the book).
#pragma once
#include "renderer.h"
#include "game_object.h"
#include <glm/glm.hpp>
#include <vector>

enum ProjectileKind {
    ARROW,       // shot by the Ranged player, flies right
    HIGH_SHOT,   // shot by the Easy enemy at head height (dodge it by ducking)
    LOW_SHOT     // shot by the Medium enemy along the ground (dodge it by jumping)
};

const float ARROW_SPEED = 300.0f;
const float HIGH_SHOT_SPEED = 200.0f;
const float LOW_SHOT_SPEED = 180.0f;

class Projectile : public GameObject
{
public:
    ProjectileKind Kind;
    int  Damage;
    bool FromPlayer;   // player arrows only hit enemies, enemy shots only hit players

    Projectile(ProjectileKind kind, glm::vec2 pos, glm::vec2 size, glm::vec2 velocity, int damage, bool fromPlayer)
        : GameObject(pos, size, velocity), Kind(kind), Damage(damage), FromPlayer(fromPlayer) { }

    void Draw()
    {
        float x = Position.x, y = Position.y, w = Size.x, h = Size.y;
        if (Kind == ARROW) {
            drawRect(x, y + h / 2 - 1.5f, w - 6, 3, rgb(0x7A4A1E));                        // shaft
            std::vector<glm::vec2> tip = { {x + w, y + h / 2}, {x + w - 8, y + h / 2 + 5}, {x + w - 8, y + h / 2 - 5} };
            drawPolygon(tip, rgb(0xC0C0C8));                                              // metal tip
            drawRect(x, y + h / 2 - 4, 5, 8, rgb(0xE0E0E0));                              // feathers
        }
        else if (Kind == HIGH_SHOT) {
            drawRect(x + 6, y + h / 2 - 1.5f, w - 6, 3, rgb(0x2A1A1A));                    // dark shaft
            std::vector<glm::vec2> tip = { {x, y + h / 2}, {x + 8, y + h / 2 + 5}, {x + 8, y + h / 2 - 5} };
            drawPolygon(tip, rgb(0xD03A2A));                                              // red tip (points left)
        }
        else { // LOW_SHOT
            drawCircle(x + w / 2, y + h / 2, w / 2, rgb(0x7A7A7A));                       // stone
            drawCircle(x + w / 2 - 2, y + h / 2 + 2, w / 5, rgb(0xA8A8A8));               // light spot
        }
    }
};
