// SPDX-License-Identifier: GPL-2.0-or-later
// Shows the pet in its room, with a row of things to do.
#include <stdio.h>

#include "app.h"
#include "pet.h"
#include "sprites.h"

#define FLOOR 62
#define NOTE_MS 1500

// ---- Animations ----

typedef struct {
    uint16_t               frame_ms;
    uint8_t                count;
    const sprite_t *const *frames;
} animation_t;

#define FRAMES(...) (const sprite_t *const[]){__VA_ARGS__}
#define ANIMATION(ms, ...) {ms, sizeof(FRAMES(__VA_ARGS__)) / sizeof(sprite_t *), FRAMES(__VA_ARGS__)}

typedef enum { LOOK_IDLE, LOOK_HAPPY, LOOK_EAT, LOOK_ANGRY, LOOK_WASH, LOOK_PLAY, LOOK_SLEEP, LOOK_COUNT } look_t;

static const animation_t kitten_looks[LOOK_COUNT] = {
    [LOOK_IDLE]  = ANIMATION(300, &kitten_idle_0, &kitten_idle_1, &kitten_idle_2, &kitten_idle_3, &kitten_idle_0, &kitten_idle_1, &kitten_idle_2, &kitten_idle_3, &kitten_idle_4),
    [LOOK_HAPPY] = ANIMATION(250, &kitten_happy_0, &kitten_happy_1),
    [LOOK_EAT]   = ANIMATION(200, &kitten_eat_0, &kitten_eat_1),
    [LOOK_ANGRY] = ANIMATION(400, &kitten_angry_0, &kitten_angry_1),
    [LOOK_WASH]  = ANIMATION(300, &kitten_wash_0, &kitten_wash_1),
    [LOOK_PLAY]  = ANIMATION(300, &kitten_play_0, &kitten_play_1),
    [LOOK_SLEEP] = ANIMATION(1000, &kitten_sleep_0, &kitten_sleep_1),
};

static const animation_t cat_looks[LOOK_COUNT] = {
    [LOOK_IDLE]  = ANIMATION(333, &cat_idle_0, &cat_idle_1, &cat_idle_2, &cat_idle_3, &cat_idle_4, &cat_idle_5, &cat_idle_6, &cat_idle_7),
    [LOOK_HAPPY] = ANIMATION(250, &cat_happy_0, &cat_happy_1),
    [LOOK_EAT]   = ANIMATION(200, &cat_eat_0, &cat_eat_1),
    [LOOK_ANGRY] = ANIMATION(400, &cat_angry_0, &cat_angry_1),
    [LOOK_WASH]  = ANIMATION(300, &cat_wash_0, &cat_wash_1),
    [LOOK_PLAY]  = ANIMATION(300, &cat_play_0, &cat_play_1),
    [LOOK_SLEEP] = ANIMATION(1000, &cat_sleep_0, &cat_sleep_1),
};

static const sprite_t *current_frame(const animation_t *animation) {
    return animation->frames[timer_read32() / animation->frame_ms % animation->count];
}

static look_t current_look(void) {
    switch (pet_act()) {
        case ACT_FEED:
        case ACT_MUNCH:
            return LOOK_EAT;
        case ACT_CUDDLE:
        case ACT_GROW:
            return LOOK_HAPPY;
        case ACT_PLAY:
            return LOOK_PLAY;
        case ACT_WASH:
            return LOOK_WASH;
        default:
            break;
    }
    switch (pet_mood()) {
        case MOOD_ASLEEP:
            return LOOK_SLEEP;
        case MOOD_GRUMPY:
            return LOOK_ANGRY;
        case MOOD_HAPPY:
            // Smiles every now and then
            return timer_read32() / 1000 % 9 < 2 ? LOOK_HAPPY : LOOK_IDLE;
        default:
            return LOOK_IDLE;
    }
}

// ---- Room ----

// Up and down again in `period` ms, for things that jump
static int16_t bounce(uint32_t time, uint16_t period, uint8_t height) {
    const int32_t t = time % period;
    return 4 * height * t * (period - t) / ((int32_t)period * period);
}

// Hops to a new spot now and then. Returns the distance from the left wall.
static int16_t wander(int16_t room, bool may_move, int16_t *hop) {
    static int16_t  x = 0, target = 0;
    static uint32_t step_at = 0, rest_at = 0;

    if (x > room) x = room;
    if (target > room) target = room;
    *hop = 0;
    if (!may_move || room <= 0) return MAX(x, 0);

    if (x == target) {
        if (timer_elapsed32(rest_at) > 6000) {
            rest_at = timer_read32();
            target  = random_below(room + 1);
        }
    } else {
        rest_at = timer_read32();
        *hop    = bounce(timer_read32(), 300, 4);
        if (timer_elapsed32(step_at) >= 40) {
            step_at = timer_read32();
            x += target > x ? 1 : -1;
        }
    }
    return x;
}

