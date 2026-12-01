// SPDX-License-Identifier: GPL-3.0-only
#include "ui_widgets.h"

#include "draw.h"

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

void ui_menu(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    struct menu menu;

    app_build_menu(app, &menu);

    for (int i = 0; i < menu.count; i++) {
        const struct menu_item *item = &menu.items[i];
        const bool selected = i == app->selected;
        const SDL_Color color = selected ? theme->accent : theme->text;
        const int text_y = item->rect.y + 3;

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
