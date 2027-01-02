/**
 * @file
 * @brief Whole batches on a simulated plane (plane_batch_run_rig.h), from the
 *        RUNS page to the END, by holds and taps on the PLANE screen.
 *
 * The failures this is about: a servo driven without the person's hold, or
 * two at once; an output that stays on after a STOP, an error or the end; a
 * batch that goes on by itself; a result that is not on the card, or one the
 * servo did not have.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_batch_run_rig.h"

static plane_t g_p;
static plane_batch_data_t g_d;

TEST_CASE(rudder_auto_goes_over_the_whole_plane)
{
    bp_up();
    bp_open();
    bp_start(PLANE_RUN_RUDDER_AUTO, true);
    CHECK(!g_p5_page.drive);
    bp_page();
    bp_center();
    bp_all_off("centered");
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
    bp_page();
    for (int i = 0; i < 2; ++i) {
        const plane_key_t now = pb.b.key;
        bp_go();
        bp_page();
        CHECK(bp_run_out());
        bp_all_off("a run");
        CHECK_EQ(pb.b.step, PLANE_STEP_RESULT);
        bp_page();
        if (pb.b.ended != (uint8_t)PLANE_ENDED_PASS) {
            T_FAIL("%s: ended %u, code %d %s", plane_key_text(now),
                   pb.b.ended, (int)pb.res.code, pb.res.why);
        }
        CHECK(bp_plane(&g_p));
        CHECK_EQ(g_p.pos[now].state, PLANE_PASSED);
        CHECK(g_p.pos[now].learned.known);
        CHECK(bp_batch(1u, &g_d));
        CHECK_EQ(g_d.row[now].state, PLANE_PASSED);
        CHECK(g_d.row[now].throws && g_d.row[now].idle);
        CHECK_EQ(g_d.row[now].port, i + 1);
        /* The run's linkage check, on the card and on the page. */
        CHECK(pb.res.values.linkage.known);
        for (int k = 0; k < 2; ++k) {
            CHECK(g_d.row[now].used_pct[k] > 0u);
            CHECK_EQ(g_d.row[now].used_pct[k],
                     pb.res.values.linkage.side_pct[k]);
        }
        CHECK_EQ(g_d.row[now].arm_x10, pb.res.values.linkage.arm.x10);
        CHECK_EQ(g_d.row[now].horn_x10, pb.res.values.linkage.horn.x10);
        /* The card at its fullest: every line and warning it can have, in
         * both languages; no text reaches the button under it. */
        plane_row_t *row = pb_row_now();
        const plane_row_t was = *row;
        row->used_pct[0] = 999u;
        row->arm_x10 = row->horn_x10 = 99u;
        row->idle_ma = 9999u;
        row->no_angles = true;
        for (int lang = 1; lang >= 0; --lang) {
            ui_text_set_language((ui_lang_t)lang);
            bp_page();
            const int y = pl_rect(PLANE_C_FORGET, 0).y - 1;
            for (int x = PL_RX + 10; x < PL_RX + PL_RW - 10; ++x) {
                CHECK_EQ(fb[(size_t)y * UI_PANEL_W + (size_t)x], UI_PANEL);
            }
        }
        *row = was;
        bp_tap(PLANE_C_GO_ON, 0);
    }
    /* 1000us is up on one aileron and down on the other: 20° up, 18° down
     * on both. */
    CHECK(fabsf((float)g_d.row[PLANE_K_AILERON_L1].throw_ddeg[1] - 200.0f)
          <= 6.0f);
    CHECK(fabsf((float)g_d.row[PLANE_K_AILERON_R1].throw_ddeg[0] - 200.0f)
          <= 6.0f);
    CHECK(fabsf((float)g_d.row[PLANE_K_AILERON_R1].throw_ddeg[1] + 180.0f)
          <= 6.0f);
    /* The elevator has no port: P1, whose servo is done. */
    CHECK_EQ(pb.b.key, PLANE_K_ELEVATOR_1);
    CHECK_EQ(pb.b.step, PLANE_STEP_PLUG);
    bp_page();
    CHECK(!bp_shows(PLANE_C_HOLD, 0));
    bp_clip(PLANE_K_NONE);
    bp_plug(PLANE_K_ELEVATOR_1, 1u);
    bp_tap(PLANE_C_PLUG, 1);
    bp_tap(PLANE_C_GO_ON, 0);
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
    bp_center();
    bp_go();
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
    bp_tap(PLANE_C_GO_ON, 0);
    CHECK_EQ(pb.b.key, PLANE_K_RUDDER_1);
    CHECK_EQ(pb.b.step, PLANE_STEP_SIDE);
    bp_page();
    bp_tap(PLANE_C_GO_ON, 0);
    bp_go();
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
    bp_tap(PLANE_C_GO_ON, 0);
    CHECK_EQ(pb.b.step, PLANE_STEP_END);
    bp_page();
    bp_all_off("the end");
    CHECK(bp_plane(&g_p));
    CHECK_EQ(g_p.pos[PLANE_K_ELEVATOR_1].state, PLANE_PASSED);
    CHECK_EQ(g_p.pos[PLANE_K_ELEVATOR_1].port, PLANE_PORT_NONE);
    CHECK_EQ(g_p.pos[PLANE_K_RUDDER_1].state, PLANE_PASSED);
    bp_down();
}

