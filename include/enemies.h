// enemies.h - the Enemy class and how enemies are drawn.
//   Easy   = Skeleton, Upper Ranged: shoots arrows at head height
//   Medium = Spider,   Lower Ranged: shoots Wind Charges along the ground
//   Hard   = Ravager,  Melee: runs and hits for 2
// Everything is drawn relative to the feet at (0, 0) using the "model" matrix.
// Enemies face LEFT (they walk towards the home base) - the pictures already look left.
#pragma once
#include "renderer.h"
#include "textures.h"
#include "players.h"   // for drawHearts
#include "game_object.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

enum EnemyType { EASY, MEDIUM, HARD };

// from the project description: Easy 5 lives, Medium 5 lives, Hard 7 lives
const int ENEMY_MAX_HP[3] = { 5, 5, 7 };
// Easy and Medium move at normal speed, Hard RUNS towards the player
const float ENEMY_SPEED[3] = { 30.0f, 30.0f, 60.0f };
// size of the collision box (the spider is low and wide, the Ravager is big)
const glm::vec2 ENEMY_SIZE[3] = { glm::vec2(40.0f, 80.0f), glm::vec2(70.0f, 56.0f), glm::vec2(84.0f, 90.0f) };
// how big the pictures are drawn (pixels): Skeleton, Spider, Ravager
const float ENEMY_SPRITE_W[3] = { 52.0f, 86.0f, 100.0f };
const float ENEMY_SPRITE_H[3] = { 92.0f, 67.0f, 112.0f };
// seconds between two attacks, and damage per attack (Hard deals 2, the others 1)
const float ENEMY_ATTACK_COOLDOWN[3] = { 3.5f, 3.5f, 1.2f };
const int ENEMY_DAMAGE[3] = { 1, 1, 2 };

// attackPhase: 0 = just attacked ... 1 = ready to attack again (used to animate the weapon)
void drawEnemyModel(const glm::mat4& model, EnemyType type, float attackPhase);

// an enemy is a GameObject (Position, Size, Velocity) + its type, lane and health.
// Velocity is negative on x because enemies walk to the LEFT.
class Enemy : public GameObject
{
public:
    EnemyType Type;
    int       Lane;        // 0 = top lane. an enemy never changes lane
    int       Health, MaxHealth;
    float     AttackTimer;   // counts DOWN (like the book's PowerUp Duration); at 0 the enemy attacks
    bool      Blocked;       // touching a player this frame -> does not move

    Enemy(EnemyType type, int lane, glm::vec2 pos)
        : GameObject(pos, ENEMY_SIZE[type], glm::vec2(-ENEMY_SPEED[type], 0.0f)),
          Type(type), Lane(lane), Health(ENEMY_MAX_HP[type]), MaxHealth(ENEMY_MAX_HP[type]),
          AttackTimer(0.5f), Blocked(false) { }   // starts attacking right after appearing

    // draws the enemy standing on the bottom of its box
    void Draw()
    {
        float centerX = Position.x + Size.x / 2.0f;
        float groundY = Position.y;
        // small up-and-down step while walking (uses how far it walked, so it stops when blocked)
        float step = Blocked ? 0.0f : fabsf(sinf(Position.x * 0.12f)) * 3.0f;
        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(centerX, groundY + step, 0.0f));
        drawEllipse(centerX, groundY, Size.x * 0.55f, 5, rgb(0x000000, 0.25f));   // shadow on the ground

        // damage shading: the less health, the redder (tint uniform in the fragment shader)
        setTint(glm::vec4(1.0f, 0.0f, 0.0f, 1.0f), 0.7f * (1.0f - (float)Health / MaxHealth));
        drawEnemyModel(model, Type, 1.0f - AttackTimer / ENEMY_ATTACK_COOLDOWN[Type]);
        setTint(glm::vec4(1.0f, 0.0f, 0.0f, 1.0f), 0.0f);   // back to normal
        drawHearts(centerX, groundY + ENEMY_SPRITE_H[Type] + 3, Health, MaxHealth);
    }
};

// the enemy picture, feet at (0, 0). attackPhase 0 = just attacked ... 1 = ready again
void drawEnemyModel(const glm::mat4& model, EnemyType type, float attackPhase) {
    float w = ENEMY_SPRITE_W[type], h = ENEMY_SPRITE_H[type];
    glm::mat4 body = model;

    if (type == EASY) {
        // Skeleton: the bow kicks back a little right after shooting
        if (attackPhase < 0.2f)
            body = glm::translate(body, glm::vec3(4.0f * (1.0f - attackPhase / 0.2f), 0.0f, 0.0f));
        drawSprite(body, skeletonTex, -w / 2, 0, w, h);
    }
    else if (type == MEDIUM) {
        // Spider: small jump when it shoots the Wind Charge
        if (attackPhase < 0.2f)
            body = glm::translate(body, glm::vec3(0.0f, 8.0f * sinf(3.14159265f * attackPhase / 0.2f), 0.0f));
        drawSprite(body, spiderTex, -w / 2, 0, w, h);
    }
    else { // HARD
        // Ravager: lunges forward (to the left) and tilts its head down when it hits
        if (attackPhase < 0.3f) {
            float lunge = 1.0f - attackPhase / 0.3f;          // 1 right after the hit -> 0
            body = glm::translate(body, glm::vec3(-14.0f * lunge, 0.0f, 0.0f));
            body = glm::rotate(body, glm::radians(8.0f * lunge), glm::vec3(0.0f, 0.0f, 1.0f));
        }
        drawSprite(body, ravagerTex, -w / 2, 0, w, h);
    }
}
