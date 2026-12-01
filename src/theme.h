// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL_pixels.h>

constexpr int THEME_COUNT = 4;

struct theme {
    const char *name;
    SDL_Color background;
    SDL_Color panel;
    SDL_Color border;
    SDL_Color shadow;
    SDL_Color tile_dark;
    SDL_Color tile_light;
    SDL_Color wall;
    SDL_Color wall_light;
    SDL_Color snake;
    SDL_Color snake_light;
    SDL_Color outline;
    SDL_Color food;
    SDL_Color food_light;
    SDL_Color leaf;
    SDL_Color text;
    SDL_Color text_dim;
    SDL_Color accent;
};

const struct theme *theme_get(int index);
