/*
 * RX_PASS on the PPM (pulse-position modulation) sum signal, bus 7, link
 * 4.58 (shared/outputs/rx_pass.c): the line's bytes are the pin's edges, 2
 * bytes each, decoded by protocols/ppmin on the IOmcu, and the slots command
 * the mapped PWM outputs.
 *
 * The frames come from a generator in this file, written from the signal's
 * shape (a mark and a space per slot, then a long sync space) and not from
 * protocols/ppm.  A frame of n slots is complete at the edge that ends the
 * sync slot's mark, which is the first edge of the frame after it, so a value
 * reaches an output one frame after it was sent.
 *
 * Under test: 4, 8 and 16 channels reach the outputs to 1us, no pulse before
 * 2 frames lock the channel count and 3 good frames follow; both polarities;
 * ENABLE 1 on bus 7 is taken and the other refusals stand; a glitch, a
 * missed edge, a slot out of range, a channel count the lock does not hold
 * and a cut record each drop the frame and none of its values reaches the
 * bank; HOLD keeps the last value and 3 frames are not needed to leave it;
 * silence of 100ms ends the pulse and 3 good frames start it; a channel
 * past the count is missing; a map change while enabled needs SAFE and
 * takes its value from a frame after it; STOP and every other end of the
 * line put the outputs at rest and later edges feed nothing.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "rx_pass_rig.h"

/* The shape of one frame. */
typedef struct {
    unsigned n;           /**< slots, 4 to 16                  */
    uint16_t us[16];      /**< each slot's width, us           */
    unsigned frame_us;    /**< the frame's length, us          */
    unsigned mark_us;     /**< the mark, us                    */
    bool     negative;    /**< the mark is the low level       */
} shape_t;

/* What goes wrong in a frame, at slot @c at. */
typedef enum {
    F_NONE,
    F_SPIKE,      /* a 5us dip in the mark of slot at                    */
    F_MISSED,     /* the rising edge that ends slot at is not seen       */
    F_BAD_SLOT,   /* slot at is 650us                                    */
    F_LONG_SLOT,  /* slot at is 2500us                                   */
    F_EXTRA       /* one slot more than the others                       */
} fault_t;

/* The command a slot of @p us is, with the default endpoints. */
static unsigned cmd_of(unsigned us)
{
    return rx_pass_command((uint16_t)us, false);
}

static shape_t shape(unsigned n, uint16_t us)
{
    shape_t s;

    memset(&s, 0, sizeof(s));
    s.n = n;
    for (unsigned i = 0u; i < n; ++i) {
        s.us[i] = us;
    }
    s.frame_us = 22500u;
    s.mark_us = 300u;
    return s;
}

/* One edge on the wire: the interval since the edge before and the level
 * after it, as the line sends them. */
static void edge(bool level, unsigned delta)
{
    tap_byte((uint8_t)(delta & 0xFFu), 0u);
    tap_byte((uint8_t)(((delta >> 8) & 0x7Fu) | (level ? 0x80u : 0u)), 0u);
    g_us += delta;
}

/* A slot of @p width us: the mark, then the space to the next mark. */
static void slot(const shape_t *s, unsigned width)
{
    edge(s->negative ? true : false, s->mark_us);
    edge(s->negative ? false : true, width - s->mark_us);
}

/* A frame, from the edge that starts its first slot to the edge that starts
 * the first slot of the next one.  @p f is a fault in the frame at slot
 * @p at. */
static void frame_with(const shape_t *s, fault_t f, unsigned at)
{
    unsigned sum = 0u;
    unsigned n = s->n;

    if (f == F_EXTRA) {
        ++n;
    }
    for (unsigned i = 0u; i < n; ++i) {
        unsigned w = i < s->n ? s->us[i] : 1500u;

        if (f == F_BAD_SLOT && i == at) {
            w = 650u;
        } else if (f == F_LONG_SLOT && i == at) {
            w = 2500u;
        }
        sum += w;
        if (f == F_SPIKE && i == at) {
            /* The mark ends early, comes back after 5us and ends again. */
            edge(s->negative ? true : false, 100u);
            edge(s->negative ? false : true, 5u);
            edge(s->negative ? true : false, s->mark_us - 105u);
            edge(s->negative ? false : true, w - s->mark_us);
        } else if (f == F_MISSED && i == at) {
            /* The mark's end is seen, the rising edge that follows is not:
             * the next mark's edge repeats the level. */
            edge(s->negative ? true : false, s->mark_us);
        } else {
            slot(s, w);
        }
    }
    slot(s, s->frame_us - sum);
}

