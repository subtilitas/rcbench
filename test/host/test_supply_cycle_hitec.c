/**
 * @file
 * @brief The PD mini over the Hitec programmer's power cycles, both series, and
 *         SERVO left at any time of them: hitec_panel.c, hitec_prog.c,
 *         hitec_link.c, hitec_port.c and the servo of hitec_sim.h on the supply
 *         of supply_cycle_rig.h.
 *
 * A classic servo is entered and left by a cycle; a D series one by none.
 *
 *
 * Under test, with the panel's read of the SUPPLY page every 100ms and its
 * sample every 50ms at every phase against the cycle: after a LEAVE with
 * SERVO shown the output on is SERVO's and goes off as SERVO is left; SERVO
 * left at any time of the LEAVE or of the CONNECT ends with the output off.
 *
 * SPDX-License-Identifier: MIT
 */
#include "hitec_panel_rig.h"
#include "link_pages_hitec.h"
#include "link_pages_supply.h"
#include "link_version.h"
#include "supply_cycle_rig.h"

/* The port's request on the page; an ON gives the servo its boot. */
static bool port_set(void *ctx, bool on, uint16_t mv, uint16_t ma)
{
    const bool taken = sup_set(on, mv, ma);

    (void)ctx;
    if (on && taken) {
        g_drv.boot_pending = true;
    }
    return taken;
}

static bool g_shown;        /* SERVO is the screen shown */

/* @p n ms of the bench. */
static void cyc_ms(uint32_t n)
{
    for (uint32_t i = 0u; i < n; ++i) {
        tick_as(g_safe, false);
        sup_iomcu_ms(g_ms, hitec_port_state(&g_port) != LINK_HITEC_FREE,
                     false);
        supply_page_port_view(&sup.pg, &g_hw.v);
        if (g_ms % HITEC_LINK_POLL_MS == 0u) {
            sup_control_pass(g_ms);
            g_offs = sup.offs;
            if (sup_off_seen()) {
                hitec_link_error(&g_l);
            }
            control_pass();
            g_f.supply_read = sup.on;
            g_f.supply_held = supply_link_port_held(&sup.l);
        }
        if (g_ms % g_frame_ms == 0u) {
            sup_frame();
            frame();
            if (g_shown) {
                sup_servo_tick();
            }
        }
    }
}

/* A bench in PWM with the series set and the servo on the line. */
static void at_pwm(uint8_t family, bool on, uint32_t read_at,
                   uint32_t sample_at)
{
    open_at(SUPPLY_READY, UI_LANG_EN);
    if (family == (uint8_t)HITEC_CLASSIC) {
        servo_hs5645();
    } else {
        servo_d485();
    }
    CHECK(hitec_prog_series_set(model(), (hitec_family_t)family));
    g_hw.follow = false;
    g_port.hw.supply = sup_view;
    g_port.hw.supply_set = port_set;
    g_shown = true;
    sup_start(g_ms, on ? SUPPLY_BY_SERVO : SUPPLY_BY_NONE, MV, MA,
              read_at, sample_at);
    cyc_ms(200u);
    CHECK_EQ(pstate(), HITEC_PROG_PWM);
}

/* Until the model is in @p st, 30s at most. */
static bool cyc_until(hitec_prog_state_t st)
{
    for (unsigned i = 0u; i < 30000u && pstate() != st; ++i) {
        cyc_ms(1u);
    }
    return pstate() == st;
}

/* CONNECT and the read, to HELD. */
static void held(uint8_t family, uint32_t read_at, uint32_t sample_at)
{
    at_pwm(family, true, read_at, sample_at);
    CHECK_EQ(hitec_prog_connect(model()), HITEC_PROG_MSG_NONE);
    CHECK(cyc_until(HITEC_PROG_HELD));
    cyc_ms(500u);
}

/* SERVO left, as servo_screen.c leaves it. */
static void servo_left(void)
{
    const bool connecting = hitec_panel_servo_left();

    if (connecting) {
        supply_screen_give_up();
    }
    hitec_panel_leave();
    supply_screen_left(SUPPLY_BY_SERVO);
    g_shown = false;
}

