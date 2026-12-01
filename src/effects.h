// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL.h>

#include "text.h"

static constexpr int PARTICLE_CAPACITY = 160;
static constexpr int POPUP_CAPACITY = 8;
static constexpr int POPUP_LENGTH = 20;

struct particle {
    float x;
    float y;
    float velocity_x;
    float velocity_y;
    int left_ms;
    SDL_Color color;
};

struct popup {
    char string[POPUP_LENGTH];
    int x;
    int y;
    int left_ms;
    SDL_Color color;
};

struct effects {
    struct particle particles[PARTICLE_CAPACITY];
    struct popup popups[POPUP_CAPACITY];
    int next_particle;
    int next_popup;
    int shake_left_ms;
    Uint64 random_state;
};

void effects_reset(struct effects *effects);
void effects_burst(struct effects *effects, int x, int y, int count, SDL_Color color);
void effects_popup(struct effects *effects, int x, int y, const char *string, SDL_Color color);
void effects_shake(struct effects *effects, int duration_ms);
void effects_update(struct effects *effects, int elapsed_ms);
SDL_Point effects_shake_offset(struct effects *effects);
void effects_draw(const struct effects *effects, SDL_Renderer *renderer, const struct text *text, SDL_Color shadow, int screen_width);
