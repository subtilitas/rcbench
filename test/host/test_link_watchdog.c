/**
 * @file
 * @brief Both watchdogs, driven through their transitions against a mock clock.
 *
 * The IOmcu fails safe at 200ms and the host escalates at 1000ms, so the end
 * holding the outputs is the more suspicious of the two.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_dev.h"
#include "link_host.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_control.h"

/* ------------------------------------------------------- a minimal device */

static uint16_t g_control[LINK_CT_COUNT];
static link_dev_t dev;

static void control_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    memcpy(out, g_control + off, (size_t)n * sizeof(uint16_t));
}

static uint8_t control_write(void *ctx, uint8_t off, uint8_t n,
                             const uint16_t *in)
{
    (void)ctx;
    for (uint8_t i = 0; i < n; ++i) {
        const uint8_t reg = (uint8_t)(off + i);
        if (reg == LINK_CT_CLEAR) {
            if (in[i] != LINK_CLEAR_MAGIC) {
                return LINK_NACK_BAD_VALUE;
            }
            link_dev_clear_failsafe(&dev, 0);
            continue;
        }
        g_control[reg] = in[i];
    }
    return 0;
}

static const link_page_t k_pages[] = {
    { LINK_PAGE_CONTROL, LINK_CT_COUNT, control_read, control_write },
};

/*
 * An IOmcu that has heard the panel, which is what every case below
 * means by "the link was up".  The watchdog does not run before the first
 * request arrives -- see silence_before_the_first_request_is_not_silence --
 * so a fixture that only initialised would be testing a link that had never
 * existed rather than one that stopped.
 */
static void fresh_dev(uint32_t now)
{
    memset(g_control, 0, sizeof(g_control));
    link_dev_init(&dev, k_pages, 1, NULL, now);
    link_msg_t req = { 0 };
    req.op = LINK_OP_READ; req.page = LINK_PAGE_CONTROL;
    req.offset = 0; req.count = 1;
    link_msg_t reply;
    (void)link_dev_dispatch(&dev, &req, &reply, now);
}

static void poll_at(uint32_t now)
{
    link_msg_t req = { 0 };
    req.op = LINK_OP_READ; req.page = LINK_PAGE_CONTROL;
    req.offset = 0; req.count = 1;
    link_msg_t reply;
    link_dev_dispatch(&dev, &req, &reply, now);
}

/* ------------------------------------------------- the IOmcu's 200ms */

TEST_CASE(the_coprocessor_fails_safe_after_two_hundred_milliseconds)
{
    fresh_dev(1000);

    /* One millisecond short is still alive.  The boundary is the whole point
     * of the number, so it is tested at the boundary. */
    CHECK(!link_dev_tick(&dev, 1000 + LINK_DEV_SILENCE_MS - 1));
    CHECK(!dev.failsafe);

    CHECK(link_dev_tick(&dev, 1000 + LINK_DEV_SILENCE_MS));
    CHECK(dev.failsafe);
    CHECK(dev.silent);
}

/* The edge is reported once, so the caller drops the outputs once rather than
 * on every tick for as long as the link stays down. */
TEST_CASE(the_failsafe_edge_is_reported_exactly_once)
{
    fresh_dev(0);
    int edges = 0;
    for (uint32_t t = 0; t <= 5000; t += 10) {
        if (link_dev_tick(&dev, t)) {
            ++edges;
        }
    }
    CHECK_EQ(edges, 1);
}

TEST_CASE(polling_keeps_the_coprocessor_alive)
{
    fresh_dev(0);
    for (uint32_t t = 0; t <= 10000; t += 50) {
        poll_at(t);
        CHECK(!link_dev_tick(&dev, t));
    }
    CHECK(!dev.failsafe);
}

/*
 * A link that comes back is not consent to spin a propeller: traffic clears
 * the silence, and only a write of LINK_CLEAR_MAGIC clears the latch.
 */
TEST_CASE(traffic_returning_does_not_lift_the_failsafe)
{
    fresh_dev(0);
    CHECK(link_dev_tick(&dev, LINK_DEV_SILENCE_MS));
    CHECK(dev.failsafe);

    for (uint32_t t = 300; t < 2000; t += 20) {
        poll_at(t);
        link_dev_tick(&dev, t);
    }
    CHECK(!dev.silent);      /* the host is plainly back      */
    CHECK(dev.failsafe);     /* and the outputs are still off */
}

