// main.cpp - window, game loop, input and the game states.
//
// Coordinate system: 1280 x 720, origin bottom-left, y goes UP
// (set by the orthographic projection in renderer.h).
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>
#include <algorithm>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "renderer.h"
#include "textures.h"
#include "menus.h"
#include "cards.h"
#include "players.h"
#include "enemies.h"
#include "game_object.h"
#include "projectile.h"

const int SCREEN_W = 1280;
const int SCREEN_H = 720;

// ---------------------------------------------------------------- input
// filled by the GLFW callbacks below (same idea as the callbacks in the labs)
glm::vec2 mousePos(0.0f, 0.0f);            // mouse position in our 1280x720 coordinates
bool mouseClicked = false;                 // true only in the frame the left button was pressed
// keyboard, like learnopengl's 2D game: Keys = key is held down,
// KeysProcessed = we already reacted to this press (so one press counts only once)
bool Keys[1024];
bool KeysProcessed[1024];

void framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

void cursorPosCallback(GLFWwindow* window, double xpos, double ypos)
{
    // GLFW gives the position in window pixels with y going DOWN,
    // our game uses 1280x720 with y going UP, so we convert it
    int winW, winH;
    glfwGetWindowSize(window, &winW, &winH);
    mousePos.x = (float)xpos * SCREEN_W / winW;
    mousePos.y = SCREEN_H - (float)ypos * SCREEN_H / winH;
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
        mouseClicked = true;
}

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    // same as key_callback in learnopengl's 2D game (Esc is our pause key, so it does not close the window)
    if (key >= 0 && key < 1024)
    {
        if (action == GLFW_PRESS)
            Keys[key] = true;
        else if (action == GLFW_RELEASE)
        {
            Keys[key] = false;
            KeysProcessed[key] = false;
        }
    }
}

// ---------------------------------------------------------------- game states
// The game is always in exactly ONE of these states. update() and render()
// check the state and only run the code for that screen.
enum GameState { MAIN_MENU, CUTSCENE, PLAYING, PAUSED, WIN, LOSE };
GameState state = MAIN_MENU;

float gameTime = 0.0f;       // only increases while PLAYING (so pause freezes animations)
float cutsceneTimer = 0.0f;  // seconds since the cutscene started
const float CUTSCENE_LENGTH = 3.0f;   // placeholder length, the real cutscene comes later

// menu buttons: x, y (bottom-left), width, height, label
// (all of them fit on the oak sign board: x 393..887, y 190..532, see menus.h)
Button mainMenuButtons[] = {
    { 510, 330, 260, 56, "Start" },
    { 510, 250, 260, 56, "Exit" }
};
Button pauseButtons[] = {
    { 510, 370, 260, 56, "Continue" },
    { 510, 290, 260, 56, "Restart" },
    { 510, 210, 260, 56, "Main Menu" }
};
Button endButtons[] = {       // used by both the Win and the Lose menu
    { 510, 350, 260, 56, "Restart" },
    { 510, 270, 260, 56, "Main Menu" }
};

// ---------------------------------------------------------------- playfield (lanes)
// screen from bottom to top: lanes (y 20..520), the meadow with trees and animals
// (y 520..640), the top bar with the cards and emeralds (y 640..720)
const int NUM_LANES = 4;
const float LANE_H = 125, FIELD_BOTTOM = 20, FIELD_LEFT = 150;
const float FIELD_TOP = FIELD_BOTTOM + NUM_LANES * LANE_H;   // 520
const float BLOCK = LANE_H / 3;   // one lane = 3 rows of Minecraft blocks
bool laneSelected[NUM_LANES] = {};

// y of the ground inside a lane (where the characters' feet are)
float laneGroundY(int lane) {
    return FIELD_BOTTOM + (NUM_LANES - 1 - lane) * LANE_H + 18;
}

