/**
 * @file
 * @brief The S.BUS scale of the pass-through (link 4.56): the IOmcu's page
 *         (shared/outputs/rx_pass.c) decodes in the scale ENABLE bits 1 to 2
 *         name and reads it back; the panel's end (shared/bench/rx_pass_link.c)
 *         takes the scale shown on RECEIVER, writes it only to an IOmcu of 4.56
 *         or later, compares the read-back with the ask, and ends the ask when
 *         either changes.
 *
 * Under test, the IOmcu: every scale decodes a transmitter's counts to the
 * pulses of protocols/sbus; ENABLE reads back as written; the refusals (a
 * scale of 3, a scale without ON, a scale with SUMD, a bit above) change
 * nothing; another scale while enabled is an ON again (WAIT, no pulse, SAFE
 * only), the same scale is not; frames counted in the old scale feed no pulse
 * after the change.
 *
 * Under test, the panel: the scale reaches ENABLE for each scale; an IOmcu of
 * 4.55 is sent ENABLE 1 and is flagged `scale_old`; a change of the scale
 * ends the ask at once (reason RXP_R_SCALE) and ENABLE 0 goes first; an IOmcu
 * that runs another scale than the ask ends it and ARM is not let through; a
 * SUMD ask has no scale to change.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_rx.h"
#include "link_version.h"
#include "link_window.h"
#include "rx_pass_link.h"
#include "rx_pass_told.h"
#include "rx_pass_rig.h"

/** @brief ENABLE as a panel of 4.56 writes it. */
static uint16_t en(unsigned scale)
{
    return (uint16_t)(LINK_RP_EN_ON | (scale << LINK_RP_EN_SCALE_SHIFT));
}

/** @brief A frame of @p us on every channel, counted in @p scale. */
static void frame_in(unsigned scale, uint16_t us)
{
    sbus_frame_t f;
    uint8_t b[SBUS_FRAME_BYTES];

    memset(&f, 0, sizeof(f));
    for (unsigned i = 0u; i < SBUS_CHANNELS; ++i) {
        f.channel[i] = sbus_from_us((sbus_scale_t)scale, us);
    }
    CHECK(sbus_encode(&f, b));
    tap_bytes(b, sizeof(b), 120u);
    tick(7u);
}

/** @brief Three frames: LIVE. */
static void live_in(unsigned scale, uint16_t us)
{
    for (unsigned i = 0u; i < RX_PASS_RESUME_FRAMES; ++i) {
        frame_in(scale, us);
    }
}

/** @brief The bank SAFE again. */
static void disarm(void)
{
    outputs_arm_roles(&g_o, 0u, g_ms);
}

/* ----------------------------------------------------------- the IOmcu */

TEST_CASE(enable_reads_back_as_written_for_each_scale_and_off_reads_0)
{
    fresh();
    map_1_to_4();
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    for (unsigned sc = 0u; sc < (unsigned)SBUS_SCALE_COUNT; ++sc) {
        CHECK_EQ(set_enable(0u), 0u);
        CHECK_EQ(set_enable(en(sc)), 0u);
        CHECK_EQ(reg(LINK_RP_ENABLE), en(sc));
        CHECK_EQ(g_p.scale, sc);
        CHECK_EQ(set_enable(0u), 0u);
        CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
        CHECK_EQ(g_p.scale, 0u);
    }
    CHECK_EQ(en(0u), 1u);
    CHECK_EQ(en(1u), 3u);
    CHECK_EQ(en(2u), 5u);
}

TEST_CASE(each_scale_turns_a_transmitters_counts_into_the_pulses_of_its_table)
{
    /* A transmitter at 988, 1500 and 2012us: the pulse out is the pulse
     * sent to 1us in every scale, as the count the scale gives it. */
    static const uint16_t sent[] = { 1000u, 1500u, 2000u };

    for (unsigned sc = 0u; sc < (unsigned)SBUS_SCALE_COUNT; ++sc) {
        fresh();
        map_1_to_4();
        CHECK_EQ(set_enable(en(sc)), 0u);
        arm();
        for (unsigned i = 0u; i < sizeof(sent) / sizeof(sent[0]); ++i) {
            live_in(sc, sent[i]);
            CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
            CHECK_EQ(outputs_pulse_us(&g_o, 0u), sent[i]);
        }
    }
}

