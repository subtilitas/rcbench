/**
 * @file
 * @brief The RX_PASS page's writes (shared/outputs/rx_pass.c): the windows that
 *         take a write and the ones that do not, every refused value and that a
 *         refusal changes nothing, ENABLE and MAP only while the bank is SAFE,
 *         ENABLE 0 at any time and in the same pass, the line that has to be
 *         open on a bus the IOmcu decodes, the channels that cannot be mapped
 *         (a throttle, a DShot, a bidirectional DShot or a PPM output) and the
 *         ones that become such, and the line stopping, which clears ENABLE.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"
#include "link_pages_rx.h"

#include "rx_pass_rig.h"

/* ------------------------------------------------------------------ cases */

TEST_CASE(only_enable_and_map_take_a_write_and_a_window_past_the_page_is_refused)
{
    const uint16_t v[17] = { 0u };

    fresh();
    CHECK_EQ(wr((uint8_t)LINK_RP_ENABLE, 0u, v), 0u);
    CHECK_EQ(wr((uint8_t)LINK_RP_STATE, 1u, v), LINK_NACK_READ_ONLY);
    CHECK_EQ(wr((uint8_t)LINK_RP_FLAGS, 1u, v), LINK_NACK_READ_ONLY);
    CHECK_EQ(wr((uint8_t)LINK_RP_PULSING, 1u, v), LINK_NACK_READ_ONLY);
    /* A window that starts below ENABLE touches a read only register; MAP
     * is the end of the page. */
    CHECK_EQ(wr((uint8_t)LINK_RP_PULSING, 2u, v), LINK_NACK_READ_ONLY);
    CHECK_EQ(wr((uint8_t)(LINK_RP_COUNT - 1u), 1u, v), 0u);
    CHECK_EQ(wr((uint8_t)(LINK_RP_COUNT - 1u), 2u, v), LINK_NACK_BAD_RANGE);
    CHECK_EQ(wr((uint8_t)LINK_RP_COUNT, 1u, v), LINK_NACK_BAD_RANGE);
    CHECK_EQ(wr(255u, 1u, v), LINK_NACK_BAD_RANGE);
    /* The whole writable window: ENABLE and the 16 MAP registers. */
    CHECK_EQ(wr((uint8_t)LINK_RP_ENABLE, 17u, v), 0u);
    CHECK_EQ(wr((uint8_t)LINK_RP_MAP, 16u, v), 0u);
}