int laneAt(glm::vec2 p) {
    if (p.x < FIELD_LEFT || p.x > SCREEN_W || p.y < FIELD_BOTTOM || p.y > FIELD_BOTTOM + NUM_LANES * LANE_H) return -1;
    return NUM_LANES - 1 - (int)((p.y - FIELD_BOTTOM) / LANE_H);   // lane 0 = top
}

// ---------------------------------------------------------------- coins + player cards
int coins = START_COINS;
bool hasCollectedCoins = false;   // true after the first coin is collected from an enemy

// the 3 cards in the top bar: x, y, width, height, type, name
Card cards[3] = {
    { 20,  646, 84, 68, MELEE,   "Melee" },
    { 118, 646, 84, 68, RANGED,  "Ranged" },
    { 216, 646, 84, 68, DEFENSE, "Defense" }
};

// A card is unlocked when we have enough coins for it.
// At the start only Melee is unlocked: Ranged and Defense also need the player
// to have collected at least one coin from a defeated enemy.
// (Our team rule: with Melee = 10 and 30 starting coins, Defense (30) would
//  otherwise be unlocked from the start, which the project description forbids.)
bool isCardUnlocked(PlayerType type) {
    if (coins < PLAYER_COST[type]) return false;
    if (type == MELEE) return true;
    return hasCollectedCoins;
}

// ---------------------------------------------------------------- players
std::vector<Player> players;
const float PLAYER_START_X = FIELD_LEFT + 30;   // players appear at the left end of the lane
const float PLAYER_END_X = SCREEN_W - 30;       // and stop when they reach the right end

// buys a player of this type and puts it at the left end of the lane
void placePlayer(PlayerType type, int lane) {
    coins -= PLAYER_COST[type];
    glm::vec2 pos(PLAYER_START_X - PLAYER_SIZE.x / 2.0f, laneGroundY(lane));   // bottom-left corner of its box
    players.push_back(Player(type, lane, pos));
}

// ---------------------------------------------------------------- enemies
std::vector<Enemy> enemies;
const float ENEMY_START_X = SCREEN_W - 10;   // enemies appear at the right edge
float spawnTimer = 1.0f;   // counts down to the next enemy
const float SPAWN_INTERVAL = 6.0f;   // TEMPORARY: one enemy every 6 s until the waves are made (Step 6)

// creates an enemy of a random type in a random lane at the right edge
void spawnEnemy() {
    EnemyType type = (EnemyType)(rand() % 3);   // 0, 1 or 2 -> EASY, MEDIUM or HARD
    int lane = rand() % NUM_LANES;              // random lane 0..3
    glm::vec2 pos(ENEMY_START_X - ENEMY_SIZE[type].x, laneGroundY(lane));
    enemies.push_back(Enemy(type, lane, pos));
}

// ---------------------------------------------------------------- projectiles
std::vector<Projectile> projectiles;
std::vector<Particle> particles;   // potion splashes

// Ranged player (Plains Cleric) throws a potion to the right, at chest height
void throwPotion(const Player& p) {
    glm::vec2 size(18.0f, 18.0f);
    glm::vec2 pos(p.Position.x + p.Size.x, p.Position.y + 30.0f);
    projectiles.push_back(Projectile(POTION, pos, size, glm::vec2(POTION_SPEED, 0.0f), PLAYER_DAMAGE, true));
}

// Easy enemy (Skeleton): arrow at HEAD height (comes from above),
// Medium enemy (Spider): Wind Charge along the GROUND (from below)
void shootEnemyShot(const Enemy& e) {
    if (e.Type == EASY) {
        glm::vec2 size(26.0f, 8.0f);
        glm::vec2 pos(e.Position.x - size.x, e.Position.y + 50.0f);
        projectiles.push_back(Projectile(ARROW, pos, size, glm::vec2(-ARROW_SPEED, 0.0f), ENEMY_DAMAGE[EASY], false));
    }
    else if (e.Type == MEDIUM) {
        glm::vec2 size(16.0f, 16.0f);
        glm::vec2 pos(e.Position.x - size.x, e.Position.y + 2.0f);
        projectiles.push_back(Projectile(WIND_CHARGE, pos, size, glm::vec2(-WIND_CHARGE_SPEED, 0.0f), ENEMY_DAMAGE[MEDIUM], false));
    }
}