TEST_CASE(a_count_read_in_the_wrong_scale_is_the_error_the_scales_differ_by)
{
    /* Raw 992 is 1500us in FRSKY and 1480us in FUTABA: the page decodes the
     * scale it was told, not the one the frame was counted in. */
    sbus_frame_t f;
    uint8_t b[SBUS_FRAME_BYTES];

    memset(&f, 0, sizeof(f));
    for (unsigned i = 0u; i < SBUS_CHANNELS; ++i) {
        f.channel[i] = 992u;
    }
    CHECK(sbus_encode(&f, b));
    for (unsigned sc = 0u; sc < (unsigned)SBUS_SCALE_COUNT; ++sc) {
        fresh();
        map_1_to_4();
        CHECK_EQ(set_enable(en(sc)), 0u);
        for (unsigned i = 0u; i < 3u; ++i) {
            tap_bytes(b, sizeof(b), 120u);
            tick(7u);
        }
        CHECK_EQ(outputs_command(&g_o, 0u) + 1000u,
                 sbus_to_us((sbus_scale_t)sc, 992u));
    }
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FUTABA, 992u), 1480u);
}

TEST_CASE(a_value_the_page_does_not_have_is_refused_and_changes_nothing)
{
    fresh();
    map_1_to_4();
    CHECK_EQ(set_enable(en(1u)), 0u);
    live_in(1u, 1500u);
    /* A scale of 3, a scale with ON clear, and a bit above the scale. */
    static const uint16_t bad[] = { 0x0007u, 0x0006u, 0x0002u, 0x0004u,
                                    0x0008u, 0x0009u, 0x0011u, 0x8001u,
                                    0xFFFFu };
    for (unsigned i = 0u; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        CHECK_EQ(set_enable(bad[i]), LINK_NACK_BAD_VALUE);
        CHECK_EQ(reg(LINK_RP_ENABLE), en(1u));
        CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
        CHECK_EQ(reg(LINK_RP_FRAMES), 3u);
    }
}

TEST_CASE(a_scale_other_than_futaba_is_refused_with_sumd)
{
    fresh();
    map_1_to_4();
    g_bus = (uint8_t)RXBUS_SUMD;
    CHECK_EQ(set_enable(en(1u)), LINK_NACK_BAD_VALUE);
    CHECK_EQ(set_enable(en(2u)), LINK_NACK_BAD_VALUE);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK_EQ(set_enable(en(0u)), 0u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    CHECK_EQ(reg(LINK_RP_BUS), (uint16_t)RXBUS_SUMD);
}

TEST_CASE(the_same_scale_written_again_is_taken_and_restarts_nothing)
{
    fresh();
    map_1_to_4();
    CHECK_EQ(set_enable(en(2u)), 0u);
    arm();
    live_in(2u, 1700u);
    CHECK_EQ(reg(LINK_RP_FRAMES), 3u);
    CHECK_EQ(set_enable(en(2u)), 0u);
    CHECK_EQ(reg(LINK_RP_FRAMES), 3u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1700u);
}

TEST_CASE(another_scale_while_enabled_is_an_on_again_with_no_pulse_before_3_frames)
{
    fresh();
    map_1_to_4();
    CHECK_EQ(set_enable(en(0u)), 0u);
    arm();
    live_in(0u, 1700u);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1700u);
    /* ARMED: BUSY, the scale and the pulse stay. */
    CHECK_EQ(set_enable(en(1u)), LINK_NACK_BUSY);
    CHECK_EQ(reg(LINK_RP_ENABLE), en(0u));
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1700u);
    disarm();
    CHECK_EQ(set_enable(en(1u)), 0u);
    CHECK_EQ(reg(LINK_RP_ENABLE), en(1u));
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_WAIT);
    CHECK_EQ(reg(LINK_RP_FRAMES), 0u);
    CHECK_EQ(reg(LINK_RP_PULSING), 0u);
    CHECK_EQ(reg(LINK_RP_FED), 0x000Fu);
    arm();
    /* Frames counted in the old scale, read in the new one, are WAIT: no
     * pulse reaches the bank before 3 good frames. */
    frame_in(0u, 1700u);
    frame_in(0u, 1700u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_WAIT);
    CHECK(!outputs_channel_driving(&g_o, 0u));
    frame_in(1u, 1700u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1700u);
}

TEST_CASE(a_scale_change_and_off_in_a_row_leave_the_bank_at_rest)
{
    fresh();
    map_1_to_4();
    CHECK_EQ(set_enable(en(2u)), 0u);
    arm();
    live_in(2u, 1900u);
    CHECK_EQ(set_enable(0u), 0u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK_EQ(g_o.fed, 0u);
    CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1500u);
    CHECK_EQ(g_p.scale, 0u);
}

/* ------------------------------------------------------------ the panel */

