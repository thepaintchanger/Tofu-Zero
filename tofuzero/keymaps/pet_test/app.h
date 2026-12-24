// SPDX-License-Identifier: GPL-2.0-or-later
// An app is a full screen that takes over the knob: the pet, or a game.
#pragma once

#include "display.h"
#include "tofuzero.h"

enum app_keycodes {
    TZ_PET = TZ_KEYMAP_RANGE,
    TZ_SNAKE,
    TZ_MEMORY,
    TZ_GAMES,
};

typedef struct {
    const char *name;
    bool        takes_keys; // false: keys keep doing their normal job
    void (*open)(void);
    void (*close)(void);
    void (*turn)(int8_t direction);
    void (*press)(void); // knob button
    void (*key)(uint8_t row, uint8_t col);
    void (*tick)(void); // called all the time
    void (*draw)(void);
    void (*lights)(void); // draws over the normal lights
} app_t;

extern const app_t pet_app;
extern const app_t games_app; // to choose a game
extern const app_t snake_app;
extern const app_t memory_app;
extern const app_t snacks_app;
extern const app_t clouds_app;
extern const app_t run_app;
extern const app_t mice_app;

void app_open(const app_t *app);
void app_close(void);
void app_keep_open(void); // restart the countdown that closes an unused app

uint8_t random_below(uint8_t limit);

// Light of one key, bright enough to see even when the lights are set low
void light_key(uint8_t row, uint8_t col, uint8_t hue, uint8_t sat, bool on);
void light_key_level(uint8_t row, uint8_t col, uint8_t hue, uint8_t sat, uint8_t level);
