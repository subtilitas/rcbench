/*
 * The pass-through of a bus receiver to the PWM outputs
 * (shared/outputs/rx_pass.c): a receiver's pulse as the command at the limits
 * of its range, the endpoints, reverse and fan-out; the states WAIT, LIVE,
 * HOLD, FAILSAFE and SILENT and the way back from each, with the silence
 * timeout at its edges across the 32-bit clock's wrap; no pulse while a
 * channel waits, fails safe or is silent, and the pulse on the pass an ARM
 * ends; a channel the frame lacks; the bank's channels a receiver feeds and
 * the commands the CHANNELS page and the SERVO sweep cannot give them.
 *
 * The page's rules (ENABLE and MAP, SAFE and ARMED, refused values) are in
 * test_rx_pass_page.c, the line's stops in test_rx_pass_line.c.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "rx_pass_rig.h"

/* ------------------------------------------------------------------ cases */

TEST_CASE(a_receiver_pulse_is_the_command_across_1000_to_2000us_clamped)
{
    CHECK_EQ(rx_pass_command(0u, false), 0u);
    CHECK_EQ(rx_pass_command(999u, false), 0u);
    CHECK_EQ(rx_pass_command(1000u, false), 0u);
    CHECK_EQ(rx_pass_command(1001u, false), 1u);
    CHECK_EQ(rx_pass_command(1500u, false), 500u);
    CHECK_EQ(rx_pass_command(1999u, false), 999u);
    CHECK_EQ(rx_pass_command(2000u, false), 1000u);
    CHECK_EQ(rx_pass_command(2001u, false), 1000u);
    CHECK_EQ(rx_pass_command(65535u, false), 1000u);
    CHECK_EQ(rx_pass_command(999u, true), 1000u);
    CHECK_EQ(rx_pass_command(1000u, true), 1000u);
    CHECK_EQ(rx_pass_command(1001u, true), 999u);
    CHECK_EQ(rx_pass_command(1500u, true), 500u);
    CHECK_EQ(rx_pass_command(1999u, true), 1u);
    CHECK_EQ(rx_pass_command(2000u, true), 0u);
    CHECK_EQ(rx_pass_command(2001u, true), 0u);
}

TEST_CASE(the_default_endpoints_give_the_receiver_pulse_to_1us)
{
    static const uint16_t sent[] = { 1000u, 1001u, 1234u, 1500u, 1777u, 1999u,
                                     2000u };
    uint16_t us[16];

    running_sbus();
    go_live(1500u);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1500u);
    for (unsigned i = 0u; i < sizeof(sent) / sizeof(sent[0]); ++i) {
        all_us(us, sent[i]);
        sbus_frame(us, false, false);
        for (unsigned k = 0u; k < 4u; ++k) {
            CHECK_EQ(outputs_pulse_us(&g_o, (uint8_t)k), sent[i]);
        }
    }
    /* Outside the range the bank's own endpoints clamp. */
    all_us(us, 900u);
    sbus_frame(us, false, false);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1000u);
    all_us(us, 2100u);
    sbus_frame(us, false, false);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 2000u);
}

TEST_CASE(the_raw_values_at_the_ends_of_the_sbus_range_reach_the_pulse)
{
    static const struct { uint16_t raw; uint16_t pulse; } k_t[] = {
        { 0u, 1000u }, { 172u, 1000u }, { 992u, 1500u }, { 1811u, 2000u },
        { 2047u, 2000u },
    };
    uint8_t b[SBUS_FRAME_BYTES];

    running_sbus();
    go_live(1500u);
    for (unsigned i = 0u; i < sizeof(k_t) / sizeof(k_t[0]); ++i) {
        sbus_frame_t f;

        memset(&f, 0, sizeof(f));
        for (unsigned c = 0u; c < SBUS_CHANNELS; ++c) {
            f.channel[c] = k_t[i].raw;
        }
        CHECK(sbus_encode(&f, b));
        tap_bytes(b, sizeof(b), 120u);
        tick(7u);
        CHECK_EQ(outputs_pulse_us(&g_o, 0u), k_t[i].pulse);
    }
}

TEST_CASE(narrow_endpoints_scale_the_whole_receiver_range)
{
    uint16_t us[16];

    running_sbus();
    CHECK(outputs_set_endpoints(&g_o, 0u, 760u, 860u));
    go_live(1500u);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 810u);
    all_us(us, 1000u);
    sbus_frame(us, false, false);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 760u);
    all_us(us, 2000u);
    sbus_frame(us, false, false);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 860u);
    CHECK_EQ(outputs_pulse_us(&g_o, 1u), 2000u);
}

