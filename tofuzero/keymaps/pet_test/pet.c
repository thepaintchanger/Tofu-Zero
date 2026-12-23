// SPDX-License-Identifier: GPL-2.0-or-later
// The virtual pet. It only gets older while the keyboard has power, and it
// can get grumpy but never dies.
#include "pet.h"

#include "tofuzero.h"

// Needs go from 0 (bad) to FULL (good). FULL is ten hours of losing 1 each
// second, so hunger and boredom (2 each second) take five hours.
#define FULL 36000
#define PERCENT (FULL / 100)
#define GRUMPY_BELOW (25 * PERCENT)
#define NAP_BELOW (30 * PERCENT) // goes to sleep by itself
#define HAPPY_ABOVE (60 * PERCENT)

#define POOP_EVERY_S (90 * 60)
#define MAX_POOPS 3
#define SAVE_EVERY_S (10 * 60)
#define GAP_S 60 // a longer pause means that the computer was asleep

#define SAVE_MAGIC 0x5A

static const uint16_t stage_points[] = {[STAGE_BOX] = 0, [STAGE_KITTEN] = 10, [STAGE_CAT] = 200, [STAGE_KING] = 1500};

static const uint16_t act_ms[] = {
    [ACT_NONE] = 0, [ACT_FEED] = 3000, [ACT_CUDDLE] = 2000, [ACT_PLAY] = 3600, [ACT_WASH] = 3000, [ACT_MUNCH] = 500, [ACT_GROW] = 3000,
};

typedef struct {
    uint32_t points; // key presses and care, decides when it grows
    uint16_t needs[NEED_COUNT];
    uint16_t best[GAME_COUNT];
    uint16_t poop_timer;
    uint8_t  poops;
    uint8_t  stage;
    uint8_t  magic;
} save_t;

_Static_assert(sizeof(save_t) <= EECONFIG_USER_DATA_SIZE, "EECONFIG_USER_DATA_SIZE is too small");

static save_t    pet;
static bool      napping;
static bool      changed;
static uint16_t  save_timer;
static uint32_t  second_at;
static pet_act_t act = ACT_NONE;
static uint32_t  act_at;

// ---- Memory ----

static void pet_save(void) {
    if (!changed) return;
    eeconfig_update_user_datablock(&pet, 0, sizeof(pet));
    changed    = false;
    save_timer = 0;
}

static bool save_is_valid(void) {
    if (pet.magic != SAVE_MAGIC || pet.stage > STAGE_KING || pet.poops > MAX_POOPS) return false;
    for (uint8_t i = 0; i < NEED_COUNT; i++) {
        if (pet.needs[i] > FULL) return false;
    }
    return true;
}

void pet_load(void) {
    eeconfig_read_user_datablock(&pet, 0, sizeof(pet));
    if (!save_is_valid()) {
        pet = (save_t){
            .magic = SAVE_MAGIC,
            .stage = STAGE_BOX,
            .needs = {80 * PERCENT, 70 * PERCENT, FULL, FULL},
        };
        changed = true;
        pet_save();
    }
    second_at = timer_read32();
}

// ---- Helpers ----

static void add(pet_need_t need, int32_t amount) {
    const int32_t value = pet.needs[need] + amount;
    pet.needs[need]     = value < 0 ? 0 : value > FULL ? FULL : value;
    changed             = true;
}

static void start_act(pet_act_t next) {
    act    = next;
    act_at = timer_read32();
}

static bool busy(void) {
    return act != ACT_NONE && act != ACT_MUNCH;
}

static bool asleep(void) {
    return pet.stage != STAGE_BOX && (napping || tofuzero_is_asleep());
}

static void earn(uint8_t points) {
    pet.points += points;
    changed = true;
}

// It grows up as soon as it has the points, unless it is in a bad mood
static void grow_if_ready(void) {
    if (pet.stage == STAGE_KING || busy() || pet.points < stage_points[pet.stage + 1]) return;
    if (pet.stage != STAGE_BOX && pet_mood() >= MOOD_GRUMPY) return;
    pet.stage++;
    changed = true;
    start_act(ACT_GROW);
    pet_save();
}

// ---- Time ----

static void live(uint32_t seconds, bool sleeping) {
    if (pet.stage == STAGE_BOX) return;
    if (seconds > FULL) seconds = FULL;

    if (sleeping) {
        // Needs hardly change in its sleep, and half an hour is a full rest
        add(NEED_ENERGY, seconds * 20);
        add(NEED_FOOD, -(int32_t)(seconds / 2));
        add(NEED_FUN, -(int32_t)(seconds / 2));
        return;
    }

    add(NEED_ENERGY, -(int32_t)seconds);
    add(NEED_FOOD, -2 * (int32_t)seconds);
    add(NEED_FUN, -2 * (int32_t)seconds);
    add(NEED_CLEAN, -(int32_t)seconds * (1 + pet.poops));

    pet.poop_timer += seconds;
    if (pet.poop_timer >= POOP_EVERY_S) {
        pet.poop_timer = 0;
        if (pet.poops < MAX_POOPS) pet.poops++;
    }
}

