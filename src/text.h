// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL.h>

static constexpr int TEXT_FIRST_GLYPH = 32;
static constexpr int TEXT_GLYPH_COUNT = 95;

enum text_align {
    ALIGN_LEFT,
    ALIGN_CENTER,
    ALIGN_RIGHT,
};

struct text {
    SDL_Renderer *renderer;
    SDL_Texture *glyphs[TEXT_GLYPH_COUNT];
    int advances[TEXT_GLYPH_COUNT];
};

bool text_init(struct text *text, SDL_Renderer *renderer);
void text_quit(struct text *text);
int text_width(const struct text *text, const char *string, int scale);
void text_draw(const struct text *text, const char *string, int x, int y, int scale, enum text_align align,
               SDL_Color color);
