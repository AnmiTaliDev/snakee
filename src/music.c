// SPDX-License-Identifier: GPL-3.0-only
#include "music.h"

#include "storage.h"

static constexpr int SAMPLE_RATE = 44100;
static constexpr int STEP_MS = 230;
static constexpr int STEP_SAMPLES = SAMPLE_RATE * STEP_MS / 1000;
static constexpr int QUEUED_STEPS = 2;
static constexpr int STEPS_PER_BAR = 8;
static constexpr int BAR_COUNT = 8;
static constexpr int REST = 0;
static constexpr float LEAD_AMPLITUDE = 1100.0f;
static constexpr float BASS_AMPLITUDE = 2600.0f;
static constexpr float QUIET_GAIN = 0.4f;

static const int LEAD[BAR_COUNT][STEPS_PER_BAR] = {
    {69, REST, 72, REST, 76, REST, 72, REST}, {65, REST, 69, REST, 72, REST, 69, REST},
    {67, REST, 72, REST, 76, REST, 79, REST}, {74, REST, 71, REST, 67, REST, REST, REST},
    {76, REST, REST, 72, 74, REST, 69, REST}, {72, REST, REST, 69, 70, REST, 65, REST},
    {72, REST, 76, REST, 79, 76, 72, REST},   {74, REST, 79, REST, 71, REST, REST, REST},
};

static const int BASS[BAR_COUNT] = {45, 41, 48, 43, 45, 41, 48, 43};

void music_init(struct music *music)
{
    const SDL_AudioSpec spec = {SDL_AUDIO_S16, 1, SAMPLE_RATE};

    *music = (struct music){};

    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        SDL_Log("Music is disabled: %s", SDL_GetError());
        return;
    }

    music->stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);

    if (music->stream == nullptr || !SDL_ResumeAudioStreamDevice(music->stream)) {
        SDL_Log("Music is disabled: %s", SDL_GetError());
    }
}

void music_quit(struct music *music)
{
    SDL_DestroyAudioStream(music->stream);
    music->stream = nullptr;
}

static float note_increment(int note)
{
    return 440.0f * SDL_powf(2.0f, (float)(note - 69) / 12.0f) / (float)SAMPLE_RATE;
}

static float envelope(int sample)
{
    const float attack = SDL_min((float)sample / 400.0f, 1.0f);

    return attack * (1.0f - (float)sample / (float)STEP_SAMPLES);
}

static void add_lead(float *mix, int note)
{
    float phase = 0.0f;

    for (int i = 0; note != REST && i < STEP_SAMPLES; i++) {
        mix[i] += (phase < 0.25f ? LEAD_AMPLITUDE : -LEAD_AMPLITUDE / 3.0f) * envelope(i);
        phase += note_increment(note);
        phase -= SDL_floorf(phase);
    }
}

static void add_bass(float *mix, int note)
{
    float phase = 0.0f;

    for (int i = 0; i < STEP_SAMPLES; i++) {
        mix[i] += (SDL_fabsf(phase * 4.0f - 2.0f) - 1.0f) * BASS_AMPLITUDE * envelope(i);
        phase += note_increment(note);
        phase -= SDL_floorf(phase);
    }
}

static void queue_step(struct music *music)
{
    static float mix[STEP_SAMPLES];
    static Sint16 samples[STEP_SAMPLES];
    const int bar = music->step / STEPS_PER_BAR;
    const int beat = music->step % STEPS_PER_BAR;

    SDL_zeroa(mix);
    add_lead(mix, LEAD[bar][beat]);

    if (beat % (STEPS_PER_BAR / 2) == 0) {
        add_bass(mix, BASS[bar]);
    } else if (beat % 2 == 0) {
        add_bass(mix, BASS[bar] + 7);
    }

    for (int i = 0; i < STEP_SAMPLES; i++) {
        samples[i] = (Sint16)mix[i];
    }

    SDL_PutAudioStreamData(music->stream, samples, (int)sizeof(samples));
    music->step = (music->step + 1) % (STEPS_PER_BAR * BAR_COUNT);
}

void music_update(struct music *music, int volume, bool quiet)
{
    if (music->stream == nullptr) {
        return;
    }

    if (volume == 0) {
        SDL_ClearAudioStream(music->stream);
        return;
    }

    SDL_SetAudioStreamGain(music->stream, (float)volume / (float)VOLUME_MAX * (quiet ? QUIET_GAIN : 1.0f));

    while (SDL_GetAudioStreamQueued(music->stream) < (int)sizeof(Sint16) * STEP_SAMPLES * QUEUED_STEPS) {
        queue_step(music);
    }
}

void music_set_active(struct music *music, bool active)
{
    if (music->stream == nullptr) {
        return;
    }

    if (active) {
        SDL_ResumeAudioStreamDevice(music->stream);
    } else {
        SDL_PauseAudioStreamDevice(music->stream);
    }
}
