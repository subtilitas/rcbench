/*
 * The display node's LED strip (firmware/node/main/node_strip.c) over a
 * recording fake of its hardware (fake_strip_hw.c): every frame that
 * would go out on IO44 is recorded with its current estimate.
 *
 * The failures this is about: a frame on the wire above the 0.80A cap (a
 * crafted full-white frame, random frames, a frame longer than the strip,
 * any mode, `strip white`), no all-off frame at the start, LIGHT OFF that
 * keeps sending or leaves the strip lit, TEMPERATURE lit without a sensor,
 * `strip white` that does not end, and a hardware failure counted as a
 * frame sent.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "fake_strip_hw.h"
#include "node_light.h"
#include "node_store.h"
#include "node_strip.h"

/** @brief The highest estimate any test of this suite put on the wire. */
static uint32_t s_suite_max_ua;

/** @brief xorshift32's state: a fixed seed, the same frames every run. */
static uint32_t s_rng = 1201u;

/** @brief The next byte of xorshift32. */
static uint8_t next_byte(void)
{
    s_rng ^= s_rng << 13;
    s_rng ^= s_rng >> 17;
    s_rng ^= s_rng << 5;
    return (uint8_t)(s_rng >> 24);
}

/** @brief A fresh start: the fake cleared, node_strip_begin(). */
static void start(void)
{
    if (fake_strip.max_ua > s_suite_max_ua) {
        s_suite_max_ua = fake_strip.max_ua;
    }
    fake_strip_clear();
    (void)node_strip_begin();
}

/** @brief Whether the fake's last frame is all off. */
static bool last_dark(void)
{
    for (size_t i = 0; i < LS_FRAME_BYTES; ++i) {
        if (fake_strip.last[i] != 0u) {
            return false;
        }
    }
    return true;
}

TEST_CASE(the_start_sends_one_all_off_frame)
{
    start();
    CHECK_EQ(fake_strip.inits, 1u);
    CHECK_EQ(fake_strip.sent, 1u);
    CHECK(last_dark());
    CHECK_EQ(fake_strip.last_ua, (uint32_t)LS_N * LS_I_Q_UA);   /* 58,800µA */
    node_strip_stats_t st;
    node_strip_stats(&st);
    CHECK_EQ(st.shows, 1u);
    CHECK_EQ(st.est_ua, 58800u);
    CHECK_EQ(st.cap, LS_CAP_PASS);
    CHECK(st.hw_on);
    node_strip_stats(NULL);   /* no crash */
}

TEST_CASE(a_crafted_full_white_frame_goes_out_capped)
{
    start();
    uint8_t white[LS_FRAME_BYTES];
    memset(white, 0xFF, sizeof white);
    CHECK(node_strip_show(white, LS_N));
    CHECK(fake_strip.last_ua <= LS_CAP_UA);
    CHECK(fake_strip.last_ua >= 780000u);
    CHECK_EQ(fake_strip.last[0], 112u);
    /* The caller's bytes stay as they were: the cap works on a copy. */
    CHECK_EQ(white[0], 0xFFu);
    node_strip_stats_t st;
    node_strip_stats(&st);
    CHECK_EQ(st.cap, LS_CAP_SCALED);
    CHECK_EQ(st.est_ua, fake_strip.last_ua);
}

TEST_CASE(a_frame_longer_than_the_strip_or_none_goes_out_all_off)
{
    start();
    uint8_t big[(LS_N + 1) * LS_BYTES_PER_LED];
    memset(big, 0xFF, sizeof big);
    CHECK(node_strip_show(big, LS_N + 1));
    CHECK(last_dark());
    node_strip_stats_t st;
    node_strip_stats(&st);
    CHECK_EQ(st.cap, LS_CAP_REFUSED);
    CHECK(node_strip_show(NULL, LS_N));
    CHECK(last_dark());
    CHECK_EQ(fake_strip.bad_len, 0u);
}

TEST_CASE(a_short_frame_leaves_the_rest_of_the_strip_off)
{
    start();
    const uint8_t one[3] = { 10, 20, 30 };
    CHECK(node_strip_show(one, 1));
    CHECK_EQ(fake_strip.last[0], 10u);
    CHECK_EQ(fake_strip.last[2], 30u);
    for (size_t i = 3; i < LS_FRAME_BYTES; ++i) {
        CHECK_EQ(fake_strip.last[i], 0u);
    }
}

TEST_CASE(random_frames_never_go_out_above_the_cap)
{
    start();
    uint8_t f[LS_FRAME_BYTES];
    for (int k = 0; k < 200000; ++k) {
        for (size_t i = 0; i < sizeof f; ++i) {
            f[i] = next_byte();
        }
        if (k % 97 == 0) {
            memset(f, 0, sizeof f);
            f[(size_t)k % sizeof f] = 0xFFu;   /* one channel at 255 */
        }
        CHECK(node_strip_show(f, LS_N));
        CHECK(fake_strip.last_ua <= LS_CAP_UA);
        uint8_t again[LS_FRAME_BYTES];
        memcpy(again, fake_strip.last, sizeof again);
        CHECK(ls_check(again, LS_N));
    }
    CHECK(fake_strip.max_ua <= LS_CAP_UA);
}