static rx_pass_link_t g_l;
static bool g_safe;
static bool g_hw_line;
static bool g_old;              /* the IOmcu is 4.55: ENABLE above 1 is refused */
static unsigned g_en_writes;    /* ENABLE writes that reached the page */
static uint16_t g_en_last;      /* the last ENABLE value written */
static unsigned g_lose_en_ack;  /* ENABLE 1 writes applied, answer lost */
static bool g_reads_dead;       /* reads go unanswered (set by a lost answer) */
static uint16_t g_map[LINK_RP_CHANNELS];

static uint32_t stops_stub(void)
{
    return 0u;
}

static int xchg(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    (void)ctx;
    if (!link_window_ok(x->off, x->n)) {
        return RX_LINK_NO_ANSWER;
    }
    if (x->page != LINK_PAGE_RX_PASS) {
        return (int)LINK_NACK_BAD_PAGE;
    }
    if (x->write) {
        if (x->off == (uint8_t)LINK_RP_ENABLE) {
            if (g_old && x->regs[0] > 1u) {
                return (int)LINK_NACK_BAD_VALUE;
            }
            ++g_en_writes;
            g_en_last = x->regs[0];
            if (x->regs[0] != 0u && g_lose_en_ack != 0u) {
                --g_lose_en_ack;
                g_reads_dead = true;
                (void)wr(x->off, x->n, x->regs);
                return RX_LINK_NO_ANSWER;
            }
        }
        return (int)wr(x->off, x->n, x->regs);
    }
    if (g_reads_dead) {
        return RX_LINK_NO_ANSWER;
    }
    rx_pass_read(&g_p, x->off, x->n, regs, g_ms);
    return RX_LINK_ACK;
}

static void fresh_panel(unsigned minor)
{
    fresh();
    memset(g_map, 0, sizeof(g_map));
    for (unsigned k = 0u; k < LINK_RP_CHANNELS; ++k) {
        g_map[k] = (uint16_t)(k + 1u);
    }
    g_safe = true;
    g_hw_line = true;
    g_old = minor < LINK_MINOR_SBUS_SCALE;
    g_en_writes = 0u;
    g_en_last = 0xFFFFu;
    g_lose_en_ack = 0u;
    g_reads_dead = false;
    rx_pass_link_init(&g_l);
    rx_pass_told(&g_l);
    rx_pass_link_set_stop_source(&g_l, stops_stub);
    rx_pass_link_came_up(&g_l, (uint16_t)minor, LINK_CAP_RECEIVER);
}

static void run(unsigned n)
{
    for (unsigned i = 0u; i < n; ++i) {
        g_line = g_hw_line;
        tick(1u);
        if (g_ms % 5u == 0u) {
            (void)rx_pass_link_urgent(&g_l, g_ms, xchg, NULL);
            (void)rx_pass_link_service(&g_l, g_ms, g_safe, g_hw_line, xchg,
                                       NULL);
        }
    }
}

static void on(unsigned scale, uint8_t bus)
{
    rx_pass_link_set_scale(&g_l, scale);
    rx_pass_link_ask(&g_l, 1u, 1u, bus, g_map, false, g_ms);
}

static rx_pass_feed_t feed(void)
{
    rx_pass_feed_t f;

    rx_pass_link_feed(&g_l, &f);
    return f;
}

TEST_CASE(on_writes_the_scale_in_enable_and_the_iomcu_runs_it)
{
    for (unsigned sc = 0u; sc < (unsigned)SBUS_SCALE_COUNT; ++sc) {
        fresh_panel(LINK_PROTOCOL_MINOR);
        on(sc, (uint8_t)RXBUS_SBUS);
        run(100u);
        CHECK_EQ(g_en_writes, 1u);
        CHECK_EQ(g_en_last, en(sc));
        CHECK_EQ(g_p.scale, sc);
        CHECK_EQ(reg(LINK_RP_ENABLE), en(sc));
        CHECK(feed().enabled);
        CHECK(!feed().scale_old);
        CHECK(rx_pass_link_arm_ok(&g_l));
    }
}

TEST_CASE(a_receiver_in_each_scale_reaches_the_outputs_in_that_scale_end_to_end)
{
    for (unsigned sc = 0u; sc < (unsigned)SBUS_SCALE_COUNT; ++sc) {
        fresh_panel(LINK_PROTOCOL_MINOR);
        on(sc, (uint8_t)RXBUS_SBUS);
        run(100u);
        arm();
        live_in(sc, 1800u);
        CHECK_EQ(outputs_pulse_us(&g_o, 0u), 1800u);
    }
}

