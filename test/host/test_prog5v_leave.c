/**
 * @file
 * @brief The ports' 5V of the rbmod carrier over the servo programmer's power
 *         cycles (prog5v_box.c, servo_screen.c, kst_port.c, prog_supply.c): the
 *         5V SERVO or a KST session switched on goes off when SERVO is left,
 *         after a session and at each step of its cycle, and does not come on
 *         again; a STOP in the cycle; two tools one after the other.
 *
 * The rig is prog5v_page_rig.h.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "bolt_look.h"
#include "link_pages_kst.h"
#include "prog5v_page_rig.h"

#include "../../shared/ui/servo_run/servo_run_int.h"

/* The hold in the footer's middle slot: ARM + START. */
static void hold_start(void)
{
    ev(SV_HOLD_X, SV_HOLD_Y, TOUCH_EVENT_DOWN, 1);
    p5_ms(2300u);
    ev(SV_HOLD_X, SV_HOLD_Y, TOUCH_EVENT_UP, 1);
    p5_ms(20u);
}

/* The port in state @p st, 30s at most. */
static bool until_port(link_kst_state_t st)
{
    for (unsigned i = 0; i < 30000u && kst_port_state(&g_rig.port) != st;
         ++i) {
        p5_ms(1u);
    }
    return kst_port_state(&g_rig.port) == st;
}

/* The reported case: LIMIT RUN's ARM + START switches PROG 5V on, the run
 * reads the servo in a session whose LEAVE cycles the 5V, ends, and the 5V
 * goes off with it: none on SERVO's other screens, none behind SERVO. */
TEST_CASE(a_limit_run_with_a_read_session_leaves_no_5v_on)
{
    char line[96];
    p5_bench(SCREEN_SERVO_LIMRUN);
    hold_start();
    CHECK(servo_screen_limit_running());
    for (int i = 0; i < 1200 && servo_screen_limit_running(); ++i) {
        p5_ms(500u);
    }
    p5_ms(2000u);
    CHECK(!servo_screen_limit_running());
    CHECK(g_p5_rises >= 2u);                    /* the session's cycle */
    CHECK(!g_p5_page.drive);
    CHECK_STR_EQ(servo_screen_limit_line(1, line, sizeof(line)),
                 TR(SRP_IS_OFF));
    const unsigned rises = g_p5_rises;
    p5_goto(SCREEN_SERVO);
    p5_ms(500u);
    CHECK(!g_p5_page.drive);
    p5_goto(SCREEN_OVERVIEW);
    p5_ms(500u);
    CHECK(!g_p5_page.drive);
    CHECK_EQ(g_p5_rises, rises);
    p5_done();
}

/* After the run the PROG 5V reads off and the INA3221 on its rail 5000mV: a
 * supply from elsewhere feeds the ports, and the card says so.  A 5V that is
 * not read is not off either. */
TEST_CASE(a_live_rail_behind_a_5v_that_is_off_has_power)
{
    char line[96];
    ui_color_id_t col = UI_C_TEXT;
    p5_bench(SCREEN_SERVO_LIMRUN);
    hold_start();
    for (int i = 0; i < 1200 && servo_screen_limit_running(); ++i) {
        p5_ms(500u);
    }
    p5_ms(2500u);
    prog5v_box_publish(1u, 21u, PROG5V_HELD_NONE);      /* not read */
    CHECK_STR_EQ(svs_run_power(0u, NULL), TR(SRP_IS_UNREAD));
    ra.rail_fed = true;
    ra.rail_mv = 5000u;
    p5_ms(3000u);
    CHECK(!g_p5_page.drive);
    CHECK(!prog5v_box_on());
    unsigned power_lines = 0u;
    for (int i = 0; i < 8; ++i) {
        const char *t = servo_screen_limit_line(i, line, sizeof(line));
        power_lines += strcmp(t, TR(SRP_IS_ON)) == 0 ? 1u : 0u;
    }
    CHECK_EQ(power_lines, 1u);
    (void)svs_run_power(g_rig.ms - 3000u, &col);
    CHECK_EQ(col, UI_C_DANGER);
    /* The line on the glass: the bolt before it. */
    gfx_color_t *px = calloc((size_t)UI_PANEL_W * UI_PANEL_H, sizeof(*px));
    REQUIRE_ALLOC(px);
    gfx_canvas_t c;
    gfx_canvas_init(&c, px, UI_PANEL_W, UI_PANEL_H, UI_PANEL_W);
    ui_router_invalidate();
    ui_router_render(&c, 0);
    CHECK_EQ(bolts_in(&c, gfx_rect_make(0, UI_BAND_H, 620, UI_PANEL_H - UI_BAND_H)), 1);
    free(px);
    p5_done();
}

