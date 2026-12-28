/**
 * @file
 * @brief COPY S.BUS on the grid view: the entry is in the protocol list beside
 *         an S.BUS pin only, a tick opens the channel list, the cell names the
 *         channel it copies, a channel or REMOVE is written once, and a press
 *         off the list or the home tag closes it without a write.
 *
 * SPDX-License-Identifier: MIT
 */
#include "outputs_screen_rig.h"

#include <stdio.h>
#include <string.h>

#include "copy_pick.h"
#include "link_pages_prog.h"
#include "out_bind.h"
#include "pin_take.h"
#include "../../shared/ui/outputs/copy_pick_test.h"

#define LINE_GPIO 0u

/* The grid with an S.BUS line on GP0, COPY S.BUS selected. */
static void with_line(void)
{
    outbind_set_sbus(true);
    fresh();
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, OUTBIND_BOARD_PICO_HEADER);
    outbind_set_proto(&b, OUTBIND_PROTO_SBUS);
    (void)outbind_toggle(&b, idx(LINE_GPIO));
    outputs_screen_set_binding(&b);
    choose_proto(OUTBIND_PROTO_COPY);
    s_applied = 0;
}

static void tap_row(unsigned row)
{
    const gfx_rect_t r = copy_pick_row(row);
    tap(r.x + r.w / 2, r.y + r.h / 2);
}

static const char *cell_label(uint8_t gpio)
{
    static char label[32];
    (void)outputs_screen_cell(idx(gpio), label, sizeof(label));
    return label;
}

TEST_CASE(the_entry_is_in_the_list_beside_an_s_bus_pin_only)
{
    outbind_set_sbus(true);
    fresh();
    choose_proto(OUTBIND_PROTO_COPY);
    CHECK(outputs_screen_binding()->proto != OUTBIND_PROTO_COPY);
    with_line();
    CHECK_EQ(outputs_screen_binding()->proto, OUTBIND_PROTO_COPY);
    CHECK_EQ(s_applied, 0);
    outbind_set_sbus(false);
}

TEST_CASE(a_tick_opens_the_channel_list_and_a_row_writes_the_channel_once)
{
    with_line();
    tap_pin(5u);
    CHECK_EQ(s_applied, 1);
    CHECK_EQ(outbind_copy_ch(&s_last, idx(5u)), 1u);
    CHECK(copy_pick_open_in(COPY_PICK_GRID));
    CHECK_EQ(copy_pick_index(), (int)idx(5u));
    CHECK_STR_EQ(cell_label(5u), "COPY S.BUS CH1");
    CHECK(scr()->covered());

    tap_row(2u);                                    /* CH 3 */
    CHECK(!copy_pick_open_in(COPY_PICK_GRID));
    CHECK_EQ(s_applied, 2);
    CHECK_EQ(outbind_copy_ch(&s_last, idx(5u)), 3u);
    CHECK_STR_EQ(cell_label(5u), "COPY S.BUS CH3");
    /* The line itself is held by S.BUS and says so. */
    CHECK_STR_EQ(cell_label(LINE_GPIO), "S.BUS");
}

TEST_CASE(a_tap_on_a_copy_pin_opens_the_list_and_the_channel_it_has_writes_nothing)
{
    with_line();
    tap_pin(5u);
    tap_row(0u);                                    /* CH 1: its own */
    CHECK(!copy_pick_open_in(COPY_PICK_GRID));
    CHECK_EQ(s_applied, 1);
    tap_pin(5u);                                    /* not a toggle */
    CHECK(copy_pick_open_in(COPY_PICK_GRID));
    CHECK_EQ(s_applied, 1);
    CHECK_EQ(outbind_copy_ch(outputs_screen_binding(), idx(5u)), 1u);
}

TEST_CASE(a_channel_another_copy_has_takes_no_press)
{
    with_line();
    tap_pin(5u);
    tap_row(0u);                                    /* its own: closes */
    tap_pin(6u);
    CHECK_EQ(outbind_copy_ch(outputs_screen_binding(), idx(6u)), 2u);
    s_applied = 0;
    tap_row(0u);                                    /* CH 1 is GP5's */
    /* The list is still open: a refused row is not a choice. */
    CHECK(copy_pick_open_in(COPY_PICK_GRID));
    CHECK_EQ(s_applied, 0);
    CHECK_EQ(outbind_copy_ch(outputs_screen_binding(), idx(6u)), 2u);
    tap_row(6u);
    CHECK_EQ(s_applied, 1);
    CHECK_EQ(outbind_copy_ch(&s_last, idx(6u)), 7u);
}

