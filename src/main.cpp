// main.cpp - project setup / starting point.
// Opens a 1280x720 OpenGL 3.3 core window, sets up the 2D renderer and input,
// and runs the main loop. Replace the demo drawing in render() with the game.
//
// Coordinate system: logical 1280 x 720, origin bottom-left, y goes UP
// (the window can be resized; the picture is letterboxed to keep 16:9).
#include "gl_includes.h"
#include "renderer.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <string>

static const int SCREEN_W = 1280;
static const int SCREEN_H = 720;

// ---------------------------------------------------------------- input state
struct Input {
    glm::vec2 mouse;            // mouse position in logical coordinates
    bool leftClicked = false;   // true for one frame after a left click
    bool keyPressed[GLFW_KEY_LAST + 1] = {};   // true for one frame after a key press
} input;

static int vpX = 0, vpY = 0, vpW = SCREEN_W, vpH = SCREEN_H;   // letterboxed viewport

static void framebufferSizeCallback(GLFWwindow*, int w, int h) {
    // keep 16:9: fit the largest 1280x720-shaped area inside the window
    float s = fminf((float)w / SCREEN_W, (float)h / SCREEN_H);
    vpW = (int)(SCREEN_W * s); vpH = (int)(SCREEN_H * s);
    vpX = (w - vpW) / 2;       vpY = (h - vpH) / 2;
}
static void cursorPosCallback(GLFWwindow* win, double x, double y) {
    // window pixels (y down) -> logical coordinates (y up)
    int ww, wh, fw, fh;
    glfwGetWindowSize(win, &ww, &wh);
    glfwGetFramebufferSize(win, &fw, &fh);
    float px = (float)x * fw / (ww ? ww : 1), py = (float)y * fh / (wh ? wh : 1);
    input.mouse.x = (px - vpX) * SCREEN_W / vpW;
    input.mouse.y = SCREEN_H - (py - (fh - vpY - vpH)) * SCREEN_H / vpH;
}
static void mouseButtonCallback(GLFWwindow*, int button, int action, int) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) input.leftClicked = true;
}
static void keyCallback(GLFWwindow*, int key, int, int action, int) {
    if (key >= 0 && key <= GLFW_KEY_LAST && action == GLFW_PRESS) input.keyPressed[key] = true;
}

// ---------------------------------------------------------------- demo scene
// Everything below is just a test that the setup works. Delete / replace it.
static const int NUM_LANES = 5;
static const float LANE_H = 100, FIELD_BOTTOM = 20, FIELD_LEFT = 150;
static bool laneSelected[NUM_LANES] = {};

static int laneAt(glm::vec2 p) {
    if (p.x < FIELD_LEFT || p.x > SCREEN_W || p.y < FIELD_BOTTOM || p.y > FIELD_BOTTOM + NUM_LANES * LANE_H) return -1;
    return NUM_LANES - 1 - (int)((p.y - FIELD_BOTTOM) / LANE_H);   // lane 0 = top
}

static void update(float dt, GLFWwindow* window) {
    (void)dt;
    if (input.keyPressed[GLFW_KEY_ESCAPE]) glfwSetWindowShouldClose(window, 1);
    if (input.leftClicked) {
        int l = laneAt(input.mouse);
        if (l >= 0) laneSelected[l] = !laneSelected[l];   // click toggles lane selection
    }
}

static void render(float t) {
    // sky gradient
    drawGradientRect(0, 0, SCREEN_W, SCREEN_H, rgb(0xF6C27A), rgb(0x6FA8DC));
    // lanes (textured sand), hovered lane highlighted, selected lanes gold
    int hover = laneAt(input.mouse);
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

    // Transformations demo (hierarchical model): an arm rotating at the shoulder,
    // with a blade attached to the hand that rotates relative to the arm.
    glm::mat4 shoulder = glm::translate(glm::mat4(1.0f), glm::vec3(700.0f, 290.0f, 0.0f));
    shoulder = glm::rotate(shoulder, sinf(t * 3) * 0.8f, glm::vec3(0.0f, 0.0f, 1.0f));
    drawRect(shoulder, -5, -40, 10, 40, rgb(0xB5764A));          // arm (hangs down from the shoulder)
    glm::mat4 hand = glm::translate(shoulder, glm::vec3(0.0f, -40.0f, 0.0f));
    hand = glm::rotate(hand, -0.5f, glm::vec3(0.0f, 0.0f, 1.0f));
    drawRect(hand, -2, -45, 4, 45, rgb(0xC0C0C8));               // blade
    drawCircle(700, 290, 9, rgb(0x5A3A20));                       // shoulder joint

    // UI bar + text
    drawTexturedRect(papyrusTexture, 0, 640, SCREEN_W, 80, 6, 0.4f, rgb(0xE8D9B0));
    drawTextShadow("Setup OK - OpenGL " + std::string((const char*)glGetString(GL_VERSION)).substr(0, 3), 20, 670, 30, rgb(0x3A2410));
    drawText("Hover / click lanes to test input. Esc quits.", SCREEN_W - 20, 672, 20, rgb(0x5A3A20), ALIGN_RIGHT);
}

// ---------------------------------------------------------------- main
int main() {
    srand((unsigned)time(nullptr));
    if (!glfwInit()) { fprintf(stderr, "Failed to init GLFW\n"); return -1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    glfwWindowHint(GLFW_SAMPLES, 4);   // anti-aliasing

    GLFWwindow* window = glfwCreateWindow(SCREEN_W, SCREEN_H, "Computer Graphics Project", nullptr, nullptr);
    if (!window) { fprintf(stderr, "Failed to create window\n"); glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);   // vsync

    if (!gorLoadGL()) { fprintf(stderr, "Failed to load OpenGL (GLAD)\n"); return -1; }

    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetKeyCallback(window, keyCallback);
    int fw, fh; glfwGetFramebufferSize(window, &fw, &fh);
    framebufferSizeCallback(window, fw, fh);
    glEnable(GL_MULTISAMPLE);

    initRenderer((float)SCREEN_W, (float)SCREEN_H);

    double last = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        float dt = (float)fmin(now - last, 0.05);   // clamp big frame spikes
        last = now;

        update(dt, window);
        input.leftClicked = false;
        for (int k = 0; k <= GLFW_KEY_LAST; k++) input.keyPressed[k] = false;

        glViewport(0, 0, fw, fh);
        glfwGetFramebufferSize(window, &fw, &fh);
        glClearColor(0, 0, 0, 1);              // black letterbox bars
        glClear(GL_COLOR_BUFFER_BIT);
        glViewport(vpX, vpY, vpW, vpH);

        beginFrame();
        render((float)now);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    glfwTerminate();
    return 0;
}
