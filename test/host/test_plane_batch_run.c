/**
 * @file test_plane_batch_run.c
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
    bp_center();
    bp_all_off("centered");
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
    for (int i = 0; i < 2; ++i) {
        const plane_key_t key = pb.b.key;
        bp_go();
        CHECK(bp_run_out());
        bp_all_off("a run");
        CHECK_EQ(pb.b.step, PLANE_STEP_RESULT);
        if (pb.b.ended != (uint8_t)PLANE_ENDED_PASS) {
            T_FAIL("%s: ended %u, code %d %s", plane_key_text(key),
                   pb.b.ended, (int)pb.res.code, pb.res.why);
        }
        CHECK(bp_plane(&g_p));
        CHECK_EQ(g_p.pos[key].state, PLANE_PASSED);
        CHECK(g_p.pos[key].learned.known);
        CHECK(bp_batch(1u, &g_d));
        CHECK_EQ(g_d.row[key].state, PLANE_PASSED);
        CHECK(g_d.row[key].throws && g_d.row[key].idle);
        CHECK_EQ(g_d.row[key].port, i + 1);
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
    bp_tap(PLANE_C_GO_ON, 0);
    bp_go();
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
    bp_tap(PLANE_C_GO_ON, 0);
    CHECK_EQ(pb.b.step, PLANE_STEP_END);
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

/* ------------------------------------------------------------- the faults */

typedef enum { F_TAP, F_STOP, F_SAFE, F_METER, F_LINK, F_NODE, F_LEAVE,
               F_BACK, F_LOST, F_COUNT } fault_t;
static const char *const k_fault[F_COUNT] = {
    "STOP RUN", "STOP", "SAFE", "meter", "link", "angle node", "leave",
    "back", "lost touch" };

static void strike(fault_t f)
{
    switch (f) {
    case F_TAP:                     /* the press alone, no release */
        bp_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN);
        break;
    case F_STOP:
        p5_stop(true);
        break;
    case F_SAFE:
        ra.armed = false;
        servo_screen_set_armed(false);
        break;
    case F_METER:
        ra.win_end = g_rig.ms + 10000000u;
        break;
    case F_LINK:
        servo_screen_set_link(false);
        rig_link_lost();
        break;
    case F_NODE:
        bp.node_ok = false;
        break;
    case F_LEAVE:
        scr->leave();
        break;
    case F_BACK:
        CHECK(scr->back());
        break;
    default:
        scr->cancel();
        break;
    }
}

static void heal(fault_t f)
{
    if (f == F_TAP) {
        scr->cancel();
    } else if (f == F_STOP) {
        p5_stop(false);         /* lifted already */
    } else if (f == F_METER) {
        ra.win_end = g_rig.ms + 50u;
    } else if (f == F_LINK) {
        servo_screen_set_link(true);
        CHECK(rig_link_up(LINK_PROTOCOL_MINOR));
    }
    bp.node_ok = true;
    bp_ms(1500u);
}

/* The run's name for where it stands: the start's steps too. */
static void phase_now(char b[48])
{
    memcpy(b, pb.chain ? "next port" : pb.st.phase, pb.chain ? 10u : 48u);
}

/* What is driven now goes on until phase number @p n of it begins, each
 * name counted once.  Its name is in @p b. */
static bool to_phase(int n, char b[48])
{
    char seen[32][48];
    int have = 0;
    for (int i = 0; i < 30000 && pb_driven(); ++i) {
        phase_now(b);
        int k = 0;
        while (k < have && strcmp(seen[k], b) != 0) {
            ++k;
        }
        if (k == have && have < 32) {
            memcpy(seen[have++], b, 48);
            if (have == n + 1) {
                return true;
            }
        }
        if (pb.ask && pb.asked.kind == SERVO_ASK_MOVE) {
            bp_tap(PLANE_C_WAY, (int)PLANE_THROW_UP);
        } else {
            bp_ms(20u);
        }
    }
    return false;
}

/* A fault in CENTER's row or a run: every output off at once, nothing after
 * it starts by itself, the position is open, and before its next GO the
 * servo is centered with the node off. */
