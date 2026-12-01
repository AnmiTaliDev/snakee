// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "app.h"
#include "theme.h"

const struct theme *ui_theme(const struct app *app);
void ui_label(const struct app *app, const char *string, int x, int y, int scale, enum text_align align,
              SDL_Color color);
void ui_paragraph(const struct app *app, const char *string, int x, int y, int width, enum text_align align,
                  SDL_Color color);
void ui_menu(struct app *app);