/* KST's session on the screen: CONNECT held, the servo read. */
static void connect(void)
{
    hold_connect();
    for (int i = 0; i < 20000
                    && kst_prog_state(M) != KST_PROG_PROGRAMMING; ++i) {
        p5_ms(1u);
    }
    CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
    p5_ms(500u);
    CHECK(g_p5_page.drive);
}

/* LEAVE pressed on the session's page and its question held 2.1s. */
static void press_leave(void)
{
    press_port();
    CHECK_EQ(kst_panel_editor(), 3);
    hold(2.1f);
    p5_ms(1u);
}

/* CONNECT switches the 5V on and LEAVE cycles it and leaves it on: SERVO
 * left after the session switches it off. */
TEST_CASE(a_kst_session_leaves_no_5v_behind_servo)
{
    p5_bench(SCREEN_SERVO_KST);
    connect();
    press_leave();
    CHECK(until_port(LINK_KST_PWM));
    p5_ms(500u);
    CHECK(g_p5_page.drive);
    p5_goto(SCREEN_OVERVIEW);
    p5_ms(500u);
    CHECK(!g_p5_page.drive);
    p5_done();
}

/* The steps of the two cycles a session has: CONNECT's, its ON from off
 * and its OFF and ON of a 5V that is on, and LEAVE's after a write. */
typedef struct {
    bool leave;                 /* LEAVE's cycle, else CONNECT's        */
    bool from_on;               /* CONNECT with the 5V on               */
    link_kst_state_t st;        /* the port's state                     */
    bool on;                    /* the 5V there                         */
} step_t;

static const step_t k_steps[] = {
    { false, false, LINK_KST_STOPPING, false },
    { false, false, LINK_KST_LOW, true },
    { false, true, LINK_KST_RAIL_OFF, false },
    { false, true, LINK_KST_PWM, false },       /* before the ENTER */
    { false, true, LINK_KST_LOW, true },
    { true, true, LINK_KST_RAIL_OFF, false },
    { true, true, LINK_KST_RAIL_WAIT, true },
    { true, true, LINK_KST_LEAVING, true },
};
#define STEPS (sizeof(k_steps) / sizeof(k_steps[0]))

/* A session run to step @p t. */
static void at_step(const step_t *t)
{
    p5_bench(SCREEN_SERVO_KST);
    if (t->from_on) {
        connect();
        if (t->leave) {
            edits();
            hold_write();
            for (int i = 0; i < 20000 && msg() != KST_PROG_MSG_WRITTEN; ++i) {
                p5_ms(1u);
            }
            CHECK_EQ(msg(), KST_PROG_MSG_WRITTEN);
        }
        press_leave();
        if (!t->leave) {
            CHECK(until_port(LINK_KST_PWM));
            p5_ms(500u);
            CHECK(g_p5_page.drive);
        }
    }
    if (!t->leave) {
        hold_connect();
    }
    if (t->from_on && t->st == LINK_KST_PWM) {
        CHECK(until_port(LINK_KST_RAIL_OFF));
    }
    CHECK(until_port(t->st));
    if (t->st == LINK_KST_STOPPING || t->st == LINK_KST_PWM) {
        CHECK_EQ(g_p5_page.drive, t->on);
        return;
    }
    /* Past the control task's read of the page. */
    p5_ms(t->st == LINK_KST_LEAVING ? 20u : 300u);
    CHECK_EQ(kst_port_state(&g_rig.port), t->st);
    CHECK_EQ(g_p5_page.drive, t->on);
}

/* SERVO left at each step of a cycle: the port comes back to PWM with the
 * 5V off, and a 5V that is off at the leave does not come on again. */
TEST_CASE(servo_left_at_each_step_of_a_cycle_ends_with_the_5v_off)
{
    for (size_t i = 0; i < STEPS; ++i) {
        at_step(&k_steps[i]);
        const unsigned rises = g_p5_rises;
        p5_goto(SCREEN_OVERVIEW);
        CHECK(until_port(LINK_KST_PWM));
        p5_ms(3000u);
        CHECK(!g_p5_page.drive);
        CHECK_EQ(g_p5_rises, rises);
        p5_done();
    }
}

/* CONNECT left every 50ms of its way, its read included, from 5V off and
 * from 5V on, for a KST servo and for a Chaservo, which enters programming
 * mode on the first sync after a power-up only: the port is let go and the
 * 5V ends off. */
