// players.h - the Player class and how players are drawn.
//   Melee   = Steve with a Diamond Sword (the sword swings when he hits)
//   Ranged  = Plains Cleric, throws potion bottles
//   Defense = Iron Golem, stands still and protects the players behind it
// Everything is drawn relative to the feet at (0, 0) using the "model" matrix,
// so the same model works for the card icon AND the big player in the lane.
#pragma once
#include "renderer.h"
#include "textures.h"
#include "game_object.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

enum PlayerType { MELEE, RANGED, DEFENSE };

// health from the project description: Melee 5 lives, Ranged 5 lives, Defense 7 hits
const int PLAYER_MAX_HP[3] = { 5, 5, 7 };
const float PLAYER_SPEED = 55.0f;                 // pixels per second (Defense does not move)
const glm::vec2 PLAYER_SIZE(36.0f, 72.0f);        // size of the collision box
// seconds between two attacks: Melee hits, Ranged shoots, Defense never attacks
const float PLAYER_ATTACK_COOLDOWN[3] = { 1.0f, 1.5f, 0.0f };
const int PLAYER_DAMAGE = 1;   // every player attack does 1 damage (project description)
// jump (W / Up) and duck (S / Down): jumping avoids LOW attacks, ducking avoids HIGH attacks
const float JUMP_TIME = 0.7f;            // seconds a jump lasts
const float JUMP_HEIGHT = 60.0f;         // how high the player jumps (pixels)
const float DUCK_TIME = 0.7f;            // seconds a duck lasts
const float DUCK_BOX_HEIGHT = 40.0f;     // collision box height while ducking (standing = 72)
// how big the pictures are drawn (pixels): Steve, Cleric, Iron Golem
const float PLAYER_SPRITE_W[3] = { 54.0f, 45.0f, 50.0f };
const float PLAYER_SPRITE_H[3] = { 88.0f, 90.0f, 94.0f };
const float DUCK_SCALE = 0.65f;          // the picture is squashed to 65% while ducking

// attackPhase: 0 = just attacked ... 1 = ready to attack again (used to animate the weapon)
void drawPlayerModel(const glm::mat4& model, PlayerType type, float attackPhase = 0.6f);
void drawHearts(float centerX, float y, int hp, int maxHp);

// a player is a GameObject (Position, Size, Velocity) + its type, lane and health
class Player : public GameObject
{
public:
    PlayerType Type;
    int        Lane;        // 0 = top lane. a player never changes lane
    int        Health, MaxHealth;
    float      AttackTimer;   // counts DOWN (like the book's PowerUp Duration); at 0 the player attacks
    bool       Blocked;       // touching an enemy this frame -> does not move
    float      JumpTimer;     // > 0 while jumping (counts down)
    float      DuckTimer;     // > 0 while ducking (counts down)
    float      GroundY;       // y of the lane's ground (Position.y goes above it while jumping)

    Player(PlayerType type, int lane, glm::vec2 pos)
        : GameObject(pos, PLAYER_SIZE, glm::vec2(type == DEFENSE ? 0.0f : PLAYER_SPEED, 0.0f)),
          Type(type), Lane(lane), Health(PLAYER_MAX_HP[type]), MaxHealth(PLAYER_MAX_HP[type]),
          AttackTimer(0.2f), Blocked(false), JumpTimer(0.0f), DuckTimer(0.0f), GroundY(pos.y) { }   // first attack right after being placed

    // Defense players are not affected by jump / duck, and one move must finish before the next
    bool CanJumpOrDuck() const
    {
        return Type != DEFENSE && JumpTimer <= 0.0f && DuckTimer <= 0.0f;
    }

