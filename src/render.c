// SPDX-License-Identifier: GPL-3.0-only
#include "render.h"

#include "config.h"
#include "draw.h"

static constexpr int SPRITE_SIZE = 10;
static constexpr int SPRITE_MARGIN = (CELL_SIZE - SPRITE_SIZE) / 2;
static constexpr int OUTLINE_INSET = 0;
static constexpr int BODY_INSET = 1;
static constexpr int SHINE_INSET = 4;
static constexpr int BLINK_THRESHOLD_MS = 2000;
static constexpr int BLINK_PERIOD_MS = 120;

static const char *const FOOD_SPRITE[SPRITE_SIZE] = {
    ".....--...",
    "....--....",
    "..##.-##..",
    ".########.",
    "#++#######",
    "#+########",
    "##########",
    ".########.",
    ".########.",
    "..##..##..",
};

static const char *const RUNNER_SPRITE[SPRITE_SIZE] = {
    "..........",
    ".##....##.",
    "#++#..#++#",
    ".########.",
    ".#-####-#.",
    ".########.",
    "..##++##..",
    "...####...",
    "..-....-..",
    ".-......-.",
};

static const char *const MOVER_SPRITE[SPRITE_SIZE] = {
    "-...--...-",
    ".-.####.-.",
    "..######..",
    ".##++++##.",
    "-##+..+##-",
    "-##+..+##-",
    ".##++++##.",
    "..######..",
    ".-.####.-.",
    "-...--...-",
};

static const char *const BONUS_SPRITES[BONUS_COUNT][SPRITE_SIZE] = {
    [BONUS_GOLD] = {
        "....##....",
        "....##....",
        "...#++#...",
        "####++####",
        ".##++++##.",
        "..######..",
        "..######..",
        ".###..###.",
        ".##....##.",
        "..........",
    },
    [BONUS_SLOW] = {
        "##########",
        ".########.",
        "..#++++#..",
        "...#++#...",
        "....##....",
        "....##....",
        "...#..#...",
        "..#.++.#..",
        ".#++++++#.",
        "##########",
    },
    [BONUS_GHOST] = {
        "...####...",
        "..######..",
        ".########.",
        ".#++##++#.",
        ".#+-##+-#.",
        ".########.",
        ".########.",
        ".########.",
        ".########.",
        ".#.##.#.#.",
    },
    [BONUS_CUT] = {
        "+........+",
        "++......++",
        ".++....++.",
        "..++..++..",
        "...++++...",
        "....++....",
        ".###..###.",
        "#..####..#",
        "#..#..#..#",
        ".##....##.",
    },
    [BONUS_DOUBLE] = {
        "..........",
        ".....####.",
        "........#.",
        "+...+.####",
        ".+.+..#...",
        "..+...####",
        ".+.+......",
        "+...+.....",
        "..........",
        "..........",
    },
};

SDL_Color render_bonus_color(enum bonus_kind bonus)
{
    static const SDL_Color colors[BONUS_COUNT] = {
        {0, 0, 0, 255},       {245, 184, 40, 255}, {70, 140, 230, 255},
        {170, 150, 235, 255}, {230, 100, 60, 255}, {50, 180, 160, 255},
    };

    return colors[bonus];
}

static void draw_sprite(SDL_Renderer *renderer, const char *const *sprite, int x, int y, SDL_Color primary,
                        SDL_Color light, SDL_Color detail)
{
    for (int row = 0; row < SPRITE_SIZE; row++) {
        for (int column = 0; column < SPRITE_SIZE; column++) {
            const char pixel = sprite[row][column];

            if (pixel != '.') {
                const SDL_Color color = pixel == '#' ? primary : pixel == '+' ? light : detail;

                draw_rect(renderer, x + column, y + row, 1, 1, color);
            }
        }
    }
}

void render_bonus_icon(SDL_Renderer *renderer, const struct theme *theme, enum bonus_kind bonus, int x, int y)
{
    const SDL_Color color = render_bonus_color(bonus);
    const SDL_Color light = draw_mix(color, (SDL_Color){255, 255, 255, 255}, 0.6f);

    draw_sprite(renderer, BONUS_SPRITES[bonus], x, y, color, light, theme->outline);
}

