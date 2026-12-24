// SPDX-License-Identifier: GPL-2.0-or-later
// Clouds: the cat bounces from cloud to cloud. Steer it, and get high.
#include "arcade.h"
#include "pet.h"
#include "sprites.h"

#define UNIT 256
#define JUMP 610  // speed right after a bounce, in units for each step
#define GRAVITY 26
#define CLICK 8
#define CLOUDS 7
#define CLOUD_W 20
#define GAP 13        // height between two clouds. A bounce is 27 high.
#define REACH 38      // sideways distance between two clouds
#define CAT_HALF 5
#define CAT_H 13
#define CAMERA 34     // the cat stays below this height on the screen
#define FIELD_BOTTOM SCREEN_H

typedef struct {
    int16_t x;      // middle
    int32_t height; // above the ground, in pixels
    int8_t  drift;  // moves sideways
    bool    thin;   // falls apart after one bounce
    bool    gone;
    bool    fish;
} cloud_t;

static cloud_t clouds[CLOUDS];
static uint8_t top; // index of the highest cloud
static int32_t height, camera; // of the feet and the lower edge of the screen
static int16_t speed;
static int16_t x, target_x; // target is how far it still has to go
static uint16_t landed;     // clouds climbed so far
static uint8_t  steps;

static int16_t wrap(int16_t value) {
    return (value + SCREEN_W) % SCREEN_W;
}

static void add_cloud(void) {
    const cloud_t *below = &clouds[top];
    top                  = (top + 1) % CLOUDS;
    cloud_t *cloud       = &clouds[top];

    const uint16_t number = below->height / GAP + 1;
    int16_t        where  = below->x + random_below(2 * REACH + 1) - REACH;
    if (where < CLOUD_W / 2) where = CLOUD_W - where;
    if (where > SCREEN_W - CLOUD_W / 2) where = 2 * SCREEN_W - CLOUD_W - where;

    cloud->x      = where;
    cloud->height = below->height + GAP;
    // Harder clouds come later, and never two in a row that vanish
    cloud->drift = number > 15 && random_below(5) == 0 ? (random_below(2) ? 1 : -1) : 0;
    cloud->thin  = number > 8 && !below->thin && random_below(4) == 0;
    cloud->gone  = false;
    cloud->fish  = number > 3 && random_below(6) == 0;
}

static void start(void) {
    memset(clouds, 0, sizeof(clouds));
    top         = 0;
    clouds[0].x = SCREEN_W / 2;
    for (uint8_t i = 1; i < CLOUDS; i++) add_cloud();
    height   = 0;
    camera   = -6;
    speed    = JUMP;
    x        = SCREEN_W / 2;
    target_x = 0;
    landed   = 0;
    steps    = 0;
}

static void turn(int8_t direction) {
    target_x = MAX(-60, MIN(target_x + direction * CLICK, 60));
}

static bool is_over(const cloud_t *cloud, int16_t half) {
    int16_t off = x > cloud->x ? x - cloud->x : cloud->x - x;
    if (off > SCREEN_W / 2) off = SCREEN_W - off;
    return off <= half;
}

static void step(void) {
    steps++;
    const int8_t move = MAX(-3, MIN(target_x, 3));
    target_x -= move;
    x = wrap(x + move);

    const int32_t before = height;
    speed -= GRAVITY;
    height += speed;

    for (uint8_t i = 0; i < CLOUDS; i++) {
        cloud_t *cloud = &clouds[i];
        if (cloud->drift && steps % 2) {
            cloud->x += cloud->drift;
            if (cloud->x <= CLOUD_W / 2 || cloud->x >= SCREEN_W - CLOUD_W / 2) cloud->drift = -cloud->drift;
        }
        const int32_t level = cloud->height * UNIT;
        if (cloud->fish && is_over(cloud, 9) && height < level + 9 * UNIT && height + CAT_H * UNIT > level) {
            cloud->fish = false;
            arcade_score(3);
        }
        // It only lands while it falls through the top of a cloud
        if (cloud->gone || speed >= 0 || before < level || height > level || !is_over(cloud, CLOUD_W / 2 + 3)) continue;
        height      = level;
        speed       = JUMP;
        cloud->gone = cloud->thin;
        const uint16_t number = cloud->height / GAP;
        if (number > landed) {
            arcade_score(number - landed);
            landed = number;
        }
        break;
    }

    const int32_t seen = height / UNIT - CAMERA;
    if (seen > camera) camera = seen;
    // Clouds that left the screen come back at the top
    while (clouds[(top + 1) % CLOUDS].height < camera - 4) add_cloud();
    if (height / UNIT < camera - CAT_H) arcade_hurt();
}

static int16_t to_y(int32_t at) {
    return FIELD_BOTTOM - 1 - (at - camera);
}

static void draw(void) {
    for (uint8_t i = 0; i < CLOUDS; i++) {
        const cloud_t *cloud = &clouds[i];
        const int16_t  left = cloud->x - CLOUD_W / 2, y = to_y(cloud->height) + 1;
        if (cloud->fish) draw_sprite(cloud->x - 5, y - 8, &snack_fish, true);
        if (cloud->gone) continue;
        if (cloud->thin) { // dotted
            for (uint8_t j = 0; j < CLOUD_W; j++) draw_pixel(left + j, y + j % 2, true);
        } else {
            draw_fill(left, y, CLOUD_W, 1);
            draw_fill(left + 1, y + 1, CLOUD_W - 2, 1);
            draw_fill(left + 3, y + 2, 5, 1);
            draw_fill(left + 11, y + 2, 6, 1);
        }
    }
    // Drawn twice when it goes through the side
    const sprite_t *cat = speed > 0 ? &jumper_up : &jumper_down;
    const int16_t   y   = to_y(height / UNIT) - CAT_H + 1;
    draw_sprite(x - CAT_HALF, y, cat, true);
    if (x < CAT_HALF + 1) draw_sprite(x - CAT_HALF + SCREEN_W, y, cat, true);
    if (x > SCREEN_W - CAT_HALF - 2) draw_sprite(x - CAT_HALF - SCREEN_W, y, cat, true);
}

static const arcade_t game = {
    .title = "CLOUDS",
    .help  = "Turn to steer",
    .id    = GAME_CLOUDS,
    .lives = 1,
    .start = start,
    .step  = step,
    .turn  = turn,
    .draw  = draw,
};

ARCADE_APP(clouds_app, game, "Clouds");