/* A frame, then the rest of its period on the clock. */
static void frame_period(const shape_t *s, fault_t f, unsigned at)
{
    frame_with(s, f, at);
    tick(s->frame_us / 1000u);
}

static void running_ppm(void)
{
    fresh();
    g_bus = (uint8_t)RXBUS_PPM;
    map_1_to_4();
    CHECK_EQ(set_enable(1u), 0u);
    arm();
}

/* Frames of @p s until the state is LIVE; returns the frames sent.  No output
 * drives before the state says so. */
static unsigned until_live(const shape_t *s)
{
    unsigned sent = 0u;

    while (rx_pass_state(&g_p) != LINK_RXP_LIVE && sent < 12u) {
        CHECK(!outputs_channel_driving(&g_o, 0u));
        frame_period(s, F_NONE, 0u);
        ++sent;
    }
    return sent;
}

/* ---------------------------------------------------------------- shapes */

TEST_CASE(channels_4_8_12_and_16_reach_the_outputs_to_1us_after_the_lock_and_3_frames)
{
    static const unsigned k_n[] = { 4u, 8u, 12u, 16u };

    for (unsigned c = 0u; c < sizeof(k_n) / sizeof(k_n[0]); ++c) {
        shape_t s = shape(k_n[c], 1500u);

        s.us[0] = 1100u;
        s.us[1] = 1300u;
        s.us[2] = 1700u;
        s.us[3] = 1950u;
        s.frame_us = k_n[c] > 8u ? 30000u : 22500u;
        running_ppm();
        until_live(&s);
        /* 2 frames with the same count are held back, then 3 are shown. */
        CHECK_EQ(g_p.frames, 3u);
        CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
        CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1100u);
        CHECK_EQ(outputs_pulse_us(&g_o, 1u), 1300u);
        CHECK_EQ(outputs_pulse_us(&g_o, 2u), 1700u);
        CHECK_EQ(outputs_pulse_us(&g_o, 3u), 1950u);
        CHECK_EQ(reg(LINK_RP_NCH), (uint16_t)k_n[c]);
        CHECK_EQ(reg(LINK_RP_BUS), (uint16_t)RXBUS_PPM);
        CHECK_EQ(reg(LINK_RP_US + 3u), 1950u);
        CHECK_EQ(reg(LINK_RP_PULSING), 0x000Fu);
        CHECK_EQ(reg(LINK_RP_BAD), 0u);
        CHECK_EQ(g_p.mem.ppm.dec.st.pending, 1u);
    }
}

TEST_CASE(no_value_reaches_the_bank_before_the_count_is_locked_and_3_good_frames)
{
    shape_t s = shape(8u, 1800u);
    unsigned sent = 0u;

    running_ppm();
    while (rx_pass_state(&g_p) != LINK_RXP_LIVE) {
        /* Not the command, not the pulse, not the register: nothing of the
         * frames that came before LIVE. */
        CHECK(!outputs_channel_driving(&g_o, 0u));
        CHECK(!outputs_slot_driving(&g_o, 0u));
        CHECK_EQ(reg(LINK_RP_PULSING), 0u);
        CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_WAIT);
        frame_period(&s, F_NONE, 0u);
        CHECK(++sent < 12u);
    }
    /* The first frame only finds a sync; the next 2 lock the count and 3
     * shown frames end WAIT: 6 frames on the wire, 5 of them counted. */
    CHECK_EQ(sent, 6u);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1800u);
}

TEST_CASE(a_frame_of_either_polarity_gives_the_same_pulses)
{
    for (unsigned neg = 0u; neg < 2u; ++neg) {
        shape_t s = shape(8u, 1500u);

        s.negative = neg != 0u;
        s.us[0] = 1234u;
        s.us[3] = 1777u;
        running_ppm();
        until_live(&s);
        CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1234u);
        CHECK_EQ(outputs_pulse_us(&g_o, 3u), 1777u);
        CHECK_EQ(g_p.mem.ppm.dec.st.frames, 3u);
    }
}

TEST_CASE(frames_of_18_22_and_40ms_and_marks_of_100_to_500us_decode)
{
    static const unsigned k_len[] = { 18000u, 22500u, 40000u };
    static const unsigned k_mark[] = { 100u, 300u, 500u };

    for (unsigned a = 0u; a < 3u; ++a) {
        for (unsigned b = 0u; b < 3u; ++b) {
            shape_t s = shape(6u, 1500u);

            s.frame_us = k_len[a];
            s.mark_us = k_mark[b];
            s.us[1] = 1642u;
            running_ppm();
            until_live(&s);
            CHECK_EQ(outputs_pulse_us(&g_o, 1u), 1642u);
        }
    }
}

