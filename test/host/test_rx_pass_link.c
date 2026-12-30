/**
 * @file
 * @brief The panel's end of RX_PASS (rx_pass_link.c) against the IOmcu's page
 *         (rx_pass.c): the map, ENABLE, the status read, and every way the ask
 *         ends.
 *
 * One pass of the IOmcu is 1ms; the panel's service runs every 5ms.  Time
 * limits are tested at the limit and one ms either side.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_rx.h"
#include "link_window.h"
#include "rx_pass_link.h"
#include "rx_pass_told.h"
#include "rx_pass_rig.h"

static rx_pass_link_t g_l;
static unsigned g_exch;       /* exchanges made */
static unsigned g_writes;     /* writes among them */
static unsigned g_reads;      /* reads among them */
static unsigned g_cfg_reads;  /* reads of the endpoints */
static unsigned g_deaf;       /* the IOmcu answers nothing */
static bool g_deaf_reads;     /* reads go unanswered; writes are taken */
static unsigned g_log_n;      /* exchanges logged */
static struct { bool write; uint8_t off; } g_log[32];
static int g_bad_page;        /* the board refuses the page */
static bool g_safe;           /* the bench is SAFE */
static bool g_hw_line;        /* the receiver line listens */
static uint16_t g_map[LINK_RP_CHANNELS];

/* The panel's count of STOPs: none here counts one. */
static uint32_t stops_stub(void)
{
    return 0u;
}
static bool g_want_ends;
static unsigned g_lose_ack; /* ENABLE 1 writes still applied and not answered */
static unsigned g_en1;    /* ENABLE 1 writes that reached the page */

/* The IOmcu's end of the exchange: the page as the firmware serves it. */
static int xchg(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    (void)ctx;
    ++g_exch;
    if (!link_window_ok(x->off, x->n)) {
        return RX_LINK_NO_ANSWER;
    }
    if (g_log_n < sizeof(g_log) / sizeof(g_log[0])) {
        g_log[g_log_n].write = x->write;
        g_log[g_log_n].off = x->off;
        ++g_log_n;
    }
    if (g_deaf != 0u || (g_deaf_reads && !x->write)) {
        return RX_LINK_NO_ANSWER;
    }
    if (g_bad_page != 0) {
        return (int)LINK_NACK_BAD_PAGE;
    }
    if (x->page == LINK_PAGE_CHAN_CFG && !x->write) {
        ++g_cfg_reads;
        for (unsigned i = 0u; i < x->n; ++i) {
            const out_channel_t *c = &g_o.channel[i / LINK_CC_STRIDE];

            regs[i] = i % LINK_CC_STRIDE == LINK_CC_MIN_US ? c->min_us
                    : i % LINK_CC_STRIDE == LINK_CC_MAX_US ? c->max_us : 0u;
        }
        return RX_LINK_ACK;
    }
    if (x->page != LINK_PAGE_RX_PASS) {
        return (int)LINK_NACK_BAD_PAGE;
    }
    if (x->write) {
        ++g_writes;
        if (x->off == (uint8_t)LINK_RP_ENABLE && x->regs[0] == 1u) {
            ++g_en1;
            if (g_lose_ack != 0u) {
                --g_lose_ack;
                g_deaf_reads = true;        /* the reads after it are lost */
                g_hw_line = false;          /* and the line is cut */
                (void)wr(x->off, x->n, x->regs);
                return RX_LINK_NO_ANSWER;
            }
        }
        return (int)wr(x->off, x->n, x->regs);
    }
    ++g_reads;
    rx_pass_read(&g_p, x->off, x->n, regs, g_ms);
    return RX_LINK_ACK;
}

static void fresh_link_at(uint32_t ms)
{
    fresh_at(ms);
    memset(g_map, 0, sizeof(g_map));
    g_exch = g_writes = g_reads = g_cfg_reads = 0u;
    g_deaf = 0u;
    g_deaf_reads = false;
    g_log_n = 0u;
    g_bad_page = 0;
    g_safe = true;
    g_hw_line = true;
    g_want_ends = false;
    g_lose_ack = 0u;
    g_en1 = 0u;
    rx_pass_link_init(&g_l);
    rx_pass_told(&g_l);
    rx_pass_link_set_stop_source(&g_l, stops_stub);
    rx_pass_link_came_up(&g_l, LINK_MINOR_RX_PASS, LINK_CAP_RECEIVER);
}

static void fresh_link(void)
{
    fresh_link_at(100000u);
}

