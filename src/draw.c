// SPDX-License-Identifier: GPL-3.0-only
#include "draw.h"

static constexpr int PANEL_BORDER = 2;
static constexpr int PANEL_SHADOW = 3;

void draw_rect(SDL_Renderer *renderer, int x, int y, int width, int height, SDL_Color color)
{
    const SDL_FRect rect = {(float)x, (float)y, (float)width, (float)height};

    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderFillRect(renderer, &rect);
}

void draw_frame(SDL_Renderer *renderer, int x, int y, int width, int height, int thickness, SDL_Color color)
{
    draw_rect(renderer, x, y - thickness, width, thickness, color);
    draw_rect(renderer, x, y + height, width, thickness, color);
    draw_rect(renderer, x - thickness, y, thickness, height, color);
    draw_rect(renderer, x + width, y, thickness, height, color);
}

void draw_panel(SDL_Renderer *renderer, SDL_Rect rect, SDL_Color fill, SDL_Color border, SDL_Color shadow)
{
    draw_frame(renderer, rect.x + PANEL_SHADOW, rect.y + PANEL_SHADOW, rect.w, rect.h, PANEL_BORDER, shadow);
    draw_frame(renderer, rect.x, rect.y, rect.w, rect.h, PANEL_BORDER, border);
    draw_rect(renderer, rect.x, rect.y, rect.w, rect.h, fill);
}

SDL_Color draw_mix(SDL_Color first, SDL_Color second, float amount)
{
    return (SDL_Color){
        (Uint8)((float)first.r + ((float)second.r - (float)first.r) * amount),
        (Uint8)((float)first.g + ((float)second.g - (float)first.g) * amount),
        (Uint8)((float)first.b + ((float)second.b - (float)first.b) * amount),
        first.a,
    };
}