// a splash where a potion broke
void spawnSplash(glm::vec2 position) {
    Particle splash;
    splash.Position = position;
    splash.Velocity = glm::vec2(0.0f, 20.0f);   // drifts up a little
    splash.Life = SPLASH_LIFE;
    particles.push_back(splash);
}

// collisions: CheckCollision() (AABB - AABB) is in game_object.h, exactly like the book.
// Each lane is taller than a character's box, so boxes in different lanes never touch.

// puts everything back to how a new game starts (used by Start and Restart).
// Add to this function every time we add something to the game (coins, players, enemies...).
void resetGame() {
    for (int i = 0; i < NUM_LANES; i++) laneSelected[i] = false;
    gameTime = 0.0f;
    coins = START_COINS;
    hasCollectedCoins = false;
    players.clear();
    enemies.clear();
    projectiles.clear();
    particles.clear();
    spawnTimer = 1.0f;   // the first enemy comes after 1 second
}

// ---------------------------------------------------------------- processInput
// reacts to what the player pressed / clicked this frame
// (same idea as processInput() in the labs and in learnopengl "Hello Window")
void processInput(GLFWwindow* window)
{
    switch (state) {
    case MAIN_MENU:
        if (isClicked(mainMenuButtons[0], mousePos, mouseClicked)) {   // Start
            resetGame();
            cutsceneTimer = 0.0f;
            state = CUTSCENE;
        }
        if (isClicked(mainMenuButtons[1], mousePos, mouseClicked))     // Exit
            glfwSetWindowShouldClose(window, true);
        break;

    case CUTSCENE:
        if (Keys[GLFW_KEY_SPACE] && !KeysProcessed[GLFW_KEY_SPACE]) {  // skip the cutscene
            state = PLAYING;
            KeysProcessed[GLFW_KEY_SPACE] = true;
        }
        break;

    case PLAYING:
        if (Keys[GLFW_KEY_ESCAPE] && !KeysProcessed[GLFW_KEY_ESCAPE]) { // pause
            state = PAUSED;
            KeysProcessed[GLFW_KEY_ESCAPE] = true;
            break;
        }
        if (mouseClicked) {
            // 1) select the lane(s): a click toggles the lane between selected / not selected
            int lane = laneAt(mousePos);
            if (lane >= 0) laneSelected[lane] = !laneSelected[lane];

            // 2) then click an unlocked card: a player is placed at the left end of every
            //    selected lane (as long as we can still afford it). Locked cards ignore the mouse.
            for (int i = 0; i < 3; i++) {
                if (!isMouseOverCard(cards[i], mousePos) || !isCardUnlocked(cards[i].type))
                    continue;
                for (int l = 0; l < NUM_LANES; l++)
                    if (laneSelected[l] && isCardUnlocked(cards[i].type))
                        placePlayer(cards[i].type, l);
            }
        }
        // TEMPORARY test keys until the waves exist: F1 = win, F2 = lose
        // W / Up = every player in the selected lanes jumps, S / Down = they duck
        if ((Keys[GLFW_KEY_W] && !KeysProcessed[GLFW_KEY_W]) || (Keys[GLFW_KEY_UP] && !KeysProcessed[GLFW_KEY_UP])) {
            for (Player& player : players)
                if (laneSelected[player.Lane] && player.CanJumpOrDuck())
                    player.JumpTimer = JUMP_TIME;
            if (Keys[GLFW_KEY_W])  KeysProcessed[GLFW_KEY_W] = true;    // only mark the key that is really pressed
            if (Keys[GLFW_KEY_UP]) KeysProcessed[GLFW_KEY_UP] = true;
        }
        if ((Keys[GLFW_KEY_S] && !KeysProcessed[GLFW_KEY_S]) || (Keys[GLFW_KEY_DOWN] && !KeysProcessed[GLFW_KEY_DOWN])) {
            for (Player& player : players)
                if (laneSelected[player.Lane] && player.CanJumpOrDuck())
                    player.DuckTimer = DUCK_TIME;
            if (Keys[GLFW_KEY_S])    KeysProcessed[GLFW_KEY_S] = true;
            if (Keys[GLFW_KEY_DOWN]) KeysProcessed[GLFW_KEY_DOWN] = true;
        }

        if (Keys[GLFW_KEY_F1] && !KeysProcessed[GLFW_KEY_F1]) { state = WIN;  KeysProcessed[GLFW_KEY_F1] = true; }
        if (Keys[GLFW_KEY_F2] && !KeysProcessed[GLFW_KEY_F2]) { state = LOSE; KeysProcessed[GLFW_KEY_F2] = true; }
        // TEMPORARY test keys until enemies drop coins: C = collect 10 coins, V = spend 10 coins
        if (Keys[GLFW_KEY_C] && !KeysProcessed[GLFW_KEY_C]) {
            coins += 10; hasCollectedCoins = true;
            KeysProcessed[GLFW_KEY_C] = true;
        }
        if (Keys[GLFW_KEY_V] && !KeysProcessed[GLFW_KEY_V]) {
            if (coins >= 10) coins -= 10;
            KeysProcessed[GLFW_KEY_V] = true;
        }
        break;

    case PAUSED:
        if (Keys[GLFW_KEY_ESCAPE] && !KeysProcessed[GLFW_KEY_ESCAPE]) { // Esc = Continue
            state = PLAYING;
            KeysProcessed[GLFW_KEY_ESCAPE] = true;
        }
        else if (isClicked(pauseButtons[0], mousePos, mouseClicked))   // Continue
            state = PLAYING;
        else if (isClicked(pauseButtons[1], mousePos, mouseClicked)) { // Restart
            resetGame();
            state = PLAYING;
        }
        else if (isClicked(pauseButtons[2], mousePos, mouseClicked))   // Main Menu
            state = MAIN_MENU;
        break;

    case WIN:
    case LOSE:
        if (isClicked(endButtons[0], mousePos, mouseClicked)) {        // Restart
            resetGame();
            state = PLAYING;
        }
        else if (isClicked(endButtons[1], mousePos, mouseClicked))     // Main Menu
            state = MAIN_MENU;
        break;
    }
}