TEST_CASE(power_sends_the_built_frame_every_tick)
{
    start();
    ls_input_t in = { .power_mw = 3000000, .peak_mw = 6000000 };
    for (uint32_t t = 0; t < 10u * NL_TICK_MS; t += NL_TICK_MS) {
        node_strip_tick(NST_LIGHT_POWER, &in, t);
    }
    CHECK_EQ(fake_strip.sent, 11u);
    ls_frame_t f;
    (void)ls_build(&f, LS_MODE_POWER, &in);
    CHECK_EQ(memcmp(fake_strip.last, f.grb, sizeof f.grb), 0);
    node_strip_stats_t st;
    node_strip_stats(&st);
    CHECK_EQ(st.mode, LS_MODE_POWER);
    CHECK_EQ(st.share, 128);
    in.power_mw = in.peak_mw;               /* share 255: orange at 255 */
    node_strip_tick(NST_LIGHT_POWER, &in, 400u);
    CHECK(fake_strip.last_ua <= LS_CAP_UA);
    CHECK_EQ(fake_strip.last[1], 236u);      /* red 255 scaled to 236 */
    node_strip_stats(&st);
    CHECK_EQ(st.cap, LS_CAP_SCALED);
}

TEST_CASE(temperature_without_a_sensor_sends_dark_frames)
{
    start();
    ls_input_t in = { .temp_x16 = 70 * 16, .temp_ok = false };
    node_strip_tick(NST_LIGHT_TEMP, &in, 0u);
    CHECK_EQ(fake_strip.sent, 2u);
    CHECK(last_dark());
    node_strip_stats_t st;
    node_strip_stats(&st);
    CHECK_EQ(st.share, -1);
    CHECK_EQ(st.mode, LS_MODE_TEMP);
    in.temp_ok = true;
    node_strip_tick(NST_LIGHT_TEMP, &in, 40u);
    CHECK(!last_dark());
    CHECK(fake_strip.last_ua <= LS_CAP_UA);
    node_strip_tick(NST_LIGHT_TEMP, NULL, 80u);  /* no input: dark */
    CHECK(last_dark());
}

TEST_CASE(off_sends_all_off_once_and_then_nothing)
{
    start();
    for (uint32_t t = 0; t < 100u * NL_TICK_MS; t += NL_TICK_MS) {
        node_strip_tick(NST_LIGHT_OFF, NULL, t);
    }
    /* The start's all-off frame is the one: the channel lets go after it. */
    CHECK_EQ(fake_strip.sent, 1u);
    CHECK_EQ(fake_strip.stops, 1u);
    CHECK(!fake_strip.on);
    node_strip_stats_t st;
    node_strip_stats(&st);
    CHECK(!st.hw_on);
    CHECK_EQ(st.share, -1);
    /* POWER takes IO44 again; OFF then sends one all-off frame and stops. */
    ls_input_t in = { .power_mw = 6000000, .peak_mw = 6000000 };
    node_strip_tick(NST_LIGHT_POWER, &in, 5000u);
    CHECK_EQ(fake_strip.inits, 2u);
    CHECK_EQ(fake_strip.sent, 2u);
    CHECK(!last_dark());
    for (uint32_t t = 5040u; t < 9000u; t += NL_TICK_MS) {
        node_strip_tick(NST_LIGHT_OFF, &in, t);
    }
    CHECK_EQ(fake_strip.sent, 3u);
    CHECK(last_dark());
    CHECK_EQ(fake_strip.stops, 2u);
    /* A value out of range is OFF. */
    node_strip_tick(7u, &in, 9040u);
    CHECK_EQ(fake_strip.sent, 3u);
}

TEST_CASE(strip_white_is_capped_and_ends_after_10s_even_across_the_wrap)
{
    start();
    const uint32_t t0 = UINT32_MAX - 4000u;   /* the ms clock wraps inside */
    node_strip_tick(NST_LIGHT_OFF, NULL, t0 - 40u);
    CHECK(!fake_strip.on);
    node_strip_white(t0);
    unsigned frames = 0;
    uint32_t t = t0;
    for (int k = 0; k < (int)(NS_WHITE_MS / NL_TICK_MS); ++k, t += NL_TICK_MS) {
        node_strip_tick(NST_LIGHT_OFF, NULL, t);
        ++frames;
        CHECK_EQ(fake_strip.last[0], 112u);
        CHECK(fake_strip.last_ua <= LS_CAP_UA);
    }
    node_strip_stats_t st;
    node_strip_stats(&st);
    CHECK(st.white);
    CHECK_EQ(frames, 250u);
    CHECK_EQ(fake_strip.sent, 1u + 250u);
    /* 10s on: white ends, OFF sends one all-off frame and lets go. */
    node_strip_tick(NST_LIGHT_OFF, NULL, t);
    CHECK(last_dark());
    CHECK(!fake_strip.on);
    CHECK_EQ(fake_strip.sent, 252u);
    node_strip_stats(&st);
    CHECK(!st.white);
}

