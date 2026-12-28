/**
 * @file
 * @brief COPY S.BUS on the board view: the entry is in the protocol list beside
 *         an S.BUS pin only, a tap on a pad opens the channel list, a row
 *         writes the channel once, the key's tag says COPY, and the Dial's list
 *         is the list's rows.
 *
 * SPDX-License-Identifier: MIT
 */
#include "picker_screen_rig.h"

#include <stdio.h>

#include "copy_pick.h"
#include "link_pages_prog.h"
#include "out_bind.h"
#include "outputs_screen_int.h"
#include "pin_take.h"
#include "port_view.h"
#include "settings.h"
#include "ui_focus.h"
#include "../../shared/ui/outputs/copy_pick_test.h"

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

/* PORT PWM OFF is a stop: its press acts under the pin card, the channel list
 * and the protocol list of the board view, and closes them. */
TEST_CASE(port_pwm_off_acts_under_every_modal_on_the_board)
{
    for (int modal = 0; modal < 3; ++modal) {
        with_line();
        port_view_t v;
        port_view_unknown(&v);
        v.count    = 1u;
        v.has_func = true;
        v.pin[0]   = 13u;
        v.func[0]  = (uint8_t)LINK_PG_FN_SERVO_PWM;
        port_view_set(&v);
        static const uint8_t held[LINK_PG_PORTS_MAX] = { 13u, 0xFFu, 0xFFu,
                                                         0xFFu };
        outputs_screen_set_prog_ports(1u, held);
        picker_screen_set_prog_ports(1u, held);
        outputs_screen_set_board_view(true);
        outputs_screen_select_port(0u);
        picker_screen_follow(0u, true);
        settings_set(SET_SERVO_TARGET, 1.0f);
        settings_set(SET_SERVO_PORT_PWM, 1.0f);
        render();
        outputs_port_rects_t r;
        CHECK(outputs_port_rects(&r));
        gfx_rect_t box = gfx_rect_make(0, 0, SCREEN_W, PK_FOOT);
        outbind_t b = *picker_screen_binding();
        if (modal == 0) {
            const outbind_take_ctx_t ctx = { .read = true };
            b.proto = 1u;                  /* SERVO PWM asks for the line's pin */
            CHECK(pin_take_tap(PIN_TAKE_BOARD, &b, idx(0u), &ctx, box));
            CHECK(pin_take_open_in(PIN_TAKE_BOARD));
        } else if (modal == 1) {
            b.proto = OUTBIND_PROTO_COPY;
            (void)outbind_toggle(&b, idx(5u));
            CHECK(copy_pick_open(COPY_PICK_BOARD, &b, idx(5u), box, box));
        } else {
            tap_rect(picker_screen_list_face());
            CHECK(picker_screen_list_open());
        }
        CHECK(scr()->covered());
        tap(r.pwm.x + r.pwm.w * 3 / 4, r.pwm.y + r.pwm.h / 2);
        CHECK(!settings_get_bool(SET_SERVO_PORT_PWM));
        CHECK(!scr()->covered());
        picker_screen_set_prog_ports(0u, NULL);
        outputs_screen_set_prog_ports(OUTPUTS_PORTS_UNKNOWN, NULL);
        port_view_unknown(&v);
        port_view_set(&v);
        outputs_screen_select(0u);
        outputs_screen_set_board_view(false);
        settings_init();
    }
}

/* The second tap of a double tap on a row reaches nothing under the list:
 * the guard after the list closes spends it. */
TEST_CASE(a_second_tap_on_a_row_is_spent_by_the_guard_after_the_list_closes)
{
    with_line();
    tap_pad(5u);
    render();
    const gfx_rect_t row = copy_pick_row(4u);
    tap_rect(row);                                  /* CH 5, closes the list */
    CHECK(!copy_pick_open_in(COPY_PICK_BOARD));
    const int applied = s_applied;
    const uint8_t proto = picker_screen_binding()->proto;
    tap_rect(row);
    CHECK_EQ(s_applied, applied);
    CHECK_EQ(picker_screen_binding()->proto, proto);
    CHECK(!copy_pick_open_in(COPY_PICK_BOARD));
    copy_pick_tick(1.0f);                           /* the guard has run out */
    CHECK(!copy_pick_spends(COPY_PICK_BOARD,
          &(touch_event_t){ TOUCH_EVENT_DOWN,
                            { 0u, (int16_t)(row.x + 5), (int16_t)(row.y + 5), 40 }, 0u }));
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
    RUN(port_pwm_off_acts_under_every_modal_on_the_board);
    RUN(a_second_tap_on_a_row_is_spent_by_the_guard_after_the_list_closes);
    outbind_set_sbus(false);
    return test_summary("picker_screen_copy");
}