/* @p n ms of both ends: the IOmcu's pass each ms, the panel's every 5th. */
static void run(unsigned n)
{
    for (unsigned i = 0u; i < n; ++i) {
        g_line = g_hw_line;
        tick(1u);
        if (g_ms % 5u == 0u) {
            g_hw_line = g_line;
            (void)rx_pass_link_service(&g_l, g_ms, g_safe, g_hw_line, xchg,
                                       NULL);
        }
    }
}

static void ask(unsigned cmd)
{
    rx_pass_link_ask(&g_l, cmd, 1u, (uint8_t)RXBUS_SBUS, g_map, g_want_ends,
                     g_ms);
}

static rx_pass_feed_t feed(void)
{
    rx_pass_feed_t f;

    rx_pass_link_feed(&g_l, &f);
    return f;
}

/* All 16 entries: bank channel k+1 follows receiver channel k+1. */
static void map_1_to_4_panel(void)
{
    for (unsigned k = 0u; k < LINK_RP_CHANNELS; ++k) {
        g_map[k] = (uint16_t)(k + 1u);
    }
}

TEST_CASE(on_writes_the_map_in_four_frames_then_enable_and_the_iomcu_waits)
{
    fresh_link();
    map_1_to_4_panel();
    ask(1u);
    run(100u);
    CHECK_EQ(g_writes, 5u);
    CHECK_EQ(reg(LINK_RP_MAP), 1u);
    CHECK_EQ(reg(LINK_RP_MAP + 3u), 4u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_WAIT);
    CHECK(feed().want_on);
    CHECK(feed().enabled);
    CHECK_EQ(feed().state, LINK_RXP_WAIT);
}

TEST_CASE(a_frame_of_the_map_is_written_only_when_it_differs)
{
    fresh_link();
    map_1_to_4_panel();
    ask(1u);
    run(100u);
    CHECK_EQ(g_writes, 5u);
    g_map[9] = 7u;
    ask(0u);
    CHECK_EQ(g_writes, 5u);
    /* The bench is ARMED: the IOmcu would answer BUSY, so nothing goes. */
    g_safe = false;
    run(60u);
    CHECK_EQ(g_writes, 5u);
    g_safe = true;
    run(60u);
    CHECK_EQ(g_writes, 6u);
    CHECK_EQ(reg(LINK_RP_MAP + 9u), 7u);
}

TEST_CASE(the_map_goes_also_while_the_pass_through_is_off)
{
    fresh_link();
    g_map[0] = 3u;
    g_map[1] = (uint16_t)(2u | LINK_RP_MAP_REVERSE);
    ask(0u);
    run(60u);
    CHECK_EQ(g_writes, 1u);
    CHECK_EQ(reg(LINK_RP_MAP), 3u);
    CHECK_EQ(reg(LINK_RP_MAP + 1u), 0x102u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
}

TEST_CASE(a_map_frame_the_iomcu_refuses_is_not_sent_again_until_it_changes)
{
    fresh_link();
    g_map[0] = 17u;
    ask(0u);
    run(200u);
    CHECK_EQ(g_writes, 1u);
    CHECK(feed().map_refused);
    g_map[0] = 5u;
    ask(0u);
    run(60u);
    CHECK_EQ(g_writes, 2u);
    CHECK(!feed().map_refused);
    CHECK_EQ(reg(LINK_RP_MAP), 5u);
}

TEST_CASE(an_on_on_a_map_the_iomcu_refuses_ends_with_the_reason_map)
{
    fresh_link();
    g_map[2] = 40u;
    ask(1u);
    run(200u);
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, RXP_R_MAP);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
}

TEST_CASE(a_busy_map_frame_is_sent_again_after_1000ms_and_not_before)
{
    fresh_link();
    map_1_to_4_panel();
    arm();
    g_safe = true;                    /* the panel believes SAFE, the IOmcu is ARMED */
    ask(0u);
    run(10u);
    CHECK_EQ(g_writes, 1u);
    run(980u);
    CHECK_EQ(g_writes, 1u);
    run(30u);
    CHECK_EQ(g_writes, 2u);
}

TEST_CASE(off_acts_in_the_pass_that_sees_it_and_without_the_safe_state)
{
    fresh_link();
    map_1_to_4_panel();
    ask(1u);
    run(100u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    arm();
    g_safe = false;
    ask(2u);
    run(5u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_OFF);
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, RXP_R_NONE);
}

TEST_CASE(on_with_the_bench_armed_ends_with_the_reason_armed_and_writes_nothing)
{
    fresh_link();
    map_1_to_4_panel();
    g_safe = false;
    ask(1u);
    run(40u);
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, RXP_R_ARMED);
    CHECK_EQ(g_writes, 0u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
}

TEST_CASE(an_enable_the_iomcu_answers_busy_ends_with_the_reason_armed)
{
    fresh_link();
    map_1_to_4_panel();
    ask(0u);
    run(40u);
    arm();                            /* armed between the check and the write */
    ask(1u);
    run(40u);
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, RXP_R_ARMED);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
}