static void draw_box_stage(void) {
    const sprite_t *const shaking[] = {&box_1, &box_0, &box_2, &box_0};
    const sprite_t       *sprite    = &box_0;
    const uint32_t        now       = timer_read32();
    if (pet_act() == ACT_MUNCH) {
        sprite = shaking[now / 60 % 4];
    } else if (now / 1000 % 4 == 3) {
        sprite = &box_3; // peek
    }
    draw_sprite(47, FLOOR - sprite->height, sprite, true);
}

static void draw_act_props(int16_t x, int16_t y, const sprite_t *body) {
    const uint32_t t      = pet_act_elapsed();
    const int16_t  middle = x + (pet_stage() == STAGE_KITTEN ? 8 : 12);

    switch (pet_act()) {
        case ACT_FEED: {
            const sprite_t *const bowls[] = {&bowl_0, &bowl_1, &bowl_2};
            draw_sprite(x > 20 ? x - 18 : x + body->width, FLOOR - bowl_0.height, bowls[MIN(t / 1000, 2)], true);
            break;
        }
        case ACT_CUDDLE:
        case ACT_GROW:
            for (uint8_t i = 0; i < 3; i++) {
                const int16_t rise = (t / 40 + i * 12) % 36;
                draw_sprite(middle + 18 + i * 9, FLOOR - 16 - rise, &heart, true);
            }
            break;
        case ACT_PLAY:
            draw_sprite(x > 40 ? x - 16 - bounce(t, 1200, 14) : x + body->width + 2 + bounce(t, 1200, 14), FLOOR - 8 - bounce(t, 600, 20), &ball, true);
            break;
        case ACT_WASH:
            for (uint8_t i = 0; i < 5; i++) {
                const int16_t rise = (t / 50 + i * 9) % 40;
                draw_sprite(x - 2 + i * 9, FLOOR - 8 - rise, i % 2 ? &bubble : &bubble_small, true);
            }
            break;
        default:
            break;
    }
}

// Everything below the top 11 rows
static void draw_room(void) {
    for (uint8_t x = 0; x < SCREEN_W; x += 2) draw_pixel(x, FLOOR + 1, true);

    if (pet_stage() == STAGE_BOX) {
        draw_box_stage();
        return;
    }

    const animation_t *looks  = pet_stage() == STAGE_KITTEN ? kitten_looks : cat_looks;
    const look_t       look   = current_look();
    const sprite_t    *body   = current_frame(&looks[look]);
    const uint8_t      poops  = pet_poops();
    const int16_t      room   = SCREEN_W - 46 - poops * 12;
    const bool         moving = pet_act() == ACT_NONE && (look == LOOK_IDLE || look == LOOK_HAPPY);
    int16_t            hop;
    const int16_t      x = wander(room, moving, &hop);
    if (pet_act() == ACT_PLAY) hop = bounce(pet_act_elapsed(), 600, 6);
    const int16_t y = FLOOR - body->height - hop;

    draw_sprite(x, y, body, true);
    if (pet_stage() == STAGE_KING && look != LOOK_SLEEP) draw_sprite(x + 7, MAX(y - 2, 11), &crown, true);

    for (uint8_t i = 0; i < poops; i++) {
        draw_sprite(SCREEN_W - 11 - i * 12, FLOOR - 8, timer_read32() / 500 % 2 ? &poop_0 : &poop_1, true);
    }
    if (look == LOOK_SLEEP) {
        const int16_t rise = timer_read32() / 100 % 20;
        draw_sprite(x + body->width / 2 + rise / 3, y - 6 - rise, &zed, true);
        if (rise > 9) draw_sprite(x + body->width / 2 + (rise - 10) / 3, y - 6 - (rise - 10), &zed, true);
    }
    draw_act_props(x, y, body);
}

static const char *const need_words[NEED_COUNT] = {"Hungry", "Bored", "Tired", "Dirty"};
static const char *const stage_names[]          = {"BOX", "KITTEN", "CAT", "KING CAT"};

static const char *status_text(void) {
    if (pet_act() == ACT_GROW) return pet_stage() == STAGE_KITTEN ? "Hello!" : "I grew up!";
    if (pet_stage() == STAGE_BOX) return "Press keys";
    switch (pet_mood()) {
        case MOOD_GRUMPY:
            return need_words[pet_worst_need()];
        case MOOD_ASLEEP:
            return "Zzz";
        case MOOD_HAPPY:
            return "Happy";
        default:
            return "Fine";
    }
}

// ---- Used by the normal screens ----