TEST_CASE(an_iomcu_of_4_55_is_sent_enable_1_and_the_screen_is_warned)
{
    for (unsigned sc = 0u; sc < (unsigned)SBUS_SCALE_COUNT; ++sc) {
        fresh_panel(LINK_MINOR_RX_PASS);
        CHECK(!feed().scale_old);
        on(sc, (uint8_t)RXBUS_SBUS);
        run(100u);
        /* Never a scale bit: an older page refuses ENABLE above 1. */
        CHECK_EQ(g_en_writes, 1u);
        CHECK_EQ(g_en_last, 1u);
        CHECK(feed().enabled);
        CHECK(feed().want_on);
        CHECK_EQ(g_p.scale, 0u);
        CHECK_EQ(feed().scale_old, sc != 0u);
        /* There is no scale to compare: the ask runs, in FUTABA. */
        CHECK(rx_pass_link_arm_ok(&g_l));
        /* A change of the setting does not end an ask the IOmcu cannot
         * follow. */
        rx_pass_link_set_scale(&g_l, (sc + 1u) % (unsigned)SBUS_SCALE_COUNT);
        run(20u);
        CHECK(feed().want_on);
    }
}

TEST_CASE(the_warning_shows_without_an_ask_and_goes_with_futaba)
{
    fresh_panel(LINK_MINOR_RX_PASS);
    rx_pass_link_set_scale(&g_l, 1u);
    CHECK(feed().scale_old);
    rx_pass_link_set_scale(&g_l, 0u);
    CHECK(!feed().scale_old);
    /* An IOmcu without the page has nothing to warn about. */
    rx_pass_link_init(&g_l);
    rx_pass_told(&g_l);
    rx_pass_link_came_up(&g_l, LINK_MINOR_RX, LINK_CAP_RECEIVER);
    rx_pass_link_set_scale(&g_l, 2u);
    CHECK(!feed().scale_old);
    /* A value past the table is FUTABA. */
    rx_pass_link_came_up(&g_l, LINK_MINOR_RX_PASS, LINK_CAP_RECEIVER);
    rx_pass_link_set_scale(&g_l, 3u);
    CHECK(!feed().scale_old);
    rx_pass_link_set_scale(&g_l, 255u);
    CHECK(!feed().scale_old);
    rx_pass_link_set_scale(NULL, 1u);
}

TEST_CASE(a_change_of_the_scale_ends_the_ask_and_enable_0_goes_first)
{
    fresh_panel(LINK_PROTOCOL_MINOR);
    on(1u, (uint8_t)RXBUS_SBUS);
    run(100u);
    arm();
    live_in(1u, 1600u);
    CHECK(rx_pass_link_arm_ok(&g_l));
    /* The setting changes: no ARM goes through from this call on. */
    rx_pass_link_set_scale(&g_l, 2u);
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, RXP_R_SCALE);
    CHECK(!rx_pass_link_arm_ok(&g_l));
    CHECK(rx_pass_link_servo_block(&g_l));
    /* ENABLE 0 is the first exchange of the next pass. */
    CHECK_EQ(rx_pass_link_urgent(&g_l, g_ms + 5u, xchg, NULL), 1u);
    CHECK_EQ(g_en_last, 0u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK_EQ(g_o.fed, 0u);
    run(250u);
    CHECK(!feed().enabled);
    CHECK_EQ(feed().reason, RXP_R_SCALE);
    /* The way back is a tap, with the scale held now. */
    disarm();
    on(2u, (uint8_t)RXBUS_SBUS);
    run(100u);
    CHECK_EQ(reg(LINK_RP_ENABLE), en(2u));
    CHECK(feed().want_on);
}

