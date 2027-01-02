/**
 * @file
 * @brief The way out a refused supply ON names (supply_link_refused_by())
 *         against the IOmcu that refused it and the panel's STOP
 *         (failsafe_rig.h).
 *
 * Under test: wherever the refusal is named for the failsafe, a tap on STOP
 * and STOP held 2s let the next ON through, on the PD mini and on the
 * programming ports' 5V, with nothing switched on on the way; wherever it is
 * named for the heartbeat, they do not, and the wire closed again does; a
 * CLEAR by itself starts no role and switches no supply on.
 *
 * SPDX-License-Identifier: MIT
 */
#include "failsafe_rig.h"
#include "link_page_ids.h"
#include "link_pages_control.h"
#include "link_pages_status.h"
#include "supply_link.h"
#include "ui_text.h"

/** @brief The bench's states an ON is refused in. */
static const struct {
    bool restart;     /**< the panel restarted: FAULT 01            */
    bool wire;        /**< the stop button or the wire: FAULT 10    */
    bool on_before;   /**< both supplies were on when it happened   */
} k_states[] = {
    { true,  false, false }, { true,  false, true }, { false, true, false },
    { false, true,  true },  { true,  true,  false }, { true, true, true },
};

/** @brief The IOmcu refuses both ONs in its failsafe or for the heartbeat. */
static void both_refused(void)
{
    CHECK_EQ(pd_ask_on(), LINK_NACK_NOT_ARMED);
    CHECK_EQ(p5_ask_on(), LINK_NACK_NOT_ARMED);
}

/** @brief Nothing is on. */
static void all_off(void)
{
    CHECK(!io.drv.want_output);
    CHECK(!io.psup_pin);
    CHECK(!outputs_armed(&io.bank));
}

TEST_CASE(the_way_out_named_lets_the_next_on_through_in_every_state)
{
    for (size_t k = 0; k < sizeof(k_states) / sizeof(k_states[0]); ++k) {
        bench_up();
        if (k_states[k].on_before) {
            CHECK_EQ(pd_ask_on(), 0u);
            CHECK_EQ(p5_ask_on(), 0u);
            run_ms(100u);
            CHECK(io.drv.want_output && io.psup_pin);
        }
        pn.wire_open = k_states[k].wire;
        run_ms(200u);
        if (k_states[k].restart) {
            panel_restart();
        }
        all_off();
        both_refused();

        if (supply_link_refused_by(faults()) == SUPPLY_LINK_SAY_HEARTBEAT) {
            CHECK(k_states[k].wire);
            /* STOP and its hold lift the failsafe and not this. */
            stop_then_hold_2s();
            both_refused();
            CHECK_EQ(supply_link_refused_by(faults()),
                     SUPPLY_LINK_SAY_HEARTBEAT);
            pn.wire_open = false;
            run_ms(200u);
        } else {
            CHECK_EQ(supply_link_refused_by(faults()),
                     SUPPLY_LINK_SAY_FAILSAFE);
            CHECK(!k_states[k].wire);
            /* It stands by itself: no wait lifts it. */
            run_ms(5000u);
            both_refused();
            const unsigned clears = pn.clears;
            stop_then_hold_2s();
            CHECK_EQ(pn.clears, clears + 1u);
        }
        CHECK(!arming_held(&pn.arm));
        CHECK_EQ(faults(), 0u);
        all_off();
        CHECK_EQ(pd_ask_on(), 0u);
        CHECK_EQ(p5_ask_on(), 0u);
        run_ms(20u);
        CHECK(io.drv.want_output && io.psup_pin);
    }
}

/* With both faults the heartbeat is named first; the wire closed again
 * leaves the failsafe, and the next refusal names that and STOP. */
TEST_CASE(with_both_faults_each_refusal_names_the_way_out_of_its_own)
{
    bench_up();
    pn.wire_open = true;
    panel_restart();
    CHECK_EQ(faults(), LINK_FAULT_LINK_SILENT | LINK_FAULT_HEARTBEAT);
    CHECK_EQ(supply_link_refused_by(faults()), SUPPLY_LINK_SAY_HEARTBEAT);
    pn.wire_open = false;
    run_ms(200u);
    both_refused();
    CHECK_EQ(supply_link_refused_by(faults()), SUPPLY_LINK_SAY_FAILSAFE);
    stop_then_hold_2s();
    CHECK_EQ(pd_ask_on(), 0u);
}

