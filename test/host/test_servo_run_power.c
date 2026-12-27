/**
 * @file test_servo_run_power.c
 * @brief The servo's power after LIMIT RUN (shared/ui/servo_run/servo_run_power.c): the
 *        OFF a run asks however it ends, what the page says of it by the
 *        readings, and the next start, whose own hold switches it on again.
 *        The bench is kst_limrun_rig.h with a PD mini or a supply from
 *        elsewhere; the rbmod carrier's PROG 5V is in test_prog5v_leave.c,
 *        a servo node's port in test_servo_node_start.c, RUDDER AUTO in
 *        test_servo_rauto_kst.c.
 *
 * SPDX-License-Identifier: MIT
 */
#include "kst_limrun_rig.h"

#include "../../shared/ui/servo_run/servo_run_int.h"

uint32_t lim_signature(void);       /* servo_screen_int.h */

/** @brief The OFFs and ONs SUPPLY was asked. */
static struct {
    unsigned offs; /**< OFFs */
    unsigned ons;  /**< ONs  */
} asked;

/** @brief @p ms of the bench, the PD mini doing what SUPPLY is asked and its
 *         rail with it.  @param ms How long. */
static void run_ms(uint32_t ms)
{
    for (uint32_t t = 0u; t < ms; t += 20u) {
        supply_cmd_t c;
        lr_ms(20u);
        if (supply_screen_poll_cmd(&c)) {
            asked.offs += c.off ? 1u : 0u;
            asked.ons += c.on ? 1u : 0u;
            g_rig.sup_on = c.on || (g_rig.sup_on && !c.off);
        }
        if (lr.pd_sent && lr.pd_sent_on != g_rig.sup_on) {
            lr_pd_reading(g_rig.sup_on);
        }
    }
}

/** @brief The servo's end pulses inside PULSE MIN and MAX, for a run that may
 *         not set them. */
static void pulses_inside(void)
{
    kst_image_t img;
    memcpy(img.r, g_rig.sim.reg, sizeof(img.r));
    uint16_t raw = 0u;
    CHECK(kst_field_raw_from_display(KST_F_PULSE_LOWER, 10000, &raw));
    (void)kst_field_set(&img, KST_F_PULSE_LOWER, raw);
    CHECK(kst_field_raw_from_display(KST_F_PULSE_UPPER, 20000, &raw));
    (void)kst_field_set(&img, KST_F_PULSE_UPPER, raw);
    memcpy(g_rig.sim.reg, img.r, sizeof(img.r));
    memcpy(g_rig.sim.acting, img.r, sizeof(img.r));
}

/** @brief LIMIT RUN's SEARCH held, the servo's pulses inside the bench's. */
static void search_held(void)
{
    pulses_inside();
    lr_hold_start();
    CHECK(servo_screen_limit_running());
    run_ms(200u);
    memset(&asked, 0, sizeof(asked));   /* the start's own ON */
}

/** @brief The run to its end. */
static void run_out(void)
{
    for (int i = 0; i < 6000 && servo_screen_limit_running(); ++i) {
        run_ms(100u);
    }
    CHECK(!servo_screen_limit_running());
}

/** @brief The ways a run ends. */
typedef enum {
    E_PASS,  /**< SEARCH+PROG passes                    */
    E_FOUND, /**< SEARCH finds both ends                */
    E_FREE,  /**< SEARCH, neither end binds             */
    E_FAIL,  /**< the servo's pulses past PULSE MIN/MAX */
    E_STOP,  /**< a STOP in the search                  */
    E_COUNT
} end_t;

/* Every end leaves the servo without power: one OFF for the PD mini at least,
 * no ON after it, the bench SAFE.  After an end that went well the card says
 * the OFF is on its way, then that it is done. */
