// SPDX-License-Identifier: GPL-3.0-only
#include "ui_campaign.h"

#include "campaign.h"
#include "config.h"
#include "draw.h"
#include "ui_widgets.h"

static constexpr int CENTER_X = SCREEN_WIDTH / 2;
static constexpr int TILE_SIZE = 20;
static constexpr int TILE_SPACING = 26;
static constexpr int TILE_Y = 62;

static void draw_level_tiles(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    const int left = CENTER_X - (CAMPAIGN_LEVEL_COUNT * TILE_SPACING - (TILE_SPACING - TILE_SIZE)) / 2;

    for (int level = 0; level < CAMPAIGN_LEVEL_COUNT; level++) {
        const int x = left + level * TILE_SPACING;
        const bool done = level < app->profile.campaign_completed;
        const bool open = level <= app->profile.campaign_completed;
        char number[4];

        draw_rect(app->renderer, x, TILE_Y, TILE_SIZE, TILE_SIZE, done ? theme->snake : theme->panel);

        if (level == app->campaign_level) {
            draw_frame(app->renderer, x, TILE_Y, TILE_SIZE, TILE_SIZE, 2, theme->accent);
        }

        SDL_snprintf(number, sizeof(number), "%d", level + 1);
        text_draw(&app->text, number, x + TILE_SIZE / 2, TILE_Y + 5, 1, ALIGN_CENTER,
                  done ? theme->outline : open ? theme->text : theme->text_dim);
    }
}

static void describe_features(const struct rules *rules, char *buffer, size_t size)
{
    SDL_snprintf(buffer, size, "%s%s%s%s%s", rules->wraps ? "Open edges" : "Deadly edges",
                 rules->bonuses ? ", bonuses" : "", rules->portal_pairs > 0 ? ", portals" : "",
                 rules->mover_count > 0 ? ", patrols" : "", rules->flee_every > 0 ? ", runners" : "");
}

void ui_campaign(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    const struct game_setup setup = setup_campaign(app->campaign_level);
    char string[96];

    ui_label(app, "CAMPAIGN", CENTER_X, 16, 3, ALIGN_CENTER, theme->text);
    draw_level_tiles(app);
    ui_label(app, campaign_level_name(app->campaign_level), CENTER_X, 98, 2, ALIGN_CENTER, theme->snake_light);
    campaign_goal_text(&setup.rules, string, sizeof(string));
    ui_label(app, string, CENTER_X, 122, 1, ALIGN_CENTER, theme->accent);
    describe_features(&setup.rules, string, sizeof(string));
    ui_label(app, string, CENTER_X, 138, 1, ALIGN_CENTER, theme->text);
    ui_menu(app);
    SDL_snprintf(string, sizeof(string), "Completed %d of %d", app->profile.campaign_completed,
                 CAMPAIGN_LEVEL_COUNT);
    ui_label(app, string, CENTER_X, 244, 1, ALIGN_CENTER, theme->text_dim);
}
