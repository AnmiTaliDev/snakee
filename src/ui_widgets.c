// SPDX-License-Identifier: GPL-3.0-only
#include "ui_widgets.h"

#include "draw.h"

static constexpr int LINE_HEIGHT = 12;
static constexpr int LINE_CAPACITY = 128;
static constexpr int GLYPH_HEIGHT = 8;

const struct theme *ui_theme(const struct app *app)
{
    return theme_get(app->profile.settings.theme);
}

void ui_label(const struct app *app, const char *string, int x, int y, int scale, enum text_align align,
              SDL_Color color)
{
    const struct theme *theme = ui_theme(app);

    text_draw(&app->text, string, x + scale, y + scale, scale, align, theme->shadow);
    text_draw(&app->text, string, x, y, scale, align, color);
}

static size_t line_length(const struct app *app, const char *string, int width)
{
    char line[LINE_CAPACITY];
    size_t fitted = 0;

    for (size_t end = 0; end < sizeof(line); end++) {
        if (string[end] != ' ' && string[end] != '\0') {
            continue;
        }

        SDL_strlcpy(line, string, end + 1);

        if (fitted > 0 && text_width(&app->text, line, 1) > width) {
            return fitted;
        }

        fitted = end;

        if (string[end] == '\0') {
            break;
        }
    }

    return fitted > 0 ? fitted : SDL_strlen(string);
}

void ui_paragraph(const struct app *app, const char *string, int x, int y, int width, enum text_align align,
                  SDL_Color color)
{
    while (*string != '\0') {
        const size_t length = line_length(app, string, width);
        char line[LINE_CAPACITY];

        SDL_strlcpy(line, string, SDL_min(length + 1, sizeof(line)));
        ui_label(app, line, x, y, 1, align, color);
        y += LINE_HEIGHT;
        string += length;

        while (*string == ' ') {
            string++;
        }
    }
}

void ui_menu(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    struct menu menu;

    app_build_menu(app, &menu);

    for (int i = 0; i < menu.count; i++) {
        const struct menu_item *item = &menu.items[i];
        const bool selected = i == app->selected;
        const SDL_Color color = selected ? theme->accent : theme->text;
        const int text_y = item->rect.y + (item->rect.h - GLYPH_HEIGHT) / 2;

        if (selected) {
            draw_rect(app->renderer, item->rect.x, item->rect.y, item->rect.w, item->rect.h, theme->panel);
            draw_frame(app->renderer, item->rect.x, item->rect.y, item->rect.w, item->rect.h, 1, theme->accent);
        }

        if (item->value[0] != '\0') {
            const int value_x = item->rect.x + item->rect.w * 3 / 4;

            ui_label(app, item->label, item->rect.x + 8, text_y, 1, ALIGN_LEFT, color);
            ui_label(app, item->value, value_x, text_y, 1, ALIGN_CENTER, color);

            if (selected && item->adjustable) {
                ui_label(app, "<", item->rect.x + item->rect.w / 2 + 4, text_y, 1, ALIGN_LEFT, color);
                ui_label(app, ">", item->rect.x + item->rect.w - 4, text_y, 1, ALIGN_RIGHT, color);
            }
        } else {
            ui_label(app, item->label, item->rect.x + item->rect.w / 2, text_y, 1, ALIGN_CENTER, color);
        }
    }
}
