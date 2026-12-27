/**
 * @file
 * @brief The CAN (Controller Area Network) echo self-test, run against a
 *         simulated bus that can lose, delay, corrupt and reorder.
 *
 * Both ends are here, talking to each other through a bus this file controls,
 * so every fault a bring-up can meet is constructed rather than waited for.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <string.h>

#include "greatest.h"
#include "tick_wrap.h"

#include "can_selftest.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "supply_page.h"

/* A bus with faults in it.  Frames go in one end and come out the other,
 * or do not. */
typedef struct {
    bool     drop_next;
    bool     flip_a_bit;
    bool     deaf;          /* the far end is not listening at all */
    uint32_t delivered;
} bus_t;

/* Run one probe/echo exchange.  Returns the milliseconds it consumed. */
static uint32_t exchange(can_selftest_t *st, bus_t *bus, uint32_t *now_ms)
{
    link_can_frame_t probe;
    if (!can_selftest_probe(st, *now_ms, &probe)) {
        return 0;
    }

    link_can_frame_t echo;
    bool got = false;
    if (!bus->deaf && !bus->drop_next && can_selftest_echo(&probe, &echo)) {
        if (bus->flip_a_bit) {
            echo.data[4] ^= 0x08u;
        }
        got = true;
        ++bus->delivered;
    }
    bus->drop_next = false;
    bus->flip_a_bit = false;

    if (got) {
        *now_ms += 1;
        can_selftest_rx(st, &echo, 400u);
    } else {
        *now_ms += st->timeout_ms;
        can_selftest_tick(st, *now_ms);
    }
    return 1;
}

static can_selftest_verdict_t run(can_selftest_t *st, bus_t *bus, int n)
{
    uint32_t now = 1000;
    for (int i = 0; i < n; ++i) {
        exchange(st, bus, &now);
    }
    return can_selftest_verdict(st);
}

TEST_CASE(a_good_bus_echoes_everything_and_says_so)
{
    can_selftest_t st;
    bus_t bus;
    can_selftest_init(&st, 50);
    memset(&bus, 0, sizeof(bus));

    CHECK_EQ(run(&st, &bus, 20), CAN_SELFTEST_OK);
    CHECK_EQ(st.sent, 20);
    CHECK_EQ(st.echoed, 20);
    CHECK_EQ(st.corrupt, 0);
    CHECK_EQ(st.timed_out, 0);
    CHECK_STR_EQ(can_selftest_text(CAN_SELFTEST_OK),
                 "every probe came back intact");
}

/* No verdict before there is evidence for one: the first
 * CAN_SELFTEST_MIN_PROBES - 1 probes report RUNNING. */
TEST_CASE(no_verdict_before_enough_probes)
{
    can_selftest_t st;
    bus_t bus;
    can_selftest_init(&st, 50);
    memset(&bus, 0, sizeof(bus));
    bus.deaf = true;

    uint32_t now = 1000;
    for (unsigned i = 0; i < CAN_SELFTEST_MIN_PROBES - 1u; ++i) {
        exchange(&st, &bus, &now);
        if (can_selftest_verdict(&st) != CAN_SELFTEST_RUNNING) {
            T_FAIL("a verdict after %u probes", i + 1u);
        }
    }
    exchange(&st, &bus, &now);
    CHECK_EQ(can_selftest_verdict(&st), CAN_SELFTEST_SILENT);
}

/*
 * Silence is reported as silence.  A dead bus also times out on every probe,
 * so the timeout count is the largest number and not the verdict.
 */
TEST_CASE(a_silent_bus_is_reported_as_silent_not_as_timeouts)
{
    can_selftest_t st;
    bus_t bus;
    can_selftest_init(&st, 50);
    memset(&bus, 0, sizeof(bus));
    bus.deaf = true;

    CHECK_EQ(run(&st, &bus, 12), CAN_SELFTEST_SILENT);
    CHECK_EQ(st.echoed, 0);
    CHECK_EQ(st.timed_out, 12);
    CHECK(can_selftest_hint(CAN_SELFTEST_SILENT)[0] != '\0');
}

