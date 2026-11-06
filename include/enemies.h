// enemies.h - the enemy class and drawing
#ifndef ENEMIES_H
#define ENEMIES_H
#include "renderer.h"
#include "textures.h"
#include "players.h"   // drawHearts
#include "game_object.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

enum EnemyType { EASY, MEDIUM, HARD };

// easy 5, medium 5, hard 7
const int ENEMY_MAX_HP[3] = { 5, 5, 7 };
// hard one runs
const float ENEMY_SPEED[3] = { 30.0f, 30.0f, 50.0f };
// collision boxes
const glm::vec2 ENEMY_SIZE[3] = { glm::vec2(40.0f, 80.0f), glm::vec2(70.0f, 56.0f), glm::vec2(84.0f, 90.0f) };
// sprite sizes for skeleton, spider, ravager
const float ENEMY_SPRITE_W[3] = { 52.0f, 86.0f, 100.0f };
const float ENEMY_SPRITE_H[3] = { 92.0f, 67.0f, 112.0f };
// seconds between attacks and damage
const float ENEMY_ATTACK_COOLDOWN[3] = { 3.5f, 3.5f, 2.0f };
const int ENEMY_DAMAGE[3] = { 1, 1, 2 };

// attackPhase 0 = just hit, 1 = ready again
void drawEnemyModel(const glm::mat4& model, EnemyType type, float attackPhase);

// enemies walk left
class Enemy : public GameObject
{
public:
    EnemyType Type;
    int       Lane;        // 0 = top lane
    int       Health, MaxHealth;
    float     AttackTimer;   // attacks when it hits 0
    bool      Blocked;       // stops when touching a player

    Enemy(EnemyType type, int lane, glm::vec2 pos)
        : GameObject(pos, ENEMY_SIZE[type], glm::vec2(-ENEMY_SPEED[type], 0.0f)),
          Type(type), Lane(lane), Health(ENEMY_MAX_HP[type]), MaxHealth(ENEMY_MAX_HP[type]),
          AttackTimer(0.5f), Blocked(false) { }

    // enemy stands on the bottom of the box
    void Draw()
    {
        float centerX = Position.x + Size.x / 2.0f;
        float groundY = Position.y;
        // little bounce while walking
        float step = Blocked ? 0.0f : fabsf(sinf(Position.x * 0.12f)) * 3.0f;
        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(centerX, groundY + step, 0.0f));
        drawEllipse(centerX, groundY, Size.x * 0.55f, 5, glm::vec4(0.0f, 0.0f, 0.0f, 0.25f));   // shadow

        // redder when low on health
        setTint(glm::vec4(1.0f, 0.0f, 0.0f, 1.0f), 0.7f * (1.0f - (float)Health / MaxHealth));
        drawEnemyModel(model, Type, 1.0f - AttackTimer / ENEMY_ATTACK_COOLDOWN[Type]);
        setTint(glm::vec4(1.0f, 0.0f, 0.0f, 1.0f), 0.0f);   // reset tint
        drawHearts(centerX, groundY + ENEMY_SPRITE_H[Type] + 3, Health, MaxHealth);
    }
};

// enemy sprite, feet at 0,0
void drawEnemyModel(const glm::mat4& model, EnemyType type, float attackPhase) {
    float w = ENEMY_SPRITE_W[type], h = ENEMY_SPRITE_H[type];
    glm::mat4 body = model;

    if (type == EASY) {
        // skeleton moves back a bit after shooting
        if (attackPhase < 0.2f)
            body = glm::translate(body, glm::vec3(4.0f * (1.0f - attackPhase / 0.2f), 0.0f, 0.0f));
        drawSprite(body, skeletonTex, -w / 2, 0, w, h);
    }
    else if (type == MEDIUM) {
        // spider hops when it shoots
        if (attackPhase < 0.2f)
            body = glm::translate(body, glm::vec3(0.0f, 8.0f * sinf(3.14159265f * attackPhase / 0.2f), 0.0f));
        drawSprite(body, spiderTex, -w / 2, 0, w, h);
    }
    else { // HARD
        // ravager lunges left and tilts when it hits
        if (attackPhase < 0.3f) {
            float lunge = 1.0f - attackPhase / 0.3f;
            body = glm::translate(body, glm::vec3(-14.0f * lunge, 0.0f, 0.0f));
            body = glm::rotate(body, glm::radians(8.0f * lunge), glm::vec3(0.0f, 0.0f, 1.0f));
        }
        drawSprite(body, ravagerTex, -w / 2, 0, w, h);
    }
}

#endif
