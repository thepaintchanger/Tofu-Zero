// SPDX-License-Identifier: GPL-2.0-or-later
// Turns keycodes into short names that a person can read on the screen.
#include "tofuzero.h"

#include <stdio.h>
#include <string.h>

#ifdef VIAL_TAP_DANCE_ENABLE
#    include "dynamic_keymap.h"
#    include "vial.h"
#endif

typedef struct {
    uint16_t    keycode;
    const char *small; // up to LABEL_SHORT characters
    const char *large; // up to LABEL_LONG characters
} label_t;

// clang-format off
static const label_t labels[] = {
    // Tofu Zero
    {TZ_KNOB,    "Knob",   "Next layer"},
    {TZ_NEXT,    "Layer+", "Next layer"},
    {TZ_PREV,    "Layer-", "Previous layer"},
    {TZ_MENU,    "Menu",   "Settings"},
    {TZ_UNDO,    "Undo",   "Undo"},
    {TZ_REDO,    "Redo",   "Redo"},
    {TZ_CUT,     "Cut",    "Cut"},
    {TZ_COPY,    "Copy",   "Copy"},
    {TZ_PASTE,   "Paste",  "Paste"},
    {TZ_ALL,     "All",    "Select all"},
    {TZ_SAVE,    "Save",   "Save"},
    {TZ_FIND,    "Find",   "Find"},
    {TZ_ZOOMIN,  "Zoom+",  "Zoom in"},
    {TZ_ZOOMOUT, "Zoom-",  "Zoom out"},
    {TZ_SHOT,    "Shot",   "Screenshot"},
    {TZ_DESKTOP, "Desk",   "Show desktop"},
    {TZ_LOCK,    "Lock",   "Lock computer"},

    // Media and system
    {KC_VOLU, "Vol+",   "Volume up"},
    {KC_VOLD, "Vol-",   "Volume down"},
    {KC_MUTE, "Mute",   "Mute"},
    {KC_MPLY, "Play",   "Play / pause"},
    {KC_MNXT, "Next",   "Next track"},
    {KC_MPRV, "Prev",   "Previous track"},
    {KC_MSTP, "Stop",   "Stop"},
    {KC_MFFD, "FFwd",   "Fast forward"},
    {KC_MRWD, "Rewind", "Rewind"},
    {KC_MSEL, "Player", "Media player"},
    {KC_EJCT, "Eject",  "Eject"},
    {KC_CALC, "Calc",   "Calculator"},
    {KC_MYCM, "Files",  "Files"},
    {KC_MAIL, "Mail",   "Mail"},
    {KC_WHOM, "Web",    "Browser"},
    {KC_WSCH, "Search", "Web search"},
    {KC_WBAK, "Back",   "Browser back"},
    {KC_WFWD, "Fwd",    "Browser forward"},
    {KC_WREF, "Reload", "Browser reload"},
    {KC_BRIU, "Brt+",   "Screen brighter"},
    {KC_BRID, "Brt-",   "Screen darker"},
    {KC_PWR,  "Power",  "Power off"},
    {KC_SLEP, "Sleep",  "Sleep"},
    {KC_WAKE, "Wake",   "Wake"},

    // Editing and navigation
    {KC_ENT,  "Enter",  "Enter"},
    {KC_ESC,  "Esc",    "Escape"},
    {KC_BSPC, "Bksp",   "Backspace"},
    {KC_TAB,  "Tab",    "Tab"},
    {KC_SPC,  "Space",  "Space"},
    {KC_DEL,  "Del",    "Delete"},
    {KC_INS,  "Ins",    "Insert"},
    {KC_HOME, "Home",   "Home"},
    {KC_END,  "End",    "End"},
    {KC_PGUP, "PgUp",   "Page up"},
    {KC_PGDN, "PgDn",   "Page down"},
    {KC_LEFT, "Left",   "Left"},
    {KC_RGHT, "Right",  "Right"},
    {KC_UP,   "Up",     "Up"},
    {KC_DOWN, "Down",   "Down"},
    {KC_CAPS, "Caps",   "Caps lock"},
    {KC_NUM,  "NumLk",  "Num lock"},
    {KC_SCRL, "ScrLk",  "Scroll lock"},
    {KC_PSCR, "PrtSc",  "Print screen"},
    {KC_PAUS, "Pause",  "Pause"},
    {KC_APP,  "App",    "Context menu"},

    // Symbols, as printed on a US keyboard
    {KC_MINS, "-", "-"}, {KC_EQL,  "=", "="}, {KC_LBRC, "[", "["}, {KC_RBRC, "]", "]"},
    {KC_BSLS, "\\", "\\"}, {KC_SCLN, ";", ";"}, {KC_QUOT, "'", "'"}, {KC_GRV,  "`", "`"},
    {KC_COMM, ",", ","}, {KC_DOT,  ".", "."}, {KC_SLSH, "/", "/"}, {KC_NUBS, "<>", "<>"},

    // Number pad
    {KC_PSLS, "Num/", "Num /"}, {KC_PAST, "Num*", "Num *"}, {KC_PMNS, "Num-", "Num -"},
    {KC_PPLS, "Num+", "Num +"}, {KC_PENT, "NumEnt", "Num enter"}, {KC_PDOT, "Num.", "Num ."},

    // Modifiers
    {KC_LCTL, "Ctrl",  "Ctrl"},  {KC_RCTL, "RCtrl", "Right ctrl"},
    {KC_LSFT, "Shift", "Shift"}, {KC_RSFT, "RShift", "Right shift"},
    {KC_LALT, "Alt",   "Alt"},   {KC_RALT, "AltGr", "Alt Gr"},
    {KC_LGUI, "Win",   "Win / Cmd"}, {KC_RGUI, "RWin", "Right Win / Cmd"},

    // Mouse
    {MS_BTN1, "Click",  "Left click"},
    {MS_BTN2, "RClick", "Right click"},
    {MS_BTN3, "MClick", "Middle click"},
    {MS_UP,   "MsUp",   "Mouse up"},
    {MS_DOWN, "MsDown", "Mouse down"},
    {MS_LEFT, "MsLeft", "Mouse left"},
    {MS_RGHT, "MsRght", "Mouse right"},
    {MS_WHLU, "Scrl^",  "Scroll up"},
    {MS_WHLD, "Scrlv",  "Scroll down"},
    {MS_WHLL, "Scrl<",  "Scroll left"},
    {MS_WHLR, "Scrl>",  "Scroll right"},

    // Lights. Vial offers the UG_ codes, which also control these lights.
    {RM_TOGG, "Lights", "Lights on / off"},  {UG_TOGG, "Lights", "Lights on / off"},
    {RM_NEXT, "Fx+",    "Next light effect"}, {UG_NEXT, "Fx+",   "Next light effect"},
    {RM_PREV, "Fx-",    "Last light effect"}, {UG_PREV, "Fx-",   "Last light effect"},
    {RM_HUEU, "Hue+",   "Light colour +"},   {UG_HUEU, "Hue+",   "Light colour +"},
    {RM_HUED, "Hue-",   "Light colour -"},   {UG_HUED, "Hue-",   "Light colour -"},
    {RM_SATU, "Sat+",   "Colour strength +"}, {UG_SATU, "Sat+",  "Colour strength +"},
    {RM_SATD, "Sat-",   "Colour strength -"}, {UG_SATD, "Sat-",  "Colour strength -"},
    {RM_VALU, "Light+", "Lights brighter"},  {UG_VALU, "Light+", "Lights brighter"},
    {RM_VALD, "Light-", "Lights darker"},    {UG_VALD, "Light-", "Lights darker"},
    {RM_SPDU, "Spd+",   "Lights faster"},    {UG_SPDU, "Spd+",   "Lights faster"},
    {RM_SPDD, "Spd-",   "Lights slower"},    {UG_SPDD, "Spd-",   "Lights slower"},

    {QK_BOOT, "Flash",  "Firmware update"},
};
// clang-format on

