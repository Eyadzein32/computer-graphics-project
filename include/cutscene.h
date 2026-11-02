// cutscene.h - the story before the game, space skips it
#ifndef CUTSCENE_H
#define CUTSCENE_H
#include "renderer.h"
#include "textures.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <string>
#include <vector>
#include <cmath>

const float CUTSCENE_LENGTH = 18.0f;
const float CUT_GROUND = 160.0f;   // ground y

// 0 before start, 1 after end
float progress(float t, float start, float end) {
    return glm::clamp((t - start) / (end - start), 0.0f, 1.0f);
}

// voice line start times
const float VOICE_2_START = 5.0f;
const float VOICE_3_START = 9.75f;

// golem pieces landed so far
int piecesLanded(float t) {
    int landed = 0;
    for (int i = 0; i < 5; i++)
        if (t >= 12.0f + i * 0.5f + 0.4f) landed++;
    return landed;
}

// speech bubble with typewriter text
void drawSpeechBubble(const std::string& name, const std::string& text, float x, float y, float t, float start, float end) {
    if (t < start || t > end) return;
    int letters = (int)((t - start) * 30.0f);                       // 30 letters per second
    std::string shown = text.substr(0, letters);

    float size = 24;
    float w = textWidth(text, size) + 40, h = 74;
    float left = glm::clamp(x - w / 2, 10.0f, 1270.0f - w);         // stay on screen
    float bottom = y + 16;
    // border, bubble, tail
    drawRoundRect(left - 3, bottom - 3, w + 6, h + 6, 16, glm::vec4(0.165f, 0.165f, 0.165f, 1.0f));
    drawRoundRect(left, bottom, w, h, 14, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
    // tail: a small square turned 45 degrees, half of it is inside the bubble
    glm::mat4 tail = glm::translate(glm::mat4(1.0f), glm::vec3(x, bottom, 0.0f));
    tail = glm::rotate(tail, glm::radians(45.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    drawRect(tail, -11.3f, -11.3f, 22.6f, 22.6f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
    drawText(name, left + 18, bottom + h - 24, 16, glm::vec4(0.541f, 0.353f, 0.169f, 1.0f));  // name
    drawText(shown, left + 20, bottom + 14, size, glm::vec4(0.125f, 0.125f, 0.125f, 1.0f));
}

// sky, trees, house and ground
void drawCutsceneBackground() {
    // sky
    drawSpritePart(skyTex, 0, 0, 1280, 720, glm::vec4(0.0f, 0.22f, 1.0f, 0.5625f));
    // trees and flowers
    drawSprite(poplarYellowTex, 460, CUT_GROUND - 6, 160, 182);
    drawSprite(poplarRedTex, 1100, CUT_GROUND - 6, 170, 194);
    drawSprite(azaleaTex, 880, CUT_GROUND - 6, 150, 152);
    drawSprite(roseBushTex, 470, CUT_GROUND - 4, 40, 60);
    drawSprite(poppyTex, 640, CUT_GROUND - 4, 40, 40);
    drawSprite(bushTex, 1000, CUT_GROUND - 4, 70, 70);

    // house picture is sideways so rotate it
    float houseW = 400, houseH = 230;
    glm::mat4 house = glm::translate(glm::mat4(1.0f), glm::vec3(20 + houseW / 2, CUT_GROUND - 4 + houseH / 2, 0.0f));
    house = glm::rotate(house, glm::radians(-90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    drawSprite(house, houseTex, -houseH / 2, -houseW / 2, houseH, houseW);

    // grass row on top of dirt row
    drawTexturedRect(grassBlockTex, 0, 80, 1280, 80, 16, 1, glm::vec4(1.0f));
    drawTexturedRect(dirtTex, 0, 0, 1280, 80, 16, 1, glm::vec4(1.0f));
}

// whole cutscene at time t
void drawCutscene(float t) {
    // camera zooms in while they talk then out
    float zoom = 1.0f + 0.12f * progress(t, 4.5f, 6.0f) - 0.12f * progress(t, 11.0f, 12.0f);
    glm::vec3 focus(700.0f, 300.0f, 0.0f);
    glm::mat4 view = glm::translate(glm::mat4(1.0f), focus);
    view = glm::scale(view, glm::vec3(zoom, zoom, 1.0f));
    view = glm::translate(view, -focus);
    setCamera(view);

    drawCutsceneBackground();

    // ---- steve walks out ----
    float walk = progress(t, 0.0f, 2.5f);
    float steveX = glm::mix(200.0f, 430.0f, walk);
    float steveStep = (walk > 0.0f && walk < 1.0f) ? fabsf(sinf(t * 10.0f)) * 5.0f : 0.0f;
    drawEllipse(steveX, CUT_GROUND, 40, 8, glm::vec4(0.0f, 0.0f, 0.0f, 0.25f));
    drawSprite(steveFrontTex, steveX - 42, CUT_GROUND + steveStep, 84, 190);

    // ---- enemies walk in ----
    float come = progress(t, 2.5f, 4.5f);
    float enemyStep = (come > 0.0f && come < 1.0f) ? fabsf(sinf(t * 9.0f)) * 5.0f : 0.0f;
    float skeletonX = glm::mix(1400.0f, 900.0f, come);
    float pillagerX = glm::mix(1550.0f, 1070.0f, come);
    drawEllipse(skeletonX, CUT_GROUND, 45, 8, glm::vec4(0.0f, 0.0f, 0.0f, 0.25f));
    drawEllipse(pillagerX, CUT_GROUND, 45, 8, glm::vec4(0.0f, 0.0f, 0.0f, 0.25f));
    drawSprite(skeletonFrontTex, skeletonX - 58, CUT_GROUND + enemyStep, 116, 190);
    drawSprite(pillagerTex, pillagerX - 58, CUT_GROUND + enemyStep, 115, 200);

    // ---- surprise mark ----
    if (t > 3.0f && t < 5.0f) {
        float pop = progress(t, 3.0f, 3.3f);
        float wobble = 10.0f * sinf(t * 12.0f);                     // degrees
        glm::mat4 mark = glm::translate(glm::mat4(1.0f), glm::vec3(steveX, CUT_GROUND + 230, 0.0f));
        mark = glm::rotate(mark, glm::radians(wobble), glm::vec3(0.0f, 0.0f, 1.0f));
        mark = glm::scale(mark, glm::vec3(pop, pop, 1.0f));
        drawSprite(mark, surpriseTex, -40, -40, 80, 80);
    }

    // ---- building the golem ----
    float golemX = 720.0f, block = 56.0f;
    glm::vec2 piecePlace[5] = {
        { golemX,         CUT_GROUND },                 // legs
        { golemX - block, CUT_GROUND + block },         // left arm
        { golemX,         CUT_GROUND + block },         // body
        { golemX + block, CUT_GROUND + block },         // right arm
        { golemX,         CUT_GROUND + 2 * block }      // head
    };
    bool golemDone = t > 14.6f;
    if (!golemDone) {
        for (int i = 0; i < 5; i++) {
            float start = 12.0f + i * 0.5f;
            if (t < start) continue;
            float fall = progress(t, start, start + 0.4f);
            float y = glm::mix(760.0f, piecePlace[i].y, fall * fall);   // speeds up
            unsigned int tex = (i == 4) ? carvedPumpkinTex : ironBlockTex;
            drawSprite(tex, piecePlace[i].x - block / 2, y, block, block);
        }
    }
    else {
        // the finished golem
        drawEllipse(golemX, CUT_GROUND, 50, 9, glm::vec4(0.0f, 0.0f, 0.0f, 0.25f));
        drawSprite(ironGolemTex, golemX - 48, CUT_GROUND, 96, 180);
    }
    // white flash
    if (t > 14.5f && t < 15.3f)
        drawRect(0, 0, 1280, 720, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f - progress(t, 14.5f, 15.3f)));

    // ---- dialogue ----
    float headY = CUT_GROUND + 205;
    drawSpeechBubble("Skeleton", "This village is ours now, Steve!", skeletonX, headY, t, 5.0f, 7.5f);
    drawSpeechBubble("Pillager", "The raid starts NOW!", pillagerX, headY + 10, t, 7.5f, 9.5f);
    drawSpeechBubble("Steve", "Not today... I'll build some help!", steveX, headY, t, 9.5f, 12.0f);
    drawSpeechBubble("Steve", "Golem, defend the village!", steveX, headY, t, 15.3f, 17.2f);

    // no camera zoom after this
    setCamera(glm::mat4(1.0f));

    // fade to black
    if (t > 17.0f)
        drawRect(0, 0, 1280, 720, glm::vec4(0.0f, 0.0f, 0.0f, progress(t, 17.0f, 18.0f)));
    drawTextShadow("Press SPACE to skip", 1260, 20, 20, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f), ALIGN_RIGHT);
}

#endif