TEST_CASE(only_the_magic_value_clears_the_failsafe)
{
    fresh_dev(0);
    link_dev_tick(&dev, LINK_DEV_SILENCE_MS);
    CHECK(dev.failsafe);

    link_msg_t w = { 0 }, reply;
    w.op = LINK_OP_WRITE; w.page = LINK_PAGE_CONTROL;
    w.offset = LINK_CT_CLEAR; w.count = 1;
    w.regs[0] = 1;                     /* a non-magic value */
    CHECK(link_dev_dispatch(&dev, &w, &reply, 300));
    CHECK(dev.failsafe);

    w.regs[0] = LINK_CLEAR_MAGIC;
    CHECK(link_dev_dispatch(&dev, &w, &reply, 300));
    CHECK(!dev.failsafe);
}

/*
 * A millisecond counter wraps after 49.7 days.
 *
 * With `now >= then + timeout` in uint32 arithmetic the deadline wraps with
 * the clock, so the two agree after the turnover and differ before it: while
 * `now` is still large and the deadline has wrapped small, the naive form
 * reports the timeout expired the moment the deadline wrapped, up to a whole
 * interval early with the outputs live.  The decisive sample is therefore
 * taken between the start and the wrap, and asserts that nothing has fired.
 */
TEST_CASE(the_coprocessor_watchdog_survives_the_millisecond_wrap)
{
    const uint32_t near_wrap = (uint32_t)0u - (LINK_DEV_SILENCE_MS / 2u);
    fresh_dev(near_wrap);

    /* The deadline really is on the other side of the turnover. */
    CHECK(near_wrap + LINK_DEV_SILENCE_MS < near_wrap);

    /* Still before the wrap, and only a quarter of the interval has passed. */
    link_dev_tick(&dev, near_wrap + LINK_DEV_SILENCE_MS / 4u);
    CHECK(!dev.failsafe);

    /* Past the wrap, but still inside the interval. */
    link_dev_tick(&dev, near_wrap + LINK_DEV_SILENCE_MS - 1u);
    CHECK(!dev.failsafe);

    CHECK(link_dev_tick(&dev, near_wrap + LINK_DEV_SILENCE_MS));
    CHECK(dev.failsafe);
}

/* ---------------------------------------------------- the host's one second */

static link_host_t host;

TEST_CASE(the_host_escalates_after_one_second)
{
    link_host_init(&host, 0);
    CHECK(!link_host_tick(&host, LINK_HOST_TIMEOUT_MS - 1));
    CHECK(link_host_tick(&host, LINK_HOST_TIMEOUT_MS));
    CHECK(host.escalated);
}

TEST_CASE(the_host_is_the_more_patient_of_the_two)
{
    /* The ordering is the design: a host stricter than the IOmcu would
     * invert the argument for two watchdogs. */
    CHECK(LINK_DEV_SILENCE_MS < LINK_HOST_TIMEOUT_MS);
    CHECK_EQ(LINK_HOST_TIMEOUT_MS / LINK_DEV_SILENCE_MS, 5);
}

TEST_CASE(a_reply_resets_the_host_and_its_escalation)
{
    link_host_init(&host, 0);
    link_msg_t req = { 0 }, got = { 0 };
    CHECK(link_host_read(&host, LINK_PAGE_CONTROL, 0, 1, 0, &req));
    CHECK(link_host_tick(&host, LINK_HOST_TIMEOUT_MS));
    CHECK(host.escalated);
    CHECK_EQ(host.timeouts, 1u);

    /* The abandoned request must not block the next one -- a host that stopped
     * asking would never notice the link recovering. */
    CHECK(link_host_read(&host, LINK_PAGE_CONTROL, 0, 1, 0, &req));

    link_msg_t reply = { 0 };
    reply.op = LINK_OP_DATA; reply.page = LINK_PAGE_CONTROL;
    reply.offset = 0; reply.count = 1;
    CHECK(link_host_accept(&host, &reply, 1500, &got));
    CHECK(!host.escalated);
}

