// SPDX-License-Identifier: GPL-2.0-or-later
// Close-ups and play. The knob is your hand: it strokes the cat, or moves a
// feather. Cats set the rules, so watch the ears.
#include "pet_touch.h"

#include "app.h"
#include "cat.h"
#include "pet.h"
#include "sprites.h"

static touch_t  touch;
static uint32_t started;
static uint32_t ended; // when the last scene (bite, goodbye) began
static bool     ending;

touch_t touch_current(void) {
    return touch;
}

// ---- Petting ----

#define FAST_MS 80         // quicker strokes than this annoy it
#define CALM_DOWN_MS 700   // forgets one bit of annoyance in this time
#define NO_STROKE_MS 6000  // you stopped, so it is over
#define BITE_MS 1500

static uint8_t  strokes, annoyance, limit;
static uint32_t stroke_at, calm_at;
static int8_t   hand_x;
static bool     bitten;

static void pet_begin(void) {
    // How much it can take depends on its trust and character
    limit = 16 + pet_hearts() * 4 + random_below(6);
    if (pet_trait() == TRAIT_CUDDLY) limit += 10;
    if (pet_trait() == TRAIT_SHY) limit -= 4;
    if (pet_mood() == MOOD_GRUMPY) limit /= 2;
    strokes   = 0;
    annoyance = 0;
    bitten    = false;
    hand_x    = 0;
    stroke_at = calm_at = timer_read32();
}

static bool is_warning(void) {
    return annoyance * 4 >= limit * 3;
}

static void pet_end(void) {
    pet_petted(strokes, bitten);
    ending = true;
    ended  = timer_read32();
}

static void pet_stroke(int8_t direction) {
    const bool fast = timer_elapsed32(stroke_at) < FAST_MS;
    stroke_at       = timer_read32();
    hand_x          = MAX(-22, MIN(hand_x + direction * 4, 22));
    if (strokes < UINT8_MAX) strokes++;
    annoyance += fast ? 2 : 1;
    if (annoyance >= limit) {
        bitten = true;
        pet_end();
    }
}

static void pet_tick_petting(void) {
    if (timer_elapsed32(calm_at) >= CALM_DOWN_MS) {
        calm_at = timer_read32();
        if (annoyance) annoyance--;
    }
    if (timer_elapsed32(stroke_at) >= NO_STROKE_MS) pet_end();
}

static bool is_purring(void) {
    return touch == TOUCH_PET && strokes >= 5 && !is_warning() && !bitten;
}

static void draw_petting(void) {
    const uint32_t now  = timer_read32();
    const sprite_t *face = &face_open;
    if (bitten) {
        face = &face_bite;
    } else if (ending) {
        face = strokes >= 4 ? &face_happy : &face_open;
    } else if (is_warning()) {
        face = &face_warn;
    } else if (strokes >= 10) {
        face = &face_happy;
    } else if (strokes >= 7) {
        face = &face_closed;
    } else if (strokes >= 4) {
        face = &face_half;
    } else if (strokes >= 1) {
        face = &face_soft;
    }
    // Purring makes it tremble a little
    const int16_t shake = is_purring() && now / 60 % 2 ? 1 : 0;
    draw_sprite(0, shake, face, true);

    if (bitten) {
        draw_text(1, 1, "Ouch!", 1, true);
    } else if (ending) {
        if (strokes >= 4) draw_sprite(6, 20 - MIN(timer_elapsed32(ended) / 80, 16), &heart, true);
    } else {
        const int16_t x = 57 + hand_x, y = 6 + (hand_x < 0 ? -hand_x : hand_x) / 8;
        for (int8_t dx = -1; dx <= 1; dx++) {
            for (int8_t dy = -1; dy <= 1; dy++) draw_sprite(x + dx, y + dy, &hand, false);
        }
        draw_sprite(x, y, &hand, true);
    }
    if (is_purring() && !ending) {
        const int16_t rise = now / 90 % 24;
        draw_text(1, 34 - rise, "prr", 1, true);
        draw_text(108, 40 - (rise + 12) % 24, "prr", 1, true);
    }
}

// ---- Feather ----

#define LEAP_MS 460
#define LAND_MS 700
#define MAX_CATCHES 5
#define PLAY_TIME_MS 60000
#define BORED_MS 4000