// ---------------------------------------------------------------- update
// moves the game forward in time (deltaTime = seconds since the last frame)
void update(float deltaTime)
{
    if (state == CUTSCENE) {
        cutsceneTimer += deltaTime;
        if (cutsceneTimer >= CUTSCENE_LENGTH)   // cutscene finished -> start playing
            state = PLAYING;
    }
    else if (state == PLAYING) {
        gameTime += deltaTime;
        // 1) spawn a new enemy every SPAWN_INTERVAL seconds (temporary, waves come later)
        spawnTimer -= deltaTime;
        if (spawnTimer <= 0.0f) {
            spawnEnemy();
            spawnTimer = SPAWN_INTERVAL;
        }

        // 1b) jumping / ducking players: update their collision boxes
        for (Player& player : players)
            player.UpdateJumpDuck(deltaTime);

        // 2) find who is blocked: a player and an enemy that collide BOTH stop.
        //    (we check everything first, then move, so nobody gets a head start)
        for (Player& player : players) player.Blocked = false;
        for (Enemy& enemy : enemies)    enemy.Blocked = false;
        for (Player& player : players)
            for (Enemy& enemy : enemies)
                if (CheckCollision(player, enemy)) {
                    player.Blocked = true;
                    enemy.Blocked = true;
                }

        // 3) move the players to the right (Defense players never move)
        for (Player& player : players) {
            if (player.Blocked) continue;
            player.Position += player.Velocity * deltaTime;   // Defense has Velocity (0, 0)
            if (player.Position.x + player.Size.x > PLAYER_END_X)
                player.Position.x = PLAYER_END_X - player.Size.x;   // reached the right end
        }

        // 4) move the enemies to the left
        for (Enemy& enemy : enemies)
            if (!enemy.Blocked)
                enemy.Position += enemy.Velocity * deltaTime;   // Velocity.x is negative (walks left)

        // 5) attacks. The AttackTimer counts down (like the book's PowerUp Duration);
        //    at 0 the character attacks, even if nobody is in front of it.
        for (Player& player : players) {
            if (player.Type == DEFENSE) continue;            // Defense never attacks
            player.AttackTimer -= deltaTime;
            if (player.AttackTimer > 0.0f) continue;
            player.AttackTimer = PLAYER_ATTACK_COOLDOWN[player.Type];
            if (player.Type == RANGED)
                throwPotion(player);
            else {                                           // MELEE: hit an enemy we are touching
                for (Enemy& enemy : enemies)
                    if (!enemy.Destroyed && CheckCollision(player, enemy)) {
                        enemy.Health -= PLAYER_DAMAGE;
                        break;                               // one enemy per hit
                    }
            }
        }
        for (Enemy& enemy : enemies) {
            enemy.AttackTimer -= deltaTime;
            if (enemy.AttackTimer > 0.0f) continue;
            enemy.AttackTimer = ENEMY_ATTACK_COOLDOWN[enemy.Type];
            if (enemy.Type == HARD) {                        // melee: hit a player we are touching (2 damage)
                for (Player& player : players)
                    if (!player.Destroyed && CheckCollision(player, enemy)) {
                        player.Health -= ENEMY_DAMAGE[HARD];
                        break;
                    }
            }
            else
                shootEnemyShot(enemy);                       // EASY = high shot, MEDIUM = low shot
        }

        // 6) move the projectiles and check what they hit (CheckCollision, like the book).
        //    A shot hits the FIRST character in its way, so a Defense player in front
        //    protects the players behind it.
        for (Projectile& projectile : projectiles) {
            projectile.Position += projectile.Velocity * deltaTime;
            projectile.Spin += (projectile.Kind == POTION ? -540.0f : 720.0f) * deltaTime;   // spinning while flying
            if (projectile.FromPlayer) {
                Enemy* target = nullptr;                     // closest enemy in front of the potion
                for (Enemy& enemy : enemies)
                    if (!enemy.Destroyed && CheckCollision(projectile, enemy))
                        if (target == nullptr || enemy.Position.x < target->Position.x)
                            target = &enemy;
                if (target != nullptr) {
                    target->Health -= projectile.Damage;
                    projectile.Destroyed = true;             // the potion breaks (disappears) on hit
                    spawnSplash(projectile.Position + projectile.Size / 2.0f);
                }
            }
            else {
                Player* target = nullptr;                    // closest player in front of the shot
                for (Player& player : players)
                    if (!player.Destroyed && CheckCollision(projectile, player))
                        if (target == nullptr || player.Position.x > target->Position.x)
                            target = &player;
                if (target != nullptr) {
                    target->Health -= projectile.Damage;
                    projectile.Destroyed = true;
                }
            }
            // flew off the screen or reached the home base
            if (projectile.Position.x > SCREEN_W || projectile.Position.x + projectile.Size.x < FIELD_LEFT)
                projectile.Destroyed = true;
        }

        // 6b) splashes fade out (like the book's particles: Life counts down)
        for (Particle& particle : particles) {
            particle.Life -= deltaTime;
            particle.Position += particle.Velocity * deltaTime;
            particle.Color.a = particle.Life / SPLASH_LIFE;   // 1 -> 0 = fades away
        }

        // 7) characters with no health left are destroyed
        for (Player& player : players)
            if (player.Health <= 0) player.Destroyed = true;
        for (Enemy& enemy : enemies)
            if (enemy.Health <= 0) enemy.Destroyed = true;   // later: drop a coin here

        // 8) remove everything that was destroyed (same as the book's Powerups chapter)
        players.erase(std::remove_if(players.begin(), players.end(),
            [](const Player& player) { return player.Destroyed; }
        ), players.end());
        enemies.erase(std::remove_if(enemies.begin(), enemies.end(),
            [](const Enemy& enemy) { return enemy.Destroyed; }
        ), enemies.end());
        projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(),
            [](const Projectile& projectile) { return projectile.Destroyed; }
        ), projectiles.end());
        particles.erase(std::remove_if(particles.begin(), particles.end(),
            [](const Particle& particle) { return particle.Life <= 0.0f; }
        ), particles.end());

        // 9) an enemy reached the home base -> we lose (update() does nothing in LOSE,
        //    so everything in the scene stops)
        for (Enemy& enemy : enemies)
            if (enemy.Position.x <= FIELD_LEFT)
                state = LOSE;
        // later: coins from enemies, waves ...
    }
    // PAUSED / WIN / LOSE / MAIN_MENU: nothing moves, so the game stays frozen
}

