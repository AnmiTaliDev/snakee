// SPDX-License-Identifier: GPL-3.0-only
#include "layout.h"

#include "config.h"

static constexpr int LANDSCAPE_FIELD_Y = 22;
static constexpr int PORTRAIT_FIELD_Y = 48;

bool layout_wants_portrait(int window_width, int window_height)
{
    return window_height * 5 > window_width * 6;
}

void layout_set_orientation(struct layout *layout, bool portrait)
{
    const int field_width = portrait ? FIELD_HEIGHT : FIELD_WIDTH;
    const int field_height = portrait ? FIELD_WIDTH : FIELD_HEIGHT;

    layout->portrait = portrait;
    layout->width = portrait ? SCREEN_HEIGHT : SCREEN_WIDTH;
    layout->height = portrait ? SCREEN_WIDTH : SCREEN_HEIGHT;
    layout->field = (SDL_Rect){
        (layout->width - field_width) / 2,
        portrait ? PORTRAIT_FIELD_Y : LANDSCAPE_FIELD_Y,
        field_width,
        field_height,
    };
}
