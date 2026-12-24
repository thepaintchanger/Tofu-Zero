// SPDX-License-Identifier: GPL-2.0-or-later
// Choosing a name with the knob.
#pragma once

#include "quantum.h"

void name_start(void);
bool name_active(void);
void name_cancel(void);
void name_turn(int8_t direction);
void name_press(void);
void name_draw(void);