/*
 * One altered bit outranks any number of good frames.  Corruption on CAN
 * means the bit timing or the termination is wrong, whatever the ratio.
 */
TEST_CASE(one_altered_bit_outranks_a_hundred_good_frames)
{
    can_selftest_t st;
    bus_t bus;
    can_selftest_init(&st, 50);
    memset(&bus, 0, sizeof(bus));

    uint32_t now = 1000;
    for (int i = 0; i < 40; ++i) {
        if (i == 17) {
            bus.flip_a_bit = true;
        }
        exchange(&st, &bus, &now);
    }
    CHECK_EQ(st.corrupt, 1);
    CHECK_EQ(st.echoed, 39);
    CHECK_EQ(can_selftest_verdict(&st), CAN_SELFTEST_CORRUPT);
}

/*
 * A marginal bus drops some frames and alters others.  Loss is the larger
 * count and points at cable length and terminators; corruption points at the
 * bit timing, so corruption is the verdict.
 */
TEST_CASE(corruption_outranks_loss_when_a_bus_does_both)
{
    can_selftest_t st;
    bus_t bus;
    can_selftest_init(&st, 50);
    memset(&bus, 0, sizeof(bus));

    uint32_t now = 1000;
    for (int i = 0; i < 40; ++i) {
        if (i % 5 == 0) {
            bus.drop_next = true;      /* lots of loss ... */
        } else if (i == 23) {
            bus.flip_a_bit = true;     /* ... and one altered bit */
        }
        exchange(&st, &bus, &now);
    }
    CHECK(st.timed_out > 4);           /* loss is the louder number */
    CHECK_EQ(st.corrupt, 1);           /* corruption is the rarer one */
    CHECK_EQ(can_selftest_verdict(&st), CAN_SELFTEST_CORRUPT);
}

/*
 * Loss with bus errors and loss without them are different faults.
 *
 * A frame corrupted on the wire is counted by the controller that saw it.  A
 * frame dropped because nobody read it in time arrives intact and is counted
 * by nothing.  The first is termination, timing or cable length; the second
 * is a receive buffer that overran.  The verdicts differ, and the hint for
 * the second does not mention the wire.
 */
TEST_CASE(loss_with_bus_errors_and_loss_without_are_different_faults)
{
    for (int with_errors = 0; with_errors <= 1; ++with_errors) {
        can_selftest_t st;
        bus_t bus;
        can_selftest_init(&st, 50);
        memset(&bus, 0, sizeof(bus));

        uint32_t now = 1000;
        for (int i = 0; i < 40; ++i) {
            if (i % 9 == 0) {
                bus.drop_next = true;
            }
            exchange(&st, &bus, &now);
        }
        /* The controller's own count, which only the transport can supply. */
        st.bus_errors = with_errors ? 17u : 0u;

        CHECK(st.timed_out > 0);
        CHECK(st.echoed > 0);
        CHECK_EQ(st.corrupt, 0);

        const can_selftest_verdict_t want = with_errors ? CAN_SELFTEST_LOSSY
                                                        : CAN_SELFTEST_DROPPED;
        if (can_selftest_verdict(&st) != want) {
            T_FAIL("%s bus errors: wrong verdict",
                   with_errors ? "with" : "without");
        }
    }

    /* And the hint for the no-error case must not mention the wire, because
     * the absence of bus errors is evidence the wire is fine. */
    const char *h = can_selftest_hint(CAN_SELFTEST_DROPPED);
    CHECK(h[0] != '\0');
    CHECK(strstr(h, "terminator") == NULL);
    CHECK(strstr(h, "not a wiring fault") != NULL);
}

/* Corruption outranks both: a frame that arrives altered is a wire fault
 * whatever the counters say about the ones that did not. */
