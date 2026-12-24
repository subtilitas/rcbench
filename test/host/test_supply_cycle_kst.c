/*
 * The PD mini over the KST programmer's power cycles, and SERVO left at any
 * time of them: kst_panel.c, kst_prog.c, kst_link.c, kst_port.c and the servo
 * of kst_sim.h on the supply of supply_cycle_rig.h.  CONNECT, and LEAVE after
 * a write, keep the output off for KST_PORT_RAIL_OFF_MS and switch it on
 * again.
 *
 * Under test, with the panel's read of the SUPPLY page every 100ms and its
 * sample every 50ms at every phase against the cycle: after a LEAVE with
 * SERVO shown the output on is SERVO's and goes off as SERVO is left; SERVO
 * left at any time of the LEAVE or of the CONNECT ends with the output off
 * and with no fault counted, on the PD mini and on the ports' own 5V.
 *
 * SPDX-License-Identifier: MIT
 */
#include "kst_panel_rig.h"
#include "supply_cycle_rig.h"

#define KST_MV 6000u
#define KST_MA 1000u

static bool g_shown;        /* SERVO is the screen shown */

static bool port_set(void *ctx, bool on, uint16_t mv, uint16_t ma)
{
    (void)ctx;
    return sup_set(on, mv, ma);
}

/* @p n ms of the bench, the render loop's frame every 16ms. */
static void cyc_ms(uint32_t n)
{
    for (uint32_t i = 0u; i < n; ++i) {
        const bool frame = g_rig.ms % 16u == 0u;

        sup_iomcu_ms(g_rig.ms, kst_port_state(&g_rig.port) != LINK_KST_PWM,
                     kst_port_writing(&g_rig.port));
        sim_power(&g_rig.sim, sup.drv.st.output);
        if (g_rig.ms % 5u == 0u) {
            sup_control_pass(g_rig.ms);
            g_rig.sup_on = sup.on;
        }
        if (frame) {
            sup_frame();
        }
        rig_step(frame);
        if (frame) {
            /* The page's word comes with the HITEC feed (hpn_supply_sync()). */
            supply_screen_set_held(SUPPLY_HOLD_PAGE,
                                   supply_link_port_held(&sup.l));
            if (g_shown) {
                sup_servo_tick();
            }
        }
    }
}

/* A bench in PWM on the PD mini. */
static void at_pwm(bool on, uint32_t read_at, uint32_t sample_at)
{
    fresh();
    supply_screen()->reset();
    supply_screen_settings_loaded();
    g_rig.rail = true;
    g_rig.sup_mv = KST_MV;
    g_rig.sup_ma = KST_MA;
    link_up();
    g_rig.port.hw.supply = sup_view;
    g_rig.port.hw.supply_set = port_set;
    g_shown = true;
    sup_start(g_rig.ms, on ? SUPPLY_BY_SERVO : SUPPLY_BY_NONE, KST_MV,
              KST_MA, read_at, sample_at);
    cyc_ms(200u);
    CHECK_EQ(kst_prog_state(M), KST_PROG_PWM);
}

/* Until the model is in @p st, 30s at most. */
static bool cyc_until(kst_prog_state_t st)
{
    for (unsigned i = 0u; i < 30000u && kst_prog_state(M) != st; ++i) {
        cyc_ms(1u);
    }
    return kst_prog_state(M) == st;
}

/* CONNECT and the read, and a write with @p wrote: a LEAVE cycles then. */
static void held(bool wrote, uint32_t read_at, uint32_t sample_at)
{
    at_pwm(true, read_at, sample_at);
    CHECK_EQ(kst_prog_connect(M, RIG_PORT), KST_PROG_MSG_NONE);
    cyc_ms(50u);
    CHECK(cyc_until(KST_PROG_PROGRAMMING));
    if (wrote) {
        CHECK_EQ(kst_prog_type_set(M, kst_prog_type_guess(M)),
                 KST_PROG_MSG_NONE);
        edits();
        hold_write();
        for (unsigned i = 0; i < 20000u && msg() != KST_PROG_MSG_WRITTEN; ++i) {
            cyc_ms(1u);
        }
        CHECK_EQ(msg(), KST_PROG_MSG_WRITTEN);
    }
    cyc_ms(500u);
}

/* SERVO left, as servo_screen.c leaves it. */
static void servo_left(void)
{
    if (kst_panel_servo_left()) {
        supply_screen_give_up();
    }
    kst_panel_leave();
    supply_screen_left(SUPPLY_BY_SERVO);
    g_shown = false;
}

#define READS   20u
#define SAMPLES 5u

TEST_CASE(after_a_leave_the_output_on_is_servos)
{
    unsigned nobodys = 0u, left_on = 0u, cycles = 0u;

    for (uint32_t i = 0u; i < 2u * READS * SAMPLES; ++i) {
        held(i >= READS * SAMPLES, (i % READS) * 5u,
             (i / READS % SAMPLES) * 10u);
        const unsigned ons = sup.ons;

        CHECK_EQ(kst_prog_leave(M), KST_PROG_MSG_NONE);
        cyc_ms(50u);
        CHECK(cyc_until(KST_PROG_PWM));
        cyc_ms(1000u);
        cycles += sup.ons - ons;
        CHECK_EQ(kst_port_state(&g_rig.port), LINK_KST_PWM);
        CHECK(sup_out_on());
        nobodys += supply_screen_owner() != SUPPLY_BY_SERVO ? 1u : 0u;
        servo_left();
        cyc_ms(1000u);
        left_on += sup_out_on() ? 1u : 0u;
    }
    CHECK_EQ(cycles, READS * SAMPLES);
    CHECK_EQ(nobodys, 0u);
    CHECK_EQ(left_on, 0u);
}