// ---------------------------------------------------------------- render
// an animal that walks slowly left and right around centerX (the pictures look LEFT,
// so we flip the picture when it walks to the right)
void drawWanderingAnimal(unsigned int texture, float centerX, float range, float speed, float w, float h, float t) {
    float x = centerX + range * sinf(t * speed);
    bool walkingRight = cosf(t * speed) > 0.0f;          // cos = direction of the movement
    float step = fabsf(sinf(t * speed * 8.0f)) * 2.0f;   // small steps
    drawEllipse(x, FIELD_TOP + 2, w * 0.4f, 4, rgb(0x000000, 0.2f));   // shadow
    drawSprite(texture, x - w / 2, FIELD_TOP - 2 + step, w, h, walkingRight);
}

// a tree / plant standing on the meadow; (x = centre of its foot)
void drawPlant(unsigned int texture, float x, float w, float h) {
    drawSprite(texture, x - w / 2, FIELD_TOP - 4, w, h);
}

// the meadow above the lanes: sky with the sun, trees, plants and animals (environment)
void drawScenery(float t) {
    // sky: the middle strip of the sun picture, stretched over the whole width
    // (it goes up to the top of the screen, in the game the top bar covers that part)
    drawSpritePart(skyTex, 0, FIELD_TOP, SCREEN_W, SCREEN_H - FIELD_TOP, glm::vec4(0.0f, 0.42f, 1.0f, 0.156f));

    // trees
    drawPlant(poplarRedTex,    215, 92, 106);
    drawPlant(poplarYellowTex, 420, 90, 104);
    drawPlant(azaleaTex,       905, 96, 98);
    drawPlant(poplarOrangeTex, 1210, 92, 106);
    drawPlant(poplarYellowTex, 1100, 70, 80);

    // plants and flowers
    drawPlant(bushTex,         300, 46, 46);
    drawPlant(roseBushTex,     345, 30, 46);
    drawPlant(poppyTex,        520, 26, 26);
    drawPlant(redTulipTex,     780, 26, 28);
    drawPlant(orangeTulipTex,  806, 26, 28);
    drawPlant(daisyTex,        832, 26, 28);
    drawPlant(wildflowersTex,  1000, 34, 30);
    drawPlant(redMushroomTex,  480, 18, 18);
    drawPlant(brownMushroomTex, 1150, 18, 18);
    for (int i = 0; i < 8; i++)                                  // tufts of grass
        drawPlant(grassTex, 250.0f + i * 135.0f, 22, 22);

    // animals
    drawPlant(pumpkinTex, 980, 32, 32);
    drawWanderingAnimal(sheepTex,         620, 50, 0.25f, 50, 58, t);
    drawWanderingAnimal(babySheepTex,     700, 40, 0.35f, 34, 34, t + 2.0f);
    drawWanderingAnimal(babyMooshroomTex, 1050, 35, 0.3f, 36, 38, t + 4.0f);
}