/* What a CLEAR releases: the failsafe and the arm latch, for every writer of
 * it.  A motor at 70% and a servo off center were ARMED and both supplies on
 * as the panel went; after the CLEAR nothing drives and nothing is on for
 * 10s, ARM reads 0, and each supply takes its own ON alone. */
TEST_CASE(a_clear_starts_no_role_and_no_supply)
{
    bench_up();
    (void)outputs_set_role(&io.bank, 0u, OUT_ROLE_THROTTLE);
    (void)outputs_set_role(&io.bank, 1u, OUT_ROLE_SURFACE);
    pn_clear(NULL);
    const uint16_t arm[1] = { LINK_ARM_ALL };
    link_msg_t r;
    CHECK(xchg(LINK_OP_WRITE, LINK_PAGE_CONTROL, LINK_CT_ARM, 1u, arm, &r));
    CHECK_EQ(r.op, LINK_OP_ACK);
    (void)outputs_set(&io.bank, 0u, (uint16_t)(OUT_SPAN * 7u / 10u), pn.t);
    (void)outputs_set(&io.bank, 1u, (uint16_t)(OUT_SPAN / 4u), pn.t);
    CHECK_EQ(pd_ask_on(), 0u);
    CHECK_EQ(p5_ask_on(), 0u);
    run_ms(100u);
    CHECK(outputs_driving(&io.bank));
    CHECK(io.drv.want_output && io.psup_pin);

    panel_restart();
    CHECK_EQ(faults(), LINK_FAULT_LINK_SILENT);
    all_off();
    pn_clear(NULL);
    CHECK_EQ(faults(), 0u);
    CHECK(!link_dev_arm_latched(&io.dev));
    for (unsigned i = 0u; i < 10000u; ++i) {
        run_ms(1u);
        all_off();
        CHECK(!outputs_driving(&io.bank));
        CHECK_EQ(io.control[LINK_CT_ARM], 0u);
    }
    CHECK_EQ(p5_ask_on(), 0u);
    run_ms(20u);
    CHECK(io.psup_pin && !io.drv.want_output);
    CHECK(!outputs_driving(&io.bank));
}

/* The texts of the failsafe name STOP, which every screen's band has, and
 * no ARM; those of the heartbeat name no STOP hold. */
TEST_CASE(the_texts_name_a_control_every_screen_has)
{
    for (int l = 0; l < 2; ++l) {
        ui_text_set_language(l == 0 ? UI_LANG_EN : UI_LANG_DE);
        const char *const fs[] = { TR(ALERT_SUPPLY_REFUSED_FAILSAFE),
                                   TR(ALERT_P5_FAILSAFE), TR(KP_R_UNSAFE),
                                   TR(HP_UNSAFE_2) };
        for (size_t k = 0; k < sizeof(fs) / sizeof(fs[0]); ++k) {
            CHECK(strstr(fs[k], "STOP") != NULL);
            CHECK(strstr(fs[k], "2s") != NULL);
            CHECK(strstr(fs[k], "ARM") == NULL);
        }
        CHECK(strstr(TR(BH_F_LINK_SILENT), "STOP") != NULL);
        CHECK(strstr(TR(KP_R_NO_BEAT), "2s") == NULL);
        CHECK(strstr(TR(KP_R_NO_BEAT), "10") != NULL);
        CHECK(strstr(TR(ALERT_SUPPLY_REFUSED_BEAT), "2s") == NULL);
        CHECK(strstr(TR(ALERT_SUPPLY_REFUSED_BEAT), "10") != NULL);
        const char *const hw[] = { TR(ALERT_SUPPLY_REFUSED_HWSTOP),
                                   TR(KP_R_HWSTOP) };
        for (size_t k = 0; k < sizeof(hw) / sizeof(hw[0]); ++k) {
            CHECK(strstr(hw[k], "HWSTOP") != NULL);
            CHECK(strstr(hw[k], "10") == NULL);
            CHECK(strstr(hw[k], "2s") == NULL);
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

int main(void)
{
    RUN(the_way_out_named_lets_the_next_on_through_in_every_state);
    RUN(with_both_faults_each_refusal_names_the_way_out_of_its_own);
    RUN(a_clear_starts_no_role_and_no_supply);
    RUN(the_texts_name_a_control_every_screen_has);
    return test_summary("supply_refused");
}
