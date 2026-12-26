/**
 * @file plane_batch_fault_rig.h
 * @brief Nine faults, each in every phase of CENTER's row or of a run on the
 *        simulated plane (plane_batch_run_rig.h): every output off, nothing
 *        that starts by itself, and the servo centered again before its next
 *        GO.  For test_plane_batch_fault_rauto.c and
 *        test_plane_batch_fault_limit.c.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "plane_batch_run_rig.h"

/* ------------------------------------------------------------- the faults */

typedef enum { F_TAP, F_STOP, F_SAFE, F_METER, F_LINK, F_NODE, F_LEAVE,
               F_BACK, F_LOST, F_COUNT } fault_t;
static const char *const k_fault[F_COUNT] = {
    "STOP RUN", "STOP", "SAFE", "meter", "link", "angle node", "leave",
    "back", "lost touch" };

static inline void strike(fault_t f)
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

static inline void heal(fault_t f)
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
static inline void phase_now(char b[48])
{
    memcpy(b, pb.chain ? "next port" : pb.st.phase, pb.chain ? 10u : 48u);
}

/* What is driven now goes on until phase number @p n of it begins, each
 * name counted once.  Its name is in @p b. */
static inline bool to_phase(int n, char b[48])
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
static inline bool struck(plane_run_t run, bool centering, int phase, fault_t f)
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
    const plane_key_t now = pb.b.key;
    if (f == F_SAFE && safe) {
        bp_down();                  /* SAFE for the programmer already */
        return true;
    }
    if (f == F_TAP && pb.over && !pb_row_goes_on()) {
        CHECK(!bp_shows(PLANE_C_HOLD, 0));      /* nothing is left to stop */
        CHECK(!servo_run_stop());
        bp_down();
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
        if (pb.b.centered[now] && !ending) {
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
        again = !pb.b.centered[now];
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

/** @brief The tests a suite is split into, each a share of the faults. */
static unsigned s_parts = 1u;
/** @brief This process's share, 0 to s_parts - 1. */
static unsigned s_part;

static inline void every_phase(plane_run_t run, bool centering)
{
    for (int f = 0; f < (int)F_COUNT; ++f) {
        if ((unsigned)f % s_parts != s_part) {
            continue;
        }
        int phase = 0;
        while (phase < 32 && struck(run, centering, phase, (fault_t)f)) {
            ++phase;
        }
        CHECK(phase >= (centering ? 3 : 8));
    }
}

