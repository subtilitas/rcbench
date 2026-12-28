/**
 * @file
 * @brief LIMIT RUN's question on an end near the center, in a batch on an
 *        servo node(9x) that takes the panel's hold: the node's own modules
 *        (node_core_far.h) behind the panel's controller.
 *
 * The rule: the grant stands as long as the question does, 300s and 60s for GO
 * ON, and no card opens on the node.  Where it ends under the question nothing is written,
 * every output is off and the reason is named.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "plane_batch_core_rig.h"
#include "servo_end_ask.h"
#include "servo_limit_state.h"
#include "../../shared/ui/servo_run/servo_end_ask_test.h"

/** @brief The last rail and ports read on, and when. */
static struct {
    uint16_t ports; /**< PORT_ON */
    uint32_t ms;    /**< the clock */
} last_on;

/** @brief halt_see(), the rail and the ports 200ms late: a node's frame has
 *         them with its state or after it, the rig's IOmcu at once. */
static void late_see(void)
{
    halt_see();
    if ((v.f.flags & RCNODE_SF_RAIL) != 0u) {
        last_on.ports = v.f.port_on;
        last_on.ms = ble_now();
    } else if (ble_now() - last_on.ms < 200u) {
        v.f.flags |= RCNODE_SF_RAIL;
        v.f.port_on = last_on.ports;
    }
}

/** @brief A LIMIT RUN of S1 up to the question on its lower end. */
static void to_question(void)
{
    up(1u);
    bn.port[1].sv.cfg.stop_lo_us = 1400u;
    bn.port[1].sv.cfg.stop_hi_us = 1800u;
    run.sv = bn.port[1].sv;
    bn_start(PLANE_RUN_LIMIT_RUN, true);
    CHECK(bn_go());
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK(bn_ready());
    bn_hold();
    for (int i = 0; i < 6000 && pb_driven() && !ea_shown(); ++i) {
        bn_ms(60u);
    }
    CHECK(ea_shown());
    run_see = late_see;
    bn_ms(2000u);
    CHECK(ea_shown());
    CHECK(servo_run_node_go(NULL));
    CHECK_STR_EQ(ea_supply_text(), TR(EA_SUP_GO));
    CHECK(np.rail && !outputs_driving(&nio.bank));
}

/** @brief A press on a button of the question.
 *  @param part Which.  @param ms How long. */
static void press(ea_part_t part, uint32_t ms)
{
    const gfx_rect_t r = ea_rect(pb_ask_area(), part, SERVO_LIMRUN_LO);
    CHECK(r.w > 0);
    ev(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN, 1);
    bn_ms(ms);
    ev(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP, 1);
    bn_ms(40u);
}

/** @brief Nobody at the panel while the question stands.
 *  @param from From here, the clock.  @param ms This long at most. */
static void wait_shown(uint32_t from, uint32_t ms)
{
    while (ea_shown() && ble_now() - from < ms) {
        bn_ms(200u);
    }
}

/* The person takes 290s of the 300s: the run's step goes on under the
 * question, and with it the word every 5000ms, so the end is written under
 * the same grant and no card opens. */
TEST_CASE(the_grant_stands_as_long_as_the_question)
{
    to_question();
    wait_shown(ble_now(), 290000u);
    CHECK(ea_shown());
    CHECK(np.rail);
    press(EA_WRITE, 2120u);
    CHECK(!ea_shown());
    CHECK(bn_run_out());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
    CHECK_EQ(core_did()->cards, 0u);
    CHECK_EQ(run.errors, 0u);
    bn_all_off("after the answer");
    down();
}

/* DO NOT WRITE for the last end after 285s, the other one to be written: GO ON
 * has 60s of its own.  Held after 55s, 340s into the question, the run goes on
 * under the same grant; not held, it ends with nothing written. */
