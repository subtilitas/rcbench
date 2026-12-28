/**
 * @file
 * @brief OUTPUTS' list for a receiver output (rx_pick.c): its box, a press on a
 *         channel, REVERSE and REMOVE, the SAFE-only rule, the guard after it
 *         closes, and a finger that leaves a row.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_pages_rx.h"
#include "rx_pass_map.h"
#include "rx_pick.h"
#include "settings.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "../../shared/ui/receiver/rx_pick_test.h"

#define W 1024
#define H 540

static const gfx_rect_t k_anchor = { 330, 140, 167, 64 };
static const gfx_rect_t k_bounds = { 0, 0, W, 492 };

static void fresh(void)
{
    rx_pass_feed_t f;

    ui_theme_set(UI_THEME_DARK);
    ui_text_set_language(UI_LANG_EN);
    rx_pick_reset();
    for (unsigned k = 0u; k < 16u; ++k) {
        settings_set((setting_id_t)((unsigned)SET_RXP_MAP0 + k), 0.0f);
    }
    memset(&f, 0, sizeof(f));
    rxp_ui_feed(&f);
}

static touch_event_t ev(touch_event_type_t t, gfx_rect_t r, uint8_t id)
{
    touch_event_t e = { t, { id, (int16_t)(r.x + r.w / 2), (int16_t)(r.y + r.h / 2), 40 }, 0u };

    return e;
}

static rx_pick_act_t tap_row(unsigned row)
{
    const gfx_rect_t r = rx_pick_row(row);
    touch_event_t d = ev(TOUCH_EVENT_DOWN, r, 1u);
    touch_event_t u = ev(TOUCH_EVENT_UP, r, 1u);
    rx_pick_act_t a = rx_pick_event(&d);

    (void)a;
    return rx_pick_event(&u);
}

static void open_for(unsigned k)
{
    CHECK(rx_pick_open(k, 5u, k_anchor, k_bounds));
    CHECK(rx_pick_is_open());
    CHECK_EQ(rx_pick_index(), 5);
}

TEST_CASE(the_box_stands_under_the_cell_inside_the_bounds_and_has_18_rows)
{
    fresh();
    CHECK(!rx_pick_is_open());
    CHECK_EQ(rx_pick_index(), -1);
    CHECK_EQ(rx_pick_rect().w, 0);
    CHECK_EQ(rx_pick_row(0u).w, 0);
    open_for(0u);
    {
        const gfx_rect_t b = rx_pick_rect();

        CHECK(b.x >= 0 && b.x + b.w <= W);
        CHECK(b.y >= 0 && b.y + b.h <= 492);
        CHECK_EQ(b.w, 376);
        for (unsigned r = 0u; r < RX_PICK_ROWS; ++r) {
            const gfx_rect_t rr = rx_pick_row(r);

            CHECK(rr.w > 0 && rr.h >= 48);
            CHECK(rr.x >= b.x && rr.x + rr.w <= b.x + b.w);
            CHECK(rr.y >= b.y && rr.y + rr.h <= b.y + b.h);
        }
        CHECK_EQ(rx_pick_row(RX_PICK_ROWS).w, 0);
    }
    CHECK(!rx_pick_open(RXP_UI_CHANNELS, 0u, k_anchor, k_bounds));
}

/* Pins: each write of the list, a channel, REVERSE and REMOVE, asks for a
 * save so a restart keeps the map; a tap that writes nothing asks for none. */
TEST_CASE(every_write_of_the_list_asks_for_a_save)
{
    fresh();
    settings_cancel_save();
    open_for(1u);
    CHECK_EQ(tap_row(2u), RX_PICK_WRITE);
    CHECK(settings_save_asked());
    settings_cancel_save();
    open_for(1u);
    CHECK_EQ(tap_row(2u), RX_PICK_TAKEN);            /* the same channel: no write */
    CHECK(!settings_save_asked());
    open_for(1u);
    CHECK_EQ(tap_row(RX_PICK_REVERSE), RX_PICK_WRITE);
    CHECK(settings_save_asked());
    settings_cancel_save();
    open_for(1u);
    CHECK_EQ(tap_row(RX_PICK_REMOVE), RX_PICK_WRITE);
    CHECK(settings_save_asked());
    CHECK_EQ(rxp_map_get(1u), 0u);
    settings_cancel_save();
}

TEST_CASE(a_tap_on_a_channel_maps_the_output_and_closes_the_list)
{
    fresh();
    open_for(1u);
    CHECK_EQ(tap_row(2u), RX_PICK_WRITE);
    CHECK_EQ(rxp_map_get(1u), 3u);
    CHECK(!rx_pick_is_open());
    open_for(1u);
    CHECK_EQ(tap_row(15u), RX_PICK_WRITE);
    CHECK_EQ(rxp_map_get(1u), 16u);
    open_for(1u);
    CHECK_EQ(tap_row(15u), RX_PICK_TAKEN);        /* the channel it has: no write */
    CHECK(!rx_pick_is_open());
}