// the world without the characters: meadow, lanes, home base (also behind the main menu)
void drawWorld(float t) {
    drawScenery(t);

    // lanes: one row of grass blocks on top, two rows of dirt under it.
    // drawTexturedRect repeats the 16x16 block picture (GL_REPEAT) along the lane.
    float fieldW = SCREEN_W - FIELD_LEFT;
    float blocksAcross = fieldW / BLOCK;
    int hover = (state == PLAYING) ? laneAt(mousePos) : -1;
    for (int i = 0; i < NUM_LANES; i++) {
        float y = FIELD_BOTTOM + (NUM_LANES - 1 - i) * LANE_H;   // bottom of lane i
        drawTexturedRect(dirtTex, FIELD_LEFT, y, fieldW, 2 * BLOCK, blocksAcross, 2, glm::vec4(1.0f));
        drawTexturedRect(grassBlockTex, FIELD_LEFT, y + 2 * BLOCK, fieldW, BLOCK, blocksAcross, 1, glm::vec4(1.0f));
        if (laneSelected[i]) drawRect(FIELD_LEFT, y, fieldW, LANE_H, rgb(0xFFD54A, 0.35f));
        if (i == hover)      drawRect(FIELD_LEFT, y, fieldW, LANE_H, glm::vec4(1, 1, 1, 0.25f));
    }
    // dirt under the last lane
    drawTexturedRect(dirtTex, FIELD_LEFT, 0, fieldW, FIELD_BOTTOM, blocksAcross, FIELD_BOTTOM / BLOCK, rgb(0xBBBBBB));

    // home base: a mossy cobblestone wall with battlements on top
    float blocksUp = FIELD_TOP / BLOCK;
    drawTexturedRect(cobblestoneTex, 0, 0, FIELD_LEFT, FIELD_TOP, FIELD_LEFT / BLOCK, blocksUp, glm::vec4(1.0f));
    for (int i = 0; i < 2; i++)
        drawTexturedRect(cobblestoneTex, i * 2 * BLOCK, FIELD_TOP, BLOCK, BLOCK, 1, 1, glm::vec4(1.0f));
    drawTexturedRect(cobblestoneTex, FIELD_LEFT - BLOCK, FIELD_TOP, BLOCK, BLOCK, 1, 1, glm::vec4(1.0f));
    drawRect(FIELD_LEFT - 4, 0, 4, FIELD_TOP, rgb(0x000000, 0.3f));   // shadow line next to the lanes
}