/*
 * Two unanswered requests in a row.  A request times out from when it was
 * sent; the link is reported down when nothing has answered for a second.
 * Two clocks: the escalation latch is set once and cleared only by a reply,
 * and it does not gate the abandonment of a request.  A latch that did would
 * leave the second request pending for ever, and the panel's poll loop, whose
 * only exit is link_host_tick returning true, would never return.
 */
TEST_CASE(every_timeout_releases_its_request_not_only_the_first)
{
    link_host_init(&host, 0);
    link_msg_t req;

    for (uint32_t n = 1; n <= 5; ++n) {
        const uint32_t sent = (n - 1u) * LINK_HOST_TIMEOUT_MS;
        if (!link_host_read(&host, LINK_PAGE_CONTROL, 0, 1, sent, &req)) {
            T_FAIL("request %u was refused: the previous one never cleared",
                   n);
            return;
        }
        if (!link_host_tick(&host, sent + LINK_HOST_TIMEOUT_MS)) {
            T_FAIL("request %u never timed out", n);
            return;
        }
        if (host.pending) {
            T_FAIL("request %u was still outstanding after its timeout", n);
            return;
        }
        CHECK_EQ(host.timeouts, n);
    }

    /* Escalation is still a one-shot: it is the report that the link is down,
     * not permission to stop timing out. */
    CHECK(host.escalated);
}

TEST_CASE(escalation_alone_does_not_end_a_request)
{
    /*
     * link_host_tick() answers true for two facts, and only one of them
     * releases the outstanding slot: this request timed out, or the link as
     * a whole has gone quiet. A caller that treats them alike leaves the
     * request pending for ever.
     *
     * The order matters and is what happens on a bench: the far end goes
     * quiet, a second passes, and the next request is sent. Escalation is
     * measured from the last reply and fires at once; the request's own
     * timeout is a second away.
     */
    link_host_init(&host, 0);
    link_msg_t req;

    /*
     * The state a bench is in when this happens, reached directly rather
     * than played out: one request already given up on, and a last_reply_ms
     * of 0 standing for a reply that arrived a second ago.  Nothing here
     * exercises the accept path -- what is under test is which of tick()'s
     * two facts ends a wait.
     */
    CHECK(link_host_read(&host, LINK_PAGE_CONTROL, 0, 1, 0, &req));
    link_host_abandon(&host);
    host.last_reply_ms = 0;

    CHECK(link_host_read(&host, LINK_PAGE_CONTROL, 0, 1,
                         LINK_HOST_TIMEOUT_MS, &req));

    /* One millisecond later: the link is a second quiet, this request is
     * one millisecond old. */
    CHECK(link_host_tick(&host, LINK_HOST_TIMEOUT_MS + 1u));
    CHECK(host.escalated);
    CHECK_EQ(host.timeouts, 1u);          /* the abandon above, and no more */

    /* And the request is still this one's to wait for. */
    CHECK(link_host_pending(&host));

    /* Its own timeout is what ends it, a second after it was sent. */
    CHECK(link_host_tick(&host, LINK_HOST_TIMEOUT_MS * 2u + 1u));
    CHECK(!link_host_pending(&host));
    CHECK_EQ(host.timeouts, 2u);
}

TEST_CASE(a_host_left_pending_is_deaf_until_something_ticks_it)
{
    /*
     * Why the above matters, stated as the failure it caused: an outstanding
     * request refuses every later one, and a caller whose only tick lives
     * inside the wait it just left can never clear it. Polls stop, nothing
     * reaches the wire, and no timeout is ever counted -- which is what a
     * panel in the field reported, frozen at 1545 polls and 0 timeouts.
     */
    link_host_init(&host, 0);
    link_msg_t req;

    CHECK(link_host_read(&host, LINK_PAGE_CONTROL, 0, 1, 0, &req));
    CHECK(link_host_pending(&host));

    /* Every later request, at any time, for as long as it stands. */
    for (uint32_t t = 1; t < LINK_HOST_TIMEOUT_MS * 10u; t += 997u) {
        if (link_host_read(&host, LINK_PAGE_CONTROL, 0, 1, t, &req)) {
            T_FAIL("a second request was accepted while one was outstanding");
            return;
        }
    }
    CHECK_EQ(host.polls, 1u);
    CHECK_EQ(host.timeouts, 0u);

    /* The clock is the only way out, and one call is enough. */
    CHECK(link_host_tick(&host, LINK_HOST_TIMEOUT_MS + 1u));
    CHECK(!link_host_pending(&host));
    CHECK(link_host_read(&host, LINK_PAGE_CONTROL, 0, 1,
                         LINK_HOST_TIMEOUT_MS + 2u, &req));
    CHECK_EQ(host.polls, 2u);
}

