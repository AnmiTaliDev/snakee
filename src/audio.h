// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL.h>

enum sound {
    SOUND_MOVE,
    SOUND_SELECT,
    SOUND_EAT,
    SOUND_BONUS_SPAWN,
    SOUND_BONUS_TAKE,
    SOUND_BITE,
    SOUND_PORTAL,
    SOUND_DIE,
    SOUND_FINISH,
    SOUND_COUNT,
};

struct audio {
    SDL_AudioStream *stream;
};

void audio_init(struct audio *audio);
void audio_quit(struct audio *audio);
void audio_play(struct audio *audio, enum sound sound, int semitones, int volume);
