// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

// Encoder push button. It shows up as matrix position 3,0 so it can be remapped.
#define KNOB_BUTTON_PIN GP15
#define KNOB_ROW 3
#define KNOB_COL 0

// OLED on I2C1
#define OLED_DISPLAY_128X64
#define OLED_TIMEOUT 0 // display.c turns the screen off itself, see the Sleep setting
#define OLED_UPDATE_INTERVAL 40 // milliseconds between redraws
#define I2C1_SCL_PIN GP27
#define I2C1_SDA_PIN GP26

// Lights
#define WS2812_BYTE_ORDER WS2812_BYTE_ORDER_RGB
#define RGB_MATRIX_DEFAULT_MODE RGB_MATRIX_CUSTOM_LAYER_GLOW

// Number of layers, also used by Vial
#define DYNAMIC_KEYMAP_LAYER_COUNT 4
