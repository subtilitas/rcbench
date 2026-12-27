/**
 * @file
 * @brief The press of a screen and its record of what is drawn (ui_press.h,
 *         ui_cache.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "ui_cache.h"
#include "ui_press.h"
#include "ui_text.h"

/** @brief Two controls of a screen: a hold and a button. */
enum { HIT_HOLD = 0, HIT_BUTTON };

static const gfx_rect_t k_hold = { 100, 100, 200, 60 };

static touch_event_t ev(touch_event_type_t type, uint8_t id, int x, int y)
{
    touch_event_t e;

    memset(&e, 0, sizeof(e));
    e.type = type;
    e.point.id = id;
    e.point.x = (int16_t)x;
    e.point.y = (int16_t)y;
    return e;
}

TEST_CASE(a_second_finger_neither_takes_a_press_nor_ends_it)
{
    ui_press_t p;

    ui_press_drop(&p);
    touch_event_t e = ev(TOUCH_EVENT_DOWN, 1u, 110, 110);
    CHECK(!ui_press_mine(&p, &e));
    CHECK(ui_press_down(&p, &e, HIT_HOLD));
    CHECK(ui_press_on(&p, HIT_HOLD));
    CHECK(!ui_press_on(&p, HIT_BUTTON));
    e = ev(TOUCH_EVENT_DOWN, 2u, 400, 110);
    CHECK(!ui_press_down(&p, &e, HIT_BUTTON));
    CHECK(!ui_press_down(&p, &e, UI_PRESS_NONE));
    CHECK(!ui_press_mine(&p, &e));
    CHECK(ui_press_on(&p, HIT_HOLD));
    e = ev(TOUCH_EVENT_UP, 1u, 110, 110);
    CHECK(ui_press_mine(&p, &e));
    CHECK_EQ(ui_press_up(&p), HIT_HOLD);
    CHECK(!ui_press_mine(&p, &e));
    CHECK_EQ(p.hit, UI_PRESS_NONE);
}

TEST_CASE(a_contact_beside_every_control_leaves_the_press_free)
{
    ui_press_t p;

    ui_press_drop(&p);
    touch_event_t e = ev(TOUCH_EVENT_DOWN, 1u, 0, 0);
    CHECK(ui_press_down(&p, &e, UI_PRESS_NONE));
    CHECK(!p.down);
    CHECK(!ui_press_on(&p, UI_PRESS_NONE));
    e = ev(TOUCH_EVENT_DOWN, 2u, 400, 110);
    CHECK(ui_press_down(&p, &e, HIT_BUTTON));
    CHECK_EQ(p.id, 2u);
}

TEST_CASE(sliding_off_a_hold_drops_the_press_until_it_has_fired)
{
    ui_press_t p;
    ui_hold_t h;

    ui_press_drop(&p);
    ui_hold_reset(&h);
    const touch_event_t down = ev(TOUCH_EVENT_DOWN, 1u, 110, 110);
    const touch_event_t in = ev(TOUCH_EVENT_MOVE, 1u, 299, 159);
    const touch_event_t off = ev(TOUCH_EVENT_MOVE, 1u, 300, 160);
    CHECK(ui_press_down(&p, &down, HIT_HOLD));
    ui_hold_begin(&h, TX_HOLD_HINT_ARM);
    CHECK(!ui_press_slid(&p, &h, &in, k_hold));
    CHECK(ui_press_on(&p, HIT_HOLD) && h.down);
    CHECK(ui_press_slid(&p, &h, &off, k_hold));
    CHECK(!p.down && !h.down);
    CHECK(ui_press_down(&p, &down, HIT_HOLD));
    ui_hold_begin(&h, TX_HOLD_HINT_ARM);
    int frames = 0;
    while (!ui_hold_tick(&h, 0.05f) && frames < 100) {
        ++frames;
    }
    CHECK(h.fired);
    CHECK(!ui_press_slid(&p, &h, &off, k_hold));
    CHECK(ui_press_on(&p, HIT_HOLD));
}

