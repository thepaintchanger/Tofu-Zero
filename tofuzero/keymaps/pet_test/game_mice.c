// SPDX-License-Identifier: GPL-2.0-or-later
// Mice: they peek out of nine holes, one for each key. Press the green keys
// before they hide again, and leave the red dog alone.
#include "arcade.h"
#include "pet.h"
#include "sprites.h"

#define HOLES 9

typedef enum { EMPTY, MOUSE, DOG, CAUGHT } hole_t;

static hole_t  holes[HOLES];
static uint8_t left[HOLES]; // steps until it hides
static uint8_t wait;

static void start(void) {
    memset(holes, EMPTY, sizeof(holes));
    wait = 25;
}

static void turn(int8_t direction) {}

static uint8_t level(void) {
    return MIN(arcade_points() / 3, 15);
}

static void key(uint8_t which) {
    switch (holes[which]) {
        case MOUSE:
            holes[which] = CAUGHT;
            left[which]  = 12;
            arcade_score(1);
            break;
        case CAUGHT:
            break; // pressed twice, that's fine
        default:
            holes[which] = EMPTY;
            arcade_hurt();
            break;
    }
}

static void step(void) {
    for (uint8_t i = 0; i < HOLES; i++) {
        if (holes[i] == EMPTY || --left[i]) continue;
        const bool escaped = holes[i] == MOUSE;
        holes[i]           = EMPTY;
        if (escaped) arcade_hurt();
        if (arcade_is_over()) return;
    }

    if (--wait) return;
    wait = 50 - level() * 2 + random_below(15);

    const uint8_t hole = random_below(HOLES);
    if (holes[hole] != EMPTY) return;
    holes[hole] = arcade_points() >= 4 && random_below(4) == 0 ? DOG : MOUSE;
    left[hole]  = 75 - level() * 3; // 1.5 seconds, later 0.6
}

static void draw(void) {
    for (uint8_t i = 0; i < HOLES; i++) {
        const int16_t x = 22 + i % 3 * 30, y = 13 + i / 3 * 17;
        if (holes[i] == MOUSE) draw_sprite(x + 6, y + 2, &mouse_peek, true);
        if (holes[i] == DOG) draw_sprite(x + 6, y + 2, &dog_peek, true);
        if (holes[i] == CAUGHT) draw_sprite(x + 8, y + 4, &heart, true);
        // The rim of the hole
        draw_fill(x + 2, y + 12, 20, 1);
        draw_fill(x, y + 13, 24, 1);
        draw_fill(x + 2, y + 14, 20, 1);
    }
}

static void lights(void) {
    for (uint8_t i = 0; i < HOLES; i++) light_key(i / 3, i % 3, holes[i] == DOG ? 0 : 85, 255, holes[i] == MOUSE || holes[i] == DOG);
}

static const arcade_t game = {
    .title  = "MICE",
    .help   = "Press green keys",
    .id     = GAME_MICE,
    .lives  = 3,
    .start  = start,
    .step   = step,
    .turn   = turn,
    .key    = key,
    .draw   = draw,
    .lights = lights,
};

ARCADE_APP(mice_app, game, "Mice");