SDL_Point render_cell_position(SDL_Point origin, bool rotated, struct cell cell)
{
    const int column = rotated ? cell.y : cell.x;
    const int row = rotated ? FIELD_COLUMNS - 1 - cell.x : cell.y;

    return (SDL_Point){origin.x + column * CELL_SIZE, origin.y + row * CELL_SIZE};
}

static SDL_Point cell_position(struct playfield_view view, struct cell cell)
{
    return render_cell_position(view.origin, view.rotated, cell);
}

static struct cell view_offset(struct playfield_view view, enum direction direction)
{
    const struct cell offset = direction_offset(direction);

    return view.rotated ? (struct cell){offset.y, -offset.x} : offset;
}

static SDL_Rect field_rect(struct playfield_view view)
{
    return (SDL_Rect){
        view.origin.x,
        view.origin.y,
        view.rotated ? FIELD_HEIGHT : FIELD_WIDTH,
        view.rotated ? FIELD_WIDTH : FIELD_HEIGHT,
    };
}

void render_portal_icon(SDL_Renderer *renderer, int pair, int x, int y, Uint64 time_ms)
{
    static const SDL_Color colors[PORTAL_PAIRS_MAX] = {{60, 210, 235, 255}, {240, 130, 220, 255}};
    const SDL_Color color = colors[pair];
    const SDL_Color light = draw_mix(color, (SDL_Color){255, 255, 255, 255}, 0.6f);
    const int phase = (int)(time_ms / 140 % 3);

    for (int ring = 0; ring < 3; ring++) {
        const int inset = ring * 2;

        draw_frame(renderer, x + inset + 1, y + inset + 1, SPRITE_SIZE - inset * 2, SPRITE_SIZE - inset * 2, 1,
                   ring == phase ? light : color);
    }
}

void render_mover_icon(SDL_Renderer *renderer, const struct theme *theme, int x, int y)
{
    draw_sprite(renderer, MOVER_SPRITE, x, y, theme->wall_light, theme->wall, theme->accent);
}

void render_runner_icon(SDL_Renderer *renderer, const struct theme *theme, int x, int y)
{
    draw_sprite(renderer, RUNNER_SPRITE, x, y, theme->accent, theme->food_light, theme->outline);
}

static void draw_portals(SDL_Renderer *renderer, const struct game *game, struct playfield_view view)
{
    for (int pair = 0; pair < game->portal_count; pair++) {
        for (int end = 0; end < 2; end++) {
            const SDL_Point position = cell_position(view, game->portals[pair][end]);

            render_portal_icon(renderer, pair, position.x, position.y, view.time_ms);
        }
    }
}

static void draw_movers(SDL_Renderer *renderer, const struct theme *theme, const struct game *game,
                        struct playfield_view view)
{
    for (int i = 0; i < game->mover_count; i++) {
        const SDL_Point position = cell_position(view, game->movers[i].cell);

        render_mover_icon(renderer, theme, position.x + SPRITE_MARGIN, position.y + SPRITE_MARGIN);
    }
}

void render_background(SDL_Renderer *renderer, const struct theme *theme)
{
    const SDL_Color color = theme->background;

    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderClear(renderer);
}

static void draw_tiles(SDL_Renderer *renderer, const struct theme *theme, const struct game *game,
                       struct playfield_view view)
{
    const SDL_Rect field = field_rect(view);

    draw_frame(renderer, field.x + 3, field.y + 3, field.w, field.h, 2, theme->shadow);
    draw_frame(renderer, field.x, field.y, field.w, field.h, 2, theme->border);