TEST_CASE(a_lost_event_ends_the_press_and_only_its_own_hold)
{
    ui_press_t p;
    ui_hold_t h;

    ui_press_drop(&p);
    ui_hold_reset(&h);
    const touch_event_t down = ev(TOUCH_EVENT_DOWN, 1u, 110, 110);
    CHECK(ui_press_down(&p, &down, HIT_HOLD));
    ui_hold_begin(&h, TX_HOLD_HINT_ARM);
    ui_press_lost(&p, &h, HIT_HOLD);
    CHECK(!p.down && !h.down);
    ui_hold_begin(&h, TX_HOLD_HINT_ARM);
    CHECK(ui_press_down(&p, &down, HIT_BUTTON));
    ui_press_lost(&p, &h, HIT_HOLD);
    CHECK(!p.down && h.down);
    CHECK(ui_press_down(&p, &down, HIT_BUTTON));
    ui_press_lost(&p, NULL, HIT_BUTTON);
    CHECK(!p.down);
}

TEST_CASE(a_picture_is_drawn_once_into_each_framebuffer)
{
    ui_cache_t k = { 0 };

    CHECK(!ui_cache_holds(&k, 0));
    ui_cache_drew(&k, 0, false);
    CHECK(ui_cache_holds(&k, 0));
    CHECK(!ui_cache_holds(&k, 1));
    ui_cache_drew(&k, 1, false);
    CHECK(ui_cache_holds(&k, 0) && ui_cache_holds(&k, 1));
    ui_cache_forget(&k);
    CHECK(!ui_cache_holds(&k, 0) && !ui_cache_holds(&k, 1));
}

TEST_CASE(a_moving_picture_and_a_canvas_of_its_own_are_not_kept)
{
    ui_cache_t k = { 0 };

    ui_cache_drew(&k, 0, false);
    ui_cache_drew(&k, 1, true);
    CHECK(!ui_cache_holds(&k, 0) && !ui_cache_holds(&k, 1));
    ui_cache_drew(&k, -1, false);
    ui_cache_drew(&k, UI_CACHE_BUFFERS, false);
    CHECK_EQ(k.mask, 0u);
    CHECK(!ui_cache_holds(&k, -1) && !ui_cache_holds(&k, UI_CACHE_BUFFERS));
}

TEST_CASE(another_key_forgets_the_picture)
{
    ui_cache_t k = { 0 };

    ui_cache_drew(&k, 0, false);
    CHECK(!ui_cache_key(&k, 0u));
    CHECK(ui_cache_holds(&k, 0));
    CHECK(ui_cache_key(&k, 7u));
    CHECK(!ui_cache_holds(&k, 0));
    ui_cache_drew(&k, 0, false);
    CHECK(!ui_cache_key(&k, 7u));
    CHECK(ui_cache_holds(&k, 0));
}

TEST_CASE(a_down_of_the_contact_that_has_it_frees_the_press)
{
    ui_press_t p;
    ui_press_drop(&p);
    const touch_event_t one = { TOUCH_EVENT_DOWN, { 1, 5, 5, 40 }, 0u };
    const touch_event_t two = { TOUCH_EVENT_DOWN, { 2, 5, 5, 40 }, 0u };
    CHECK(!ui_press_taken(&p, &one));
    CHECK(ui_press_down(&p, &one, 3));
    CHECK(ui_press_taken(&p, &two));
    CHECK(ui_press_on(&p, 3));
    CHECK(!ui_press_taken(&p, &one));
    CHECK(!p.down);
}

int main(void)
{
    RUN(a_down_of_the_contact_that_has_it_frees_the_press);
    RUN(a_second_finger_neither_takes_a_press_nor_ends_it);
    RUN(a_contact_beside_every_control_leaves_the_press_free);
    RUN(sliding_off_a_hold_drops_the_press_until_it_has_fired);
    RUN(a_lost_event_ends_the_press_and_only_its_own_hold);
    RUN(a_picture_is_drawn_once_into_each_framebuffer);
    RUN(a_moving_picture_and_a_canvas_of_its_own_are_not_kept);
    RUN(another_key_forgets_the_picture);
    return test_summary("ui_press");
}
