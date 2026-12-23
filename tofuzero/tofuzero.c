// SPDX-License-Identifier: GPL-2.0-or-later
// Knob button, custom keys, settings menu and sleep.
#include "tofuzero.h"

#include <stdio.h>

#define KNOB_DEBOUNCE_MS 10
#define KNOB_HOLD_MS 500
#define MENU_TIMEOUT_MS 15000

// ---- Saved settings ----

typedef union {
    uint32_t raw;
    struct {
        uint8_t magic; // tells our settings apart from an empty or older memory
        uint8_t screen_level;
        uint8_t idle_screen;
        uint8_t sleep_index;
    };
} settings_t;

_Static_assert(sizeof(settings_t) == sizeof(uint32_t), "settings must fit in the keyboard's EEPROM word");

#define SETTINGS_MAGIC 0x72

static const uint8_t sleep_minutes[] = {1, 5, 15, 30, 60, 0}; // 0 = never

static const settings_t default_settings = {
    .magic        = SETTINGS_MAGIC,
    .screen_level = 160,
    .idle_screen  = IDLE_CAT,
    .sleep_index  = 1,
};

static settings_t settings;

static void settings_load(void) {
    settings.raw = eeconfig_read_kb();
    if (settings.magic != SETTINGS_MAGIC || settings.idle_screen >= IDLE_COUNT || settings.sleep_index >= ARRAY_SIZE(sleep_minutes)) {
        settings = default_settings;
        eeconfig_update_kb(settings.raw);
        // Effect numbers saved by an older firmware mean something else now
        eeconfig_update_rgb_matrix_default();
    }
}

idle_screen_t tofuzero_idle_screen(void) {
    return settings.idle_screen;
}

bool tofuzero_is_asleep(void) {
    const uint32_t minutes = sleep_minutes[settings.sleep_index];
    return minutes && last_input_activity_elapsed() > minutes * 60000;
}

// ---- Layers ----

uint8_t tofuzero_current_layer(void) {
    const uint8_t layer = get_highest_layer(layer_state | default_layer_state);
    return MIN(layer, DYNAMIC_KEYMAP_LAYER_COUNT - 1);
}

static bool layer_is_empty(uint8_t layer) {
    for (uint8_t row = 0; row < KNOB_ROW; row++) {
        for (uint8_t col = 0; col < MATRIX_COLS; col++) {
            const uint16_t keycode = keymap_key_to_keycode(layer, (keypos_t){.row = row, .col = col});
            if (keycode != KC_NO && keycode != KC_TRNS) return false;
        }
    }
    return true;
}

// Moves one layer up or down, skipping layers without any keys
static void layer_step(int8_t direction) {
    uint8_t layer = tofuzero_current_layer();
    for (uint8_t i = 1; i < DYNAMIC_KEYMAP_LAYER_COUNT; i++) {
        layer = (layer + DYNAMIC_KEYMAP_LAYER_COUNT + direction) % DYNAMIC_KEYMAP_LAYER_COUNT;
        if (!layer_is_empty(layer)) {
            layer_move(layer);
            return;
        }
    }
}

// ---- Settings menu ----

typedef struct {
    uint8_t     mode;
    const char *name;
} effect_t;

static const effect_t effects[] = {
    {RGB_MATRIX_CUSTOM_LAYER_GLOW, "Layers"},
    {RGB_MATRIX_SOLID_COLOR, "Solid"},
    {RGB_MATRIX_BREATHING, "Breathing"},
    {RGB_MATRIX_CYCLE_ALL, "Cycle"},
    {RGB_MATRIX_CYCLE_LEFT_RIGHT, "Rainbow"},
    {RGB_MATRIX_CYCLE_PINWHEEL, "Pinwheel"},
    {RGB_MATRIX_RAINBOW_MOVING_CHEVRON, "Chevron"},
    {RGB_MATRIX_RAINDROPS, "Raindrops"},
    {RGB_MATRIX_TYPING_HEATMAP, "Heatmap"},
    {RGB_MATRIX_SOLID_REACTIVE_SIMPLE, "Reactive"},
    {RGB_MATRIX_SPLASH, "Splash"},
};

