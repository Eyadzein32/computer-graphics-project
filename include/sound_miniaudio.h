// sound_miniaudio.h - the same functions as sound.h, but with miniaudio instead of irrKlang.
// Used by the downloadable Windows / Mac builds (packaging/), because irrKlang in libs/ is Windows only.
#ifndef SOUND_MINIAUDIO_H
#define SOUND_MINIAUDIO_H
#include "miniaudio.h"
#include <iostream>
#include <string>
#include <vector>

#ifndef ASSET_DIR
#define ASSET_DIR "assets/"
#endif

ma_engine soundEngine;
bool soundReady = false;
ma_sound* music = nullptr;            // background music
ma_sound* voice = nullptr;            // current cutscene voice
std::vector<ma_sound*> effects;       // effects that are still playing

// sound settings
float soundVolume = 0.7f;
bool  soundMuted  = false;
const float VOLUME_STEP = 0.1f;

// sets the volume for all sounds
void applyVolume() {
    if (soundReady) ma_engine_set_volume(&soundEngine, soundMuted ? 0.0f : soundVolume);
}

void freeSound(ma_sound*& sound) {
    if (!sound) return;
    ma_sound_uninit(sound);
    delete sound;
    sound = nullptr;
}

// loads and starts one sound (nullptr if the file could not be played)
ma_sound* startSound(const std::string& file, bool loop, ma_uint32 flags) {
    if (!soundReady) return nullptr;
    ma_sound* sound = new ma_sound;
    std::string path = std::string(ASSET_DIR) + "sounds/" + file;
    if (ma_sound_init_from_file(&soundEngine, path.c_str(), flags | MA_SOUND_FLAG_NO_SPATIALIZATION, nullptr, nullptr, sound) != MA_SUCCESS) {
        std::cout << "Could not play " << path << std::endl;
        delete sound;
        return nullptr;
    }
    ma_sound_set_looping(sound, loop);
    ma_sound_start(sound);
    return sound;
}

// starts the sound engine
void initSound() {
    soundReady = ma_engine_init(nullptr, &soundEngine) == MA_SUCCESS;
    if (!soundReady)
        std::cout << "Could not start the sound engine, the game runs without sound" << std::endl;
    applyVolume();
}

// plays a sound once or on loop
void playSound(const std::string& file, bool loop = false) {
    // forget the effects that finished
    for (size_t i = 0; i < effects.size(); ) {
        if (ma_sound_at_end(effects[i])) { freeSound(effects[i]); effects.erase(effects.begin() + i); }
        else i++;
    }
    ma_sound* sound = startSound(file, loop, MA_SOUND_FLAG_DECODE);
    if (sound) effects.push_back(sound);
}

// background music on loop
void playMusic(const std::string& file) {
    freeSound(music);
    music = startSound(file, true, MA_SOUND_FLAG_STREAM);
}

// lower music while voices play
void setMusicVolume(float volume) {
    if (music) ma_sound_set_volume(music, volume);
}

// stops the current voice line
void stopVoice() { freeSound(voice); }

// plays one cutscene voice line
void playVoice(const std::string& file) {
    stopVoice();
    voice = startSound(file, false, MA_SOUND_FLAG_STREAM);
}

// sound menu buttons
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

// cleans up the sound engine
void closeSound() {
    if (!soundReady) return;
    stopVoice();
    freeSound(music);
    for (ma_sound*& sound : effects) freeSound(sound);
    effects.clear();
    ma_engine_uninit(&soundEngine);
    soundReady = false;
}

#endif