    for (int row = 0; row < FIELD_ROWS; row++) {
        for (int column = 0; column < FIELD_COLUMNS; column++) {
            const SDL_Point position = cell_position(view, (struct cell){column, row});
            const SDL_Color color = (row + column) % 2 == 0 ? theme->tile_dark : theme->tile_light;

            draw_rect(renderer, position.x, position.y, CELL_SIZE, CELL_SIZE, color);

            if (game->level.walls[row][column]) {
                draw_rect(renderer, position.x, position.y, CELL_SIZE, CELL_SIZE, theme->wall);
                draw_rect(renderer, position.x, position.y, CELL_SIZE, 2, theme->wall_light);
                draw_rect(renderer, position.x, position.y, 2, CELL_SIZE, theme->wall_light);
                draw_rect(renderer, position.x + 2, position.y + CELL_SIZE - 2, CELL_SIZE - 2, 2, theme->shadow);
                draw_rect(renderer, position.x + CELL_SIZE - 2, position.y + 2, 2, CELL_SIZE - 2, theme->shadow);
            }
        }
    }
}

static void draw_items(SDL_Renderer *renderer, const struct theme *theme, const struct game *game,
                       struct playfield_view view)
{
    const int bob = (view.time_ms / 350) % 2 == 0 ? 0 : -1;

    if (game->food.x >= 0) {
        const SDL_Point position = cell_position(view, game->food);

        if (game->food_flees) {
            render_runner_icon(renderer, theme, position.x + SPRITE_MARGIN, position.y + SPRITE_MARGIN + bob);
        } else {
            draw_sprite(renderer, FOOD_SPRITE, position.x + SPRITE_MARGIN, position.y + SPRITE_MARGIN + bob,
                        theme->food, theme->food_light, theme->leaf);
        }
    }

    const bool hidden = game->bonus_left_ms < BLINK_THRESHOLD_MS && (view.time_ms / BLINK_PERIOD_MS) % 2 == 0;

    if (game->bonus != BONUS_NONE && !hidden) {
        const SDL_Point position = cell_position(view, game->bonus_cell);
        const int pulse = (int)((view.time_ms / 200) % 2);

        draw_frame(renderer, position.x - pulse, position.y - pulse, CELL_SIZE + pulse * 2,
                   CELL_SIZE + pulse * 2, 1, render_bonus_color(game->bonus));
        render_bonus_icon(renderer, theme, game->bonus, position.x + SPRITE_MARGIN, position.y + SPRITE_MARGIN);
    }
}

static void draw_bar(SDL_Renderer *renderer, SDL_Point first, SDL_Point second, int inset, SDL_Color color)
{
    draw_rect(renderer, SDL_min(first.x, second.x) + inset, SDL_min(first.y, second.y) + inset,
              SDL_abs(second.x - first.x) + CELL_SIZE - inset * 2,
              SDL_abs(second.y - first.y) + CELL_SIZE - inset * 2, color);
}

static void draw_link(SDL_Renderer *renderer, struct playfield_view view, struct cell from, struct cell to,
                      enum direction move, float start, float end, int inset, SDL_Color color)
{
    const struct cell direction = cell_equals(from, to) ? (struct cell){0, 0} : view_offset(view, move);
    const SDL_Point source = cell_position(view, from);
    const SDL_Point target = cell_position(view, to);
    const int start_pixels = (int)SDL_roundf(start * CELL_SIZE);
    const int end_pixels = (int)SDL_roundf(end * CELL_SIZE);

    draw_bar(renderer,
             (SDL_Point){source.x + direction.x * start_pixels, source.y + direction.y * start_pixels},
             (SDL_Point){source.x + direction.x * end_pixels, source.y + direction.y * end_pixels}, inset, color);
    draw_bar(renderer,
             (SDL_Point){target.x - direction.x * (CELL_SIZE - start_pixels),
                         target.y - direction.y * (CELL_SIZE - start_pixels)},
             (SDL_Point){target.x - direction.x * (CELL_SIZE - end_pixels),
                         target.y - direction.y * (CELL_SIZE - end_pixels)},
             inset, color);
}

static void draw_segment(SDL_Renderer *renderer, const struct theme *theme, const struct game *game,
                         struct playfield_view view, int index, int inset, const SDL_Color *fill)
{
    const SDL_Color color = fill != nullptr ? *fill : skin_color(view.skin, theme, index);
    const int last = game->length - 1;