TEST_CASE(a_line_that_does_not_listen_ends_the_ask_at_3000ms_and_not_before)
{
    fresh_link();
    map_1_to_4_panel();
    g_hw_line = false;
    ask(1u);
    run(2990u);
    CHECK(feed().want_on);
    run(20u);
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, RXP_R_LINE);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
}

TEST_CASE(a_line_that_listens_late_in_the_window_still_takes_the_enable)
{
    fresh_link();
    map_1_to_4_panel();
    g_hw_line = false;
    ask(1u);
    run(2900u);
    g_hw_line = true;
    run(60u);
    CHECK(feed().want_on);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
}

TEST_CASE(a_change_of_the_lines_bus_ends_the_ask_with_its_reason_and_on_again_runs)
{
    fresh_link();
    map_1_to_4_panel();
    ask(1u);
    run(100u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    /* The IOmcu's line changes bus (another screen's REFORMAT): the model
     * ends the pass-through as rx_pass_rx_ctl_write() does. */
    g_p.enabled = false;
    g_p.state = (uint8_t)LINK_RXP_OFF;
    g_p.flags |= LINK_RP_F_BUS;
    run(250u);
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, RXP_R_BUS);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK((feed().flags & LINK_RP_F_BUS) != 0u);
    /* The way back is a tap. */
    run(250u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    ask(1u);
    run(100u);
    CHECK(feed().want_on);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
}

/* The panel takes a pass's ON, then applies the pass's stop edge (panel_rx.c):
 * an ON taken in the pass of a stop does not survive it, and one after is
 * normal. */
TEST_CASE(an_on_taken_in_the_pass_of_a_stop_is_ended_by_it_and_a_later_one_runs)
{
    fresh_link();
    map_1_to_4_panel();
    ask(1u);                                    /* the pass's commands */
    rx_pass_link_stop(&g_l);                    /* then its stop edge */
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, RXP_R_STOP);
    run(200u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);          /* no ENABLE 1 ever went out */
    ask(1u);                                    /* the next pass's ON */
    run(100u);
    CHECK(feed().want_on);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
}

TEST_CASE(the_iomcu_cutting_it_ends_the_ask_and_it_stays_off)
{
    fresh_link();
    map_1_to_4_panel();
    ask(1u);
    run(100u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    g_hw_line = false;                 /* a STOP, a CLOSE or a lost link */
    run(250u);
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, RXP_R_CUT);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK((feed().flags & LINK_RP_F_CUT) != 0u);
    g_hw_line = true;
    run(500u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK(!feed().want_on);
}

/* An ENABLE 1 the IOmcu applied and whose answer was lost may be in force: a
 * later status that reads ENABLE 0 ends that ON, with a cut or without, and
 * the ON never writes ENABLE 1 a second time. */
TEST_CASE(an_enable_applied_with_its_answer_lost_and_then_cut_ends_the_on_once)
{
    fresh_link();
    map_1_to_4_panel();
    g_lose_ack = 3u;
    ask(1u);
    for (unsigned i = 0u; i < 200u && g_en1 == 0u; ++i) {
        run(1u);
    }
    run(60u);                          /* the reads stay lost */
    {
        /* The write is sent again while it and the reads go unanswered; once
         * a status has been read, no ENABLE 1 goes out for this ON. */
        const unsigned before = g_en1;

        g_deaf_reads = false;          /* the first status read: 0 and CUT */
        run(40u);
        g_hw_line = true;              /* it listens again */
        run(800u);
        CHECK_EQ(g_en1, before);
    }
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, RXP_R_CUT);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
}

/* Without a count of the panel's STOPs an ON cannot be held against one:
 * it is refused and no ENABLE 1 is written. */
