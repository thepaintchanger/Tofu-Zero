// SPDX-License-Identifier: GPL-2.0-or-later
// Snake. Turn the knob to steer, or use the keys around the middle one.
#include <stdio.h>

#include "app.h"
#include "pet.h"
#include "sprites.h"

#define CELL 4
#define COLS 31
#define ROWS 12
#define LEFT 2 // first pixel inside the wall
#define TOP 13
#define MAX_LENGTH (COLS * ROWS)
#define START_LENGTH 4
#define FLASH_MS 300

typedef enum { READY, PLAYING, PAUSED, OVER } snake_state_t;
typedef enum { UP, RIGHT, DOWN, LEFTWARD } direction_t;

static snake_state_t state;
static uint16_t      body[MAX_LENGTH]; // ring buffer of cells, row * COLS + col
static uint16_t      head_at, length;
static uint16_t      food;
static direction_t   direction;
static direction_t   queue[2]; // turns that still have to happen
static uint8_t       queued;
static uint16_t      score;
static bool          new_record;
static uint32_t      step_at, flash_at;
static uint8_t       flash_hue;
static bool          flashing;

static uint16_t cell_at(uint16_t from_head) {
    return body[(head_at + MAX_LENGTH - from_head) % MAX_LENGTH];
}

static bool is_snake(uint16_t cell, uint16_t parts) {
    for (uint16_t i = 0; i < parts; i++) {
        if (cell_at(i) == cell) return true;
    }
    return false;
}

static void flash(uint8_t hue) {
    flashing  = true;
    flash_hue = hue;
    flash_at  = timer_read32();
}

static void place_food(void) {
    // Start at a random cell and take the first free one
    food = (random_below(ROWS) * COLS + random_below(COLS)) % MAX_LENGTH;
    while (is_snake(food, length)) food = (food + 1) % MAX_LENGTH;
}

static void snake_reset(void) {
    length    = START_LENGTH;
    head_at   = START_LENGTH - 1;
    direction = RIGHT;
    queued    = 0;
    score     = 0;
    flashing  = false;
    for (uint8_t i = 0; i < START_LENGTH; i++) body[i] = ROWS / 2 * COLS + 4 + i;
    place_food();
    state = READY;
}

static void snake_start(void) {
    state   = PLAYING;
    step_at = timer_read32();
}

static void game_over(void) {
    state      = OVER;
    new_record = score > pet_best_score(GAME_SNAKE);
    pet_game_over(GAME_SNAKE, score);
    flash(0); // red
}

static void steer(direction_t next) {
    const direction_t last = queued ? queue[queued - 1] : direction;
    if (next == last || (next + 2) % 4 == last || queued == 2) return; // no U-turns
    queue[queued++] = next;
}

static void step(void) {
    if (queued) {
        direction = queue[0];
        queue[0]  = queue[1];
        queued--;
    }

    static const int8_t dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
    const int8_t        col = cell_at(0) % COLS + dx[direction];
    const int8_t        row = cell_at(0) / COLS + dy[direction];
    if (col < 0 || col >= COLS || row < 0 || row >= ROWS) {
        game_over();
        return;
    }

    const uint16_t next = row * COLS + col;
    const bool     eats = next == food;
    // The tail moves away, so its cell is free unless the snake grows
    if (is_snake(next, eats ? length : length - 1)) {
        game_over();
        return;
    }

    head_at       = (head_at + 1) % MAX_LENGTH;
    body[head_at] = next;
    if (!eats) return;

    length++;
    score++;
    flash(85); // green
    if (length == MAX_LENGTH) {
        game_over(); // the whole board is snake: you win
    } else {
        place_food();
    }
}

static void snake_tick(void) {
    if (flashing && timer_elapsed32(flash_at) >= FLASH_MS) flashing = false;
    if (state != PLAYING) return;
    app_keep_open();

    // Starts slow, and gets faster with every bite
    const uint16_t interval = score < 30 ? 220 - score * 4 : 100;
    if (timer_elapsed32(step_at) >= interval) {
        step_at = timer_read32();
        step();
    }
}

static void snake_turn(int8_t turn) {
    if (state == READY || state == PAUSED) snake_start();
    if (state == PLAYING) steer(((queued ? queue[queued - 1] : direction) + 4 + turn) % 4);
}

static void snake_press(void) {
    if (state == OVER) snake_reset();
    if (state == PLAYING) {
        state = PAUSED;
    } else {
        snake_start();
    }
}

static void snake_key(uint8_t row, uint8_t col) {
    if (state == OVER) return;
    if (state != PLAYING) snake_start();
    if (row == 0 && col == 1) steer(UP);
    if (row == 1 && col == 2) steer(RIGHT);
    if (row == 2 && col == 1) steer(DOWN);
    if (row == 1 && col == 0) steer(LEFTWARD);
}

static void draw_cell(uint16_t cell, uint8_t size) {
    draw_fill(LEFT + cell % COLS * CELL, TOP + cell / COLS * CELL, size, size);
}

static void draw_message(const char *title, const char *line) {
    // Black box with a border, so the text stays readable
    for (uint8_t y = 20; y < 56; y++) {
        for (uint8_t x = 9; x < 119; x++) draw_pixel(x, y, false);
    }
    draw_box(10, 21, 108, 34, false);
    draw_text_centered(10, 108, 27, title, 1, true);
    draw_text_centered(10, 108, 41, line, 1, true);
}

static void snake_draw(void) {
    char text[22];
    snprintf(text, sizeof(text), "SNAKE %u", score);
    draw_text(1, 1, text, 1, true);
    snprintf(text, sizeof(text), "Best %u", pet_best_score(GAME_SNAKE));
    draw_text(SCREEN_W - 1 - text_width(text, 1), 1, text, 1, true);

    draw_box(0, TOP - 2, COLS * CELL + 4, ROWS * CELL + 3, false);
    draw_sprite(LEFT + food % COLS * CELL, TOP + food / COLS * CELL, &apple, true);
    for (uint16_t i = 0; i < length; i++) draw_cell(cell_at(i), i == 0 ? 4 : 3);

    if (state == READY) draw_message("Turn to steer", "Press to start");
    if (state == PAUSED) draw_message("Paused", "Press to go on");
    if (state == OVER) {
        snprintf(text, sizeof(text), new_record ? "New best: %u!" : "Score: %u", score);
        draw_message(text, "Press to retry");
    }
}

static void snake_lights(void) {
    for (uint8_t row = 0; row < KNOB_ROW; row++) {
        for (uint8_t col = 0; col < MATRIX_COLS; col++) {
            const bool arrow = (row + col) % 2 == 1; // the four steering keys
            light_key(row, col, flashing ? flash_hue : 85, 255, flashing || arrow);
        }
    }
}

const app_t snake_app = {
    .name       = "Snake",
    .takes_keys = true,
    .open       = snake_reset,
    .turn       = snake_turn,
    .press      = snake_press,
    .key        = snake_key,
    .tick       = snake_tick,
    .draw       = snake_draw,
    .lights     = snake_lights,
};
