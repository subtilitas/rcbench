/**
 * @file test_plane_batch_node_halt.c
 * @brief A STOP at every 10ms of a plane's batch on an RSN9 that takes the
 *        panel's hold: the panel's own model against the node's own modules
 *        (node_core_far.h), the bench's one state and the ACCEPT ask between
 *        them.
 *
 * The rule: after a STOP, pressed on the node or on the panel, nothing of the
 * row, the preparation or the step goes on.  No ON, no higher set point, no
 * ARM and no other port without a new 2s hold, also once a person has reset
 * the panel's STOP and the link is accepted again.
 *
 * The failures this is about: an ACCEPT that the panel sends by itself ends
 * the node's STOP; the row of CENTER, the set-up of a port or the batch does
 * not see it and goes on.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "plane_batch_core_rig.h"

#include "../../shared/ui/servo_run_int.h"

/** @brief This process's quarter of the moments, 0 to 3. */
static unsigned s_part;

/** @brief Who presses STOP, and whether the panel's is reset after it. */
typedef enum { H_NODE, H_PANEL, H_NODE_RESET, H_PANEL_RESET, H_COUNT } halt_t;

/** @brief A STOP now, @p in_ms into the next 20ms, and what follows it for
 *         @p ms.  @param at When, for the report. */
static void halted(halt_t h, uint32_t in_ms, uint32_t ms, uint32_t at)
{
    const bool node = h == H_NODE || h == H_NODE_RESET;
    const bool resets = h == H_NODE_RESET || h == H_PANEL_RESET;
    core_count_from_stop();
    if (node) {
        core_stop(in_ms);
    } else {
        if (in_ms != 0u) {
            run_for(in_ms);
        }
        servo_screen_stop_pressed(true);
        run_stop(true);
        svs_run_stopped();
    }
    bn_ms(700u);
    const core_did_t mid = *core_did();
    const bool latched = run.stopped;
    if (resets) {
        reset();
    }
    bn_ms(ms);
    const core_did_t d = *core_did();
    bool next = false;
    const uint8_t page = core_page(&next);
    /* The ACCEPT follows the reset, where a port still needs the node. */
    const unsigned acc = resets && servo_run_node_need(SCREEN_PLANE) != 0u;
    if (d.ons + d.raises + d.arms + d.cards != 0u || mid.accepts != 0u
        || !latched || (d.accepts != acc && d.accepts != (resets ? 1u : 0u)) || !np_off()
        || svs_row_on_node() || page != 0u || servo_run_node_go(NULL)) {
        T_FAIL("%s at %u+%ums: %u ONs, %u raises, %u ARMs, %u cards, %u then "
               "%u ACCEPTs, latched %d, off %d, row %d, page %u",
               node ? "node" : "panel", (unsigned)at, (unsigned)in_ms, d.ons,
               d.raises, d.arms, d.cards, mid.accepts, d.accepts, latched,
               np_off(), svs_row_on_node(), page);
    }
    CHECK(!core_thr_ok());              /* this link worked by grants */
    if (node && !svs_seq_busy() && servo_run_row_cut() != SERVO_RUN_C_NONE) {
        CHECK_EQ(servo_run_row_cut(), SERVO_RUN_C_NODE_STOP);
    }
}

/** @brief After a STOP and its reset a new hold starts the step again.
 *  @param at When the STOP came, for the report. */
static void held_again(uint32_t at)
{
    core_count_from_stop();
    core_stop(0u);
    bn_ms(700u);
    reset();
    for (int i = 0; i < 300 && pb_driven(); ++i) {
        bn_ms(100u);
    }
    if (pb.b.step == (uint8_t)PLANE_STEP_RESULT) {
        bn_tap(PLANE_C_REPEAT, 0);
    }
    if (!bn_ready()) {
        T_FAIL("STOP at %ums: not ready again", (unsigned)at);
        return;
    }
    CHECK_EQ(core_did()->ons, 0u);
    bn_hold();
    CHECK(pb_driven());
    CHECK(bn_run_out());
    CHECK(core_did()->ons >= 2u);
    CHECK(core_did()->arms >= 1u);
    CHECK_EQ(core_did()->cards, 0u);
}

/** @brief What the hold just done drives, to its end, with a STOP at every
 *         10ms of it.
 *  @param part Of the moments every fourth, from this one on.
 *  @return How many there were. */
