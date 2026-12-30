/**
 * @file
 * @brief OUTPUTS and the receiver: a tap on a servo's PWM pin in the overview
 *         opens the receiver list, a channel there maps the pin's bank channel,
 *         the cell says which channel, and a pin of a throttle keeps its old
 *         behaviour.
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_pages_rx.h"
#include "outputs_screen_rig.h"
#include "rx_pass_map.h"
#include "rx_pick.h"
#include "../../shared/ui/receiver/rx_pick_test.h"

static void pose(void)
{
    outbind_t b;
    bind_reading_t r;
    uint8_t servo = 0u, motor = 0u;

    fresh();
    for (uint8_t p = 1u; p < OUTBIND_PROTOS; ++p) {
        if (strcmp(outbind_protos()[p].name, "SERVO PWM") == 0) {
            servo = p;
        } else if (strcmp(outbind_protos()[p].name, "MOTOR PWM") == 0) {
            motor = p;
        }
    }
    outbind_init(&b);
    outbind_set_board(&b, OUTBIND_BOARD_PICO_HEADER);
    outbind_set_proto(&b, servo);
    CHECK(outbind_toggle(&b, idx(0)));
    outbind_set_proto(&b, motor);
    CHECK(outbind_toggle(&b, idx(1)));
    read_back(&b, &r);
    outputs_screen_set_reading(&r);
    outputs_screen_select(0u);
    rx_pick_reset();
    for (unsigned k = 0u; k < 16u; ++k) {
        settings_set((setting_id_t)((unsigned)SET_RXP_MAP0 + k), 0.0f);
    }
}

TEST_CASE(a_tap_on_a_servo_pwm_pin_in_the_overview_opens_the_receiver_list)
{
    pose();
    tap_pin(0);
    CHECK(rx_pick_is_open());
    CHECK_EQ(rx_pick_index(), (int)idx(0));
    CHECK(scr()->covered());
    /* A press off the list closes it. */
    tap(900, 480);
    CHECK(!rx_pick_is_open());
}

TEST_CASE(a_channel_in_the_list_maps_the_pins_bank_channel_and_the_cell_follows)
{
    pose();
    tap_pin(0);
    {
        const gfx_rect_t row = rx_pick_row(4u);

        tap(row.x + row.w / 2, row.y + row.h / 2);
    }
    CHECK_EQ(rxp_map_get(0u), 5u);
    CHECK(!rx_pick_is_open());
    CHECK_EQ(s_applied, 0);                       /* no binding is written */
}

TEST_CASE(a_motor_pwm_pin_keeps_the_card_that_says_to_pick_a_protocol)
{
    pose();
    tap_pin(1);
    CHECK(!rx_pick_is_open());
}

TEST_CASE(the_back_key_and_a_new_screen_close_the_list)
{
    pose();
    tap_pin(0);
    CHECK(rx_pick_is_open());
    scr()->leave();
    CHECK(!rx_pick_is_open());
    tap_pin(0);
    CHECK(rx_pick_is_open());
    scr()->cancel();
    CHECK(rx_pick_is_open());
}

TEST_CASE(an_output_is_named_by_the_pin_that_carries_it_once_the_binding_is_read)
{
    char n[8];

    pose();
    rxp_out_name(0u, n, sizeof(n));
    CHECK_STR_EQ(n, "GPIO 0");               /* the servo pin, bank channel 0 */
    rxp_out_name(5u, n, sizeof(n));
    CHECK_STR_EQ(n, "OUT06");                /* no pin carries it */
    tap_pin(0);
    {
        char title[8];
        rxp_out_name(0u, title, sizeof(title));
        CHECK_STR_EQ(title, "GPIO 0");
    }
}

/* A reading without rx_pass_link_rebound()'s number confirms no map: a
 * control task that forgets it gets no ARM, not a wrong one. */
TEST_CASE(a_reading_confirms_the_map_by_its_number_alone)
{
    static rx_pass_link_t l;
    uint16_t map[LINK_RP_CHANNELS];
    bind_reading_t r;
    outbind_t b;

    outbind_init(&b);
    outbind_set_board(&b, OUTBIND_BOARD_PICO_HEADER);
    fresh();
    rx_pass_link_init(&l);
    l.known = true;
    CHECK_EQ(rx_pass_link_map_diff(&l), 0xFFFFu);       /* none was read */
    for (unsigned with = 0u; with < 2u; ++with) {
        const uint32_t no = rx_pass_link_rebound(&l);
        read_back(&b, &r);
        r.number = with != 0u ? no : 0u;
        outputs_screen_set_reading(&r);
        rx_pass_link_take(&l, map);
        CHECK_EQ(rx_pass_link_map_diff(&l) != 0xFFFFu, with != 0u);
    }
    r.state = BIND_READ_NONE;
    r.number = rx_pass_link_rebound(&l);
    outputs_screen_set_reading(&r);
    rx_pass_link_take(&l, map);
    CHECK_EQ(rx_pass_link_map_diff(&l), 0xFFFFu);
}

/* A replacement IOmcu, or a restore, binds a mapped output as something else:
 * the confirmed reading takes its entry out of the saved map, so the IOmcu is
 * not offered a frame it refuses whole, and the other entries stay. */