TEST_CASE(reverse_is_1000_minus_the_command_and_fan_out_feeds_two_outputs)
{
    uint16_t us[16];

    fresh();
    CHECK_EQ(set_map(0u, 2u), 0u);
    CHECK_EQ(set_map(1u, 2u | LINK_RP_MAP_REVERSE), 0u);
    CHECK_EQ(set_map(2u, 1u | LINK_RP_MAP_REVERSE), 0u);
    CHECK_EQ(set_enable(1u), 0u);
    arm();
    all_us(us, 1500u);
    us[0] = 1100u;
    us[1] = 1250u;
    for (unsigned i = 0u; i < RX_PASS_RESUME_FRAMES; ++i) {
        sbus_frame(us, false, false);
    }
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1250u);
    CHECK_EQ(outputs_pulse_us(&g_o, 1u), 1750u);
    CHECK_EQ(outputs_pulse_us(&g_o, 2u), 1900u);
    /* Channel 4 of the bank is the bench's: at its rest. */
    CHECK_EQ(outputs_pulse_us(&g_o, 3u), 1500u);
    CHECK_EQ(reg(LINK_RP_FED), 0x0007u);
    CHECK_EQ(reg(LINK_RP_PULSING), 0x0007u);
}

TEST_CASE(no_pulse_until_the_third_good_frame_and_a_bad_one_restarts_the_count)
{
    uint16_t us[16];

    running_sbus();
    all_us(us, 1800u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_WAIT);
    CHECK_EQ(reg(LINK_RP_STATE), (uint16_t)LINK_RXP_WAIT);
    sbus_frame(us, false, false);
    sbus_frame(us, false, false);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_WAIT);
    CHECK(!outputs_channel_driving(&g_o, 0u));
    CHECK(!outputs_slot_driving(&g_o, 0u));
    CHECK_EQ(reg(LINK_RP_PULSING), 0u);
    /* A frame the receiver lost, in the middle: the count restarts. */
    sbus_frame(us, false, true);
    sbus_frame(us, false, false);
    sbus_frame(us, false, false);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_WAIT);
    CHECK(!outputs_channel_driving(&g_o, 0u));
    sbus_frame(us, false, false);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    CHECK(outputs_channel_driving(&g_o, 0u));
    CHECK(outputs_slot_driving(&g_o, 0u));
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1800u);
    CHECK_EQ(reg(LINK_RP_PULSING), 0x000Fu);
}

TEST_CASE(a_first_frame_with_the_failsafe_flag_is_failsafe_and_gives_no_pulse)
{
    uint16_t us[16];

    running_sbus();
    all_us(us, 1700u);
    sbus_frame(us, true, false);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_FAILSAFE);
    CHECK(!outputs_channel_driving(&g_o, 0u));
    CHECK_EQ(reg(LINK_RP_PULSING), 0u);
    CHECK_EQ(reg(LINK_RP_FRAMES), 0u);
    /* The ARM is untouched, and the way back needs no new one. */
    CHECK(outputs_armed(&g_o));
    sbus_frame(us, false, false);
    sbus_frame(us, false, false);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_FAILSAFE);
    sbus_frame(us, false, false);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1700u);
}

TEST_CASE(the_failsafe_flag_cuts_the_pulse_on_the_frame_not_a_pass_later)
{
    uint16_t us[16];
    uint8_t b[SBUS_FRAME_BYTES];

    running_sbus();
    go_live(1600u);
    CHECK(outputs_channel_driving(&g_o, 2u));
    all_us(us, 1600u);
    /* The last byte of the frame is the call that cuts. */
    const size_t n = sbus_bytes(us, true, false, b);

    tap_bytes(b, n - 1u, 120u);
    CHECK(outputs_channel_driving(&g_o, 2u));
    tap_bytes(&b[n - 1u], 1u, 120u);
    CHECK(!outputs_channel_driving(&g_o, 2u));
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_FAILSAFE);
    tick(1u);
    CHECK_EQ(outputs_actual(&g_o, 2u), OUT_SPAN / 2u);
}

TEST_CASE(a_lost_frame_holds_the_last_value_and_one_good_frame_ends_it)
{
    uint16_t us[16];

    running_sbus();
    go_live(1300u);
    all_us(us, 1900u);
    sbus_frame(us, false, true);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_HOLD);
    CHECK(outputs_channel_driving(&g_o, 0u));
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1300u);
    sbus_frame(us, false, true);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1300u);
    sbus_frame(us, false, false);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1900u);
}

TEST_CASE(a_held_value_outlives_the_banks_command_timeout)
{
    uint16_t us[16];

    running_sbus();
    g_o.timeout_ms = 30u;
    go_live(1300u);
    all_us(us, 1900u);
    for (unsigned i = 0u; i < 10u; ++i) {
        sbus_frame(us, false, true);
    }
    /* 70ms with no new command: without the keepalive the channel would
     * have gone to rest at 30ms. */
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_HOLD);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1300u);
}

