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

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "renderer.h"
#include "menus.h"
#include "cards.h"
#include "players.h"
#include "enemies.h"
#include "game_object.h"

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
Button mainMenuButtons[] = {
    { 510, 300, 260, 56, "Start" },
    { 510, 220, 260, 56, "Exit" }
};
Button pauseButtons[] = {
    { 510, 390, 260, 56, "Continue" },
    { 510, 310, 260, 56, "Restart" },
    { 510, 230, 260, 56, "Main Menu" }
};
Button endButtons[] = {       // used by both the Win and the Lose menu
    { 510, 350, 260, 56, "Restart" },
    { 510, 270, 260, 56, "Main Menu" }
};

// ---------------------------------------------------------------- playfield (lanes)
const int NUM_LANES = 4;
const float LANE_H = 125, FIELD_BOTTOM = 20, FIELD_LEFT = 150;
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
float spawnTimer = 0.0f;
const float SPAWN_INTERVAL = 6.0f;   // TEMPORARY: one enemy every 6 s until the waves are made (Step 6)

// creates an enemy of a random type in a random lane at the right edge
void spawnEnemy() {
    EnemyType type = (EnemyType)(rand() % 3);   // 0, 1 or 2 -> EASY, MEDIUM or HARD
    int lane = rand() % NUM_LANES;              // random lane 0..3
    glm::vec2 pos(ENEMY_START_X - ENEMY_SIZE.x, laneGroundY(lane));
    enemies.push_back(Enemy(type, lane, pos));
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
    spawnTimer = SPAWN_INTERVAL - 1.0f;   // the first enemy comes after 1 second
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
        spawnTimer += deltaTime;
        if (spawnTimer >= SPAWN_INTERVAL) {
            spawnTimer = 0.0f;
            spawnEnemy();
        }

        // 2) find who is blocked: a player and an enemy that collide BOTH stop.
        //    (we check everything first, then move, so nobody gets a head start)
        std::vector<bool> playerBlocked(players.size(), false);
        std::vector<bool> enemyBlocked(enemies.size(), false);
        for (size_t i = 0; i < players.size(); i++)
            for (size_t j = 0; j < enemies.size(); j++)
                if (CheckCollision(players[i], enemies[j])) {
                    playerBlocked[i] = true;
                    enemyBlocked[j] = true;
                }

        // 3) move the players to the right (Defense players never move)
        for (size_t i = 0; i < players.size(); i++) {
            if (playerBlocked[i]) continue;
            players[i].Position += players[i].Velocity * deltaTime;   // Defense has Velocity (0, 0)
            if (players[i].Position.x + players[i].Size.x > PLAYER_END_X)
                players[i].Position.x = PLAYER_END_X - players[i].Size.x;   // reached the right end
        }

        // 4) move the enemies to the left
        for (size_t j = 0; j < enemies.size(); j++) {
            if (enemyBlocked[j]) continue;
            enemies[j].Position += enemies[j].Velocity * deltaTime;   // Velocity.x is negative (walks left)
        }

        // 5) an enemy reached the home base -> we lose (update() does nothing in LOSE,
        //    so everything in the scene stops)
        for (size_t j = 0; j < enemies.size(); j++)
            if (enemies[j].Position.x <= FIELD_LEFT)
                state = LOSE;
        // later: attacks, damage, waves ...
    }
    // PAUSED / WIN / LOSE / MAIN_MENU: nothing moves, so the game stays frozen
}

// ---------------------------------------------------------------- render
// draws the playfield (used by PLAYING and drawn frozen behind PAUSED / WIN / LOSE)
void drawGame(float t) {
    // sky gradient
    drawGradientRect(0, 0, SCREEN_W, SCREEN_H, rgb(0xF6C27A), rgb(0x6FA8DC));
    // lanes (textured sand); hover highlight only while actually playing
    int hover = (state == PLAYING) ? laneAt(mousePos) : -1;
    for (int i = 0; i < NUM_LANES; i++) {
        float y = FIELD_BOTTOM + (NUM_LANES - 1 - i) * LANE_H;
        glm::vec4 c = (i % 2) ? rgb(0xE3C48A) : rgb(0xD9B877);
        drawRect(FIELD_LEFT, y, SCREEN_W - FIELD_LEFT, LANE_H, c);   // (ground texture asset added later)
        if (laneSelected[i]) drawRect(FIELD_LEFT, y, SCREEN_W - FIELD_LEFT, LANE_H, rgb(0xFFD54A, 0.35f));
        if (i == hover)      drawRect(FIELD_LEFT, y, SCREEN_W - FIELD_LEFT, LANE_H, glm::vec4(1, 1, 1, 0.25f));
        drawRect(FIELD_LEFT, y, SCREEN_W - FIELD_LEFT, 3, rgb(0x8A6A3A));
    }
    // home base placeholder (textured stone)
    drawRect(0, FIELD_BOTTOM, FIELD_LEFT, NUM_LANES * LANE_H, rgb(0x9C7A4C));   // (home base model added later)

    // characters: draw the top lane first so lower lanes are drawn in front of it
    for (int lane = 0; lane < NUM_LANES; lane++) {
        for (size_t i = 0; i < players.size(); i++)
            if (players[i].Lane == lane)
                players[i].Draw();
        for (size_t j = 0; j < enemies.size(); j++)
            if (enemies[j].Lane == lane)
                enemies[j].Draw();
    }

    // UI bar at the top
    drawRect(0, 640, SCREEN_W, 80, rgb(0xE8D9B0));

    // player cards (hover only counts while playing, not behind a menu)
    for (int i = 0; i < 3; i++) {
        bool unlocked = isCardUnlocked(cards[i].type);
        bool hovered = (state == PLAYING) && isMouseOverCard(cards[i], mousePos);
        drawCard(cards[i], unlocked, hovered);
    }

    // coin counter
    drawCoinIcon(355, 680, 20);
    drawTextShadow(std::to_string(coins), 385, 667, 38, rgb(0x5A3A14));

    drawText("Click lane(s) to select them, then click a card", SCREEN_W - 20, 688, 18, rgb(0x5A3A20), ALIGN_RIGHT);
    drawText("Esc = Pause   F1 / F2 = test Win / Lose   C / V = test +10 / -10 coins", SCREEN_W - 20, 662, 16, rgb(0x5A3A20), ALIGN_RIGHT);
}

void render() {
    switch (state) {
    case MAIN_MENU:
        drawGradientRect(0, 0, SCREEN_W, SCREEN_H, rgb(0xE9B872), rgb(0x2E5C8A));
        drawRect(0, 0, SCREEN_W, 160, rgb(0xD9B877));   // ground
        drawTextShadow("TOWER DEFENSE", 640, 500, 72, rgb(0xFFF3D6), ALIGN_CENTER); // title (theme later)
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