static bool struck(plane_run_t run, bool centering, int phase, fault_t f)
{
    char at[48], when[120];
    bp_up();
    bp_open();
    bp_start(run, true);
    CHECK(bp_ready());
    if (centering) {
        bp_hold();
    } else {
        bp_center();
        bp_go();
    }
    if (!to_phase(phase, at)) {
        bp_down();
        return false;
    }
    (void)snprintf(when, sizeof(when), "%s %s in %s '%s'", k_fault[f],
                   centering ? "centering" : "running",
                   run == PLANE_RUN_RUDDER_AUTO ? "RUDDER AUTO" : "LIMIT RUN",
                   at);
    const bool safe = !ra.armed;
    const bool ending = pb.st.state == SERVO_RUN_ST_ENDING;
    const plane_key_t key = pb.b.key;
    if (f == F_SAFE && safe) {
        bp_down();                  /* SAFE for the programmer already */
        return true;
    }
    const bool back = strcmp(at, ui_servo_str(servo_rauto_phase_str(
                                     SERVO_RAUTO_PH_RETURN))) == 0;
    bool again = false;
    strike(f);
    if (f == F_STOP) {
        /* What a write holds open is given back once STOP is lifted. */
        bp_ms(3000u);
        CHECK(!g_p5_page.drive && !ra.armed);
        p5_stop(false);
    }
    if (f == F_TAP || f == F_BACK) {
        bp_ms(20u);
        CHECK(!servo_screen_rauto_running());
        CHECK(!servo_screen_limit_running());
    }
    if (f == F_NODE && (centering || run != PLANE_RUN_RUDDER_AUTO)) {
        /* No angle is needed: the row goes on. */
        heal(f);
        bp_down();
        return true;
    }
    for (int i = 0; i < 1200 && (pb_driven() || ra.armed
                                 || g_p5_page.drive
                                 || kst_port_state(&g_rig.port)
                                        != LINK_KST_PWM); ++i) {
        bp_ms(50u);
    }
    bp_all_off(when);
    if (f == F_LEAVE) {
        CHECK_EQ(pb.b.step, PLANE_STEP_NONE);
        CHECK_EQ(pl_v.page, PLANE_PAGE_PLANE);
        scr->enter();
    } else if (centering) {
        /* A SAFE after the row's last pulse is the row's own. */
        if (pb.b.step != PLANE_STEP_CENTER && pb.b.step != PLANE_STEP_LOOK
            && !(f == F_SAFE && ending)) {
            T_FAIL("%s: step %u", when, pb.b.step);
        }
        if (pb.b.centered[key] && !ending) {
            T_FAIL("%s: it counts as centered", when);
        }
    } else {
        /* On the way back the verdict stands; the servo still counts as
         * not centered. */
        const bool passed = pb.b.ended == PLANE_ENDED_PASS;
        if (pb.b.step != PLANE_STEP_RESULT || (passed && !back && !ending)) {
            T_FAIL("%s: step %u, ended %u", when, pb.b.step, pb.b.ended);
        }
        if (!ending && !pb.b.node_off && !(f == F_NODE && back)) {
            T_FAIL("%s: the node may stay on", when);
        }
        if (!passed && pb_why_what(pb_row_now()->code)[0] == '\0') {
            T_FAIL("%s: no words for %u", when, pb_row_now()->code);
        }
        if ((f == F_TAP || f == F_BACK) && !passed) {
            CHECK_EQ(pb.b.ended, PLANE_ENDED_STOP);
        }
        again = !pb.b.centered[key];
    }
    heal(f);
    if (again) {
        bp_tap(PLANE_C_REPEAT, 0);
        CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
        bp_clip(PLANE_K_NONE);
        bp_center();
        if (pb.b.step != PLANE_STEP_READY) {
            T_FAIL("%s: centered again to step %u, code %d", when, pb.b.step,
                   (int)pb.res.code);
        }
    }
    bp_down();
    return true;
}

static void every_phase(plane_run_t run, bool centering)
{
    for (int f = 0; f < (int)F_COUNT; ++f) {
        int phase = 0;
        while (phase < 32 && struck(run, centering, phase, (fault_t)f)) {
            ++phase;
        }
        CHECK(phase >= (centering ? 3 : 8));
    }
}

TEST_CASE(a_fault_while_the_row_is_centered_switches_all_off)
{
    every_phase(PLANE_RUN_LIMIT_RUN, true);
}

TEST_CASE(a_fault_in_rudder_auto_switches_all_off)
{
    every_phase(PLANE_RUN_RUDDER_AUTO, false);
}

TEST_CASE(a_fault_in_limit_run_switches_all_off)
{
    every_phase(PLANE_RUN_LIMIT_RUN, false);
}

int main(void)
{
    RUN(rudder_auto_goes_over_the_whole_plane);
    RUN(a_search_names_free_and_binds);
    RUN(a_fault_while_the_row_is_centered_switches_all_off);
    RUN(a_fault_in_rudder_auto_switches_all_off);
    RUN(a_fault_in_limit_run_switches_all_off);
    return test_summary("plane_batch_run");
}
