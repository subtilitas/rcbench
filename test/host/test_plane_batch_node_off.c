/**
 * @file test_plane_batch_node_off.c
 * @brief An OFF pressed on the servo node's own screen at any moment of a
 *        plane's batch: in the run, in its set-up with an ON on its way, in
 *        the 2s hold and right before one.  The panel's own model against the
 *        node's own modules (node_core_far.h), as test_plane_batch_node_halt
 *        does with STOP.
 *
 * The rule: nothing switches that output on again without a hold begun after
 * the press, and no STOP is latched.
 *
 * Arguments: the part, 0 to 3, which takes every fourth moment; then `fine`
 * for every 20ms and, of the set-up, every 5ms.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "link_pages_power.h"
#include "plane_batch_core_rig.h"

#include "../../shared/ui/servo_run/servo_run_int.h"

/** @brief The tests of this suite, each a share of the moments. */
#define PARTS 4u

/** @brief This process's share, 0 to PARTS - 1. */
static unsigned s_part;
/** @brief Every moment, not only those near an edge. */
static bool s_fine;

/** @brief Whether moment @p n is this process's. */
static bool mine(unsigned n) { return n % PARTS == s_part; }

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
        if (mine(n) && branch()) {
            switched_off((n / PARTS) % 2u == 0u ? RCNODE_SPT_RAIL
                         : (uint16_t)(RCNODE_SPT_RAIL | LINK_PW_PORT_ALL), at);
            if ((n / PARTS) % 8u == 0u) {         /* no STOP to reset first */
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

/* An OFF every 20ms of a run's set-up, at 0, 5, 10 or 15ms into them, over
 * links of 0 to 100ms each way, and with each ON lost once and sent again:
 * never an ON after the press, whatever is on its way. */
TEST_CASE(an_on_on_its_way_never_follows_an_off)
{
    static const uint16_t k_what[] = {
        RCNODE_SPT_RAIL, (uint16_t)(RCNODE_SPT_RAIL | LINK_PW_PORT_ALL), 1u };
    static const struct { uint8_t link; uint8_t late; } k_way[] = {
        { 0u, 0u }, { 100u, 200u }, { 0u, 200u }, { 100u, 0u }, { 50u, 100u } };
    unsigned n = 0u;
    for (unsigned i = 0u; i < sizeof k_way / sizeof k_way[0]; ++i) {
        up(3u);
        core_link(k_way[i].link);
        bn_ms(500u);
        bn_start(PLANE_RUN_LIMIT_RUN, false);
        CHECK(bn_ready());
        bn_hold();
        core_late(k_way[i].late);
        for (uint32_t at = 0u; at < 2400u; at += 20u) {
            for (uint32_t in = 0u; in < 20u; in += 5u) {
                if (!s_fine && in != (at / 80u + at / 20u) % 4u * 5u) {
                    continue;
                }
                if (mine(n) && branch()) {
                    const uint16_t what = k_what[(n / PARTS) % 3u];
                    const uint16_t kept =
                        what == 1u ? what : (uint16_t)0xFFFFu;
                    core_off_in(what, in);
                    bn_ms(1000u);
                    if ((core_did()->on & kept) != 0u || !np_off()
                        || run.stopped || core_latched()) {
                        T_FAIL("link %u, late %u, OFF %x at %u: %x on, "
                               "off %d, STOP %d", k_way[i].link,
                               k_way[i].late, what, (unsigned)(at + in),
                               core_did()->on, np_off(), run.stopped);
                    }
                    branch_end();
                }
                ++n;
            }
            bn_ms(20u);
        }
        CHECK(core_did()->ons >= 2u);       /* the ONs lie within */
        down();
    }
    CHECK(n >= 600u);
}

/** @brief How a hold's commands travel. */
typedef struct {
    uint32_t link;  /**< ms each way */
    bool     again; /**< the GRANT gets lost */
    bool     deaf;  /**< the panel reads no count of the OFFs */
    bool     ends;  /**< the last 500ms of the hold alone */
} way_t;

/** @brief An OFF now, @p at into the hold, and what follows.
 *  @param w The way.  @param at When, for the report. */
static void off_in_hold(const way_t *w, uint32_t at)
{
    const uint16_t what = at % 200u < 100u ? RCNODE_SPT_RAIL : 1u;
    const uint16_t kept = what == 1u ? what : (uint16_t)0xFFFFu;
    core_mute(w->again);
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
    bn_ms(4000u);
    if ((core_did()->on & kept) != 0u || !np_off()
        || (!w->deaf && (run.stopped || core_latched()
                         || (fired && ms > 300u)))) {
        T_FAIL("link %u, again %d, deaf %d, OFF %x at %u: %x on, off %d, "
               "STOP %d, fired %d after %ums", (unsigned)w->link, w->again,
               w->deaf, what, (unsigned)at, core_did()->on, np_off(),
               run.stopped, fired, (unsigned)ms);
    }
    if (!w->deaf && at == 1000u) {          /* a hold begun after it */
        CHECK(bn_ready());
        bn_hold();
        CHECK(bn_run_out());
        CHECK(core_did()->ons >= 2u);
    }
}

/* An OFF inside the 2s hold, every 100ms and every 20ms of its last 500ms,
 * over links of 0 to 100ms each way, with the GRANT getting through at once
 * or lost: nothing of that hold switches the output on.  The panel ends the
 * hold and latches no STOP; one that does not read the count is refused by
 * the node. */
TEST_CASE(a_hold_that_runs_at_an_off_starts_nothing)
{
    static const way_t k_way[] = {
        { 0u, false, false, false }, { 100u, false, false, false },
        { 0u, true, false, false },  { 100u, true, false, false },
        { 0u, false, true, false },  { 100u, false, true, false },
        { 50u, false, false, true }, { 50u, false, true, true } };
    unsigned n = 0u;
    for (unsigned i = 0u; i < sizeof k_way / sizeof k_way[0]; ++i) {
        const way_t *w = &k_way[i];
        up(3u);
        core_link(w->link);
        core_deaf(w->deaf);
        bn_ms(500u);
        bn_start(PLANE_RUN_LIMIT_RUN, false);
        CHECK(bn_ready());
        bn_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN);
        for (uint32_t at = 0u; pb.hold.down && !pb.hold.fired; at += 20u) {
            const bool end = pb.hold.held_s >= UI_HOLD_S - 0.5f;
            if (s_fine || end || (!w->ends && at % 100u == 0u)) {
                if (mine(n) && branch()) {
                    off_in_hold(w, at);
                    branch_end();
                }
                ++n;
            }
            bn_ms(20u);
        }
        down();
    }
    CHECK(n >= 200u);
}

/* A hold begun soon after an OFF is ended by the panel or taken by the node:
 * never refused there, which would latch a STOP.  Every 20ms where the node's
 * 2500ms (NSG_OFF_MS) end for a hold and the panel's 500ms (SRVN_OFF_HOLD_MS)
 * do, up to 200ms later by the link. */
TEST_CASE(a_hold_begun_after_an_off_latches_no_stop)
{
    unsigned n = 0u;
    for (uint32_t link = 0u; link <= 100u; link += 50u) {
        up(3u);
        core_link(link);
        bn_ms(500u);
        bn_start(PLANE_RUN_LIMIT_RUN, false);
        core_off(RCNODE_SPT_RAIL);
        for (uint32_t at = 0u; at <= 1000u; at += 20u) {
            const bool edge = at >= 300u && at <= 720u;
            if (s_fine || edge || (link != 50u && at % 100u == 0u)) {
                if (mine(n) && branch()) {
                    bn_hold();
                    bn_ms(4000u);           /* a refusal latches late */
                    if (run.stopped || core_latched()
                        || (at >= 900u && core_did()->ons < 2u)) {
                        T_FAIL("link %u, hold at %u: STOP %d, %u ONs, "
                               "driven %d", (unsigned)link, (unsigned)at,
                               run.stopped, core_did()->ons, pb_driven());
                    }
                    branch_end();
                }
                ++n;
            }
            bn_ms(20u);
        }
        down();
    }
    CHECK(n >= 60u);
}

int main(int argc, char **argv)
{
    s_part = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 10) % PARTS : 0u;
    s_fine = argc > 2 && strcmp(argv[2], "fine") == 0;
    RUN(an_off_there_under_a_grant_ends_it_and_latches_nothing);
    RUN(an_on_on_its_way_never_follows_an_off);
    RUN(a_hold_that_runs_at_an_off_starts_nothing);
    RUN(a_hold_begun_after_an_off_latches_no_stop);
    return test_summary("plane_batch_node_off");
}
