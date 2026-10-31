// main.cpp - window, game loop, input and the game states.
//
// Coordinate system: 1280 x 720, origin bottom-left, y goes UP
// (set by the orthographic projection in renderer.h).
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "renderer.h"
#include "menus.h"
#include "cards.h"
#include "players.h"

const int SCREEN_W = 1280;
const int SCREEN_H = 720;

// ---------------------------------------------------------------- input
// filled by the GLFW callbacks below (same idea as the callbacks in the labs)
glm::vec2 mousePos(0.0f, 0.0f);            // mouse position in our 1280x720 coordinates
bool mouseClicked = false;                 // true only in the frame the left button was pressed
bool keyPressed[GLFW_KEY_LAST + 1] = {};   // true only in the frame a key was pressed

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
    // we use a callback (not glfwGetKey) so one key press counts only ONCE,
    // otherwise holding Esc would pause/unpause every frame
    if (key >= 0 && key <= GLFW_KEY_LAST && action == GLFW_PRESS)
        keyPressed[key] = true;
}

// ---------------------------------------------------------------- game states
// The game is always in exactly ONE of these states. update() and render()
// check the state and only run the code for that screen.
enum GameState { MAIN_MENU, CUTSCENE, PLAYING, PAUSED, WIN, LOSE };
static GameState state = MAIN_MENU;

static float gameTime = 0.0f;       // only increases while PLAYING (so pause freezes animations)
static float cutsceneTimer = 0.0f;  // seconds since the cutscene started
static const float CUTSCENE_LENGTH = 3.0f;   // placeholder length, the real cutscene comes later

// menu buttons: x, y (bottom-left), width, height, label
static Button mainMenuButtons[] = {
    { 510, 300, 260, 56, "Start" },
    { 510, 220, 260, 56, "Exit" }
};
static Button pauseButtons[] = {
    { 510, 390, 260, 56, "Continue" },
    { 510, 310, 260, 56, "Restart" },
    { 510, 230, 260, 56, "Main Menu" }
};
static Button endButtons[] = {       // used by both the Win and the Lose menu
    { 510, 350, 260, 56, "Restart" },
    { 510, 270, 260, 56, "Main Menu" }
};

// ---------------------------------------------------------------- playfield (lanes)
static const int NUM_LANES = 4;
static const float LANE_H = 125, FIELD_BOTTOM = 20, FIELD_LEFT = 150;
static bool laneSelected[NUM_LANES] = {};

// y of the ground inside a lane (where the characters' feet are)
float laneGroundY(int lane) {
    return FIELD_BOTTOM + (NUM_LANES - 1 - lane) * LANE_H + 18;
}

int laneAt(glm::vec2 p) {
    if (p.x < FIELD_LEFT || p.x > SCREEN_W || p.y < FIELD_BOTTOM || p.y > FIELD_BOTTOM + NUM_LANES * LANE_H) return -1;
    return NUM_LANES - 1 - (int)((p.y - FIELD_BOTTOM) / LANE_H);   // lane 0 = top
}

// ---------------------------------------------------------------- coins + player cards
static int coins = START_COINS;
static bool hasCollectedCoins = false;   // true after the first coin is collected from an enemy
static int selectedCard = -1;            // which card is selected (-1 = none)

