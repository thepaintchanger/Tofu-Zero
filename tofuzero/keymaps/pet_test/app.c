// SPDX-License-Identifier: GPL-2.0-or-later
// Fits the pet and the games into the normal firmware.
#include "app.h"

#include "cat.h"
#include "pet.h"

#define HOLD_MS 500
#define CLOSE_AFTER_MS 60000

// In the settings menu, and in the order of the keycodes
static const app_t *const menu_apps[] = {&pet_app, &games_app};
static const app_t *const key_apps[]  = {&pet_app, &snake_app, &memory_app, &games_app};

static const app_t *current = NULL;
static uint32_t     used_at;
static uint32_t     knob_down_at;
static bool         knob_down = false;
static uint32_t     random_state = 2463534242;

uint8_t random_below(uint8_t limit) {
    random_state ^= random_state << 13;
    random_state ^= random_state >> 17;
    random_state ^= random_state << 5;
    return (random_state >> 8) % limit;
}

// ---- Opening and closing ----

void app_open(const app_t *app) {
    app_close();
    random_state ^= timer_read32();
    if (random_state == 0) random_state = 1;
    knob_down = false;
    current   = app;
    app_keep_open();
    if (app->open) app->open();
}

void app_close(void) {
    const app_t *closing = current;
    current              = NULL;
    if (closing && closing->close) closing->close();
}

void app_keep_open(void) {
    used_at = timer_read32();
}

// The apps are the first lines of the settings menu
uint8_t menu_extra_count(void) {
    return ARRAY_SIZE(menu_apps);
}

const char *menu_extra_name(uint8_t index) {
    return menu_apps[index]->name;
}

void menu_extra_open(uint8_t index) {
    app_open(menu_apps[index]);
}

// ---- Input ----

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    const bool    pressed = record->event.pressed;
    const uint8_t row     = record->event.key.row;
    const uint8_t col     = record->event.key.col;
    const bool    turned  = row == KEYLOC_ENCODER_CW || row == KEYLOC_ENCODER_CCW;
    const bool    is_key  = row < KNOB_ROW;

    if (pressed && is_key && !(current && current->takes_keys)) pet_key_pressed();

    if (current) {
        if (turned) {
            if (pressed) {
                app_keep_open();
                current->turn(row == KEYLOC_ENCODER_CW ? 1 : -1);
            }
            return false;
        }
        if (row == KNOB_ROW) {
            // Tap is for the app, holding closes it (see housekeeping)
            if (pressed) {
                app_keep_open();
                knob_down    = true;
                knob_down_at = timer_read32();
            } else if (knob_down) {
                knob_down = false;
                current->press();
            }
            return false;
        }
        if (current->takes_keys) {
            // Let releases through, for keys that were held when the app opened
            if (!pressed) return true;
            app_keep_open();
            if (is_key) current->key(row, col);
            return false;
        }
    }

    if (pressed) {
        switch (keycode) {
            case TZ_PET ... TZ_GAMES:
                app_open(key_apps[keycode - TZ_PET]);
                return false;
        }
    }
    return true;
}

// ---- Background work ----

void keyboard_post_init_user(void) {
    pet_load();
}

void housekeeping_task_user(void) {
    pet_tick();
    cat_tick();
    if (!current) return;

    if (knob_down && timer_elapsed32(knob_down_at) >= HOLD_MS) {
        app_close();
    } else if (timer_elapsed32(used_at) >= CLOSE_AFTER_MS) {
        app_close();
    } else if (current->tick) {
        current->tick();
    }
}

// ---- Screen and lights ----

bool oled_task_user(void) {
    if (current) {
        clear_screen();
        current->draw();
        show_screen();
        return false;
    }
    // The pet replaces the cat of the idle screen
    if (last_input_activity_elapsed() > IDLE_AFTER_MS && tofuzero_idle_screen() == IDLE_CAT) {
        clear_screen();
        pet_draw_idle();
        show_screen();
        return false;
    }
    return true;
}

void draw_header_extra(void) {
    pet_draw_header();
}

void light_key_level(uint8_t row, uint8_t col, uint8_t hue, uint8_t sat, uint8_t level) {
    const uint8_t led = g_led_config.matrix_co[row][col];
    if (led == NO_LED) return;
    const hsv_t hsv = {hue, sat, (uint16_t)MAX(rgb_matrix_get_val(), 40) * level / 255};
    const rgb_t rgb = hsv_to_rgb(hsv);
    rgb_matrix_set_color(led, rgb.r, rgb.g, rgb.b);
}

void light_key(uint8_t row, uint8_t col, uint8_t hue, uint8_t sat, bool on) {
    light_key_level(row, col, hue, sat, on ? 255 : 0);
}

bool rgb_matrix_indicators_user(void) {
    if (current && current->lights) current->lights();
    return true;
}
