/**
 * @file test_servo_run_node_row.c
 * @brief servo_run_center_next() on a servo node: what cuts the start of the
 *        second port, S4, that the hold on S3 covers
 *        (servo_run_prep_rig.h).
 *
 * The failures this is about: a start that goes on after its link, its node
 * or the bench has failed, on no hold of its own; a third port that still
 * starts after it; an end under another reason's code.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "servo_run_prep_rig.h"

#include "../../shared/ui/servo_run_int.h"

/** @brief CENTER of S@p k, set up by its start, in force. */
static void in_force(unsigned k)
{
    servo_run_cfg_t c = cfg_of(SERVO_RUN_LIMIT, k);
    c.kind = SERVO_RUN_CENTER;
    c.node_prep = true;
    memset(&c.angle, 0, sizeof(c.angle));
    node_k = k;                         /* the rig's servo is there */
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    run_for(400u);
}

/** @brief S3 centered on the hold, S4 in force and its start under way. */
static void second_starts(void)
{
    np_up(3u, RCNODE_SSRC_BENCH);
    run_for(1000u);
    in_force(3u);
    hl_press(false);
    run_for(2300u);
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    for (int i = 0; i < 2000 && hl_state() != SERVO_RUN_ST_DONE; ++i) {
        run_for(100u);
    }
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    CHECK_EQ(r.verdict, SERVO_RUN_V_FOUND);
    servo_run_release();
    for (int i = 0; i < 100 && servo_run_own(); ++i) {
        run_for(50u);
    }
    in_force(4u);
    servo_run_start_t s = SERVO_RUN_BUSY;
    for (int i = 0; i < 200 && s == SERVO_RUN_BUSY; ++i) {
        run_for(100u);
        if (hl_refusals(false) == 0) {
            s = servo_run_center_next();
        }
    }
    CHECK_EQ(s, SERVO_RUN_GO);
}

/** @brief What fails. */
typedef enum { C_LINK, C_NODE, C_IOMCU, C_FAULT, C_COUNT } cut_t;

/** @brief The bench's faults on the band. */
static void faults(uint16_t f)
{
    ui_bench_status_t st = *ui_router_status();
    st.faults = f;
    ui_router_set_status(&st);
}

/** @brief The failure, in one frame. */
static void strike(cut_t c)
{
    switch (c) {
    case C_LINK:  servo_screen_set_link(false); break;
    case C_NODE:  run_link(false); np.job_due = false; break;
    case C_IOMCU: np_iomcu_restart(); break;
    default:      faults(1u); break;
    }
}

/** @brief Everything healed, S4 given back, and a third port asked for: no
 *         start without a hold, and nothing on since @p ons. */
static void healed(cut_t c, unsigned ons)
{
    servo_screen_set_link(true);
    faults(0u);
    np.iomcu_gone = false;
    if (c == C_NODE) {
        run_link(true);
    }
    if (run.stopped) {
        run_stop(false);
    }
    np.accepted = true;
    servo_run_release();
    for (int i = 0; i < 600 && (np.flash_n != 0u || servo_run_own()); ++i) {
        run_for(100u);
    }
    CHECK_EQ(np.flash_n, 0u);
    CHECK(np_as_before(4u, RCNODE_SSRC_BENCH, 7400u));
    in_force(5u);
    CHECK_EQ(servo_run_center_next(), SERVO_RUN_NO_HOLD);
    run_for(1000u);
    CHECK_EQ(np.ons, ons);
    CHECK(np_off());
}

/** @brief The start ended by @p c: its result, off, and nothing after it. */
static void ended(cut_t c, int at, bool own_code)
{
    static const servo_run_code_t k_code[C_COUNT] = {
        SERVO_RUN_C_LINK, SERVO_RUN_C_NODE_LOST, SERVO_RUN_C_NODE_LOST,
        SERVO_RUN_C_BENCH_STOP };
    servo_run_result_t r;
    if (!servo_run_result(&r) || (own_code && r.code != k_code[c])
        || r.verdict == SERVO_RUN_V_FOUND) {
        T_FAIL("%d at %d: verdict %d, code %d, %s", c, at, (int)r.verdict,
               (int)r.code, r.why);
    }
    CHECK(r.why[0] != '\0');
    CHECK(np_off());
    CHECK(!svs_row_on_node());
}

/* The node's link or its IOmcu goes while S4 is set up: it ends there, and
 * S4 has no ON after it. */
TEST_CASE(a_node_lost_while_the_next_port_is_set_up_ends_the_row)
{
    second_starts();
    for (int at = 0; at < 100 && srn_preparing(); ++at) {
        for (int c = (int)C_NODE; c <= (int)C_IOMCU; ++c) {
            if (at % 4 == 0 && branch()) {
                const unsigned ons = np.ons;
                strike((cut_t)c);
                run_for(2200u);
                CHECK(np_off());
                for (int i = 0; i < 200 && srn_preparing(); ++i) {
                    run_for(100u);
                }
                run_for(100u);
                ended((cut_t)c, at, c == (int)C_NODE);
                CHECK_EQ(np.ons, ons);
                healed((cut_t)c, ons);
                branch_end();
            }
        }
        run_for(50u);
    }
}

/* In the steps from the set-up to the pulse: off within 2200ms, S4 never
 * driven, and no third port without a hold. */
TEST_CASE(what_fails_in_the_next_ports_steps_ends_them_and_the_row)
{
    second_starts();
    while (srn_preparing()) {
        run_for(50u);
    }
    CHECK(svs_seq_busy());
    unsigned steps = 0u;
    for (; steps < 100u && svs_seq_busy(); ++steps) {
        for (int c = 0; c < (int)C_COUNT; ++c) {
            if (branch()) {
                strike((cut_t)c);
                run_for(50u);
                if (c == (int)C_FAULT && svs_run_going(SERVO_RUN_CENTER)) {
                    CHECK(steps > 0u);      /* its pulse in the same frame */
                    branch_end();
                }
                for (uint32_t t = 0u; t < 2200u; t += 10u) {
                    run_for(10u);
                    CHECK(!svs_run_going(SERVO_RUN_CENTER));
                }
                /* A step names what it finds of the node itself. */
                ended((cut_t)c, (int)steps, c == (int)C_LINK
                                                || c == (int)C_FAULT);
                healed((cut_t)c, np.ons);
                branch_end();
            }
        }
        run_for(50u);
    }
    CHECK(steps > 0u);
}

int main(void)
{
    RUN(a_node_lost_while_the_next_port_is_set_up_ends_the_row);
    RUN(what_fails_in_the_next_ports_steps_ends_them_and_the_row);
    return test_summary("servo_run_node_row");
}