TEST_CASE(servo_left_at_any_time_of_a_connect_lets_the_port_go)
{
    for (int k = 0; k < 4; ++k) {
        unsigned reads = 0u;
        for (uint32_t t = 0u;; t += 50u) {
            p5_bench(SCREEN_SERVO_KST);
            g_rig.sim.needs_power_up = (k & 1) != 0;
            if ((k & 2) != 0) {
                connect();
                press_leave();
                CHECK(until_port(LINK_KST_PWM));
                p5_ms(500u);
            }
            hold_connect();
            p5_ms(t);
            if (kst_prog_state(M) == KST_PROG_PROGRAMMING) {
                p5_done();
                break;
            }
            reads += kst_prog_state(M) == KST_PROG_WORKING;
            const unsigned rises = g_p5_rises;
            p5_goto(SCREEN_OVERVIEW);
            p5_ms(5000u);
            CHECK(!g_p5_page.drive);
            CHECK(g_p5_rises - rises <= 1u);
            CHECK_EQ(kst_port_state(&g_rig.port), LINK_KST_PWM);
            CHECK_EQ(kst_prog_state(M), KST_PROG_PWM);
            CHECK(prog5v_box_live());           /* free for SUPPLY's box */
            p5_done();
        }
        CHECK(reads >= 3u);
    }
}

/* A STOP at each step: off, off after its reset, and nobody's: SERVO left
 * asks nothing more. */
TEST_CASE(a_stop_at_each_step_of_a_cycle_ends_with_the_5v_off)
{
    for (size_t i = 0; i < STEPS; ++i) {
        at_step(&k_steps[i]);
        const unsigned rises = g_p5_rises;
        p5_stop(true);
        p5_ms(300u);
        CHECK(!g_p5_page.drive);
        p5_stop(false);
        p5_ms(5000u);
        CHECK(!g_p5_page.drive);
        CHECK_EQ(g_p5_rises, rises);
        CHECK_EQ(kst_port_state(&g_rig.port), LINK_KST_PWM);
        p5_done();
    }
}

/* Two tools one after the other on one 5V: LIMIT RUN, whose end switches it
 * off, then KST's session, whose CONNECT switches it on by its own hold, and
 * its LEAVE; SERVO left switches it off once. */
TEST_CASE(two_tools_in_sequence_keep_the_5v_servos)
{
    p5_bench(SCREEN_SERVO_LIMRUN);
    hold_start();
    CHECK(servo_screen_limit_running());
    for (int i = 0; i < 1200 && servo_screen_limit_running(); ++i) {
        p5_ms(500u);
    }
    p5_ms(2000u);
    CHECK(!g_p5_page.drive);
    p5_goto(SCREEN_SERVO_KST);
    p5_ms(200u);
    connect();
    press_leave();
    CHECK(until_port(LINK_KST_PWM));
    p5_ms(500u);
    CHECK(g_p5_page.drive);
    p5_goto(SCREEN_SERVO);
    p5_ms(200u);
    CHECK(g_p5_page.drive);
    p5_goto(SCREEN_OVERVIEW);
    p5_ms(500u);
    CHECK(!g_p5_page.drive);
    p5_done();
}

/* SERVO left with a session in PROGRAMMING: the 5V stays on for the held
 * port.  SERVO shown again takes the OFF back; LEAVE there, then SERVO
 * left, switches it off. */
TEST_CASE(a_held_session_keeps_its_5v_until_servo_is_left_for_good)
{
    p5_bench(SCREEN_SERVO_KST);
    connect();
    p5_goto(SCREEN_OVERVIEW);
    p5_ms(3000u);
    CHECK_EQ(kst_port_state(&g_rig.port), LINK_KST_PROGRAMMING);
    CHECK(g_p5_page.drive);
    p5_goto(SCREEN_SERVO_KST);
    p5_ms(300u);
    press_leave();
    CHECK(until_port(LINK_KST_PWM));
    p5_ms(500u);
    CHECK(g_p5_page.drive);
    p5_goto(SCREEN_OVERVIEW);
    p5_ms(500u);
    CHECK(!g_p5_page.drive);
    p5_done();
}

/* LIMIT RUN and RUDDER AUTO left inside a session: the run's own LEAVE
 * gives the port back and the 5V ends off. */
TEST_CASE(a_run_left_inside_its_session_ends_with_the_5v_off)
{
    for (int k = 0; k < 2; ++k) {
        for (uint32_t at = 0u; at < 3000u; at += 500u) {
            p5_bench(k != 0 ? SCREEN_SERVO_RAUTO : SCREEN_SERVO_LIMRUN);
            hold_start();
            CHECK(k != 0 ? servo_screen_rauto_running()
                         : servo_screen_limit_running());
            CHECK(until_port(LINK_KST_LOW));
            p5_ms(at);
            p5_goto(SCREEN_OVERVIEW);
            p5_ms(8000u);
            CHECK_EQ(kst_port_state(&g_rig.port), LINK_KST_PWM);
            CHECK(!g_p5_page.drive);
            p5_done();
        }
    }
}

/* ------------------------------------------------------- the PD mini */

