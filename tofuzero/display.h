// SPDX-License-Identifier: GPL-2.0-or-later
// Drawing on the 128x64 OLED. Clear the screen, draw, then show it.
#pragma once

#include "quantum.h"

#define SCREEN_W 128
#define SCREEN_H 64
#define SPLASH_MS 1500
#define IDLE_AFTER_MS 30000

typedef struct {
    uint8_t        width;
    uint8_t        height;
    const uint8_t *data; // columns of 8 pixels, lowest bit on top
} sprite_t;

void clear_screen(void);
void show_screen(void);

void    draw_pixel(int16_t x, int16_t y, bool on);
void    draw_fill(int16_t x, int16_t y, int16_t w, int16_t h);
void    draw_box(int16_t x, int16_t y, int16_t w, int16_t h, bool filled);
void    draw_sprite(int16_t x, int16_t y, const sprite_t *sprite, bool on);
int16_t text_width(const char *text, uint8_t scale);
void    draw_text(int16_t x, int16_t y, const char *text, uint8_t scale, bool on);
void    draw_text_centered(int16_t x, int16_t w, int16_t y, const char *text, uint8_t scale, bool on);
void    draw_title(int16_t x, int16_t w, int16_t y, const char *text);

// Optional, for keymaps: draw in the header of the key screen (x 64 to 98)
void draw_header_extra(void);