typedef enum { HUNT_STALK, HUNT_CROUCH, HUNT_LEAP, HUNT_CAUGHT, HUNT_MISSED } hunt_t;

static hunt_t   hunt;
static uint32_t hunt_at, wait_ms, moved_at, walk_at;
static int16_t  feather_x, cat_x, from_x, to_x;
static uint8_t  catches, leaps;
static bool     faces_left;

static void set_hunt(hunt_t next) {
    hunt    = next;
    hunt_at = timer_read32();
}

static void feather_begin(void) {
    feather_x = 100;
    cat_x     = 34;
    catches = leaps = 0;
    faces_left      = false;
    moved_at        = timer_read32();
    set_hunt(HUNT_STALK);
}

static void feather_end(void) {
    pet_played(catches, leaps);
    ending = true;
    ended  = timer_read32();
}

static void feather_tick(void) {
    const uint32_t t        = timer_elapsed32(hunt_at);
    const int16_t  distance = feather_x > cat_x ? feather_x - cat_x : cat_x - feather_x;

    switch (hunt) {
        case HUNT_STALK:
            if (timer_elapsed32(moved_at) > BORED_MS) break; // a dead feather is no fun
            faces_left = feather_x < cat_x;
            if (distance > 48) {
                if (timer_elapsed32(walk_at) >= 30) {
                    walk_at = timer_read32();
                    cat_x += faces_left ? -1 : 1;
                }
            } else {
                wait_ms = 700 + random_below(12) * 100;
                set_hunt(HUNT_CROUCH);
            }
            break;
        case HUNT_CROUCH:
            faces_left = feather_x < cat_x;
            if (distance > 60) {
                set_hunt(HUNT_STALK);
            } else if (t >= wait_ms && timer_elapsed32(moved_at) < 1500) {
                from_x = cat_x;
                to_x   = feather_x; // no steering in the air
                leaps++;
                set_hunt(HUNT_LEAP);
            } else if (timer_elapsed32(moved_at) > BORED_MS) {
                set_hunt(HUNT_STALK);
            }
            break;
        case HUNT_LEAP: {
            const int16_t reach = faces_left ? -cat_reach() : cat_reach();
            const int16_t land  = MAX(20, MIN(to_x - reach, SCREEN_W - 20));
            cat_x               = from_x + (land - from_x) * (int32_t)MIN(t, LEAP_MS) / LEAP_MS;
            if (t < LEAP_MS) break;
            const int16_t off = feather_x > to_x ? feather_x - to_x : to_x - feather_x;
            if (off <= 9) {
                catches++;
                set_hunt(HUNT_CAUGHT);
            } else {
                set_hunt(HUNT_MISSED);
            }
            break;
        }
        case HUNT_CAUGHT:
        case HUNT_MISSED:
            if (t < LAND_MS) break;
            if (catches >= MAX_CATCHES) {
                feather_end();
            } else {
                set_hunt(HUNT_STALK);
            }
            break;
    }
    if (!ending && hunt == HUNT_STALK && timer_elapsed32(started) >= PLAY_TIME_MS) feather_end();
}

static void draw_feather_game(void) {
    const uint32_t now = timer_read32(), t = timer_elapsed32(hunt_at);
    const bool     bored = hunt == HUNT_STALK && timer_elapsed32(moved_at) > BORED_MS;

    for (uint8_t i = 0; i < SCREEN_W; i += 2) draw_pixel(i, FLOOR + 1, true);
    for (uint8_t i = 0; i < MAX_CATCHES; i++) draw_sprite(i * 9, 1, i < catches ? &heart : &heart_empty, true);

    // The feather hangs from a string, and lies on the floor when caught
    const bool    caught = hunt == HUNT_CAUGHT;
    const int16_t swing  = now / 300 % 2;
    const int16_t y      = caught ? FLOOR - 11 : 36 + swing;
    for (int16_t i = 0; i < y; i += 2) draw_pixel(feather_x, i, true);

    play_pose_t pose   = PLAY_CROUCH;
    int16_t     height = 0;
    if (ending) {
        pose = PLAY_STAND;
    } else if (bored) {
        pose = PLAY_BORED;
    } else if (hunt == HUNT_STALK) {
        pose = PLAY_WALK;
    } else if (hunt == HUNT_LEAP) {
        const int32_t time = MIN(t, LEAP_MS);
        pose               = PLAY_LEAP;
        height             = 4 * 12 * time * (LEAP_MS - time) / (LEAP_MS * LEAP_MS);
    } else if (hunt == HUNT_CAUGHT || hunt == HUNT_MISSED) {
        pose = PLAY_LAND;
    }
    cat_draw_playing(pose, cat_x, height, faces_left, hunt == HUNT_LEAP ? t : now);
    draw_sprite(feather_x - 4, y, &feather, true);

    if (caught) draw_text(100, 1, "Got!", 1, true);
    if (hunt == HUNT_MISSED) draw_text(94, 1, "Miss!", 1, true);
    if (bored) draw_text(88, 1, "Bored?", 1, true);
}

