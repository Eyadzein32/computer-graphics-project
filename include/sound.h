// sound.h - music and sound effects with irrKlang, the same way as learnopengl.com
// (In Practice -> 2D Game -> Audio):
//     ISoundEngine* SoundEngine = createIrrKlangDevice();
//     SoundEngine->play2D("audio/breakout.mp3", true);   // true = loop (music)
//     SoundEngine->play2D("audio/bleep.mp3", false);     // a sound effect, plays once
// The sound files are in assets/sounds/ (see assets/sounds/CREDITS.txt).
#pragma once
#include <irrKlang.h>
#include <iostream>
#include <string>
using namespace irrklang;

#ifndef ASSET_DIR
#define ASSET_DIR "assets/"   // CMakeLists.txt gives the real path
#endif

ISoundEngine* SoundEngine = nullptr;

// Sound Settings menu: volume 0.0 ... 1.0 and mute
float soundVolume = 0.7f;
bool  soundMuted  = false;
const float VOLUME_STEP = 0.1f;

// tells irrKlang the volume for ALL sounds (0 when muted)
void applyVolume() {
    if (SoundEngine) SoundEngine->setSoundVolume(soundMuted ? 0.0f : soundVolume);
}

// call once at the start, like the book's Game::Init()
void initSound() {
    SoundEngine = createIrrKlangDevice();
    if (!SoundEngine)
        std::cout << "Could not start the sound engine (irrKlang), the game runs without sound" << std::endl;
    applyVolume();
}

// plays assets/sounds/<file>; loop = true for the background music
void playSound(const std::string& file, bool loop = false) {
    if (!SoundEngine) return;   // no sound device: just skip the sound
    SoundEngine->play2D((std::string(ASSET_DIR) + "sounds/" + file).c_str(), loop);
}

// buttons of the Sound Settings menu
void volumeUp() {
    soundVolume += VOLUME_STEP;
    if (soundVolume > 1.0f) soundVolume = 1.0f;
    applyVolume();
}
void volumeDown() {
    soundVolume -= VOLUME_STEP;
    if (soundVolume < 0.0f) soundVolume = 0.0f;
    applyVolume();
}
void toggleMute() {
    soundMuted = !soundMuted;
    applyVolume();
}

// call once at the end (irrKlang objects are deleted with drop())
void closeSound() {
    if (SoundEngine) SoundEngine->drop();
}