TEST_CASE(corruption_outranks_a_clean_bus_losing_frames)
{
    can_selftest_t st;
    bus_t bus;
    can_selftest_init(&st, 50);
    memset(&bus, 0, sizeof(bus));

    uint32_t now = 1000;
    for (int i = 0; i < 40; ++i) {
        if (i % 9 == 0) { bus.drop_next = true; }
        else if (i == 23) { bus.flip_a_bit = true; }
        exchange(&st, &bus, &now);
    }
    st.bus_errors = 0;
    CHECK_EQ(can_selftest_verdict(&st), CAN_SELFTEST_CORRUPT);
}

/*
 * A bus whose every echo arrives past the timeout is not a silent bus: it
 * answers every probe, and the timeout is too tight for it.  The verdict is
 * not SILENT.
 */
TEST_CASE(a_bus_that_is_merely_late_is_not_reported_as_silent)
{
    can_selftest_t st;
    can_selftest_init(&st, 50);

    uint32_t now = 1000;
    for (int i = 0; i < 12; ++i) {
        link_can_frame_t probe, echo;
        CHECK(can_selftest_probe(&st, now, &probe));
        CHECK(can_selftest_echo(&probe, &echo));
        now += st.timeout_ms + 10u;      /* it answers, but too late */
        can_selftest_tick(&st, now);
        can_selftest_rx(&st, &echo, 60000);
    }
    CHECK_EQ(st.echoed, 0u);
    CHECK_EQ(st.corrupt, 0u);
    CHECK(st.stale > 0);
    if (can_selftest_verdict(&st) == CAN_SELFTEST_SILENT) {
        T_FAIL("a bus answering every probe was reported as silent");
    }
}

/*
 * An echo of a probe already given up on is stale, not corrupt.  A bus slower
 * than the timeout produces these; the remedy is a longer timeout, not the
 * terminators.
 */
TEST_CASE(a_late_echo_is_stale_rather_than_corrupt)
{
    can_selftest_t st;
    can_selftest_init(&st, 50);

    link_can_frame_t probe, echo;
    CHECK(can_selftest_probe(&st, 1000, &probe));
    CHECK(can_selftest_echo(&probe, &echo));

    /* It times out ... */
    CHECK(can_selftest_tick(&st, 1060));
    CHECK_EQ(st.timed_out, 1);
    /* ... and then the answer arrives. */
    CHECK(can_selftest_rx(&st, &echo, 60000));
    CHECK_EQ(st.stale, 1);
    CHECK_EQ(st.corrupt, 0);
    CHECK_EQ(st.echoed, 0);
}

/*
 * The payload is checked, not only the sequence number.  An echo with the
 * right sequence and the wrong body is what a marginal sample point produces.
 */
TEST_CASE(the_whole_payload_is_checked_and_not_just_the_sequence)
{
    can_selftest_t st;
    can_selftest_init(&st, 50);

    link_can_frame_t probe, echo;
    CHECK(can_selftest_probe(&st, 1000, &probe));
    CHECK(can_selftest_echo(&probe, &echo));
    echo.data[7] ^= 0x01u;              /* sequence intact, body altered */
    CHECK(can_selftest_rx(&st, &echo, 400));
    CHECK_EQ(st.corrupt, 1);
    CHECK_EQ(st.echoed, 0);

    /* And a short frame is corruption too, not a different kind of event. */
    can_selftest_init(&st, 50);
    CHECK(can_selftest_probe(&st, 1000, &probe));
    CHECK(can_selftest_echo(&probe, &echo));
    echo.dlc = 4;
    CHECK(can_selftest_rx(&st, &echo, 400));
    CHECK_EQ(st.corrupt, 1);
}

/*
 * The probes cycle through 0x00, 0xFF, 0x55 and 0xAA bodies.  CAN stuffs a
 * bit after five equal bits, so long runs of one polarity are what a marginal
 * bus fails on.
 */