TEST_CASE(an_on_without_a_stop_source_is_refused_and_writes_no_enable)
{
    fresh_link();
    rx_pass_link_set_stop_source(&g_l, NULL);
    map_1_to_4_panel();
    ask(1u);
    CHECK(!rx_pass_link_wants_line(&g_l));
    CHECK_EQ(feed().reason, RXP_R_REFUSED);
    run(200u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    /* and an ON accepted under a source that is then taken away ends */
    rx_pass_link_set_stop_source(&g_l, stops_stub);
    ask(1u);
    run(100u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    rx_pass_link_set_stop_source(&g_l, NULL);
    run(60u);
    CHECK(!rx_pass_link_wants_line(&g_l));
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
}

TEST_CASE(a_new_on_after_a_cut_runs_again)
{
    fresh_link();
    map_1_to_4_panel();
    ask(1u);
    run(100u);
    g_hw_line = false;
    run(250u);
    CHECK(!feed().want_on);
    g_hw_line = true;
    ask(1u);
    run(100u);
    CHECK(feed().want_on);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
}

TEST_CASE(the_panels_stop_ends_the_ask_with_the_reason_stop)
{
    fresh_link();
    map_1_to_4_panel();
    ask(1u);
    run(100u);
    rx_pass_link_stop(&g_l);
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, RXP_R_STOP);
    run(30u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
}

TEST_CASE(a_stop_leaves_an_ask_that_was_never_made_alone)
{
    fresh_link();
    rx_pass_link_stop(&g_l);
    CHECK_EQ(feed().reason, RXP_R_NONE);
}

TEST_CASE(the_link_going_down_ends_the_ask_and_a_new_link_reads_again)
{
    fresh_link();
    map_1_to_4_panel();
    ask(1u);
    run(100u);
    rx_pass_link_lost(&g_l);
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, RXP_R_LINK);
    CHECK(!feed().up);
    CHECK(!feed().known);
    {
        const unsigned before = g_exch;

        run(50u);
        CHECK_EQ(g_exch, before);
    }
    rx_pass_link_came_up(&g_l, LINK_MINOR_RX_PASS, LINK_CAP_RECEIVER);
    run(20u);
    CHECK(feed().known);
}

TEST_CASE(the_armed_flag_follows_the_panel_after_the_link_is_lost)
{
    fresh_link();
    map_1_to_4_panel();
    ask(1u);
    run(100u);
    rx_pass_link_set_armed(&g_l, true);
    CHECK(feed().armed);
    rx_pass_link_lost(&g_l);                    /* lost while ARMED */
    CHECK(feed().armed);
    rx_pass_link_set_armed(&g_l, false);        /* the panel is SAFE */
    CHECK(!feed().armed);
    rx_pass_link_set_armed(NULL, true);
    CHECK(!feed().armed);
}

TEST_CASE(servo_is_blocked_while_the_pass_through_may_be_on_and_not_known_to_be_off)
{
    fresh_link();
    /* Link up, nothing read yet: unconfirmed. */
    CHECK(rx_pass_link_unconfirmed(&g_l));
    CHECK(rx_pass_link_servo_block(&g_l));
    run(50u);
    CHECK(!rx_pass_link_servo_block(&g_l));         /* read: ENABLE 0 */
    map_1_to_4_panel();
    ask(1u);
    run(100u);
    CHECK(feed().enabled);
    CHECK(rx_pass_link_servo_block(&g_l));          /* it feeds outputs */
    /* Three unanswered status reads: the feed shows nothing enabled, and
     * SERVO is still blocked. */
    g_deaf_reads = true;
    run(400u);
    CHECK(!feed().enabled);
    CHECK_EQ(feed().fed, 0u);
    CHECK(feed().unconfirmed);
    CHECK(rx_pass_link_servo_block(&g_l));
    /* A read that answers: the IOmcu still has ENABLE 1. */
    g_deaf_reads = false;
    run(100u);
    CHECK(rx_pass_link_servo_block(&g_l));
    /* OFF, and a read that confirms ENABLE 0. */
    ask(2u);
    run(100u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK(!feed().unconfirmed);
    CHECK(!rx_pass_link_servo_block(&g_l));
    /* No page: nothing to wait for. */
    rx_pass_link_came_up(&g_l, LINK_MINOR_RX_PASS - 1u, LINK_CAP_RECEIVER);
    CHECK(!rx_pass_link_servo_block(&g_l));
}

TEST_CASE(an_arm_waits_for_the_iomcus_map_to_be_the_panels)
{
    uint16_t want[LINK_RP_CHANNELS];

    fresh_link();
    map_1_to_4_panel();
    ask(1u);
    run(100u);
    CHECK(rx_pass_link_arm_ok(&g_l));
    CHECK_EQ(feed().map_diff, 0u);
    /* An edit of one entry with an invalid sibling in the same 4-register
     * frame: the IOmcu refuses the frame whole, and its map stays. */
    memcpy(want, g_map, sizeof(want));
    g_map[0] = 3u;
    g_map[1] = 99u;
    ask(1u);
    run(100u);
    CHECK(feed().map_refused);
    CHECK_EQ(reg(LINK_RP_MAP), 1u);
    CHECK(!rx_pass_link_arm_ok(&g_l));
    CHECK((feed().map_diff & 0x3u) == 0x3u);
    /* The map reconciled: a write, a read back, and ARM may go. */
    g_map[0] = 3u;
    g_map[1] = 2u;
    ask(1u);
    run(100u);
    CHECK_EQ(reg(LINK_RP_MAP), 3u);
    CHECK_EQ(feed().map_diff, 0u);
    CHECK(rx_pass_link_arm_ok(&g_l));
    /* Before the first read nothing is known. */
    rx_pass_link_lost(&g_l);
    CHECK(!rx_pass_link_arm_ok(&g_l));
}

TEST_CASE(an_arm_is_applied_only_while_the_pass_through_is_asked_for_and_enabled)
{
    fresh_link();
    CHECK(!rx_pass_link_arm_ok(&g_l));
    CHECK(!rx_pass_link_arm_ok(NULL));
    map_1_to_4_panel();
    ask(1u);
    run(100u);
    CHECK(rx_pass_link_arm_ok(&g_l));
    ask(2u);                                    /* OFF: the ask is gone at once */
    CHECK(!rx_pass_link_arm_ok(&g_l));
    run(100u);
    CHECK(!rx_pass_link_arm_ok(&g_l));
    ask(1u);
    run(100u);
    CHECK(rx_pass_link_arm_ok(&g_l));
    rx_pass_link_lost(&g_l);
    CHECK(!rx_pass_link_arm_ok(&g_l));
}

TEST_CASE(an_iomcu_before_4_53_or_without_the_receiver_pages_is_left_alone)
{
    fresh_link();
    rx_pass_link_came_up(&g_l, LINK_MINOR_RX_PASS - 1u, LINK_CAP_RECEIVER);
    ask(1u);
    run(100u);
    CHECK_EQ(g_exch, 0u);
    CHECK(!feed().has_page);
    rx_pass_link_came_up(&g_l, LINK_MINOR_RX_PASS, 0u);
    run(100u);
    CHECK_EQ(g_exch, 0u);
    CHECK(!feed().has_page);
}

TEST_CASE(a_minor_of_4_53_exactly_has_the_page)
{
    fresh_link();
    rx_pass_link_came_up(&g_l, LINK_MINOR_RX_PASS, LINK_CAP_RECEIVER);
    CHECK(feed().has_page);
}

TEST_CASE(a_board_that_refuses_the_page_ends_the_ask_and_is_left_alone)
{
    fresh_link();
    g_bad_page = 1;
    ask(1u);
    run(60u);
    CHECK(!feed().has_page);
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, RXP_R_REFUSED);
    {
        const unsigned before = g_exch;

        run(500u);
        CHECK_EQ(g_exch, before);
    }
}

TEST_CASE(the_status_is_read_every_500ms_idle_and_every_100ms_while_on)
{
    fresh_link();
    run(10u);
    {
        const unsigned r0 = g_reads;

        run(1000u);
        CHECK_EQ(g_reads - r0, 2u);
    }
    map_1_to_4_panel();
    ask(1u);
    run(100u);
    {
        const unsigned r0 = g_reads;

        run(1000u);
        CHECK_EQ(g_reads - r0, 10u);
    }
}

TEST_CASE(three_unanswered_exchanges_take_the_page_unknown_and_polling_slows)
{
    fresh_link();
    run(20u);
    CHECK(feed().known);
    g_deaf = 1u;
    ask(0u);
    run(1400u);
    CHECK(feed().known);                /* two reads missed */
    run(200u);
    CHECK(!feed().known);
    {
        const unsigned before = g_exch;

        run(1000u);
        /* One try every 100ms, not every 5ms pass. */
        CHECK(g_exch - before <= 11u);
        CHECK(g_exch - before >= 9u);
    }
    g_deaf = 0u;
    run(200u);
    CHECK(feed().known);
}

TEST_CASE(frames_of_the_receiver_reach_the_feed_with_state_pulses_and_counts)
{
    uint16_t us[16];

    fresh_link();
    map_1_to_4_panel();
    g_want_ends = true;
    ask(1u);
    run(100u);
    arm();
    g_safe = false;
    all_us(us, 1700u);
    for (unsigned i = 0u; i < 6u; ++i) {
        sbus_frame(us, false, false);
        run(6u);
    }
    run(120u);
    {
        const rx_pass_feed_t f = feed();

        CHECK_EQ(f.state, LINK_RXP_LIVE);
        CHECK_EQ(f.fed, 0xFFFFu);
        CHECK_EQ(f.pulsing, 0xFFFFu);
        CHECK_EQ(f.nch, 16u);
        CHECK(f.frames >= 6u);
        CHECK_EQ(f.bus, (unsigned)RXBUS_SBUS);
        CHECK_EQ(f.min_us[0], 1000u);
        CHECK_EQ(f.max_us[0], 2000u);
        CHECK_EQ(f.map[0], 1u);
    }
}

TEST_CASE(the_failsafe_state_is_fed_and_off_reads_off_whatever_the_iomcu_kept)
{
    uint16_t us[16];

    fresh_link();
    map_1_to_4_panel();
    ask(1u);
    run(100u);
    arm();
    g_safe = false;
    all_us(us, 1500u);
    sbus_frame(us, true, false);
    run(20u);
    CHECK_EQ(feed().state, LINK_RXP_FAILSAFE);
    ask(2u);
    run(10u);
    CHECK_EQ(feed().state, LINK_RXP_OFF);
}

TEST_CASE(commands_are_taken_once_and_the_newest_wins)
{
    uint8_t port = 9u;
    uint8_t bus = 9u;

    (void)rx_pass_cmd_poll(&port, &bus);
    CHECK_EQ(rx_pass_cmd_poll(&port, &bus), 0u);
    rx_pass_cmd_on(2u, (uint8_t)RXBUS_SUMD);
    CHECK_EQ(rx_pass_cmd_poll(&port, &bus), 1u);
    CHECK_EQ(port, 2u);
    CHECK_EQ(bus, (uint8_t)RXBUS_SUMD);
    CHECK_EQ(rx_pass_cmd_poll(&port, &bus), 0u);
    rx_pass_cmd_on(1u, (uint8_t)RXBUS_SBUS);
    rx_pass_cmd_off();
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 2u);
    rx_pass_cmd_off();
    rx_pass_cmd_on(7u, (uint8_t)RXBUS_SBUS);
    CHECK_EQ(rx_pass_cmd_poll(&port, &bus), 1u);
    CHECK_EQ(port, 3u);                /* the port is 0 to 3 */
}

