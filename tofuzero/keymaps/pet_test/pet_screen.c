// SPDX-License-Identifier: GPL-2.0-or-later
// The room of the pet, with a row of things to do.
#include <stdio.h>

#include "app.h"
#include "cat.h"
#include "pet.h"
#include "pet_name.h"
#include "pet_touch.h"
#include "sprites.h"

#define NOTE_MS 1500
#define BLINK_AFTER_MS 8000 // without touching the knob
#define BLINK_EVERY_MS 25000

static const sprite_t *const gift_sprites[] = {&gift_leaf, &gift_button, &gift_mouse, &gift_shell, &gift_bow, &gift_star};

// ---- Room ----

static void draw_window(void) {
    const int16_t  x = 49, y = 13, w = 30, h = 19;
    const uint32_t now = timer_read32();
    draw_box(x, y, w, h, false);
    draw_fill(x - 2, y + h, w + 4, 1); // sill

    if (pet_asleep()) { // night
        static const uint8_t moon[] = {0x3C, 0x0E, 0x07, 0x07, 0x07, 0x8F, 0x7E, 0x3C}; // one byte for each row
        for (uint8_t i = 0; i < 8; i++) {
            for (uint8_t j = 0; j < 8; j++) {
                if (moon[i] & (1 << j)) draw_pixel(x + 18 + j, y + 3 + i, true);
            }
        }
        static const uint8_t stars[][2] = {{4, 4}, {9, 9}, {5, 14}, {13, 13}, {24, 14}};
        for (uint8_t i = 0; i < ARRAY_SIZE(stars); i++) {
            if ((now / 700 + i) % 5) draw_pixel(x + stars[i][0], y + stars[i][1], true);
        }
    } else if (pet_mood() >= MOOD_GRUMPY) { // rain
        for (uint8_t i = 0; i < 9; i++) {
            const uint8_t fall = (now / 60 + i * 7) % 15;
            draw_fill(x + 2 + i * 3, y + 2 + fall, 1, MIN(3, 16 - fall));
        }
    } else { // sun, with a cloud that drifts by
        draw_box(x + 5, y + 4, 6, 6, true);
        static const int8_t rays[][2] = {{7, 2}, {8, 2}, {3, 6}, {3, 7}, {12, 6}, {12, 7}, {7, 11}, {8, 11}, {4, 3}, {11, 3}, {4, 10}, {11, 10}};
        for (uint8_t i = 0; i < ARRAY_SIZE(rays); i++) draw_pixel(x + rays[i][0], y + rays[i][1], true);
        const int16_t drift = now / 900 % 44 - 8;
        for (int16_t i = 0; i < 9; i++) {
            const int16_t cx = drift + i;
            if (cx < 1 || cx > w - 2) continue;
            draw_pixel(x + cx, y + 13, true);
            draw_pixel(x + cx, y + (i > 1 && i < 7 ? 11 : 12), true);
        }
    }
}

static void draw_bowl(void) {
    // One row of food for every third of the bowl
    const uint8_t rows = (pet_bowl() + 32) / 33;
    for (uint8_t i = 0; i < rows; i++) {
        for (uint8_t x = 3 + i * 2; x < 15 - i * 2; x += 2) draw_pixel(x + i % 2, FLOOR - 5 - i, true);
    }
    draw_sprite(0, FLOOR - bowl.height, &bowl, true);
}

