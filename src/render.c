// SPDX-License-Identifier: GPL-3.0-only
#include "render.h"

#include "config.h"

static constexpr SDL_Color COLOR_BACKGROUND = {22, 20, 31, 255};
static constexpr SDL_Color COLOR_BORDER = {96, 88, 128, 255};
static constexpr SDL_Color COLOR_SHADOW = {11, 10, 16, 255};
static constexpr SDL_Color COLOR_TILE_DARK = {38, 35, 53, 255};
static constexpr SDL_Color COLOR_TILE_LIGHT = {44, 40, 61, 255};

static constexpr int BORDER_SIZE = 2;
static constexpr int SHADOW_OFFSET = 3;

static void fill_rect(SDL_Renderer *renderer, int x, int y, int width, int height, SDL_Color color)
{
    const SDL_FRect rect = {(float)x, (float)y, (float)width, (float)height};

    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderFillRect(renderer, &rect);
}

static void draw_frame(SDL_Renderer *renderer, int x, int y, int width, int height, SDL_Color color)
{
    fill_rect(renderer, x, y - BORDER_SIZE, width, BORDER_SIZE, color);
    fill_rect(renderer, x, y + height, width, BORDER_SIZE, color);
    fill_rect(renderer, x - BORDER_SIZE, y, BORDER_SIZE, height, color);
    fill_rect(renderer, x + width, y, BORDER_SIZE, height, color);
}

static void draw_field(SDL_Renderer *renderer)
{
    const int width = FIELD_COLUMNS * CELL_SIZE;
    const int height = FIELD_ROWS * CELL_SIZE;

    draw_frame(renderer, FIELD_X + SHADOW_OFFSET, FIELD_Y + SHADOW_OFFSET, width, height, COLOR_SHADOW);
    draw_frame(renderer, FIELD_X, FIELD_Y, width, height, COLOR_BORDER);

    for (int row = 0; row < FIELD_ROWS; row++) {
        for (int column = 0; column < FIELD_COLUMNS; column++) {
            const SDL_Color color = (row + column) % 2 == 0 ? COLOR_TILE_DARK : COLOR_TILE_LIGHT;

            fill_rect(renderer, FIELD_X + column * CELL_SIZE, FIELD_Y + row * CELL_SIZE, CELL_SIZE, CELL_SIZE, color);
        }
    }
}

void render_frame(SDL_Renderer *renderer)
{
    SDL_SetRenderDrawColor(renderer, COLOR_BACKGROUND.r, COLOR_BACKGROUND.g, COLOR_BACKGROUND.b, COLOR_BACKGROUND.a);
    SDL_RenderClear(renderer);
    draw_field(renderer);
}
