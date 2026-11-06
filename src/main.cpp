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
#include "collectible.h"
#include "cutscene.h"
#include "sound.h"

const int SCREEN_W = 1280;
const int SCREEN_H = 720;

//input 
glm::vec2 mousePos(0.0f, 0.0f);            // mouse in 1280x720 coords
bool mouseClicked = false;                 
bool Keys[1024];                           // keys we're pressing 
bool KeysProcessed[1024];                  //and already pressed 

void framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

void cursorPosCallback(GLFWwindow* window, double xpos, double ypos)
{
    // flip y and scale to 1280x720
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



//states
enum GameState { MAIN_MENU, SOUND_SETTINGS, CUTSCENE, PLAYING, PAUSED, WIN, LOSE };
GameState state = MAIN_MENU;

float gameTime = 0.0f;       // to keep track of the game itself and animations (freezes when paused)
float cutsceneTimer = 0.0f;  // just for the cutscene

// menu buttons: x, y, width, height, label
Button mainMenuButtons[] = {
    { 510, 360, 260, 56, "Start" },
    { 510, 280, 260, 56, "Sound" },
    { 510, 200, 260, 56, "Exit" }
};
Button soundButtons[] = {     
    { 510, 390, 260, 50, "Volume +" },
    { 510, 330, 260, 50, "Volume -" },
    { 510, 270, 260, 50, "Mute" },
    { 510, 210, 260, 50, "Back" }
};
Button pauseButtons[] = {
    { 510, 370, 260, 56, "Continue" },
    { 510, 290, 260, 56, "Restart" },
    { 510, 210, 260, 56, "Main Menu" }
};
Button endButtons[] = {       
    { 510, 350, 260, 56, "Restart" },
    { 510, 270, 260, 56, "Main Menu" }
};

//lanes: numbered from top to bottom
const int NUM_LANES = 4;
const float LANE_H = 125, FIELD_BOTTOM = 20, FIELD_LEFT = 150;
const float FIELD_TOP = FIELD_BOTTOM + NUM_LANES * LANE_H;   // 520
const float BLOCK = LANE_H / 3;   // one lane = 3 rows of blocks
bool laneSelected[NUM_LANES] = {};

float laneGroundY(int lane) {
    return FIELD_BOTTOM + (NUM_LANES - 1 - lane) * LANE_H + 18; //where the player/enemies move in each lane (so in the top lane the player moves at y that is on top of the part the 3 lanes below it and the part below the lanes)
}

int laneAt(glm::vec2 p) {
    if (p.x < FIELD_LEFT || p.x > SCREEN_W || p.y < FIELD_BOTTOM || p.y > FIELD_BOTTOM + NUM_LANES * LANE_H) return -1;
    return NUM_LANES - 1 - (int)((p.y - FIELD_BOTTOM) / LANE_H);   // just means lane 0 = top
}

// which lane a given y position belongs to (0 = top)
int laneOfY(float y) {
    return NUM_LANES - 1 - (int)((y - FIELD_BOTTOM) / LANE_H);
}
//coins and cards
int coins = START_COINS;
bool hasCollectedCoins = false;   

Card cards[3] = { // the 3 cards in the top bar
    { 20,  646, 84, 68, MELEE,   "Melee" },
    { 118, 646, 84, 68, RANGED,  "Ranged" },
    { 216, 646, 84, 68, DEFENSE, "Defense" }
};

bool isCardUnlocked(PlayerType type) { // ranged and defense also need a collected coin first
    if (coins < PLAYER_COST[type]) return false;
    if (type == MELEE) return true;
    return hasCollectedCoins;
}




// enemies
std::vector<Enemy> enemies;
const float ENEMY_START_X = SCREEN_W - 10;   // enemies appear at the right edge
float spawnTimer = 1.0f;               // time to the next enemy
const float SPAWN_INTERVAL = 6.0f;     // seconds between enemies

// players
std::vector<Player> players;
const float PLAYER_START_X = FIELD_LEFT + 30;   // players start at the left end
const float PLAYER_END_X = SCREEN_W + 30;

void placePlayer(PlayerType type, int lane) { // buy a player and put it at the left end of the lane
    coins -= PLAYER_COST[type];
    glm::vec2 pos(PLAYER_START_X - PLAYER_SIZE.x / 2.0f, laneGroundY(lane));   // bottom-left corner
    players.push_back(Player(type, lane, pos));
}

bool isPlayerActive(const Player& player) {     // makes sure player doesn't attack an enemy while the player is moving out the screen at the end of the lane
    return !player.Destroyed && player.Position.x + player.Size.x <= ENEMY_START_X - ENEMY_SIZE[HARD].x;
}




// waves
struct Wave {
    int enemyCount;          // enemies in this wave
    EnemyType hardestType;   // hardest enemy type in this wave
};
const int NUM_WAVES = 3;
Wave waves[NUM_WAVES] = {
    { 3,  EASY },
    { 5,  MEDIUM },
    { 10, HARD }
};
int currentWave = 0;        
int enemiesSpawned = 0;     
float waveBreakTimer = 0.0f;           // break time left before the next wave
const float WAVE_BREAK = 5.0f;         

bool isWaveCompleted() {    // wave is done when all enemies spawned and died
    return enemiesSpawned >= waves[currentWave].enemyCount && enemies.empty();
}

void spawnEnemy() {     // spawn a random enemy in a random lane
    int typesAllowed = waves[currentWave].hardestType + 1;   // which types are allowed this wave
    EnemyType type = (EnemyType)(rand() % typesAllowed);
    int lane = rand() % NUM_LANES;
    glm::vec2 pos(ENEMY_START_X - ENEMY_SIZE[type].x, laneGroundY(lane));
    enemies.push_back(Enemy(type, lane, pos));
}




//projectiles
std::vector<Projectile> projectiles;
std::vector<Particle> particles;   

void throwPotion(const Player& p) { // ranged player throws a potion to the right
    glm::vec2 size(18.0f, 18.0f);
    glm::vec2 pos(p.Position.x + p.Size.x, p.Position.y + 30.0f);
    projectiles.push_back(Projectile(POTION, pos, size, glm::vec2(POTION_SPEED, 0.0f), PLAYER_DAMAGE, true));
}

void shootEnemyShot(const Enemy& e) {   // skeleton shoots high, spider shoots low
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

void spawnSplash(glm::vec2 position) {  // splash where a potion broke
    Particle splash;
    splash.Position = position;
    splash.Velocity = glm::vec2(0.0f, 20.0f);   // drifts up a little
    splash.Life = SPLASH_LIFE;
    particles.push_back(splash);
}

// emeralds aka coins
std::vector<Collectible> collectibles;

void dropCollectible(const Enemy& e) {  // dead enemy drops an emerald 
    glm::vec2 pos(e.Position.x + e.Size.x / 2 - COLLECTIBLE_SIZE.x / 2, laneGroundY(e.Lane));
    collectibles.push_back(Collectible(e.Lane, pos, COLLECTIBLE_VALUE[e.Type]));
}

// collision check is in game_object.h

// reset everything for a new game
void resetGame() {
    for (int i = 0; i < NUM_LANES; i++) laneSelected[i] = false;
    gameTime = 0.0f;
    coins = START_COINS;
    hasCollectedCoins = false;
    players.clear();
    enemies.clear();
    projectiles.clear();
    particles.clear();
    collectibles.clear();
    spawnTimer = 1.0f;   // first enemy after 1 second
    currentWave = 0;
    enemiesSpawned = 0;
    waveBreakTimer = 0.0f;
}

// play one of the 6 hurt sounds
void playHurtSound() {
    playSound("hurt_" + std::to_string(rand() % 6 + 1) + ".mp3");
}

//processInput: what pressing keys and mouse does
bool mouseOverButton(const Button* buttons, int count) {    // checks if the mouse is over one of the buttons of this menu
    for (int i = 0; i < count; i++)
        if (isMouseOver(buttons[i], mousePos)) return true;
    return false;
}

void processInput(GLFWwindow* window)
{
    // click sound for menu buttons
    if (mouseClicked) {
        bool overButton = false;
        if (state == MAIN_MENU)      overButton = mouseOverButton(mainMenuButtons, 3);
        if (state == SOUND_SETTINGS) overButton = mouseOverButton(soundButtons, 4);
        if (state == PAUSED)         overButton = mouseOverButton(pauseButtons, 3);
        if (state == WIN || state == LOSE) overButton = mouseOverButton(endButtons, 2);
        if (overButton) playSound("button_click.ogg");
    }

    switch (state) {
    case MAIN_MENU:
        if (isClicked(mainMenuButtons[0], mousePos, mouseClicked)) {   // Start
            resetGame();
            cutsceneTimer = 0.0f;
            state = CUTSCENE;
            setMusicVolume(0.35f);                     // quieter music for the voices
            playVoice("cutscene_voice_1.wav");          // first voice line
        }
        if (isClicked(mainMenuButtons[1], mousePos, mouseClicked))     // Sound
            state = SOUND_SETTINGS;
        if (isClicked(mainMenuButtons[2], mousePos, mouseClicked))     // Exit
            glfwSetWindowShouldClose(window, true);
        break;

    case SOUND_SETTINGS:
        if (isClicked(soundButtons[0], mousePos, mouseClicked)) volumeUp();
        if (isClicked(soundButtons[1], mousePos, mouseClicked)) volumeDown();
        if (isClicked(soundButtons[2], mousePos, mouseClicked)) toggleMute();
        if (isClicked(soundButtons[3], mousePos, mouseClicked) ||
            (Keys[GLFW_KEY_ESCAPE] && !KeysProcessed[GLFW_KEY_ESCAPE])) {   // Esc opens menu
            state = MAIN_MENU;
            if (Keys[GLFW_KEY_ESCAPE]) KeysProcessed[GLFW_KEY_ESCAPE] = true;
        }
        break;

    case CUTSCENE:
        if (Keys[GLFW_KEY_SPACE] && !KeysProcessed[GLFW_KEY_SPACE]) {  // skip cutscene
            state = PLAYING;
            stopVoice();
            setMusicVolume(1.0f);
            KeysProcessed[GLFW_KEY_SPACE] = true;
        }
        break;

    case PLAYING:
        if (Keys[GLFW_KEY_ESCAPE] && !KeysProcessed[GLFW_KEY_ESCAPE]) { // Esc for pause
            state = PAUSED;
            KeysProcessed[GLFW_KEY_ESCAPE] = true;
            break;
        }
        if (mouseClicked) {
            // click a lane to select or unselect it
            int lane = laneAt(mousePos);
            if (lane >= 0) {
                laneSelected[lane] = !laneSelected[lane];
                playSound("lane_select.ogg");
            }

            // click a card to place players in the selected lanes
            for (int i = 0; i < 3; i++) {
                if (!isMouseOverCard(cards[i], mousePos))
                    continue;
                if (!isCardUnlocked(cards[i].type)) {
                    playSound("cannot_buy.ogg");             // locked card
                    continue;
                }
                bool placed = false;
                for (int l = 0; l < NUM_LANES; l++)
                    if (laneSelected[l] && isCardUnlocked(cards[i].type)) {
                        placePlayer(cards[i].type, l);
                        placed = true;
                    }
                if (placed) playSound("player_place.ogg");
            }
        }
        // W / Up = jump, S / Down = duck
        if ((Keys[GLFW_KEY_W] && !KeysProcessed[GLFW_KEY_W]) || (Keys[GLFW_KEY_UP] && !KeysProcessed[GLFW_KEY_UP])) {
            bool jumped = false;
            for (Player& player : players)
                if (laneSelected[player.Lane] && player.CanJumpOrDuck()) {
                    player.JumpTimer = JUMP_TIME;
                    jumped = true;
                }
            if (jumped) playSound("jump.ogg");
            if (Keys[GLFW_KEY_W])  KeysProcessed[GLFW_KEY_W] = true;    // only mark the pressed key
            if (Keys[GLFW_KEY_UP]) KeysProcessed[GLFW_KEY_UP] = true;
        }
        if ((Keys[GLFW_KEY_S] && !KeysProcessed[GLFW_KEY_S]) || (Keys[GLFW_KEY_DOWN] && !KeysProcessed[GLFW_KEY_DOWN])) {
            bool ducked = false;
            for (Player& player : players)
                if (laneSelected[player.Lane] && player.CanJumpOrDuck()) {
                    player.DuckTimer = DUCK_TIME;
                    ducked = true;
                }
            if (ducked) playSound("duck.ogg");
            if (Keys[GLFW_KEY_S])    KeysProcessed[GLFW_KEY_S] = true;
            if (Keys[GLFW_KEY_DOWN]) KeysProcessed[GLFW_KEY_DOWN] = true;
        }

        if (Keys[GLFW_KEY_F1] && !KeysProcessed[GLFW_KEY_F1]) { state = WIN;  KeysProcessed[GLFW_KEY_F1] = true; }
        if (Keys[GLFW_KEY_F2] && !KeysProcessed[GLFW_KEY_F2]) { state = LOSE; KeysProcessed[GLFW_KEY_F2] = true; }
        // cheat keys: C = +10 coins, V = -10 coins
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

const float SHOT_GAP_SAME = 1.5f;   // arrow-arrow or ball-ball
const float SHOT_GAP_MIXED = 2.5f;   // arrow-ball or ball-arrow
bool shotWouldClash(const Enemy& e, float speed) {
    float tNew = (e.Position.x - FIELD_LEFT) / speed;     // time until the new shot reaches the base
    ProjectileKind newKind = (e.Type == EASY) ? ARROW : WIND_CHARGE;
    for (const Projectile& p : projectiles) {
        if (p.FromPlayer || laneOfY(p.Position.y) != e.Lane) continue;
        float tOld = (p.Position.x - FIELD_LEFT) / fabsf(p.Velocity.x);
        float gap = (p.Kind == newKind) ? SHOT_GAP_SAME : SHOT_GAP_MIXED;
        if (fabsf(tNew - tOld) < gap) return true;
    }
    return false;
}

// what happens in each state
void update(float deltaTime)
{
    if (state == CUTSCENE) {
        float before = cutsceneTimer;
        cutsceneTimer += deltaTime;

        if (piecesLanded(cutsceneTimer) > piecesLanded(before))     // clang when a block lands
            playSound("iron_block_land.ogg");
        if (before < VOICE_2_START && cutsceneTimer >= VOICE_2_START) playVoice("cutscene_voice_2.wav");
        if (before < VOICE_3_START && cutsceneTimer >= VOICE_3_START) playVoice("cutscene_voice_3.wav");
        if (cutsceneTimer >= CUTSCENE_LENGTH) {  // cutscene done
            state = PLAYING;
            setMusicVolume(1.0f);
        }
    }
    else if (state == PLAYING) {
        gameTime += deltaTime;
        // spawn enemies unless we are on a break
        if (waveBreakTimer > 0.0f)
            waveBreakTimer -= deltaTime;
        else if (enemiesSpawned < waves[currentWave].enemyCount) {
            spawnTimer -= deltaTime;
            if (spawnTimer <= 0.0f) {
                if (enemiesSpawned == 0)
                    playSound("wave_horn.ogg");              // new wave starts
                spawnEnemy();
                enemiesSpawned++;
                spawnTimer = SPAWN_INTERVAL;
            }
        }

        for (Player& player : players)
            player.UpdateJumpDuck(deltaTime);

        // a player and an enemy that touch both stop
        for (Player& player : players) player.Blocked = false;
        for (Enemy& enemy : enemies)    enemy.Blocked = false;
        for (Player& player : players)
            for (Enemy& enemy : enemies)
                if (isPlayerActive(player) && player.Lane == enemy.Lane && CheckCollision(player, enemy)) { //player is touching enemy and is not at the very end of the lane
                    player.Blocked = true;
                    enemy.Blocked = true;
                }

        // players move right, defense stays
        for (Player& player : players) {
            if (player.Blocked) continue;
            player.Position += player.Velocity * deltaTime;   // moving (except defense obviously)
            if (player.Position.x > SCREEN_W)
                player.Destroyed = true;                      // fully off the screen
        }

        // move the enemies to the left
        for (Enemy& enemy : enemies)
            if (!enemy.Blocked)
                enemy.Position += enemy.Velocity * deltaTime;

        // attack when the timer hits 0
        for (Player& player : players) {
            if (player.Type == DEFENSE) continue;            // defense never attacks
            if (!isPlayerActive(player)) continue;           // moving-off-screen players don't attack
            player.AttackTimer -= deltaTime;
            if (player.AttackTimer > 0.0f) continue;
            player.AttackTimer = PLAYER_ATTACK_COOLDOWN[player.Type];
            if (player.Type == RANGED)
                throwPotion(player);
            else {                                           // melee hits an enemy it touches
                for (Enemy& enemy : enemies)
                    if (!enemy.Destroyed && isPlayerActive(player) && player.Lane == enemy.Lane && CheckCollision(player, enemy)) {
                        enemy.Health -= PLAYER_DAMAGE;
                        playSound(rand() % 2 ? "sword_hit_1.ogg" : "sword_hit_2.ogg");
                        break;                               // one enemy per hit
                    }
            }
        }
        for (Enemy& enemy : enemies) {
            enemy.AttackTimer -= deltaTime;
            if (enemy.AttackTimer > 0.0f) continue;
            if (enemy.Type != HARD) {
                float speed = (enemy.Type == EASY) ? ARROW_SPEED : WIND_CHARGE_SPEED;
                if (shotWouldClash(enemy, speed)) continue;
            }
            enemy.AttackTimer = ENEMY_ATTACK_COOLDOWN[enemy.Type];
            if (enemy.Type == HARD) {                        // ravager hits a player it touches
                for (Player& player : players)
                    if (isPlayerActive(player) && player.Lane == enemy.Lane && CheckCollision(player, enemy)) {
                        player.Health -= ENEMY_DAMAGE[HARD];
                        playSound("ravager_roar.wav");
                        playHurtSound();
                        break;
                    }
            }
            else {
                shootEnemyShot(enemy);                       // easy shoots high, medium low
                playSound(enemy.Type == EASY ? "arrow_shoot.ogg" : "wind_charge.wav");
            }
        }

        // move shots, they hit the first one in the way
        for (Projectile& projectile : projectiles) {
            projectile.Position += projectile.Velocity * deltaTime;
            projectile.Spin += (projectile.Kind == POTION ? -540.0f : 720.0f) * deltaTime;   // spin while flying
            if (projectile.FromPlayer) {
                Enemy* target = nullptr;                     // closest enemy
                for (Enemy& enemy : enemies)
                    if (!enemy.Destroyed && enemy.Lane == laneOfY(projectile.Position.y) && CheckCollision(projectile, enemy))
                        if (target == nullptr || enemy.Position.x < target->Position.x)
                            target = &enemy;
                if (target != nullptr) {
                    target->Health -= projectile.Damage;
                    projectile.Destroyed = true;             // potion breaks on hit
                    spawnSplash(projectile.Position + projectile.Size / 2.0f);
                    playSound("potion_break.wav");
                }
            }
            else {
                Player* target = nullptr;                    // closest player
                for (Player& player : players)
                    if (isPlayerActive(player) && player.Lane == laneOfY(projectile.Position.y) && CheckCollision(projectile, player))
                        if (target == nullptr || player.Position.x > target->Position.x)
                            target = &player;
                if (target != nullptr) {
                    target->Health -= projectile.Damage;
                    projectile.Destroyed = true;
                    playHurtSound();
                }
            }
            // off the screen or reached the base
            if (projectile.Position.x > SCREEN_W || projectile.Position.x + projectile.Size.x < FIELD_LEFT)
                projectile.Destroyed = true;
        }

        // splashes fade out
        for (Particle& particle : particles) {
            particle.Life -= deltaTime;
            particle.Position += particle.Velocity * deltaTime;
            particle.Color.a = particle.Life / SPLASH_LIFE;
        }

        // no health left = destroyed
        for (Player& player : players)
            if (player.Health <= 0) player.Destroyed = true;
        for (Enemy& enemy : enemies)
            if (enemy.Health <= 0 && !enemy.Destroyed) {
                enemy.Destroyed = true;
                dropCollectible(enemy);                      // drop an emerald
                playSound(rand() % 2 ? "enemy_death_1.ogg" : "enemy_death_2.ogg");
            }

        // players pick up emeralds
        for (Collectible& collectible : collectibles)
            for (Player& player : players)
                if (!collectible.Destroyed && player.Lane == collectible.Lane && CheckCollision(player, collectible)) {
                    coins += collectible.Value;
                    playSound("gem_collect.wav");
                    hasCollectedCoins = true;                // ranged and defense can unlock now
                    collectible.Destroyed = true;
                }

        // remove destroyed stuff
        players.erase(std::remove_if(players.begin(), players.end(),
            [](const Player& player) { return player.Destroyed; }
        ), players.end());
        enemies.erase(std::remove_if(enemies.begin(), enemies.end(),
            [](const Enemy& enemy) { return enemy.Destroyed; }
        ), enemies.end());
        projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(),
            [](const Projectile& projectile) { return projectile.Destroyed; }
        ), projectiles.end());
        collectibles.erase(std::remove_if(collectibles.begin(), collectibles.end(),
            [](const Collectible& collectible) { return collectible.Destroyed; }
        ), collectibles.end());
        particles.erase(std::remove_if(particles.begin(), particles.end(),
            [](const Particle& particle) { return particle.Life <= 0.0f; }
        ), particles.end());

        // enemy reached the base, we lose
        for (Enemy& enemy : enemies)
            if (enemy.Position.x <= FIELD_LEFT)
                state = LOSE;

        // next wave after a break, or win after the last one
        if (state == PLAYING && isWaveCompleted()) {
            if (currentWave == NUM_WAVES - 1)
                state = WIN;
            else {
                currentWave++;
                enemiesSpawned = 0;
                waveBreakTimer = WAVE_BREAK;
                spawnTimer = 1.0f;   // first enemy 1 s after the break
            }
        }
    }
}

// render
// animal walking left and right, flipped when going right
void drawWanderingAnimal(unsigned int texture, float centerX, float range, float speed, float w, float h, float t) {
    float x = centerX + range * sinf(t * speed);
    bool walkingRight = cosf(t * speed) > 0.0f;          // direction of movement
    float step = fabsf(sinf(t * speed * 8.0f)) * 2.0f;   // small steps
    drawEllipse(x, FIELD_TOP + 2, w * 0.4f, 4, glm::vec4(0.0f, 0.0f, 0.0f, 0.2f));   // shadow
    drawSprite(texture, x - w / 2, FIELD_TOP - 2 + step, w, h, walkingRight);
}

// tree or plant on the meadow, x is the center
void drawPlant(unsigned int texture, float x, float w, float h) {
    drawSprite(texture, x - w / 2, FIELD_TOP - 4, w, h);
}

// sky, trees, plants and animals above the lanes
void drawScenery(float t) {
    // sky: middle strip of the sun picture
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
    for (int i = 0; i < 8; i++)                                  // grass
        drawPlant(grassTex, 250.0f + i * 135.0f, 22, 22);

    // animals
    drawPlant(pumpkinTex, 980, 32, 32);
    drawWanderingAnimal(sheepTex,         620, 50, 0.25f, 50, 58, t);
    drawWanderingAnimal(babySheepTex,     700, 40, 0.35f, 34, 34, t + 2.0f);
    drawWanderingAnimal(babyMooshroomTex, 1050, 35, 0.3f, 36, 38, t + 4.0f);
}

// meadow, lanes and home base
void drawWorld(float t) {
    drawScenery(t);

    // lanes: grass on top, two rows of dirt under it
    float fieldW = SCREEN_W - FIELD_LEFT;
    float blocksAcross = fieldW / BLOCK;
    int hover = (state == PLAYING) ? laneAt(mousePos) : -1;
    for (int i = 0; i < NUM_LANES; i++) {
        float y = FIELD_BOTTOM + (NUM_LANES - 1 - i) * LANE_H;   // bottom of lane i
        drawTexturedRect(dirtTex, FIELD_LEFT, y, fieldW, 2 * BLOCK, blocksAcross, 2, glm::vec4(1.0f));
        drawTexturedRect(grassBlockTex, FIELD_LEFT, y + 2 * BLOCK, fieldW, BLOCK, blocksAcross, 1, glm::vec4(1.0f));
        if (laneSelected[i]) drawRect(FIELD_LEFT, y, fieldW, LANE_H, glm::vec4(1.0f, 0.835f, 0.29f, 0.35f));
        if (i == hover)      drawRect(FIELD_LEFT, y, fieldW, LANE_H, glm::vec4(1, 1, 1, 0.25f));
    }
    // dirt under the last lane
    drawTexturedRect(dirtTex, FIELD_LEFT, 0, fieldW, FIELD_BOTTOM, blocksAcross, FIELD_BOTTOM / BLOCK, glm::vec4(0.733f, 0.733f, 0.733f, 1.0f));

    // home base: two houses on top of each other
    float houseH = FIELD_LEFT * 1138.0f / 653.0f;   // keep the picture shape
    drawTexturedRect(cobblestoneTex, 0, 0, FIELD_LEFT, FIELD_TOP, FIELD_LEFT / BLOCK, FIELD_TOP / BLOCK, glm::vec4(1.0f));
    drawSprite(houseTex, 0, 0, FIELD_LEFT, houseH);
    drawSprite(houseTex, 0, houseH, FIELD_LEFT, houseH);
    drawRect(FIELD_LEFT - 4, 0, 4, FIELD_TOP, glm::vec4(0.0f, 0.0f, 0.0f, 0.3f));   // shadow next to the lanes
}

// fence gates between the lanes
void drawLaneFence(int lane) {
    float lineY = FIELD_BOTTOM + (NUM_LANES - lane) * LANE_H;   // top of this lane
    float h = 30, w = h * 150.0f / 188.0f;                      // keep the gate shape
    glm::vec4 gatePart(75.0f / 300.0f, 82.0f / 300.0f, 150.0f / 300.0f, 188.0f / 300.0f);
    for (float x = FIELD_LEFT; x < SCREEN_W; x += w)
        drawSpritePart(fenceGateTex, x, lineY - 8, w, h, gatePart);
}

// draw the game, also behind the pause and end menus
void drawGame(float t) {
    drawWorld(t);

    // top lane first so lower lanes are in front
    for (int lane = 0; lane < NUM_LANES; lane++) {
        if (lane > 0) drawLaneFence(lane);
        for (Collectible& collectible : collectibles)
            if (collectible.Lane == lane)
                collectible.Draw(t);
        for (Player& player : players)
            if (player.Lane == lane)
                player.Draw();
        for (Enemy& enemy : enemies)
            if (enemy.Lane == lane)
                enemy.Draw();
    }
    // shots and splashes on top
    for (Projectile& projectile : projectiles)
        projectile.Draw();
    for (Particle& particle : particles) {
        float size = 22.0f + 26.0f * (1.0f - particle.Life / SPLASH_LIFE);   // grows while it fades
        drawSprite(splashTex, particle.Position.x - size / 2, particle.Position.y - size / 2, size, size, false, particle.Color);
    }

    // top bar
    drawTexturedRect(cobblestoneTex, 0, 640, SCREEN_W, 80, SCREEN_W / 40.0f, 2, glm::vec4(0.467f, 0.467f, 0.467f, 1.0f));
    drawRect(0, 637, SCREEN_W, 3, glm::vec4(0.118f, 0.118f, 0.118f, 1.0f));

    // player cards
    for (int i = 0; i < 3; i++) {
        bool unlocked = isCardUnlocked(cards[i].type);
        bool hovered = (state == PLAYING) && isMouseOverCard(cards[i], mousePos);
        drawCard(cards[i], unlocked, hovered);
    }

    // emerald counter
    drawCoinIcon(352, 680, 40);
    drawTextShadow(std::to_string(coins), 380, 667, 38, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

    // wave counter and wave title on breaks
    drawTextShadow("Wave " + std::to_string(currentWave + 1) + " / " + std::to_string(NUM_WAVES), 470, 667, 32, glm::vec4(1.0f, 0.878f, 0.439f, 1.0f));
    if (waveBreakTimer > 0.0f)
        drawTextShadow("Wave " + std::to_string(currentWave + 1), 640, 560, 56, glm::vec4(1.0f, 0.878f, 0.439f, 1.0f), ALIGN_CENTER);

    drawTextShadow("Click lane(s), then a card   W / Up = jump   S / Down = duck", SCREEN_W - 20, 688, 18, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f), ALIGN_RIGHT);
    drawTextShadow("Esc = Pause   F1 / F2 = test Win / Lose   C / V = cheat coins", SCREEN_W - 20, 662, 16, glm::vec4(0.867f, 0.867f, 0.867f, 1.0f), ALIGN_RIGHT);
}

void render() {
    switch (state) {
    case MAIN_MENU:
        drawWorld((float)glfwGetTime());                 // world behind the menu
        drawMenuPanel("TOWER DEFENSE", glm::vec4(1.0f, 0.953f, 0.839f, 1.0f));   // game title
        drawButtons(mainMenuButtons, 3, mousePos);
        break;

    case SOUND_SETTINGS: {
        drawWorld((float)glfwGetTime());
        std::string title = soundMuted ? "Sound: Muted" : "Volume " + std::to_string((int)(soundVolume * 100 + 0.5f)) + "%";
        drawMenuPanel(title, glm::vec4(1.0f, 0.953f, 0.839f, 1.0f));
        soundButtons[2].label = soundMuted ? "Unmute" : "Mute";
        drawButtons(soundButtons, 4, mousePos);
        break;
    }

    case CUTSCENE:
        drawCutscene(cutsceneTimer);   // the story
        break;

    case PLAYING:
        drawGame(gameTime);
        break;

    case PAUSED:
        drawGame(gameTime);                              // frozen game behind the menu
        drawMenuPanel("PAUSED", glm::vec4(1.0f, 0.953f, 0.839f, 1.0f));
        drawButtons(pauseButtons, 3, mousePos);
        break;

    case WIN:
        drawGame(gameTime);
        drawMenuPanel("YOU WIN!", glm::vec4(0.549f, 0.941f, 0.549f, 1.0f));
        drawButtons(endButtons, 2, mousePos);
        break;

    case LOSE:
        drawGame(gameTime);
        drawMenuPanel("YOU LOSE", glm::vec4(1.0f, 0.478f, 0.416f, 1.0f));
        drawButtons(endButtons, 2, mousePos);
        break;
    }
}

// ---- main ----
int main()
{
    srand((unsigned int)time(NULL));   // different random game every time

    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);            // anti-aliasing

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
    initSound();
    playMusic("music.mp3");   // background music on loop
    GameState lastState = state;

    float deltaTime = 0.0f, lastFrame = 0.0f;

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);
        update(deltaTime);

        // win / lose sound once
        if (state != lastState) {
            if (state == WIN)  playSound("win.ogg");
            if (state == LOSE) playSound("lose.ogg");
            lastState = state;
        }

        // clear the click for the next frame
        mouseClicked = false;

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        beginFrame();
        render();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    closeSound();
    cleanupRenderer();
    glfwTerminate();
    return 0;
}