// Shows what it wants, without words
static void draw_thought(void) {
    const sprite_t *wish = NULL;
    if (pet_mood() == MOOD_ILL) {
        wish = &icon_vet;
    } else if (pet_mood() == MOOD_GRUMPY) {
        static const sprite_t *const wishes[NEED_COUNT] = {&icon_feed, &icon_play, &zed, &icon_wash};
        uint8_t                      need               = pet_worst_need();
        // Being tired doesn't need your help
        if (need == NEED_ENERGY) need = pet_percent(NEED_FOOD) < pet_percent(NEED_FUN) ? NEED_FOOD : NEED_FUN;
        wish = wishes[need];
    }
    if (!wish || pet_asleep() || timer_read32() / 1000 % 6 == 5) return;

    const bool    right = cat_head_x() < 84;
    const int16_t x     = right ? cat_head_x() + 12 : cat_head_x() - 27;
    const int16_t y     = MAX(12, cat_head_y() - 18);
    for (int16_t i = x - 1; i < x + 16; i++) {
        for (int16_t j = y - 1; j < y + 15; j++) draw_pixel(i, j, false);
    }
    draw_box(x, y, 15, 14, false);
    draw_box(right ? x - 3 : x + 15, y + 14, 3, 3, false);
    draw_sprite(x + 3, y + 3, wish, true);
}

// Everything below the top 11 rows
static void draw_room(void) {
    for (uint8_t x = 0; x < SCREEN_W; x += 2) draw_pixel(x, FLOOR + 1, true);
    if (pet_stage() == STAGE_BOX) {
        cat_draw();
        return;
    }
    draw_window();
    draw_sprite(SCREEN_W - bed.width, FLOOR - bed.height, &bed, true);
    draw_bowl();
    if (pet_new_gift() >= 0) draw_sprite(80, FLOOR - 8, gift_sprites[pet_new_gift()], true);
    cat_draw();
    for (uint8_t i = 0; i < pet_poops(); i++) draw_sprite(26 + i * 12, FLOOR - 8, &poop, true);

    if (pet_asleep()) {
        const int16_t rise = timer_read32() / 100 % 20;
        draw_sprite(cat_head_x() + rise / 3, cat_head_y() - 8 - rise, &zed, true);
    }
    if (pet_since_growing() < 5000 && pet_since_growing() > 1400) {
        for (uint8_t i = 0; i < 3; i++) {
            draw_sprite(cat_head_x() - 24 + i * 22, FLOOR - 16 - (timer_read32() / 40 + i * 12) % 34, &heart, true);
        }
    }
    draw_thought();
}

static const char *status_text(void) {
    static const char *const needs[NEED_COUNT] = {"Hungry", "Bored", "Tired", "Dirty"};
    if (pet_stage() == STAGE_BOX) return "Press keys";
    if (pet_asleep()) return "Asleep";
    switch (pet_mood()) {
        case MOOD_ILL:
            return "Ill";
        case MOOD_GRUMPY:
            return pet_worst_need() == NEED_ENERGY ? "Grumpy" : needs[pet_worst_need()];
        case MOOD_HAPPY:
            return "Happy";
        default:
            return "Fine";
    }
}

// ---- Used by the normal screens ----

void pet_draw_idle(void) {
    // Every few minutes it comes close and looks at you
    const uint32_t now = timer_read32() % 180000;
    if (now < 3800 && pet_hearts() >= 1 && !pet_asleep() && pet_mood() < MOOD_GRUMPY) {
        draw_slow_blink(now);
        return;
    }
    const char *status = pet_news();
    if (!status) status = status_text();
    // The news gets the whole line
    if (text_width(status, 1) < 64) draw_text(1, 1, tofuzero_layers[tofuzero_current_layer()].name, 1, true);
    draw_text(SCREEN_W - 1 - text_width(status, 1), 1, status, 1, true);
    draw_room();
}

// The header of the key screen: news, or a tiny head with a ! if it needs you
void pet_draw_header(void) {
    if (pet_stage() == STAGE_BOX) return;
    const char *news = pet_news();
    if (news) {
        draw_box(0, 0, SCREEN_W, 10, true);
        draw_text_centered(0, SCREEN_W, 1, news, 1, false);
        return;
    }
    draw_sprite(76, 1, &head, true);
    if (pet_asleep()) {
        draw_text(86, 1, "z", 1, true);
    } else if (pet_mood() >= MOOD_GRUMPY && timer_read32() / 500 % 2) {
        draw_text(86, 1, "!", 1, true);
    }
}

// ---- About page ----

enum { ABOUT_NEEDS, ABOUT_TRUST, ABOUT_GIFTS, ABOUT_NAME, ABOUT_COUNT };

