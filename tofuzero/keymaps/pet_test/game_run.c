// SPDX-License-Identifier: GPL-2.0-or-later
// Run: jump over what cats hate, cucumbers and the vacuum cleaner.
#include "arcade.h"
#include "cat.h"
#include "pet.h"
#include "sprites.h"

#define UNIT 256
#define CAT_X 26
#define CAT_HALF 6 // smaller than it looks, to be kind
#define JUMP 600
#define SECOND_JUMP 480
#define GRAVITY 34
#define START_SPEED 370
#define TOP_SPEED 720
#define MAX_THINGS 4
#define FISH_HEIGHT 20

typedef enum { NOTHING, CUCUMBER, TWO_CUCUMBERS, VACUUM, FISH } thing_kind_t;

typedef struct {
    thing_kind_t kind;
    int32_t      x; // left side, in units
    bool         passed;
} thing_t;

static const uint8_t widths[]  = {0, 6, 12, 16, 10};
static const uint8_t heights[] = {0, 12, 12, 8, 6};

static thing_t  things[MAX_THINGS];
static int32_t  height; // of the paws, in units
static int16_t  fall;   // speed upwards
static uint8_t  jumps;  // since it was on the floor
static uint16_t speed;
static uint32_t distance; // in units
static uint32_t next_at;  // distance of the next thing
static uint32_t jumped_at;

static void start(void) {
    memset(things, 0, sizeof(things));
    height   = 0;
    fall     = 0;
    jumps    = 0;
    speed    = START_SPEED;
    distance = 0;
    next_at  = 60 * UNIT;
}

static void key(uint8_t which) {
    if (jumps >= 2) return;
    fall      = jumps ? SECOND_JUMP : JUMP;
    jumped_at = timer_read32();
    jumps++;
}

static void turn(int8_t direction) {}

static void add_thing(void) {
    for (uint8_t i = 0; i < MAX_THINGS; i++) {
        if (things[i].kind) continue;
        const uint8_t dice = random_below(10);
        things[i].kind     = dice < 4 ? CUCUMBER : dice < 6 ? VACUUM : dice < 8 ? FISH : arcade_points() >= 8 ? TWO_CUCUMBERS : CUCUMBER;
        things[i].x        = SCREEN_W * UNIT;
        things[i].passed   = false;
        break;
    }
    // Room for a jump and a moment to think
    next_at = distance + speed * (48 + random_below(40));
}

static void step(void) {
    if (speed < TOP_SPEED && distance / UNIT % 16 == 0) speed++;
    distance += speed;
    if (distance >= next_at) add_thing();

    if (jumps) {
        fall -= GRAVITY;
        height += fall;
        if (height <= 0) {
            height = 0;
            jumps  = 0;
        }
    }

    for (uint8_t i = 0; i < MAX_THINGS; i++) {
        thing_t *thing = &things[i];
        if (!thing->kind) continue;
        thing->x -= speed;
        const int16_t left = thing->x / UNIT, right = left + widths[thing->kind];
        const int16_t feet  = height / UNIT;
        const bool    meets = left < CAT_X + CAT_HALF && right > CAT_X - CAT_HALF;

        if (thing->kind == FISH) {
            if (meets && feet + 18 > FISH_HEIGHT && feet < FISH_HEIGHT + heights[FISH] && feet > 4) {
                thing->kind = NOTHING;
                arcade_score(3);
            }
        } else if (meets && feet < heights[thing->kind] - 2) {
            arcade_hurt();
            return;
        } else if (!thing->passed && right <= CAT_X - CAT_HALF) {
            thing->passed = true;
            arcade_score(1);
        }
        if (right < 0) thing->kind = NOTHING;
    }
}

static void draw(void) {
    // Grass that moves along
    draw_fill(0, FLOOR + 1, SCREEN_W, 1);
    const int16_t shift = distance / UNIT % 32;
    for (int16_t x = -shift; x < SCREEN_W; x += 32) {
        draw_pixel(x + 3, FLOOR, true);
        draw_pixel(x + 19, FLOOR, true);
        draw_pixel(x + 20, FLOOR - 1, true);
    }
    // Clouds far away go slower
    const int16_t far = distance / UNIT / 4 % 80;
    for (int16_t x = 20 - far; x < SCREEN_W; x += 80) {
        draw_fill(x, 20, 14, 1);
        draw_fill(x + 3, 18, 6, 1);
        draw_fill(x + 42, 26, 10, 1);
    }

    for (uint8_t i = 0; i < MAX_THINGS; i++) {
        const thing_t *thing = &things[i];
        const int16_t  x = thing->x / UNIT, y = FLOOR + 1 - heights[thing->kind];
        if (thing->kind == CUCUMBER || thing->kind == TWO_CUCUMBERS) draw_sprite(x, y, &cucumber, true);
        if (thing->kind == TWO_CUCUMBERS) draw_sprite(x + 6, y, &cucumber, true);
        if (thing->kind == VACUUM) draw_sprite(x, y, &vacuum, true);
        if (thing->kind == FISH) draw_sprite(x, FLOOR - FISH_HEIGHT - heights[FISH], &snack_fish, true);
    }

    if (jumps) {
        cat_draw_small(PLAY_LEAP, CAT_X, height / UNIT, timer_elapsed32(jumped_at));
    } else {
        cat_draw_small(PLAY_WALK, CAT_X, 0, distance / UNIT * 9);
    }
}

static const arcade_t game = {
    .title       = "RUN",
    .help        = "Any key to jump",
    .id          = GAME_RUN,
    .lives       = 1,
    .start       = start,
    .step        = step,
    .turn        = turn,
    .key         = key,
    .knob_is_key = true,
    .draw        = draw,
};

ARCADE_APP(run_app, game, "Run");