TEST_CASE(a_frame_dropped_for_a_wrong_tail_holds_and_is_counted)
{
    uint16_t us[16];
    uint8_t b[SBUS_FRAME_BYTES];

    running_sbus();
    go_live(1400u);
    all_us(us, 1800u);
    const size_t n = sbus_bytes(us, false, false, b);

    b[n - 1u] = 0x55u;
    tap_bytes(b, n, 120u);
    tick(7u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_HOLD);
    CHECK_EQ(reg(LINK_RP_BAD), 1u);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1400u);
    sbus_frame(us, false, false);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1800u);
    CHECK_EQ(reg(LINK_RP_BAD), 1u);
    CHECK_EQ(reg(LINK_RP_FRAMES), 4u);
}

TEST_CASE(a_parity_framing_or_lost_byte_drops_the_frame_it_is_in)
{
    static const uint8_t k_flags[] = { RXU_EV_PARITY, RXU_EV_FRAMING,
                                       RXU_EV_LOST };
    uint16_t us[16];
    uint8_t b[SBUS_FRAME_BYTES];

    running_sbus();
    go_live(1400u);
    all_us(us, 1800u);
    const size_t n = sbus_bytes(us, false, false, b);

    for (unsigned f = 0u; f < sizeof(k_flags); ++f) {
        for (size_t i = 0u; i < n; ++i) {
            tap_byte(b[i], i == 9u ? k_flags[f] : 0u);
            g_us += 120u;
        }
        tick(7u);
        CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_HOLD);
        CHECK_EQ(reg(LINK_RP_BAD), (uint16_t)(f + 1u));
        /* The frame did not complete: the old value stays. */
        CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1400u);
        sbus_frame(us, false, false);
        CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
        CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1800u);
        all_us(us, 1400u);
        sbus_frame(us, false, false);
        CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1400u);
        all_us(us, 1800u);
    }
}

TEST_CASE(a_loss_on_the_line_drops_the_frame_in_progress)
{
    uint16_t us[16];
    uint8_t b[SBUS_FRAME_BYTES];

    running_sbus();
    go_live(1400u);
    all_us(us, 1800u);
    const size_t n = sbus_bytes(us, false, false, b);

    tap_bytes(b, 12u, 120u);
    rx_pass_tap_lost(&g_p);
    tap_bytes(&b[12], n - 12u, 120u);
    tick(7u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_HOLD);
    CHECK_EQ(reg(LINK_RP_BAD), 1u);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1400u);
    rx_pass_tap_lost(NULL);
}

/* The silence timeout at its edge: last good frame at ms T, the state read at
 * T + 99, 100 and 101. */
static void silence_edges(uint32_t start_ms)
{
    uint16_t us[16];

    fresh_at(start_ms);
    map_1_to_4();
    CHECK_EQ(set_enable(1u), 0u);
    arm();
    go_live(1500u);
    all_us(us, 1500u);
    const uint32_t good = g_p.last_good_ms;

    tick((uint32_t)(good + 99u - g_ms));
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    CHECK(outputs_channel_driving(&g_o, 0u));
    tick(1u);
    CHECK_EQ((uint32_t)(g_ms - good), 100u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_SILENT);
    CHECK(!outputs_channel_driving(&g_o, 0u));
    CHECK_EQ(outputs_actual(&g_o, 0u), OUT_SPAN / 2u);
    tick(1u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_SILENT);
}

TEST_CASE(silence_cuts_at_100ms_on_sbus_and_the_clock_may_wrap)
{
    silence_edges(100000u);
    silence_edges(0xFFFFFFFFu - 40u);
    silence_edges(0xFFFFFFFFu - 100u);
    silence_edges(0xFFFFFFFFu - 99u);
    silence_edges(0xFFFFFFFFu - 98u);
    silence_edges(0u);
}

TEST_CASE(silence_cuts_at_100ms_on_sumd_too)
{
    uint16_t us[16];

    fresh();
    g_bus = (uint8_t)RXBUS_SUMD;
    map_1_to_4();
    CHECK_EQ(set_enable(1u), 0u);
    arm();
    all_us(us, 1500u);
    for (unsigned i = 0u; i < RX_PASS_RESUME_FRAMES; ++i) {
        sumd_frame(us, 8u, false);
    }
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    CHECK_EQ(reg(LINK_RP_BUS), (uint16_t)RXBUS_SUMD);
    const uint32_t good = g_p.last_good_ms;

    tick((uint32_t)(good + 99u - g_ms));
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    tick(1u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_SILENT);
    tick(1u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_SILENT);
}

TEST_CASE(frames_that_are_only_lost_ones_end_in_silence_after_100ms)
{
    uint16_t us[16];

    running_sbus();
    go_live(1500u);
    all_us(us, 1500u);
    const uint32_t good = g_p.last_good_ms;

    while ((uint32_t)(g_ms - good) < 93u) {
        sbus_frame(us, false, true);
        CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_HOLD);
    }
    sbus_frame(us, false, true);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_SILENT);
    CHECK(!outputs_channel_driving(&g_o, 0u));
}