/* The phases tried: every 5ms of the read's period, every 10ms of the
 * sample's. */
#define READS   20u
#define SAMPLES 5u

/* Whose an output on is in PWM, SERVO shown, and what is left of it 1s
 * after SERVO was. */
static void owned_until_left(unsigned *nobodys, unsigned *left_on)
{
    cyc_ms(1000u);
    CHECK_EQ(hitec_port_state(&g_port), LINK_HITEC_FREE);
    *nobodys += (sup_out_on() && supply_screen_owner() != SUPPLY_BY_SERVO)
                    ? 1u : 0u;
    servo_left();
    cyc_ms(1000u);
    *left_on += sup_out_on() ? 1u : 0u;
}

TEST_CASE(after_a_leave_the_output_on_is_servos)
{
    unsigned nobodys = 0u, left_on = 0u;

    for (uint32_t i = 0u; i < READS * SAMPLES; ++i) {
        held(HITEC_CLASSIC, (i % READS) * 5u, (i / READS) * 10u);
        CHECK_EQ(hitec_prog_leave(model()), HITEC_PROG_MSG_NONE);
        CHECK(cyc_until(HITEC_PROG_PWM));
        owned_until_left(&nobodys, &left_on);
    }
    CHECK_EQ(nobodys, 0u);
    CHECK_EQ(left_on, 0u);
}

/* No `+` from the servo: the port stays held with the output on, and the
 * operator's LEAVE lets go. */
TEST_CASE(after_a_connect_not_answered_the_output_on_is_servos)
{
    unsigned nobodys = 0u, left_on = 0u;

    for (uint32_t i = 0u; i < READS * SAMPLES; ++i) {
        at_pwm(HITEC_CLASSIC, i % 2u != 0u, (i % READS) * 5u,
               (i / READS) * 10u);
        g_drv.c_entry = false;
        g_drv.boot_ns = 4000000000u;
        CHECK_EQ(hitec_prog_connect(model()), HITEC_PROG_MSG_NONE);
        CHECK(cyc_until(HITEC_PROG_HELD));
        CHECK(sup_out_on());
        CHECK_EQ(hitec_prog_leave(model()), HITEC_PROG_MSG_NONE);
        CHECK(cyc_until(HITEC_PROG_PWM));
        owned_until_left(&nobodys, &left_on);
    }
    CHECK_EQ(nobodys, 0u);
    CHECK_EQ(left_on, 0u);
}

/* SERVO left every 61ms of a LEAVE or a CONNECT, from another ms at each
 * phase; the CONNECT with the output @p on before it, on an IOmcu of
 * protocol 4.@p minor. */
static sup_tally_t left_during(uint8_t family, bool leave, bool on,
                               uint8_t minor)
{
    const hitec_prog_state_t end = leave ? HITEC_PROG_PWM : HITEC_PROG_HELD;
    sup_tally_t t = { 0u, 0u, 0u };

    for (uint32_t r = 0u; r < READS; ++r) {
        bool ended = false;

        for (uint32_t at = r * 3u; !ended; at += 61u) {
            if (leave) {
                held(family, r * 5u, (r % SAMPLES) * 10u);
                CHECK_EQ(hitec_prog_leave(model()), HITEC_PROG_MSG_NONE);
            } else {
                at_pwm(family, on, r * 5u, (r % SAMPLES) * 10u);
                CHECK_EQ(hitec_prog_connect(model()), HITEC_PROG_MSG_NONE);
            }
            sup.minor = minor;
            cyc_ms(at);
            ended = pstate() == end;
            if (ended && !leave) {
                break;          /* connected: SERVO left owes its OFF */
            }
            const bool was = sup_out_on();

            servo_left();
            sup_after_left(&t, was, cyc_ms);
            CHECK_EQ(hitec_port_state(&g_port), LINK_HITEC_FREE);
        }
    }
    return t;
}