/* LIMIT RUN, SEARCH ONLY: a servo that binds is a finding, not a pass, on
 * the page, on the card and in the plane.  No servo is asked who made it,
 * and none is written. */
TEST_CASE(a_search_names_free_and_binds)
{
    bp_up();
    bp.servo[PLANE_K_AILERON_R1].sv.cfg.stop_lo_us = 1120.0f;
    bp.servo[PLANE_K_AILERON_R1].sv.cfg.stop_hi_us = 1890.0f;
    bp_open();
    CHECK_EQ(plane_set_servo(plane_ctl_edit(), PLANE_K_AILERON_L1,
                             "ACME-00001", NULL), PLANE_OK);
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    bp_center();
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
    CHECK(!bp_shows(PLANE_C_MAKER, PLANE_MAKER_KST));
    bp_go();
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_FREE);
    bp_all_off("free");
    bp_tap(PLANE_C_GO_ON, 0);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_R1);
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    bp_go();
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_BINDS);
    CHECK(!pb.b.node_off);
    bp_ms(500u);
    CHECK(bp_plane(&g_p));
    CHECK_EQ(g_p.pos[PLANE_K_AILERON_L1].state, PLANE_FREE);
    CHECK_EQ(g_p.pos[PLANE_K_AILERON_R1].state, PLANE_BINDS);
    CHECK(bp_batch(1u, &g_d));
    CHECK(!g_d.writes);
    CHECK_EQ(g_d.row[PLANE_K_AILERON_L1].state, PLANE_FREE);
    CHECK_EQ(g_d.row[PLANE_K_AILERON_L1].bound, 1u);
    const plane_row_t *r = &g_d.row[PLANE_K_AILERON_R1];
    CHECK_EQ(r->state, PLANE_BINDS);
    CHECK_EQ(r->bound, 4u);
    /* The linkage stops the horn at 1120us and 1890us: the finding is a
     * pulse that asks for more, the end one that does not. */
    float at[4];
    for (unsigned k = 0u; k < 4u; ++k) {
        at[k] = sim_horn_cmd(g_rig.sim.reg,
                             k < 2u ? r->bind_us[k] : r->end_us[k - 2u],
                             4.0f, false);
    }
    CHECK(at[0] < 1120.0f && at[0] > 1060.0f && at[2] >= 1120.0f);
    CHECK(at[1] > 1890.0f && at[1] < 1950.0f && at[3] <= 1890.0f);
    CHECK_EQ(g_rig.sim.n_writes, 0u);
    bp_down();
}

/* A servo that binds beside its center: the row says so with its reason,
 * the card what to check, and the batch goes on as after any finding.  An
 * end away from the center carries no reason. */
TEST_CASE(a_search_that_ends_at_the_center_says_so)
{
    bp_up();
    ra.sv.cfg.stop_hi_us = 1505u;       /* the target's is the rig's own */
    ra.sv.cfg.bind_us = 5u;
    bp.servo[PLANE_K_AILERON_R1].sv.cfg.stop_hi_us = 1890u;
    bp_open();
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    bp_center();
    bp_go();
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
    CHECK_EQ(pb.b.ended, PLANE_ENDED_BINDS);
    CHECK_EQ(pb.res.verdict, SERVO_RUN_V_FOUND);
    CHECK(!pb.res.values.at_center[0] && pb.res.values.at_center[1]);
    CHECK_EQ(pb.res.values.end_us[1], 1500u);
    bp_ms(500u);
    CHECK(bp_batch(1u, &g_d));
    CHECK_EQ(g_d.row[PLANE_K_AILERON_L1].state, PLANE_BINDS);
    CHECK_EQ(g_d.row[PLANE_K_AILERON_L1].code, SERVO_RUN_C_AT_CENTER);
    bp_all_off("at the center");
    bp_tap(PLANE_C_GO_ON, 0);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_R1);
    bp_go();
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_BINDS);
    bp_ms(500u);
    CHECK(bp_batch(1u, &g_d));
    CHECK_EQ(g_d.row[PLANE_K_AILERON_R1].state, PLANE_BINDS);
    CHECK_EQ(g_d.row[PLANE_K_AILERON_R1].code, 0u);
    CHECK_EQ(g_rig.sim.n_writes, 0u);
    bp_down();
}

int main(void)
{
    RUN(rudder_auto_goes_over_the_whole_plane);
    RUN(a_search_names_free_and_binds);
    RUN(a_search_that_ends_at_the_center_says_so);
    return test_summary("plane_batch_run");
}
