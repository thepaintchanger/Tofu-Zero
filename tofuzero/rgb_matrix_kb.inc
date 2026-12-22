// Layer Glow: every key that does something glows in the colour of the current
// layer, and flashes white when pressed.
RGB_MATRIX_EFFECT(LAYER_GLOW)

#ifdef RGB_MATRIX_CUSTOM_EFFECT_IMPLS

#    include "tofuzero.h"

#    define FLASH_MS 400

static bool LAYER_GLOW(effect_params_t *params) {
    RGB_MATRIX_USE_LIMITS(led_min, led_max);

    const hsv_t color = tofuzero_layers[tofuzero_current_layer()].color;

    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        for (uint8_t col = 0; col < MATRIX_COLS; col++) {
            const uint8_t led = g_led_config.matrix_co[row][col];
            if (led == NO_LED || led < led_min || led >= led_max) continue;

            const keypos_t key     = {.row = row, .col = col};
            const uint16_t keycode = keymap_key_to_keycode(layer_switch_get_layer(key), key);

            hsv_t hsv = color;
            hsv.v     = (keycode == KC_NO || keycode == KC_TRNS) ? 0 : rgb_matrix_config.hsv.v;

            // Fade from white back to the layer colour after a key press
            for (int8_t i = g_last_hit_tracker.count - 1; i >= 0; i--) {
                if (g_last_hit_tracker.index[i] != led) continue;
                const uint16_t age = g_last_hit_tracker.tick[i];
                if (age < FLASH_MS) {
                    hsv.s = scale8(hsv.s, (uint32_t)age * 255 / FLASH_MS);
                    hsv.v = rgb_matrix_config.hsv.v;
                }
                break;
            }

            const rgb_t rgb = rgb_matrix_hsv_to_rgb(hsv);
            rgb_matrix_set_color(led, rgb.r, rgb.g, rgb.b);
        }
    }
    return rgb_matrix_check_finished_leds(led_max);
}

#endif
