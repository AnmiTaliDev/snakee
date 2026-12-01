// SPDX-License-Identifier: GPL-3.0-only
#include "theme.h"

#include <SDL3/SDL_stdinc.h>

static const struct theme THEMES[THEME_COUNT] = {
    {
        .name = "Dusk",
        .background = {22, 20, 31, 255},
        .panel = {33, 30, 47, 255},
        .border = {96, 88, 128, 255},
        .shadow = {11, 10, 16, 255},
        .tile_dark = {38, 35, 53, 255},
        .tile_light = {44, 40, 61, 255},
        .wall = {112, 100, 150, 255},
        .wall_light = {152, 140, 190, 255},
        .snake = {88, 190, 110, 255},
        .snake_light = {150, 232, 140, 255},
        .outline = {18, 54, 44, 255},
        .food = {232, 80, 90, 255},
        .food_light = {255, 160, 150, 255},
        .leaf = {120, 200, 90, 255},
        .text = {238, 234, 250, 255},
        .text_dim = {146, 138, 176, 255},
        .accent = {255, 205, 90, 255},
    },
    {
        .name = "Handheld",
        .background = {15, 40, 20, 255},
        .panel = {32, 68, 36, 255},
        .border = {139, 172, 15, 255},
        .shadow = {8, 24, 12, 255},
        .tile_dark = {40, 82, 42, 255},
        .tile_light = {46, 92, 46, 255},
        .wall = {96, 132, 30, 255},
        .wall_light = {139, 172, 15, 255},
        .snake = {155, 188, 15, 255},
        .snake_light = {202, 224, 90, 255},
        .outline = {15, 40, 20, 255},
        .food = {224, 240, 150, 255},
        .food_light = {248, 255, 214, 255},
        .leaf = {155, 188, 15, 255},
        .text = {224, 240, 150, 255},
        .text_dim = {139, 172, 15, 255},
        .accent = {248, 255, 214, 255},
    },
    {
        .name = "Candy",
        .background = {250, 232, 222, 255},
        .panel = {255, 244, 236, 255},
        .border = {190, 112, 140, 255},
        .shadow = {214, 180, 178, 255},
        .tile_dark = {246, 214, 208, 255},
        .tile_light = {250, 222, 214, 255},
        .wall = {160, 104, 150, 255},
        .wall_light = {198, 146, 186, 255},
        .snake = {70, 150, 190, 255},
        .snake_light = {126, 200, 222, 255},
        .outline = {42, 74, 110, 255},
        .food = {222, 68, 110, 255},
        .food_light = {255, 150, 176, 255},
        .leaf = {96, 160, 80, 255},
        .text = {78, 46, 74, 255},
        .text_dim = {150, 108, 138, 255},
        .accent = {206, 74, 52, 255},
    },
    {
        .name = "Ember",
        .background = {24, 16, 16, 255},
        .panel = {42, 28, 26, 255},
        .border = {150, 80, 58, 255},
        .shadow = {10, 6, 6, 255},
        .tile_dark = {46, 31, 29, 255},
        .tile_light = {53, 36, 33, 255},
        .wall = {128, 74, 58, 255},
        .wall_light = {178, 110, 80, 255},
        .snake = {240, 150, 50, 255},
        .snake_light = {255, 204, 100, 255},
        .outline = {88, 36, 18, 255},
        .food = {98, 190, 220, 255},
        .food_light = {172, 228, 244, 255},
        .leaf = {130, 190, 90, 255},
        .text = {250, 232, 214, 255},
        .text_dim = {176, 136, 118, 255},
        .accent = {255, 214, 92, 255},
    },
    {
        .name = "Ocean",
        .background = {10, 24, 38, 255},
        .panel = {18, 40, 60, 255},
        .border = {60, 130, 160, 255},
        .shadow = {4, 12, 20, 255},
        .tile_dark = {16, 46, 68, 255},
        .tile_light = {20, 53, 76, 255},
        .wall = {44, 100, 120, 255},
        .wall_light = {90, 160, 176, 255},
        .snake = {246, 160, 90, 255},
        .snake_light = {255, 205, 140, 255},
        .outline = {90, 46, 30, 255},
        .food = {120, 230, 200, 255},
        .food_light = {200, 255, 238, 255},
        .leaf = {90, 180, 120, 255},
        .text = {226, 244, 250, 255},
        .text_dim = {120, 164, 184, 255},
        .accent = {255, 220, 110, 255},
    },
    {
        .name = "Mono",
        .background = {14, 14, 14, 255},
        .panel = {30, 30, 30, 255},
        .border = {150, 150, 150, 255},
        .shadow = {4, 4, 4, 255},
        .tile_dark = {34, 34, 34, 255},
        .tile_light = {40, 40, 40, 255},
        .wall = {100, 100, 100, 255},
        .wall_light = {160, 160, 160, 255},
        .snake = {220, 220, 220, 255},
        .snake_light = {255, 255, 255, 255},
        .outline = {50, 50, 50, 255},
        .food = {255, 255, 255, 255},
        .food_light = {190, 190, 190, 255},
        .leaf = {150, 150, 150, 255},
        .text = {240, 240, 240, 255},
        .text_dim = {140, 140, 140, 255},
        .accent = {255, 255, 255, 255},
    },
    {
        .name = "Midnight",
        .background = {6, 4, 18, 255},
        .panel = {16, 10, 40, 255},
        .border = {110, 60, 210, 255},
        .shadow = {0, 0, 6, 255},
        .tile_dark = {14, 10, 34, 255},
        .tile_light = {19, 13, 44, 255},
        .wall = {90, 40, 150, 255},
        .wall_light = {160, 90, 240, 255},
        .snake = {40, 240, 200, 255},
        .snake_light = {170, 255, 232, 255},
        .outline = {4, 80, 90, 255},
        .food = {255, 60, 170, 255},
        .food_light = {255, 160, 216, 255},
        .leaf = {120, 255, 120, 255},
        .text = {236, 226, 255, 255},
        .text_dim = {130, 110, 190, 255},
        .accent = {255, 230, 80, 255},
    },
};

static const int THEME_STARS[THEME_COUNT] = {0, 0, 0, 0, 3, 7, 12};
static const int SKIN_STARS[SKIN_COUNT] = {0, 1, 5, 9, 15};

const struct theme *theme_get(int index)
{
    return &THEMES[index];
}

int theme_stars(int index)
{
    return THEME_STARS[index];
}

const char *skin_name(int skin)
{
    static const char *const names[SKIN_COUNT] = {"Plain", "Stripes", "Rainbow", "Gold", "Zebra"};

    return names[skin];
}

int skin_stars(int skin)
{
    return SKIN_STARS[skin];
}

SDL_Color skin_color(int skin, const struct theme *theme, int segment)
{
    static const SDL_Color rainbow[] = {
        {235, 80, 90, 255},  {245, 150, 60, 255}, {240, 215, 70, 255},
        {90, 200, 100, 255}, {70, 150, 235, 255}, {165, 110, 225, 255},
    };

    switch (skin) {
    case SKIN_STRIPES:
        return segment / 2 % 2 == 0 ? theme->snake : theme->snake_light;
    case SKIN_RAINBOW:
        return rainbow[segment / 2 % (int)SDL_arraysize(rainbow)];
    case SKIN_GOLD:
        return segment % 4 == 0 ? (SDL_Color){255, 240, 160, 255} : (SDL_Color){232, 176, 40, 255};
    case SKIN_ZEBRA:
        return segment % 2 == 0 ? (SDL_Color){240, 240, 240, 255} : (SDL_Color){60, 60, 70, 255};
    default:
        return theme->snake;
    }
}
