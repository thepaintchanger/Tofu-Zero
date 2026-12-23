// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "quantum.h"

// Custom keycodes. Keep the order in sync with "customKeycodes" in
// keymaps/vial/vial.json, and only add new ones at the end.
enum tofuzero_keycodes {
    TZ_KNOB = QK_KB_0, // Tap: next layer. Hold: settings menu.
    TZ_NEXT,           // Next layer
    TZ_PREV,           // Previous layer
    TZ_MENU,           // Settings menu
    // Shortcuts that adapt to Windows, macOS and Linux
    TZ_UNDO,
    TZ_REDO,
    TZ_CUT,
    TZ_COPY,
    TZ_PASTE,
    TZ_ALL,
    TZ_SAVE,
    TZ_FIND,
    TZ_ZOOMIN,
    TZ_ZOOMOUT,
    TZ_SHOT,
    TZ_DESKTOP,
    TZ_LOCK,
    TZ_KEYMAP_RANGE, // first keycode that a keymap can use for itself
};

// Name and light colour of each layer, defined in keymap.c
typedef struct {
    const char *name; // up to 10 characters; 5 or fewer are drawn large
    hsv_t       color;
} tofuzero_layer_t;

extern const tofuzero_layer_t tofuzero_layers[DYNAMIC_KEYMAP_LAYER_COUNT];

uint8_t tofuzero_current_layer(void);

// Settings menu (tofuzero.c)
typedef enum { MENU_CLOSED, MENU_BROWSE, MENU_EDIT } menu_state_t;

typedef struct {
    const char *name;
    char        value[12]; // text, or empty when `level` is used
    uint8_t     level;     // 0-255, drawn as a bar
} menu_line_t;

menu_state_t menu_state(void);
uint8_t      menu_selected(void);
uint8_t      menu_count(void);
void         menu_get_line(uint8_t index, menu_line_t *line);

// Optional, for keymaps: extra lines at the top of the menu
uint8_t     menu_extra_count(void);
const char *menu_extra_name(uint8_t index);
void        menu_extra_open(uint8_t index);

typedef enum { IDLE_CAT, IDLE_DISC, IDLE_KEYS, IDLE_COUNT } idle_screen_t;
idle_screen_t tofuzero_idle_screen(void);
bool          tofuzero_is_asleep(void);

// Display (display.c)
void display_knob_turned(uint16_t keycode);

// Labels (labels.c)
#define LABEL_SHORT 6 // characters that fit in one key of the grid
#define LABEL_LONG 20 // characters that fit on one line

// Writes a readable name for `keycode`. An empty string means "does nothing".
void label_for_keycode(uint16_t keycode, char *out, uint8_t max_chars);