TEST_CASE(the_probes_cycle_through_the_patterns_that_stress_stuffing)
{
    can_selftest_t st;
    can_selftest_init(&st, 50);
    bool seen_00 = false, seen_ff = false, seen_55 = false, seen_aa = false;

    uint32_t now = 1000;
    for (int i = 0; i < 8; ++i) {
        link_can_frame_t p;
        CHECK(can_selftest_probe(&st, now, &p));
        CHECK_EQ(p.dlc, 8);
        switch (p.data[2]) {
        case 0x00: seen_00 = true; break;
        case 0xFF: seen_ff = true; break;
        case 0x55: seen_55 = true; break;
        case 0xAA: seen_aa = true; break;
        default: T_FAIL("probe %d carried an unplanned pattern 0x%02X",
                        i, p.data[2]); break;
        }
        /* The body is one pattern throughout, which is what makes a long run
         * long. */
        for (int b = 3; b < 8; ++b) {
            CHECK_EQ(p.data[b], p.data[2]);
        }
        link_can_frame_t e;
        CHECK(can_selftest_echo(&p, &e));
        can_selftest_rx(&st, &e, 400);
        now += 1;
    }
    CHECK(seen_00 && seen_ff && seen_55 && seen_aa);
}

/* One probe outstanding at a time, so a loss is attributed to the probe that
 * was lost rather than to whichever reply arrives next. */
TEST_CASE(only_one_probe_is_in_flight_at_a_time)
{
    can_selftest_t st;
    can_selftest_init(&st, 50);
    link_can_frame_t a, b;
    CHECK(can_selftest_probe(&st, 1000, &a));
    CHECK_EQ(can_selftest_probe(&st, 1000, &b), false);
    CHECK_EQ(can_selftest_probe(&st, 1040, &b), false);   /* still waiting */
    CHECK(can_selftest_tick(&st, 1050));
    CHECK(can_selftest_probe(&st, 1050, &b));   /* released by the timeout */
    CHECK(b.data[0] != a.data[0] || b.data[1] != a.data[1]);
}

/*
 * Probes and echoes carry the lowest priority on the bus and a page the map
 * does not use, so they never delay a control write.
 */
TEST_CASE(the_probes_never_outrank_real_traffic)
{
    can_selftest_t st;
    can_selftest_init(&st, 50);
    link_can_frame_t p, e;
    CHECK(can_selftest_probe(&st, 1000, &p));
    CHECK(can_selftest_echo(&p, &e));

    const uint32_t control = link_can_id(LINK_CAN_PRIO_CONTROL, LINK_OP_WRITE,
                                         LINK_PAGE_CONTROL, 0, 1);
    const uint32_t telemetry = link_can_id(LINK_CAN_PRIO_NORMAL, LINK_OP_READ,
                                           LINK_PAGE_BENCH, 0, 13);
    CHECK(p.id > control);
    CHECK(p.id > telemetry);
    CHECK(e.id > control);
    CHECK(e.id > telemetry);

    /* And on a page nothing else uses, so no dispatcher can mistake it for
     * register traffic. */
    uint8_t page = 0;
    link_can_id_split(p.id, NULL, NULL, &page, NULL, NULL);
    CHECK_EQ(page, CAN_SELFTEST_PAGE);
    CHECK(page != LINK_PAGE_BENCH && page != LINK_PAGE_CONTROL
          && page != LINK_PAGE_STATUS && page != LINK_PAGE_IDENTITY
          && page != LINK_PAGE_LIMITS && page != LINK_PAGE_FAILSAFE);
}

/* Unrelated traffic is not counted as anything. */
TEST_CASE(unrelated_traffic_is_ignored_rather_than_miscounted)
{
    can_selftest_t st;
    can_selftest_init(&st, 50);
    link_can_frame_t p;
    CHECK(can_selftest_probe(&st, 1000, &p));

    link_can_frame_t other;
    memset(&other, 0, sizeof(other));
    other.id = link_can_id(LINK_CAN_PRIO_NORMAL, LINK_OP_DATA,
                           LINK_PAGE_BENCH, 0, 4);
    other.dlc = 8;
    CHECK_EQ(can_selftest_rx(&st, &other, 400), false);
    CHECK_EQ(st.corrupt, 0);
    CHECK_EQ(st.stale, 0);
    CHECK_EQ(st.echoed, 0);
    CHECK(st.waiting);   /* still waiting for its own */

    /* And the responder does not echo it either. */
    link_can_frame_t e;
    CHECK_EQ(can_selftest_echo(&other, &e), false);
}