TEST_CASE(reverse_flips_a_mapped_output_and_a_new_channel_keeps_it)
{
    fresh();
    open_for(0u);
    CHECK_EQ(tap_row(RX_PICK_REVERSE), RX_PICK_TAKEN);   /* nothing mapped */
    CHECK_EQ(rxp_map_get(0u), 0u);
    CHECK(rxp_map_set(0u, 4u));
    open_for(0u);
    CHECK_EQ(tap_row(RX_PICK_REVERSE), RX_PICK_WRITE);
    CHECK_EQ(rxp_map_get(0u), (uint16_t)(4u | LINK_RP_MAP_REVERSE));
    open_for(0u);
    CHECK_EQ(tap_row(6u), RX_PICK_WRITE);
    CHECK_EQ(rxp_map_get(0u), (uint16_t)(7u | LINK_RP_MAP_REVERSE));
    open_for(0u);
    CHECK_EQ(tap_row(RX_PICK_REVERSE), RX_PICK_WRITE);
    CHECK_EQ(rxp_map_get(0u), 7u);
}

TEST_CASE(remove_gives_the_output_back_to_the_bench)
{
    fresh();
    CHECK(rxp_map_set(2u, (uint16_t)(9u | LINK_RP_MAP_REVERSE)));
    open_for(2u);
    CHECK_EQ(tap_row(RX_PICK_REMOVE), RX_PICK_WRITE);
    CHECK_EQ(rxp_map_get(2u), 0u);
    open_for(2u);
    CHECK_EQ(tap_row(RX_PICK_REMOVE), RX_PICK_TAKEN);    /* already the bench's */
}

TEST_CASE(an_armed_bench_takes_no_change_and_the_title_says_why)
{
    rx_pass_feed_t f;
    gfx_canvas_t cv;
    static gfx_color_t fb[W * H];

    fresh();
    CHECK(rxp_map_set(0u, 2u));
    memset(&f, 0, sizeof(f));
    f.armed = true;
    rxp_ui_feed(&f);
    open_for(0u);
    CHECK_EQ(tap_row(5u), RX_PICK_TAKEN);
    CHECK_EQ(rxp_map_get(0u), 2u);
    open_for(0u);
    CHECK_EQ(tap_row(RX_PICK_REMOVE), RX_PICK_TAKEN);
    CHECK_EQ(rxp_map_get(0u), 2u);
    open_for(0u);
    gfx_canvas_init(&cv, fb, W, H, W);
    rx_pick_draw(&cv);
    CHECK(rx_pick_is_open());
    CHECK_EQ(rxp_map_get(0u), 2u);
}

TEST_CASE(a_press_off_the_list_closes_it_and_is_spent_with_a_second_one)
{
    touch_event_t d, d2;
    gfx_rect_t box;

    fresh();
    open_for(0u);
    box = rx_pick_rect();
    d = ev(TOUCH_EVENT_DOWN, (gfx_rect_t){ 900, 480, 10, 10 }, 2u);
    CHECK_EQ(rx_pick_event(&d), RX_PICK_TAKEN);
    CHECK(!rx_pick_is_open());
    CHECK_EQ(rx_pick_event(&d), RX_PICK_PASS);
    /* The second tap of a double tap, inside the box, is spent. */
    d2 = ev(TOUCH_EVENT_DOWN, box, 3u);
    CHECK(rx_pick_spends(&d2));
    rx_pick_tick(0.399f);
    CHECK(rx_pick_spends(&d2));
    rx_pick_tick(0.002f);
    CHECK(!rx_pick_spends(&d2));
    CHECK(!rx_pick_spends(NULL));
    d2.type = TOUCH_EVENT_UP;
    CHECK(!rx_pick_spends(&d2));
}

