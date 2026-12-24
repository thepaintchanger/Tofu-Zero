// SPDX-License-Identifier: GPL-2.0-or-later
// Choosing a name with the knob: from a list, or letter by letter.
#include "pet_name.h"

#include "display.h"
#include "pet.h"

static const char *const ideas[] = {"Tofu", "Mochi", "Miso", "Luna", "Simba", "Nina", "Kiko", "Pipoca", "Bolinha", "Felix"};
#define IDEAS ARRAY_SIZE(ideas)

// The last two choices are "delete" and "done"
static const char letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-";
#define LETTERS (sizeof(letters) - 1)
#define DELETE LETTERS
#define DONE (LETTERS + 1)

static bool    active, writing;
static uint8_t choice;
static char    text[NAME_LENGTH + 1];
static uint8_t length;

void name_start(void) {
    active  = true;
    writing = false;
    choice  = 0;
    length  = 0;
    memset(text, 0, sizeof(text));
}

bool name_active(void) {
    return active;
}

void name_cancel(void) {
    active = false;
}

void name_turn(int8_t direction) {
    const uint8_t count = writing ? LETTERS + 2 : IDEAS + 1;
    choice              = (choice + count + direction) % count;
}

static void finish(const char *name) {
    pet_set_name(name);
    active = false;
}

void name_press(void) {
    if (!writing) {
        if (choice < IDEAS) {
            finish(ideas[choice]);
        } else {
            writing = true;
            choice  = 0;
        }
        return;
    }
    if (choice == DONE) {
        if (length) finish(text);
    } else if (choice == DELETE) {
        if (length) text[--length] = '\0';
    } else {
        // Capital first, then small letters
        const char letter = letters[choice];
        text[length]      = length > 0 && letter >= 'A' ? letter + 32 : letter;
        length++;
        if (length == NAME_LENGTH) choice = DONE;
    }
}

void name_draw(void) {
    draw_text_centered(0, SCREEN_W, 1, writing ? "Write its name" : "What's its name?", 1, true);
    draw_fill(0, 10, SCREEN_W, 1);

    if (!writing) {
        const char *idea = choice < IDEAS ? ideas[choice] : "Other...";
        draw_text(4, 29, "<", 1, true);
        draw_text(SCREEN_W - 9, 29, ">", 1, true);
        draw_title(14, SCREEN_W - 28, 25, idea);
        draw_text_centered(0, SCREEN_W, 54, "Press to choose", 1, true);
        return;
    }

    for (uint8_t i = 0; i < NAME_LENGTH; i++) {
        const char    letter[2] = {text[i], '\0'};
        const int16_t x         = 16 + i * 12;
        if (letter[0]) draw_text(x, 16, letter, 2, true);
        draw_fill(x, 33, 10, 1);
    }
    // The chosen letter in the middle, with its neighbours
    for (int8_t offset = -3; offset <= 3; offset++) {
        const uint8_t index    = (choice + LETTERS + 2 + offset) % (LETTERS + 2);
        const char    single[] = {index < LETTERS ? letters[index] : '\0', '\0'};
        const char   *label    = index == DELETE ? "Del" : index == DONE ? "OK" : single;
        const int16_t x        = 64 + offset * 19;
        if (offset == 0) draw_box(x - 10, 44, 21, 13, true);
        draw_text_centered(x - 10, 21, 47, label, 1, offset != 0);
    }
}