TEST_CASE(go_on_has_its_own_time_under_the_grant)
{
    for (int held = 0; held < 2; ++held) {
        to_question();
        /* A failed run before told the sides: LEFT ANGLE limits the low one. */
        servo_limrun_servo_t *sv = &limit_state()->servo;
        sv->base[0] = sv->base[1] = 150u;
        sv->base_side[0] = (int8_t)SERVO_LIMRUN_LO;
        sv->base_side[1] = (int8_t)SERVO_LIMRUN_HI;
        uint8_t was[KST_REG_COUNT];
        memcpy(was, run.kst.reg, sizeof(was));
        const unsigned ons = np.ons;
        wait_shown(ble_now(), 285000u);
        press(EA_LEAVE, 60u);
        const uint32_t t0 = ble_now();
        CHECK(ea_shown() && ea_rect(pb_ask_area(), EA_GO, 0u).w > 0);
        wait_shown(t0, 55000u);
        CHECK(ea_shown());
        CHECK(np.rail && servo_run_node_go(NULL));
        CHECK(memcmp(was, run.kst.reg, sizeof(was)) == 0);
        if (held != 0) {
            press(EA_GO, 2120u);
            CHECK(!ea_shown());
            CHECK(bn_run_out());
            CHECK_EQ(pb.b.ended, PLANE_ENDED_FAIL);     /* the end left */
            CHECK_EQ(pb.res.code, SERVO_RUN_C_END_NEAR);
            CHECK(memcmp(was, run.kst.reg, sizeof(was)) != 0);
        } else {
            wait_shown(t0, 62000u);
            CHECK(!ea_shown());
            CHECK(bn_run_out());
            CHECK_EQ(pb.b.ended, PLANE_ENDED_STOP);
            CHECK_EQ(pb.res.code, SERVO_RUN_C_NO_ANSWER);
            CHECK_STR_EQ(pb.res.why, ui_servo_str(servo_test_abort_str(
                             SERVO_TEST_AB_NO_ANSWER)));
            CHECK(memcmp(was, run.kst.reg, sizeof(was)) == 0);
            CHECK_EQ(np.ons, ons);
        }
        CHECK_EQ(core_did()->cards, 0u);
        CHECK_EQ(run.errors, 0u);
        bn_all_off("after GO ON's time");
        down();
    }
}

/* What ends the grant: APP MODE off on the node, 30000ms without a word, and
 * a STOP there.  The question goes with it. */
TEST_CASE(a_grant_that_ends_under_the_question_writes_nothing)
{
    for (int how = 0; how < 3; ++how) {
        to_question();
        uint8_t was[KST_REG_COUNT];
        memcpy(was, run.kst.reg, sizeof(was));
        const unsigned ons = np.ons;
        if (how == 0) {
            core_app_mode(false);
        } else if (how == 1) {
            core_mute(true);
            wait_shown(ble_now(), 24000u);
            CHECK(ea_shown());
        } else {
            core_stop(0u);
        }
        for (int i = 0; i < 100 && ea_shown(); ++i) {
            bn_ms(100u);
        }
        CHECK(!ea_shown());
        for (int i = 0; i < 50 && pb_driven(); ++i) {
            bn_ms(100u);
        }
        CHECK(!pb_driven());
        CHECK_EQ(np.ons, ons);
        CHECK_EQ(pb.b.ended, PLANE_ENDED_ERROR);
        /* The panel's STOP latches on the node's in the same frame. */
        CHECK_EQ(pb.res.code, how == 2 ? SERVO_RUN_C_BENCH_STOP
                                       : SERVO_RUN_C_SUPPLY_OFF);
        CHECK_STR_EQ(pb.res.why, ui_servo_str(servo_test_abort_str(
                         how == 2 ? SERVO_TEST_AB_STOP
                                  : SERVO_TEST_AB_SUPPLY_OFF)));
        CHECK(memcmp(was, run.kst.reg, sizeof(was)) == 0);
        CHECK(np_off());
        /* APP MODE off: the link is accepted by a hold there, no run is. */
        CHECK_EQ(core_did()->cards, how == 0 ? 1u : 0u);
        CHECK(!servo_run_node_go(NULL));
        down();
    }
}

int main(void)
{
    RUN(the_grant_stands_as_long_as_the_question);
    RUN(go_on_has_its_own_time_under_the_grant);
    RUN(a_grant_that_ends_under_the_question_writes_nothing);
    return test_summary("plane_batch_node_ask");
}
