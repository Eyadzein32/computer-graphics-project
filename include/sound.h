// sound.h - music and sound effects
#ifndef SOUND_H
#define SOUND_H
#ifdef USE_MINIAUDIO
#include "sound_miniaudio.h"   // the downloadable Windows / Mac builds
#else
#include <irrKlang.h>
#include <iostream>
#include <string>
using namespace irrklang;

#ifndef ASSET_DIR
#define ASSET_DIR "assets/"   // real path comes from cmake
#endif

ISoundEngine* SoundEngine = nullptr;
// we keep these to change volume or stop them later
ISound* music = nullptr;   // background music
ISound* voice = nullptr;   // current cutscene voice

// sound settings
float soundVolume = 0.7f;
bool  soundMuted  = false;
const float VOLUME_STEP = 0.1f;

// sets the volume for all sounds
void applyVolume() {
    if (SoundEngine) SoundEngine->setSoundVolume(soundMuted ? 0.0f : soundVolume);
}

// starts the sound engine
void initSound() {
    SoundEngine = createIrrKlangDevice();
    if (!SoundEngine)
        std::cout << "Could not start the sound engine (irrKlang), the game runs without sound" << std::endl;
    applyVolume();
}

// plays a sound once or on loop
void playSound(const std::string& file, bool loop = false) {
    if (!SoundEngine) return;   // no sound device
    SoundEngine->play2D((std::string(ASSET_DIR) + "sounds/" + file).c_str(), loop);
}

// background music on loop
void playMusic(const std::string& file) {
    if (!SoundEngine) return;
    music = SoundEngine->play2D((std::string(ASSET_DIR) + "sounds/" + file).c_str(), true, false, true);
}

// lower music while voices play
void setMusicVolume(float volume) {
    if (music) music->setVolume(volume);
}

// stops the current voice line
void stopVoice() {
    if (voice) {
        voice->stop();
        voice->drop();
        voice = nullptr;
    }
}

// plays one cutscene voice line
void playVoice(const std::string& file) {
    if (!SoundEngine) return;
    stopVoice();
    voice = SoundEngine->play2D((std::string(ASSET_DIR) + "sounds/" + file).c_str(), false, false, true);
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
    stopVoice();
    if (music) music->drop();
    if (SoundEngine) SoundEngine->drop();
}

#endif   // USE_MINIAUDIO
#endif