TEST_CASE(the_round_trip_keeps_its_extremes)
{
    can_selftest_t st;
    can_selftest_init(&st, 50);
    const uint32_t us[] = { 900, 400, 1500, 600 };
    uint32_t now = 1000;
    for (size_t i = 0; i < sizeof(us) / sizeof(us[0]); ++i) {
        link_can_frame_t p, e;
        CHECK(can_selftest_probe(&st, now, &p));
        CHECK(can_selftest_echo(&p, &e));
        CHECK(can_selftest_rx(&st, &e, us[i]));
        now += 1;
    }
    CHECK_EQ(st.rtt_min_us, 400);
    CHECK_EQ(st.rtt_max_us, 1500);
}

/*
 * The far end's counters cross the bus, so one console shows both halves of a
 * fault.
 */
TEST_CASE(the_far_ends_counters_survive_the_round_trip)
{
    const can_remote_status_t sent = {
        .up = true, .tx_errors = 128, .rx_errors = 3, .flags = 0xC0,
        .echoes = 51234, .overflows = 7,
    };
    link_can_frame_t req, rsp;
    CHECK(can_selftest_status_request(&req));
    CHECK_EQ(req.dlc, 0);            /* the whole question is its address */
    CHECK(can_selftest_status_reply(&req, &sent, &rsp));
    CHECK_EQ(rsp.dlc, 8);

    can_remote_status_t got;
    memset(&got, 0, sizeof(got));
    CHECK(can_selftest_status_parse(&rsp, &got));
    CHECK_EQ(got.up, true);
    CHECK_EQ(got.tx_errors, 128);
    CHECK_EQ(got.rx_errors, 3);
    CHECK_EQ(got.flags, 0xC0);
    CHECK_EQ(got.echoes, 51234);     /* past a byte, so the order matters */
    CHECK_EQ(got.overflows, 7);

    /* A far end that never came up says so, and says it distinctly from one
     * that came up with nothing to report. */
    const can_remote_status_t down = { .up = false };
    CHECK(can_selftest_status_reply(&req, &down, &rsp));
    CHECK(can_selftest_status_parse(&rsp, &got));
    CHECK_EQ(got.up, false);
}

/*
 * The status exchange shares a page with the echo test.  Neither responder
 * answers the other's frames, and a status reply is not counted as an echo.
 */
TEST_CASE(status_and_echo_traffic_do_not_answer_each_other)
{
    can_selftest_t st;
    can_selftest_init(&st, 50);

    link_can_frame_t probe, echo, sreq, srsp;
    const can_remote_status_t rs = { .up = true, .echoes = 9 };
    CHECK(can_selftest_probe(&st, 1000, &probe));
    CHECK(can_selftest_status_request(&sreq));
    CHECK(probe.id != sreq.id);

    /* The echo responder ignores a status request ... */
    CHECK_EQ(can_selftest_echo(&sreq, &echo), false);
    /* ... and the status responder ignores a probe. */
    CHECK_EQ(can_selftest_status_reply(&probe, &rs, &srsp), false);

    /* A status reply is not an echo, and does not disturb an outstanding
     * probe or get counted as anything. */
    CHECK(can_selftest_status_reply(&sreq, &rs, &srsp));
    CHECK_EQ(can_selftest_rx(&st, &srsp, 400), false);
    CHECK_EQ(st.echoed, 0);
    CHECK_EQ(st.corrupt, 0);
    CHECK_EQ(st.stale, 0);
    CHECK(st.waiting);

    /* And an echo is not a status. */
    can_remote_status_t junk;
    CHECK(can_selftest_echo(&probe, &echo));
    CHECK_EQ(can_selftest_status_parse(&echo, &junk), false);
}

