// SPDX-License-Identifier: GPL-2.0-or-later
// The virtual pet. It only gets older while the keyboard has power. It can
// get grumpy, ill and distrustful, but it never dies.
#include "pet.h"

#include <stdio.h>

#include "app.h"
#include "cat.h"

// Needs go from 0 (bad) to FULL (good). FULL is ten hours of losing 1 each
// second, so hunger and boredom (2 each second) take five hours.
#define FULL 36000
#define PERCENT (FULL / 100)
#define GRUMPY_BELOW (25 * PERCENT)
#define HAPPY_ABOVE (55 * PERCENT)
#define HUNGRY_BELOW (70 * PERCENT) // goes to look in the bowl
#define TIRED_BELOW (30 * PERCENT)

#define TRUST_FULL 1000
#define TRUST_PER_HEART 200
#define KEYS_PER_TRUST 25 // it likes company while you work

#define HOUR_S 3600
#define POOP_EVERY_S (2 * HOUR_S)
#define MAX_POOPS 3
#define ILL_AFTER_S HOUR_S // of being very hungry or very dirty
#define MEDICINE_DOSES 2
#define MEDICINE_WAIT_S (10 * 60)
#define GIFT_EVERY_S (2 * HOUR_S)
#define GIFT_ON_FLOOR_S (10 * 60)
#define GIFT_HEARTS 2
#define MISSED_YOU_S HOUR_S
#define SAVE_EVERY_S (10 * 60)
#define GAP_S 60 // a longer pause means that the computer was asleep

#define NEWS_MS 4000
#define SAVE_MAGIC 0x5C
#define SAVE_MAGIC_V1 0x5A // two games, no name
#define SAVE_MAGIC_V2 0x5B // two games
#define FIRST_GAMES 2      // their scores were there from the start

// It grows when it has these points. A key press is 1 point, care gives more.
static const uint16_t stage_points[STAGE_COUNT] = {0, 10, 150, 500, 2500};

static const char *const gift_names[] = {"a leaf", "a button", "a mouse", "a shell", "a bow", "a star"};
#define GIFT_COUNT ARRAY_SIZE(gift_names)

typedef struct {
    // These are the same as in the first test version
    uint32_t points;
    uint16_t needs[NEED_COUNT];
    uint16_t best[FIRST_GAMES];
    uint16_t poop_timer;
    uint8_t  poops;
    uint8_t  stage;
    uint8_t  magic;
    // Since the second version
    uint8_t  trait;
    uint8_t  doses; // medicine that it still needs, 0 when healthy
    uint8_t  gifts;
    uint32_t seconds; // together
    uint16_t trust;
    uint8_t  bowl;
    char     name[NAME_LENGTH + 1];
    // Since the third version
    uint16_t more_best[GAME_COUNT - FIRST_GAMES];
} save_t;

_Static_assert(offsetof(save_t, magic) == 20, "must stay in place to read older saves");
_Static_assert(offsetof(save_t, more_best) == 40, "must stay in place to read older saves");
_Static_assert(sizeof(save_t) <= EECONFIG_USER_DATA_SIZE, "EECONFIG_USER_DATA_SIZE is too small");

static save_t   pet;
static bool     changed;
static bool     asleep;
static uint16_t save_timer, ill_timer, gift_timer, medicine_timer, neglect_timer;
static uint16_t gift_left; // seconds that the gift stays on the floor
static int8_t   new_gift = -1;
static uint8_t  keys_counted;
static uint32_t second_at;
static uint32_t last_idle; // seconds without input, at the previous check
static uint32_t grown_at;
static bool     told[NEED_COUNT];

static char     news[24];
static bool     news_waiting, news_shown;
static uint32_t news_at;

// ---- Memory ----

void pet_save(void) {
    if (!changed) return;
    eeconfig_update_user_datablock(&pet, 0, sizeof(pet));
    changed    = false;
    save_timer = 0;
}

static bool save_is_valid(void) {
    if (pet.magic != SAVE_MAGIC || pet.stage >= STAGE_COUNT || pet.poops > MAX_POOPS || pet.trait >= TRAIT_COUNT) return false;
    if (pet.trust > TRUST_FULL || pet.bowl > 100 || pet.doses > MEDICINE_DOSES || pet.gifts >> GIFT_COUNT) return false;
    for (uint8_t i = 0; i < NEED_COUNT; i++) {
        if (pet.needs[i] > FULL) return false;
    }
    for (uint8_t i = 0; i < NAME_LENGTH && pet.name[i]; i++) {
        if (pet.name[i] < ' ' || pet.name[i] > '~') return false;
    }
    return pet.name[NAME_LENGTH] == '\0';
}