TEST_CASE(every_end_switches_the_servos_power_off)
{
    for (int e = 0; e < (int)E_COUNT; ++e) {
        lr_fresh(false);
        if (e == (int)E_FREE) {
            lr.sv.cfg.stop_lo_us = 600u;
            lr.sv.cfg.stop_hi_us = 2400u;
        }
        if (e == (int)E_FOUND || e == (int)E_FREE) {
            search_held();
        } else {
            lr_start_with(e != (int)E_FAIL);
            run_ms(200u);
            memset(&asked, 0, sizeof(asked));   /* the start's own ON */
        }
        CHECK(servo_screen_limit_running());
        CHECK(g_rig.sup_on);
        if (e == (int)E_STOP) {
            run_ms(20000u);
            CHECK(servo_screen_limit_running());
            CHECK_EQ(asked.offs, 0u);
            CHECK(servo_run_stop());
        }
        run_out();
        const bool well = e < (int)E_FAIL;
        const uint32_t end = g_rig.ms;
        if (well) {
            lr_pd_reading(true);        /* not read off yet */
            CHECK(lr_card_line(TR(SRP_IS_GOING)));
            lr_pd_reading(false);
        }
        lr.rail_mv = 100u;
        run_ms(1000u);
        CHECK(g_rig.ms - end < 2000u);
        if (g_rig.sup_on || asked.offs == 0u || asked.ons != 0u || lr.armed) {
            T_FAIL("end %d: on %d, %u OFFs, %u ONs, armed %d", e,
                   g_rig.sup_on, asked.offs, asked.ons, lr.armed);
        }
        CHECK_EQ(lr_card_line(TR(SRP_IS_OFF)), well);
        run_ms(5000u);
        CHECK(!g_rig.sup_on);
        CHECK_EQ(asked.ons, 0u);
    }
}

/* A second run takes its own 2s hold, and that hold switches the PD mini on
 * again: a tap does not. */
TEST_CASE(the_next_hold_switches_the_power_on_again)
{
    lr_fresh(false);
    search_held();
    run_out();
    lr.rail_mv = 100u;
    run_ms(3000u);
    CHECK(!g_rig.sup_on);
    CHECK_EQ(asked.ons, 0u);
    screen_tap(SV_HOLD_X, SV_HOLD_Y);
    run_ms(1000u);
    CHECK_EQ(asked.ons, 0u);
    ev(SV_HOLD_X, SV_HOLD_Y, TOUCH_EVENT_DOWN, 1);
    run_ms(1800u);
    CHECK_EQ(asked.ons, 0u);
    run_ms(400u);
    ev(SV_HOLD_X, SV_HOLD_Y, TOUCH_EVENT_UP, 1);
    lr.rail_mv = 0u;                    /* the rig's 6.0V again */
    run_ms(200u);
    CHECK_EQ(asked.ons, 1u);
    CHECK(g_rig.sup_on);
}

/* What the bench cannot switch: the card says that the servo has power as long
 * as the rail reads so, that it has none once it does not, and that nobody
 * reads it without a window, whatever the PD mini's output says.  A PD mini off beside a rail that is live is no
 * different. */
TEST_CASE(a_supply_from_elsewhere_is_named)
{
    for (int pd = 0; pd < 2; ++pd) {
        if (pd != 0) {
            lr_fresh(false);
        } else {
            lr_fresh_ext(false);
        }
        search_held();
        run_out();
        if (pd != 0) {
            lr_pd_reading(false);
        } else {
            CHECK(lr_card_line(TR(SRP_IS_ON)));     /* no OFF on its way */
        }
        run_ms(2500u);
        CHECK(lr_card_line(TR(SRP_IS_ON)));
        ui_color_id_t col = UI_C_TEXT;
        (void)svs_run_power(g_rig.ms - 2500u, &col);
        CHECK_EQ(col, UI_C_DANGER);
        lr.rail_mv = 2900u;
        run_ms(200u);
        CHECK(lr_card_line(TR(SRP_IS_OFF)));
        lr.rail_mv = 3000u;
        run_ms(200u);
        CHECK(lr_card_line(TR(SRP_IS_ON)));
        lr.ina = false;                 /* no window any more */
        run_ms(1200u);
        CHECK(lr_card_line(TR(SRP_IS_UNREAD)));
    }
}

/* The card is repainted on its signature, which moves with the line: the
 * windows stop, and with nothing else on the card changing the line does. */
TEST_CASE(a_line_that_changes_repaints_the_card)
{
    lr_fresh_ext(false);
    search_held();
    run_out();
    run_ms(5000u);
    lr.ina = false;
    run_ms(200u);
    CHECK(lr_card_line(TR(SRP_IS_ON)));
    const uint32_t was = lim_signature();
    run_ms(400u);
    CHECK_EQ(lim_signature(), was);
    CHECK(lr_card_line(TR(SRP_IS_ON)));
    run_ms(800u);
    CHECK(lr_card_line(TR(SRP_IS_UNREAD)));
    CHECK(lim_signature() != was);
}

int main(void)
{
    RUN(every_end_switches_the_servos_power_off);
    RUN(the_next_hold_switches_the_power_on_again);
    RUN(a_supply_from_elsewhere_is_named);
    RUN(a_line_that_changes_repaints_the_card);
    return test_summary("servo_run_power");
}