/* Both stay at the lowest priority, so leaving the diagnostics running cannot
 * delay anything the bench actually does. */
TEST_CASE(the_status_exchange_never_outranks_real_traffic)
{
    link_can_frame_t sreq, srsp;
    const can_remote_status_t rs = { .up = true };
    CHECK(can_selftest_status_request(&sreq));
    CHECK(can_selftest_status_reply(&sreq, &rs, &srsp));
    const uint32_t control = link_can_id(LINK_CAN_PRIO_CONTROL, LINK_OP_WRITE,
                                         LINK_PAGE_CONTROL, 0, 1);
    const uint32_t telemetry = link_can_id(LINK_CAN_PRIO_NORMAL, LINK_OP_READ,
                                           LINK_PAGE_BENCH, 0, 13);
    CHECK(sreq.id > control);
    CHECK(sreq.id > telemetry);
    CHECK(srsp.id > control);
    CHECK(srsp.id > telemetry);
}

/*
 * The far end's counter runs from its own boot, so only the difference across
 * the measurement is compared.  A far end powered through several panel
 * reboots is thousands of echoes ahead on a run where every probe came back.
 */
TEST_CASE(the_far_ends_counter_is_read_as_a_difference_not_a_total)
{
    /* 2144 answered, 2144 heard, and a counter that started at 10038 because
     * the far end had been up longer: no loss. */
    CHECK_EQ(can_selftest_return_loss(10038, 12182, 2144), 0);

    /* Compared as absolutes, the same numbers claim over 9000 lost. */
    CHECK(12182u - 2144u > 9000u);

    /* A real return-path fault is still caught: answered a hundred, heard
     * sixty. */
    CHECK_EQ(can_selftest_return_loss(100, 200, 60), 40);

    /* Sixteen bits, and it wraps.  136 answered across the turnover. */
    CHECK_EQ(can_selftest_return_loss(65500, 100, 136), 0);
    CHECK_EQ(can_selftest_return_loss(65500, 100, 36), 100);

    /* A probe in flight at either edge is the measurement's own resolution,
     * not a fault -- but three missing is. */
    CHECK_EQ(can_selftest_return_loss(0, 102, 100), 0);
    CHECK_EQ(can_selftest_return_loss(0, 103, 100), 3);

    /* Hearing more than the far end answered is not negative loss. */
    CHECK_EQ(can_selftest_return_loss(0, 100, 200), 0);
}

TEST_CASE(null_arguments_are_refused_rather_than_dereferenced)
{
    can_selftest_t st;
    link_can_frame_t f;
    memset(&f, 0, sizeof(f));
    can_selftest_init(NULL, 50);
    can_selftest_init(&st, 0);
    CHECK(st.timeout_ms > 0);   /* a zero timeout would never wait at all */
    CHECK_EQ(can_selftest_probe(NULL, 0, &f), false);
    CHECK_EQ(can_selftest_probe(&st, 0, NULL), false);
    CHECK_EQ(can_selftest_rx(NULL, &f, 0), false);
    CHECK_EQ(can_selftest_rx(&st, NULL, 0), false);
    CHECK_EQ(can_selftest_tick(NULL, 0), false);
    CHECK_EQ(can_selftest_verdict(NULL), CAN_SELFTEST_RUNNING);
    CHECK_EQ(can_selftest_echo(NULL, &f), false);
    CHECK_EQ(can_selftest_echo(&f, NULL), false);
    can_remote_status_t rs;
    CHECK_EQ(can_selftest_status_request(NULL), false);
    CHECK_EQ(can_selftest_status_reply(NULL, NULL, NULL), false);
    CHECK_EQ(can_selftest_status_parse(NULL, &rs), false);
    CHECK_EQ(can_selftest_status_parse(&f, NULL), false);
    CHECK(can_selftest_text(CAN_SELFTEST_OK)[0] != '\0');
    CHECK(can_selftest_hint((can_selftest_verdict_t)99)[0] == '\0');
}

