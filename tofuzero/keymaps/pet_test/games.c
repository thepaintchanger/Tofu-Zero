// SPDX-License-Identifier: GPL-2.0-or-later
// Choosing a game with the knob.
#include <stdio.h>

#include "app.h"
#include "pet.h"
#include "sprites.h"

static const struct {
    const app_t    *app;
    uint8_t         id;
    const sprite_t *picture;
} games[] = {
    {&snacks_app, GAME_SNACKS, &chubby_open}, {&clouds_app, GAME_CLOUDS, &jumper_up}, {&run_app, GAME_RUN, &cucumber},
    {&mice_app, GAME_MICE, &mouse_peek},      {&snake_app, GAME_SNAKE, &icon_snake},  {&memory_app, GAME_MEMORY, &icon_memory},
};
#define GAMES ARRAY_SIZE(games)

static uint8_t chosen; // stays on the last game that you played

static void games_turn(int8_t direction) {
    chosen = (chosen + GAMES + direction) % GAMES;
}

static void games_press(void) {
    app_open(games[chosen].app);
}

static void games_draw(void) {
    char text[22];
    draw_text(1, 1, "GAMES", 1, true);
    snprintf(text, sizeof(text), "%u/%u", chosen + 1, (unsigned)GAMES);
    draw_text(SCREEN_W - 1 - text_width(text, 1), 1, text, 1, true);
    draw_fill(0, 10, SCREEN_W, 1);

    const sprite_t *picture = games[chosen].picture;
    const int16_t   hop     = timer_read32() / 400 % 2;
    draw_sprite((SCREEN_W - picture->width) / 2, 29 - picture->height - hop, picture, true);
    draw_title(14, SCREEN_W - 28, 34, games[chosen].app->name);
    draw_text(4, 37, "<", 1, true);
    draw_text(SCREEN_W - 9, 37, ">", 1, true);
    snprintf(text, sizeof(text), "Best %u", pet_best_score(games[chosen].id));
    draw_text_centered(0, SCREEN_W, 55, text, 1, true);
}

const app_t games_app = {
    .name  = "Games",
    .turn  = games_turn,
    .press = games_press,
    .draw  = games_draw,
};