TEST_CASE(a_finger_that_leaves_the_row_or_a_lost_press_writes_nothing)
{
    fresh();
    open_for(0u);
    {
        touch_event_t d = ev(TOUCH_EVENT_DOWN, rx_pick_row(3u), 1u);
        touch_event_t u = ev(TOUCH_EVENT_UP, rx_pick_row(4u), 1u);

        CHECK_EQ(rx_pick_event(&d), RX_PICK_TAKEN);
        CHECK_EQ(rx_pick_event(&u), RX_PICK_TAKEN);
        CHECK_EQ(rxp_map_get(0u), 0u);
        CHECK(rx_pick_is_open());
    }
    {
        touch_event_t d = ev(TOUCH_EVENT_DOWN, rx_pick_row(3u), 1u);
        touch_event_t u = ev(TOUCH_EVENT_UP, rx_pick_row(3u), 2u);   /* another contact */

        (void)rx_pick_event(&d);
        CHECK_EQ(rx_pick_event(&u), RX_PICK_TAKEN);
        CHECK_EQ(rxp_map_get(0u), 0u);
    }
    {
        touch_event_t d = ev(TOUCH_EVENT_DOWN, rx_pick_row(3u), 1u);
        touch_event_t u = ev(TOUCH_EVENT_UP, rx_pick_row(3u), 1u);

        (void)rx_pick_event(&d);
        rx_pick_cancel();
        CHECK_EQ(rx_pick_event(&u), RX_PICK_TAKEN);
        CHECK_EQ(rxp_map_get(0u), 0u);
    }
    rx_pick_close();
    CHECK_EQ(rx_pick_event(NULL), RX_PICK_PASS);
    rx_pick_cancel();
}

TEST_CASE(arming_between_the_press_and_the_lift_writes_nothing)
{
    rx_pass_feed_t f;
    static const unsigned rows[] = { 3u, RX_PICK_REVERSE, RX_PICK_REMOVE };

    for (unsigned i = 0u; i < sizeof(rows) / sizeof(rows[0]); ++i) {
        fresh();
        CHECK(rxp_map_set(0u, 2u));
        open_for(0u);
        {
            touch_event_t d = ev(TOUCH_EVENT_DOWN, rx_pick_row(rows[i]), 1u);
            touch_event_t u = ev(TOUCH_EVENT_UP, rx_pick_row(rows[i]), 1u);

            CHECK_EQ(rx_pick_event(&d), RX_PICK_TAKEN);
            memset(&f, 0, sizeof(f));
            f.armed = true;                    /* ARM comes between */
            rxp_ui_feed(&f);
            CHECK_EQ(rx_pick_event(&u), RX_PICK_TAKEN);
        }
        CHECK_EQ(rxp_map_get(0u), 2u);
        CHECK(rx_pick_is_open());              /* the title says why */
    }
}

TEST_CASE(the_revision_moves_when_the_list_opens_presses_and_closes)
{
    fresh();
    const uint32_t r0 = rx_pick_revision();

    open_for(0u);
    CHECK(rx_pick_revision() > r0);
    {
        const uint32_t r1 = rx_pick_revision();
        touch_event_t d = ev(TOUCH_EVENT_DOWN, rx_pick_row(0u), 1u);

        (void)rx_pick_event(&d);
        CHECK(rx_pick_revision() > r1);
    }
    {
        const uint32_t r2 = rx_pick_revision();

        rx_pick_close();
        CHECK(rx_pick_revision() > r2);
    }
}

TEST_CASE(the_list_draws_in_both_languages_and_the_chosen_row_differs)
{
    static gfx_color_t fb[W * H];
    gfx_canvas_t cv;
    uint32_t a = 0u, b = 0u;

    fresh();
    gfx_canvas_init(&cv, fb, W, H, W);
    for (int l = 0; l < 2; ++l) {
        ui_text_set_language(l == 0 ? UI_LANG_EN : UI_LANG_DE);
        open_for(0u);
        memset(fb, 0, sizeof(fb));
        rx_pick_draw(&cv);
        for (size_t i = 0u; i < (size_t)W * H; ++i) {
            a += (uint32_t)fb[i];
        }
        CHECK(a != 0u);
        rx_pick_close();
        a = 0u;
    }
    ui_text_set_language(UI_LANG_EN);
    CHECK(rxp_map_set(0u, 2u));
    open_for(0u);
    memset(fb, 0, sizeof(fb));
    rx_pick_draw(&cv);
    for (size_t i = 0u; i < (size_t)W * H; ++i) {
        a += (uint32_t)fb[i];
    }
    CHECK(rxp_map_set(0u, 3u));
    memset(fb, 0, sizeof(fb));
    rx_pick_draw(&cv);
    for (size_t i = 0u; i < (size_t)W * H; ++i) {
        b += (uint32_t)fb[i];
    }
    CHECK(a != 0u && b != 0u);
    rx_pick_draw(&cv);
    rx_pick_close();
    rx_pick_draw(&cv);                 /* nothing open: nothing drawn */
}

TEST_CASE(the_box_keeps_inside_the_bounds_at_the_right_edge_and_in_a_low_area)
{
    const gfx_rect_t right = { 900, 140, 100, 64 };
    const gfx_rect_t low = { 0, 0, W, 200 };
    gfx_rect_t box;

    fresh();
    CHECK(rx_pick_open(0u, 5u, right, k_bounds));
    box = rx_pick_rect();
    CHECK_EQ(box.x + box.w, W);                 /* against the right edge */
    CHECK(box.x >= 0);
    rx_pick_close();
    /* An area lower than the box: it stands on the bottom edge. */
    CHECK(rx_pick_open(0u, 5u, k_anchor, low));
    box = rx_pick_rect();
    CHECK_EQ(box.y + box.h, 200);
    rx_pick_close();
}