/* A probe is waited for until its timeout and not 1ms less, wherever the
 * clock is: nothing times out at 1ms or at 49ms of 50, the probe is given
 * up at 50ms, and the next one goes out then. */
static void a_probe_is_given_up_at_its_timeout(uint32_t t0)
{
    can_selftest_t st;
    can_selftest_init(&st, 50);
    link_can_frame_t a, b;
    CHECK(can_selftest_probe(&st, t0, &a));
    CHECK(!can_selftest_tick(&st, t0 + 1u));
    CHECK(!can_selftest_tick(&st, t0 + 49u));
    CHECK_EQ(st.timed_out, 0);
    CHECK_EQ(can_selftest_probe(&st, t0 + 49u, &b), false);
    CHECK(can_selftest_tick(&st, t0 + 50u));
    CHECK_EQ(st.timed_out, 1);
    CHECK(can_selftest_probe(&st, t0 + 50u, &b));
}

TEST_CASE(a_probe_times_out_at_its_timeout_across_the_tick_wrap)
{
    at_tick_0_and_before_the_wrap(a_probe_is_given_up_at_its_timeout, 25u);
}

/*
 * The start-up waits for the far end until it answers or the bound passes,
 * and the bound outlasts the IOmcu's supply boot-off: an IOmcu that opens
 * CAN only after the PD mini read off is still waited for.
 */
TEST_CASE(the_wait_for_the_far_end_ends_at_an_answer_or_its_bound)
{
    CHECK(can_selftest_wait_more(0u, false));
    CHECK(can_selftest_wait_more(CAN_SELFTEST_WAIT_MS - 1u, false));
    CHECK(!can_selftest_wait_more(CAN_SELFTEST_WAIT_MS, false));
    CHECK(!can_selftest_wait_more(UINT32_MAX, false));
    CHECK(!can_selftest_wait_more(0u, true));
    CHECK(!can_selftest_wait_more(CAN_SELFTEST_WAIT_MS - 1u, true));
    CHECK(CAN_SELFTEST_WAIT_MS >= SUPPLY_PAGE_BOOT_OFF_MS + 1000u);
}

int main(void)
{
    RUN(a_good_bus_echoes_everything_and_says_so);
    RUN(the_wait_for_the_far_end_ends_at_an_answer_or_its_bound);
    RUN(no_verdict_before_enough_probes);
    RUN(a_silent_bus_is_reported_as_silent_not_as_timeouts);
    RUN(one_altered_bit_outranks_a_hundred_good_frames);
    RUN(corruption_outranks_loss_when_a_bus_does_both);
    RUN(loss_with_bus_errors_and_loss_without_are_different_faults);
    RUN(corruption_outranks_a_clean_bus_losing_frames);
    RUN(a_bus_that_is_merely_late_is_not_reported_as_silent);
    RUN(a_late_echo_is_stale_rather_than_corrupt);
    RUN(the_whole_payload_is_checked_and_not_just_the_sequence);
    RUN(the_probes_cycle_through_the_patterns_that_stress_stuffing);
    RUN(only_one_probe_is_in_flight_at_a_time);
    RUN(the_probes_never_outrank_real_traffic);
    RUN(unrelated_traffic_is_ignored_rather_than_miscounted);
    RUN(the_round_trip_keeps_its_extremes);
    RUN(the_far_ends_counters_survive_the_round_trip);
    RUN(the_far_ends_counter_is_read_as_a_difference_not_a_total);
    RUN(status_and_echo_traffic_do_not_answer_each_other);
    RUN(the_status_exchange_never_outranks_real_traffic);
    RUN(null_arguments_are_refused_rather_than_dereferenced);
    RUN(a_probe_times_out_at_its_timeout_across_the_tick_wrap);
    return test_summary("can_selftest");
}
