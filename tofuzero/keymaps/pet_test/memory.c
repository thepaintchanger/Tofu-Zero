// SPDX-License-Identifier: GPL-2.0-or-later
// Memory: watch the lights, then press the same keys in the same order.
#include <stdio.h>

#include "app.h"
#include "pet.h"

#define KEYS 9
#define MAX_ROUNDS 99
#define PRESS_MS 250

typedef enum { READY, WATCH, REPEAT, ROUND_DONE, OVER } memory_state_t;

static memory_state_t state;
static uint8_t        pattern[MAX_ROUNDS];
static uint8_t        rounds;   // length of the pattern
static uint8_t        position; // in the pattern, while showing or repeating
static uint8_t        lit;      // key that is on, or KEYS for none
static uint32_t       lit_at, state_at;
static bool           new_record;

static void set_state(memory_state_t next) {
    state    = next;
    state_at = timer_read32();
    lit      = KEYS;
    app_keep_open();
}

static uint8_t score(void) {
    return rounds ? rounds - 1 : 0; // finished rounds
}

static void next_round(void) {
    pattern[rounds++] = random_below(KEYS);
    position          = 0;
    set_state(WATCH);
}

static void memory_open(void) {
    rounds = 0;
    set_state(READY);
}

static void memory_over(uint8_t finished) {
    new_record = finished > pet_best_score(GAME_MEMORY);
    pet_game_over(GAME_MEMORY, finished);
    set_state(OVER);
}

static void memory_tick(void) {
    const uint32_t elapsed = timer_elapsed32(state_at);

    switch (state) {
        case WATCH: {
            app_keep_open();
            // Each step is on for most of its time. Longer patterns go faster.
            const uint16_t step_ms = rounds < 12 ? 600 - rounds * 25 : 300;
            if (elapsed < 600) break; // short pause before it starts
            const uint32_t shown = elapsed - 600;
            position             = MIN(shown / step_ms, rounds);
            lit                  = position < rounds && shown % step_ms < step_ms * 3 / 4 ? pattern[position] : KEYS;
            if (position == rounds) {
                position = 0;
                set_state(REPEAT);
            }
            break;
        }
        case REPEAT:
            if (lit != KEYS && timer_elapsed32(lit_at) >= PRESS_MS) lit = KEYS;
            break;
        case ROUND_DONE:
            if (elapsed < 700) break;
            if (rounds == MAX_ROUNDS) {
                memory_over(MAX_ROUNDS);
            } else {
                next_round();
            }
            break;
        default:
            break;
    }
}

static void memory_key(uint8_t row, uint8_t col) {
    if (state == READY) {
        next_round();
        return;
    }
    if (state != REPEAT) return;

    const uint8_t key = row * MATRIX_COLS + col;
    if (key != pattern[position]) {
        memory_over(score());
        return;
    }
    lit    = key;
    lit_at = timer_read32();
    if (++position == rounds) set_state(ROUND_DONE);
}

static void memory_press(void) {
    if (state == READY || state == OVER) {
        rounds = 0;
        next_round();
    }
}

static void memory_turn(int8_t direction) {}

static void memory_draw(void) {
    char text[22];
    draw_text(1, 1, "MEMORY", 1, true);
    snprintf(text, sizeof(text), "Best %u", pet_best_score(GAME_MEMORY));
    draw_text(SCREEN_W - 1 - text_width(text, 1), 1, text, 1, true);
    draw_fill(0, 10, SCREEN_W, 1);

    // The keys, so the game also works with the lights turned off
    for (uint8_t key = 0; key < KEYS; key++) {
        const bool on = key == lit || state == ROUND_DONE || (state == OVER && key == pattern[position]);
        draw_box(4 + key % 3 * 16, 15 + key / 3 * 16, 15, 15, on);
    }

    const char *title = "", *line = "";
    switch (state) {
        case READY:
            title = "Copy the";
            line  = "lights!";
            break;
        case WATCH:
            title = "Watch...";
            break;
        case REPEAT:
            title = "Your turn";
            break;
        case ROUND_DONE:
            title = "Good!";
            break;
        case OVER:
            title = new_record ? "New best!" : "Oops!";
            break;
    }
    if (state == WATCH || state == REPEAT || state == ROUND_DONE) {
        snprintf(text, sizeof(text), "Round %u", rounds);
        line = text;
    } else if (state == OVER) {
        snprintf(text, sizeof(text), "Score %u", score());
        line = text;
    }
    draw_text_centered(56, 72, 20, title, 1, true);
    draw_text_centered(56, 72, 33, line, 1, true);
    if (state == READY || state == OVER) draw_text_centered(56, 72, 50, "Press knob", 1, true);
}

static void memory_lights(void) {
    for (uint8_t key = 0; key < KEYS; key++) {
        const uint8_t row = key / MATRIX_COLS, col = key % MATRIX_COLS;
        switch (state) {
            case READY:
                light_key(row, col, key * 28, 255, timer_read32() / 200 % KEYS == key);
                break;
            case ROUND_DONE:
                light_key(row, col, 85, 255, true); // green
                break;
            case OVER: // red, with the right key in white
                light_key(row, col, 0, key == pattern[position] ? 0 : 255, true);
                break;
            default:
                light_key(row, col, key * 28, 255, key == lit);
                break;
        }
    }
}

const app_t memory_app = {
    .name       = "Memory",
    .takes_keys = true,
    .open       = memory_open,
    .turn       = memory_turn,
    .press      = memory_press,
    .key        = memory_key,
    .tick       = memory_tick,
    .draw       = memory_draw,
    .lights     = memory_lights,
};
