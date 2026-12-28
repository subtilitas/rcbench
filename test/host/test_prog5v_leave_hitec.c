/**
 * @file
 * @brief The ports' 5V of the rbmod carrier over the Hitec programmer's power
 *         cycles, both series (prog5v_box.c, hitec_panel_touch.c,
 *         hitec_port.c): SERVO left at any time of a CONNECT or a LEAVE ends
 *         with the 5V off once the port is let go, and a 5V that is off at the
 *         leave does not come on again.
 *
 * The rig is hitec_limit_panel_rig.h; the page is read every 200ms.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "hitec_limit_panel_rig.h"

#include "link_pages_hitec.h"
#include "overview_screen.h"
#include "prog5v_box.h"
#include "servo_ready_int.h"
#include "ui_board.h"
#include "../../shared/ui/supply/prog5v_box_test.h"

static unsigned g_rises;
static bool g_was;
static bool g_read_on, g_read_port;     /* the page as last read */

/* 1ms of the bench: the IOmcu's page refuses a session's ON after the
 * panel's OFF until the port lets go (prog_supply.h). */
static void p5_ms(uint32_t ms)
{
    for (uint32_t k = 0; k < ms; ++k) {
        hl_ms(1u);
        const bool held = hitec_port_state(&g_port) != LINK_HITEC_FREE;
        if (!held) {
            g_hw.set_ok = true;
        }
        if (g_ms % 200u == 0u) {
            g_read_on = g_hw.v.on;
            g_read_port = held;
        }
        prog5v_box_publish(g_read_on ? 3u : 2u, 21u,
                           prog5v_box_held_port(-1, held ? (int)CH : -1,
                                                g_read_port));
        prog5v_cmd_t c;
        if (g_ms % 20u == 0u && prog5v_box_poll_cmd(&c)) {
            CHECK(c.off);
            (void)hw_supply_set(NULL, false, 0u, 0u);
            g_hw.set_ok = !held;
        }
        if (g_ms % 20u == 0u) {
            prog5v_box_set_on_coming(false);
        }
        g_rises += g_hw.v.asked_on && !g_was;
        g_was = g_hw.v.asked_on;
    }
}

static void at_hitec(uint8_t family)
{
    hl_fresh(false);
    rig_at(SUPPLY_READY, true);
    g_fixed = true;
    if (family == (uint8_t)HITEC_CLASSIC) {
        servo_hs5645();
    } else {
        servo_d485();
    }
    settings_set(SET_HITEC_SERIES, (float)family);
    ui_board_set(OUTBIND_BOARD_RBMOD);
    prog5v_box_reset();
    g_rises = 0u;
    g_was = false;
    g_read_on = g_read_port = false;
    ui_router_goto(SCREEN_SERVO_HITEC);
    scr = servo_fn_screen(SERVO_FN_HITEC);
    p5_ms(400u);
    CHECK_EQ(hitec_prog_state(model()), HITEC_PROG_PWM);
}

static void leave_servo(void)
{
    ui_router_goto(SCREEN_OVERVIEW);
    scr = overview_screen();
}

static bool until_state(hitec_prog_state_t st)
{
    for (int i = 0; i < 30000 && hitec_prog_state(model()) != st; ++i) {
        p5_ms(1u);
    }
    return hitec_prog_state(model()) == st;
}

/* SERVO left now: 8s later the 5V is off, and an ON on its way to the
 * servo as the screen went lasted under 100ms, the OFF's way to the
 * IOmcu. */
static void left_ends_off(void)
{
    const bool was = g_hw.v.asked_on;
    const unsigned rises = g_rises;
    uint32_t on_ms = 0u;

    leave_servo();
    for (uint32_t k = 0; k < 8000u; ++k) {
        p5_ms(1u);
        on_ms += g_hw.v.asked_on ? 1u : 0u;
    }
    CHECK(!g_hw.v.asked_on);
    CHECK_EQ(hitec_port_state(&g_port), LINK_HITEC_FREE);
    CHECK_EQ(hitec_prog_state(model()), HITEC_PROG_PWM);
    CHECK(g_rises - rises <= 1u);
    CHECK(was || on_ms < 100u);
}

/* CONNECT left every 100ms of its way: OPEN, the off time, the ON, the
 * entry, the read; the port is let go. */
