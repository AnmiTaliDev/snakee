// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL.h>

struct vibration {
    SDL_Haptic *haptic;
};

void vibration_init(struct vibration *vibration);
void vibration_quit(struct vibration *vibration);
void vibration_play(const struct vibration *vibration, float strength, Uint32 duration_ms);
