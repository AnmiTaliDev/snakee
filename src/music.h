// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL.h>

struct music {
    SDL_AudioStream *stream;
    int step;
};

void music_init(struct music *music);
void music_quit(struct music *music);
void music_update(struct music *music, int volume, bool quiet);
void music_set_active(struct music *music, bool active);
