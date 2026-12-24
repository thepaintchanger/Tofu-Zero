// SPDX-License-Identifier: GPL-2.0-or-later
// The virtual pet: its needs, health, trust in you and growth.
#pragma once

#include "quantum.h"

#define NAME_LENGTH 8

typedef enum { STAGE_BOX, STAGE_KITTEN, STAGE_YOUNG, STAGE_CAT, STAGE_KING, STAGE_COUNT } pet_stage_t;

typedef enum { NEED_FOOD, NEED_FUN, NEED_ENERGY, NEED_CLEAN, NEED_COUNT } pet_need_t;

typedef enum { MOOD_HAPPY, MOOD_OK, MOOD_GRUMPY, MOOD_ILL } pet_mood_t;

// Every kitten is born with one of these. You find out which by caring for it.
typedef enum { TRAIT_GREEDY, TRAIT_PLAYFUL, TRAIT_CUDDLY, TRAIT_SHY, TRAIT_SLEEPY, TRAIT_COUNT } pet_trait_t;

typedef enum { CARE_DONE, CARE_NOT_NEEDED, CARE_LATER } care_result_t;

void pet_load(void);
void pet_save(void);
void pet_tick(void);
void pet_key_pressed(void); // your work fills its bowl

// Care
care_result_t pet_fill_bowl(void);
care_result_t pet_clean(void);
care_result_t pet_give_medicine(void);
void          pet_petted(uint8_t strokes, bool bitten);
void          pet_played(uint8_t catches, uint8_t leaps);
void          pet_blinked_back(void);

// Used by the cat itself (cat.c)
void pet_eat(void);
bool pet_wants_food(void);
bool pet_is_tired(void);
void pet_set_asleep(bool asleep);

// State
pet_stage_t pet_stage(void);
pet_mood_t  pet_mood(void);
pet_trait_t pet_trait(void);
bool        pet_asleep(void);
uint8_t     pet_percent(pet_need_t need);
pet_need_t  pet_worst_need(void);
uint8_t     pet_bowl(void);  // 0-100
uint8_t     pet_poops(void);
uint8_t     pet_hearts(void); // trust, 0-5
uint8_t     pet_gifts(void);  // one bit for each kind of gift
int8_t      pet_new_gift(void); // on the floor right now, or -1
uint32_t    pet_minutes(void);  // together with you
uint32_t    pet_since_growing(void); // milliseconds

const char *pet_name(void);
bool        pet_has_name(void);
void        pet_set_name(const char *name);

// Something to tell the person, such as "Miso is hungry". NULL when there is
// nothing. It goes away a few seconds after it was first asked for.
const char *pet_news(void);

// Rewards a finished game and saves the score if it is a new record
enum { GAME_SNAKE, GAME_MEMORY, GAME_SNACKS, GAME_CLOUDS, GAME_RUN, GAME_MICE, GAME_COUNT };
void     pet_game_over(uint8_t game, uint16_t score);
uint16_t pet_best_score(uint8_t game);

// Drawing for the normal screens (pet_screen.c)
void pet_draw_idle(void);
void pet_draw_header(void);
