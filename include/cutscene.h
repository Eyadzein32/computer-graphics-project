// cutscene.h - the animated story before the game (about 18 seconds, Space skips it).
//
// Steve walks out of his house, a Skeleton and a Pillager come to attack the village,
// they talk (speech bubbles), and Steve builds an Iron Golem from 4 Iron Blocks and a
// Carved Pumpkin (the real Minecraft recipe).
//
// Everything depends on ONE number: t = seconds since the cutscene started.
// Each part of the story has a start and end time; progress() turns t into 0..1 for
// that part, and glm::mix(a, b, progress) moves things from a to b (linear interpolation).
#pragma once
#include "renderer.h"
#include "textures.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <string>
#include <vector>
#include <cmath>

const float CUTSCENE_LENGTH = 18.0f;
const float CUT_GROUND = 160.0f;   // y of the ground in the cutscene

// 0 before 'start', 1 after 'end', and goes from 0 to 1 in between
float progress(float t, float start, float end) {
    return glm::clamp((t - start) / (end - start), 0.0f, 1.0f);
}

// how many of the 5 golem pieces have landed at time t (each falls for 0.4 s,
// the first starts at 12 s, then one every 0.5 s) - main.cpp plays a clang for each
int piecesLanded(float t) {
    int landed = 0;
    for (int i = 0; i < 5; i++)
        if (t >= 12.0f + i * 0.5f + 0.4f) landed++;
    return landed;
}

// speech bubble above a character. The text appears letter by letter (typewriter).
// (x, y) = the point of the tail, just above the speaker's head
void drawSpeechBubble(const std::string& name, const std::string& text, float x, float y, float t, float start, float end) {
    if (t < start || t > end) return;
    int letters = (int)((t - start) * 30.0f);                       // 30 letters per second
    std::string shown = text.substr(0, letters);                    // (substr stops at the end of the text)

    float size = 24;
    float w = textWidth(text, size) + 40, h = 74;
    float left = glm::clamp(x - w / 2, 10.0f, 1270.0f - w);         // stay inside the screen
    float bottom = y + 16;
    // border, then the white bubble, then the tail pointing at the speaker
    drawRoundRect(left - 3, bottom - 3, w + 6, h + 6, 16, rgb(0x2A2A2A));
    drawRoundRect(left, bottom, w, h, 14, rgb(0xFFFFFF));
    std::vector<glm::vec2> tail = { {x - 12, bottom + 1}, {x + 12, bottom + 1}, {x, y} };
    drawPolygon(tail, rgb(0xFFFFFF));
    drawText(name, left + 18, bottom + h - 24, 16, rgb(0x8A5A2B));  // who is talking
    drawText(shown, left + 20, bottom + 14, size, rgb(0x202020));
}