TEST_CASE(a_slot_outside_1000_to_2000us_is_clamped_like_any_receiver_value)
{
    shape_t s = shape(8u, 1500u);

    s.us[0] = 700u;
    s.us[1] = 2300u;
    s.us[2] = 999u;
    s.us[3] = 2001u;
    running_ppm();
    until_live(&s);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1000u);
    CHECK_EQ(outputs_pulse_us(&g_o, 1u), 2000u);
    CHECK_EQ(outputs_pulse_us(&g_o, 2u), 1000u);
    CHECK_EQ(outputs_pulse_us(&g_o, 3u), 2000u);
    /* The register keeps the slot as it was received. */
    CHECK_EQ(reg(LINK_RP_US), 700u);
    CHECK_EQ(reg(LINK_RP_US + 1u), 2300u);
}

TEST_CASE(reverse_and_a_channel_past_the_count_follow_the_same_rules_as_sumd)
{
    shape_t s = shape(4u, 1500u);

    s.us[0] = 1200u;
    fresh();
    g_bus = (uint8_t)RXBUS_PPM;
    CHECK_EQ(set_map(0u, 1u | LINK_RP_MAP_REVERSE), 0u);
    CHECK_EQ(set_map(1u, 6u), 0u);                 /* the frame has 4 */
    CHECK_EQ(set_enable(1u), 0u);
    arm();
    until_live(&s);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1800u);
    CHECK(!outputs_channel_driving(&g_o, 1u));
    CHECK((reg(LINK_RP_FLAGS) & LINK_RP_F_MISSING) != 0u);
    CHECK_EQ(reg(LINK_RP_PULSING), 0x0001u);
}

/* ------------------------------------------------------------ the page */

TEST_CASE(enable_1_is_taken_on_bus_7_and_refused_as_before_elsewhere)
{
    fresh();
    map_1_to_4();
    g_bus = (uint8_t)RXBUS_PPM;
    /* A scale is S.BUS's. */
    CHECK_EQ(set_enable(3u), LINK_NACK_BAD_VALUE);
    g_line = false;
    CHECK_EQ(set_enable(1u), LINK_NACK_BAD_VALUE);
    g_line = true;
    /* The buses the IOmcu does not decode. */
    for (unsigned b = (unsigned)RXBUS_CRSF; b < (unsigned)RXBUS_PPM; ++b) {
        g_bus = (uint8_t)b;
        CHECK_EQ(set_enable(1u), LINK_NACK_BAD_VALUE);
    }
    g_bus = (uint8_t)RXBUS_COUNT;
    CHECK_EQ(set_enable(1u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    g_bus = (uint8_t)RXBUS_PPM;
    CHECK_EQ(set_enable(1u), 0u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    CHECK_EQ(reg(LINK_RP_BUS), (uint16_t)RXBUS_PPM);
    CHECK_EQ(reg(LINK_RP_STATE), (uint16_t)LINK_RXP_WAIT);
    CHECK_EQ(set_enable(0u), 0u);
    CHECK_EQ(reg(LINK_RP_BUS), 0xFFu);
}

TEST_CASE(enable_1_with_the_bank_armed_is_busy_on_bus_7_too)
{
    fresh();
    map_1_to_4();
    g_bus = (uint8_t)RXBUS_PPM;
    arm();
    CHECK_EQ(set_enable(1u), LINK_NACK_BUSY);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_OFF);
}

/* ------------------------------------------------------ dropped frames */

/* Live on 1200us, then one faulty frame of 1900us in every slot, then clean
 * frames of 1400us.  The faulty frame's command must not be on the bank at
 * any edge or pass, the state is HOLD and the count rises; the clean frames
 * end it. */
static void fault_case(fault_t f, unsigned at)
{
    shape_t good = shape(8u, 1200u);
    shape_t bad = shape(8u, 1900u);
    shape_t next = shape(8u, 1400u);
    const unsigned bad_cmd = cmd_of(1900u);

    running_ppm();
    until_live(&good);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1200u);
    CHECK_EQ(reg(LINK_RP_BAD), 0u);
    /* The faulty frame; its last sync is confirmed by the next frame's first
     * edges, so the frames after it carry the values the bank may take. */
    frame_with(&bad, f, at);
    CHECK(outputs_command(&g_o, 0u) != bad_cmd);
    tick(22u);
    frame_with(&next, F_NONE, 0u);
    CHECK(outputs_command(&g_o, 0u) != bad_cmd);
    tick(22u);
    CHECK(outputs_command(&g_o, 0u) != bad_cmd);
    CHECK(reg(LINK_RP_BAD) >= 1u);
    CHECK(outputs_pulse_us(&g_o, 0u) != 1900u);
    CHECK(outputs_pulse_us(&g_o, 0u) == 1200u || outputs_pulse_us(&g_o, 0u) == 1400u);
    /* Clean frames again: LIVE on the new value. */
    for (unsigned i = 0u; i < 3u; ++i) {
        frame_period(&next, F_NONE, 0u);
        CHECK(outputs_command(&g_o, 0u) != bad_cmd);
    }
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1400u);
}