void pet_tick(void) {
    if (act != ACT_NONE && timer_elapsed32(act_at) >= act_ms[act]) act = ACT_NONE;
    grow_if_ready();

    const uint32_t seconds = timer_elapsed32(second_at) / 1000;
    if (seconds == 0) return;
    second_at += seconds * 1000;

    if (seconds > GAP_S) {
        live(seconds, true);
    } else {
        live(seconds, asleep());
    }

    if (pet.needs[NEED_ENERGY] < NAP_BELOW && !busy()) napping = true;
    if (pet.needs[NEED_ENERGY] == FULL) napping = false;

    save_timer += MIN(seconds, SAVE_EVERY_S);
    if (save_timer >= SAVE_EVERY_S) pet_save();
}

// ---- Care ----

void pet_key_pressed(void) {
    earn(1);
    if (pet.stage == STAGE_BOX) {
        if (act == ACT_NONE) start_act(ACT_MUNCH); // the box shakes
        return;
    }
    add(NEED_FOOD, PERCENT);
    if (!busy() && !asleep()) start_act(ACT_MUNCH);
}

// Shared by all kinds of care. Pets that are still in the box can't do much.
static bool care(pet_act_t which, pet_need_t need, uint8_t percent) {
    if (pet.stage == STAGE_BOX || busy()) return false;
    if (pet.needs[need] > 97 * PERCENT) return false;
    napping = false;
    add(need, percent * PERCENT);
    earn(3);
    start_act(which);
    return true;
}

bool pet_feed(void) {
    if (!care(ACT_FEED, NEED_FOOD, 25)) return false;
    pet_save();
    return true;
}

bool pet_cuddle(void) {
    if (!care(ACT_CUDDLE, NEED_FUN, 10)) return false;
    pet_save();
    return true;
}

bool pet_play(void) {
    if (!care(ACT_PLAY, NEED_FUN, 25)) return false;
    add(NEED_ENERGY, -5 * PERCENT);
    pet_save();
    return true;
}

bool pet_wash(void) {
    // Dirt on the floor can always be cleaned
    if (pet.poops > 0 && pet.stage != STAGE_BOX && !busy()) pet.needs[NEED_CLEAN] = MIN(pet.needs[NEED_CLEAN], 50 * PERCENT);
    if (!care(ACT_WASH, NEED_CLEAN, 100)) return false;
    pet.poops      = 0;
    pet.poop_timer = 0;
    pet_save();
    return true;
}

void pet_toggle_sleep(void) {
    if (pet.stage == STAGE_BOX || busy()) return;
    // Too tired to get up, or not tired at all
    if (napping && pet.needs[NEED_ENERGY] < NAP_BELOW) return;
    if (!napping && pet.needs[NEED_ENERGY] == FULL) return;
    napping = !napping;
}

void pet_game_over(uint8_t game, uint16_t score) {
    if (score > pet.best[game]) pet.best[game] = score;
    if (pet.stage != STAGE_BOX) add(NEED_FUN, MIN(score, 30) * PERCENT);
    earn(MIN(score, 30));
    pet_save();
}

uint16_t pet_best_score(uint8_t game) {
    return pet.best[game];
}

// ---- State ----

pet_stage_t pet_stage(void) {
    return pet.stage;
}

pet_need_t pet_worst_need(void) {
    uint8_t worst = 0;
    for (uint8_t i = 1; i < NEED_COUNT; i++) {
        if (pet.needs[i] < pet.needs[worst]) worst = i;
    }
    return worst;
}

pet_mood_t pet_mood(void) {
    if (asleep()) return MOOD_ASLEEP;
    if (pet.stage == STAGE_BOX) return MOOD_OK;
    const uint16_t lowest = pet.needs[pet_worst_need()];
    return lowest < GRUMPY_BELOW ? MOOD_GRUMPY : lowest > HAPPY_ABOVE ? MOOD_HAPPY : MOOD_OK;
}

uint8_t pet_percent(pet_need_t need) {
    return pet.needs[need] / PERCENT;
}

uint8_t pet_poops(void) {
    return pet.poops;
}

uint32_t pet_points(void) {
    return pet.points;
}

uint32_t pet_next_stage_points(void) {
    return pet.stage == STAGE_KING ? 0 : stage_points[pet.stage + 1];
}

pet_act_t pet_act(void) {
    return act;
}

uint32_t pet_act_elapsed(void) {
    return timer_elapsed32(act_at);
}
