// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL_rect.h>

struct layout {
    bool portrait;
    bool touch;
    bool mobile;
    int width;
    int height;
    SDL_Rect field;
};

bool layout_wants_portrait(int window_width, int window_height);
void layout_set_orientation(struct layout *layout, bool portrait);
SDL_Rect layout_pause_button(const struct layout *layout);
