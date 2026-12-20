/*
 * COPY S.BUS on the board view: the entry is in the protocol list beside an
 * S.BUS pin only, a tap on a pad opens the channel list, a row writes the
 * channel once, the key's tag says COPY, and the Dial's list is the list's
 * rows.
 *
 * SPDX-License-Identifier: MIT
 */
#include "picker_screen_rig.h"

#include <stdio.h>

#include "copy_pick.h"
#include "out_bind.h"
#include "ui_focus.h"

/* The board view with an S.BUS line on GP0 and COPY S.BUS picked. */
static void with_line(void)
{
    outbind_set_sbus(true);
    fresh();
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, BOARD);
    outbind_set_proto(&b, OUTBIND_PROTO_SBUS);
    (void)outbind_toggle(&b, idx(0u));
    picker_screen_set_binding(&b);
    picker_screen_follow(OUTBIND_PROTO_COPY, true);
    s_applied = 0;
}

static void tap_pad(uint8_t gpio)
{
    gfx_rect_t k;
    render();
    CHECK(picker_screen_button_rect(idx(gpio), &k));
    tap_rect(k);
}

static void tap_row(unsigned row) { tap_rect(copy_pick_row(row)); }

TEST_CASE(the_entry_is_in_the_list_beside_an_s_bus_pin_only)
{
    outbind_set_sbus(true);
    fresh();
    CHECK_EQ(picker_screen_list_row(OUTBIND_PROTO_COPY).w, 0);
    CHECK(picker_screen_list_row(OUTBIND_PROTO_SBUS).w > 0);
    with_line();
    CHECK(picker_screen_list_row(OUTBIND_PROTO_COPY).w > 0);
    CHECK(picker_screen_list_row(OUTBIND_PROTO_COPY).x
          == picker_screen_list_row(OUTBIND_PROTO_SBUS).x);
    outbind_set_sbus(false);
}

TEST_CASE(a_tap_on_a_pad_opens_the_list_and_a_row_writes_the_channel)
{
    with_line();
    tap_pad(5u);
    CHECK_EQ(s_applied, 1);
    CHECK(copy_pick_open_in(COPY_PICK_BOARD));
    CHECK(scr()->covered());
    CHECK_EQ(outbind_copy_ch(&s_last, idx(5u)), 1u);
    render();
    tap_row(4u);                                    /* CH 5 */
    CHECK(!copy_pick_open_in(COPY_PICK_BOARD));
    CHECK_EQ(s_applied, 2);
    CHECK_EQ(outbind_copy_ch(&s_last, idx(5u)), 5u);
    /* The key of a copy pin now: a tap opens the list again, no toggle. */
    tap_pad(5u);
    CHECK(copy_pick_open_in(COPY_PICK_BOARD));
    CHECK_EQ(s_applied, 2);
    tap_row(COPY_PICK_REMOVE);
    CHECK_EQ(s_applied, 3);
    CHECK_EQ(s_last.pins[OUTBIND_PROTO_COPY], 0u);
}

TEST_CASE(a_press_off_the_list_and_the_home_tag_close_it)
{
    with_line();
    tap_pad(5u);
    tap(8, 8);
    CHECK(!copy_pick_open_in(COPY_PICK_BOARD));
    CHECK_EQ(s_applied, 1);
    tap_pad(6u);
    CHECK(scr()->back());
    CHECK(!copy_pick_open_in(COPY_PICK_BOARD));
    CHECK_EQ(s_applied, 2);
}

/* A binding read that fails while the list is open: the view is not
 * editable, the list closes and no row writes. */
TEST_CASE(a_failed_read_closes_the_list_without_a_write)
{
    with_line();
    tap_pad(5u);
    CHECK(copy_pick_open_in(COPY_PICK_BOARD));
    const int applied = s_applied;
    picker_screen_follow(OUTBIND_PROTO_COPY, false);
    CHECK(!copy_pick_open_in(COPY_PICK_BOARD));
    CHECK(!scr()->covered());
    /* A tap where a row was reaches no list. */
    tap_pad(6u);
    CHECK(!copy_pick_open_in(COPY_PICK_BOARD));
    CHECK_EQ(s_applied, applied);
    /* Readable again: the list opens again on a tap. */
    picker_screen_follow(OUTBIND_PROTO_COPY, true);
    tap_pad(5u);
    CHECK(copy_pick_open_in(COPY_PICK_BOARD));
}

