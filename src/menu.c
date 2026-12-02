// SPDX-License-Identifier: GPL-3.0-only
#include "menu.h"

#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_stdinc.h>

#include "theme.h"

static constexpr int ITEM_HEIGHT = 14;
static constexpr int SPACING = 18;
static constexpr int MAIN_SPACING = 15;
static constexpr int ITEM_WIDTH = 220;
static constexpr int NARROW_ITEM_WIDTH = 160;
static constexpr int COLUMN_WIDTH = 224;
static constexpr int COLUMN_GAP = 8;

struct placement {
    int top;
    int spacing;
    int height;
};

static struct menu_item *add_item(struct menu *menu, enum menu_action action, const char *label, const char *value)
{
    struct menu_item *item = &menu->items[menu->count++];

    *item = (struct menu_item){.action = action, .label = label};
    SDL_strlcpy(item->value, value, sizeof(item->value));
    return item;
}

static void add_option(struct menu *menu, enum menu_action action, const char *label, const char *value)
{
    add_item(menu, action, label, value)->adjustable = true;
}

static void add_button(struct menu *menu, enum menu_action action, const char *label)
{
    add_item(menu, action, label, "");
}

static void arrange(struct menu *menu, const struct layout *layout, struct placement placement, int width)
{
    for (int i = 0; i < menu->count; i++) {
        menu->items[i].rect = (SDL_Rect){(layout->width - width) / 2, placement.top + i * placement.spacing, width,
                                         placement.height};
    }
}

static void arrange_columns(struct menu *menu, const struct layout *layout, struct placement placement)
{
    const int rows = (menu->count + 1) / 2;
    const int left = (layout->width - COLUMN_WIDTH * 2 - COLUMN_GAP) / 2;

    for (int i = 0; i < menu->count; i++) {
        menu->items[i].rect = (SDL_Rect){left + (i / rows) * (COLUMN_WIDTH + COLUMN_GAP),
                                         placement.top + (i % rows) * placement.spacing, COLUMN_WIDTH,
                                         placement.height};
    }
}

static void arrange_by_screen(struct menu *menu, const struct layout *layout, struct placement desktop,
                              struct placement touch, struct placement portrait)
{
    struct placement placement = layout->touch ? touch : desktop;

    if (layout->portrait) {
        placement = portrait;
    }

    arrange(menu, layout, placement, ITEM_WIDTH);
}

static const char *toggle_name(bool value)
{
    return value ? "On" : "Off";
}

static void arrange_list(struct menu *menu, const struct layout *layout)
{
    arrange_by_screen(menu, layout, (struct placement){76, SPACING, ITEM_HEIGHT}, (struct placement){72, 27, 22},
                      (struct placement){110, 36, 30});
}

static void build_main(struct menu *menu)
{
    add_button(menu, ITEM_PLAY, "Play");
    add_button(menu, ITEM_CAMPAIGN, "Campaign");
    add_button(menu, ITEM_DAILY, "Daily run");
    add_button(menu, ITEM_MORE, "More");
}

static void build_more(struct menu *menu, const struct layout *layout)
{
    add_button(menu, ITEM_SETUP, "Game setup");
    add_button(menu, ITEM_PROGRESS, "Progress");
    add_button(menu, ITEM_HELP, "How to play");
    add_button(menu, ITEM_SETTINGS, "Settings");

    if (!layout->mobile) {
        add_button(menu, ITEM_QUIT, "Quit");
    }

    add_button(menu, ITEM_BACK, "Back");
}

static void build_setup(struct menu *menu, const struct settings *settings)
{
    add_option(menu, ITEM_MODE, "Mode", game_mode_name(settings->mode));

    if (settings->mode == MODE_MAZE) {
        add_option(menu, ITEM_MAP, "Map", level_name(settings->map));
    }

    add_option(menu, ITEM_SPEED, "Speed", game_speed_name(settings->speed));
    add_button(menu, ITEM_BACK, "Back");
}

static void build_settings(struct menu *menu, const struct settings *settings, const struct layout *layout)
{
    char volume[MENU_VALUE_LENGTH];
    char music[MENU_VALUE_LENGTH];

    SDL_snprintf(volume, sizeof(volume), "%d", settings->volume);
    add_option(menu, ITEM_THEME, "Theme", theme_get(settings->theme)->name);
    add_option(menu, ITEM_SKIN, "Snake skin", skin_name(settings->skin));
    SDL_snprintf(music, sizeof(music), "%d", settings->music);
    add_option(menu, ITEM_VOLUME, "Sound volume", volume);
    add_option(menu, ITEM_MUSIC, "Music volume", music);
    add_option(menu, ITEM_SMOOTH, "Smooth motion", toggle_name(settings->smooth));
    add_option(menu, ITEM_SHAKE, "Screen shake", toggle_name(settings->shake));
    add_option(menu, ITEM_RUMBLE, "Vibration", toggle_name(settings->rumble));
    add_option(menu, ITEM_COUNTDOWN, "Resume countdown", toggle_name(settings->countdown));

    if (!layout->mobile) {
        add_option(menu, ITEM_FULLSCREEN, "Fullscreen", toggle_name(settings->fullscreen));
        add_button(menu, ITEM_KEYS, "Key bindings");
    }

    add_button(menu, ITEM_BACK, "Back");

    if (layout->portrait) {
        arrange(menu, layout, (struct placement){70, 30, 26}, ITEM_WIDTH);
    } else if (layout->touch) {
        arrange_columns(menu, layout, (struct placement){60, 26, 22});
    } else {
        arrange(menu, layout, (struct placement){52, MAIN_SPACING, ITEM_HEIGHT}, ITEM_WIDTH);
    }
}