enum { ITEM_LIGHTS, ITEM_COLOR, ITEM_LEVEL, ITEM_SPEED, ITEM_SCREEN, ITEM_IDLE, ITEM_SLEEP, ITEM_UPDATE, ITEM_EXIT, ITEM_COUNT };

static const char *const item_names[ITEM_COUNT] = {"Lights", "Colour", "Bright", "Speed", "Screen", "Idle", "Sleep", "Update", "Exit"};
static const char *const idle_names[IDLE_COUNT] = {"Cat", "Disc", "Keys"};

static menu_state_t state = MENU_CLOSED;
static uint8_t      selected;
static uint32_t     menu_time;

menu_state_t menu_state(void) {
    return state;
}

uint8_t menu_selected(void) {
    return selected;
}

__attribute__((weak)) uint8_t menu_extra_count(void) {
    return 0;
}
__attribute__((weak)) const char *menu_extra_name(uint8_t index) {
    return "";
}
__attribute__((weak)) void menu_extra_open(uint8_t index) {}

uint8_t menu_count(void) {
    return menu_extra_count() + ITEM_COUNT;
}

// The selected setting, or a negative number for the extra lines above them
static int8_t selected_item(void) {
    return selected - menu_extra_count();
}

// Index in `effects`, or -1 when the lights are off or show another effect
static int8_t effect_index(void) {
    if (!rgb_matrix_is_enabled()) return -1;
    for (uint8_t i = 0; i < ARRAY_SIZE(effects); i++) {
        if (effects[i].mode == rgb_matrix_get_mode()) return i;
    }
    return -1;
}

void menu_get_line(uint8_t index, menu_line_t *line) {
    if (index < menu_extra_count()) {
        line->name = menu_extra_name(index);
        snprintf(line->value, sizeof(line->value), ">");
        return;
    }
    index -= menu_extra_count();

    line->name = item_names[index];
    switch (index) {
        case ITEM_LIGHTS: {
            const int8_t effect = effect_index();
            snprintf(line->value, sizeof(line->value), "%s", effect >= 0 ? effects[effect].name : rgb_matrix_is_enabled() ? "Vial" : "Off");
            break;
        }
        case ITEM_COLOR:
            // Layer Glow has its own colours
            if (rgb_matrix_get_mode() == RGB_MATRIX_CUSTOM_LAYER_GLOW) {
                snprintf(line->value, sizeof(line->value), "By layer");
            } else {
                line->level = rgb_matrix_get_hue();
            }
            break;
        case ITEM_LEVEL:
            line->level = rgb_matrix_get_val() * 255 / RGB_MATRIX_MAXIMUM_BRIGHTNESS;
            break;
        case ITEM_SPEED:
            line->level = rgb_matrix_get_speed();
            break;
        case ITEM_SCREEN:
            line->level = settings.screen_level;
            break;
        case ITEM_IDLE:
            snprintf(line->value, sizeof(line->value), "%s", idle_names[settings.idle_screen]);
            break;
        case ITEM_SLEEP:
            if (sleep_minutes[settings.sleep_index]) {
                snprintf(line->value, sizeof(line->value), "%u min", sleep_minutes[settings.sleep_index]);
            } else {
                snprintf(line->value, sizeof(line->value), "Never");
            }
            break;
        case ITEM_UPDATE:
            snprintf(line->value, sizeof(line->value), state == MENU_EDIT && selected_item() == index ? "Press: yes" : ">");
            break;
        case ITEM_EXIT:
            snprintf(line->value, sizeof(line->value), "<");
            break;
    }
}

static void menu_open(void) {
    state     = MENU_BROWSE;
    selected  = 0;
    menu_time = timer_read32();
}

// Changes are applied right away while turning, and saved here
static void menu_save(void) {
    eeconfig_update_kb(settings.raw);
    eeconfig_force_flush_rgb_matrix();
}

static void menu_close(void) {
    if (state == MENU_EDIT) menu_save();
    state = MENU_CLOSED;
}

static uint8_t step_level(uint8_t level, int8_t direction, uint8_t step, uint8_t min, uint8_t max) {
    const int16_t next = level + direction * step;
    return next < min ? min : next > max ? max : next;
}

