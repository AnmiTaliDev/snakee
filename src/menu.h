// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL_rect.h>

#include "layout.h"
#include "storage.h"

static constexpr int MENU_CAPACITY = 12;
static constexpr int MENU_VALUE_LENGTH = 16;

enum progress_page {
    PAGE_RECORDS,
    PAGE_STATISTICS,
    PAGE_MISSIONS,
    PAGE_ACHIEVEMENTS,
    PAGE_COUNT,
};

enum help_page {
    HELP_CONTROLS,
    HELP_BONUSES,
    HELP_ARENA,
    HELP_COUNT,
};

enum screen {
    SCREEN_MENU,
    SCREEN_SETTINGS,
    SCREEN_HELP,
    SCREEN_PLAYING,
    SCREEN_PAUSE,
    SCREEN_OVER,
    SCREEN_PROGRESS,
    SCREEN_CAMPAIGN,
    SCREEN_KEYS,
    SCREEN_MORE,
    SCREEN_SETUP,
};

enum menu_action {
    ITEM_PLAY,
    ITEM_MODE,
    ITEM_MAP,
    ITEM_SPEED,
    ITEM_CAMPAIGN,
    ITEM_LEVEL,
    ITEM_START_LEVEL,
    ITEM_NEXT_LEVEL,
    ITEM_DAILY,
    ITEM_MORE,
    ITEM_SETUP,
    ITEM_PROGRESS,
    ITEM_PAGE,
    ITEM_HELP,
    ITEM_SETTINGS,
    ITEM_QUIT,
    ITEM_THEME,
    ITEM_SKIN,
    ITEM_VOLUME,
    ITEM_MUSIC,
    ITEM_SMOOTH,
    ITEM_SHAKE,
    ITEM_RUMBLE,
    ITEM_COUNTDOWN,
    ITEM_FULLSCREEN,
    ITEM_KEYS,
    ITEM_BINDING,
    ITEM_RESET_KEYS,
    ITEM_BACK,
    ITEM_RESUME,
    ITEM_RESTART,
    ITEM_MAIN_MENU,
};

struct menu_item {
    enum menu_action action;
    const char *label;
    char value[MENU_VALUE_LENGTH];
    bool adjustable;
    enum key_action binding;
    SDL_Rect rect;
};

struct menu {
    struct menu_item items[MENU_CAPACITY];
    int count;
};

struct menu_context {
    const struct settings *settings;
    int page;
    int campaign_level;
    bool has_next_level;
    int rebinding;
    const struct layout *layout;
};

void menu_build(struct menu *menu, enum screen screen, struct menu_context context);