// ---- Slow blink ----

// Cats close their eyes slowly at someone they trust. Do it back!
#define BLINK_MS 7600

void draw_slow_blink(uint32_t time) {
    const uint32_t  t    = time % 3800;
    const sprite_t *face = &face_open;
    if (t > 1200 && t <= 1500) face = &face_soft;
    if (t > 1500 && t <= 1900) face = &face_half;
    if (t > 1900 && t <= 2900) face = &face_closed;
    if (t > 2900 && t <= 3200) face = &face_half;
    if (t > 3200 && t <= 3500) face = &face_soft;
    draw_sprite(0, 0, face, true);
}

static void draw_blink(void) {
    if (ending) {
        draw_sprite(0, 0, &face_happy, true);
        const int16_t rise = timer_elapsed32(ended) / 70;
        draw_sprite(6, 40 - rise, &heart, true);
        draw_sprite(115, 34 - rise, &heart, true);
        return;
    }
    draw_slow_blink(timer_elapsed32(started));
    draw_text_centered(0, SCREEN_W, 1, "Blink?", 1, true);
}

// ---- All of them ----

void touch_start(touch_t what) {
    touch   = what;
    started = timer_read32();
    ending  = false;
    if (what == TOUCH_PET) pet_begin();
    if (what == TOUCH_FEATHER) feather_begin();
}

void touch_stop(void) {
    // Leaving early still counts for what you did
    if (!ending && touch == TOUCH_PET) pet_petted(strokes, false);
    if (!ending && touch == TOUCH_FEATHER) pet_played(catches, leaps);
    touch  = TOUCH_NONE;
    ending = false;
}

void touch_tick(void) {
    if (touch == TOUCH_NONE) return;
    // Its blink must not keep the screen on when nobody is there
    if (touch != TOUCH_BLINK) app_keep_open();
    if (ending) {
        if (timer_elapsed32(ended) >= BITE_MS) touch_stop();
        return;
    }
    if (touch == TOUCH_PET) pet_tick_petting();
    if (touch == TOUCH_FEATHER) feather_tick();
    if (touch == TOUCH_BLINK && timer_elapsed32(started) >= BLINK_MS) touch_stop();
}

void touch_turn(int8_t direction) {
    if (ending) return;
    if (touch == TOUCH_PET) pet_stroke(direction);
    if (touch == TOUCH_FEATHER) {
        feather_x = MAX(8, MIN(feather_x + direction * 6, SCREEN_W - 9));
        moved_at  = timer_read32();
    }
    if (touch == TOUCH_BLINK) touch_stop();
}

void touch_press(void) {
    if (ending) return;
    if (touch == TOUCH_PET) pet_end();
    if (touch == TOUCH_FEATHER) feather_end();
    if (touch == TOUCH_BLINK) {
        pet_blinked_back();
        ending = true;
        ended  = timer_read32();
    }
}

void touch_draw(void) {
    if (touch == TOUCH_PET) draw_petting();
    if (touch == TOUCH_FEATHER) draw_feather_game();
    if (touch == TOUCH_BLINK) draw_blink();
}

void touch_lights(void) {
    const bool red  = touch == TOUCH_PET && bitten;
    const bool warm = is_purring() || (touch == TOUCH_BLINK && ending);
    if (!red && !warm) return;
    // Purring glows in and out, about as fast as a cat breathes
    const uint16_t phase = timer_read32() / 6 % 256;
    const uint8_t  glow  = phase < 128 ? 255 - phase : phase;
    for (uint8_t row = 0; row < KNOB_ROW; row++) {
        for (uint8_t col = 0; col < MATRIX_COLS; col++) light_key_level(row, col, red ? 0 : 20, 255, red ? 255 : glow);
    }
}