/* And a request that never reached the wire is given up on directly, because
 * there is nothing coming and waiting out its timeout would refuse every
 * later request in the meantime. */
TEST_CASE(a_request_that_was_never_sent_can_be_abandoned)
{
    link_host_init(&host, 0);
    link_msg_t req;
    CHECK(link_host_read(&host, LINK_PAGE_BENCH, 0, 4, 0, &req));
    CHECK(host.pending);

    link_host_abandon(&host);
    CHECK(!host.pending);
    CHECK_EQ(host.timeouts, 1u);

    /* And the next one goes out immediately rather than waiting a second. */
    CHECK(link_host_read(&host, LINK_PAGE_BENCH, 0, 4, 1, &req));

    /* Abandoning nothing is not an event. */
    link_host_abandon(&host);
    link_host_abandon(NULL);
}

TEST_CASE(only_one_request_is_outstanding_at_a_time)
{
    link_host_init(&host, 0);
    link_msg_t req;
    CHECK(link_host_read(&host, LINK_PAGE_CONTROL, 0, 1, 0, &req));
    CHECK_EQ(link_host_read(&host, LINK_PAGE_CONTROL, 0, 1, 0, &req), false);
}

/*
 * A reply delayed past a timeout arrives after the host has moved on.
 * Accepting it would attribute one page's registers to another, silently and
 * with a valid frame.
 */
TEST_CASE(a_stale_reply_cannot_answer_the_current_question)
{
    link_host_init(&host, 0);
    link_msg_t req = { 0 }, got = { 0 };
    link_host_read(&host, LINK_PAGE_CONTROL, 0, 1, 0, &req);
    link_host_tick(&host, LINK_HOST_TIMEOUT_MS);          /* gave up */
    link_host_read(&host, LINK_PAGE_BENCH, 4, 2, 0, &req);

    /*
     * Each of these differs from the outstanding request in exactly one
     * field, so each can only be rejected by the check for that field.
     */
    link_msg_t wrong_page = { 0 };
    wrong_page.op = LINK_OP_DATA; wrong_page.page = LINK_PAGE_CONTROL;
    wrong_page.offset = 4; wrong_page.count = 2;
    CHECK(!link_host_accept(&host, &wrong_page, 1100, &got));

    link_msg_t wrong_offset = { 0 };
    wrong_offset.op = LINK_OP_DATA; wrong_offset.page = LINK_PAGE_BENCH;
    wrong_offset.offset = 0; wrong_offset.count = 2;
    CHECK(!link_host_accept(&host, &wrong_offset, 1100, &got));

    link_msg_t past_end = { 0 };
    past_end.op = LINK_OP_DATA; past_end.page = LINK_PAGE_BENCH;
    past_end.offset = 5; past_end.count = 2;   /* runs off the window */
    CHECK(!link_host_accept(&host, &past_end, 1100, &got));

    CHECK_EQ(host.mismatches, 3u);

    /*
     * A narrow reply *inside* the window is a different thing entirely: on a
     * bus that carries four registers to a frame, that is one piece of the
     * answer arriving.  It is not a mismatch and it is not an answer either --
     * the request stays outstanding until the window is full.
     */
    link_msg_t part = { 0 };
    part.op = LINK_OP_DATA; part.page = LINK_PAGE_BENCH;
    part.offset = 4; part.count = 1; part.regs[0] = 0x1111;
    CHECK(!link_host_accept(&host, &part, 1150, &got));
    CHECK_EQ(host.mismatches, 3u);   /* a fragment is not a fault */
    CHECK(host.pending);

    link_msg_t rest = { 0 };
    rest.op = LINK_OP_DATA; rest.page = LINK_PAGE_BENCH;
    rest.offset = 5; rest.count = 1; rest.regs[0] = 0x2222;
    CHECK(link_host_accept(&host, &rest, 1200, &got));
    CHECK(!host.pending);
    /* And the answer is the whole window, assembled from both pieces. */
    CHECK_EQ(got.offset, 4);
    CHECK_EQ(got.count, 2);
    CHECK_EQ(got.regs[0], 0x1111);
    CHECK_EQ(got.regs[1], 0x2222);
}