TEST_CASE(a_change_before_enable_1_is_sent_sends_none)
{
    fresh_panel(LINK_PROTOCOL_MINOR);
    g_hw_line = false;
    on(1u, (uint8_t)RXBUS_SBUS);
    run(100u);
    rx_pass_link_set_scale(&g_l, 0u);
    g_hw_line = true;
    run(100u);
    CHECK_EQ(g_en_writes, 0u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK_EQ(feed().reason, RXP_R_SCALE);
}

TEST_CASE(an_iomcu_that_runs_another_scale_than_the_ask_ends_it_and_blocks_arm)
{
    fresh_panel(LINK_PROTOCOL_MINOR);
    on(1u, (uint8_t)RXBUS_SBUS);
    run(100u);
    CHECK(rx_pass_link_arm_ok(&g_l));
    /* Something else wrote ENABLE: the IOmcu now decodes RADIOLINK. */
    disarm();
    CHECK_EQ(set_enable(en(2u)), 0u);
    run(120u);
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, RXP_R_SCALE);
    CHECK(!rx_pass_link_arm_ok(&g_l));
    run(20u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
}

TEST_CASE(an_enable_whose_answer_was_lost_is_not_trusted_for_arm_until_a_read)
{
    fresh_panel(LINK_PROTOCOL_MINOR);
    g_lose_en_ack = 100u;
    on(1u, (uint8_t)RXBUS_SBUS);
    /* The write reaches the IOmcu and its answer is lost, and so are the
     * reads after it: the panel holds no ENABLE of its own, and ARM waits. */
    for (unsigned i = 0u; i < 200u && g_en_writes == 0u; ++i) {
        run(1u);
    }
    CHECK(g_en_writes >= 1u);
    CHECK_EQ(g_p.scale, 1u);
    run(30u);
    CHECK(!rx_pass_link_arm_ok(&g_l));
    CHECK(rx_pass_link_unconfirmed(&g_l));
    g_reads_dead = false;
    run(150u);
    CHECK(rx_pass_link_arm_ok(&g_l));
    CHECK_EQ(reg(LINK_RP_ENABLE), en(1u));
    /* The same, with the IOmcu on another scale than the ask when the read
     * comes: the read ends the ask, and ARM never passed. */
    fresh_panel(LINK_PROTOCOL_MINOR);
    g_lose_en_ack = 100u;
    on(2u, (uint8_t)RXBUS_SBUS);
    for (unsigned i = 0u; i < 200u && g_en_writes == 0u; ++i) {
        run(1u);
    }
    disarm();
    CHECK_EQ(set_enable(en(1u)), 0u);          /* another scale gets there */
    run(30u);
    CHECK(!rx_pass_link_arm_ok(&g_l));
    g_reads_dead = false;
    run(150u);
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, RXP_R_SCALE);
    CHECK(!rx_pass_link_arm_ok(&g_l));
}

TEST_CASE(a_sumd_ask_has_no_scale_and_a_change_of_the_setting_leaves_it)
{
    fresh_panel(LINK_PROTOCOL_MINOR);
    g_bus = (uint8_t)RXBUS_SUMD;
    on(2u, (uint8_t)RXBUS_SUMD);
    run(100u);
    CHECK_EQ(g_en_last, 1u);
    CHECK(feed().enabled);
    CHECK(!feed().scale_old);
    rx_pass_link_set_scale(&g_l, 1u);
    run(20u);
    CHECK(feed().want_on);
    CHECK(rx_pass_link_arm_ok(&g_l));
}

TEST_CASE(a_change_of_the_scale_without_an_ask_is_not_an_event)
{
    fresh_panel(LINK_PROTOCOL_MINOR);
    rx_pass_link_set_scale(&g_l, 2u);
    rx_pass_link_set_scale(&g_l, 1u);
    run(100u);
    CHECK_EQ(feed().reason, RXP_R_NONE);
    CHECK_EQ(g_en_writes, 0u);
}

int main(void)
{
    RUN(enable_reads_back_as_written_for_each_scale_and_off_reads_0);
    RUN(each_scale_turns_a_transmitters_counts_into_the_pulses_of_its_table);
    RUN(a_count_read_in_the_wrong_scale_is_the_error_the_scales_differ_by);
    RUN(a_value_the_page_does_not_have_is_refused_and_changes_nothing);
    RUN(a_scale_other_than_futaba_is_refused_with_sumd);
    RUN(the_same_scale_written_again_is_taken_and_restarts_nothing);
    RUN(another_scale_while_enabled_is_an_on_again_with_no_pulse_before_3_frames);
    RUN(a_scale_change_and_off_in_a_row_leave_the_bank_at_rest);
    RUN(on_writes_the_scale_in_enable_and_the_iomcu_runs_it);
    RUN(a_receiver_in_each_scale_reaches_the_outputs_in_that_scale_end_to_end);
    RUN(an_iomcu_of_4_55_is_sent_enable_1_and_the_screen_is_warned);
    RUN(the_warning_shows_without_an_ask_and_goes_with_futaba);
    RUN(a_change_of_the_scale_ends_the_ask_and_enable_0_goes_first);
    RUN(a_change_before_enable_1_is_sent_sends_none);
    RUN(an_iomcu_that_runs_another_scale_than_the_ask_ends_it_and_blocks_arm);
    RUN(an_enable_whose_answer_was_lost_is_not_trusted_for_arm_until_a_read);
    RUN(a_sumd_ask_has_no_scale_and_a_change_of_the_setting_leaves_it);
    RUN(a_change_of_the_scale_without_an_ask_is_not_an_event);
    return test_summary("rx_pass_scale");
}