TEST_CASE(remove_unbinds_the_pin)
{
    with_line();
    tap_pin(5u);
    tap_row(COPY_PICK_REMOVE);
    CHECK_EQ(s_applied, 2);
    CHECK_EQ(s_last.pins[OUTBIND_PROTO_COPY], 0u);
    CHECK_EQ(outbind_copy_ch(&s_last, idx(5u)), 0u);
    CHECK(!copy_pick_open_in(COPY_PICK_GRID));
    CHECK_EQ(outbind_channels_used(&s_last), 8u);   /* the line stays */
}

TEST_CASE(a_press_off_the_list_and_the_home_tag_close_it_without_a_write)
{
    with_line();
    tap_pin(5u);
    const gfx_rect_t box = copy_pick_rect();
    CHECK(box.w > 0 && box.h > 0);
    CHECK(box.x >= 0 && box.x + box.w <= RIG_W);
    CHECK(box.y >= 0 && box.y + box.h <= RIG_H);
    tap(OU_COL_X + 20, OU_DD_Y + 20);                      /* the protocol face */
    CHECK(!copy_pick_open_in(COPY_PICK_GRID));
    CHECK_EQ(s_applied, 1);

    tap_pin(6u);
    CHECK(copy_pick_open_in(COPY_PICK_GRID));
    CHECK(scr()->back());
    CHECK(!copy_pick_open_in(COPY_PICK_GRID));
    CHECK_EQ(s_applied, 2);
}

TEST_CASE(the_second_tap_of_a_double_tap_reaches_no_cell_under_the_list)
{
    with_line();
    tap_pin(5u);
    const gfx_rect_t r = copy_pick_row(1u);
    const int x = r.x + r.w / 2, y = r.y + r.h / 2;
    tap(x, y);                                      /* CH 2 written */
    CHECK_EQ(s_applied, 2);
    tap(x, y);                                      /* the second tap */
    CHECK_EQ(s_applied, 2);
    CHECK(!copy_pick_open_in(COPY_PICK_GRID));
    scr()->tick(0.5f);
    CHECK(!copy_pick_spends(COPY_PICK_GRID, &(touch_event_t){
        TOUCH_EVENT_DOWN, { 0, (int16_t)x, (int16_t)y, 40 }, 0u }));
}

TEST_CASE(the_list_closes_when_the_binding_changes_under_it)
{
    with_line();
    tap_pin(5u);
    CHECK(copy_pick_open_in(COPY_PICK_GRID));
    outbind_t other = *outputs_screen_binding();
    CHECK(outbind_set_copy_ch(&other, idx(5u), 4u));
    outputs_screen_set_binding(&other);
    CHECK(!copy_pick_open_in(COPY_PICK_GRID));
    tap_pin(5u);
    CHECK(copy_pick_open_in(COPY_PICK_GRID));
    scr()->leave();
    CHECK(!copy_pick_open_in(COPY_PICK_GRID));
    tap_pin(5u);
    scr()->reset();
    CHECK(!copy_pick_open_in(COPY_PICK_GRID));
}

TEST_CASE(without_a_line_the_reason_names_it)
{
    outbind_set_sbus(true);
    fresh();
    outbind_t b = *outputs_screen_binding();
    b.proto = OUTBIND_PROTO_COPY;
    char buf[64];
    CHECK(outputs_reason_of(&b, buf, sizeof(buf)));
    CHECK(strstr(buf, "S.BUS PIN") != NULL);
    outbind_set_sbus(false);
}

/* A pin another protocol holds, asked for COPY S.BUS with no line: no card,
 * and the reason says what is missing. */