static void build_pager(struct menu *menu, const struct layout *layout, const char *page)
{
    add_option(menu, ITEM_PAGE, "Page", page);
    add_button(menu, ITEM_BACK, "Back");
    arrange_by_screen(menu, layout, (struct placement){226, SPACING, ITEM_HEIGHT}, (struct placement){222, 23, 21},
                      (struct placement){414, 32, 26});
}

static void build_progress(struct menu *menu, const struct layout *layout, int page)
{
    static const char *const pages[PAGE_COUNT] = {"Records", "Statistics", "Missions", "Achievements"};

    build_pager(menu, layout, pages[page]);
}

static void build_help(struct menu *menu, const struct layout *layout, int page)
{
    static const char *const pages[HELP_COUNT] = {"Controls", "Bonuses", "Arena"};

    build_pager(menu, layout, pages[page]);
}

static void build_campaign(struct menu *menu, const struct layout *layout, int level)
{
    char number[MENU_VALUE_LENGTH];

    SDL_snprintf(number, sizeof(number), "%d", level + 1);
    add_button(menu, ITEM_START_LEVEL, "Start");
    add_option(menu, ITEM_LEVEL, "Level", number);
    add_button(menu, ITEM_BACK, "Back");
    arrange_by_screen(menu, layout, (struct placement){168, SPACING, ITEM_HEIGHT}, (struct placement){160, 25, 22},
                      (struct placement){300, 32, 26});
}

static void arrange_overlay(struct menu *menu, const struct layout *layout, int offset)
{
    const bool large = layout->portrait || layout->touch;
    const struct placement placement = {
        layout->height / 2 + offset,
        large ? 26 : SPACING,
        large ? 22 : ITEM_HEIGHT,
    };

    arrange(menu, layout, placement, NARROW_ITEM_WIDTH);
}

static void build_pause(struct menu *menu, const struct layout *layout)
{
    add_button(menu, ITEM_RESUME, "Resume");
    add_button(menu, ITEM_RESTART, "Restart");
    add_button(menu, ITEM_MAIN_MENU, "Main menu");
    arrange_overlay(menu, layout, -5);
}

static void build_over(struct menu *menu, const struct layout *layout, bool has_next_level)
{
    if (has_next_level) {
        add_button(menu, ITEM_NEXT_LEVEL, "Next level");
    }

    add_button(menu, ITEM_RESTART, "Play again");
    add_button(menu, ITEM_MAIN_MENU, "Main menu");
    arrange_overlay(menu, layout, 11);
}

static void build_keys(struct menu *menu, const struct layout *layout, const struct settings *settings, int rebinding)
{
    for (int action = 0; action < KEY_ACTION_COUNT; action++) {
        const char *name = rebinding == action ? "Press a key" : SDL_GetScancodeName(settings->bindings.keys[action]);
        struct menu_item *item = add_item(menu, ITEM_BINDING, key_action_name((enum key_action)action), name);

        item->binding = (enum key_action)action;
    }

    add_button(menu, ITEM_RESET_KEYS, "Reset to default");
    add_button(menu, ITEM_BACK, "Back");
    arrange_by_screen(menu, layout, (struct placement){58, SPACING, ITEM_HEIGHT},
                      (struct placement){58, SPACING, ITEM_HEIGHT}, (struct placement){100, 26, 22});
}

void menu_build(struct menu *menu, enum screen screen, struct menu_context context)
{
    const struct settings *settings = context.settings;

    menu->count = 0;

    switch (screen) {
    case SCREEN_MENU:
        build_main(menu);
        arrange_list(menu, context.layout);
        break;
    case SCREEN_MORE:
        build_more(menu, context.layout);
        arrange_list(menu, context.layout);
        break;
    case SCREEN_SETUP:
        build_setup(menu, settings);
        arrange_list(menu, context.layout);
        break;
    case SCREEN_SETTINGS:
        build_settings(menu, settings, context.layout);
        break;
    case SCREEN_HELP:
        build_help(menu, context.layout, context.page);
        break;
    case SCREEN_PAUSE:
        build_pause(menu, context.layout);
        break;
    case SCREEN_OVER:
        build_over(menu, context.layout, context.has_next_level);
        break;
    case SCREEN_KEYS:
        build_keys(menu, context.layout, settings, context.rebinding);
        break;
    case SCREEN_CAMPAIGN:
        build_campaign(menu, context.layout, context.campaign_level);
        break;
    case SCREEN_PROGRESS:
        build_progress(menu, context.layout, context.page);
        break;
    case SCREEN_PLAYING:
        break;
    }
}