/* SERVO left every 97ms of a LEAVE or a CONNECT, from another ms at each
 * phase; the CONNECT with the output @p on before it. */
static sup_tally_t left_during(bool leave, bool on)
{
    const kst_prog_state_t end = leave ? KST_PROG_PWM : KST_PROG_PROGRAMMING;
    sup_tally_t t = { 0u, 0u, 0u };

    for (uint32_t r = 0u; r < READS; ++r) {
        bool ended = false;

        for (uint32_t at = 20u + r * 5u; !ended; at += 97u) {
            if (leave) {
                held(true, r * 5u, (r % SAMPLES) * 10u);
                CHECK_EQ(kst_prog_leave(M), KST_PROG_MSG_NONE);
            } else {
                at_pwm(on, r * 5u, (r % SAMPLES) * 10u);
                CHECK_EQ(kst_prog_connect(M, RIG_PORT), KST_PROG_MSG_NONE);
            }
            cyc_ms(at);
            ended = kst_prog_state(M) == end;
            if (ended && !leave) {
                break;          /* connected: SERVO left owes its OFF */
            }
            const bool was = sup_out_on();

            servo_left();
            sup_after_left(&t, was, cyc_ms);
            /* The panel's own OFF is no fault of the supply's. */
            CHECK_EQ(kst_link_faults(&g_rig.link), 0u);
            CHECK(msg() != KST_PROG_MSG_SES + LINK_KST_RESULT_SUPPLY);
            CHECK_EQ(kst_port_state(&g_rig.port), LINK_KST_PWM);
        }
    }
    return t;
}

TEST_CASE(servo_left_during_a_leave_ends_with_the_output_off)
{
    const sup_tally_t t = left_during(true, true);

    CHECK(t.n >= 100u);
    CHECK_EQ(t.on, 0u);
    CHECK(t.again_ms <= 100u);      /* an ON given before the OFF came */
}

TEST_CASE(servo_left_during_a_connect_ends_with_the_output_off)
{
    for (unsigned k = 0u; k < 2u; ++k) {
        const sup_tally_t t = left_during(false, k != 0u);

        CHECK(t.n >= 100u);
        CHECK_EQ(t.on, 0u);
        CHECK(t.again_ms <= 100u);
    }
}

/* The rbmod carrier's own 5V (prog_supply.h), its OFF every 97ms of a
 * LEAVE's cycle, as SERVO left writes it: off at the end, and no fault. */
TEST_CASE(the_ports_own_5v_cut_in_a_leave_is_no_fault)
{
    static prog_supply_t ps;
    static const uint16_t k_word[2] = { 0u, 1u };
    unsigned cut = 0u;

    for (uint32_t at = 20u; at < 2200u; at += 97u) {
        fresh();
        supply_screen()->reset();
        supply_screen_settings_loaded();
        prog_supply_init(&ps, 21u, 5000u);
        CHECK_EQ(prog_supply_write(&ps, LINK_PS_PANEL, 1u, &k_word[1], true),
                 0u);
        g_rig.psup = &ps;
        g_rig.rail = true;
        g_rig.on_rail = true;
        g_rig.fixed = true;
        g_rig.sup_mv = 5000u;
        g_rig.sup_ma = KST_MA;
        CHECK_EQ(prog_supply_write(&ps, LINK_PS_OUTPUT, 1u, &k_word[1], true),
                 0u);
        connected();
        edits();
        hold_write();
        settle();
        CHECK_EQ(msg(), KST_PROG_MSG_WRITTEN);
        CHECK_EQ(kst_prog_leave(M), KST_PROG_MSG_NONE);
        rig_frames(at);
        const bool out = kst_port_state(&g_rig.port) != LINK_KST_PWM;

        CHECK_EQ(prog_supply_write(&ps, LINK_PS_OUTPUT, 1u, &k_word[0], true),
                 0u);
        rig_frames(4000u);
        CHECK(!ps.drive);
        CHECK_EQ(kst_port_state(&g_rig.port), LINK_KST_PWM);
        CHECK_EQ(kst_link_faults(&g_rig.link), 0u);
        CHECK(msg() != KST_PROG_MSG_SES + LINK_KST_RESULT_SUPPLY);
        cut += out ? 1u : 0u;
    }
    CHECK(cut >= 10u);
}

int main(void)
{
    RUN(after_a_leave_the_output_on_is_servos);
    RUN(servo_left_during_a_leave_ends_with_the_output_off);
    RUN(servo_left_during_a_connect_ends_with_the_output_off);
    RUN(the_ports_own_5v_cut_in_a_leave_is_no_fault);
    return test_summary("supply_cycle_kst");
}
