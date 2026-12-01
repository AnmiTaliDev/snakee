// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL.h>

#include "game.h"
#include "theme.h"

struct playfield_view {
    SDL_Point origin;
    float progress;
    Uint64 time_ms;
    int skin;
    bool rotated;
};

SDL_Point render_cell_position(SDL_Point origin, bool rotated, struct cell cell);

void render_background(SDL_Renderer *renderer, const struct theme *theme);
void render_playfield(SDL_Renderer *renderer, const struct theme *theme, const struct game *game,
                      struct playfield_view view);
void render_bonus_icon(SDL_Renderer *renderer, const struct theme *theme, enum bonus_kind bonus, int x, int y);
SDL_Color render_bonus_color(enum bonus_kind bonus);
void render_portal_icon(SDL_Renderer *renderer, int pair, int x, int y, Uint64 time_ms);
void render_mover_icon(SDL_Renderer *renderer, const struct theme *theme, int x, int y);
void render_runner_icon(SDL_Renderer *renderer, const struct theme *theme, int x, int y);