// the 3 cards in the top bar: x, y, width, height, type, name
static Card cards[3] = {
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
static std::vector<Player> players;
const float PLAYER_START_X = FIELD_LEFT + 30;   // players appear at the left end of the lane
const float PLAYER_END_X = SCREEN_W - 30;       // and stop when they reach the right end

// buys a player of this type and puts it at the left end of the lane
void placePlayer(PlayerType type, int lane) {
    coins -= PLAYER_COST[type];
    Player p;
    p.type = type;
    p.lane = lane;
    p.x = PLAYER_START_X;
    p.maxHp = PLAYER_MAX_HP[type];
    p.hp = p.maxHp;
    players.push_back(p);
}

// puts everything back to how a new game starts (used by Start and Restart).
// Add to this function every time we add something to the game (coins, players, enemies...).
void resetGame() {
    for (int i = 0; i < NUM_LANES; i++) laneSelected[i] = false;
    gameTime = 0.0f;
    coins = START_COINS;
    hasCollectedCoins = false;
    selectedCard = -1;
    players.clear();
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
        if (keyPressed[GLFW_KEY_SPACE])                                // skip the cutscene
            state = PLAYING;
        break;

    case PLAYING:
        if (keyPressed[GLFW_KEY_ESCAPE]) {                             // pause
            state = PAUSED;
            break;
        }
        if (mouseClicked) {
            // ---- clicked a card? (locked cards ignore the mouse completely)
            for (int i = 0; i < 3; i++) {
                if (!isMouseOverCard(cards[i], mousePos) || !isCardUnlocked(cards[i].type))
                    continue;
                bool anyLaneSelected = false;
                for (int l = 0; l < NUM_LANES; l++)
                    if (laneSelected[l]) anyLaneSelected = true;

                if (anyLaneSelected) {
                    // lanes chosen first -> place one player in every selected lane we can afford
                    for (int l = 0; l < NUM_LANES; l++)
                        if (laneSelected[l] && isCardUnlocked(cards[i].type))
                            placePlayer(cards[i].type, l);
                    selectedCard = -1;
                }
                else {
                    // no lane chosen yet -> select the card, the next lane click places it
                    if (selectedCard == i) selectedCard = -1;
                    else selectedCard = i;
                }
            }

            // ---- clicked a lane?
            int lane = laneAt(mousePos);
            if (lane >= 0) {
                if (selectedCard != -1) {
                    // card chosen first -> place the player in the clicked lane
                    placePlayer(cards[selectedCard].type, lane);
                    selectedCard = -1;
                }
                else {
                    laneSelected[lane] = !laneSelected[lane];   // click toggles lane selection
                }
            }
        }
        // TEMPORARY test keys until the waves exist: F1 = win, F2 = lose
        if (keyPressed[GLFW_KEY_F1]) state = WIN;
        if (keyPressed[GLFW_KEY_F2]) state = LOSE;
        // TEMPORARY test keys until enemies drop coins: C = collect 10 coins, V = spend 10 coins
        if (keyPressed[GLFW_KEY_C]) { coins += 10; hasCollectedCoins = true; }
        if (keyPressed[GLFW_KEY_V] && coins >= 10) coins -= 10;
        break;

    case PAUSED:
        if (keyPressed[GLFW_KEY_ESCAPE] || isClicked(pauseButtons[0], mousePos, mouseClicked))
            state = PLAYING;                                           // Continue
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
        // if coins dropped below the cost of the selected card, it locks again -> deselect it
        if (selectedCard != -1 && !isCardUnlocked(cards[selectedCard].type))
            selectedCard = -1;
        // move the players to the right (Defense players never move)
        for (size_t i = 0; i < players.size(); i++) {
            if (players[i].type == DEFENSE) continue;
            players[i].x += PLAYER_SPEED * deltaTime;
            if (players[i].x > PLAYER_END_X) players[i].x = PLAYER_END_X;   // reached the right end
        }
        // later: enemies, attacks, waves ...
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
        drawTexturedRect(sandTexture, FIELD_LEFT, y, SCREEN_W - FIELD_LEFT, LANE_H, 9, 0.8f, c);
        if (laneSelected[i]) drawRect(FIELD_LEFT, y, SCREEN_W - FIELD_LEFT, LANE_H, rgb(0xFFD54A, 0.35f));
        if (i == hover)      drawRect(FIELD_LEFT, y, SCREEN_W - FIELD_LEFT, LANE_H, glm::vec4(1, 1, 1, 0.25f));
        drawRect(FIELD_LEFT, y, SCREEN_W - FIELD_LEFT, 3, rgb(0x8A6A3A));
    }
    // home base placeholder (textured stone)
    drawTexturedRect(stoneTexture, 0, FIELD_BOTTOM, FIELD_LEFT, NUM_LANES * LANE_H, 1.2f, 4, rgb(0xC9A46A));

    // players: draw the top lane first so lower lanes are drawn in front of it
    for (int lane = 0; lane < NUM_LANES; lane++)
        for (size_t i = 0; i < players.size(); i++)
            if (players[i].lane == lane)
                drawPlayer(players[i], laneGroundY(lane));

    // UI bar at the top
    drawTexturedRect(papyrusTexture, 0, 640, SCREEN_W, 80, 6, 0.4f, rgb(0xE8D9B0));

    // player cards (hover only counts while playing, not behind a menu)
    for (int i = 0; i < 3; i++) {
        bool unlocked = isCardUnlocked(cards[i].type);
        bool hovered = (state == PLAYING) && isMouseOverCard(cards[i], mousePos);
        drawCard(cards[i], unlocked, hovered, selectedCard == i);
    }

    // coin counter
    drawCoinIcon(355, 680, 20);
    drawTextShadow(std::to_string(coins), 385, 667, 38, rgb(0x5A3A14));

    drawText("Select lane(s) + click a card, or click a card + a lane", SCREEN_W - 20, 688, 18, rgb(0x5A3A20), ALIGN_RIGHT);
    drawText("Esc = Pause   F1 / F2 = test Win / Lose   C / V = test +10 / -10 coins", SCREEN_W - 20, 662, 16, rgb(0x5A3A20), ALIGN_RIGHT);
}

void render() {
    switch (state) {
    case MAIN_MENU:
        drawGradientRect(0, 0, SCREEN_W, SCREEN_H, rgb(0xE9B872), rgb(0x2E5C8A));
        drawTexturedRect(sandTexture, 0, 0, SCREEN_W, 160, 8, 1, rgb(0xD9B877));   // ground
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
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GL_FALSE);   // fixed window size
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
        if (deltaTime > 0.05f) deltaTime = 0.05f;   // avoid a huge jump (e.g. while dragging the window)

        processInput(window);
        update(deltaTime);

        // the clicks / key presses of this frame are used, clear them for the next frame
        mouseClicked = false;
        for (int k = 0; k <= GLFW_KEY_LAST; k++) keyPressed[k] = false;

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