static void layer_label(uint8_t layer, char *out, uint8_t size) {
    if (layer < DYNAMIC_KEYMAP_LAYER_COUNT) {
        snprintf(out, size, "%s", tofuzero_layers[layer].name);
    } else {
        snprintf(out, size, "L%u", layer + 1);
    }
}

void label_for_keycode(uint16_t keycode, char *out, uint8_t max_chars) {
    const uint8_t size  = max_chars + 1; // room for the terminating zero
    const bool    large = max_chars > LABEL_SHORT;
    out[0]              = '\0';

    if (keycode == KC_NO || keycode == KC_TRNS) return;

    for (uint8_t i = 0; i < ARRAY_SIZE(labels); i++) {
        if (labels[i].keycode == keycode) {
            snprintf(out, size, "%s", large ? labels[i].large : labels[i].small);
            return;
        }
    }

    switch (keycode) {
        case KC_A ... KC_Z:
            snprintf(out, size, "%c", 'A' + keycode - KC_A);
            return;
        case KC_1 ... KC_0:
            snprintf(out, size, "%u", (keycode - KC_1 + 1) % 10);
            return;
        case KC_KP_1 ... KC_KP_0:
            snprintf(out, size, "Num%u", (keycode - KC_KP_1 + 1) % 10);
            return;
        case KC_F1 ... KC_F12:
            snprintf(out, size, "F%u", keycode - KC_F1 + 1);
            return;
        case KC_F13 ... KC_F24:
            snprintf(out, size, "F%u", keycode - KC_F13 + 13);
            return;

        // Shortcut such as Ctrl+Shift+T: "CS-T" on a key, spelled out on a line
        case QK_MODS ... QK_MODS_MAX: {
            const uint8_t mods = QK_MODS_GET_MODS(keycode);
            char          key[LABEL_LONG + 1];
            label_for_keycode(QK_MODS_GET_BASIC_KEYCODE(keycode), key, max_chars);
            if (large) {
                snprintf(out, size, "%s%s%s%s%s", (mods & MOD_LCTL) ? "Ctrl+" : "", (mods & MOD_LSFT) ? "Shift+" : "", (mods & MOD_LALT) ? "Alt+" : "", (mods & MOD_LGUI) ? "Win+" : "", key);
            } else {
                char prefix[5];
                snprintf(prefix, sizeof(prefix), "%s%s%s%s", (mods & MOD_LCTL) ? "C" : "", (mods & MOD_LSFT) ? "S" : "", (mods & MOD_LALT) ? "A" : "", (mods & MOD_LGUI) ? "W" : "");
                // Leave out the dash if that makes it fit
                const bool dash = strlen(prefix) + 1 + strlen(key) <= max_chars;
                snprintf(out, size, "%s%s%s", prefix, dash ? "-" : "", key);
            }
            return;
        }

        // Dual-role keys show what a tap does
        case QK_MOD_TAP ... QK_MOD_TAP_MAX:
            label_for_keycode(QK_MOD_TAP_GET_TAP_KEYCODE(keycode), out, max_chars);
            return;
        case QK_LAYER_TAP ... QK_LAYER_TAP_MAX:
            label_for_keycode(QK_LAYER_TAP_GET_TAP_KEYCODE(keycode), out, max_chars);
            return;

        // Layer keys show the layer they lead to
        case QK_TO ... QK_TO_MAX:
            layer_label(QK_TO_GET_LAYER(keycode), out, size);
            return;
        case QK_MOMENTARY ... QK_MOMENTARY_MAX:
            layer_label(QK_MOMENTARY_GET_LAYER(keycode), out, size);
            return;
        case QK_TOGGLE_LAYER ... QK_TOGGLE_LAYER_MAX:
            layer_label(QK_TOGGLE_LAYER_GET_LAYER(keycode), out, size);
            return;
        case QK_ONE_SHOT_LAYER ... QK_ONE_SHOT_LAYER_MAX:
            layer_label(QK_ONE_SHOT_LAYER_GET_LAYER(keycode), out, size);
            return;
        case QK_LAYER_TAP_TOGGLE ... QK_LAYER_TAP_TOGGLE_MAX:
            layer_label(QK_LAYER_TAP_TOGGLE_GET_LAYER(keycode), out, size);
            return;
        case QK_DEF_LAYER ... QK_DEF_LAYER_MAX:
            layer_label(QK_DEF_LAYER_GET_LAYER(keycode), out, size);
            return;

        case QK_MACRO ... QK_MACRO_MAX:
            snprintf(out, size, large ? "Macro %u" : "M%u", keycode - QK_MACRO);
            return;

        case QK_TAP_DANCE ... QK_TAP_DANCE_MAX: {
#ifdef VIAL_TAP_DANCE_ENABLE
            vial_tap_dance_entry_t entry;
            // Only follow plain tap actions, so two tap dances can't loop
            if (dynamic_keymap_get_tap_dance(keycode - QK_TAP_DANCE, &entry) == 0 && entry.on_tap != KC_NO && !IS_QK_TAP_DANCE(entry.on_tap)) {
                label_for_keycode(entry.on_tap, out, max_chars);
                return;
            }
#endif
            snprintf(out, size, "TD%u", keycode - QK_TAP_DANCE);
            return;
        }
    }

    snprintf(out, size, "%04X", keycode);
}