    if (index == last) {
        draw_link(renderer, view, game->previous_tail, game->snake[last], game->moves[last], view.progress,
                  1.0f, inset, color);
    } else if (index == 0) {
        draw_link(renderer, view, game->snake[1], game->snake[0], game->moves[0], 0.0f, view.progress, inset,
                  color);
    } else {
        draw_link(renderer, view, game->snake[index + 1], game->snake[index], game->moves[index], 0.0f, 1.0f,
                  inset, color);
    }
}

static void draw_snake_layer(SDL_Renderer *renderer, const struct theme *theme, const struct game *game,
                             struct playfield_view view, int inset, const SDL_Color *fill)
{
    for (int index = game->length - 1; index >= 0; index--) {
        draw_segment(renderer, theme, game, view, index, inset, fill);
    }
}

static void draw_eyes(SDL_Renderer *renderer, const struct theme *theme, const struct game *game,
                      struct playfield_view view)
{
    const struct cell direction = view_offset(view, game->moves[0]);
    const SDL_Point target = cell_position(view, game->snake[0]);
    const int behind = CELL_SIZE - (int)SDL_roundf(view.progress * CELL_SIZE);
    const int center_x = target.x - direction.x * behind + CELL_SIZE / 2 + direction.x * 2;
    const int center_y = target.y - direction.y * behind + CELL_SIZE / 2 + direction.y * 2;

    for (int side = -1; side <= 1; side += 2) {
        const int x = center_x + direction.y * side * 3 - 1;
        const int y = center_y + direction.x * side * 3 - 1;

        if (game->status == GAME_DIED) {
            draw_rect(renderer, x, y, 1, 1, theme->outline);
            draw_rect(renderer, x + 2, y, 1, 1, theme->outline);
            draw_rect(renderer, x + 1, y + 1, 1, 1, theme->outline);
            draw_rect(renderer, x, y + 2, 1, 1, theme->outline);
            draw_rect(renderer, x + 2, y + 2, 1, 1, theme->outline);
        } else {
            draw_rect(renderer, x, y, 3, 3, (SDL_Color){255, 255, 255, 255});
            draw_rect(renderer, x + 1 + direction.x, y + 1 + direction.y, 1, 1, (SDL_Color){20, 20, 30, 255});
        }
    }
}

static void draw_snake(SDL_Renderer *renderer, const struct theme *theme, const struct game *game,
                       struct playfield_view view)
{
    const bool ghost_ending = game->ghost_left_ms < BLINK_THRESHOLD_MS && (view.time_ms / BLINK_PERIOD_MS) % 2 == 0;
    const bool ghost = game->ghost_left_ms > 0 && !ghost_ending;
    const SDL_Color ghost_color = draw_mix(render_bonus_color(BONUS_GHOST), theme->tile_dark, 0.25f);

    draw_snake_layer(renderer, theme, game, view, OUTLINE_INSET, &theme->outline);
    draw_snake_layer(renderer, theme, game, view, BODY_INSET, ghost ? &ghost_color : nullptr);

    for (int i = 2; view.skin == SKIN_PLAIN && i < game->length - 1; i += 2) {
        const SDL_Point position = cell_position(view, game->snake[i]);

        draw_rect(renderer, position.x + SHINE_INSET, position.y + SHINE_INSET, CELL_SIZE - SHINE_INSET * 2,
                  CELL_SIZE - SHINE_INSET * 2, ghost ? render_bonus_color(BONUS_GHOST) : theme->snake_light);
    }

    draw_eyes(renderer, theme, game, view);
}

void render_playfield(SDL_Renderer *renderer, const struct theme *theme, const struct game *game,
                      struct playfield_view view)
{
    const SDL_Rect clip = field_rect(view);

    draw_tiles(renderer, theme, game, view);
    SDL_SetRenderClipRect(renderer, &clip);
    draw_movers(renderer, theme, game, view);
    draw_items(renderer, theme, game, view);
    draw_snake(renderer, theme, game, view);
    draw_portals(renderer, game, view);
    SDL_SetRenderClipRect(renderer, nullptr);
}