static void set_new_fields(void) {
    pet.magic   = SAVE_MAGIC;
    pet.trait   = random_below(TRAIT_COUNT);
    pet.doses   = 0;
    pet.gifts   = 0;
    pet.seconds = 0;
    pet.trust   = 0;
    pet.bowl    = 50;
    memset(pet.name, 0, sizeof(pet.name));
    memset(pet.more_best, 0, sizeof(pet.more_best));
}

void pet_load(void) {
    eeconfig_read_user_datablock(&pet, 0, sizeof(pet));
    if (pet.magic == SAVE_MAGIC_V1) {
        // From the first test version. It had no young cat between 1 and 2.
        set_new_fields();
        if (pet.stage >= STAGE_YOUNG) pet.stage++;
        pet.trust = TRUST_PER_HEART;
        changed   = true;
    }
    if (pet.magic == SAVE_MAGIC_V2) {
        pet.magic = SAVE_MAGIC;
        memset(pet.more_best, 0, sizeof(pet.more_best));
        changed = true;
    }
    if (!save_is_valid()) {
        memset(&pet, 0, sizeof(pet));
        set_new_fields();
        pet.needs[NEED_FOOD]   = 65 * PERCENT;
        pet.needs[NEED_FUN]    = 70 * PERCENT;
        pet.needs[NEED_ENERGY] = FULL;
        pet.needs[NEED_CLEAN]  = FULL;
        changed                = true;
    }
    pet_save();
    second_at = timer_read32();
}

// ---- Helpers ----

static void add(pet_need_t need, int32_t amount) {
    const int32_t value = pet.needs[need] + amount;
    pet.needs[need]     = value < 0 ? 0 : value > FULL ? FULL : value;
    changed             = true;
}

static void add_trust(int16_t amount) {
    // Trust is won slowly with a shy cat, and quickly with a cuddly one
    if (amount > 1 && pet.trait == TRAIT_SHY) amount = amount * 2 / 3;
    if (amount > 1 && pet.trait == TRAIT_CUDDLY) amount = amount * 4 / 3;
    const int16_t value = pet.trust + amount;
    pet.trust           = value < 0 ? 0 : value > TRUST_FULL ? TRUST_FULL : value;
    changed             = true;
}

static void earn(uint8_t points) {
    pet.points += points;
    changed = true;
}

static void tell(const char *text) {
    snprintf(news, sizeof(news), "%s %s", pet_name(), text);
    news_waiting = true;
    news_shown   = false;
}

static void grow_if_ready(void) {
    if (pet.stage == STAGE_KING || pet.points < stage_points[pet.stage + 1]) return;
    if (pet.stage != STAGE_BOX && (asleep || pet_mood() >= MOOD_GRUMPY)) return;
    pet.stage++;
    if (pet.stage == STAGE_KITTEN) pet.trait = random_below(TRAIT_COUNT);
    changed  = true;
    grown_at = timer_read32();
    cat_celebrate();
    tell(pet.stage == STAGE_KITTEN ? "says hello!" : "grew up!");
    pet_save();
}

// ---- Time ----

static void check_health(uint32_t seconds) {
    if (pet.doses) {
        medicine_timer = medicine_timer > seconds ? medicine_timer - seconds : 0;
        return;
    }
    if (pet.needs[NEED_FOOD] == 0 || pet.needs[NEED_CLEAN] == 0) {
        ill_timer += seconds;
        if (ill_timer >= ILL_AFTER_S) {
            ill_timer      = 0;
            medicine_timer = 0;
            pet.doses      = MEDICINE_DOSES;
            changed        = true;
            tell("feels ill");
        }
    } else {
        ill_timer = 0;
    }
}

static void check_neglect(uint32_t seconds) {
    if (pet_mood() < MOOD_GRUMPY) {
        neglect_timer = 0;
        return;
    }
    neglect_timer += seconds;
    if (neglect_timer >= HOUR_S) {
        neglect_timer = 0;
        add_trust(-15);
    }
}

static void check_gift(uint32_t seconds) {
    if (gift_left) {
        gift_left = gift_left > seconds ? gift_left - seconds : 0;
        if (gift_left == 0) new_gift = -1;
    }
    if (pet_mood() != MOOD_HAPPY || pet_hearts() < GIFT_HEARTS) return;
    gift_timer += seconds;
    if (gift_timer < GIFT_EVERY_S) return;
    gift_timer = 0;

    uint8_t gift = random_below(GIFT_COUNT);
    // Rather something new, as long as there is something new
    for (uint8_t i = 0; i < GIFT_COUNT && (pet.gifts & (1 << gift)); i++) gift = (gift + 1) % GIFT_COUNT;
    pet.gifts |= 1 << gift;
    changed   = true;
    new_gift  = gift;
    gift_left = GIFT_ON_FLOOR_S;

    char text[20];
    snprintf(text, sizeof(text), "found %s", gift_names[gift]);
    tell(text);
}

