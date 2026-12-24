// SPDX-License-Identifier: GPL-2.0-or-later
#include "arcade.h"

#include <stdio.h>

#include "pet.h"
#include "sprites.h"

#define FLASH_MS 250
#define MAX_LATE_STEPS 5   // after a slow moment, don't rush to catch up
#define AWAY_MS 20000      // nobody is playing, so it pauses
#define OVER_LOCK_MS 600   // so that a late key press doesn't skip the score

typedef enum { READY, PLAYING, PAUSED, OVER } arcade_state_t;

static const arcade_t *game;
static arcade_state_t  state;
static uint16_t        points;
static uint8_t         lives;
static bool            new_record;
static uint32_t        step_at, over_at, flash_at, input_at;
static uint8_t         flash_hue;
static bool            flashing;

static void flash(uint8_t hue) {
    flashing  = true;
    flash_hue = hue;
    flash_at  = timer_read32();
}

static void reset(void) {
    points   = 0;
    lives    = game->lives;
    flashing = false;
    state    = READY;
    game->start();
}

static void play(void) {
    if (state == OVER) reset();
    state   = PLAYING;
    step_at = input_at = timer_read32();
}

static bool is_locked(void) {
    return state == OVER && timer_elapsed32(over_at) < OVER_LOCK_MS;
}

// ---- For the games ----

void arcade_score(uint8_t more) {
    points += more;
    flash(85);
}

void arcade_hurt(void) {
    if (state != PLAYING) return;
    flash(0);
    if (lives) lives--;
    if (lives) return;
    state      = OVER;
    over_at    = timer_read32();
    new_record = points > pet_best_score(game->id);
    pet_game_over(game->id, points);
}

uint16_t arcade_points(void) {
    return points;
}

bool arcade_is_over(void) {
    return state == OVER;
}

// ---- The app ----

void arcade_open(const arcade_t *which) {
    game = which;
    reset();
}

void arcade_close(void) {
    // Leaving halfway still saves a record
    if (state == PLAYING || state == PAUSED) pet_game_over(game->id, points);
    state = READY;
}

void arcade_turn(int8_t direction) {
    input_at = timer_read32();
    if (state == OVER) return;
    if (state != PLAYING) play();
    game->turn(direction);
}

void arcade_press(void) {
    input_at = timer_read32();
    if (is_locked()) return;
    if (state != PLAYING) {
        play();
    } else if (game->knob_is_key) {
        game->key(0);
    } else {
        state = PAUSED;
    }
}

void arcade_key(uint8_t row, uint8_t col) {
    input_at = timer_read32();
    if (is_locked()) return;
    if (state != PLAYING) {
        play();
    } else if (game->key) {
        game->key(row * MATRIX_COLS + col);
    }
}

void arcade_tick(void) {
    if (flashing && timer_elapsed32(flash_at) >= FLASH_MS) flashing = false;
    if (state != PLAYING) return;
    if (timer_elapsed32(input_at) >= AWAY_MS) {
        state = PAUSED;
        return;
    }
    app_keep_open();
    for (uint8_t i = 0; i < MAX_LATE_STEPS && state == PLAYING && timer_elapsed32(step_at) >= ARCADE_STEP_MS; i++) {
        step_at += ARCADE_STEP_MS;
        game->step();
    }
    if (timer_elapsed32(step_at) >= ARCADE_STEP_MS) step_at = timer_read32();
}

// ---- Drawing ----

void arcade_header(const char *title, uint16_t score, uint8_t id) {
    char text[22];
    snprintf(text, sizeof(text), "%s %u", title, score);
    draw_text(1, 1, text, 1, true);
    snprintf(text, sizeof(text), "Best %u", pet_best_score(id));
    draw_text(SCREEN_W - 1 - text_width(text, 1), 1, text, 1, true);
}

void arcade_message(const char *title, const char *line) {
    // Black box with a border, so the text stays readable
    for (uint8_t y = 20; y < 56; y++) {
        for (uint8_t x = 9; x < 119; x++) draw_pixel(x, y, false);
    }
    draw_box(10, 21, 108, 34, false);
    draw_text_centered(10, 108, 27, title, 1, true);
    draw_text_centered(10, 108, 41, line, 1, true);
}

void arcade_draw(void) {
    char text[22];
    game->draw();

    // The games draw first, and may stick out above the field
    for (uint8_t y = 0; y < ARCADE_TOP - 1; y++) {
        for (uint8_t x = 0; x < SCREEN_W; x++) draw_pixel(x, y, false);
    }
    draw_fill(0, 10, SCREEN_W, 1);
    if (state == PLAYING && game->lives > 1) {
        snprintf(text, sizeof(text), "%s %u", game->title, points);
        draw_text(1, 1, text, 1, true);
        for (uint8_t i = 0; i < game->lives; i++) draw_sprite(SCREEN_W - 8 - i * 9, 1, i < lives ? &heart : &heart_empty, true);
    } else {
        arcade_header(game->title, points, game->id);
    }

    if (state == READY) arcade_message(game->help, "Press to start");
    if (state == PAUSED) arcade_message("Paused", "Press to go on");
    if (state == OVER) {
        snprintf(text, sizeof(text), new_record ? "New best: %u!" : "Score: %u", points);
        arcade_message(text, "Press to retry");
    }
}

void arcade_lights(void) {
    if (!flashing && state == PLAYING && game->lights) {
        game->lights();
        return;
    }
    for (uint8_t row = 0; row < KNOB_ROW; row++) {
        for (uint8_t col = 0; col < MATRIX_COLS; col++) light_key(row, col, flash_hue, 255, flashing);
    }
}
