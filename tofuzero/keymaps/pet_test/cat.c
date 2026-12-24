// SPDX-License-Identifier: GPL-2.0-or-later
// The cat decides for itself what to do next: eat, nap, wash, look out of the
// window, or come and look at you. Its age, mood and character play a part.
#include "cat.h"

#include "app.h"
#include "pet.h"
#include "sprites.h"

#define SPRITE_W 56
#define SPRITE_H 40
#define MIDDLE (SPRITE_W / 2)

// Places in the room, as the middle of the cat
#define WINDOW_X 64
#define FRONT_X 102 // next to the window, so that its crown is easy to see
#define LANDING_X 62 // after the jump out of the box
#define BOWL_X 11 // where the head has to be

typedef enum { SIT, LOAF, WASH, YAWN, STRETCH, WINDOW, FRONT, EAT, SLEEP, ILL, WALK } doing_t;

static doing_t  doing = SIT;
static doing_t  next  = SIT; // what to do after the walk
static uint32_t since;       // when it started
static uint32_t duration = 4000;
static int16_t  x        = WINDOW_X;
static int16_t  target   = WINDOW_X;
static uint16_t walked; // pixels, for the steps
static uint32_t step_at;
static bool     left;
static uint32_t shaken_at;
static bool     shaken;

// Things that depend on the size of the cat
static const struct {
    uint8_t step_ms;    // time for one pixel
    uint8_t stride;     // pixels in one round of the four legs
    int8_t  eating_at;  // from the middle to the head while it eats
    int8_t  sleeping_x; // so that it lies in the middle of its bed
    int8_t  height;     // of the head above the floor when it sits
    uint8_t margin;     // keeps it away from the walls
} sizes[] = {
    {50, 9, 8, 116, 19, 18}, // kitten
    {42, 13, 12, 112, 26, 22}, // young
    {42, 17, 16, 107, 31, 27}, // grown up
};

static uint8_t size(void) {
    switch (pet_stage()) {
        case STAGE_BOX:
        case STAGE_KITTEN:
            return 0;
        case STAGE_YOUNG:
            return 1;
        default:
            return 2;
    }
}

// ---- Deciding ----

static void start(doing_t what, uint32_t ms) {
    doing    = what;
    since    = timer_read32();
    duration = ms;
    if (what == SLEEP) left = false;
    pet_set_asleep(what == SLEEP);
}

static uint32_t usual_time(doing_t what) {
    switch (what) {
        case EAT:
            return 6000;
        case YAWN:
            return 1600;
        case STRETCH:
            return 2200;
        case WASH:
            return 5000 + random_below(5) * 1000;
        case FRONT:
            return 7000;
        case SLEEP:
            return 60000; // looks again every minute whether it had enough
        default:
            return 6000 + random_below(10) * 1000;
    }
}

static void go(int16_t place, doing_t then) {
    const uint8_t margin = sizes[size()].margin;
    // The bowl and the bed are right at the walls
    if (then != EAT && then != SLEEP) place = MAX(margin, MIN(place, SCREEN_W - margin));
    if (place == x) {
        if (then == EAT) left = true;
        start(then, usual_time(then));
        return;
    }
    target = place;
    next   = then;
    left   = place < x;
    start(WALK, UINT32_MAX);
}

static void decide(void) {
    if (pet_mood() == MOOD_ILL) {
        go(sizes[size()].sleeping_x, ILL);
        return;
    }
    if (pet_wants_food()) {
        go(BOWL_X + sizes[size()].eating_at, EAT);
        return;
    }
    if (pet_is_tired()) {
        go(sizes[size()].sleeping_x, SLEEP);
        return;
    }

    static const doing_t ideas[] = {SIT, SIT, LOAF, LOAF, WASH, WASH, YAWN, WINDOW, WINDOW, FRONT, FRONT, STRETCH};
    const int16_t        somewhere = 30 + random_below(60);

    doing_t idea;
    do {
        idea = ideas[random_below(ARRAY_SIZE(ideas))];
    } while (idea == doing);

    switch (idea) {
        case SIT:
        case STRETCH:
            go(somewhere, idea);
            break;
        case WINDOW:
            go(WINDOW_X, WINDOW);
            break;
        case FRONT:
            // Only a cat that trusts you comes to look at you
            if (pet_hearts() >= 1 && pet_mood() != MOOD_GRUMPY) {
                go(FRONT_X, FRONT);
            } else {
                go(100, LOAF);
            }
            break;
        default:
            start(idea, usual_time(idea));
            break;
    }
}

