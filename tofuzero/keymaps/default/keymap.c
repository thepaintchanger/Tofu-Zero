// SPDX-License-Identifier: GPL-2.0-or-later
#include QMK_KEYBOARD_H

enum layers { MEDIA, EDIT, SCENES, MACROS };

// Name and light colour (hue, saturation, value) of each layer.
// The brightness comes from the settings menu, so leave value at 255.
const tofuzero_layer_t tofuzero_layers[DYNAMIC_KEYMAP_LAYER_COUNT] = {
    [MEDIA]  = {"MEDIA", {128, 255, 255}}, // cyan
    [EDIT]   = {"EDIT", {85, 255, 255}},   // green
    [SCENES] = {"OBS", {0, 255, 255}},     // red
    [MACROS] = {"MACRO", {200, 255, 255}}, // purple
};

// The last key of each layer is the knob button.
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [MEDIA] = LAYOUT(
        KC_MPRV,  KC_MPLY,    KC_MNXT,
        KC_MUTE,  TZ_SHOT,    KC_CALC,
        KC_MYCM,  TZ_DESKTOP, TZ_LOCK,
        TZ_KNOB
    ),
    [EDIT] = LAYOUT(
        TZ_UNDO,  TZ_REDO,    TZ_FIND,
        TZ_CUT,   TZ_COPY,    TZ_PASTE,
        TZ_ALL,   TZ_SAVE,    TZ_SHOT,
        TZ_KNOB
    ),
    // F13-F21 are not on normal keyboards, so they never clash with other
    // shortcuts. Assign them to scenes in OBS under Settings > Hotkeys.
    [SCENES] = LAYOUT(
        KC_F13,   KC_F14,     KC_F15,
        KC_F16,   KC_F17,     KC_F18,
        KC_F19,   KC_F20,     KC_F21,
        TZ_KNOB
    ),
    // Record these in the Macros tab of Vial
    [MACROS] = LAYOUT(
        QK_MACRO_0, QK_MACRO_1, QK_MACRO_2,
        QK_MACRO_3, QK_MACRO_4, QK_MACRO_5,
        QK_MACRO_6, QK_MACRO_7, QK_MACRO_8,
        TZ_KNOB
    ),
};

const uint16_t PROGMEM encoder_map[][NUM_ENCODERS][NUM_DIRECTIONS] = {
    [MEDIA]  = {ENCODER_CCW_CW(KC_VOLD, KC_VOLU)},
    [EDIT]   = {ENCODER_CCW_CW(TZ_ZOOMOUT, TZ_ZOOMIN)},
    [SCENES] = {ENCODER_CCW_CW(KC_VOLD, KC_VOLU)},
    [MACROS] = {ENCODER_CCW_CW(MS_WHLU, MS_WHLD)},
};