void pet_draw_idle(void) {
    const char *status = status_text();
    draw_text(1, 1, tofuzero_layers[tofuzero_current_layer()].name, 1, true);
    draw_text(SCREEN_W - 1 - text_width(status, 1), 1, status, 1, true);
    draw_room();
}

// A tiny head in the header. It blinks with a ! when the pet needs you.
void pet_draw_header(int16_t x, int16_t y) {
    if (pet_stage() == STAGE_BOX) return;
    draw_sprite(x, y, &head, true);
    if (pet_mood() == MOOD_GRUMPY && timer_read32() / 500 % 2) draw_text(x + 10, y, "!", 1, true);
    if (pet_mood() == MOOD_ASLEEP) draw_text(x + 10, y, "z", 1, true);
}

// ---- The app ----

enum { DO_FEED, DO_CUDDLE, DO_PLAY, DO_WASH, DO_SLEEP, DO_SNAKE, DO_MEMORY, DO_STATS, DO_EXIT, DO_COUNT };

static const struct {
    const sprite_t *icon;
    const char     *name;
} actions[DO_COUNT] = {
    [DO_FEED] = {&icon_feed, "Feed"},   [DO_CUDDLE] = {&icon_cuddle, "Cuddle"}, [DO_PLAY] = {&icon_play, "Play"},
    [DO_WASH] = {&icon_wash, "Wash"},   [DO_SLEEP] = {&icon_sleep, "Sleep"},    [DO_SNAKE] = {&icon_snake, "Snake"},
    [DO_MEMORY] = {&icon_memory, "Memory"}, [DO_STATS] = {&icon_stats, "Stats"}, [DO_EXIT] = {&icon_exit, "Exit"},
};

static uint8_t     chosen;
static bool        show_stats;
static const char *note; // short answer, such as "Full!"
static uint32_t    note_at;

static void say(const char *text) {
    note    = text;
    note_at = timer_read32();
}

static void pet_open(void) {
    chosen     = DO_FEED;
    show_stats = false;
    note       = NULL;
}

static void pet_turn(int8_t direction) {
    if (show_stats) {
        show_stats = false;
        return;
    }
    note   = NULL;
    chosen = (chosen + DO_COUNT + direction) % DO_COUNT;
}

static void pet_press(void) {
    if (show_stats) {
        show_stats = false;
        return;
    }
    const bool in_box = pet_stage() == STAGE_BOX;
    const bool busy   = pet_act() != ACT_NONE && pet_act() != ACT_MUNCH;
    if (chosen <= DO_SLEEP && in_box) {
        say("In box");
        return;
    }
    if (chosen <= DO_SLEEP && busy) return;

    switch (chosen) {
        case DO_FEED:
            if (!pet_feed()) say("Full!");
            break;
        case DO_CUDDLE:
            if (!pet_cuddle()) say("Enough");
            break;
        case DO_PLAY:
            if (!pet_play()) say("Enough");
            break;
        case DO_WASH:
            if (!pet_wash()) say("Clean!");
            break;
        case DO_SLEEP: {
            const bool was_asleep = pet_mood() == MOOD_ASLEEP;
            pet_toggle_sleep();
            if ((pet_mood() == MOOD_ASLEEP) == was_asleep) say(was_asleep ? "Tired" : "Awake!");
            break;
        }
        case DO_SNAKE:
            app_open(&snake_app);
            break;
        case DO_MEMORY:
            app_open(&memory_app);
            break;
        case DO_STATS:
            show_stats = true;
            break;
        case DO_EXIT:
            app_close();
            break;
    }
}

static void draw_stats(void) {
    static const char *const names[NEED_COUNT] = {"Food", "Fun", "Energy", "Clean"};
    char                     text[22];

    draw_text(1, 1, stage_names[pet_stage()], 1, true);
    if (pet_next_stage_points()) {
        snprintf(text, sizeof(text), "%lu/%lu", (unsigned long)pet_points(), (unsigned long)pet_next_stage_points());
    } else {
        snprintf(text, sizeof(text), "%lu", (unsigned long)pet_points());
    }
    draw_text(SCREEN_W - 1 - text_width(text, 1), 1, text, 1, true);
    draw_fill(0, 10, SCREEN_W, 1);

    for (uint8_t i = 0; i < NEED_COUNT; i++) {
        const int16_t y = 15 + i * 12;
        draw_text(1, y, names[i], 1, true);
        draw_box(44, y, 84, 8, false);
        draw_fill(46, y + 2, pet_percent(i) * 80 / 100, 4);
    }
}

static void pet_draw(void) {
    if (show_stats) {
        draw_stats();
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
    .name  = "Pet",
    .open  = pet_open,
    .turn  = pet_turn,
    .press = pet_press,
    .draw  = pet_draw,
};