static unsigned every_10ms(unsigned part)
{
    unsigned n = 0u;
    for (uint32_t at = 0u; pb_driven() && at < 900000u; at += 20u) {
        for (uint32_t in = 0u; in <= 10u; in += 10u) {
            const unsigned i = n++;
            if (i % 4u != part) {
                continue;
            }
            const halt_t h = (halt_t)((i / 4u) % (unsigned)H_COUNT);
            /* Every 25th to where the next port would have started. */
            if (branch()) {
                halted(h, in, (i / 4u) % 25u == 0u ? 9000u : 1200u, at);
                branch_end();
            }
        }
        if (at % 4000u == s_part * 1000u && branch()) {
            held_again(at);
            branch_end();
        }
        bn_ms(20u);
        if (pb.ask && pb.asked.kind == SERVO_ASK_MOVE) {
            bn_tap(PLANE_C_WAY, (int)PLANE_THROW_UP);
        }
    }
    CHECK(!pb_driven());
    return n;
}

/** @brief CENTER's row of all the ports, on its hold. */
static void row_held(unsigned servos, plane_run_t kind)
{
    up(servos);
    bn_start(kind, false);
    CHECK(bn_ready());
    bn_hold();
}

TEST_CASE(a_stop_at_every_10ms_of_a_row_of_three_ports)
{
    row_held(3u, PLANE_RUN_LIMIT_RUN);
    CHECK(every_10ms(s_part) > 1000u);
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK(core_did()->ons >= 6u);           /* a rail and a port, 3 times */
    CHECK_EQ(core_did()->cards, 0u);
    down();
}

/* The page with STOP stands from the row's first port to its end, between the
 * ports with every output off, and goes with the row. */
TEST_CASE(the_nodes_page_stays_between_the_ports_of_a_row)
{
    row_held(3u, PLANE_RUN_LIMIT_RUN);
    unsigned seen = 0u;
    unsigned between = 0u;
    while (pb_driven()) {
        bool next = false;
        const uint8_t page = core_page(&next);
        if (seen != 0u && page == 0u) {
            T_FAIL("no page, ports %x done", seen >> 1);
            break;
        }
        seen |= page != 0u ? 1u << page : 0u;
        between += next ? 1u : 0u;
        CHECK(!next || (np_off() && ble_arm() == RCNODE_SRV_SAFE));
        bn_ms(20u);
    }
    CHECK_EQ(seen, 0x0Eu);                  /* S1 to S3 */
    CHECK(between > 0u);
    bn_ms(4000u);                           /* no next one came */
    bool next = true;
    CHECK_EQ(core_page(&next), 0u);
    CHECK(!next);
    down();
}

/** @brief Both servos of a batch of @p kind, a STOP in each run. */
static void batch(plane_run_t kind)
{
    row_held(2u, kind);
    CHECK(bn_run_out());
    for (unsigned n = 0u; n < 2u; ++n) {
        CHECK_EQ(pb.b.step, PLANE_STEP_READY);
        CHECK(bn_ready());
        bn_hold();
        const unsigned m = every_10ms(s_part);
        printf("kind %d, servo %u: %u moments\n", (int)kind, n + 1u, m);
        CHECK_EQ(core_did()->cards, 0u);
        bn_ms(3000u);
        bn_on();
    }
    down();
}

TEST_CASE(a_stop_at_every_10ms_of_a_limit_run_of_two_servos)
{
    batch(PLANE_RUN_LIMIT_RUN);
}

TEST_CASE(a_stop_at_every_10ms_of_a_test_of_two_servos)
{
    batch(PLANE_RUN_TEST);
}

/** @brief An OFF pressed there now, and what follows it.  An ON may be on its
 *         way: the node refuses it (nsg_off_keeps()).
 *  @param what RCNODE_SPT_RAIL and port bits.  @param at When, for the report. */
