// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

// Unique to the Tofu Zero. Do not change it, and do not reuse it elsewhere.
#define VIAL_KEYBOARD_UID {0xF5, 0x9A, 0x4C, 0xE3, 0xB9, 0x8E, 0x4D, 0xFA}

// Hold the left and right keys of the middle row to unlock Vial
#define VIAL_UNLOCK_COMBO_ROWS {1, 1}
#define VIAL_UNLOCK_COMBO_COLS {0, 2}

// Saved pet and high scores, see pet.h
#define EECONFIG_USER_DATA_SIZE 64
// Unchanged since the first test version, so that its pets are kept
#define EECONFIG_USER_DATA_VERSION 32