TEST_CASE(a_failsafe_frame_stream_is_silent_only_when_the_frames_stop)
{
    uint16_t us[16];

    running_sbus();
    go_live(1500u);
    all_us(us, 1500u);
    for (unsigned i = 0u; i < 30u; ++i) {
        sbus_frame(us, true, false);
    }
    /* 210ms of frames with the flag: the flag, not silence, is the state. */
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_FAILSAFE);
    const uint32_t last = g_p.last_frame_ms;

    tick((uint32_t)(last + 99u - g_ms));
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_FAILSAFE);
    tick(1u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_SILENT);
}

TEST_CASE(after_silence_three_good_frames_bring_the_pulse_back_with_no_new_arm)
{
    uint16_t us[16];

    running_sbus();
    go_live(1500u);
    tick(120u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_SILENT);
    all_us(us, 1650u);
    sbus_frame(us, false, false);
    sbus_frame(us, false, false);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_SILENT);
    CHECK(!outputs_channel_driving(&g_o, 0u));
    sbus_frame(us, false, false);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1650u);
    CHECK(outputs_armed(&g_o));
}

/* Three good frames in a row are three within the silence timeout of each
 * other: frames a full timeout or more apart never bring the pulse back. */
TEST_CASE(frames_spaced_by_the_silence_timeout_or_more_never_resume)
{
    uint16_t us[16];

    all_us(us, 1900u);
    /* Each frame is followed by 7ms of the loop: the spacing is gap + 7ms. */
    for (unsigned spacing = 98u; spacing <= 202u;
         spacing += (spacing < 102u ? 1u : 100u)) {
        const unsigned gap = spacing - 7u;

        running_sbus();
        go_live(1500u);
        tick(120u);
        CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_SILENT);
        for (unsigned i = 0u; i < 6u; ++i) {
            sbus_frame(us, false, false);
            tick(gap);
        }
        CHECK_EQ(rx_pass_state(&g_p) == LINK_RXP_LIVE, spacing < 100u);
        CHECK_EQ(outputs_channel_driving(&g_o, 0u), spacing < 100u);
    }
}

TEST_CASE(a_good_frame_after_a_failsafe_one_counts_from_one)
{
    uint16_t us[16];

    running_sbus();
    go_live(1500u);
    all_us(us, 1500u);
    sbus_frame(us, true, false);
    sbus_frame(us, false, false);
    sbus_frame(us, false, false);
    sbus_frame(us, true, false);
    sbus_frame(us, false, false);
    sbus_frame(us, false, false);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_FAILSAFE);
    sbus_frame(us, false, false);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
}

TEST_CASE(a_sumd_frame_with_fewer_channels_than_mapped_leaves_that_output_off)
{
    uint16_t us[16];

    fresh();
    g_bus = (uint8_t)RXBUS_SUMD;
    CHECK_EQ(set_map(0u, 1u), 0u);
    CHECK_EQ(set_map(1u, 4u), 0u);
    CHECK_EQ(set_map(2u, 6u), 0u);
    CHECK_EQ(set_map(3u, 8u), 0u);
    CHECK_EQ(set_enable(1u), 0u);
    arm();
    all_us(us, 1200u);
    us[3] = 1700u;
    for (unsigned i = 0u; i < RX_PASS_RESUME_FRAMES; ++i) {
        sumd_frame(us, 6u, false);
    }
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    CHECK_EQ(reg(LINK_RP_NCH), 6u);
    CHECK_EQ(reg(LINK_RP_FLAGS) & LINK_RP_F_MISSING, (uint16_t)LINK_RP_F_MISSING);
    CHECK_EQ(reg(LINK_RP_FED), 0x000Fu);
    CHECK_EQ(reg(LINK_RP_PULSING), 0x0007u);
    CHECK(outputs_channel_driving(&g_o, 0u));
    CHECK(outputs_channel_driving(&g_o, 1u));
    CHECK(outputs_channel_driving(&g_o, 2u));
    CHECK(!outputs_channel_driving(&g_o, 3u));
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1200u);
    CHECK_EQ(outputs_pulse_us(&g_o, 1u), 1700u);
    CHECK_EQ(reg(LINK_RP_US + 5u), 1200u);
    CHECK_EQ(reg(LINK_RP_US + 6u), 0u);
    /* The next frame has all 8: the flag ends and the output follows. */
    for (unsigned i = 0u; i < 2u; ++i) {
        sumd_frame(us, 8u, false);
    }
    CHECK_EQ(reg(LINK_RP_FLAGS) & LINK_RP_F_MISSING, 0u);
    CHECK_EQ(reg(LINK_RP_PULSING), 0x000Fu);
    CHECK_EQ(outputs_pulse_us(&g_o, 3u), 1200u);
}