TEST_CASE(a_binding_read_back_that_drives_a_mapped_output_as_dshot_takes_its_entry_out)
{
    outbind_t b;
    bind_reading_t r;
    uint8_t servo = 0u, dshot = 0u;

    pose();
    for (uint8_t p = 1u; p < OUTBIND_PROTOS; ++p) {
        if (strcmp(outbind_protos()[p].name, "SERVO PWM") == 0) {
            servo = p;
        } else if (strcmp(outbind_protos()[p].name, "DSHOT300") == 0) {
            dshot = p;
        }
    }
    outbind_init(&b);
    outbind_set_board(&b, OUTBIND_BOARD_PICO_HEADER);
    outbind_set_proto(&b, servo);
    CHECK(outbind_toggle(&b, idx(0)));
    CHECK(outbind_toggle(&b, idx(1)));
    read_back(&b, &r);
    outputs_screen_set_reading(&r);
    CHECK(rxp_map_set(0u, 3u));
    CHECK(rxp_map_set(1u, 4u));
    /* The board answers: output 0 is a DShot pin now, output 1 a servo's. */
    outbind_init(&b);
    outbind_set_board(&b, OUTBIND_BOARD_PICO_HEADER);
    outbind_set_proto(&b, dshot);
    CHECK(outbind_toggle(&b, idx(0)));
    outbind_set_proto(&b, servo);
    CHECK(outbind_toggle(&b, idx(1)));
    read_back(&b, &r);
    outputs_screen_set_reading(&r);
    CHECK_EQ(rxp_map_get(0u), 0u);              /* taken out, and saved */
    CHECK(rxp_map_get(1u) != 0u);               /* still a servo's PWM */
    /* The same reading again drops nothing more. */
    outputs_screen_set_reading(&r);
    CHECK(rxp_map_get(1u) != 0u);
}

/* The sum of the pixels of a canvas, row by row. */
static uint32_t ink(const gfx_canvas_t *c)
{
    uint32_t sum = 0u;

    for (int y = 0; y < c->height; ++y) {
        for (int x = 0; x < c->width; ++x) {
            sum += (uint32_t)c->pixels[(size_t)y * (size_t)c->stride + (size_t)x];
        }
    }
    return sum;
}

TEST_CASE(the_back_key_closes_the_receiver_list_and_the_cell_tag_says_reverse)
{
    static gfx_color_t px[GUARD_CANVAS_PIXELS(RIG_W, RIG_H)];
    guard_canvas_t g;
    gfx_canvas_t c;
    uint32_t plain = 0u, reversed = 0u;

    pose();
    tap_pin(0);
    CHECK(rx_pick_is_open());
    CHECK(scr()->back());
    CHECK(!rx_pick_is_open());
    CHECK(!scr()->back());                       /* nothing open now */
    /* The cell of a mapped servo output carries its channel, and a reversed
     * one says so: the two cells differ. */
    CHECK(rxp_map_set(0u, 3u));
    guard_canvas_init(&g, &c, px, RIG_W, RIG_H);
    scr()->render(&c, 0);
    CHECK_EQ(guard_canvas_touched(&g), 0u);
    plain = ink(&c);
    CHECK(rxp_map_set(0u, (uint16_t)(3u | LINK_RP_MAP_REVERSE)));
    guard_canvas_init(&g, &c, px, RIG_W, RIG_H);
    scr()->render(&c, 0);
    CHECK_EQ(guard_canvas_touched(&g), 0u);
    reversed = ink(&c);
    CHECK(plain != 0u && reversed != 0u && plain != reversed);
}

/* On a board with fixed outputs the pin has a role name, and an assignment
 * that is not read leaves the generic name. */
TEST_CASE(a_fixed_output_is_named_by_its_role_and_an_unread_binding_by_its_number)
{
    outbind_t b;
    bind_reading_t r;
    const outbind_roles_t *roles = outbind_roles(OUTBIND_BOARD_RBMOD);
    uint8_t servo = 0u;
    char n[8];

    fresh();
    CHECK(roles != NULL);
    for (uint8_t p = 1u; p < OUTBIND_PROTOS; ++p) {
        if (strcmp(outbind_protos()[p].name, "SERVO PWM") == 0) {
            servo = p;
        }
    }
    outbind_init(&b);
    outbind_set_board(&b, OUTBIND_BOARD_RBMOD);
    outbind_set_proto(&b, servo);
    CHECK(outbind_toggle(&b, outbind_index_of(OUTBIND_BOARD_RBMOD,
                                              roles->out[0])));
    read_back(&b, &r);
    outputs_screen_set_reading(&r);
    CHECK_EQ(outputs_screen_read_state(), BIND_READ_OK);
    rxp_out_name(0u, n, sizeof(n));
    CHECK_STR_EQ(n, "J2-4");
    rxp_out_name(0u, n, 0u);                     /* no room: nothing written */
    /* The assignment is not read any more: the screen keeps the last one,
     * and an output is named by its number. */
    r.state = BIND_READ_NONE;
    outputs_screen_set_reading(&r);
    CHECK_EQ(outputs_screen_read_state(), BIND_READ_NONE);
    rxp_out_name(0u, n, sizeof(n));
    CHECK_STR_EQ(n, "OUT01");
}

int main(void)
{
    RUN(a_tap_on_a_servo_pwm_pin_in_the_overview_opens_the_receiver_list);
    RUN(a_channel_in_the_list_maps_the_pins_bank_channel_and_the_cell_follows);
    RUN(a_motor_pwm_pin_keeps_the_card_that_says_to_pick_a_protocol);
    RUN(the_back_key_and_a_new_screen_close_the_list);
    RUN(an_output_is_named_by_the_pin_that_carries_it_once_the_binding_is_read);
    RUN(a_reading_confirms_the_map_by_its_number_alone);
    RUN(a_binding_read_back_that_drives_a_mapped_output_as_dshot_takes_its_entry_out);
    RUN(the_back_key_closes_the_receiver_list_and_the_cell_tag_says_reverse);
    RUN(a_fixed_output_is_named_by_its_role_and_an_unread_binding_by_its_number);
    return test_summary("outputs_screen_rx");
}