static uint8_t about; // page + 1, or 0 when closed

static void draw_about(void) {
    static const char *const stages[STAGE_COUNT] = {"Box", "Kitten", "Young", "Cat", "King"};
    static const char *const names[NEED_COUNT]   = {"Food", "Fun", "Energy", "Clean"};
    static const char *const traits[TRAIT_COUNT] = {"Loves food", "Loves to play", "Loves cuddles", "Is a bit shy", "Loves to sleep"};
    char                     text[22];

    draw_text(1, 1, pet_stage() == STAGE_BOX ? "?" : pet_name(), 1, true);
    draw_text(SCREEN_W - 1 - text_width(stages[pet_stage()], 1), 1, stages[pet_stage()], 1, true);
    draw_fill(0, 10, SCREEN_W, 1);

    switch (about - 1) {
        case ABOUT_NEEDS:
            for (uint8_t i = 0; i < NEED_COUNT; i++) {
                const int16_t y = 15 + i * 12;
                draw_text(1, y, names[i], 1, true);
                draw_box(44, y, 84, 8, false);
                draw_fill(46, y + 2, pet_percent(i) * 80 / 100, 4);
            }
            break;
        case ABOUT_TRUST: {
            draw_text(1, 17, "Trust", 1, true);
            for (uint8_t i = 0; i < 5; i++) draw_sprite(60 + i * 13, 17, i < pet_hearts() ? &heart : &heart_empty, true);
            // You only learn its character when it trusts you a little
            draw_text(1, 33, pet_hearts() >= 1 ? traits[pet_trait()] : "Still a mystery", 1, true);
            const uint32_t hours = pet_minutes() / 60;
            if (hours >= 24) {
                snprintf(text, sizeof(text), "Together: %lud %luh", (unsigned long)(hours / 24), (unsigned long)(hours % 24));
            } else {
                snprintf(text, sizeof(text), "Together: %luh %lum", (unsigned long)hours, (unsigned long)(pet_minutes() % 60));
            }
            draw_text(1, 49, text, 1, true);
            break;
        }
        case ABOUT_GIFTS:
            draw_text(1, 15, "Gifts for you", 1, true);
            for (uint8_t i = 0; i < ARRAY_SIZE(gift_sprites); i++) {
                const int16_t x = 1 + i * 21;
                draw_box(x, 32, 19, 19, false);
                if (pet_gifts() & (1 << i)) {
                    draw_sprite(x + 5, 37, gift_sprites[i], true);
                } else {
                    draw_text(x + 7, 38, "?", 1, true);
                }
            }
            break;
        case ABOUT_NAME:
            draw_text_centered(0, SCREEN_W, 24, "Change its name?", 1, true);
            draw_text_centered(0, SCREEN_W, 42, "Press the knob", 1, true);
            break;
    }
}

// ---- The app ----

enum { DO_FEED, DO_CUDDLE, DO_PLAY, DO_WASH, DO_VET, DO_SNAKE, DO_MEMORY, DO_ABOUT, DO_EXIT, DO_COUNT };

static const struct {
    const sprite_t *icon;
    const char     *name;
} actions[DO_COUNT] = {
    [DO_FEED] = {&icon_feed, "Feed"},       [DO_CUDDLE] = {&icon_cuddle, "Pet"}, [DO_PLAY] = {&icon_play, "Play"},
    [DO_WASH] = {&icon_wash, "Clean"},      [DO_VET] = {&icon_vet, "Vet"},       [DO_SNAKE] = {&icon_snake, "Snake"},
    [DO_MEMORY] = {&icon_memory, "Memory"}, [DO_ABOUT] = {&icon_stats, "About"}, [DO_EXIT] = {&icon_exit, "Exit"},
};

static uint8_t     chosen;
static const char *note; // short answer, such as "Full!"
static uint32_t    note_at;
static uint32_t    used_at, blinked_at;

static void say(const char *text) {
    note    = text;
    note_at = timer_read32();
}

