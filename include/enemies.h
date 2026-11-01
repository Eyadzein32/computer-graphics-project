// enemies.h - the Enemy class and how enemies are drawn.
// Roqaia: replace the inside of drawEnemyModel() with the real themed models.
// Draw everything relative to the feet at (0, 0) using the "model" matrix.
// Enemies face LEFT (they walk towards the home base), so weapons go on the -x side.
#pragma once
#include "renderer.h"
#include "players.h"   // for drawHealthBar
#include "game_object.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

enum EnemyType { EASY, MEDIUM, HARD };

// from the project description: Easy 5 lives, Medium 5 lives, Hard 7 lives
const int ENEMY_MAX_HP[3] = { 5, 5, 7 };
// Easy and Medium move at normal speed, Hard RUNS towards the player
const float ENEMY_SPEED[3] = { 30.0f, 30.0f, 60.0f };
const glm::vec2 ENEMY_SIZE(40.0f, 72.0f);   // size of the collision box
// seconds between two attacks, and damage per attack (Hard deals 2, the others 1)
const float ENEMY_ATTACK_COOLDOWN[3] = { 2.5f, 2.5f, 1.2f };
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
        : GameObject(pos, ENEMY_SIZE, glm::vec2(-ENEMY_SPEED[type], 0.0f)),
          Type(type), Lane(lane), Health(ENEMY_MAX_HP[type]), MaxHealth(ENEMY_MAX_HP[type]),
          AttackTimer(0.5f), Blocked(false) { }   // starts attacking right after appearing

    // draws the enemy standing on the bottom of its box
    void Draw()
    {
        float centerX = Position.x + Size.x / 2.0f;
        float groundY = Position.y;
        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(centerX, groundY, 0.0f));
        model = glm::scale(model, glm::vec3(1.8f, 1.8f, 1.0f));
        drawEllipse(centerX, groundY, 22, 5, rgb(0x000000, 0.25f));   // shadow on the ground

        // damage shading: the less health, the redder (tint uniform in the fragment shader)
        setTint(glm::vec4(1.0f, 0.0f, 0.0f, 1.0f), 0.7f * (1.0f - (float)Health / MaxHealth));
        drawEnemyModel(model, Type, 1.0f - AttackTimer / ENEMY_ATTACK_COOLDOWN[Type]);
        setTint(glm::vec4(1.0f, 0.0f, 0.0f, 1.0f), 0.0f);   // back to normal
        float barY = (Type == HARD) ? groundY + 92 : groundY + 80;
        drawHealthBar(centerX, barY, Health, MaxHealth, rgb(0xFF4A3D));
    }
};

// placeholder models (red, so they never look like the blue players), feet at (0, 0)
void drawEnemyModel(const glm::mat4& model, EnemyType type, float attackPhase) {
    glm::vec4 skin = rgb(0x7FA36B), dark = rgb(0x3A1A1A);

    if (type == EASY) {
        // Easy - Upper Ranged: thin, hood, bow pointing UP (its attacks come from above)
        drawRect(model, -6, 0, 12, 22, rgb(0xA8322D));          // body
        drawCircle(model, 0, 28, 7, skin);                      // head
        drawTriangle(model, 0, 34, 16, 10, rgb(0x7A1F1B));      // hood
        glm::mat4 bow = glm::translate(model, glm::vec3(-10.0f, 16.0f, 0.0f));
        bow = glm::rotate(bow, glm::radians(-40.0f), glm::vec3(0.0f, 0.0f, 1.0f));   // tilted upwards
        drawLine(bow, 0, -12, -4, 0, 3, dark);                  // bow (3 parts)
        drawLine(bow, -4, 0, 0, 12, 3, dark);
        drawLine(bow, 0, -12, 0, 12, 1, rgb(0xDDDDDD));         // string
    }
    else if (type == MEDIUM) {
        // Medium - Lower Ranged: low and wide (crouching), sling LOW near the ground
        drawRect(model, -9, 0, 18, 16, rgb(0xC0562A));          // crouched body
        drawCircle(model, 0, 21, 7, skin);                      // head
        drawRect(model, -9, 25, 18, 3, dark);                   // headband
        drawLine(model, -8, 8, -20, 4, 2, dark);                // sling string
        drawCircle(model, -21, 4, 3.5f, rgb(0x8C8C8C));         // stone (low attack)
    }
    else { // HARD
        // Hard - Melee: big and heavy, horned helmet, axe (runs and hits for 2)
        drawRect(model, -10, 0, 20, 28, rgb(0x6E1414));         // big body
        drawCircle(model, 0, 35, 8, skin);                      // head
        drawRect(model, -8, 38, 16, 5, rgb(0x555555));          // helmet
        drawTriangle(model, -10, 45, 5, 9, rgb(0xDDDDCC));      // horns
        drawTriangle(model, 10, 45, 5, 9, rgb(0xDDDDCC));
        // axe swings down (to the left) when it hits, then is lifted again
        float angle = 100.0f - 120.0f * attackPhase;   // +100 deg (down, hitting) ... -20 deg (raised)
        glm::mat4 axe = glm::translate(model, glm::vec3(-12.0f, 14.0f, 0.0f));
        axe = glm::rotate(axe, glm::radians(angle), glm::vec3(0.0f, 0.0f, 1.0f));
        drawRect(axe, -1.5f, -6, 3, 30, rgb(0x6B4A1F));         // handle
        drawRect(axe, -10, 16, 9, 10, rgb(0xB0B0B8));           // blade
    }
}