TEST_CASE(a_reply_of_the_wrong_shape_is_not_an_answer)
{
    link_host_init(&host, 0);
    link_msg_t req = { 0 }, got = { 0 };
    /* An ACK (acknowledge) does not answer a READ, and a DATA of the wrong
     * width does not answer the window that was asked for. */
    link_host_read(&host, LINK_PAGE_CONTROL, 0, 2, 0, &req);
    link_msg_t ack = { 0 };
    ack.op = LINK_OP_ACK; ack.page = LINK_PAGE_CONTROL;
    ack.offset = 0; ack.count = 2;
    CHECK(!link_host_accept(&host, &ack, 10, &got));

    link_msg_t narrow = { 0 };
    narrow.op = LINK_OP_DATA; narrow.page = LINK_PAGE_CONTROL;
    narrow.offset = 0; narrow.count = 1;
    CHECK(!link_host_accept(&host, &narrow, 10, &got));

    link_msg_t right = { 0 };
    right.op = LINK_OP_DATA; right.page = LINK_PAGE_CONTROL;
    right.offset = 0; right.count = 2;
    CHECK(link_host_accept(&host, &right, 10, &got));
}

/* A refusal is an answer.  The host stops waiting on a NACK (negative
 * acknowledge); a page it is not allowed to write would otherwise look
 * identical to a dead link. */
TEST_CASE(a_nack_answers_the_request_it_refuses)
{
    link_host_init(&host, 0);
    link_msg_t req = { 0 }, got = { 0 };
    const uint16_t v = 1;
    link_host_write(&host, LINK_PAGE_IDENTITY, 0, 1, &v, 0, &req);

    link_msg_t nack = { 0 };
    nack.op = LINK_OP_NACK; nack.page = LINK_PAGE_IDENTITY;
    nack.offset = 0; nack.count = 1; nack.regs[0] = LINK_NACK_READ_ONLY;
    CHECK(link_host_accept(&host, &nack, 5, &got));
    CHECK_EQ(host.nacks, 1u);
    CHECK(!host.pending);
}

TEST_CASE(the_host_watchdog_survives_the_millisecond_wrap)
{
    const uint32_t near_wrap = (uint32_t)0u - (LINK_HOST_TIMEOUT_MS / 2u);
    link_host_init(&host, near_wrap);

    CHECK(near_wrap + LINK_HOST_TIMEOUT_MS < near_wrap);

    /* Before the turnover -- the sample a naive comparison fails. */
    link_host_tick(&host, near_wrap + LINK_HOST_TIMEOUT_MS / 4u);
    CHECK(!host.escalated);

    link_host_tick(&host, near_wrap + LINK_HOST_TIMEOUT_MS - 1u);
    CHECK(!host.escalated);

    CHECK(link_host_tick(&host, near_wrap + LINK_HOST_TIMEOUT_MS));
    CHECK(host.escalated);
}

/* ------------------------------------------------------------ both together */

/*
 * End to end: when the wire dies, the IOmcu fails safe at 200ms,
 * 800ms before the panel escalates.
 */
TEST_CASE(the_coprocessor_gives_up_long_before_the_panel_does)
{
    fresh_dev(0);
    link_host_init(&host, 0);
    link_msg_t req;
        link_host_read(&host, LINK_PAGE_CONTROL, 0, 1, 0, &req);

    uint32_t dev_fired = 0, host_fired = 0;
    for (uint32_t t = 1; t <= 2000; ++t) {
        if (link_dev_tick(&dev, t) && dev_fired == 0) {
            dev_fired = t;
        }
        if (link_host_tick(&host, t) && host_fired == 0) {
            host_fired = t;
        }
    }
    CHECK_EQ(dev_fired, LINK_DEV_SILENCE_MS);
    CHECK_EQ(host_fired, LINK_HOST_TIMEOUT_MS);
    CHECK(dev_fired < host_fired);
}