// Tells once when a need becomes urgent, not again and again
static void check_needs(void) {
    static const char *const words[NEED_COUNT] = {"is hungry", "is bored", "is tired", "needs a wash"};
    for (uint8_t i = 0; i < NEED_COUNT; i++) {
        const bool urgent = pet.needs[i] < GRUMPY_BELOW;
        if (urgent && !told[i] && i != NEED_ENERGY && !pet.doses) tell(words[i]);
        if (urgent || pet.needs[i] > GRUMPY_BELOW + 10 * PERCENT) told[i] = urgent;
    }
}

static void live(uint32_t seconds, bool sleeping) {
    if (pet.stage == STAGE_BOX) return;
    if (seconds > FULL) seconds = FULL;
    pet.seconds += seconds;
    changed = true;

    if (sleeping) {
        // Needs hardly change in its sleep, and half an hour is a full rest
        add(NEED_ENERGY, seconds * 20);
        add(NEED_FOOD, -(int32_t)(seconds / 2));
        add(NEED_FUN, -(int32_t)(seconds / 2));
        return;
    }

    const int32_t s = seconds;
    add(NEED_FOOD, pet.trait == TRAIT_GREEDY ? -3 * s : -2 * s);
    add(NEED_FUN, pet.trait == TRAIT_PLAYFUL ? -3 * s : -2 * s);
    add(NEED_ENERGY, pet.trait == TRAIT_SLEEPY ? -2 * s : -s);
    add(NEED_CLEAN, -s * (1 + pet.poops));

    pet.poop_timer += seconds;
    if (pet.poop_timer >= POOP_EVERY_S) {
        pet.poop_timer = 0;
        if (pet.poops < MAX_POOPS) pet.poops++;
    }
    check_needs();
    check_health(seconds);
    check_neglect(seconds);
    check_gift(seconds);
}

static void welcome_back(uint32_t away) {
    if (away < MISSED_YOU_S || pet.stage == STAGE_BOX) return;
    if (pet_hearts() >= 1) {
        tell("missed you!");
        cat_greet();
    } else {
        tell("is watching you");
    }
}

void pet_tick(void) {
    grow_if_ready();

    const uint32_t idle = last_input_activity_elapsed() / 1000;
    if (idle < last_idle) welcome_back(last_idle);
    last_idle = idle;

    const uint32_t seconds = timer_elapsed32(second_at) / 1000;
    if (seconds == 0) return;
    second_at += seconds * 1000;

    const bool away = seconds > GAP_S || tofuzero_is_asleep();
    live(seconds, away || asleep);
    if (asleep && pet.needs[NEED_ENERGY] == FULL) asleep = false;

    save_timer += MIN(seconds, SAVE_EVERY_S);
    if (save_timer >= SAVE_EVERY_S) pet_save();
}

// ---- Care ----

void pet_key_pressed(void) {
    earn(1);
    if (pet.stage == STAGE_BOX) {
        cat_shake_box();
        return;
    }
    if (pet.bowl < 100) pet.bowl++;
    if (++keys_counted >= KEYS_PER_TRUST) {
        keys_counted = 0;
        add_trust(1);
    }
}

care_result_t pet_fill_bowl(void) {
    if (pet.bowl >= 90) return CARE_NOT_NEEDED;
    // It remembers who gave it food when it was hungry
    if (pet.bowl == 0 && pet.needs[NEED_FOOD] < 50 * PERCENT) add_trust(8);
    pet.bowl = MIN(pet.bowl + 50, 100);
    earn(3);
    pet_save();
    return CARE_DONE;
}

care_result_t pet_clean(void) {
    if (pet.poops == 0 && pet.needs[NEED_CLEAN] > 90 * PERCENT) return CARE_NOT_NEEDED;
    add_trust(pet.needs[NEED_CLEAN] < 50 * PERCENT ? 6 : 2);
    pet.poops             = 0;
    pet.needs[NEED_CLEAN] = FULL;
    earn(3);
    pet_save();
    return CARE_DONE;
}

care_result_t pet_give_medicine(void) {
    if (pet.doses == 0) return CARE_NOT_NEEDED;
    if (medicine_timer) return CARE_LATER;
    pet.doses--;
    medicine_timer = MEDICINE_WAIT_S;
    earn(5);
    if (pet.doses == 0) {
        add_trust(20);
        tell("feels better!");
    }
    changed = true;
    pet_save();
    return CARE_DONE;
}