TEST_CASE(a_map_entry_is_a_receiver_channel_1_to_16_and_a_reverse_bit)
{
    fresh();
    for (unsigned c = 1u; c <= 16u; ++c) {
        CHECK_EQ(set_map(0u, (uint16_t)c), 0u);
        CHECK_EQ(reg(LINK_RP_MAP), c);
        CHECK_EQ(set_map(0u, (uint16_t)(c | LINK_RP_MAP_REVERSE)), 0u);
        CHECK_EQ(reg(LINK_RP_MAP), c | LINK_RP_MAP_REVERSE);
    }
    CHECK_EQ(set_map(0u, 0u), 0u);
    CHECK_EQ(set_map(0u, 5u), 0u);
    CHECK_EQ(set_map(0u, 17u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(set_map(0u, 255u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(set_map(0u, LINK_RP_MAP_REVERSE), LINK_NACK_BAD_VALUE);
    CHECK_EQ(set_map(0u, 0x0200u | 1u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(set_map(0u, 0x8000u | 1u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(set_map(0u, 0x0100u | 17u), LINK_NACK_BAD_VALUE);
    /* The refusals left the last map as it was. */
    CHECK_EQ(reg(LINK_RP_MAP), 5u);
    CHECK_EQ(set_enable(2u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(set_enable(0xFFFFu), LINK_NACK_BAD_VALUE);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
}

TEST_CASE(a_write_with_one_bad_value_is_refused_whole)
{
    uint16_t w[17];

    fresh();
    CHECK_EQ(set_map(1u, 3u), 0u);
    w[0] = 0u;
    for (unsigned k = 0u; k < 16u; ++k) {
        w[1u + k] = (uint16_t)(k % 4u == 0u ? 0u : 1u + k % 4u);
    }
    w[1u + 9u] = 17u;
    CHECK_EQ(wr((uint8_t)LINK_RP_ENABLE, 17u, w), LINK_NACK_BAD_VALUE);
    CHECK_EQ(reg(LINK_RP_MAP + 1u), 3u);
    CHECK_EQ(reg(LINK_RP_MAP + 2u), 0u);
    w[1u + 9u] = 2u;
    CHECK_EQ(wr((uint8_t)LINK_RP_ENABLE, 17u, w), 0u);
    CHECK_EQ(reg(LINK_RP_MAP + 2u), 3u);
    CHECK_EQ(reg(LINK_RP_MAP + 9u), 2u);
}

TEST_CASE(a_map_and_enable_in_one_window_start_together)
{
    const uint16_t w[17] = { 1u, 1u, 2u, 3u, 4u };

    fresh();
    CHECK_EQ(wr((uint8_t)LINK_RP_ENABLE, 17u, w), 0u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_WAIT);
    CHECK_EQ(reg(LINK_RP_FED), 0x000Fu);
    CHECK_EQ(g_o.fed, 0x000Fu);
    CHECK_EQ(g_o.muted, 0x000Fu);
}

TEST_CASE(enable_and_a_changed_map_are_taken_only_while_the_bank_is_safe)
{
    fresh();
    map_1_to_4();
    arm();
    CHECK_EQ(set_enable(1u), LINK_NACK_BUSY);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_OFF);
    CHECK_EQ(set_map(0u, 7u), LINK_NACK_BUSY);
    CHECK_EQ(reg(LINK_RP_MAP), 1u);
    /* The map as it stands is taken: nothing changes. */
    CHECK_EQ(set_map(0u, 1u), 0u);
    outputs_arm_roles(&g_o, 0u, g_ms);
    CHECK_EQ(set_enable(1u), 0u);
    arm();
    CHECK_EQ(set_map(0u, 7u), LINK_NACK_BUSY);
    CHECK_EQ(set_map(0u, 1u), 0u);
    CHECK_EQ(set_enable(1u), 0u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_WAIT);
    /* An arm for the throttle alone is an arm: the bank is not SAFE. */
    outputs_arm_roles(&g_o, OUT_ROLE_BIT(OUT_ROLE_THROTTLE), g_ms);
    CHECK_EQ(set_map(0u, 7u), LINK_NACK_BUSY);
}

TEST_CASE(enable_0_is_taken_while_armed_and_acts_in_the_same_pass)
{
    uint16_t us[16];

    running_sbus();
    go_live(1900u);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1900u);
    CHECK_EQ(set_enable(0u), 0u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_OFF);
    CHECK_EQ(g_o.fed, 0u);
    CHECK_EQ(outputs_command(&g_o, 0u), OUT_SPAN / 2u);
    CHECK_EQ(outputs_actual(&g_o, 0u), OUT_SPAN / 2u);
    CHECK(outputs_channel_driving(&g_o, 0u));
    /* A frame after it does nothing. */
    all_us(us, 1100u);
    sbus_frame(us, false, false);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1500u);
    /* ENABLE 0 with a changed map while armed: BUSY, nothing changes. */
    CHECK_EQ(set_enable(1u), LINK_NACK_BUSY);
    outputs_arm_roles(&g_o, 0u, g_ms);
    CHECK_EQ(set_enable(1u), 0u);
    arm();
    uint16_t w[17] = { 0u, 5u, 6u, 7u, 8u };

    CHECK_EQ(wr((uint8_t)LINK_RP_ENABLE, 17u, w), LINK_NACK_BUSY);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_WAIT);
    CHECK_EQ(reg(LINK_RP_MAP), 1u);
    /* The same map with ENABLE 0 is taken. */
    w[1] = 1u;
    w[2] = 2u;
    w[3] = 3u;
    w[4] = 4u;
    CHECK_EQ(wr((uint8_t)LINK_RP_ENABLE, 17u, w), 0u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_OFF);
}

TEST_CASE(enable_1_needs_the_line_open_on_a_bus_the_iomcu_decodes)
{
    fresh();
    map_1_to_4();
    g_line = false;
    CHECK_EQ(set_enable(1u), LINK_NACK_BAD_VALUE);
    g_line = true;
    /* Every bus RX_CTL opens, bus 7 (the PPM edges, LINK_RX_BUS_PPM) too:
     * the IOmcu drives the outputs from S.BUS, SUMD, since 4.58 PPM and
     * since 4.60 CRSF. */
    for (unsigned b = 0u; b <= LINK_RX_BUS_PPM; ++b) {
        const bool decoded = b == (unsigned)RXBUS_SBUS
                             || b == (unsigned)RXBUS_SUMD
                             || b == (unsigned)RXBUS_CRSF
                             || b == (unsigned)RXBUS_PPM;

        g_bus = (uint8_t)b;
        CHECK_EQ(set_enable(1u), decoded ? 0u : LINK_NACK_BAD_VALUE);
        CHECK_EQ(rx_pass_state(&g_p) == LINK_RXP_WAIT, decoded);
        CHECK_EQ(set_enable(0u), 0u);
    }
    g_bus = 0xFFu;
    CHECK_EQ(set_enable(1u), LINK_NACK_BAD_VALUE);
    g_bus = (uint8_t)RXBUS_SUMD;
    CHECK_EQ(set_enable(1u), 0u);
    CHECK_EQ(reg(LINK_RP_BUS), (uint16_t)RXBUS_SUMD);
    /* Enable again while it runs: taken, nothing restarts. */
    CHECK_EQ(set_enable(1u), 0u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_WAIT);
}

TEST_CASE(a_throttle_or_an_esc_or_a_ppm_channel_cannot_be_mapped)
{
    out_slot_t s;

    fresh();
    CHECK(outputs_set_role(&g_o, 0u, OUT_ROLE_THROTTLE));
    CHECK_EQ(set_map(0u, 1u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(set_map(1u, 1u), 0u);
    CHECK(outputs_set_role(&g_o, 0u, OUT_ROLE_SURFACE));
    CHECK_EQ(set_map(0u, 1u), 0u);
    /* A channel an ESC's slot renders, plain and bidirectional. */
    s = (out_slot_t){ .driver = OUT_DRIVER_DSHOT, .first_channel = 4u,
                      .channels = 1u, .pin = 6u, .rate_hz = 300u };
    CHECK(outputs_configure(&g_o, 4u, &s));
    CHECK_EQ(set_map(4u, 1u), LINK_NACK_BAD_VALUE);
    s.driver = OUT_DRIVER_DSHOT_BIDIR;
    s.first_channel = 5u;
    s.pin = 7u;
    CHECK(outputs_configure(&g_o, 5u, &s));
    CHECK_EQ(set_map(5u, 1u), LINK_NACK_BAD_VALUE);
    /* A PPM slot's channels. */
    s = (out_slot_t){ .driver = OUT_DRIVER_PPM, .first_channel = 8u,
                      .channels = 3u, .pin = 9u, .rate_hz = 50u };
    CHECK(outputs_configure(&g_o, 8u, &s));
    CHECK_EQ(set_map(8u, 1u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(set_map(10u, 1u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(set_map(11u, 1u), 0u);
    /* A channel no slot renders is taken; the first of a range is the edge. */
    CHECK_EQ(set_map(7u, 1u), 0u);
    CHECK_EQ(set_map(6u, 1u), 0u);
    CHECK_EQ(set_map(15u, 1u), 0u);
}

TEST_CASE(a_channel_that_becomes_a_throttle_goes_back_to_the_bench_in_the_next_pass)
{
    running_sbus();
    go_live(1800u);
    CHECK_EQ(reg(LINK_RP_FED), 0x000Fu);
    CHECK(outputs_set_role(&g_o, 1u, OUT_ROLE_THROTTLE));
    tick(1u);
    CHECK_EQ(reg(LINK_RP_FED), 0x000Du);
    CHECK_EQ(reg(LINK_RP_MAP + 1u), 0u);
    CHECK_EQ(reg(LINK_RP_FLAGS) & LINK_RP_F_DROPPED, (uint16_t)LINK_RP_F_DROPPED);
    CHECK_EQ(g_o.fed & 2u, 0u);
    /* The throttle is at its rest, 0, and the bench commands it again. */
    CHECK_EQ(outputs_command(&g_o, 1u), 0u);
    CHECK(outputs_set(&g_o, 1u, 300u, g_ms));
    /* The others go on. */
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1800u);
}

TEST_CASE(a_channel_a_dshot_or_ppm_slot_takes_over_goes_back_to_the_bench)
{
    out_slot_t s;

    running_sbus();
    go_live(1800u);
    /* Slot 0 leaves its PWM pin and renders channel 0 as DShot. */
    s = (out_slot_t){ .driver = OUT_DRIVER_NONE };
    CHECK(outputs_configure(&g_o, 0u, &s));
    s = (out_slot_t){ .driver = OUT_DRIVER_DSHOT, .first_channel = 0u,
                      .channels = 1u, .pin = 2u, .rate_hz = 300u };
    CHECK(outputs_configure(&g_o, 0u, &s));
    tick(1u);
    CHECK_EQ(reg(LINK_RP_FED), 0x000Eu);
    CHECK_EQ(outputs_command(&g_o, 0u), OUT_SPAN / 2u);
    CHECK_EQ(reg(LINK_RP_FLAGS) & LINK_RP_F_DROPPED, (uint16_t)LINK_RP_F_DROPPED);
    /* Slots 1 and 2 give way to one PPM slot over channels 1 and 2. */
    s = (out_slot_t){ .driver = OUT_DRIVER_NONE };
    CHECK(outputs_configure(&g_o, 1u, &s));
    CHECK(outputs_configure(&g_o, 2u, &s));
    s = (out_slot_t){ .driver = OUT_DRIVER_PPM, .first_channel = 1u,
                      .channels = 2u, .pin = 4u, .rate_hz = 50u };
    CHECK(outputs_configure(&g_o, 1u, &s));
    tick(1u);
    CHECK_EQ(reg(LINK_RP_FED), 0x0008u);
    /* Enabling again keeps the flag off: a new run starts clean. */
    outputs_arm_roles(&g_o, 0u, g_ms);
    CHECK_EQ(set_enable(0u), 0u);
    CHECK_EQ(set_enable(1u), 0u);
    CHECK_EQ(reg(LINK_RP_FLAGS), 0u);
}

TEST_CASE(a_line_that_stops_clears_enable_and_the_way_back_is_a_new_write)
{
    uint16_t us[16];

    running_sbus();
    go_live(1900u);
    g_line = false;
    tick(1u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_OFF);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK_EQ(reg(LINK_RP_FLAGS) & LINK_RP_F_CUT, (uint16_t)LINK_RP_F_CUT);
    CHECK_EQ(g_o.fed, 0u);
    CHECK_EQ(outputs_actual(&g_o, 0u), OUT_SPAN / 2u);
    CHECK_EQ(outputs_command(&g_o, 0u), OUT_SPAN / 2u);
    /* The line comes back: the pass-through does not. */
    g_line = true;
    all_us(us, 1900u);
    for (unsigned i = 0u; i < 5u; ++i) {
        sbus_frame(us, false, false);
    }
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_OFF);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1500u);
    outputs_arm_roles(&g_o, 0u, g_ms);
    CHECK_EQ(set_enable(1u), 0u);
    CHECK_EQ(reg(LINK_RP_FLAGS), 0u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_WAIT);
}

TEST_CASE(a_stop_of_the_line_leaves_a_map_the_bench_set_while_off)
{
    fresh();
    map_1_to_4();
    g_line = false;
    tick(1u);
    CHECK_EQ(reg(LINK_RP_MAP + 3u), 4u);
    CHECK_EQ(reg(LINK_RP_FLAGS), 0u);
    CHECK_EQ(g_o.fed, 0u);
}

int main(void)
{
    RUN(only_enable_and_map_take_a_write_and_a_window_past_the_page_is_refused);
    RUN(a_map_entry_is_a_receiver_channel_1_to_16_and_a_reverse_bit);
    RUN(a_write_with_one_bad_value_is_refused_whole);
    RUN(a_map_and_enable_in_one_window_start_together);
    RUN(enable_and_a_changed_map_are_taken_only_while_the_bank_is_safe);
    RUN(enable_0_is_taken_while_armed_and_acts_in_the_same_pass);
    RUN(enable_1_needs_the_line_open_on_a_bus_the_iomcu_decodes);
    RUN(a_throttle_or_an_esc_or_a_ppm_channel_cannot_be_mapped);
    RUN(a_channel_that_becomes_a_throttle_goes_back_to_the_bench_in_the_next_pass);
    RUN(a_channel_a_dshot_or_ppm_slot_takes_over_goes_back_to_the_bench);
    RUN(a_line_that_stops_clears_enable_and_the_way_back_is_a_new_write);
    RUN(a_stop_of_the_line_leaves_a_map_the_bench_set_while_off);
    return test_summary("rx_pass_page");
}