TEST_CASE(a_spike_of_5us_drops_the_frame_and_none_of_its_values_reaches_the_bank)
{
    fault_case(F_SPIKE, 3u);
}

TEST_CASE(a_missed_edge_drops_the_frame_and_none_of_its_values_reaches_the_bank)
{
    fault_case(F_MISSED, 5u);
}

TEST_CASE(a_slot_of_650us_drops_the_frame_and_none_of_its_values_reaches_the_bank)
{
    fault_case(F_BAD_SLOT, 2u);
}

TEST_CASE(a_slot_of_2500us_drops_the_frame_and_none_of_its_values_reaches_the_bank)
{
    fault_case(F_LONG_SLOT, 7u);
}

TEST_CASE(a_frame_with_one_slot_more_than_the_lock_holds_is_dropped)
{
    fault_case(F_EXTRA, 0u);
}

TEST_CASE(a_dropped_frame_is_counted_and_holds_the_last_value_until_the_next_good_one)
{
    shape_t good = shape(8u, 1200u);
    shape_t bad = shape(8u, 1900u);

    running_ppm();
    until_live(&good);
    CHECK_EQ(reg(LINK_RP_BAD), 0u);
    frame_with(&bad, F_SPIKE, 4u);
    /* The spike's own edge drops the frame at once: HOLD, the old value. */
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_HOLD);
    CHECK_EQ(reg(LINK_RP_BAD), 1u);
    tick(22u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_HOLD);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1200u);
    CHECK_EQ(reg(LINK_RP_PULSING), 0x000Fu);
    /* A good frame in HOLD is LIVE at once, not after 3. */
    frame_period(&good, F_NONE, 0u);
    frame_period(&good, F_NONE, 0u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
}

TEST_CASE(a_record_the_line_lost_in_the_middle_of_a_frame_drops_it_and_the_next_frames_lock_again)
{
    shape_t good = shape(8u, 1200u);
    shape_t bad = shape(8u, 1900u);
    shape_t next = shape(8u, 1600u);
    const unsigned bad_cmd = cmd_of(1900u);

    running_ppm();
    until_live(&good);
    /* The first half of a frame, then the loss, then the rest of it. */
    for (unsigned i = 0u; i < 4u; ++i) {
        slot(&bad, bad.us[i]);
    }
    rx_pass_tap_lost(&g_p);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_HOLD);
    for (unsigned i = 4u; i < 8u; ++i) {
        slot(&bad, bad.us[i]);
    }
    slot(&bad, bad.frame_us - 8u * 1900u);
    tick(22u);
    CHECK(outputs_command(&g_o, 0u) != bad_cmd);
    /* The decoder starts again: 2 frames lock, then 3 are good. */
    for (unsigned i = 0u; i < 8u; ++i) {
        frame_period(&next, F_NONE, 0u);
        CHECK(outputs_command(&g_o, 0u) != bad_cmd);
    }
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1600u);
}

TEST_CASE(a_loss_before_the_first_frame_restarts_the_lock_and_the_3_frames)
{
    shape_t s = shape(8u, 1700u);

    running_ppm();
    frame_period(&s, F_NONE, 0u);
    frame_period(&s, F_NONE, 0u);
    rx_pass_tap_lost(&g_p);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_WAIT);
    CHECK_EQ(reg(LINK_RP_BAD), 1u);
    /* 5 frames from here on, as at the start: no pulse sooner. */
    for (unsigned i = 0u; i < 4u; ++i) {
        frame_period(&s, F_NONE, 0u);
        CHECK(!outputs_channel_driving(&g_o, 0u));
    }
    frame_period(&s, F_NONE, 0u);
    frame_period(&s, F_NONE, 0u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
}

