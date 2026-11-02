// projectile.h - potions and enemy shots
#ifndef PROJECTILE_H
#define PROJECTILE_H
#include "renderer.h"
#include "textures.h"
#include "game_object.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

enum ProjectileKind {
    POTION,       // cleric throws it right
    ARROW,        // skeleton, high so duck
    WIND_CHARGE   // spider, low so jump
};

const float POTION_SPEED = 300.0f;
const float ARROW_SPEED = 200.0f;
const float WIND_CHARGE_SPEED = 180.0f;

class Projectile : public GameObject
{
public:
    ProjectileKind Kind;
    int  Damage;
    bool FromPlayer;   // who shot it
    float Spin;        // degrees

    Projectile(ProjectileKind kind, glm::vec2 pos, glm::vec2 size, glm::vec2 velocity, int damage, bool fromPlayer)
        : GameObject(pos, size, velocity), Kind(kind), Damage(damage), FromPlayer(fromPlayer), Spin(0.0f) { }

    // drawn around the box centre
    void Draw()
    {
        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(Position.x + Size.x / 2, Position.y + Size.y / 2, 0.0f));
        if (Kind == POTION) {
            model = glm::rotate(model, glm::radians(Spin), glm::vec3(0.0f, 0.0f, 1.0f));
            drawSprite(model, potionTex, -11, -11, 22, 22);
        }
        else if (Kind == ARROW) {
            // turn it so the tip points left
            model = glm::rotate(model, glm::radians(-45.0f), glm::vec3(0.0f, 0.0f, 1.0f));
            drawSprite(model, arrowTex, -17, -17, 34, 34);
        }
        else { // WIND_CHARGE
            model = glm::rotate(model, glm::radians(Spin), glm::vec3(0.0f, 0.0f, 1.0f));
            drawSprite(model, windChargeTex, -12, -12, 24, 24);
        }
    }
};

// splash when a potion breaks
struct Particle {
    glm::vec2 Position, Velocity;
    glm::vec4 Color;
    float     Life;

    Particle() : Position(0.0f), Velocity(0.0f), Color(1.0f), Life(0.0f) { }
};
const float SPLASH_LIFE = 0.4f;   // seconds

#endif
