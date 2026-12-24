// SPDX-License-Identifier: GPL-2.0-or-later
// Snacks: food falls from the sky. Catch it with your mouth, but not the bombs.
#include "arcade.h"
#include "pet.h"
#include "sprites.h"

#define UNIT 16 // positions are in 1/16 pixel
#define MAX_ITEMS 5
#define FACE_Y 49
#define FACE_HALF 9
#define CLICK 9      // pixels for each click of the knob
#define MOUTH_MS 260 // the mouth stays closed to chew

static const sprite_t *const snacks[] = {&snack_fish, &snack_chicken, &snack_cheese};

typedef struct {
    const sprite_t *picture; // NULL when free
    int16_t         x, y;    // middle and top, y in units
    uint8_t         speed;   // units in each step
} item_t;

static item_t   items[MAX_ITEMS];
static int16_t  face_x, target_x;
static uint8_t  wait; // steps until the next one falls
static uint8_t  dropped;
static uint32_t ate_at, hurt_at;
static bool     chewing, hurt;

static void start(void) {
    memset(items, 0, sizeof(items));
    face_x = target_x = SCREEN_W / 2;
    wait              = 20;
    dropped           = 0;
    chewing = hurt = false;
}

static void turn(int8_t direction) {
    target_x = MAX(FACE_HALF, MIN(target_x + direction * CLICK, SCREEN_W - 1 - FACE_HALF));
}

static uint8_t level(void) {
    return MIN(arcade_points() / 5, 12);
}

static void drop_one(void) {
    for (uint8_t i = 0; i < MAX_ITEMS; i++) {
        item_t *item = &items[i];
        if (item->picture) continue;
        dropped++;
        // Every fourth or so is a bomb, but not the first few
        const bool is_bomb = dropped > 4 && random_below(4) == 0;
        item->picture      = is_bomb ? &bomb : snacks[random_below(ARRAY_SIZE(snacks))];
        item->x            = 8 + random_below(SCREEN_W - 16);
        item->y            = (ARCADE_TOP - 10) * UNIT;
        item->speed        = 6 + level() + random_below(4);
        return;
    }
}

static void bump(void) {
    hurt    = true;
    hurt_at = timer_read32();
    arcade_hurt();
}

static void step(void) {
    // The face glides to where the knob points
    const int16_t way = target_x - face_x;
    face_x += way > 4 ? 4 : way < -4 ? -4 : way;

    if (wait) {
        wait--;
    } else {
        drop_one();
        wait = 62 - level() * 3 + random_below(12);
    }

    for (uint8_t i = 0; i < MAX_ITEMS; i++) {
        item_t *item = &items[i];
        if (!item->picture) continue;
        item->y += item->speed;
        const int16_t bottom = item->y / UNIT + item->picture->height;
        const int16_t off    = item->x > face_x ? item->x - face_x : face_x - item->x;
        const bool    is_bad = item->picture == &bomb;

        if (bottom > FACE_Y + 5 && bottom < SCREEN_H && off <= (is_bad ? 8 : 12)) {
            item->picture = NULL;
            if (is_bad) {
                bump();
            } else {
                chewing = true;
                ate_at  = timer_read32();
                arcade_score(1);
            }
        } else if (bottom >= SCREEN_H + 2) {
            item->picture = NULL;
            if (!is_bad) bump(); // what a waste
        }
        if (arcade_is_over()) return;
    }
}

static void draw(void) {
    if (chewing && timer_elapsed32(ate_at) >= MOUTH_MS) chewing = false;
    if (hurt && timer_elapsed32(hurt_at) >= MOUTH_MS * 2) hurt = false;

    const sprite_t *face = hurt || arcade_is_over() ? &chubby_sad : chewing ? &chubby_closed : &chubby_open;
    draw_sprite(face_x - FACE_HALF, FACE_Y, face, true);
    for (uint8_t i = 0; i < MAX_ITEMS; i++) {
        const item_t *item = &items[i];
        if (item->picture) draw_sprite(item->x - item->picture->width / 2, item->y / UNIT, item->picture, true);
    }
}

static const arcade_t game = {
    .title = "SNACKS",
    .help  = "Catch the food!",
    .id    = GAME_SNACKS,
    .lives = 3,
    .start = start,
    .step  = step,
    .turn  = turn,
    .draw  = draw,
};

ARCADE_APP(snacks_app, game, "Snacks");
