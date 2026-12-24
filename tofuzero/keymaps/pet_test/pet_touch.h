// SPDX-License-Identifier: GPL-2.0-or-later
// Close-ups and play, where the knob is your hand.
#pragma once

#include "quantum.h"

typedef enum { TOUCH_NONE, TOUCH_PET, TOUCH_FEATHER, TOUCH_BLINK } touch_t;

void    touch_start(touch_t what);
void    touch_stop(void);
touch_t touch_current(void);

void touch_tick(void);
void touch_turn(int8_t direction);
void touch_press(void);
void touch_draw(void);
void touch_lights(void);

// The cat looks at you and slowly closes its eyes
void draw_slow_blink(uint32_t time);