TEST_CASE(servo_left_during_a_leave_ends_with_the_output_off)
{
    sup_tally_t t = left_during(HITEC_CLASSIC, true, true,
                                LINK_PROTOCOL_MINOR);

    CHECK(t.n >= 100u);
    CHECK_EQ(t.on, 0u);
    CHECK(t.again_ms <= 100u);      /* an ON given before the OFF came */
    t = left_during(HITEC_D, true, true, LINK_PROTOCOL_MINOR);
    CHECK(t.n >= READS);
    CHECK_EQ(t.on, 0u);
    CHECK_EQ(t.again_ms, 0u);
}

TEST_CASE(servo_left_during_a_connect_ends_with_the_output_off)
{
    for (unsigned k = 0u; k < 4u; ++k) {
        const sup_tally_t t = left_during(k < 2u ? HITEC_CLASSIC : HITEC_D,
                                          false, k % 2u != 0u,
                                          LINK_PROTOCOL_MINOR);

        CHECK(t.n >= 100u);
        CHECK_EQ(t.on, 0u);
        CHECK(t.again_ms <= 100u);
    }
}

/* An IOmcu older than 4.31 gets the OFF as the port lets go. */
TEST_CASE(on_an_older_iomcu_the_off_goes_as_the_port_lets_go)
{
    const sup_tally_t t = left_during(HITEC_CLASSIC, true, true,
                                      LINK_MINOR_PORT_CUT - 1u);

    CHECK(t.n >= 100u);
    CHECK_EQ(t.on, 0u);
    CHECK(t.again_ms <= 300u);
}

/* OUTPUT OFF tapped every 97ms of a CONNECT or a LEAVE, from another ms at
 * each phase; the CONNECT with the output @p on before it. */
static sup_off_tally_t off_during(uint8_t family, bool leave, bool on)
{
    const hitec_prog_state_t end = leave ? HITEC_PROG_PWM : HITEC_PROG_HELD;
    sup_off_tally_t t = { 0u, 0u, 0u, 0u, 0u };

    for (uint32_t r = 0u; r < READS; ++r) {
        bool ended = false;

        for (uint32_t at = 1u + r * 2u; !ended; at += 97u) {
            if (leave) {
                held(family, r * 5u, (r % SAMPLES) * 10u);
                CHECK_EQ(hitec_prog_leave(model()), HITEC_PROG_MSG_NONE);
            } else {
                at_pwm(family, on, r * 5u, (r % SAMPLES) * 10u);
                CHECK_EQ(hitec_prog_connect(model()), HITEC_PROG_MSG_NONE);
            }
            cyc_ms(at);
            ended = pstate() == end;
            sup_person_off(&t, cyc_ms);
            /* Read already, and gone with its supply: no CONNECT was cut. */
            if (!leave && !ended && msg() != HITEC_PROG_MSG_OFF_ASKED
                && msg() != HITEC_PROG_MSG_READ) {
                ++t.unsaid;
            }
        }
    }
    return t;
}

/* After a person's OFF no ON without a new press, and the page of a CONNECT
 * it cut says so. */
TEST_CASE(an_output_off_tapped_at_any_time_lasts)
{
    for (unsigned k = 0u; k < 6u; ++k) {
        const sup_off_tally_t t = off_during(k < 3u ? HITEC_CLASSIC : HITEC_D,
                                             k % 3u == 2u, k % 3u != 0u);

        CHECK(t.n >= READS);
        CHECK(k >= 3u || t.off >= 10u);
        CHECK_EQ(t.again, 0u);
        CHECK_EQ(t.on, 0u);
        CHECK_EQ(t.unsaid, 0u);
    }
}

int main(void)
{
    RUN(after_a_leave_the_output_on_is_servos);
    RUN(after_a_connect_not_answered_the_output_on_is_servos);
    RUN(servo_left_during_a_leave_ends_with_the_output_off);
    RUN(servo_left_during_a_connect_ends_with_the_output_off);
    RUN(on_an_older_iomcu_the_off_goes_as_the_port_lets_go);
    RUN(an_output_off_tapped_at_any_time_lasts);
    return test_summary("supply_cycle_hitec");
}