// the scene behind the characters: sky, trees, Steve's house, grass and dirt
void drawCutsceneBackground() {
    // sky: the middle of the sun picture (cut to the screen's shape so the sun stays square)
    drawSpritePart(skyTex, 0, 0, 1280, 720, glm::vec4(0.0f, 0.22f, 1.0f, 0.5625f));
    // trees and flowers standing on the ground
    drawSprite(poplarYellowTex, 460, CUT_GROUND - 6, 160, 182);
    drawSprite(poplarRedTex, 1100, CUT_GROUND - 6, 170, 194);
    drawSprite(azaleaTex, 880, CUT_GROUND - 6, 150, 152);
    drawSprite(roseBushTex, 470, CUT_GROUND - 4, 40, 60);
    drawSprite(poppyTex, 640, CUT_GROUND - 4, 40, 40);
    drawSprite(bushTex, 1000, CUT_GROUND - 4, 70, 70);

    // Steve's house. The picture is lying on its side (roof on the left),
    // so we rotate it -90 degrees around its centre to stand it up.
    float houseW = 400, houseH = 230;                      // size after standing it up
    glm::mat4 house = glm::translate(glm::mat4(1.0f), glm::vec3(20 + houseW / 2, CUT_GROUND - 4 + houseH / 2, 0.0f));
    house = glm::rotate(house, glm::radians(-90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    drawSprite(house, houseTex, -houseH / 2, -houseW / 2, houseH, houseW);   // (w and h swap when rotated)

    // ground: one row of grass blocks on top of one row of dirt (80 px blocks)
    drawTexturedRect(grassBlockTex, 0, 80, 1280, 80, 16, 1, glm::vec4(1.0f));
    drawTexturedRect(dirtTex, 0, 0, 1280, 80, 16, 1, glm::vec4(1.0f));
}

// draws the whole cutscene at time t
void drawCutscene(float t) {
    // camera: slowly zooms in on the characters while they talk, then back out
    // to watch the golem being built (view matrix, like the Camera chapter but in 2D)
    float zoom = 1.0f + 0.12f * progress(t, 4.5f, 6.0f) - 0.12f * progress(t, 11.0f, 12.0f);
    glm::vec3 focus(700.0f, 300.0f, 0.0f);
    glm::mat4 view = glm::translate(glm::mat4(1.0f), focus);
    view = glm::scale(view, glm::vec3(zoom, zoom, 1.0f));
    view = glm::translate(view, -focus);
    setCamera(view);

    drawCutsceneBackground();

    // ---- Steve walks out of his door (0 - 2.5 s), with small steps
    float walk = progress(t, 0.0f, 2.5f);
    float steveX = glm::mix(200.0f, 430.0f, walk);
    float steveStep = (walk > 0.0f && walk < 1.0f) ? fabsf(sinf(t * 10.0f)) * 5.0f : 0.0f;
    drawEllipse(steveX, CUT_GROUND, 40, 8, rgb(0x000000, 0.25f));
    drawSprite(steveFrontTex, steveX - 42, CUT_GROUND + steveStep, 84, 190);

    // ---- the Skeleton and the Pillager walk in from the right (2.5 - 4.5 s)
    float come = progress(t, 2.5f, 4.5f);
    float enemyStep = (come > 0.0f && come < 1.0f) ? fabsf(sinf(t * 9.0f)) * 5.0f : 0.0f;
    float skeletonX = glm::mix(1400.0f, 900.0f, come);
    float pillagerX = glm::mix(1550.0f, 1070.0f, come);
    drawEllipse(skeletonX, CUT_GROUND, 45, 8, rgb(0x000000, 0.25f));
    drawEllipse(pillagerX, CUT_GROUND, 45, 8, rgb(0x000000, 0.25f));
    drawSprite(skeletonFrontTex, skeletonX - 58, CUT_GROUND + enemyStep, 116, 190);
    drawSprite(pillagerTex, pillagerX - 58, CUT_GROUND + enemyStep, 115, 200);

    // ---- "!?" pops up above Steve when he sees them (3 - 5 s): grows, then wobbles
    if (t > 3.0f && t < 5.0f) {
        float pop = progress(t, 3.0f, 3.3f);
        float wobble = 10.0f * sinf(t * 12.0f);                     // degrees
        glm::mat4 mark = glm::translate(glm::mat4(1.0f), glm::vec3(steveX, CUT_GROUND + 230, 0.0f));
        mark = glm::rotate(mark, glm::radians(wobble), glm::vec3(0.0f, 0.0f, 1.0f));
        mark = glm::scale(mark, glm::vec3(pop, pop, 1.0f));
        drawSprite(mark, surpriseTex, -40, -40, 80, 80);
    }

    // ---- the Iron Golem is built (12 - 14.5 s): 4 Iron Blocks fall into a T, then the pumpkin.
    //      each piece falls from above the screen to its place in 0.4 s
    float golemX = 720.0f, block = 56.0f;
    glm::vec2 piecePlace[5] = {
        { golemX,         CUT_GROUND },                 // legs (bottom block)
        { golemX - block, CUT_GROUND + block },         // left arm
        { golemX,         CUT_GROUND + block },         // body
        { golemX + block, CUT_GROUND + block },         // right arm
        { golemX,         CUT_GROUND + 2 * block }      // head = Carved Pumpkin
    };
    bool golemDone = t > 14.6f;
    if (!golemDone) {
        for (int i = 0; i < 5; i++) {
            float start = 12.0f + i * 0.5f;
            if (t < start) continue;                             // this piece has not started falling
            float fall = progress(t, start, start + 0.4f);
            float y = glm::mix(760.0f, piecePlace[i].y, fall * fall);   // fall*fall = speeds up like gravity
            unsigned int tex = (i == 4) ? carvedPumpkinTex : ironBlockTex;
            drawSprite(tex, piecePlace[i].x - block / 2, y, block, block);
        }
    }
    else {
        // the blocks became an Iron Golem (the picture already looks right, at the enemies)
        drawEllipse(golemX, CUT_GROUND, 50, 9, rgb(0x000000, 0.25f));
        drawSprite(ironGolemTex, golemX - 48, CUT_GROUND, 96, 180);
    }
    // white flash when the golem comes alive (14.5 - 15.3 s)
    if (t > 14.5f && t < 15.3f)
        drawRect(0, 0, 1280, 720, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f - progress(t, 14.5f, 15.3f)));

    // ---- dialogue
    float headY = CUT_GROUND + 205;
    drawSpeechBubble("Skeleton", "This village is ours now, Steve!", skeletonX, headY, t, 5.0f, 7.5f);
    drawSpeechBubble("Pillager", "The raid starts NOW!", pillagerX, headY + 10, t, 7.5f, 9.5f);
    drawSpeechBubble("Steve", "Not today... I'll build some help!", steveX, headY, t, 9.5f, 12.0f);
    drawSpeechBubble("Steve", "Golem, defend the village!", steveX, headY, t, 15.3f, 17.2f);

    // everything after this is not zoomed by the camera
    setCamera(glm::mat4(1.0f));

    // fade to black at the end, then the game starts
    if (t > 17.0f)
        drawRect(0, 0, 1280, 720, glm::vec4(0.0f, 0.0f, 0.0f, progress(t, 17.0f, 18.0f)));
    drawTextShadow("Press SPACE to skip", 1260, 20, 20, rgb(0xFFFFFF), ALIGN_RIGHT);
}