static void switched_off(uint16_t what, uint32_t at)
{
    core_off(what);
    uint32_t last = 0u;                 /* the last look with the rail on */
    for (uint32_t t = 20u; t <= 700u; t += 20u) {
        bn_ms(20u);
        last = np.rail ? t : last;
    }
    const unsigned ons = core_did()->ons;
    const bool granted = core_granted();
    bn_ms(9000u);                       /* past where the next port starts */
    if (pb_driven() || run.stopped || core_latched() || !np_off() || granted
        || core_granted() || ons != 0u || last != 0u
        || core_did()->ons != ons) {
        T_FAIL("OFF %x at %ums: driven %d, STOP %d %d, off %d after %ums, "
               "grant %d %d, %u then %u ONs", what, (unsigned)at, pb_driven(),
               run.stopped, core_latched(), np_off(), (unsigned)last, granted,
               core_granted(), ons, core_did()->ons);
    }
}

/** @brief What the hold just done drives, to its end, with an OFF there at
 *         every @p step ms of it, then a new hold.
 *  @return How many there were. */
static unsigned offs_every(uint32_t step)
{
    unsigned n = 0u;
    for (uint32_t at = 0u; pb_driven() && at < 900000u; at += step) {
        if (branch()) {
            switched_off(n % 2u == 0u ? RCNODE_SPT_RAIL
                         : (uint16_t)(RCNODE_SPT_RAIL | LINK_PW_PORT_ALL), at);
            if (n % 8u == 0u) {         /* no STOP to reset first */
                if (pb.b.step == (uint8_t)PLANE_STEP_RESULT) {
                    bn_tap(PLANE_C_REPEAT, 0);
                }
                CHECK(bn_ready());
                bn_hold();
                CHECK(pb_driven());
                CHECK(bn_run_out());
                CHECK(core_did()->ons >= 2u);
                CHECK_EQ(core_did()->cards, 0u);
            }
            branch_end();
        }
        ++n;
        bn_ms(step);
        if (pb.ask && pb.asked.kind == SERVO_ASK_MOVE) {
            bn_tap(PLANE_C_WAY, (int)PLANE_THROW_UP);
        }
    }
    CHECK(!pb_driven());
    return n;
}

/* An OFF pressed on the node under the panel's grant stays an OFF: it ends the
 * row or the run and with it the grant, latches no STOP, and no port comes on
 * without a new hold. */
TEST_CASE(an_off_there_under_a_grant_ends_it_and_latches_nothing)
{
    row_held(3u, PLANE_RUN_LIMIT_RUN);
    CHECK(offs_every(60u) > 100u);
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK(bn_ready());
    bn_hold();
    CHECK(offs_every(420u) > 50u);
    down();
}

/* An OFF at every 5ms of a run's set-up, over links of 0 to 100ms each way,
 * and with each ON lost once and sent again: never an ON after the press,
 * whatever is on its way. */
TEST_CASE(an_on_on_its_way_never_follows_an_off)
{
    static const uint16_t k_what[] = {
        RCNODE_SPT_RAIL, (uint16_t)(RCNODE_SPT_RAIL | LINK_PW_PORT_ALL), 1u };
    unsigned n = 0u;
    unsigned ways = 0u;
    for (uint32_t link = 0u; link <= 100u; link += 25u) {
        for (uint32_t late = 0u; late <= 200u; late += 100u) {
            if (((link / 25u) + (late / 100u)) % 4u != s_part) {
                continue;
            }
            up(3u);
            core_link(link);
            bn_ms(500u);
            bn_start(PLANE_RUN_LIMIT_RUN, false);
            CHECK(bn_ready());
            bn_hold();
            core_late(late);
            for (uint32_t at = 0u; at < 2400u; at += 20u) {
                for (uint32_t in = 0u; in < 20u; in += 5u) {
                    if (branch()) {
                        const uint16_t what = k_what[(at / 20u + in / 5u) % 3u];
                        const uint16_t kept =
                            what == 1u ? what : (uint16_t)0xFFFFu;
                        core_off_in(what, in);
                        bn_ms(1000u);
                        const core_did_t d = *core_did();
                        if ((d.on & kept) != 0u || !np_off() || run.stopped
                            || core_latched()) {
                            T_FAIL("link %u, late %u, OFF %x at %u: %x on, "
                                   "off %d, STOP %d", (unsigned)link,
                                   (unsigned)late, what, (unsigned)(at + in),
                                   d.on, np_off(), run.stopped);
                        }
                        branch_end();
                    }
                    ++n;
                }
                bn_ms(20u);
            }
            ways += core_did()->ons;
            down();
        }
    }
    CHECK(n > 400u);
    CHECK(ways >= 2u);                  /* the ONs lie within */
}