TEST_CASE(silence_before_the_first_request_is_not_silence)
{
    /*
     * The IOmcu is awake a few hundred milliseconds before the panel
     * starts polling.  Counting that as a fault lit the panel's indicator
     * from power-on, on every bench, before anything had happened -- and a
     * warning that is always on is one nobody reads.
     */
    link_dev_t d;
    link_dev_init(&d, k_pages, 1, NULL, 0);

    /* Long past the timeout, with nothing ever received. */
    CHECK(!link_dev_tick(&d, LINK_DEV_SILENCE_MS * 10u));
    CHECK(!d.failsafe);

    /* One request, and the watchdog means something from then on. */
    link_msg_t req = { 0 };
    req.op = LINK_OP_READ; req.page = LINK_PAGE_CONTROL;
    req.offset = 0; req.count = 1;
    link_msg_t reply;
    (void)link_dev_dispatch(&d, &req, &reply, 1000u);
    CHECK(!link_dev_tick(&d, 1000u + LINK_DEV_SILENCE_MS - 1u));
    CHECK(link_dev_tick(&d, 1000u + LINK_DEV_SILENCE_MS));
    CHECK(d.failsafe);
}

/*
 * A start is not a silence.  The device comes up out of failsafe, so STATUS
 * reports no link fault and the supply's ON is taken, and with its arm
 * latch set, so the ARM a panel goes on writing across an IOmcu
 * restart arms nothing.
 */
TEST_CASE(a_start_sets_the_arm_latch_and_not_the_failsafe)
{
    fresh_dev(1000);
    CHECK(!dev.failsafe);
    CHECK(!dev.silent);
    CHECK(link_dev_arm_latched(&dev));

    /* Traffic does not release it, and neither does time. */
    for (uint32_t t = 1000; t <= 3000; t += 50) {
        poll_at(t);
        CHECK(!link_dev_tick(&dev, t));
    }
    CHECK(link_dev_arm_latched(&dev));
    CHECK(!dev.failsafe);

    link_dev_clear_failsafe(&dev, 3000);
    CHECK(!link_dev_arm_latched(&dev));
}

TEST_CASE(the_silence_edge_sets_the_arm_latch_with_the_failsafe)
{
    fresh_dev(1000);
    link_dev_clear_failsafe(&dev, 1000);
    CHECK(!link_dev_arm_latched(&dev));

    CHECK(!link_dev_tick(&dev, 1000 + LINK_DEV_SILENCE_MS - 1));
    CHECK(!link_dev_arm_latched(&dev));
    CHECK(link_dev_tick(&dev, 1000 + LINK_DEV_SILENCE_MS));
    CHECK(dev.failsafe);
    CHECK(link_dev_arm_latched(&dev));

    /* Traffic returns: both stay until the clear, which lifts both. */
    poll_at(2000);
    CHECK(dev.failsafe);
    CHECK(link_dev_arm_latched(&dev));
    link_dev_clear_failsafe(&dev, 2000);
    CHECK(!dev.failsafe);
    CHECK(!link_dev_arm_latched(&dev));

    /* And across the millisecond wrap. */
    fresh_dev(0xFFFFFF80u);
    link_dev_clear_failsafe(&dev, 0xFFFFFF80u);
    CHECK(!link_dev_tick(&dev, 0xFFFFFF80u + LINK_DEV_SILENCE_MS - 1u));
    CHECK(!link_dev_arm_latched(&dev));
    CHECK(link_dev_tick(&dev, 0xFFFFFF80u + LINK_DEV_SILENCE_MS));
    CHECK(link_dev_arm_latched(&dev));
}

TEST_CASE(the_arm_latch_can_be_set_without_a_failsafe)
{
    fresh_dev(0);
    link_dev_clear_failsafe(&dev, 0);
    link_dev_latch_arm(&dev);
    CHECK(link_dev_arm_latched(&dev));
    CHECK(!dev.failsafe);                 /* STATUS and the supply's gate */
    CHECK(!dev.silent);
    link_dev_latch_arm(&dev);             /* again: still one latch */
    link_dev_clear_failsafe(&dev, 10);
    CHECK(!link_dev_arm_latched(&dev));

    /* A null device is latched and takes no latch. */
    link_dev_latch_arm(NULL);
    CHECK(link_dev_arm_latched(NULL));
}

