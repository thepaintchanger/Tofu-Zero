// SPDX-License-Identifier: GPL-2.0-or-later
// What the cat is doing, and how that looks.
#pragma once

#include "quantum.h"

#define FLOOR 62 // y of the floor line

void cat_tick(void);
void cat_draw(void); // the cat, or the box that it starts in

void cat_celebrate(void); // just grew
void cat_greet(void);     // comes to the front to look at you
void cat_shake_box(void);
void cat_wake(void);
void cat_run_to_bowl(void);
bool cat_is_resting(void); // sits or lies still, and isn't asleep
bool cat_watches_window(void);

// Middle of the cat's head, for hearts and thought balloons
int16_t cat_head_x(void);
int16_t cat_head_y(void);

// Poses for playing. `x` is the middle of the cat.
typedef enum { PLAY_STAND, PLAY_WALK, PLAY_CROUCH, PLAY_LEAP, PLAY_LAND, PLAY_BORED } play_pose_t;
void    cat_draw_playing(play_pose_t pose, int16_t x, int16_t height, bool left, uint32_t time);
int16_t cat_reach(void); // from its middle to its paws

// The same, but always the size of a kitten
void cat_draw_small(play_pose_t pose, int16_t x, int16_t height, uint32_t time);
