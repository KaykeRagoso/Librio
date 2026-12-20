#include "audio.h"

#include <math.h>
#include <string.h>

#define AUDIO_SAMPLE_RATE 22050

static Sound CreateTone(float frequency, float duration, float volume)
{
    unsigned int frameCount = (unsigned int)(AUDIO_SAMPLE_RATE * duration);
    short *samples = MemAlloc(frameCount * (unsigned int)sizeof(*samples));
    if (samples == NULL)
    {
        TraceLog(LOG_ERROR, "Could not allocate generated audio samples");
        return (Sound){ 0 };
    }
    memset(samples, 0, frameCount * sizeof(*samples));

    for (unsigned int i = 0; i < frameCount; i++)
    {
        float time = (float)i / (float)AUDIO_SAMPLE_RATE;
        float attack = fminf(1.0f, time * 90.0f);
        float release = fmaxf(0.0f, 1.0f - time/duration);
        float envelope = attack * release;
        samples[i] = (short)(sinf(2.0f * PI * frequency * time) *
                             envelope * volume * 32767.0f);
    }

    Wave wave = {
        .frameCount = frameCount,
        .sampleRate = AUDIO_SAMPLE_RATE,
        .sampleSize = 16,
        .channels = 1,
        .data = samples
    };
    Sound sound = LoadSoundFromWave(wave);
    UnloadWave(wave);
    if (IsSoundValid(sound)) SetSoundVolume(sound, 0.55f);
    return sound;
}

bool AudioSystemInit(AudioSystem *audio)
{
    *audio = (AudioSystem){ 0 };
    InitAudioDevice();
    if (!IsAudioDeviceReady())
    {
        TraceLog(LOG_WARNING, "Audio device unavailable; continuing without sound");
        return false;
    }
    audio->ready = true;

    const float effectFrequency[SOUND_EFFECT_COUNT] = {
        490.0f, 990.0f, 175.0f, 660.0f, 145.0f, 115.0f, 785.0f
    };
    const float effectDuration[SOUND_EFFECT_COUNT] = {
        0.12f, 0.11f, 0.15f, 0.38f, 0.24f, 0.48f, 0.42f
    };
    const float notes[MUSIC_NOTE_COUNT] = {
        392.0f, 494.0f, 587.0f, 494.0f,
        523.0f, 659.0f, 587.0f, 440.0f
    };

    for (int i = 0; i < SOUND_EFFECT_COUNT; i++)
    {
        audio->effects[i] = CreateTone(effectFrequency[i],
                                       effectDuration[i], 0.7f);
        if (!IsSoundValid(audio->effects[i]))
        {
            TraceLog(LOG_ERROR, "Failed to create sound effect %d", i);
            AudioSystemShutdown(audio);
            return false;
        }
    }
    for (int i = 0; i < MUSIC_NOTE_COUNT; i++)
    {
        audio->musicNotes[i] = CreateTone(notes[i], 0.17f, 0.22f);
        if (!IsSoundValid(audio->musicNotes[i]))
        {
            TraceLog(LOG_ERROR, "Failed to create music note %d", i);
            AudioSystemShutdown(audio);
            return false;
        }
    }

    audio->musicTimer = 0.1f;
    return true;
}

void AudioSystemUpdate(AudioSystem *audio, bool playMusic, float deltaTime)
{
    if (!audio->ready) return;

    if (audio->musicEnabled != playMusic)
    {
        audio->musicEnabled = playMusic;
        if (!playMusic)
        {
            for (int i = 0; i < MUSIC_NOTE_COUNT; i++)
                StopSound(audio->musicNotes[i]);
        }
        else
        {
            audio->musicTimer = 0.0f;
        }
    }

    if (!audio->musicEnabled) return;

    audio->musicTimer -= deltaTime;
    if (audio->musicTimer <= 0.0f)
    {
        PlaySound(audio->musicNotes[audio->musicNote]);
        audio->musicNote = (audio->musicNote + 1) % MUSIC_NOTE_COUNT;
        audio->musicTimer = 0.22f;
    }
}

void AudioSystemPlay(AudioSystem *audio, SoundEffect effect)
{
    if (audio->ready && effect < SOUND_EFFECT_COUNT)
        PlaySound(audio->effects[effect]);
}

void AudioSystemShutdown(AudioSystem *audio)
{
    if (!audio->ready) return;

    for (int i = 0; i < SOUND_EFFECT_COUNT; i++)
    {
        if (IsSoundValid(audio->effects[i]))
            UnloadSound(audio->effects[i]);
    }
    for (int i = 0; i < MUSIC_NOTE_COUNT; i++)
    {
        if (IsSoundValid(audio->musicNotes[i]))
            UnloadSound(audio->musicNotes[i]);
    }

    CloseAudioDevice();
    audio->ready = false;
}