/*
 * A request applied by a caller on this end that is not the link (the
 * bench console) is answered as the link's is, and holds nothing off: the
 * silence edge comes when it would have come without it, and a silence
 * already latched stays.
 */
TEST_CASE(an_applied_request_does_not_feed_the_watchdog)
{
    link_msg_t req = { 0 };
    link_msg_t reply;
    uint32_t requests;

    fresh_dev(0);
    requests = dev.requests;

    req.op = LINK_OP_WRITE;
    req.page = LINK_PAGE_CONTROL;
    req.offset = LINK_CT_THROTTLE;
    req.count = 1;
    req.regs[0] = 123u;
    for (uint32_t t = 0; t < LINK_DEV_SILENCE_MS; t += 10) {
        CHECK(link_dev_apply(&dev, &req, &reply));
        CHECK(!link_dev_tick(&dev, t));
    }
    CHECK_EQ(reply.op, LINK_OP_ACK);
    CHECK_EQ(reply.regs[0], 123u);
    CHECK_EQ(g_control[LINK_CT_THROTTLE], 123u);
    CHECK_EQ(dev.requests, requests);
    CHECK(link_dev_apply(&dev, &req, &reply));
    CHECK(link_dev_tick(&dev, LINK_DEV_SILENCE_MS));
    CHECK(dev.silent);
    CHECK(link_dev_apply(&dev, &req, &reply));
    CHECK(dev.silent);
    CHECK(dev.failsafe);
    /* Its refusals are the link's. */
    req.page = 0x7Fu;
    CHECK(link_dev_apply(&dev, &req, &reply));
    CHECK_EQ(reply.op, LINK_OP_NACK);
    CHECK_EQ(reply.regs[0], LINK_NACK_BAD_PAGE);
    req.page = LINK_PAGE_CONTROL;
    req.offset = LINK_CT_COUNT - 1u;
    req.count = 2;
    CHECK(link_dev_apply(&dev, &req, &reply));
    CHECK_EQ(reply.regs[0], LINK_NACK_BAD_RANGE);
    CHECK(!link_dev_apply(NULL, &req, &reply));
    CHECK(!link_dev_apply(&dev, NULL, &reply));
    CHECK(!link_dev_apply(&dev, &req, NULL));
}

int main(void)
{
    RUN(the_coprocessor_fails_safe_after_two_hundred_milliseconds);
    RUN(the_failsafe_edge_is_reported_exactly_once);
    RUN(polling_keeps_the_coprocessor_alive);
    RUN(traffic_returning_does_not_lift_the_failsafe);
    RUN(only_the_magic_value_clears_the_failsafe);
    RUN(the_coprocessor_watchdog_survives_the_millisecond_wrap);
    RUN(the_host_escalates_after_one_second);
    RUN(the_host_is_the_more_patient_of_the_two);
    RUN(a_reply_resets_the_host_and_its_escalation);
    RUN(every_timeout_releases_its_request_not_only_the_first);
    RUN(escalation_alone_does_not_end_a_request);
    RUN(a_host_left_pending_is_deaf_until_something_ticks_it);
    RUN(a_request_that_was_never_sent_can_be_abandoned);
    RUN(only_one_request_is_outstanding_at_a_time);
    RUN(a_stale_reply_cannot_answer_the_current_question);
    RUN(a_reply_of_the_wrong_shape_is_not_an_answer);
    RUN(a_nack_answers_the_request_it_refuses);
    RUN(the_host_watchdog_survives_the_millisecond_wrap);
    RUN(the_coprocessor_gives_up_long_before_the_panel_does);
    RUN(silence_before_the_first_request_is_not_silence);
    RUN(a_start_sets_the_arm_latch_and_not_the_failsafe);
    RUN(the_silence_edge_sets_the_arm_latch_with_the_failsafe);
    RUN(the_arm_latch_can_be_set_without_a_failsafe);
    RUN(an_applied_request_does_not_feed_the_watchdog);
    return test_summary("link_watchdog");
}