    // updates the jump / duck by changing the collision BOX, so CheckCollision decides by itself
    // whether a shot hits: jumping moves the box UP (low shots pass under it),
    // ducking makes the box SHORTER (high shots pass over it)
    void UpdateJumpDuck(float dt)
    {
        if (JumpTimer > 0.0f) {
            JumpTimer -= dt;
            if (JumpTimer < 0.0f) JumpTimer = 0.0f;
            float progress = 1.0f - JumpTimer / JUMP_TIME;                       // 0 -> 1
            Position.y = GroundY + JUMP_HEIGHT * sinf(3.14159265f * progress);  // up and back down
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

    // draws the player standing on the bottom of its box
    void Draw()
    {
        float centerX = Position.x + Size.x / 2.0f;
        float feetY = Position.y;                        // higher than GroundY while jumping
        bool ducking = DuckTimer > 0.0f;
        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(centerX, feetY, 0.0f));
        if (ducking)
            model = glm::scale(model, glm::vec3(1.0f, DUCK_SCALE, 1.0f));   // squash down while ducking
        float jumpHeight = feetY - GroundY;
        drawEllipse(centerX, GroundY, 22 - jumpHeight * 0.15f, 5, rgb(0x000000, 0.25f));   // shadow stays on the ground

        // damage shading: the less health, the redder (tint uniform in the fragment shader)
        setTint(glm::vec4(1.0f, 0.0f, 0.0f, 1.0f), 0.7f * (1.0f - (float)Health / MaxHealth));
        float attackPhase = (Type == DEFENSE) ? 0.6f : 1.0f - AttackTimer / PLAYER_ATTACK_COOLDOWN[Type];
        drawPlayerModel(model, Type, attackPhase);
        setTint(glm::vec4(1.0f, 0.0f, 0.0f, 1.0f), 0.0f);   // back to normal for everything else

        float top = PLAYER_SPRITE_H[Type] * (ducking ? DUCK_SCALE : 1.0f);
        drawHearts(centerX, feetY + top + 3, Health, MaxHealth);
    }
};

// the player picture + its weapon, feet at (0, 0).
// every part is drawn inside "model", so moving/scaling "model" moves the whole figure.
void drawPlayerModel(const glm::mat4& model, PlayerType type, float attackPhase) {
    float w = PLAYER_SPRITE_W[type], h = PLAYER_SPRITE_H[type];

    if (type == MELEE) {
        drawSprite(model, steveTex, -w / 2, 0, w, h);                       // Steve (already looks right)
        // Diamond Sword in his hand (hierarchical model: the sword is a child of the body).
        // It swings DOWN when he hits (attackPhase = 0) and is lifted back up while
        // the next attack charges (attackPhase -> 1). The picture points up-right (45 deg).
        float angle = -75.0f + 120.0f * attackPhase;    // -75 deg (down, hitting) ... +45 deg (raised)
        glm::mat4 sword = glm::translate(model, glm::vec3(16.0f, 50.0f, 0.0f));   // the hand = rotation point
        sword = glm::rotate(sword, glm::radians(angle), glm::vec3(0.0f, 0.0f, 1.0f));
        drawSprite(sword, swordTex, -5, -5, 38, 38);                        // handle at the hand
    }
    else if (type == RANGED) {
        drawSprite(model, clericTex, -w / 2, 0, w, h);                      // the picture already looks right
        if (attackPhase > 0.25f)                                            // a new potion appears in the hand
            drawSprite(model, potionTex, 8, 30, 20, 20);                    // a moment after throwing
    }
    else { // DEFENSE
        drawSprite(model, ironGolemTex, -w / 2, 0, w, h);                   // the picture already looks right
    }
}

// hearts above a character, like the Minecraft health bar: one heart per life.
// A lost life shows the dark (withered) heart, so every hit makes hearts disappear.
void drawHearts(float centerX, float y, int hp, int maxHp) {
    float size = 12, gap = 1;
    float total = maxHp * size + (maxHp - 1) * gap;
    float startX = centerX - total / 2;
    for (int i = 0; i < maxHp; i++) {
        unsigned int tex = (i < hp) ? heartTex : witheredHeartTex;
        drawSprite(tex, startX + i * (size + gap), y, size, size);
    }
}