/* An OFF at every 20ms inside the 2s hold, over links of 0 to 100ms each way,
 * with the GRANT getting through at once or lost: nothing of that hold
 * switches the output on.  The panel ends the hold and latches no STOP; one
 * that does not read the count (the last three) is refused by the node. */
TEST_CASE(a_hold_that_runs_at_an_off_starts_nothing)
{
    unsigned n = 0u;
    for (unsigned i = 0u; i < 9u; ++i) {
        if (i % 4u != s_part) {
            continue;
        }
        const uint32_t link = (i % 3u) * 50u;
        const bool again = (i / 3u) % 2u != 0u;
        const bool deaf = i >= 6u;
        up(3u);
        core_link(link);
        core_deaf(deaf);
        bn_ms(500u);
        bn_start(PLANE_RUN_LIMIT_RUN, false);
        CHECK(bn_ready());
        bn_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN);
        for (uint32_t at = 0u; pb.hold.down && !pb.hold.fired; at += 20u) {
            if (branch()) {
                const uint16_t what = at % 40u == 0u ? RCNODE_SPT_RAIL : 1u;
                const uint16_t kept = what == 1u ? what : (uint16_t)0xFFFFu;
                core_mute(again);
                core_off(what);
                uint32_t ms = 0u;
                while (pb.hold.down && !pb.hold.fired) {
                    bn_ms(20u);
                    ms += 20u;
                }
                const bool fired = pb.hold.fired;
                bn_ms(300u);
                core_mute(false);
                bn_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_UP);
                bn_ms(5000u);
                if ((core_did()->on & kept) != 0u || !np_off()
                    || (!deaf && (run.stopped || core_latched()
                                  || (fired && ms > 300u)))) {
                    T_FAIL("link %u, again %d, deaf %d, OFF %x at %u: %x on, "
                           "off %d, STOP %d, fired %d after %ums",
                           (unsigned)link, again, deaf, what, (unsigned)at,
                           core_did()->on, np_off(), run.stopped, fired,
                           (unsigned)ms);
                }
                if (!deaf && at == 1000u) { /* a hold begun after it */
                    CHECK(bn_ready());
                    bn_hold();
                    CHECK(bn_run_out());
                    CHECK(core_did()->ons >= 2u);
                }
                branch_end();
            }
            ++n;
            bn_ms(20u);
        }
        down();
    }
    CHECK(n >= 80u);
}

/* A hold begun soon after an OFF is ended by the panel or taken by the node:
 * never refused there, which would latch a STOP. */
TEST_CASE(a_hold_begun_after_an_off_latches_no_stop)
{
    for (uint32_t link = 0u; link <= 100u; link += 50u) {
        up(3u);
        core_link(link);
        bn_ms(500u);
        bn_start(PLANE_RUN_LIMIT_RUN, false);
        core_off(RCNODE_SPT_RAIL);
        for (uint32_t at = 0u; at <= 1000u; at += 20u) {
            if (branch()) {
                bn_hold();
                bn_ms(5000u);
                if (run.stopped || core_latched()
                    || (at >= 900u && core_did()->ons < 2u)) {
                    T_FAIL("link %u, hold at %u: STOP %d, %u ONs, driven %d",
                           (unsigned)link, (unsigned)at, run.stopped,
                           core_did()->ons, pb_driven());
                }
                branch_end();
            }
            bn_ms(20u);
        }
        down();
    }
}

int main(int argc, char **argv)
{
    s_part = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 10) % 4u : 0u;
    RUN(a_stop_at_every_10ms_of_a_row_of_three_ports);
    RUN(the_nodes_page_stays_between_the_ports_of_a_row);
    RUN(an_off_there_under_a_grant_ends_it_and_latches_nothing);
    RUN(an_on_on_its_way_never_follows_an_off);
    RUN(a_hold_that_runs_at_an_off_starts_nothing);
    RUN(a_hold_begun_after_an_off_latches_no_stop);
    RUN(a_stop_at_every_10ms_of_a_limit_run_of_two_servos);
    RUN(a_stop_at_every_10ms_of_a_test_of_two_servos);
    return test_summary("plane_batch_node_halt");
}