// crimson fence gates on the line between lane-1 and lane (instead of a plain line).
// Only the middle part of the picture has the gate (the rest is empty), so we use
// texRect to cut it out: x 75..225 and y 30..218 of the 300x300 picture.
void drawLaneFence(int lane) {
    float lineY = FIELD_BOTTOM + (NUM_LANES - lane) * LANE_H;   // top of this lane
    float h = 30, w = h * 150.0f / 188.0f;                      // keep the gate's shape
    glm::vec4 gatePart(75.0f / 300.0f, 82.0f / 300.0f, 150.0f / 300.0f, 188.0f / 300.0f);
    for (float x = FIELD_LEFT; x < SCREEN_W; x += w)
        drawSpritePart(fenceGateTex, x, lineY - 8, w, h, gatePart);
}

// draws the playfield (used by PLAYING and drawn frozen behind PAUSED / WIN / LOSE)
void drawGame(float t) {
    drawWorld(t);

    // characters: draw the top lane first so lower lanes are drawn in front of it.
    // the fence of a lane is drawn after the lane behind it, so it stands between them
    for (int lane = 0; lane < NUM_LANES; lane++) {
        if (lane > 0) drawLaneFence(lane);
        for (Player& player : players)
            if (player.Lane == lane)
                player.Draw();
        for (Enemy& enemy : enemies)
            if (enemy.Lane == lane)
                enemy.Draw();
    }
    // projectiles and potion splashes on top of the characters
    for (Projectile& projectile : projectiles)
        projectile.Draw();
    for (Particle& particle : particles) {
        float size = 22.0f + 26.0f * (1.0f - particle.Life / SPLASH_LIFE);   // grows while it fades
        drawSprite(splashTex, particle.Position.x - size / 2, particle.Position.y - size / 2, size, size, false, particle.Color);
    }

    // UI bar at the top: darker stone, like the Minecraft hotbar
    drawTexturedRect(cobblestoneTex, 0, 640, SCREEN_W, 80, SCREEN_W / 40.0f, 2, rgb(0x777777));
    drawRect(0, 637, SCREEN_W, 3, rgb(0x1E1E1E));

    // player cards (hover only counts while playing, not behind a menu)
    for (int i = 0; i < 3; i++) {
        bool unlocked = isCardUnlocked(cards[i].type);
        bool hovered = (state == PLAYING) && isMouseOverCard(cards[i], mousePos);
        drawCard(cards[i], unlocked, hovered);
    }

    // coin (emerald) counter
    drawCoinIcon(352, 680, 40);
    drawTextShadow(std::to_string(coins), 380, 667, 38, rgb(0xFFFFFF));

    drawTextShadow("Click lane(s) to select them, then click a card.  W / Up = jump, S / Down = duck", SCREEN_W - 20, 688, 18, rgb(0xFFFFFF), ALIGN_RIGHT);
    drawTextShadow("Esc = Pause   F1 / F2 = test Win / Lose   C / V = test +10 / -10 coins", SCREEN_W - 20, 662, 16, rgb(0xDDDDDD), ALIGN_RIGHT);
}

