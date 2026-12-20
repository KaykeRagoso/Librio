#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>
#include "raylib.h"

typedef enum SoundEffect {
    SOUND_JUMP,
    SOUND_COIN,
    SOUND_STOMP,
    SOUND_POWERUP,
    SOUND_HURT,
    SOUND_DEATH,
    SOUND_LEVEL_CLEAR,
    SOUND_EFFECT_COUNT
} SoundEffect;

#define MUSIC_NOTE_COUNT 8

typedef struct AudioSystem {
    Sound effects[SOUND_EFFECT_COUNT];
    Sound musicNotes[MUSIC_NOTE_COUNT];
    float musicTimer;
    int musicNote;
    bool ready;
    bool musicEnabled;
} AudioSystem;

bool AudioSystemInit(AudioSystem *audio);
void AudioSystemUpdate(AudioSystem *audio, bool playMusic, float deltaTime);
void AudioSystemPlay(AudioSystem *audio, SoundEffect effect);
void AudioSystemShutdown(AudioSystem *audio);

#endif