/* The KST rig's PROG PORT behind a PD mini, its output off: the panel's
 * OFF under the port's hold stands until the port lets go, as the SUPPLY
 * page has it (supply_page.h); the output's reading every 100ms. */
static bool g_pd_was;
static unsigned g_pd_rises;

static void pd_ms(uint32_t ms)
{
    for (uint32_t k = 0; k < ms; ++k) {
        const unsigned offs = ra.offs;
        ra_ms(1u);
        if (kst_port_state(&g_rig.port) == LINK_KST_PWM) {
            g_rig.rail_deaf = false;
        } else if (ra.offs != offs) {
            g_rig.rail_deaf = true;
        }
        if (g_rig.ms % 100u == 0u) {
            supply_screen_set_output(g_rig.sup_on);
            ra_pd_reading(g_rig.sup_on);
        }
        if (g_rig.ms % 20u == 0u) {
            supply_screen_set_on_coming(false);
        }
        g_pd_rises += g_rig.sup_on && !g_pd_was;
        g_pd_was = g_rig.sup_on;
    }
}

static bool pd_until(link_kst_state_t st)
{
    for (unsigned i = 0; i < 30000u && kst_port_state(&g_rig.port) != st;
         ++i) {
        pd_ms(1u);
    }
    return kst_port_state(&g_rig.port) == st;
}

static void pd_connect(void)
{
    hold_connect();
    for (int i = 0; i < 20000
                    && kst_prog_state(M) != KST_PROG_PROGRAMMING; ++i) {
        pd_ms(1u);
    }
    CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
    pd_ms(500u);
    CHECK(g_rig.sup_on);
}

static void pd_at_step(const step_t *t)
{
    ra_setup(true, false);
    ra.armed = false;
    servo_screen_set_armed(false);
    g_rig.sup_on = false;
    p5_goto(SCREEN_SERVO_KST);
    pd_ms(300u);
    g_pd_rises = 0u;
    if (t->from_on) {
        pd_connect();
        if (t->leave) {
            edits();
            hold_write();
            for (int i = 0; i < 20000 && msg() != KST_PROG_MSG_WRITTEN; ++i) {
                pd_ms(1u);
            }
            CHECK_EQ(msg(), KST_PROG_MSG_WRITTEN);
        }
        press_port();
        CHECK_EQ(kst_panel_editor(), 3);
        hold(2.1f);
        if (!t->leave) {
            CHECK(pd_until(LINK_KST_PWM));
            pd_ms(500u);
            CHECK(g_rig.sup_on);
        }
    }
    if (!t->leave) {
        hold_connect();
    }
    if (t->from_on && t->st == LINK_KST_PWM) {
        CHECK(pd_until(LINK_KST_RAIL_OFF));
    }
    CHECK(pd_until(t->st));
    if (t->st == LINK_KST_STOPPING || t->st == LINK_KST_PWM) {
        CHECK_EQ(g_rig.sup_on, t->on);
        return;
    }
    pd_ms(t->st == LINK_KST_LEAVING || t->st == LINK_KST_LOW ? 20u : 300u);
    CHECK_EQ(kst_port_state(&g_rig.port), t->st);
    CHECK_EQ(g_rig.sup_on, t->on);
}

/* The PD mini a session switched on, SERVO left at each step of its
 * cycles: off with the port back, and not on again. */
TEST_CASE(servo_left_at_each_step_ends_with_the_pd_mini_off)
{
    for (size_t i = 0; i < STEPS; ++i) {
        pd_at_step(&k_steps[i]);
        const unsigned rises = g_pd_rises;
        p5_goto(SCREEN_OVERVIEW);
        CHECK(pd_until(LINK_KST_PWM));
        pd_ms(3000u);
        CHECK(!g_rig.sup_on);
        CHECK_EQ(g_pd_rises, rises);
        g_rig.rail_deaf = false;
        scr = servo_fn_screen(SERVO_FN_LIVE);
    }
}

int main(void)
{
    RUN(a_limit_run_with_a_read_session_leaves_no_5v_on);
    RUN(a_live_rail_behind_a_5v_that_is_off_has_power);
    RUN(a_kst_session_leaves_no_5v_behind_servo);
    RUN(servo_left_at_each_step_of_a_cycle_ends_with_the_5v_off);
    RUN(servo_left_at_any_time_of_a_connect_lets_the_port_go);
    RUN(a_stop_at_each_step_of_a_cycle_ends_with_the_5v_off);
    RUN(two_tools_in_sequence_keep_the_5v_servos);
    RUN(a_held_session_keeps_its_5v_until_servo_is_left_for_good);
    RUN(a_run_left_inside_its_session_ends_with_the_5v_off);
    RUN(servo_left_at_each_step_ends_with_the_pd_mini_off);
    return test_summary("prog5v_leave");
}
