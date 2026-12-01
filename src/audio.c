// SPDX-License-Identifier: GPL-3.0-only
#include "audio.h"

#include "storage.h"

static constexpr int SAMPLE_RATE = 44100;
static constexpr int SOUND_CAPACITY = SAMPLE_RATE;
static constexpr int NOTE_CAPACITY = 4;
static constexpr float PEAK_AMPLITUDE = 5000.0f;
static constexpr float SEMITONE_RATIO = 1.059463f;

struct note {
    float frequency;
    int duration_ms;
};

static const struct note SOUNDS[SOUND_COUNT][NOTE_CAPACITY] = {
    [SOUND_MOVE] = {{440.0f, 25}},
    [SOUND_SELECT] = {{523.0f, 40}, {784.0f, 60}},
    [SOUND_EAT] = {{523.0f, 35}, {698.0f, 55}},
    [SOUND_BONUS_SPAWN] = {{988.0f, 50}, {740.0f, 50}, {988.0f, 70}},
    [SOUND_BONUS_TAKE] = {{523.0f, 50}, {659.0f, 50}, {784.0f, 50}, {1047.0f, 110}},
    [SOUND_BITE] = {{220.0f, 60}, {165.0f, 90}},
    [SOUND_PORTAL] = {{330.0f, 35}, {660.0f, 35}, {1320.0f, 45}},
    [SOUND_DIE] = {{330.0f, 100}, {262.0f, 100}, {196.0f, 110}, {131.0f, 220}},
    [SOUND_FINISH] = {{784.0f, 90}, {988.0f, 90}, {784.0f, 90}, {1175.0f, 200}},
};

void audio_init(struct audio *audio)
{
    const SDL_AudioSpec spec = {SDL_AUDIO_S16, 1, SAMPLE_RATE};

    audio->stream = nullptr;

    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        SDL_Log("Audio is disabled: %s", SDL_GetError());
        return;
    }

    audio->stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);

    if (audio->stream == nullptr || !SDL_ResumeAudioStreamDevice(audio->stream)) {
        SDL_Log("Audio is disabled: %s", SDL_GetError());
    }
}

void audio_quit(struct audio *audio)
{
    SDL_DestroyAudioStream(audio->stream);
    audio->stream = nullptr;
}

static int synthesize(Sint16 *samples, enum sound sound, int semitones, int volume)
{
    const float pitch = SDL_powf(SEMITONE_RATIO, (float)semitones);
    const float amplitude = PEAK_AMPLITUDE * (float)volume / (float)VOLUME_MAX;
    int count = 0;

    for (int i = 0; i < NOTE_CAPACITY && SOUNDS[sound][i].duration_ms > 0; i++) {
        const int length = SAMPLE_RATE * SOUNDS[sound][i].duration_ms / 1000;
        const float increment = SOUNDS[sound][i].frequency * pitch / (float)SAMPLE_RATE;
        float phase = 0.0f;

        for (int sample = 0; sample < length && count < SOUND_CAPACITY; sample++) {
            const float envelope = 1.0f - (float)sample / (float)length;

            samples[count++] = (Sint16)((phase < 0.5f ? amplitude : -amplitude) * envelope);
            phase += increment;
            phase -= SDL_floorf(phase);
        }
    }

    return count;
}

void audio_play(struct audio *audio, enum sound sound, int semitones, int volume)
{
    static Sint16 samples[SOUND_CAPACITY];

    if (audio->stream == nullptr || volume == 0) {
        return;
    }

    const int count = synthesize(samples, sound, semitones, volume);

    SDL_ClearAudioStream(audio->stream);
    SDL_PutAudioStreamData(audio->stream, samples, count * (int)sizeof(samples[0]));
}