void cat_tick(void) {
    if (pet_stage() == STAGE_BOX) return;
    const uint32_t elapsed = timer_elapsed32(since);

    if (doing == WALK) {
        // Kittens and hungry cats hurry
        const uint8_t step_ms = next == EAT ? sizes[size()].step_ms * 2 / 3 : sizes[size()].step_ms;
        if (timer_elapsed32(step_at) < step_ms) return;
        step_at = timer_read32();
        x += target > x ? 1 : -1;
        walked++;
        if (x == target) go(target, next);
        return;
    }
    if (doing == SLEEP) {
        if (!pet_asleep()) start(STRETCH, usual_time(STRETCH)); // slept enough
        return;
    }
    if (doing == ILL && pet_mood() != MOOD_ILL) {
        start(STRETCH, usual_time(STRETCH));
        return;
    }
    if (elapsed < duration) {
        // Becoming ill interrupts everything
        if (pet_mood() == MOOD_ILL && doing != ILL) decide();
        return;
    }

    if (doing == EAT) {
        pet_eat();
        if (!pet_wants_food()) {
            start(WASH, usual_time(WASH)); // like a real cat after dinner
            return;
        }
    }
    if (doing == YAWN && random_below(2)) {
        start(LOAF, usual_time(LOAF));
        return;
    }
    decide();
}

void cat_celebrate(void) {
    if (pet_stage() == STAGE_KITTEN) {
        x = LANDING_X;
        start(FRONT, 6000);
    } else {
        go(FRONT_X, FRONT);
    }
}

void cat_greet(void) {
    if (pet_mood() == MOOD_ILL) return;
    cat_wake();
    go(FRONT_X, FRONT);
}

void cat_wake(void) {
    if (doing == SLEEP) start(YAWN, usual_time(YAWN));
}

void cat_run_to_bowl(void) {
    if (doing != ILL && doing != SLEEP && pet_wants_food()) decide();
}

void cat_shake_box(void) {
    shaken    = true;
    shaken_at = timer_read32();
}

bool cat_is_resting(void) {
    return doing == SIT || doing == LOAF || doing == FRONT || doing == WINDOW;
}

bool cat_watches_window(void) {
    return doing == WINDOW;
}

// ---- Drawing ----

static void draw_flipped(int16_t at, int16_t y, const sprite_t *sprite, bool flip, bool on) {
    for (uint8_t row = 0; row < sprite->height; row++) {
        for (uint8_t col = 0; col < sprite->width; col++) {
            const uint8_t bits = pgm_read_byte(&sprite->data[row / 8 * sprite->width + col]);
            if (bits & (1 << (row % 8))) draw_pixel(at + (flip ? sprite->width - 1 - col : col), y + row, on);
        }
    }
}

// A dark edge around the cat keeps it apart from the furniture
static void draw_pose(const pose_sprite_t *pose, int16_t middle, int16_t height, bool flip) {
    const int16_t at = middle - MIDDLE, y = FLOOR - SPRITE_H - height;
    draw_flipped(at, y, pose->mask, flip, false);
    draw_flipped(at, y, pose->body, flip, true);
}

static void draw_box_stage(void) {
    const sprite_t *const shaking[] = {&box_1, &box_0, &box_2, &box_0};
    const uint32_t        now       = timer_read32();
    const sprite_t       *sprite    = now / 1000 % 4 == 3 ? &box_3 : &box_0;
    if (shaken && timer_elapsed32(shaken_at) < 500) sprite = shaking[now / 60 % 4];
    draw_sprite(47, FLOOR - sprite->height, sprite, true);
}

