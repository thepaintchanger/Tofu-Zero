// SPDX-License-Identifier: GPL-2.0-or-later
// Everything that is drawn on the 128x64 OLED.
#include "display.h"
#include "tofuzero.h"

#include <string.h>

#include OLED_FONT_H
#include "animations/cat.h"
#include "animations/disc.h"

#define CHAR_W 6

#define KNOB_NOTE_MS 900
#define CAT_FRAME_MS 333
#define DISC_FRAME_MS 120

static uint8_t screen[SCREEN_W * SCREEN_H / 8];

static uint16_t knob_keycode = KC_NO;
static uint32_t knob_time    = 0;

// ---- Drawing ----

void draw_pixel(int16_t x, int16_t y, bool on) {
    if (x < 0 || x >= SCREEN_W || y < 0 || y >= SCREEN_H) return;
    const uint8_t mask = 1 << (y % 8);
    if (on) {
        screen[y / 8 * SCREEN_W + x] |= mask;
    } else {
        screen[y / 8 * SCREEN_W + x] &= ~mask;
    }
}

void draw_fill(int16_t x, int16_t y, int16_t w, int16_t h) {
    for (int16_t i = x; i < x + w; i++) {
        for (int16_t j = y; j < y + h; j++) draw_pixel(i, j, true);
    }
}

// Rectangle with rounded corners
void draw_box(int16_t x, int16_t y, int16_t w, int16_t h, bool filled) {
    if (filled) {
        draw_fill(x + 1, y, w - 2, h);
        draw_fill(x, y + 1, 1, h - 2);
        draw_fill(x + w - 1, y + 1, 1, h - 2);
    } else {
        draw_fill(x + 1, y, w - 2, 1);
        draw_fill(x + 1, y + h - 1, w - 2, 1);
        draw_fill(x, y + 1, 1, h - 2);
        draw_fill(x + w - 1, y + 1, 1, h - 2);
    }
}

int16_t text_width(const char *text, uint8_t scale) {
    return strlen(text) * CHAR_W * scale - scale; // no gap after the last letter
}

void draw_text(int16_t x, int16_t y, const char *text, uint8_t scale, bool on) {
    for (; *text; text++, x += CHAR_W * scale) {
        for (uint8_t col = 0; col < CHAR_W; col++) {
            const uint8_t bits = pgm_read_byte(&font[(uint8_t)*text * CHAR_W + col]);
            for (uint8_t row = 0; row < 8; row++) {
                if (!(bits & (1 << row))) continue;
                for (uint8_t i = 0; i < scale * scale; i++) {
                    draw_pixel(x + col * scale + i % scale, y + row * scale + i / scale, on);
                }
            }
        }
    }
}

void draw_text_centered(int16_t x, int16_t w, int16_t y, const char *text, uint8_t scale, bool on) {
    draw_text(x + (w - text_width(text, scale)) / 2, y, text, scale, on);
}

void draw_sprite(int16_t x, int16_t y, const sprite_t *sprite, bool on) {
    for (uint8_t row = 0; row < sprite->height; row++) {
        for (uint8_t col = 0; col < sprite->width; col++) {
            const uint8_t bits = pgm_read_byte(&sprite->data[row / 8 * sprite->width + col]);
            if (bits & (1 << (row % 8))) draw_pixel(x + col, y + row, on);
        }
    }
}

// Uses large letters when the text fits in `w`
void draw_title(int16_t x, int16_t w, int16_t y, const char *text) {
    const uint8_t scale = text_width(text, 2) <= w ? 2 : 1;
    draw_text_centered(x, w, scale == 2 ? y : y + 4, text, scale, true);
}

// ---- Screens ----

// A keymap can add something between the layer name and the dots
__attribute__((weak)) void draw_header_extra(void) {}

static void draw_layer_dots(int16_t right, int16_t y) {
    const uint8_t layer = tofuzero_current_layer();
    int16_t       x     = right - DYNAMIC_KEYMAP_LAYER_COUNT * 7 + 2;
    for (uint8_t i = 0; i < DYNAMIC_KEYMAP_LAYER_COUNT; i++, x += 7) {
        if (i == layer) {
            draw_box(x, y, 5, 5, true);
        } else {
            draw_fill(x + 2, y + 2, 1, 1);
        }
    }
}

