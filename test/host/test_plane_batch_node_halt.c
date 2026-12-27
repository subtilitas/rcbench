/**
 * @file test_plane_batch_node_halt.c
 * @brief A STOP at any moment of a plane's batch on a servo node(9x) that takes the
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
#include <sys/mman.h>

#include "branch_rig.h"
#include "plane_batch_core_rig.h"

#include "../../shared/ui/servo_run/servo_run_int.h"

/** @brief The tests of this suite, each a share of the moments. */
#define PARTS 8u

/** @brief This process's share, 0 to PARTS - 1. */
static unsigned s_part;
/** @brief Every 10ms (argument 2 `fine`), not only near a change. */
static bool s_fine;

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

/** @brief The longest a hold drives, in 20ms. */
#define FRAMES 45000u

/** @brief 20ms of what a hold drives, with the operator's answer. */
static void drive_20ms(void)
{
    bn_ms(20u);
    if (pb.ask && pb.asked.kind == SERVO_ASK_MOVE) {
        bn_tap(PLANE_C_WAY, (int)PLANE_THROW_UP);
    }
}

/** @brief What a STOP could meet on its way: the outputs, ARMED, the
 *         session, the step and what the node was asked. */
static uint32_t state_now(void)
{
    const core_did_t *d = core_did();
    const uint32_t part[] = {
        np.rail, v.f.port_on, ble_arm(), d->ons, d->raises, d->arms,
        (uint32_t)kst_prog_state(kst_panel_model()), pb.b.step,
        svs_seq_busy(), core_granted() };
    uint32_t h = 2166136261u;
    for (unsigned i = 0u; i < sizeof part / sizeof part[0]; ++i) {
        h = (h ^ part[i]) * 16777619u;
    }
    return h;
}

/** @brief A copy of the bench runs ahead to the end and marks each 20ms with
 *         a change of state_now() within 200ms, before or after.
 *  @param near Receives them, FRAMES long, shared with the copy. */
static void look_ahead(uint8_t *near)
{
    if (!branch()) {
        return;
    }
    uint32_t was = state_now();
    for (uint32_t i = 0u; pb_driven() && i < FRAMES; ++i) {
        const uint32_t is = state_now();
        if (is != was || i == 0u) {
            for (uint32_t k = i < 10u ? 0u : i - 10u; k <= i + 10u; ++k) {
                near[k < FRAMES ? k : FRAMES - 1u] = 1u;
            }
        }
        was = is;
        drive_20ms();
    }
    branch_end();
}

/** @brief What the hold just done drives, to its end, with a STOP at every
 *         10ms within 200ms of a change (state_now()) and at every 100ms
 *         between them.
 *  @param part Of the moments every PARTS-th, from this one on.
 *  @return How many there were. */
static unsigned stops_in(unsigned part)
{
    unsigned n = 0u;
    uint8_t *near = mmap(NULL, FRAMES, PROT_READ | PROT_WRITE,
                         MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (near == MAP_FAILED) {
        T_FAIL("no memory shared with a copy");
        return 0u;
    }
    look_ahead(near);
    for (uint32_t at = 0u; pb_driven() && at / 20u < FRAMES; at += 20u) {
        const bool still = near[at / 20u] == 0u && at % 100u != 0u;
        for (uint32_t in = 0u; in <= 10u && (s_fine || !still); in += 10u) {
            const unsigned i = n++;
            if (i % PARTS != part) {
                continue;
            }
            const halt_t h = (halt_t)((i / PARTS) % (unsigned)H_COUNT);
            /* Every 25th to where the next port would have started. */
            if (branch()) {
                halted(h, in, (i / PARTS) % 25u == 0u ? 9000u : 1200u, at);
                branch_end();
            }
        }
        if (at % 8000u == s_part * 1000u && branch()) {
            held_again(at);
            branch_end();
        }
        drive_20ms();
    }
    CHECK(!pb_driven());
    (void)munmap(near, FRAMES);
    return n;
}

TEST_CASE(a_stop_anywhere_in_a_row_of_three_ports)
{
    row_held(3u, PLANE_RUN_LIMIT_RUN);
    CHECK(stops_in(s_part) > 400u);
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK(core_did()->ons >= 6u);           /* a rail and a port, 3 times */
    CHECK_EQ(core_did()->cards, 0u);
    down();
}

/* The page with STOP stands from the row's first port to its end, between the
 * ports with every output off, and goes with the row.  No output is on without
 * it. */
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
        CHECK(page != 0u || (np_off() && ble_arm() == RCNODE_SRV_SAFE));
        seen |= page != 0u ? 1u << page : 0u;
        between += next ? 1u : 0u;
        CHECK(!next || (np_off() && ble_arm() == RCNODE_SRV_SAFE));
        bn_ms(seen == 0u ? 1u : 20u);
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
        const unsigned m = stops_in(s_part);
        printf("kind %d, servo %u: %u moments\n", (int)kind, n + 1u, m);
        CHECK_EQ(core_did()->cards, 0u);
        bn_ms(3000u);
        bn_on();
    }
    down();
}

TEST_CASE(a_stop_anywhere_in_a_limit_run_of_two_servos)
{
    batch(PLANE_RUN_LIMIT_RUN);
}

TEST_CASE(a_stop_anywhere_in_a_test_of_two_servos)
{
    batch(PLANE_RUN_TEST);
}

int main(int argc, char **argv)
{
    s_part = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 10) % PARTS : 0u;
    s_fine = argc > 2 && strcmp(argv[2], "fine") == 0;
    RUN(a_stop_anywhere_in_a_row_of_three_ports);
    RUN(the_nodes_page_stays_between_the_ports_of_a_row);
    RUN(a_stop_anywhere_in_a_limit_run_of_two_servos);
    RUN(a_stop_anywhere_in_a_test_of_two_servos);
    return test_summary("plane_batch_node_halt");
}