TEST_CASE(the_key_of_a_copy_pin_is_tagged_copy_from_another_protocol)
{
    with_line();
    tap_pad(5u);
    tap_row(0u);
    picker_screen_follow(OUTBIND_PROTO_SBUS, true);
    char tag[16];
    CHECK(picker_screen_pin_tag(idx(5u), tag, sizeof(tag)));
    CHECK_STR_EQ(tag, "COPY");
    char holder[32];
    CHECK_EQ(picker_screen_pin(idx(5u), holder, sizeof(holder)),
             PICKER_PIN_HELD);
    CHECK_STR_EQ(holder, "COPY S.BUS CH1");
}

TEST_CASE(the_dials_list_is_the_lists_rows_starting_on_the_pins_channel)
{
    with_line();
    tap_pad(5u);
    tap_row(2u);
    tap_pad(5u);
    ui_focus_list_t f;
    memset(&f, 0, sizeof(f));
    CHECK(picker_screen_focus(&f));
    CHECK_EQ(f.count, 9);                           /* 8 channels + REMOVE */
    CHECK_EQ(f.start, 2);
    CHECK_STR_EQ(f.item[0].label, "CH 1");
    CHECK_STR_EQ(f.item[8].label, "REMOVE");
    /* A channel another copy has is not in the list. */
    tap_row(2u);
    tap_pad(6u);
    memset(&f, 0, sizeof(f));
    CHECK(picker_screen_focus(&f));
    CHECK_EQ(f.count, 8);
    CHECK(!copy_pick_focus(NULL, NULL));
}

/* REMOVE on one pin, the list opened for another: the Dial focus is on the
 * new pin channel, and one press does not remove it. */
TEST_CASE(a_new_opening_starts_the_dials_focus_on_the_pins_channel)
{
    with_line();
    tap_pad(5u);
    tap_row(1u);                                    /* GP5 on CH 2 */
    copy_pick_tick(1.0f);                           /* the guard has run out */
    tap_pad(6u);
    tap_row(4u);                                    /* GP6 on CH 5 */
    copy_pick_tick(1.0f);
    tap_pad(5u);
    ui_focus_list_t f;
    memset(&f, 0, sizeof(f));
    CHECK(picker_screen_focus(&f));
    const uint32_t first = f.list;
    CHECK_EQ(f.start, 1);
    /* The Dial moved to REMOVE and pressed it: the pin is gone. */
    tap_rect(f.item[f.count - 1].rect);
    copy_pick_tick(1.0f);
    CHECK_EQ(s_last.pins[OUTBIND_PROTO_COPY] & (1u << idx(5u)), 0u);
    CHECK(!copy_pick_open_in(COPY_PICK_BOARD));
    /* The list of the other pin is another list, on its own channel. */
    tap_pad(6u);
    memset(&f, 0, sizeof(f));
    CHECK(picker_screen_focus(&f));
    CHECK(f.list != first);
    CHECK_EQ(f.start, 4);
    CHECK_STR_EQ(f.item[f.start].label, "CH 5");
    /* The same pin opened again is a new list as well. */
    const uint32_t second = f.list;
    tap(8, 8);
    copy_pick_tick(1.0f);
    tap_pad(6u);
    memset(&f, 0, sizeof(f));
    CHECK(picker_screen_focus(&f));
    CHECK(f.list != second);
    CHECK_EQ(f.start, 4);
}

int main(void)
{
    RUN(the_entry_is_in_the_list_beside_an_s_bus_pin_only);
    RUN(a_tap_on_a_pad_opens_the_list_and_a_row_writes_the_channel);
    RUN(a_press_off_the_list_and_the_home_tag_close_it);
    RUN(a_failed_read_closes_the_list_without_a_write);
    RUN(the_key_of_a_copy_pin_is_tagged_copy_from_another_protocol);
    RUN(the_dials_list_is_the_lists_rows_starting_on_the_pins_channel);
    RUN(a_new_opening_starts_the_dials_focus_on_the_pins_channel);
    outbind_set_sbus(false);
    return test_summary("picker_screen_copy");
}