TEST_CASE(a_new_channel_count_is_taken_after_3_frames_and_none_of_them_drives_before)
{
    shape_t eight = shape(8u, 1200u);
    shape_t six = shape(6u, 1800u);
    const unsigned six_cmd = cmd_of(1800u);

    running_ppm();
    until_live(&eight);
    /* Frames of 6: dropped while the lock holds 8 (the frame carrying the
     * new count is also the one whose sync is confirmed late). */
    for (unsigned i = 0u; i < 3u; ++i) {
        frame_period(&six, F_NONE, 0u);
        CHECK(outputs_command(&g_o, 0u) != six_cmd);
    }
    CHECK(reg(LINK_RP_BAD) >= 1u);
    frame_period(&six, F_NONE, 0u);
    frame_period(&six, F_NONE, 0u);
    CHECK_EQ(reg(LINK_RP_NCH), 6u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1800u);
}

/* ---------------------------------------------------------- silence */

TEST_CASE(a_silence_of_100ms_without_a_good_frame_is_silent_and_3_good_frames_end_it)
{
    shape_t s = shape(8u, 1300u);

    running_ppm();
    until_live(&s);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    /* The last good frame was taken at the clock of the edge that confirmed
     * it, 22ms ago; 99ms after it the state is unchanged, at 100ms it ends. */
    const uint32_t good_at = g_p.last_good_ms;

    while ((uint32_t)(g_ms + 1u - good_at) < 100u) {
        tick(1u);
        CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
        CHECK(outputs_channel_driving(&g_o, 0u));
    }
    tick(1u);
    CHECK_EQ((uint32_t)(g_ms - good_at), 100u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_SILENT);
    CHECK(!outputs_channel_driving(&g_o, 0u));
    CHECK_EQ(reg(LINK_RP_PULSING), 0u);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1500u);
    /* Frames come back: the first completes the one that was cut, and 3 in
     * a row end SILENT. */
    for (unsigned i = 0u; i < 2u; ++i) {
        frame_period(&s, F_NONE, 0u);
        CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_SILENT);
        CHECK(!outputs_channel_driving(&g_o, 0u));
    }
    frame_period(&s, F_NONE, 0u);
    frame_period(&s, F_NONE, 0u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1300u);
}

TEST_CASE(a_line_that_never_sends_a_frame_is_silent_after_100ms_of_wait)
{
    running_ppm();
    tick(99u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_WAIT);
    tick(1u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_SILENT);
    CHECK(!outputs_channel_driving(&g_o, 0u));
}

TEST_CASE(a_receiver_that_keeps_sending_its_failsafe_positions_is_followed)
{
    /* PPM has no flag: positions held at 1100 are positions like any. */
    shape_t live = shape(8u, 1700u);
    shape_t fs = shape(8u, 1100u);

    running_ppm();
    until_live(&live);
    for (unsigned i = 0u; i < 4u; ++i) {
        frame_period(&fs, F_NONE, 0u);
    }
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1100u);
}

/* ------------------------------------------------------- map and stop */

TEST_CASE(a_map_change_while_enabled_needs_safe_and_its_value_comes_from_a_later_frame)
{
    shape_t s = shape(8u, 1500u);

    s.us[5] = 1850u;
    running_ppm();
    until_live(&s);
    CHECK_EQ(set_map(0u, 6u), LINK_NACK_BUSY);       /* ARMED */
    CHECK_EQ(reg(LINK_RP_MAP), 1u);
    outputs_arm_roles(&g_o, 0u, g_ms);
    CHECK_EQ(set_map(0u, 6u), 0u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    /* The entry takes nothing from the frames before it. */
    CHECK(!outputs_channel_driving(&g_o, 0u) || outputs_pulse_us(&g_o, 0u) == 1500u);
    CHECK_EQ(reg(LINK_RP_PULSING) & 0x0001u, 0u);
    frame_period(&s, F_NONE, 0u);
    CHECK_EQ(reg(LINK_RP_PULSING) & 0x0001u, 1u);
    arm();
    frame_period(&s, F_NONE, 0u);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1850u);
}

