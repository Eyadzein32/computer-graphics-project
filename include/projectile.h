// projectile.h - potions and enemy shots. A Projectile is a GameObject that
// moves with its Velocity, like the ball in learnopengl's 2D game (BallObject).
// When it hits something we set Destroyed = true (like the bricks in the book).
#pragma once
#include "renderer.h"
#include "textures.h"
#include "game_object.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

enum ProjectileKind {
    POTION,       // thrown by the Ranged player (Plains Cleric), flies right
    ARROW,        // shot by the Easy enemy (Skeleton) at head height (dodge it by ducking)
    WIND_CHARGE   // shot by the Medium enemy (Spider) along the ground (dodge it by jumping)
};

const float POTION_SPEED = 300.0f;
const float ARROW_SPEED = 200.0f;
const float WIND_CHARGE_SPEED = 180.0f;

class Projectile : public GameObject
{
public:
    ProjectileKind Kind;
    int  Damage;
    bool FromPlayer;   // player potions only hit enemies, enemy shots only hit players
    float Spin;        // rotation in degrees (potions and wind charges spin while flying)

    Projectile(ProjectileKind kind, glm::vec2 pos, glm::vec2 size, glm::vec2 velocity, int damage, bool fromPlayer)
        : GameObject(pos, size, velocity), Kind(kind), Damage(damage), FromPlayer(fromPlayer), Spin(0.0f) { }

    // the picture is drawn around the centre of the collision box
    void Draw()
    {
        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(Position.x + Size.x / 2, Position.y + Size.y / 2, 0.0f));
        if (Kind == POTION) {
            model = glm::rotate(model, glm::radians(Spin), glm::vec3(0.0f, 0.0f, 1.0f));
            drawSprite(model, potionTex, -11, -11, 22, 22);
        }
        else if (Kind == ARROW) {
            // in the picture the tip is at the bottom-left (it points down-left, 225 deg);
            // turn it -45 deg so the tip points LEFT, the way the arrow flies
            model = glm::rotate(model, glm::radians(-45.0f), glm::vec3(0.0f, 0.0f, 1.0f));
            drawSprite(model, arrowTex, -17, -17, 34, 34);
        }
        else { // WIND_CHARGE
            model = glm::rotate(model, glm::radians(Spin), glm::vec3(0.0f, 0.0f, 1.0f));
            drawSprite(model, windChargeTex, -12, -12, 24, 24);
        }
    }
};

// short splash when a potion breaks, like the book's Particle (2D Game -> Particles):
// it lives for a short time (Life counts down) and fades out.
struct Particle {
    glm::vec2 Position, Velocity;
    glm::vec4 Color;
    float     Life;

    Particle() : Position(0.0f), Velocity(0.0f), Color(1.0f), Life(0.0f) { }
};
const float SPLASH_LIFE = 0.4f;   // seconds
