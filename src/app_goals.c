// SPDX-License-Identifier: GPL-3.0-only
#include "app_goals.h"

#include "theme.h"

static void announce_unlocks(struct app *app, int stars_before, int stars_after)
{
    char message[TOAST_LENGTH];

    for (int theme = 0; theme < THEME_COUNT; theme++) {
        if (theme_stars(theme) > stars_before && theme_stars(theme) <= stars_after) {
            SDL_snprintf(message, sizeof(message), "Unlocked theme: %s", theme_get(theme)->name);
            toasts_push(&app->toasts, message);
        }
    }

    for (int skin = 0; skin < SKIN_COUNT; skin++) {
        if (skin_stars(skin) > stars_before && skin_stars(skin) <= stars_after) {
            SDL_snprintf(message, sizeof(message), "Unlocked skin: %s", skin_name(skin));
            toasts_push(&app->toasts, message);
        }
    }
}

static bool check_missions(struct app *app)
{
    bool changed = false;

    for (int slot = 0; slot < MISSION_SLOTS; slot++) {
        if (!app->mission_locked[slot] && goals_complete_mission(&app->profile.goals, slot, &app->game)) {
            app->mission_locked[slot] = true;
            toasts_push(&app->toasts, "Mission complete! +1 star");
            changed = true;
        }
    }

    return changed;
}

static bool check_achievements(struct app *app)
{
    const struct achievement_context context = {
        .stats = &app->profile.stats,
        .daily = &app->profile.daily,
        .campaign_completed = app->profile.campaign_completed,
        .run = &app->game,
    };
    bool changed = false;

    for (int achievement = 0; achievement < ACHIEVEMENT_COUNT; achievement++) {
        if (goals_unlock_achievement(&app->profile.goals, achievement, context)) {
            char message[TOAST_LENGTH];

            SDL_snprintf(message, sizeof(message), "Achievement: %s", achievement_name(achievement));
            toasts_push(&app->toasts, message);
            changed = true;
        }
    }

    return changed;
}

void app_check_goals(struct app *app)
{
    const int stars_before = goals_stars(&app->profile.goals);
    const bool missions_changed = check_missions(app);
    const bool achievements_changed = check_achievements(app);

    if (missions_changed || achievements_changed) {
        announce_unlocks(app, stars_before, goals_stars(&app->profile.goals));
        audio_play(&app->audio, SOUND_FINISH, 5, app->profile.settings.volume);
    }
}