TEST_CASE(the_state_runs_while_the_bank_is_safe_and_an_arm_gives_the_pulse_at_once)
{
    uint16_t us[16];

    fresh();
    map_1_to_4();
    CHECK_EQ(set_enable(1u), 0u);
    all_us(us, 1750u);
    for (unsigned i = 0u; i < RX_PASS_RESUME_FRAMES; ++i) {
        sbus_frame(us, false, false);
    }
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    /* SAFE: no pulse whatever the state. */
    CHECK(!outputs_slot_driving(&g_o, 0u));
    CHECK_EQ(outputs_actual(&g_o, 0u), OUT_SPAN / 2u);
    arm();
    tick(1u);
    CHECK(outputs_slot_driving(&g_o, 0u));
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1750u);
}

TEST_CASE(with_a_slew_the_pulse_ramps_from_rest_after_a_cut)
{
    uint16_t us[16];

    running_sbus();
    CHECK(outputs_set_slew(&g_o, 0u, 1000u));
    go_live(2000u);
    /* The third frame lets the channel go: 7ms at 1000 units a second is 7
     * units from rest. */
    CHECK(outputs_pulse_us(&g_o, 0u) > 1500u);
    CHECK(outputs_pulse_us(&g_o, 0u) < 1520u);
    all_us(us, 2000u);
    for (unsigned i = 0u; i < 80u; ++i) {
        sbus_frame(us, false, false);
    }
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 2000u);
    sbus_frame(us, true, false);
    CHECK_EQ(outputs_actual(&g_o, 0u), OUT_SPAN / 2u);
    for (unsigned i = 0u; i < RX_PASS_RESUME_FRAMES; ++i) {
        sbus_frame(us, false, false);
    }
    CHECK(outputs_pulse_us(&g_o, 0u) < 1520u);
}

TEST_CASE(a_fed_channel_takes_no_command_but_the_receivers)
{
    running_sbus();
    go_live(1500u);
    CHECK(!outputs_set(&g_o, 0u, 900u, g_ms));
    CHECK(!outputs_set(&g_o, 3u, 900u, g_ms));
    CHECK_EQ(outputs_set_role_channels(&g_o, OUT_ROLE_SURFACE, 8u, 1000u, g_ms),
             8u);
    const uint16_t page[16] = { 100u, 100u, 100u, 100u, 100u, 100u, 100u, 100u };

    outputs_channels_apply_n(&g_o, page, 0u, 8u, g_ms);
    tick(1u);
    CHECK_EQ(outputs_command(&g_o, 0u), 500u);
    CHECK_EQ(outputs_command(&g_o, 3u), 500u);
    /* A channel that is not fed still takes them. */
    CHECK(outputs_set(&g_o, 4u, 900u, g_ms));
    CHECK_EQ(outputs_command(&g_o, 4u), 900u);
    /* The one writer of a fed channel. */
    CHECK(outputs_feed(&g_o, 1u, 321u, g_ms));
    CHECK_EQ(outputs_command(&g_o, 1u), 321u);
    CHECK(outputs_feed(&g_o, 1u, 5000u, g_ms));
    CHECK_EQ(outputs_command(&g_o, 1u), OUT_SPAN);
    CHECK(!outputs_feed(&g_o, 4u, 1u, g_ms));
    CHECK(!outputs_feed(&g_o, 16u, 1u, g_ms));
    CHECK(!outputs_feed(NULL, 1u, 1u, g_ms));
}

TEST_CASE(leaving_the_pass_through_puts_the_fed_channels_at_rest_for_the_bench)
{
    running_sbus();
    go_live(1900u);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1900u);
    outputs_arm_roles(&g_o, 0u, g_ms);
    CHECK_EQ(set_enable(0u), 0u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_OFF);
    CHECK_EQ(rx_pass_fed(&g_p), 0u);
    CHECK_EQ(g_o.fed, 0u);
    CHECK_EQ(g_o.muted, 0u);
    CHECK_EQ(outputs_command(&g_o, 0u), OUT_SPAN / 2u);
    CHECK(outputs_set(&g_o, 0u, 800u, g_ms));
    CHECK_EQ(outputs_command(&g_o, 0u), 800u);
}

TEST_CASE(a_frame_does_nothing_while_the_pass_through_is_off)
{
    uint16_t us[16];

    fresh();
    map_1_to_4();
    all_us(us, 1900u);
    for (unsigned i = 0u; i < 5u; ++i) {
        sbus_frame(us, false, false);
    }
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_OFF);
    CHECK_EQ(reg(LINK_RP_FRAMES), 0u);
    CHECK_EQ(g_o.fed, 0u);
    CHECK_EQ(outputs_command(&g_o, 0u), OUT_SPAN / 2u);
}

/* A new configuration of the line is a new source: ENABLE goes to 0 at once
 * with the reason, the outputs have no pulse, and ON again starts the
 * decoder of the bus then held. */
