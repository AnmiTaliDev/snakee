// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL.h>

void draw_rect(SDL_Renderer *renderer, int x, int y, int width, int height, SDL_Color color);
void draw_frame(SDL_Renderer *renderer, int x, int y, int width, int height, int thickness, SDL_Color color);
void draw_panel(SDL_Renderer *renderer, SDL_Rect rect, SDL_Color fill, SDL_Color border, SDL_Color shadow);
SDL_Color draw_mix(SDL_Color first, SDL_Color second, float amount);