TEST_CASE(the_map_posted_by_the_screens_is_read_back_entry_by_entry)
{
    uint16_t m[LINK_RP_CHANNELS];
    uint16_t back[LINK_RP_CHANNELS];

    for (unsigned k = 0u; k < LINK_RP_CHANNELS; ++k) {
        m[k] = (uint16_t)(k + 1u);
    }
    rx_pass_map_post(m);
    rx_pass_map_set(3u, (uint16_t)(9u | LINK_RP_MAP_REVERSE));
    rx_pass_map_set(16u, 5u);          /* past the end: ignored */
    rx_pass_map_poll(back);
    CHECK_EQ(back[0], 1u);
    CHECK_EQ(back[3], 0x109u);
    CHECK_EQ(back[15], 16u);
    rx_pass_map_post(NULL);
    rx_pass_map_poll(NULL);
    rx_pass_ends_post(true);
    CHECK(rx_pass_ends_poll());
    rx_pass_ends_post(false);
    CHECK(!rx_pass_ends_poll());
}

TEST_CASE(null_arguments_are_taken_as_nothing)
{
    rx_pass_feed_t f;

    rx_pass_link_init(NULL);
    rx_pass_link_came_up(NULL, 1u, 1u);
    rx_pass_link_lost(NULL);
    rx_pass_link_stop(NULL);
    rx_pass_link_ask(NULL, 1u, 0u, 0u, NULL, false, 0u);
    CHECK(!rx_pass_link_wants_line(NULL));
    CHECK_EQ(rx_pass_link_service(NULL, 0u, true, true, xchg, NULL), 0u);
    fresh_link();
    CHECK_EQ(rx_pass_link_service(&g_l, 0u, true, true, NULL, NULL), 0u);
    rx_pass_link_feed(NULL, &f);
    rx_pass_link_feed(&g_l, NULL);
    rx_pass_link_feed(NULL, NULL);
}