TEST_CASE(a_change_of_the_lines_configuration_clears_enable_and_on_again_takes_the_new_bus)
{
    uint16_t us[16];
    const uint16_t reformat[4] = { (uint16_t)LINK_RX_OP_REFORMAT, 2u, 0u,
                                   (uint16_t)RXBUS_SUMD };
    const uint16_t stop_op[4] = { (uint16_t)LINK_RX_OP_STOP, 3u, 0u, 0u };
    const uint16_t closing[4] = { (uint16_t)LINK_RX_OP_CLOSE, 4u, 0u, 0u };

    running_sbus();
    go_live(1500u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    CHECK(outputs_channel_driving(&g_o, 0u));
    /* A refused write, a write that is no OPEN, CLOSE or REFORMAT and one
     * not at register 0 change nothing. */
    rx_pass_rx_ctl_written(&g_p, 0u, 4u, reformat, LINK_NACK_BAD_VALUE, g_ms);
    rx_pass_rx_ctl_written(&g_p, 0u, 4u, stop_op, 0u, g_ms);
    rx_pass_rx_ctl_written(&g_p, 1u, 3u, &reformat[1], 0u, g_ms);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    /* REFORMAT S.BUS to SUMD, the line still RUN. */
    g_bus = (uint8_t)RXBUS_SUMD;
    rx_pass_rx_ctl_written(&g_p, 0u, 4u, reformat, 0u, g_ms);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK((reg(LINK_RP_FLAGS) & LINK_RP_F_BUS) != 0u);
    CHECK_EQ(reg(LINK_RP_FED), 0u);
    CHECK_EQ(outputs_actual(&g_o, 0u), OUT_SPAN / 2u);
    /* ON again, with the bench SAFE: the decoder of SUMD. */
    outputs_arm_roles(&g_o, 0u, g_ms);
    CHECK_EQ(set_enable(1u), 0u);
    CHECK_EQ(reg(LINK_RP_FLAGS) & LINK_RP_F_BUS, 0u);
    all_us(us, 1650u);
    for (unsigned i = 0u; i < 3u; ++i) {
        sumd_frame(us, 16u, false);
    }
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    arm();
    sumd_frame(us, 16u, false);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1650u);
    /* CLOSE does the same. */
    rx_pass_rx_ctl_written(&g_p, 0u, 4u, closing, 0u, g_ms);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK((reg(LINK_RP_FLAGS) & LINK_RP_F_BUS) != 0u);
    rx_pass_rx_ctl_written(NULL, 0u, 4u, closing, 0u, g_ms);
    rx_pass_rx_ctl_written(&g_p, 0u, 4u, NULL, 0u, g_ms);
}

TEST_CASE(enabling_again_starts_the_counts_and_the_decoder_afresh)
{
    uint16_t us[16];

    running_sbus();
    go_live(1500u);
    all_us(us, 1500u);
    sbus_frame(us, false, true);
    CHECK_EQ(reg(LINK_RP_BAD), 1u);
    CHECK(reg(LINK_RP_FRAMES) >= 3u);
    outputs_arm_roles(&g_o, 0u, g_ms);
    /* Half a frame is in the decoder; ENABLE 1 forgets it. */
    uint8_t half[SBUS_FRAME_BYTES];
    const size_t n = sbus_bytes(us, false, false, half);

    tap_bytes(half, 10u, 120u);
    CHECK_EQ(set_enable(0u), 0u);
    CHECK_EQ(set_enable(1u), 0u);
    CHECK_EQ(reg(LINK_RP_FRAMES), 0u);
    CHECK_EQ(reg(LINK_RP_BAD), 0u);
    CHECK_EQ(reg(LINK_RP_NCH), 0u);
    CHECK_EQ(reg(LINK_RP_AGE_MS), 0xFFFFu);
    CHECK_EQ(reg(LINK_RP_US), 0u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_WAIT);
    tap_bytes(half, n, 120u);
    CHECK_EQ(reg(LINK_RP_FRAMES), 1u);
    CHECK_EQ(reg(LINK_RP_BAD), 0u);
}

TEST_CASE(the_pages_counts_stop_at_their_limits)
{
    uint16_t us[16];

    running_sbus();
    go_live(1500u);
    all_us(us, 1500u);
    g_p.frames = 65535u;
    sbus_frame(us, false, false);
    CHECK_EQ(reg(LINK_RP_FRAMES), 0u);
    g_p.bad = 70000u;
    CHECK_EQ(reg(LINK_RP_BAD), 65535u);
    g_p.bad = 65535u;
    CHECK_EQ(reg(LINK_RP_BAD), 65535u);
    g_p.last_good_ms = g_ms - 65535u;
    CHECK_EQ(reg(LINK_RP_AGE_MS), 65535u);
    g_p.last_good_ms = g_ms - 70000u;
    CHECK_EQ(reg(LINK_RP_AGE_MS), 65535u);
    g_p.last_good_ms = g_ms - 65534u;
    CHECK_EQ(reg(LINK_RP_AGE_MS), 65534u);
    g_p.last_good_ms = g_ms;
    CHECK_EQ(reg(LINK_RP_AGE_MS), 0u);
    g_p.bad = 0xFFFFFFFFu;
    tap_byte(0x00u, RXU_EV_PARITY);
    CHECK_EQ(g_p.bad, 0xFFFFFFFFu);
}