static void say_result(care_result_t result, const char *done, const char *not_needed) {
    say(result == CARE_DONE ? done : result == CARE_LATER ? "Later" : not_needed);
}

static void pet_open(void) {
    chosen  = DO_FEED;
    about   = 0;
    note    = NULL;
    used_at = blinked_at = timer_read32();
}

static void pet_close(void) {
    touch_stop();
    name_cancel();
}

static void pet_turn(int8_t direction) {
    used_at = timer_read32();
    if (name_active()) {
        name_turn(direction);
    } else if (touch_current() != TOUCH_NONE) {
        touch_turn(direction);
    } else if (about) {
        about = (about - 1 + ABOUT_COUNT + direction) % ABOUT_COUNT + 1;
    } else {
        note   = NULL;
        chosen = (chosen + DO_COUNT + direction) % DO_COUNT;
    }
}

static void do_chosen(void) {
    if (chosen <= DO_VET && pet_stage() == STAGE_BOX) {
        say("In box");
        return;
    }
    switch (chosen) {
        case DO_FEED:
            say_result(pet_fill_bowl(), "Yum!", "Full!");
            cat_run_to_bowl();
            break;
        case DO_CUDDLE:
        case DO_PLAY:
            if (pet_asleep()) {
                say("Asleep");
            } else if (pet_mood() == MOOD_ILL && chosen == DO_PLAY) {
                say("Ill!");
            } else {
                touch_start(chosen == DO_PLAY ? TOUCH_FEATHER : TOUCH_PET);
            }
            break;
        case DO_WASH:
            say_result(pet_clean(), "Fresh!", "Clean!");
            break;
        case DO_VET:
            say_result(pet_give_medicine(), "Good!", "Fine!");
            break;
        case DO_SNAKE:
            app_open(&snake_app);
            break;
        case DO_MEMORY:
            app_open(&memory_app);
            break;
        case DO_ABOUT:
            about = ABOUT_NEEDS + 1;
            break;
        case DO_EXIT:
            app_close();
            break;
    }
}

static void pet_press(void) {
    used_at = timer_read32();
    if (name_active()) {
        name_press();
    } else if (touch_current() != TOUCH_NONE) {
        touch_press();
    } else if (about == ABOUT_NAME + 1 && pet_stage() != STAGE_BOX) {
        about = 0;
        name_start();
    } else if (about) {
        about = 0;
    } else {
        do_chosen();
    }
}

static void pet_tick_app(void) {
    touch_tick();
    if (name_active() || touch_current() != TOUCH_NONE || about) return;

    // It needs a name as soon as it is out of the box
    if (!pet_has_name() && pet_stage() != STAGE_BOX && pet_since_growing() > 5000) {
        name_start();
        return;
    }
    if (timer_elapsed32(used_at) > BLINK_AFTER_MS && timer_elapsed32(blinked_at) > BLINK_EVERY_MS && cat_is_resting() && pet_mood() < MOOD_GRUMPY) {
        blinked_at = timer_read32();
        touch_start(TOUCH_BLINK);
    }
}

static void pet_draw(void) {
    if (name_active()) {
        name_draw();
        return;
    }
    if (touch_current() != TOUCH_NONE) {
        touch_draw();
        return;
    }
    if (about) {
        draw_about();
        return;
    }
    for (uint8_t i = 0; i < DO_COUNT; i++) {
        const int16_t x = i * 10;
        if (i == chosen) draw_fill(x, 0, 10, 10);
        draw_sprite(x, 1, actions[i].icon, i != chosen);
    }
    if (note && timer_elapsed32(note_at) >= NOTE_MS) note = NULL;
    const char *text = note ? note : actions[chosen].name;
    draw_text(SCREEN_W - text_width(text, 1), 1, text, 1, true);
    draw_room();
}

const app_t pet_app = {
    .name   = "Pet",
    .open   = pet_open,
    .close  = pet_close,
    .turn   = pet_turn,
    .press  = pet_press,
    .tick   = pet_tick_app,
    .draw   = pet_draw,
    .lights = touch_lights,
};
