// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL_pixels.h>

static constexpr int THEME_COUNT = 7;

enum skin_id {
    SKIN_PLAIN,
    SKIN_STRIPES,
    SKIN_RAINBOW,
    SKIN_GOLD,
    SKIN_ZEBRA,
    SKIN_COUNT,
};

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
int theme_stars(int index);
const char *skin_name(int skin);
int skin_stars(int skin);
SDL_Color skin_color(int skin, const struct theme *theme, int segment);