static void menu_change(int8_t direction) {
    const uint8_t hue = rgb_matrix_get_hue();
    const uint8_t sat = rgb_matrix_get_sat();
    const uint8_t val = rgb_matrix_get_val();

    switch (selected_item()) {
        case ITEM_LIGHTS: {
            // Position 0 is off, followed by the effects
            const uint8_t count = ARRAY_SIZE(effects) + 1;
            const uint8_t next  = (effect_index() + 1 + count + direction) % count;
            if (next == 0) {
                rgb_matrix_disable_noeeprom();
            } else {
                rgb_matrix_enable_noeeprom();
                rgb_matrix_mode_noeeprom(effects[next - 1].mode);
            }
            break;
        }
        case ITEM_COLOR:
            if (rgb_matrix_get_mode() != RGB_MATRIX_CUSTOM_LAYER_GLOW) rgb_matrix_sethsv_noeeprom((uint8_t)(hue + direction * 8), 255, val);
            break;
        case ITEM_LEVEL:
            rgb_matrix_sethsv_noeeprom(hue, sat, step_level(val, direction, 8, 0, RGB_MATRIX_MAXIMUM_BRIGHTNESS));
            break;
        case ITEM_SPEED:
            rgb_matrix_set_speed_noeeprom(step_level(rgb_matrix_get_speed(), direction, 16, 0, 255));
            break;
        case ITEM_SCREEN:
            settings.screen_level = step_level(settings.screen_level, direction, 16, 0, 255);
            oled_set_brightness(settings.screen_level);
            break;
        case ITEM_IDLE:
            settings.idle_screen = (settings.idle_screen + IDLE_COUNT + direction) % IDLE_COUNT;
            break;
        case ITEM_SLEEP:
            settings.sleep_index = step_level(settings.sleep_index, direction, 1, 0, ARRAY_SIZE(sleep_minutes) - 1);
            break;
        case ITEM_UPDATE:
            state = MENU_BROWSE; // turning away cancels
            break;
    }
}

static void menu_turn(int8_t direction) {
    menu_time = timer_read32();
    if (state == MENU_EDIT) {
        menu_change(direction);
    } else {
        selected = (selected + menu_count() + direction) % menu_count();
    }
}

static void menu_press(void) {
    menu_time = timer_read32();
    if (selected < menu_extra_count()) {
        menu_close();
        menu_extra_open(selected);
    } else if (selected_item() == ITEM_EXIT) {
        menu_close();
    } else if (state == MENU_BROWSE) {
        state = MENU_EDIT;
    } else if (selected_item() == ITEM_UPDATE) {
        menu_close();
        reset_keyboard();
    } else {
        menu_save();
        state = MENU_BROWSE;
    }
}

// ---- Shortcuts that differ between operating systems ----

typedef struct {
    uint16_t windows;
    uint16_t mac;
    uint16_t linux_;
} shortcut_t;

// The zoom keys use the number pad because + moves around between layouts
static const shortcut_t shortcuts[] = {
    [TZ_UNDO - TZ_UNDO]    = {LCTL(KC_Z), LGUI(KC_Z), LCTL(KC_Z)},
    [TZ_REDO - TZ_UNDO]    = {LCTL(KC_Y), LSG(KC_Z), LCTL(LSFT(KC_Z))},
    [TZ_CUT - TZ_UNDO]     = {LCTL(KC_X), LGUI(KC_X), LCTL(KC_X)},
    [TZ_COPY - TZ_UNDO]    = {LCTL(KC_C), LGUI(KC_C), LCTL(KC_C)},
    [TZ_PASTE - TZ_UNDO]   = {LCTL(KC_V), LGUI(KC_V), LCTL(KC_V)},
    [TZ_ALL - TZ_UNDO]     = {LCTL(KC_A), LGUI(KC_A), LCTL(KC_A)},
    [TZ_SAVE - TZ_UNDO]    = {LCTL(KC_S), LGUI(KC_S), LCTL(KC_S)},
    [TZ_FIND - TZ_UNDO]    = {LCTL(KC_F), LGUI(KC_F), LCTL(KC_F)},
    [TZ_ZOOMIN - TZ_UNDO]  = {LCTL(KC_PPLS), LGUI(KC_PPLS), LCTL(KC_PPLS)},
    [TZ_ZOOMOUT - TZ_UNDO] = {LCTL(KC_PMNS), LGUI(KC_PMNS), LCTL(KC_PMNS)},
    [TZ_SHOT - TZ_UNDO]    = {LSG(KC_S), LSG(KC_4), KC_PSCR},
    [TZ_DESKTOP - TZ_UNDO] = {LGUI(KC_D), KC_F11, LGUI(KC_D)},
    [TZ_LOCK - TZ_UNDO]    = {LGUI(KC_L), LCTL(LGUI(KC_Q)), LGUI(KC_L)},
};