TEST_CASE(servo_left_during_a_connect_ends_with_the_5v_off)
{
    for (uint8_t f = 0; f < 2; ++f) {
        unsigned n = 0u;
        unsigned reads = 0u;
        for (uint32_t t = 0u;; t += 100u) {
            at_hitec(f);
            CHECK_EQ(hitec_prog_connect(model()), HITEC_PROG_MSG_NONE);
            p5_ms(t);
            const hitec_prog_state_t st = hitec_prog_state(model());
            if (st == HITEC_PROG_HELD) {
                break;
            }
            reads += st == HITEC_PROG_READING;
            left_ends_off();
            ++n;
        }
        CHECK(n >= 8u);
        CHECK(reads >= 3u);
    }
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    prog5v_box_reset();
}

/* CONNECT left at each ms of its OPEN: the port opened after the leave is
 * closed with no entry step, so the 5V does not come on. */
TEST_CASE(servo_left_during_the_open_starts_no_entry)
{
    for (uint8_t f = 0; f < 2; ++f) {
        unsigned n = 0u;
        for (uint32_t t = 0u;; ++t) {
            at_hitec(f);
            CHECK_EQ(hitec_prog_connect(model()), HITEC_PROG_MSG_NONE);
            p5_ms(t);
            if (hitec_prog_state(model()) != HITEC_PROG_OPENING) {
                break;
            }
            const unsigned rises = g_rises;
            leave_servo();
            bool entry = false;
            for (uint32_t k = 0; k < 2000u; ++k) {
                p5_ms(1u);
                entry |= hitec_prog_state(model()) == HITEC_PROG_ENTERING;
            }
            CHECK(!entry);
            CHECK_EQ(g_rises, rises);
            CHECK_EQ(hitec_port_state(&g_port), LINK_HITEC_FREE);
            CHECK_EQ(hitec_prog_state(model()), HITEC_PROG_PWM);
            ++n;
        }
        CHECK(n >= 2u);
    }
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    prog5v_box_reset();
}

/* LEAVE left every 100ms: the classic series' power cycle and the D
 * series' restart, the port let go or not. */
TEST_CASE(servo_left_during_a_leave_ends_with_the_5v_off)
{
    for (uint8_t f = 0; f < 2; ++f) {
        unsigned n = 0u;
        for (uint32_t t = 0u;; t += 100u) {
            at_hitec(f);
            CHECK_EQ(hitec_prog_connect(model()), HITEC_PROG_MSG_NONE);
            p5_ms(100u);
            CHECK(until_state(HITEC_PROG_HELD));
            p5_ms(300u);
            CHECK(prog5v_box_on());
            CHECK_EQ(hitec_prog_leave(model()), HITEC_PROG_MSG_NONE);
            p5_ms(t);
            const bool leaving =
                hitec_prog_state(model()) == HITEC_PROG_LEAVING;
            left_ends_off();
            ++n;
            if (!leaving) {
                break;              /* and once with the port let go */
            }
        }
        CHECK(n >= 2u);
    }
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    prog5v_box_reset();
}

/* A session open and idle keeps its 5V over the leave; SERVO shown again
 * takes the OFF owed back. */
TEST_CASE(an_open_session_keeps_the_5v_over_the_leave)
{
    at_hitec((uint8_t)HITEC_CLASSIC);
    CHECK_EQ(hitec_prog_connect(model()), HITEC_PROG_MSG_NONE);
    p5_ms(100u);
    CHECK(until_state(HITEC_PROG_HELD));
    leave_servo();
    p5_ms(2000u);
    CHECK(g_hw.v.on);
    ui_router_goto(SCREEN_SERVO_HITEC);
    scr = servo_fn_screen(SERVO_FN_HITEC);
    p5_ms(200u);
    CHECK_EQ(hitec_prog_leave(model()), HITEC_PROG_MSG_NONE);
    CHECK(until_state(HITEC_PROG_PWM));
    p5_ms(400u);
    CHECK(g_hw.v.on);
    leave_servo();
    p5_ms(200u);
    CHECK(!g_hw.v.asked_on);
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    prog5v_box_reset();
}

int main(void)
{
    RUN(servo_left_during_a_connect_ends_with_the_5v_off);
    RUN(servo_left_during_the_open_starts_no_entry);
    RUN(servo_left_during_a_leave_ends_with_the_5v_off);
    RUN(an_open_session_keeps_the_5v_over_the_leave);
    return test_summary("prog5v_leave_hitec");
}