TEST_CASE(the_receivers_channels_read_back_in_microseconds)
{
    uint16_t us[16];
    uint16_t win[LINK_RP_COUNT];

    running_sbus();
    for (unsigned i = 0u; i < 16u; ++i) {
        us[i] = (uint16_t)(1000u + 50u * i);
    }
    for (unsigned i = 0u; i < RX_PASS_RESUME_FRAMES; ++i) {
        sbus_frame(us, false, false);
    }
    rx_pass_read(&g_p, 0u, (uint8_t)LINK_RP_COUNT, win, g_ms);
    for (unsigned i = 0u; i < 16u; ++i) {
        CHECK_EQ(win[LINK_RP_US + i], us[i]);
    }
    CHECK_EQ(win[LINK_RP_STATE], (uint16_t)LINK_RXP_LIVE);
    CHECK_EQ(win[LINK_RP_BUS], (uint16_t)RXBUS_SBUS);
    CHECK_EQ(win[LINK_RP_NCH], 16u);
    CHECK_EQ(win[LINK_RP_ENABLE], 1u);
    CHECK_EQ(win[LINK_RP_FRAMES], 3u);
    CHECK_EQ(win[LINK_RP_BAD], 0u);
    CHECK_EQ(win[LINK_RP_AGE_MS], 7u);
    CHECK_EQ(win[LINK_RP_MAP], 1u);
    CHECK_EQ(win[LINK_RP_MAP + 3u], 4u);
    CHECK_EQ(win[LINK_RP_MAP + 4u], 0u);
    /* Off: no bus, no state, the map kept. */
    outputs_arm_roles(&g_o, 0u, g_ms);
    CHECK_EQ(set_enable(0u), 0u);
    CHECK_EQ(reg(LINK_RP_BUS), 0xFFu);
    CHECK_EQ(reg(LINK_RP_STATE), (uint16_t)LINK_RXP_OFF);
    CHECK_EQ(reg(LINK_RP_MAP), 1u);
    CHECK_EQ(reg(LINK_RP_AGE_MS), 0xFFFFu);
    /* A window past the page reads nothing. */
    uint16_t keep = 0x1234u;

    rx_pass_read(&g_p, (uint8_t)LINK_RP_COUNT, 1u, &keep, g_ms);
    CHECK_EQ(keep, 0x1234u);
    rx_pass_read(NULL, 0u, 1u, &keep, g_ms);
    rx_pass_read(&g_p, 0u, 1u, NULL, g_ms);
    CHECK_EQ(keep, 0x1234u);
}

TEST_CASE(null_arguments_and_a_missing_decoder_change_nothing)
{
    const rxu_ev_t ev = { .stamp_us = 1u, .byte = 0x0Fu, .flags = 0u };

    rx_pass_init(NULL, NULL);
    rx_pass_step(NULL, true, 0u);
    rx_pass_tap(NULL, &ev, 0u);
    CHECK_EQ(rx_pass_state(NULL), LINK_RXP_OFF);
    CHECK_EQ(rx_pass_fed(NULL), 0u);
    CHECK_EQ(rx_pass_pulsing(NULL), 0u);
    fresh();
    rx_pass_tap(&g_p, NULL, 0u);
    rx_pass_tap(&g_p, &ev, 0u);
    CHECK_EQ(reg(LINK_RP_FRAMES), 0u);
    const uint16_t one = 1u;
    const rx_pass_ctx_t c = ctx();

    CHECK_EQ(rx_pass_write(NULL, (uint8_t)LINK_RP_ENABLE, 1u, &one, &c, 0u),
             LINK_NACK_BAD_RANGE);
    CHECK_EQ(rx_pass_write(&g_p, (uint8_t)LINK_RP_ENABLE, 1u, NULL, &c, 0u),
             LINK_NACK_BAD_RANGE);
    CHECK_EQ(rx_pass_write(&g_p, (uint8_t)LINK_RP_ENABLE, 1u, &one, NULL, 0u),
             LINK_NACK_BAD_RANGE);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_OFF);
}

