// SPDX-License-Identifier: GPL-2.0-or-later
// The virtual pet: its needs, moods and growth.
#pragma once

#include "quantum.h"

typedef enum { STAGE_BOX, STAGE_KITTEN, STAGE_CAT, STAGE_KING } pet_stage_t;

typedef enum { NEED_FOOD, NEED_FUN, NEED_ENERGY, NEED_CLEAN, NEED_COUNT } pet_need_t;

typedef enum { MOOD_HAPPY, MOOD_OK, MOOD_GRUMPY, MOOD_ASLEEP } pet_mood_t;

typedef enum { ACT_NONE, ACT_FEED, ACT_CUDDLE, ACT_PLAY, ACT_WASH, ACT_MUNCH, ACT_GROW } pet_act_t;

void pet_load(void);
void pet_tick(void);
void pet_key_pressed(void); // each key press is a small bite of food

// Care. Returns false, and does nothing, when the pet doesn't need it.
bool pet_feed(void);
bool pet_cuddle(void);
bool pet_play(void);
bool pet_wash(void);
void pet_toggle_sleep(void);

// Rewards a finished game and saves the score if it is a new record
void     pet_game_over(uint8_t game, uint16_t score);
uint16_t pet_best_score(uint8_t game);
enum { GAME_SNAKE, GAME_MEMORY, GAME_COUNT };

pet_stage_t pet_stage(void);
pet_mood_t  pet_mood(void);
uint8_t     pet_percent(pet_need_t need);
pet_need_t  pet_worst_need(void);
uint8_t     pet_poops(void);
uint32_t    pet_points(void);
uint32_t    pet_next_stage_points(void); // 0 when fully grown

// What it is doing right now, for the animation
pet_act_t pet_act(void);
uint32_t  pet_act_elapsed(void);

// Drawing (pet_screen.c)
void pet_draw_idle(void);
void pet_draw_header(int16_t x, int16_t y);
