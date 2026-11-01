// players.h - the Player class and how players are drawn.
// Sarah: replace the inside of drawPlayerModel() with the real themed models.
// Draw everything relative to the feet at (0, 0) using the "model" matrix,
// then the same model works for the card icon AND the big player in the lane.
#pragma once
#include "renderer.h"
#include "game_object.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

enum PlayerType { MELEE, RANGED, DEFENSE };

// health from the project description: Melee 5 lives, Ranged 5 lives, Defense 7 hits
const int PLAYER_MAX_HP[3] = { 5, 5, 7 };
const float PLAYER_SPEED = 40.0f;                 // pixels per second (Defense does not move)
const glm::vec2 PLAYER_SIZE(36.0f, 72.0f);        // size of the collision box
// seconds between two attacks: Melee hits, Ranged shoots, Defense never attacks
const float PLAYER_ATTACK_COOLDOWN[3] = { 1.0f, 1.5f, 0.0f };
const int PLAYER_DAMAGE = 1;   // every player attack does 1 damage (project description)

// attackPhase: 0 = just attacked ... 1 = ready to attack again (used to animate the weapon)
void drawPlayerModel(const glm::mat4& model, PlayerType type, float attackPhase = 0.6f);
void drawHealthBar(float centerX, float y, int hp, int maxHp, glm::vec4 fullColor);

// a player is a GameObject (Position, Size, Velocity) + its type, lane and health
class Player : public GameObject
{
public:
    PlayerType Type;
    int        Lane;        // 0 = top lane. a player never changes lane
    int        Health, MaxHealth;
    float      AttackTimer;   // counts DOWN (like the book's PowerUp Duration); at 0 the player attacks
    bool       Blocked;       // touching an enemy this frame -> does not move

    Player(PlayerType type, int lane, glm::vec2 pos)
        : GameObject(pos, PLAYER_SIZE, glm::vec2(type == DEFENSE ? 0.0f : PLAYER_SPEED, 0.0f)),
          Type(type), Lane(lane), Health(PLAYER_MAX_HP[type]), MaxHealth(PLAYER_MAX_HP[type]),
          AttackTimer(0.2f), Blocked(false) { }   // first attack right after being placed

    // draws the player standing on the bottom of its box
    void Draw()
    {
        float centerX = Position.x + Size.x / 2.0f;
        float groundY = Position.y;
        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(centerX, groundY, 0.0f));
        model = glm::scale(model, glm::vec3(1.8f, 1.8f, 1.0f));   // the placeholder is drawn small, scale it up
        drawEllipse(centerX, groundY, 22, 5, rgb(0x000000, 0.25f));   // shadow on the ground

        // damage shading: the less health, the redder (tint uniform in the fragment shader)
        setTint(glm::vec4(1.0f, 0.0f, 0.0f, 1.0f), 0.7f * (1.0f - (float)Health / MaxHealth));
        float attackPhase = (Type == DEFENSE) ? 0.6f : 1.0f - AttackTimer / PLAYER_ATTACK_COOLDOWN[Type];
        drawPlayerModel(model, Type, attackPhase);
        setTint(glm::vec4(1.0f, 0.0f, 0.0f, 1.0f), 0.0f);   // back to normal for everything else

        drawHealthBar(centerX, groundY + 80, Health, MaxHealth, rgb(0x4CD964));
    }
};

// placeholder model built from simple shapes, feet at (0, 0), about 40 px tall.
// every part is drawn inside "model", so moving/scaling "model" moves the whole figure.
void drawPlayerModel(const glm::mat4& model, PlayerType type, float attackPhase) {
    glm::vec4 skin = rgb(0xC68642), cloth = rgb(0x3D6FB6);
    drawRect(model, -7, 0, 14, 22, cloth);          // body
    drawCircle(model, 0, 28, 7, skin);              // head

    if (type == MELEE) {
        // sword in the right hand. It swings DOWN when the player hits (attackPhase = 0)
        // and is lifted back up while the next attack charges (attackPhase -> 1)
        float angle = -100.0f + 125.0f * attackPhase;   // -100 deg (down) ... +25 deg (raised)
        glm::mat4 sword = glm::translate(model, glm::vec3(10.0f, 12.0f, 0.0f));
        sword = glm::rotate(sword, glm::radians(angle), glm::vec3(0.0f, 0.0f, 1.0f));
        drawRect(sword, -2, 0, 4, 24, rgb(0xD9D9E0));    // blade
        drawRect(sword, -6, -1, 12, 3, rgb(0x6B4A1F));   // cross guard
        drawRect(sword, -1.5f, -7, 3, 6, rgb(0x6B4A1F)); // handle
    }
    else if (type == RANGED) {
        // bow: a curved stick made of 3 short lines + the string + an arrow
        drawLine(model, 12, 0, 17, 8, 3, rgb(0x7A4A1E));
        drawLine(model, 17, 8, 17, 20, 3, rgb(0x7A4A1E));
        drawLine(model, 17, 20, 12, 28, 3, rgb(0x7A4A1E));
        drawLine(model, 12, 0, 12, 28, 1, rgb(0xEEEEEE));      // string
        if (attackPhase > 0.25f)                               // arrow appears again a moment after shooting
            drawLine(model, 4, 14, 22, 14, 2, rgb(0x5A3A14));  // arrow
    }
    else { // DEFENSE
        // big shield in front of the body
        drawRect(model, 2, -2, 18, 30, rgb(0x8A5A2B));
        drawRect(model, 5, 1, 12, 24, rgb(0xB07A3C));
        drawCircle(model, 11, 13, 3.5f, rgb(0xD9B44A));        // metal boss
    }
}

// health pips above a character: one small box per life (filled = still alive)
void drawHealthBar(float centerX, float y, int hp, int maxHp, glm::vec4 fullColor) {
    float pip = 7, gap = 2;
    float total = maxHp * pip + (maxHp - 1) * gap;
    float startX = centerX - total / 2;
    drawRect(startX - 2, y - 2, total + 4, pip + 4, rgb(0x000000, 0.5f));   // dark background
    for (int i = 0; i < maxHp; i++) {
        glm::vec4 c = (i < hp) ? fullColor : rgb(0x555555);
        drawRect(startX + i * (pip + gap), y, pip, pip, c);
    }
}
