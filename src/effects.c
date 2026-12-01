// SPDX-License-Identifier: GPL-3.0-only
#include "effects.h"

#include "config.h"
#include "draw.h"

static constexpr int PARTICLE_LIFETIME_MS = 500;
static constexpr int POPUP_LIFETIME_MS = 900;
static constexpr float GRAVITY = 140.0f;

void effects_reset(struct effects *effects)
{
    const Uint64 random_state = effects->random_state;

    SDL_zerop(effects);
    effects->random_state = random_state;
}

void effects_burst(struct effects *effects, int x, int y, int count, SDL_Color color)
{
    for (int i = 0; i < count; i++) {
        const float angle = SDL_randf_r(&effects->random_state) * 2.0f * SDL_PI_F;
        const float velocity = 20.0f + SDL_randf_r(&effects->random_state) * 70.0f;

        effects->particles[effects->next_particle] = (struct particle){
            .x = (float)x,
            .y = (float)y,
            .velocity_x = SDL_cosf(angle) * velocity,
            .velocity_y = SDL_sinf(angle) * velocity - 30.0f,
            .left_ms = PARTICLE_LIFETIME_MS / 2 + SDL_rand_r(&effects->random_state, PARTICLE_LIFETIME_MS / 2),
            .color = color,
        };
        effects->next_particle = (effects->next_particle + 1) % PARTICLE_CAPACITY;
    }
}

void effects_popup(struct effects *effects, int x, int y, const char *string, SDL_Color color)
{
    struct popup *popup = &effects->popups[effects->next_popup];

    SDL_strlcpy(popup->string, string, sizeof(popup->string));
    popup->x = x;
    popup->y = y;
    popup->left_ms = POPUP_LIFETIME_MS;
    popup->color = color;
    effects->next_popup = (effects->next_popup + 1) % POPUP_CAPACITY;
}

void effects_shake(struct effects *effects, int duration_ms)
{
    effects->shake_left_ms = duration_ms;
}

void effects_update(struct effects *effects, int elapsed_ms)
{
    const float seconds = (float)elapsed_ms / 1000.0f;

    for (int i = 0; i < PARTICLE_CAPACITY; i++) {
        struct particle *particle = &effects->particles[i];

        if (particle->left_ms > 0) {
            particle->left_ms -= elapsed_ms;
            particle->x += particle->velocity_x * seconds;
            particle->y += particle->velocity_y * seconds;
            particle->velocity_y += GRAVITY * seconds;
        }
    }

    for (int i = 0; i < POPUP_CAPACITY; i++) {
        effects->popups[i].left_ms = SDL_max(effects->popups[i].left_ms - elapsed_ms, 0);
    }

    effects->shake_left_ms = SDL_max(effects->shake_left_ms - elapsed_ms, 0);
}

SDL_Point effects_shake_offset(struct effects *effects)
{
    if (effects->shake_left_ms == 0) {
        return (SDL_Point){0, 0};
    }

    const int strength = 1 + effects->shake_left_ms / 120;

    return (SDL_Point){
        SDL_rand_r(&effects->random_state, strength * 2 + 1) - strength,
        SDL_rand_r(&effects->random_state, strength * 2 + 1) - strength,
    };
}

void effects_draw(const struct effects *effects, SDL_Renderer *renderer, const struct text *text, SDL_Color shadow,
                  int screen_width)
{
    for (int i = 0; i < PARTICLE_CAPACITY; i++) {
        const struct particle *particle = &effects->particles[i];

        if (particle->left_ms > 0) {
            const int size = particle->left_ms > PARTICLE_LIFETIME_MS / 4 ? 2 : 1;

            draw_rect(renderer, (int)particle->x, (int)particle->y, size, size, particle->color);
        }
    }

    for (int i = 0; i < POPUP_CAPACITY; i++) {
        const struct popup *popup = &effects->popups[i];

        if (popup->left_ms > 0) {
            const int half_width = text_width(text, popup->string, 1) / 2;
            const int x = SDL_clamp(popup->x, half_width + 2, screen_width - half_width - 2);
            const int y = popup->y - (POPUP_LIFETIME_MS - popup->left_ms) / 50;

            text_draw(text, popup->string, x + 1, y + 1, 1, ALIGN_CENTER, shadow);
            text_draw(text, popup->string, x, y, 1, ALIGN_CENTER, popup->color);
        }
    }
}