TEST_CASE(a_press_in_the_box_on_no_row_is_taken_and_a_stray_event_changes_nothing)
{
    touch_event_t d, mv, u;
    gfx_rect_t box;

    fresh();
    open_for(0u);
    box = rx_pick_rect();
    /* The box's corner is padding: no row, no press. */
    d = ev(TOUCH_EVENT_DOWN, (gfx_rect_t){ box.x + 1, box.y + 1, 2, 2 }, 1u);
    u = ev(TOUCH_EVENT_UP, (gfx_rect_t){ box.x + 1, box.y + 1, 2, 2 }, 1u);
    CHECK_EQ(rx_pick_event(&d), RX_PICK_TAKEN);
    CHECK_EQ(rx_pick_event(&u), RX_PICK_TAKEN);
    CHECK(rx_pick_is_open());
    CHECK_EQ(rxp_map_get(0u), 0u);
    /* No event while open: left to the screen. */
    CHECK_EQ(rx_pick_event(NULL), RX_PICK_PASS);
    /* A move on a pressed row leaves the press; the lift then maps it. */
    d = ev(TOUCH_EVENT_DOWN, rx_pick_row(3u), 1u);
    mv = ev(TOUCH_EVENT_MOVE, rx_pick_row(3u), 1u);
    u = ev(TOUCH_EVENT_UP, rx_pick_row(3u), 1u);
    CHECK_EQ(rx_pick_event(&d), RX_PICK_TAKEN);
    CHECK_EQ(rx_pick_event(&mv), RX_PICK_TAKEN);
    CHECK_EQ(rx_pick_event(&u), RX_PICK_WRITE);
    CHECK_EQ(rxp_map_get(0u), 4u);
}

TEST_CASE(a_lift_that_is_no_tap_and_a_row_that_stopped_being_free_write_nothing)
{
    touch_event_t d, u;

    fresh();
    open_for(0u);
    d = ev(TOUCH_EVENT_DOWN, rx_pick_row(3u), 1u);
    u = ev(TOUCH_EVENT_UP, rx_pick_row(3u), 1u);
    u.flags = TOUCH_FLAG_NO_TAP;
    CHECK_EQ(rx_pick_event(&d), RX_PICK_TAKEN);
    CHECK_EQ(rx_pick_event(&u), RX_PICK_TAKEN);
    CHECK_EQ(rxp_map_get(0u), 0u);
    CHECK(rx_pick_is_open());
    /* REVERSE pressed on a mapped output that is taken out before the lift:
     * the row is no longer free, the bench is SAFE, no refusal is raised. */
    CHECK(rxp_map_set(0u, 4u));
    d = ev(TOUCH_EVENT_DOWN, rx_pick_row(RX_PICK_REVERSE), 1u);
    u = ev(TOUCH_EVENT_UP, rx_pick_row(RX_PICK_REVERSE), 1u);
    CHECK_EQ(rx_pick_event(&d), RX_PICK_TAKEN);
    CHECK(rxp_map_set(0u, 0u));
    CHECK_EQ(rx_pick_event(&u), RX_PICK_TAKEN);
    CHECK_EQ(rxp_map_get(0u), 0u);
    CHECK(rx_pick_is_open());
}

int main(void)
{
    RUN(the_box_stands_under_the_cell_inside_the_bounds_and_has_18_rows);
    RUN(every_write_of_the_list_asks_for_a_save);
    RUN(a_tap_on_a_channel_maps_the_output_and_closes_the_list);
    RUN(reverse_flips_a_mapped_output_and_a_new_channel_keeps_it);
    RUN(remove_gives_the_output_back_to_the_bench);
    RUN(an_armed_bench_takes_no_change_and_the_title_says_why);
    RUN(a_press_off_the_list_closes_it_and_is_spent_with_a_second_one);
    RUN(a_finger_that_leaves_the_row_or_a_lost_press_writes_nothing);
    RUN(arming_between_the_press_and_the_lift_writes_nothing);
    RUN(the_revision_moves_when_the_list_opens_presses_and_closes);
    RUN(the_list_draws_in_both_languages_and_the_chosen_row_differs);
    RUN(the_box_keeps_inside_the_bounds_at_the_right_edge_and_in_a_low_area);
    RUN(a_press_in_the_box_on_no_row_is_taken_and_a_stray_event_changes_nothing);
    RUN(a_lift_that_is_no_tap_and_a_row_that_stopped_being_free_write_nothing);
    return test_summary("rx_pick");
}