TEST_CASE(an_on_with_an_iomcu_without_the_page_is_refused_at_once_and_holds_no_line)
{
    fresh_link();
    map_1_to_4_panel();
    rx_pass_link_came_up(&g_l, LINK_MINOR_RX_PASS - 1u, LINK_CAP_RECEIVER);
    ask(1u);
    CHECK(!feed().want_on);
    CHECK(!rx_pass_link_wants_line(&g_l));
    CHECK_EQ(feed().reason, RXP_R_NO_PAGE);
    run(4000u);
    CHECK(!rx_pass_link_wants_line(&g_l));
    CHECK_EQ(g_exch, 0u);
}

TEST_CASE(an_on_with_no_link_is_refused_at_once_with_the_reason_link)
{
    fresh_link();
    rx_pass_link_lost(&g_l);
    ask(1u);
    CHECK(!feed().want_on);
    CHECK(!rx_pass_link_wants_line(&g_l));
    CHECK_EQ(feed().reason, RXP_R_LINK);
}

TEST_CASE(an_off_is_the_first_exchange_even_with_a_status_read_pending_and_lost)
{
    fresh_link();
    map_1_to_4_panel();
    ask(1u);
    run(100u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    /* The status replies are lost from here on, and one is due. */
    g_deaf_reads = true;
    g_log_n = 0u;
    ask(2u);
    g_l.poll_now = true;
    (void)rx_pass_link_service(&g_l, g_ms + 5u, true, true, xchg, NULL);
    CHECK(g_log_n >= 1u);
    CHECK(g_log[0].write);
    CHECK_EQ(g_log[0].off, (uint8_t)LINK_RP_ENABLE);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
}

TEST_CASE(the_urgent_call_sends_an_owed_off_alone_and_nothing_otherwise)
{
    fresh_link();
    map_1_to_4_panel();
    CHECK_EQ(rx_pass_link_urgent(&g_l, g_ms, xchg, NULL), 0u);
    ask(1u);
    run(100u);
    CHECK_EQ(rx_pass_link_urgent(&g_l, g_ms, xchg, NULL), 0u);   /* ON stands */
    g_log_n = 0u;
    ask(2u);
    CHECK_EQ(rx_pass_link_urgent(&g_l, g_ms, xchg, NULL), 1u);
    CHECK_EQ(g_log_n, 1u);
    CHECK(g_log[0].write);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK_EQ(rx_pass_link_urgent(&g_l, g_ms + 1u, xchg, NULL), 0u);   /* nothing owed */
    CHECK_EQ(rx_pass_link_urgent(NULL, g_ms, xchg, NULL), 0u);
    CHECK_EQ(rx_pass_link_urgent(&g_l, g_ms, NULL, NULL), 0u);
}

TEST_CASE(a_stop_edge_owes_the_off_first_in_the_next_pass)
{
    fresh_link();
    map_1_to_4_panel();
    ask(1u);
    run(100u);
    rx_pass_link_stop(&g_l);
    g_deaf_reads = true;
    g_log_n = 0u;
    CHECK_EQ(rx_pass_link_urgent(&g_l, g_ms, xchg, NULL), 1u);
    CHECK(g_log[0].write);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
}

TEST_CASE(an_off_after_three_lost_replies_is_sent_first_and_repeated_until_confirmed)
{
    fresh_link();
    map_1_to_4_panel();
    ask(1u);
    run(100u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    /* Three replies are lost: the page is unknown, the IOmcu still runs. */
    g_deaf = 1u;
    run(1700u);
    CHECK(!feed().known);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    ask(2u);
    g_log_n = 0u;
    g_ms += 0u;
    run(5u);
    /* ENABLE 0 goes out first in the pass although the cache says 0. */
    CHECK(g_log_n >= 1u);
    CHECK(g_log[0].write);
    CHECK_EQ(g_log[0].off, (uint8_t)LINK_RP_ENABLE);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    /* It is tried again in each pass, and not before a read confirms. */
    {
        unsigned off_writes = 0u;

        run(50u);
        for (unsigned i = 0u; i < g_log_n; ++i) {
            off_writes += (g_log[i].write && g_log[i].off == (uint8_t)LINK_RP_ENABLE)
                              ? 1u : 0u;
        }
        CHECK(off_writes >= 5u);
    }
    g_deaf = 0u;
    run(20u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    {
        const unsigned writes = g_writes;

        run(200u);
        CHECK_EQ(g_writes, writes);   /* confirmed: nothing more is owed */
    }
}

TEST_CASE(an_ask_that_ends_after_an_enable_was_sent_owes_an_off_but_a_refusal_does_not)
{
    fresh_link();
    map_1_to_4_panel();
    arm();
    g_safe = false;
    ask(1u);
    run(40u);
    CHECK_EQ(feed().reason, RXP_R_ARMED);
    CHECK_EQ(g_writes, 0u);                 /* nothing was sent, nothing owed */
    g_safe = true;
    fresh_link();
    map_1_to_4_panel();
    ask(1u);
    run(100u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    rx_pass_link_stop(&g_l);
    g_deaf = 1u;
    g_log_n = 0u;
    run(10u);
    CHECK(g_log_n >= 1u);                   /* the stop owes the ENABLE 0 */
    CHECK(g_log[0].write);
}

TEST_CASE(wants_line_from_on_until_the_ask_ends)
{
    fresh_link();
    CHECK(!rx_pass_link_wants_line(&g_l));
    ask(1u);
    CHECK(rx_pass_link_wants_line(&g_l));
    CHECK_EQ(g_l.port, 1u);
    CHECK_EQ(g_l.bus, (uint8_t)RXBUS_SBUS);
    ask(2u);
    CHECK(!rx_pass_link_wants_line(&g_l));
}

TEST_CASE(the_time_wraps_at_2_pow_32_ms)
{
    fresh_link_at(0xFFFFFFFFu - 1500u);
    map_1_to_4_panel();
    g_hw_line = false;
    ask(1u);
    run(2990u);                         /* 1500ms before the wrap, 1490 after */
    CHECK(g_ms < 2000u);
    CHECK(feed().want_on);
    run(20u);
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, RXP_R_LINE);
}

/* An error ends an ON that waits, and not a pass-through read on. */
TEST_CASE(an_error_ends_an_on_that_waits)
{
    fresh_link();
    map_1_to_4_panel();
    ask(1u);
    rx_pass_link_error(&g_l);
    CHECK(!feed().want_on);
    run(200u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    ask(1u);
    run(100u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    rx_pass_link_error(&g_l);
    run(200u);
    CHECK(feed().want_on);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    rx_pass_link_error(NULL);
}

int main(void)
{
    RUN(an_error_ends_an_on_that_waits);
    RUN(on_writes_the_map_in_four_frames_then_enable_and_the_iomcu_waits);
    RUN(a_frame_of_the_map_is_written_only_when_it_differs);
    RUN(the_map_goes_also_while_the_pass_through_is_off);
    RUN(a_map_frame_the_iomcu_refuses_is_not_sent_again_until_it_changes);
    RUN(an_on_on_a_map_the_iomcu_refuses_ends_with_the_reason_map);
    RUN(a_busy_map_frame_is_sent_again_after_1000ms_and_not_before);
    RUN(off_acts_in_the_pass_that_sees_it_and_without_the_safe_state);
    RUN(on_with_the_bench_armed_ends_with_the_reason_armed_and_writes_nothing);
    RUN(an_enable_the_iomcu_answers_busy_ends_with_the_reason_armed);
    RUN(a_line_that_does_not_listen_ends_the_ask_at_3000ms_and_not_before);
    RUN(a_line_that_listens_late_in_the_window_still_takes_the_enable);
    RUN(a_change_of_the_lines_bus_ends_the_ask_with_its_reason_and_on_again_runs);
    RUN(an_on_taken_in_the_pass_of_a_stop_is_ended_by_it_and_a_later_one_runs);
    RUN(the_iomcu_cutting_it_ends_the_ask_and_it_stays_off);
    RUN(an_enable_applied_with_its_answer_lost_and_then_cut_ends_the_on_once);
    RUN(an_on_without_a_stop_source_is_refused_and_writes_no_enable);
    RUN(a_new_on_after_a_cut_runs_again);
    RUN(the_panels_stop_ends_the_ask_with_the_reason_stop);
    RUN(a_stop_leaves_an_ask_that_was_never_made_alone);
    RUN(the_link_going_down_ends_the_ask_and_a_new_link_reads_again);
    RUN(the_armed_flag_follows_the_panel_after_the_link_is_lost);
    RUN(servo_is_blocked_while_the_pass_through_may_be_on_and_not_known_to_be_off);
    RUN(an_arm_waits_for_the_iomcus_map_to_be_the_panels);
    RUN(an_arm_is_applied_only_while_the_pass_through_is_asked_for_and_enabled);
    RUN(an_iomcu_before_4_53_or_without_the_receiver_pages_is_left_alone);
    RUN(a_minor_of_4_53_exactly_has_the_page);
    RUN(a_board_that_refuses_the_page_ends_the_ask_and_is_left_alone);
    RUN(the_status_is_read_every_500ms_idle_and_every_100ms_while_on);
    RUN(three_unanswered_exchanges_take_the_page_unknown_and_polling_slows);
    RUN(frames_of_the_receiver_reach_the_feed_with_state_pulses_and_counts);
    RUN(the_failsafe_state_is_fed_and_off_reads_off_whatever_the_iomcu_kept);
    RUN(commands_are_taken_once_and_the_newest_wins);
    RUN(the_map_posted_by_the_screens_is_read_back_entry_by_entry);
    RUN(null_arguments_are_taken_as_nothing);
    RUN(an_on_with_an_iomcu_without_the_page_is_refused_at_once_and_holds_no_line);
    RUN(an_on_with_no_link_is_refused_at_once_with_the_reason_link);
    RUN(an_off_is_the_first_exchange_even_with_a_status_read_pending_and_lost);
    RUN(the_urgent_call_sends_an_owed_off_alone_and_nothing_otherwise);
    RUN(a_stop_edge_owes_the_off_first_in_the_next_pass);
    RUN(an_off_after_three_lost_replies_is_sent_first_and_repeated_until_confirmed);
    RUN(an_ask_that_ends_after_an_enable_was_sent_owes_an_off_but_a_refusal_does_not);
    RUN(wants_line_from_on_until_the_ask_ends);
    RUN(the_time_wraps_at_2_pow_32_ms);
    return test_summary("rx_pass_link");
}
