// SPDX-License-Identifier: GPL-3.0-only
#include "text.h"

#include <SDL3_ttf/SDL_ttf.h>

static const unsigned char FONT_DATA[] = {
#ifdef SNAKEE_GENERATED_FONT
#include "font_data.inc"
#else
#embed "../assets/fonts/Silkscreen-Regular.ttf"
#endif
};

static constexpr float FONT_SIZE = 8.0f;

static bool load_glyph(struct text *text, TTF_Font *font, int index)
{
    const char string[] = {(char)(TEXT_FIRST_GLYPH + index), '\0'};

    if (!TTF_GetGlyphMetrics(font, (Uint32)string[0], nullptr, nullptr, nullptr, nullptr, &text->advances[index])) {
        return false;
    }

    if (string[0] == ' ') {
        return true;
    }

    SDL_Surface *surface = TTF_RenderText_Solid(font, string, 1, (SDL_Color){255, 255, 255, 255});

    if (surface == nullptr) {
        return false;
    }

    text->glyphs[index] = SDL_CreateTextureFromSurface(text->renderer, surface);
    SDL_DestroySurface(surface);

    return text->glyphs[index] != nullptr
           && SDL_SetTextureScaleMode(text->glyphs[index], SDL_SCALEMODE_NEAREST);
}

static bool load_glyphs(struct text *text)
{
    TTF_Font *font = TTF_OpenFontIO(SDL_IOFromConstMem(FONT_DATA, sizeof(FONT_DATA)), true, FONT_SIZE);

    if (font == nullptr) {
        return false;
    }

    TTF_SetFontHinting(font, TTF_HINTING_MONO);

    bool loaded = true;

    for (int i = 0; loaded && i < TEXT_GLYPH_COUNT; i++) {
        loaded = load_glyph(text, font, i);
    }

    TTF_CloseFont(font);
    return loaded;
}

bool text_init(struct text *text, SDL_Renderer *renderer)
{
    text->renderer = renderer;

    if (!TTF_Init()) {
        return false;
    }

    const bool loaded = load_glyphs(text);

    TTF_Quit();
    return loaded;
}

void text_quit(struct text *text)
{
    for (int i = 0; i < TEXT_GLYPH_COUNT; i++) {
        SDL_DestroyTexture(text->glyphs[i]);
        text->glyphs[i] = nullptr;
    }
}

static int glyph_index(char character)
{
    const int index = (unsigned char)character - TEXT_FIRST_GLYPH;

    return index >= 0 && index < TEXT_GLYPH_COUNT ? index : 0;
}

int text_width(const struct text *text, const char *string, int scale)
{
    int width = 0;

    for (const char *character = string; *character != '\0'; character++) {
        width += text->advances[glyph_index(*character)];
    }

    return width * scale;
}

void text_draw(const struct text *text, const char *string, int x, int y, int scale, enum text_align align,
               SDL_Color color)
{
    if (align == ALIGN_CENTER) {
        x -= text_width(text, string, scale) / 2;
    } else if (align == ALIGN_RIGHT) {
        x -= text_width(text, string, scale);
    }

    for (const char *character = string; *character != '\0'; character++) {
        const int index = glyph_index(*character);
        SDL_Texture *glyph = text->glyphs[index];

        if (glyph != nullptr) {
            float width = 0.0f;
            float height = 0.0f;

            SDL_GetTextureSize(glyph, &width, &height);
            SDL_SetTextureColorMod(glyph, color.r, color.g, color.b);
            SDL_SetTextureAlphaMod(glyph, color.a);

            const SDL_FRect target = {(float)x, (float)y, width * (float)scale, height * (float)scale};

            SDL_RenderTexture(text->renderer, glyph, nullptr, &target);
        }

        x += text->advances[index] * scale;
    }
}