static void draw_keys(void) {
    char label[LABEL_LONG + 1];

    // Header: what the knob just did, or the layer name
    if (knob_keycode != KC_NO && timer_elapsed32(knob_time) < KNOB_NOTE_MS) {
        label_for_keycode(knob_keycode, label, LABEL_LONG);
        draw_box(0, 0, SCREEN_W, 11, true);
        draw_text_centered(0, SCREEN_W, 2, label, 1, false);
    } else {
        draw_text(1, 1, tofuzero_layers[tofuzero_current_layer()].name, 1, true);
        draw_layer_dots(SCREEN_W, 2);
        draw_header_extra();
        draw_fill(0, 10, SCREEN_W, 1);
    }

    for (uint8_t row = 0; row < KNOB_ROW; row++) {
        for (uint8_t col = 0; col < MATRIX_COLS; col++) {
            const keypos_t key = {.row = row, .col = col};
            label_for_keycode(keymap_key_to_keycode(layer_switch_get_layer(key), key), label, LABEL_SHORT);
            if (!label[0]) continue;

            const int16_t x       = col * 43;
            const int16_t y       = 13 + row * 17;
            const bool    pressed = matrix_is_on(row, col);
            draw_box(x, y, 42, 16, pressed);
            draw_text_centered(x, 42, y + 5, label, 1, !pressed);
        }
    }
}

static void draw_menu(void) {
    const uint8_t rows     = 5;
    const uint8_t selected = menu_selected();
    const uint8_t first    = selected < rows ? 0 : selected - rows + 1;

    draw_text(1, 1, "SETTINGS", 1, true);
    draw_fill(0, 10, SCREEN_W, 1);

    for (uint8_t i = 0; i < rows && first + i < menu_count(); i++) {
        const uint8_t index   = first + i;
        const int16_t y       = 13 + i * 10;
        const bool    editing = index == selected && menu_state() == MENU_EDIT;
        const bool    marked  = index == selected && !editing;

        menu_line_t line = {0};
        menu_get_line(index, &line);

        if (marked) draw_box(0, y, SCREEN_W, 10, true);
        draw_text(3, y + 2, line.name, 1, !marked);

        if (editing) draw_box(62, y, 66, 10, true);
        const bool on = !(marked || editing);
        if (line.value[0]) {
            draw_text(SCREEN_W - 3 - text_width(line.value, 1), y + 2, line.value, 1, on);
        } else {
            const uint8_t length = line.level * 58 / 255;
            for (uint8_t x = 0; x < 58; x++) {
                // Filled part is thick, the rest is a thin line
                for (uint8_t j = (x < length ? 0 : 2); j < (x < length ? 4 : 3); j++) {
                    draw_pixel(66 + x, y + 3 + j, on);
                }
            }
        }
    }
}

static void draw_animation(idle_screen_t which) {
    const uint32_t now   = timer_read32();
    const uint8_t *frame = which == IDLE_DISC ? disc_frames[now / DISC_FRAME_MS % ARRAY_SIZE(disc_frames)] : cat_frames[now / CAT_FRAME_MS % ARRAY_SIZE(cat_frames)];
    for (uint8_t page = 0; page < 8; page++) {
        memcpy_P(&screen[page * SCREEN_W], &frame[page * 64], 64);
    }
}

static void draw_idle(void) {
    draw_animation(tofuzero_idle_screen());
    draw_title(64, 62, 20, tofuzero_layers[tofuzero_current_layer()].name);
    draw_layer_dots(110, 44);
}

static void draw_splash(void) {
    draw_animation(IDLE_CAT);
    draw_title(64, 62, 14, "TOFU");
    draw_title(64, 62, 34, "ZERO");
}

void clear_screen(void) {
    memset(screen, 0, sizeof(screen));
}

void show_screen(void) {
    oled_set_cursor(0, 0);
    oled_write_raw((const char *)screen, sizeof(screen));
}

void display_knob_turned(uint16_t keycode) {
    knob_keycode = keycode;
    knob_time    = timer_read32();
}

bool oled_task_kb(void) {
    if (tofuzero_is_asleep()) {
        if (is_oled_on()) oled_off();
        return false;
    }
    if (!is_oled_on()) oled_on();
    // A keymap can draw its own screen instead
    if (menu_state() == MENU_CLOSED && timer_read32() >= SPLASH_MS && !oled_task_user()) return false;

    clear_screen();
    if (menu_state() != MENU_CLOSED) {
        draw_menu();
    } else if (timer_read32() < SPLASH_MS) {
        draw_splash();
    } else if (last_input_activity_elapsed() > IDLE_AFTER_MS && tofuzero_idle_screen() != IDLE_KEYS) {
        draw_idle();
    } else {
        draw_keys();
    }
    show_screen();
    return false;
}

// The screen keeps its picture while the keyboard waits for new firmware
bool shutdown_kb(bool jump_to_bootloader) {
    if (!shutdown_user(jump_to_bootloader)) return false;
    if (jump_to_bootloader) {
        clear_screen();
        draw_title(0, SCREEN_W, 8, "UPDATE");
        draw_text_centered(0, SCREEN_W, 34, "Copy the .uf2 file", 1, true);
        draw_text_centered(0, SCREEN_W, 46, "to the RPI-RP2 drive", 1, true);
        show_screen();
        oled_render_dirty(true);
    }
    return true;
}