static pose_t current_pose(uint32_t t) {
    switch (doing) {
        case WALK:
            return POSE_WALK_0 + walked * 8 / sizes[size()].stride % 8;
        case LOAF:
            return t / 200 % 20 == 19 ? POSE_LOAF_2 : t / 900 % 2 ? POSE_LOAF_1 : POSE_LOAF_0;
        case WASH: {
            static const uint8_t licks[] = {0, 1, 2, 1};
            return POSE_GROOM_0 + licks[t / 180 % 4];
        }
        case YAWN:
            return t < 300 || t > 1300 ? POSE_SIT_4 : t < 550 ? POSE_YAWN_0 : POSE_YAWN_1;
        case STRETCH:
            return t < 500 || t > 1800 ? POSE_STRETCH_0 : POSE_STRETCH_1;
        case WINDOW:
            return POSE_BACK_0 + t / 450 % 4;
        case EAT:
            return POSE_EAT_0 + t / 220 % 2;
        case SLEEP:
            return POSE_SLEEP_0 + t / 1100 % 2;
        case ILL:
            return POSE_ILL_0 + t / 900 % 2;
        default:
            return t / 200 % 17 == 16 ? POSE_SIT_4 : POSE_SIT_0 + t / 350 % 4;
    }
}

void cat_draw(void) {
    if (pet_stage() == STAGE_BOX) {
        draw_box_stage();
        return;
    }
    const uint32_t t = timer_elapsed32(since);

    // The kitten jumps out of its box
    if (pet_stage() == STAGE_KITTEN && pet_since_growing() < 1400) {
        const int16_t age = pet_since_growing();
        draw_sprite(20, FLOOR - box_0.height, &box_0, true);
        if (age < 500) {
            draw_sprite(20, FLOOR - box_3.height, &box_3, true);
        } else {
            const int32_t jump = age - 500; // 0 to 900
            draw_pose(&cat_poses[0][jump < 500 ? POSE_LEAP_0 : POSE_LEAP_1], 37 + (LANDING_X - 37) * jump / 900, 10 - jump / 90 + 60 * jump * (900 - jump) / 810000, false);
        }
        return;
    }

    if (doing == FRONT && size() == 2) {
        draw_pose(&front_poses[t / 333 % ARRAY_SIZE(front_poses)], x, 0, false);
        if (pet_stage() == STAGE_KING) draw_sprite(x - MIDDLE + 14, FLOOR - SPRITE_H - 1, &crown, true);
        return;
    }
    draw_pose(&cat_poses[size()][current_pose(t)], x, 0, left);
}

int16_t cat_head_x(void) {
    const int8_t to_head = doing == SLEEP ? -8 : doing == WINDOW || (doing == FRONT && size() == 2) ? 0 : 4 + size() * 3;
    return x + (left ? -to_head : to_head);
}

int16_t cat_head_y(void) {
    return FLOOR - (doing == SLEEP || doing == LOAF || doing == ILL ? sizes[size()].height * 2 / 3 : sizes[size()].height);
}

int16_t cat_reach(void) {
    return 8 + size() * 5;
}

static pose_t playing_pose(play_pose_t play, uint32_t time) {
    pose_t pose = POSE_SIT_0;
    switch (play) {
        case PLAY_STAND:
            pose = POSE_SIT_0 + time / 350 % 4;
            break;
        case PLAY_WALK:
            pose = POSE_WALK_0 + time / 70 % 8;
            break;
        case PLAY_CROUCH:
            pose = POSE_CROUCH_0 + time / 130 % 2;
            break;
        case PLAY_LEAP:
            pose = time < 230 ? POSE_LEAP_0 : POSE_LEAP_1;
            break;
        case PLAY_LAND:
            pose = POSE_CROUCH_0;
            break;
        case PLAY_BORED:
            pose = POSE_GROOM_0 + time / 180 % 3;
            break;
    }
    return pose;
}

void cat_draw_playing(play_pose_t play, int16_t middle, int16_t height, bool flip, uint32_t time) {
    draw_pose(&cat_poses[size()][playing_pose(play, time)], middle, height, flip);
}

void cat_draw_small(play_pose_t play, int16_t middle, int16_t height, uint32_t time) {
    draw_pose(&cat_poses[0][playing_pose(play, time)], middle, height, false);
}