static uint16_t shortcut_for_host(uint16_t keycode) {
    const shortcut_t *shortcut = &shortcuts[keycode - TZ_UNDO];
    switch (detected_host_os()) {
        case OS_MACOS:
        case OS_IOS:
            return shortcut->mac;
        case OS_LINUX:
            return shortcut->linux_;
        default:
            return shortcut->windows;
    }
}

// ---- Keys and knob ----

static bool     knob_held = false;
static uint32_t knob_time;

bool process_record_kb(uint16_t keycode, keyrecord_t *record) {
    const bool    pressed = record->event.pressed;
    const uint8_t row     = record->event.key.row;
    const bool    turned  = row == KEYLOC_ENCODER_CW || row == KEYLOC_ENCODER_CCW;

    // While the menu is open, the knob belongs to it and any key closes it
    if (state != MENU_CLOSED) {
        if (pressed) {
            if (turned) {
                menu_turn(row == KEYLOC_ENCODER_CW ? 1 : -1);
            } else if (row == KNOB_ROW) {
                menu_press();
            } else {
                menu_close();
            }
        }
        return false;
    }

    if (!process_record_user(keycode, record)) return false;
    if (turned && pressed) display_knob_turned(keycode);

    switch (keycode) {
        case TZ_KNOB:
            if (pressed) {
                knob_held = true;
                knob_time = timer_read32();
            } else if (knob_held) {
                knob_held = false;
                layer_step(1);
            }
            return false;
        case TZ_NEXT:
            if (pressed) layer_step(1);
            return false;
        case TZ_PREV:
            if (pressed) layer_step(-1);
            return false;
        case TZ_MENU:
            if (pressed) menu_open();
            return false;
        case TZ_UNDO ... TZ_LOCK:
            if (pressed) {
                register_code16(shortcut_for_host(keycode));
            } else {
                unregister_code16(shortcut_for_host(keycode));
            }
            return false;
    }
    return true;
}

// The knob button has its own pin instead of a place in the key matrix, so
// add it to the scan result as an extra row.
extern matrix_row_t matrix[MATRIX_ROWS];

void matrix_init_kb(void) {
    gpio_set_pin_input_high(KNOB_BUTTON_PIN);
    matrix_init_user();
}

void matrix_scan_kb(void) {
    static bool     is_down = false;
    static uint32_t changed_at;

    const bool reading = !gpio_read_pin(KNOB_BUTTON_PIN);
    if (reading == is_down) {
        changed_at = timer_read32();
    } else if (timer_elapsed32(changed_at) >= KNOB_DEBOUNCE_MS) {
        is_down = reading;
    }
    matrix[KNOB_ROW] = is_down ? (matrix_row_t)1 << KNOB_COL : 0;

    matrix_scan_user();
}

// ---- Start-up and background work ----

void keyboard_post_init_kb(void) {
    settings_load();
    oled_set_brightness(settings.screen_level);
    keyboard_post_init_user();
}

void housekeeping_task_kb(void) {
    if (knob_held && timer_elapsed32(knob_time) >= KNOB_HOLD_MS) {
        knob_held = false;
        menu_open();
    }
    if (state != MENU_CLOSED && timer_elapsed32(menu_time) >= MENU_TIMEOUT_MS) {
        menu_close();
    }

    // The lights sleep together with the screen
    if (rgb_matrix_get_suspend_state() != tofuzero_is_asleep()) {
        rgb_matrix_set_suspend_state(tofuzero_is_asleep());
    }

    housekeeping_task_user();
}