TEST_CASE(a_hardware_failure_counts_as_a_fail_and_is_retried)
{
    fake_strip_clear();
    fake_strip.fail_init = true;
    CHECK(!node_strip_begin());
    CHECK_EQ(fake_strip.sent, 0u);
    node_strip_stats_t st;
    node_strip_stats(&st);
    CHECK_EQ(st.fails, 1u);
    CHECK_EQ(st.shows, 0u);
    CHECK(!st.hw_on);
    fake_strip.fail_init = false;
    ls_input_t in = { .power_mw = 0, .peak_mw = 0 };
    node_strip_tick(NST_LIGHT_POWER, &in, 40u);
    CHECK_EQ(fake_strip.inits, 1u);
    CHECK_EQ(fake_strip.sent, 1u);
    fake_strip.fail_send = true;
    node_strip_tick(NST_LIGHT_POWER, &in, 80u);
    node_strip_stats(&st);
    CHECK_EQ(st.fails, 2u);
    CHECK_EQ(st.shows, 1u);
}

TEST_CASE(off_keeps_the_channel_until_an_all_off_frame_went_out)
{
    start();
    ls_input_t in = { .power_mw = 6000000, .peak_mw = 6000000 };
    node_strip_tick(NST_LIGHT_POWER, &in, 0u);
    CHECK(!last_dark());
    fake_strip.fail_send = true;
    for (uint32_t t = 40u; t <= 400u; t += NL_TICK_MS) {
        node_strip_tick(NST_LIGHT_OFF, &in, t);
        CHECK(fake_strip.on);              /* kept for the next try */
        CHECK_EQ(fake_strip.stops, 0u);
    }
    node_strip_stats_t st;
    node_strip_stats(&st);
    CHECK_EQ(st.fails, 10u);               /* one try a tick */
    CHECK(st.hw_on);
    CHECK_EQ(st.share, -1);
    fake_strip.fail_send = false;
    node_strip_tick(NST_LIGHT_OFF, &in, 440u);
    CHECK(last_dark());
    CHECK_EQ(fake_strip.stops, 1u);
    CHECK(!fake_strip.on);
    const unsigned sent = fake_strip.sent;
    node_strip_tick(NST_LIGHT_OFF, &in, 480u);
    CHECK_EQ(fake_strip.sent, sent);       /* then nothing */
}

TEST_CASE(a_failed_start_frame_is_sent_by_off_before_it_lets_go)
{
    /* The channel would not start at boot: the strip may still show the
     * frame from before the reset, so OFF sends all off once it can. */
    fake_strip_clear();
    fake_strip.fail_init = true;
    CHECK(!node_strip_begin());
    node_strip_tick(NST_LIGHT_OFF, NULL, 40u);
    CHECK_EQ(fake_strip.sent, 0u);
    fake_strip.fail_init = false;
    node_strip_tick(NST_LIGHT_OFF, NULL, 80u);
    CHECK_EQ(fake_strip.sent, 1u);
    CHECK(last_dark());
    CHECK(!fake_strip.on);
    CHECK_EQ(fake_strip.stops, 1u);
    /* The channel started but the start frame failed: the same. */
    fake_strip_clear();
    fake_strip.fail_send = true;
    CHECK(!node_strip_begin());
    node_strip_tick(NST_LIGHT_OFF, NULL, 40u);
    CHECK(fake_strip.on);
    CHECK_EQ(fake_strip.stops, 0u);
    fake_strip.fail_send = false;
    node_strip_tick(NST_LIGHT_OFF, NULL, 80u);
    CHECK_EQ(fake_strip.sent, 1u);
    CHECK(!fake_strip.on);
}

TEST_CASE(no_frame_of_this_suite_went_out_above_the_cap)
{
    start();
    CHECK(s_suite_max_ua > 780000u);   /* the suite did reach the cap */
    CHECK(s_suite_max_ua <= LS_CAP_UA);
}

int main(void)
{
    RUN(the_start_sends_one_all_off_frame);
    RUN(a_crafted_full_white_frame_goes_out_capped);
    RUN(a_frame_longer_than_the_strip_or_none_goes_out_all_off);
    RUN(a_short_frame_leaves_the_rest_of_the_strip_off);
    RUN(random_frames_never_go_out_above_the_cap);
    RUN(power_sends_the_built_frame_every_tick);
    RUN(temperature_without_a_sensor_sends_dark_frames);
    RUN(off_sends_all_off_once_and_then_nothing);
    RUN(strip_white_is_capped_and_ends_after_10s_even_across_the_wrap);
    RUN(a_hardware_failure_counts_as_a_fail_and_is_retried);
    RUN(off_keeps_the_channel_until_an_all_off_frame_went_out);
    RUN(a_failed_start_frame_is_sent_by_off_before_it_lets_go);
    RUN(no_frame_of_this_suite_went_out_above_the_cap);
    return test_summary("node_strip");
}
