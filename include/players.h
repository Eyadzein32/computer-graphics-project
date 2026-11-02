// players.h - the player class and drawing
#ifndef PLAYERS_H
#define PLAYERS_H
#include "renderer.h"
#include "textures.h"
#include "game_object.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

enum PlayerType { MELEE, RANGED, DEFENSE };

// melee 5, ranged 5, defense 7
const int PLAYER_MAX_HP[3] = { 5, 5, 7 };
const float PLAYER_SPEED = 55.0f;                 // pixels per second
const glm::vec2 PLAYER_SIZE(36.0f, 72.0f);        // collision box
// seconds between attacks
const float PLAYER_ATTACK_COOLDOWN[3] = { 1.0f, 1.5f, 0.0f };
const int PLAYER_DAMAGE = 1;
// jump dodges low shots, duck dodges high shots
const float JUMP_TIME = 0.7f;            // seconds
const float JUMP_HEIGHT = 60.0f;         // pixels
const float DUCK_TIME = 0.7f;            // seconds
const float DUCK_BOX_HEIGHT = 40.0f;     // box height when ducking
// sprite sizes for steve, cleric, golem
const float PLAYER_SPRITE_W[3] = { 54.0f, 45.0f, 50.0f };
const float PLAYER_SPRITE_H[3] = { 88.0f, 90.0f, 94.0f };
const float DUCK_SCALE = 0.65f;          // squash when ducking

// attackPhase 0 = just hit, 1 = ready again
void drawPlayerModel(const glm::mat4& model, PlayerType type, float attackPhase = 0.6f);
void drawHearts(float centerX, float y, int hp, int maxHp);

class Player : public GameObject
{
public:
    PlayerType Type;
    int        Lane;        // 0 = top lane
    int        Health, MaxHealth;
    float      AttackTimer;   // attacks when it hits 0
    bool       Blocked;       // stops when touching an enemy
    float      JumpTimer;
    float      DuckTimer;
    float      GroundY;       // lane ground y

    Player(PlayerType type, int lane, glm::vec2 pos)
        : GameObject(pos, PLAYER_SIZE, glm::vec2(type == DEFENSE ? 0.0f : PLAYER_SPEED, 0.0f)),
          Type(type), Lane(lane), Health(PLAYER_MAX_HP[type]), MaxHealth(PLAYER_MAX_HP[type]),
          AttackTimer(0.2f), Blocked(false), JumpTimer(0.0f), DuckTimer(0.0f), GroundY(pos.y) { }

    // defense cant jump or duck
    bool CanJumpOrDuck() const
    {
        return Type != DEFENSE && JumpTimer <= 0.0f && DuckTimer <= 0.0f;
    }

    // jump moves the box up, duck makes it shorter
    void UpdateJumpDuck(float dt)
    {
        if (JumpTimer > 0.0f) {
            JumpTimer -= dt;
            if (JumpTimer < 0.0f) JumpTimer = 0.0f;
            float progress = 1.0f - JumpTimer / JUMP_TIME;
            Position.y = GroundY + JUMP_HEIGHT * sinf(3.14159265f * progress);  // up and down
        }
        else
            Position.y = GroundY;

        if (DuckTimer > 0.0f) {
            DuckTimer -= dt;
            if (DuckTimer < 0.0f) DuckTimer = 0.0f;
            Size.y = DUCK_BOX_HEIGHT;
        }
        else
            Size.y = PLAYER_SIZE.y;
    }

    // player stands on the bottom of the box
    void Draw()
    {
        float centerX = Position.x + Size.x / 2.0f;
        float feetY = Position.y;
        bool ducking = DuckTimer > 0.0f;
        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(centerX, feetY, 0.0f));
        if (ducking)
            model = glm::scale(model, glm::vec3(1.0f, DUCK_SCALE, 1.0f));
        float jumpHeight = feetY - GroundY;
        drawEllipse(centerX, GroundY, 22 - jumpHeight * 0.15f, 5, glm::vec4(0.0f, 0.0f, 0.0f, 0.25f));   // shadow

        // redder when low on health
        setTint(glm::vec4(1.0f, 0.0f, 0.0f, 1.0f), 0.7f * (1.0f - (float)Health / MaxHealth));
        float attackPhase = (Type == DEFENSE) ? 0.6f : 1.0f - AttackTimer / PLAYER_ATTACK_COOLDOWN[Type];
        drawPlayerModel(model, Type, attackPhase);
        setTint(glm::vec4(1.0f, 0.0f, 0.0f, 1.0f), 0.0f);   // reset tint

        float top = PLAYER_SPRITE_H[Type] * (ducking ? DUCK_SCALE : 1.0f);
        drawHearts(centerX, feetY + top + 3, Health, MaxHealth);
    }
};

// player sprite and weapon, feet at 0,0
void drawPlayerModel(const glm::mat4& model, PlayerType type, float attackPhase) {
    float w = PLAYER_SPRITE_W[type], h = PLAYER_SPRITE_H[type];

    if (type == MELEE) {
        drawSprite(model, steveTex, -w / 2, 0, w, h);
        // sword swings down when he hits
        float angle = -75.0f + 120.0f * attackPhase;
        glm::mat4 sword = glm::translate(model, glm::vec3(16.0f, 50.0f, 0.0f));   // hand
        sword = glm::rotate(sword, glm::radians(angle), glm::vec3(0.0f, 0.0f, 1.0f));
        drawSprite(sword, swordTex, -5, -5, 38, 38);
    }
    else if (type == RANGED) {
        drawSprite(model, clericTex, -w / 2, 0, w, h);
        if (attackPhase > 0.25f)                                            // new potion in hand
            drawSprite(model, potionTex, 8, 30, 20, 20);
    }
    else { // DEFENSE
        drawSprite(model, ironGolemTex, -w / 2, 0, w, h);
    }
}

// hearts above the character
void drawHearts(float centerX, float y, int hp, int maxHp) {
    float size = 12, gap = 1;
    float total = maxHp * size + (maxHp - 1) * gap;
    float startX = centerX - total / 2;
    for (int i = 0; i < maxHp; i++) {
        unsigned int tex = (i < hp) ? heartTex : witheredHeartTex;
        drawSprite(tex, startX + i * (size + gap), y, size, size);
    }
}

#endif