void render() {
    switch (state) {
    case MAIN_MENU:
        drawWorld((float)glfwGetTime());                 // the meadow and lanes behind the menu
        drawMenuPanel("TOWER DEFENSE", rgb(0xFFF3D6));   // oak sign with the game name
        drawButtons(mainMenuButtons, 2, mousePos);
        break;

    case CUTSCENE:
        // placeholder until the real animated cutscene is made
        drawRect(0, 0, SCREEN_W, SCREEN_H, rgb(0x101018));
        drawText("CUTSCENE (placeholder)", 640, 380, 44, rgb(0xFFFFFF), ALIGN_CENTER);
        drawText("Press SPACE to skip", 640, 320, 24, rgb(0xAAAAAA), ALIGN_CENTER);
        drawRect(440, 260, 400 * (cutsceneTimer / CUTSCENE_LENGTH), 8, rgb(0xE8B23A));   // progress bar
        break;

    case PLAYING:
        drawGame(gameTime);
        break;

    case PAUSED:
        drawGame(gameTime);                              // the frozen game behind the menu
        drawMenuPanel("PAUSED", rgb(0xFFF3D6));
        drawButtons(pauseButtons, 3, mousePos);
        break;

    case WIN:
        drawGame(gameTime);
        drawMenuPanel("YOU WIN!", rgb(0x8CF08C));
        drawButtons(endButtons, 2, mousePos);
        break;

    case LOSE:
        drawGame(gameTime);
        drawMenuPanel("YOU LOSE", rgb(0xFF7A6A));
        drawButtons(endButtons, 2, mousePos);
        break;
    }
}

// ---------------------------------------------------------------- main
int main()
{
    srand((unsigned int)time(NULL));   // different random lanes / enemy types every game

    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);            // anti-aliasing (learnopengl: Advanced OpenGL -> Anti Aliasing)

    GLFWwindow* window = glfwCreateWindow(SCREEN_W, SCREEN_H, "Tower Defense", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create window\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetKeyCallback(window, keyCallback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to init GLAD\n";
        return -1;
    }

    int fbW, fbH;
    glfwGetFramebufferSize(window, &fbW, &fbH);
    glViewport(0, 0, fbW, fbH);
    glEnable(GL_MULTISAMPLE);

    initRenderer((float)SCREEN_W, (float)SCREEN_H);
    loadGameTextures();

    float deltaTime = 0.0f, lastFrame = 0.0f;

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);
        update(deltaTime);

        // the click of this frame is used, clear it for the next frame
        mouseClicked = false;

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        beginFrame();
        render();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
