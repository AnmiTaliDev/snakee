// SPDX-License-Identifier: GPL-3.0-only
#include "ui_campaign.h"

#include "campaign.h"
#include "config.h"
#include "draw.h"
#include "ui_widgets.h"

struct tiles {
    int per_row;
    int size;
    int spacing;
    int top;
};

static const struct tiles LANDSCAPE_TILES = {CAMPAIGN_LEVEL_COUNT, 20, 26, 62};
static const struct tiles PORTRAIT_TILES = {CAMPAIGN_LEVEL_COUNT / 2, 32, 40, 96};

static void draw_level_tiles(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    const struct tiles tiles = app->layout.portrait ? PORTRAIT_TILES : LANDSCAPE_TILES;
    const int left = (app->layout.width - (tiles.per_row * tiles.spacing - (tiles.spacing - tiles.size))) / 2;

    for (int level = 0; level < CAMPAIGN_LEVEL_COUNT; level++) {
        const int x = left + level % tiles.per_row * tiles.spacing;
        const int y = tiles.top + level / tiles.per_row * tiles.spacing;
        const bool done = level < app->profile.campaign_completed;
        const bool open = level <= app->profile.campaign_completed;
        char number[4];

        draw_rect(app->renderer, x, y, tiles.size, tiles.size, done ? theme->snake : theme->panel);

        if (level == app->campaign_level) {
            draw_frame(app->renderer, x, y, tiles.size, tiles.size, 2, theme->accent);
        }

        SDL_snprintf(number, sizeof(number), "%d", level + 1);
        text_draw(&app->text, number, x + tiles.size / 2, y + (tiles.size - 10) / 2, 1, ALIGN_CENTER,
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
    const bool portrait = app->layout.portrait;
    const int center = app->layout.width / 2;
    const int width = app->layout.width - 20;
    char string[96];

    ui_label(app, "CAMPAIGN", center, portrait ? 40 : 16, 3, ALIGN_CENTER, theme->text);
    draw_level_tiles(app);
    ui_label(app, campaign_level_name(app->campaign_level), center, portrait ? 196 : 98, 2, ALIGN_CENTER,
             theme->snake_light);
    campaign_goal_text(&setup.rules, string, sizeof(string));
    ui_paragraph(app, string, center, portrait ? 228 : 122, width, ALIGN_CENTER, theme->accent);
    describe_features(&setup.rules, string, sizeof(string));
    ui_paragraph(app, string, center, portrait ? 256 : 138, width, ALIGN_CENTER, theme->text);
    ui_menu(app);
    SDL_snprintf(string, sizeof(string), "Completed %d of %d", app->profile.campaign_completed,
                 CAMPAIGN_LEVEL_COUNT);
    ui_label(app, string, center, portrait ? 430 : 244, 1, ALIGN_CENTER, theme->text_dim);
}
