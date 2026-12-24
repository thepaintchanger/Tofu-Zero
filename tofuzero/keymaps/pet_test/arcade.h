// SPDX-License-Identifier: GPL-2.0-or-later
// What the arcade games share: start, pause, lives, score, messages, lights.
#pragma once

#include "app.h"

#define ARCADE_STEP_MS 20
#define ARCADE_TOP 12 // first row below the header

typedef struct {
    const char *title;
    const char *help; // shown before the start, 17 letters at most
    uint8_t     id;   // GAME_...
    uint8_t     lives;
    void (*start)(void);
    void (*step)(void); // 50 times a second
    void (*turn)(int8_t direction);
    void (*key)(uint8_t key); // 0 to 8, or NULL
    bool knob_is_key;         // pressing the knob counts as a key, instead of a pause
    void (*draw)(void);
    void (*lights)(void); // or NULL
} arcade_t;

void arcade_open(const arcade_t *game);
void arcade_close(void);
void arcade_turn(int8_t direction);
void arcade_press(void);
void arcade_key(uint8_t row, uint8_t col);
void arcade_tick(void);
void arcade_draw(void);
void arcade_lights(void);

// For the games
void     arcade_score(uint8_t points); // flashes green
void     arcade_hurt(void);            // flashes red, and ends the game after the last life
uint16_t arcade_points(void);
bool     arcade_is_over(void);

void arcade_header(const char *title, uint16_t score, uint8_t id);
void arcade_message(const char *title, const char *line);

// Makes the app of a game. Only the first screen is different.
#define ARCADE_APP(app, game, label)     \
    static void open_this_game(void) {   \
        arcade_open(&game);              \
    }                                    \
    const app_t app = {                  \
        .name       = label,             \
        .takes_keys = true,              \
        .open       = open_this_game,    \
        .close      = arcade_close,      \
        .turn       = arcade_turn,       \
        .press      = arcade_press,      \
        .key        = arcade_key,        \
        .tick       = arcade_tick,       \
        .draw       = arcade_draw,       \
        .lights     = arcade_lights,     \
    }