TEST_CASE(a_pin_asked_for_copy_s_bus_without_a_line_gets_the_reason)
{
    static const uint8_t no_port[LINK_PG_PORTS_MAX] = { 0xFFu, 0xFFu, 0xFFu,
                                                        0xFFu };
    outbind_take_ctx_t ctx = { .read = true, .ports = no_port,
                               .pwm_ports = no_port,
                               .port_count = LINK_PG_PORTS_MAX };
    outbind_t b;
    outbind_set_sbus(true);
    outbind_init(&b);
    outbind_set_board(&b, OUTBIND_BOARD_PICO_HEADER);
    outbind_set_proto(&b, 1u);
    (void)outbind_toggle(&b, idx(2u));
    b.proto = OUTBIND_PROTO_COPY;               /* as a caller can pose it */
    pin_take_reset();
    CHECK(pin_take_tap(PIN_TAKE_GRID, &b, idx(2u), &ctx,
                       gfx_rect_make(0, 0, 100, 100)));
    CHECK(!pin_take_open_in(PIN_TAKE_GRID));
    char buf[64];
    CHECK(pin_take_reason(PIN_TAKE_GRID, &b, &ctx, buf, sizeof(buf)));
    CHECK(strstr(buf, "NEEDS AN S.BUS PIN") != NULL);
    pin_take_reset();
    outbind_set_sbus(false);
}

TEST_CASE(a_copy_is_drawn_and_the_picture_changes_with_the_list)
{
    static gfx_color_t px[GUARD_CANVAS_PIXELS(RIG_W, RIG_H)];
    guard_canvas_t g;
    gfx_canvas_t c;
    with_line();
    tap_pin(5u);
    tap_row(2u);
    guard_canvas_init(&g, &c, px, RIG_W, RIG_H);
    scr()->render(&c, 0);
    CHECK_EQ(guard_canvas_touched(&g), 0u);
    const uint32_t closed = guard_canvas_sum(&g);
    tap_pin(5u);
    guard_canvas_init(&g, &c, px, RIG_W, RIG_H);
    scr()->render(&c, 0);
    CHECK_EQ(guard_canvas_touched(&g), 0u);
    CHECK_EQ(guard_canvas_unpainted(&g), 0u);
    CHECK(guard_canvas_sum(&g) != closed);
}

/* The name a cell shows for the pin's holder: the channel of a copy, the
 * protocol's name, nothing for a free pin, and no write without a buffer. */
TEST_CASE(the_held_name_is_the_copy_with_its_channel_the_protocol_or_nothing)
{
    with_line();
    outbind_t b = *outputs_screen_binding();
    char buf[32] = "x";
    outputs_held_name(&b, idx(LINE_GPIO), buf, sizeof(buf));
    CHECK_STR_EQ(buf, "S.BUS");
    outbind_set_proto(&b, OUTBIND_PROTO_COPY);
    CHECK(outbind_toggle(&b, idx(1u)));
    outputs_held_name(&b, idx(1u), buf, sizeof(buf));
    CHECK_STR_EQ(buf, "COPY S.BUS CH1");
    outputs_held_name(&b, idx(7u), buf, sizeof(buf));    /* a free pin */
    CHECK_STR_EQ(buf, "");
    strcpy(buf, "keep");
    outputs_held_name(&b, idx(1u), NULL, sizeof(buf));
    outputs_held_name(&b, idx(1u), buf, 0u);
    CHECK_STR_EQ(buf, "keep");
    outputs_held_name(NULL, idx(1u), buf, sizeof(buf));
    CHECK_STR_EQ(buf, "");
}

int main(void)
{
    RUN(the_entry_is_in_the_list_beside_an_s_bus_pin_only);
    RUN(a_tick_opens_the_channel_list_and_a_row_writes_the_channel_once);
    RUN(a_tap_on_a_copy_pin_opens_the_list_and_the_channel_it_has_writes_nothing);
    RUN(a_channel_another_copy_has_takes_no_press);
    RUN(remove_unbinds_the_pin);
    RUN(a_press_off_the_list_and_the_home_tag_close_it_without_a_write);
    RUN(the_second_tap_of_a_double_tap_reaches_no_cell_under_the_list);
    RUN(the_list_closes_when_the_binding_changes_under_it);
    RUN(without_a_line_the_reason_names_it);
    RUN(a_pin_asked_for_copy_s_bus_without_a_line_gets_the_reason);
    RUN(a_copy_is_drawn_and_the_picture_changes_with_the_list);
    RUN(the_held_name_is_the_copy_with_its_channel_the_protocol_or_nothing);
    outbind_set_sbus(false);
    return test_summary("outputs_screen_copy");
}