void pet_petted(uint8_t strokes, bool bitten) {
    if (bitten) {
        add_trust(-10);
    } else if (strokes >= 4) {
        const uint8_t good = MIN(strokes, 20);
        // A few minutes of rest before petting builds trust again
        static uint32_t last_at = 0;
        static bool     before  = false;
        if (!before || timer_elapsed32(last_at) > 5 * 60000) {
            add_trust(good);
            earn(5);
            before  = true;
            last_at = timer_read32();
        }
        add(NEED_FUN, good * PERCENT);
    }
    pet_save();
}

void pet_played(uint8_t catches, uint8_t leaps) {
    add(NEED_FUN, (int32_t)(catches * 12 + leaps * 3) * PERCENT);
    add(NEED_ENERGY, -(int32_t)leaps * PERCENT);
    if (catches) add_trust(MIN(catches * 3, 15));
    earn(MIN(catches * 2, 10));
    pet_save();
}

void pet_blinked_back(void) {
    add_trust(15);
    earn(3);
    pet_save();
}

static uint16_t *best_score(uint8_t game) {
    return game < FIRST_GAMES ? &pet.best[game] : &pet.more_best[game - FIRST_GAMES];
}

void pet_game_over(uint8_t game, uint16_t score) {
    if (score > *best_score(game)) *best_score(game) = score;
    if (pet.stage != STAGE_BOX) add(NEED_FUN, MIN(score, 30) * PERCENT);
    earn(MIN(score, 30));
    pet_save();
}

uint16_t pet_best_score(uint8_t game) {
    return *best_score(game);
}

// ---- Used by the cat ----

bool pet_wants_food(void) {
    return pet.needs[NEED_FOOD] < HUNGRY_BELOW && pet.bowl > 0;
}

void pet_eat(void) {
    const uint8_t bite = MIN(pet.bowl, 25);
    pet.bowl -= bite;
    add(NEED_FOOD, bite * PERCENT);
}

bool pet_is_tired(void) {
    return pet.needs[NEED_ENERGY] < TIRED_BELOW;
}

void pet_set_asleep(bool value) {
    asleep = value;
}

// ---- State ----

pet_stage_t pet_stage(void) {
    return pet.stage;
}

pet_trait_t pet_trait(void) {
    return pet.trait;
}

bool pet_asleep(void) {
    return pet.stage != STAGE_BOX && asleep;
}

pet_need_t pet_worst_need(void) {
    uint8_t worst = 0;
    for (uint8_t i = 1; i < NEED_COUNT; i++) {
        if (pet.needs[i] < pet.needs[worst]) worst = i;
    }
    return worst;
}

pet_mood_t pet_mood(void) {
    if (pet.stage == STAGE_BOX) return MOOD_OK;
    if (pet.doses) return MOOD_ILL;
    // It sleeps when it is tired, so that doesn't make it grumpy
    const uint16_t lowest = MIN(MIN(pet.needs[NEED_FOOD], pet.needs[NEED_FUN]), pet.needs[NEED_CLEAN]);
    return lowest < GRUMPY_BELOW ? MOOD_GRUMPY : lowest > HAPPY_ABOVE ? MOOD_HAPPY : MOOD_OK;
}

uint8_t pet_percent(pet_need_t need) {
    return pet.needs[need] / PERCENT;
}

uint8_t pet_bowl(void) {
    return pet.bowl;
}

uint8_t pet_poops(void) {
    return pet.poops;
}

uint8_t pet_hearts(void) {
    return pet.trust / TRUST_PER_HEART;
}

uint8_t pet_gifts(void) {
    return pet.gifts;
}

int8_t pet_new_gift(void) {
    return new_gift;
}

uint32_t pet_minutes(void) {
    return pet.seconds / 60;
}

uint32_t pet_since_growing(void) {
    return grown_at ? timer_elapsed32(grown_at) : UINT32_MAX;
}

bool pet_has_name(void) {
    return pet.name[0] != '\0';
}

const char *pet_name(void) {
    return pet_has_name() ? pet.name : "Kitty";
}

void pet_set_name(const char *name) {
    snprintf(pet.name, sizeof(pet.name), "%s", name);
    changed = true;
    pet_save();
}

const char *pet_news(void) {
    if (!news_waiting) return NULL;
    if (!news_shown) {
        news_shown = true;
        news_at    = timer_read32();
    }
    if (timer_elapsed32(news_at) >= NEWS_MS) {
        news_waiting = false;
        return NULL;
    }
    return news;
}