TEST_CASE(a_newly_mapped_channel_is_muted_until_a_new_good_frame_supplies_its_value)
{
    uint16_t us[16];

    fresh();
    CHECK_EQ(set_map(0u, 1u), 0u);
    CHECK_EQ(set_enable(1u), 0u);
    go_live(1100u);
    /* The bench commanded channel 2 full scale before the map reached it. */
    CHECK(outputs_set(&g_o, 1u, OUT_SPAN, g_ms));
    tick(20u);
    CHECK_EQ(set_map(1u, 1u), 0u);
    CHECK_EQ(rx_pass_fed(&g_p) & 0x0002u, 0x0002u);
    CHECK_EQ(rx_pass_pulsing(&g_p) & 0x0002u, 0u);
    CHECK_EQ(rx_pass_pulsing(&g_p) & 0x0001u, 0x0001u);
    CHECK_EQ(outputs_command(&g_o, 1u), OUT_SPAN / 2u);
    arm();
    tick(30u);
    /* No pulse and no stale command before the next good frame. */
    CHECK(!outputs_channel_driving(&g_o, 1u));
    CHECK_EQ(outputs_command(&g_o, 1u), OUT_SPAN / 2u);
    all_us(us, 1100u);
    sbus_frame(us, false, false);
    CHECK_EQ(rx_pass_pulsing(&g_p) & 0x0002u, 0x0002u);
    CHECK_EQ(outputs_command(&g_o, 1u), 100u);
    tick(20u);
    CHECK_EQ(outputs_pulse_us(&g_o, 1u), 1100u);
}

TEST_CASE(a_changed_entry_waits_for_a_frame_and_a_cleared_one_goes_back_to_the_bench)
{
    uint16_t us[16];

    fresh();
    CHECK_EQ(set_map(0u, 1u), 0u);
    CHECK_EQ(set_enable(1u), 0u);
    go_live(1700u);
    CHECK_EQ(set_map(0u, (uint16_t)(1u | LINK_RP_MAP_REVERSE)), 0u);
    CHECK_EQ(rx_pass_pulsing(&g_p), 0u);
    all_us(us, 1700u);
    sbus_frame(us, false, false);
    CHECK_EQ(rx_pass_pulsing(&g_p), 0x0001u);
    CHECK_EQ(outputs_command(&g_o, 0u), 300u);
    CHECK_EQ(set_map(0u, 0u), 0u);
    CHECK_EQ(rx_pass_pulsing(&g_p), 0u);
    CHECK_EQ(rx_pass_fed(&g_p), 0u);
}

int main(void)
{
    RUN(a_receiver_pulse_is_the_command_across_1000_to_2000us_clamped);
    RUN(the_default_endpoints_give_the_receiver_pulse_to_1us);
    RUN(the_raw_values_at_the_ends_of_the_sbus_range_reach_the_pulse);
    RUN(narrow_endpoints_scale_the_whole_receiver_range);
    RUN(reverse_is_1000_minus_the_command_and_fan_out_feeds_two_outputs);
    RUN(no_pulse_until_the_third_good_frame_and_a_bad_one_restarts_the_count);
    RUN(a_first_frame_with_the_failsafe_flag_is_failsafe_and_gives_no_pulse);
    RUN(the_failsafe_flag_cuts_the_pulse_on_the_frame_not_a_pass_later);
    RUN(a_lost_frame_holds_the_last_value_and_one_good_frame_ends_it);
    RUN(a_held_value_outlives_the_banks_command_timeout);
    RUN(a_frame_dropped_for_a_wrong_tail_holds_and_is_counted);
    RUN(a_parity_framing_or_lost_byte_drops_the_frame_it_is_in);
    RUN(a_loss_on_the_line_drops_the_frame_in_progress);
    RUN(silence_cuts_at_100ms_on_sbus_and_the_clock_may_wrap);
    RUN(silence_cuts_at_100ms_on_sumd_too);
    RUN(frames_that_are_only_lost_ones_end_in_silence_after_100ms);
    RUN(a_failsafe_frame_stream_is_silent_only_when_the_frames_stop);
    RUN(after_silence_three_good_frames_bring_the_pulse_back_with_no_new_arm);
    RUN(frames_spaced_by_the_silence_timeout_or_more_never_resume);
    RUN(a_good_frame_after_a_failsafe_one_counts_from_one);
    RUN(a_sumd_frame_with_fewer_channels_than_mapped_leaves_that_output_off);
    RUN(the_state_runs_while_the_bank_is_safe_and_an_arm_gives_the_pulse_at_once);
    RUN(with_a_slew_the_pulse_ramps_from_rest_after_a_cut);
    RUN(a_fed_channel_takes_no_command_but_the_receivers);
    RUN(leaving_the_pass_through_puts_the_fed_channels_at_rest_for_the_bench);
    RUN(a_frame_does_nothing_while_the_pass_through_is_off);
    RUN(a_change_of_the_lines_configuration_clears_enable_and_on_again_takes_the_new_bus);
    RUN(enabling_again_starts_the_counts_and_the_decoder_afresh);
    RUN(the_pages_counts_stop_at_their_limits);
    RUN(a_newly_mapped_channel_is_muted_until_a_new_good_frame_supplies_its_value);
    RUN(a_changed_entry_waits_for_a_frame_and_a_cleared_one_goes_back_to_the_bench);
    RUN(the_receivers_channels_read_back_in_microseconds);
    RUN(null_arguments_and_a_missing_decoder_change_nothing);
    return test_summary("rx_pass");
}