TEST_CASE(a_map_entry_past_the_count_of_the_lock_is_missing_not_pulsing)
{
    shape_t s = shape(4u, 1500u);

    running_ppm();
    outputs_arm_roles(&g_o, 0u, g_ms);
    CHECK_EQ(set_map(3u, 9u), 0u);
    arm();
    until_live(&s);
    CHECK((reg(LINK_RP_FLAGS) & LINK_RP_F_MISSING) != 0u);
    CHECK_EQ(reg(LINK_RP_PULSING), 0x0007u);
}

TEST_CASE(the_line_not_running_ends_the_pass_through_and_later_edges_feed_nothing)
{
    shape_t s = shape(8u, 1300u);
    shape_t other = shape(8u, 1900u);

    running_ppm();
    until_live(&s);
    CHECK(outputs_channel_driving(&g_o, 0u));
    g_line = false;                                  /* STOP, ABORT, CLOSE ... */
    tick(1u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_OFF);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK((reg(LINK_RP_FLAGS) & LINK_RP_F_CUT) != 0u);
    CHECK_EQ(g_o.fed, 0u);
    CHECK_EQ(g_o.muted, 0u);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1500u);
    for (unsigned i = 0u; i < 6u; ++i) {
        frame_period(&other, F_NONE, 0u);
    }
    g_line = true;
    tick(5u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_OFF);
    CHECK_EQ(g_o.fed, 0u);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1500u);
    CHECK_EQ(g_p.frames, 3u);
}

TEST_CASE(the_pass_through_that_stopped_reads_the_bus_it_ran_on_only_after_a_new_enable)
{
    shape_t s = shape(8u, 1300u);

    running_ppm();
    until_live(&s);
    g_line = false;
    tick(1u);
    g_line = true;
    CHECK_EQ(set_enable(1u), LINK_NACK_BUSY);        /* the bank is still ARMED */
    outputs_arm_roles(&g_o, 0u, g_ms);
    CHECK_EQ(set_enable(1u), 0u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_WAIT);
    CHECK_EQ(reg(LINK_RP_FRAMES), 0u);
    /* The decoder is fresh: the lock starts again. */
    CHECK_EQ(g_p.mem.ppm.dec.locked_n, 0u);
}

int main(void)
{
    RUN(channels_4_8_12_and_16_reach_the_outputs_to_1us_after_the_lock_and_3_frames);
    RUN(no_value_reaches_the_bank_before_the_count_is_locked_and_3_good_frames);
    RUN(a_frame_of_either_polarity_gives_the_same_pulses);
    RUN(frames_of_18_22_and_40ms_and_marks_of_100_to_500us_decode);
    RUN(a_slot_outside_1000_to_2000us_is_clamped_like_any_receiver_value);
    RUN(reverse_and_a_channel_past_the_count_follow_the_same_rules_as_sumd);
    RUN(enable_1_is_taken_on_bus_7_and_refused_as_before_elsewhere);
    RUN(enable_1_with_the_bank_armed_is_busy_on_bus_7_too);
    RUN(a_spike_of_5us_drops_the_frame_and_none_of_its_values_reaches_the_bank);
    RUN(a_missed_edge_drops_the_frame_and_none_of_its_values_reaches_the_bank);
    RUN(a_slot_of_650us_drops_the_frame_and_none_of_its_values_reaches_the_bank);
    RUN(a_slot_of_2500us_drops_the_frame_and_none_of_its_values_reaches_the_bank);
    RUN(a_frame_with_one_slot_more_than_the_lock_holds_is_dropped);
    RUN(a_dropped_frame_is_counted_and_holds_the_last_value_until_the_next_good_one);
    RUN(a_record_the_line_lost_in_the_middle_of_a_frame_drops_it_and_the_next_frames_lock_again);
    RUN(a_loss_before_the_first_frame_restarts_the_lock_and_the_3_frames);
    RUN(a_new_channel_count_is_taken_after_3_frames_and_none_of_them_drives_before);
    RUN(a_silence_of_100ms_without_a_good_frame_is_silent_and_3_good_frames_end_it);
    RUN(a_line_that_never_sends_a_frame_is_silent_after_100ms_of_wait);
    RUN(a_receiver_that_keeps_sending_its_failsafe_positions_is_followed);
    RUN(a_map_change_while_enabled_needs_safe_and_its_value_comes_from_a_later_frame);
    RUN(a_map_entry_past_the_count_of_the_lock_is_missing_not_pulsing);
    RUN(the_line_not_running_ends_the_pass_through_and_later_edges_feed_nothing);
    RUN(the_pass_through_that_stopped_reads_the_bus_it_ran_on_only_after_a_new_enable);
    return test_summary("rx_pass_ppm");
}
