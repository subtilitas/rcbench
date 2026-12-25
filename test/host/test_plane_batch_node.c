/**
 * @file test_plane_batch_node.c
 * @brief A whole batch of a plane on an RSN9 (plane_batch_node_rig.h): the
 *        node set up and given back by the holds alone.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "supply_screen.h"
#include "plane_batch_node_rig.h"

/* CENTER ALL over S1 to S9 with one hold and one card, then each servo's own
 * GO, at 30 and at 140ms a way. */
TEST_CASE(nine_servos_with_one_hold_each)
{
    static const uint32_t k_lat[] = { 30u, 140u };
    for (int i = 0; i < 2; ++i) {
        const uint8_t src = i == 0 ? RCNODE_SSRC_PASS : RCNODE_SSRC_BENCH;
        bn_up(9u, k_lat[i], src);
        bn_open();
        bn_start(i == 0 ? PLANE_RUN_LIMIT_RUN : PLANE_RUN_RUDDER_AUTO, false);
        CHECK(bn_ready());
        CHECK_EQ(np.jobs + np.ons, 0u);     /* nothing before the hold */
        /* RUDDER AUTO: the surfaces alone, no other servo. */
        if (strcmp(pb.row[0].value, i == 0 ? "S1-S9" : "S1-S8") != 0) {
            T_FAIL("ports %s", pb.row[0].value);
        }
        CHECK(bn_go());
        CHECK_EQ(ble_cards(), 1u);
        if (pb.b.step != PLANE_STEP_READY) {
            T_FAIL("CENTER ALL: step %u, code %d", pb.b.step,
                   (int)pb.res.code);
            continue;
        }
        bn_all_off("after CENTER ALL");
        const unsigned all = i == 0 ? 9u : 8u;
        for (unsigned n = 0u; n < all; ++n) {
            CHECK_EQ(pb.b.step, PLANE_STEP_READY);
            CHECK(bn_go());
            if (pb.b.ended != PLANE_ENDED_PASS
                && pb.b.ended != PLANE_ENDED_FREE
                && pb.b.ended != PLANE_ENDED_BINDS) {
                T_FAIL("servo %u: ended %u, code %d", n + 1u, pb.b.ended,
                       (int)pb.res.code);
                break;
            }
            CHECK_EQ(pb.res.off, SERVO_RUN_OFF_READ);
            CHECK(!bn_shows(PLANE_C_ACCEPT, 0));
            bn_all_off("after a run");
            bn_on();
        }
        CHECK_EQ(pb.b.step, PLANE_STEP_END);
        CHECK_EQ(ble_cards(), all + 1u);         /* one a hold */
        bn_down();
    }
}

/* The angle node on its Y axis, NODE AXIS on X: found by the first move over
 * the node's link too, one question and no second hold; SETUP keeps X. */
TEST_CASE(the_axis_is_found_on_a_node_port)
{
    bn_up(2u, 30u, RCNODE_SSRC_BENCH);
    run.turned = true;
    settings_set(SET_NOD_AXIS, 0.0f);
    servo_screen_set_node_axis(0u, false);
    bn_open();
    bn_start(PLANE_RUN_RUDDER_AUTO, true);
    CHECK(bn_go());
    for (unsigned n = 0u; n < 2u; ++n) {
        CHECK_EQ(pb.b.step, PLANE_STEP_READY);
        const plane_key_t at = pb.b.key;
        CHECK(bn_ready());
        CHECK_EQ(pb.set_axis, n);       /* the second starts on it */
        CHECK(bn_go());
        if (pb.b.ended != (uint8_t)PLANE_ENDED_PASS) {
            T_FAIL("servo %u: ended %u, code %d", n + 1u, pb.b.ended,
                   (int)pb_row_now()->code);
        }
        CHECK_EQ(plane_ctl_plane()->pos[at].learned.axis, 1u);
        bn_all_off("after a run");
        bn_on();
    }
    CHECK_EQ(settings_get_int(SET_NOD_AXIS), 0);
    run.turned = false;
    bn_down();
}

/* AUTOMATIC TEST needs no programming port but a PWM slot on the pin: it is
 * made for the run and gone after it, at the position's own voltage. */
TEST_CASE(a_test_makes_its_slot_and_takes_it_back)
{
    static const uint32_t k_lat[] = { 30u, 140u };
    for (int i = 0; i < 2; ++i) {
        bn_up(3u, k_lat[i], RCNODE_SSRC_BENCH);
        for (unsigned k = 0u; k < 10u; ++k) {   /* free over its range */
            bn.port[k].sv.cfg.limit_lo_us = 1150u;
            bn.port[k].sv.cfg.limit_hi_us = 1850u;
        }
        run.sv = bn.port[1].sv;
        bn_open();
        bn_start(PLANE_RUN_TEST, false);
        CHECK(bn_go());
        for (unsigned n = 0u; n < 3u; ++n) {
            CHECK_EQ(pb.b.step, PLANE_STEP_READY);
            if (!bn_go()) {
                T_FAIL("servo %u: %s, state %d", n + 1u, pb.st.phase,
                       (int)pb.st.state);
                break;
            }
            if (pb.b.ended != PLANE_ENDED_PASS) {
                T_FAIL("%ums, servo %u: ended %u, code %d %s",
                       (unsigned)k_lat[i], n + 1u, pb.b.ended,
                       (int)pb.res.code, pb.res.why);
            }
            CHECK_EQ(pb.res.off, SERVO_RUN_OFF_READ);
            /* The port's own current: no rest of the bench beside it. */
            CHECK(pb_row_now()->own && !pb_row_now()->idle);
            CHECK(pb_row_now()->peak_ma > 0u);
            bn_all_off("after a test");
            bn_on();
        }
        bn_down();
    }
}

/* An output of the PD mini that no screen owns stays while a batch is driven,
 * between its ports too, and goes off with the next leave after it. */
TEST_CASE(an_output_of_nobodys_stays_while_a_batch_is_driven)
{
    supply_cmd_t c;
    bn_up(3u, 30u, RCNODE_SSRC_BENCH);
    bn_open();
    bn_start(PLANE_RUN_LIMIT_RUN, false);
    CHECK(bn_ready());
    while (supply_screen_poll_cmd(&c)) { }
    bn_hold();
    supply_screen_set_output(true);
    CHECK_EQ(supply_screen_owner(), SUPPLY_BY_NONE);
    unsigned n = 0u;
    for (; n < 5000u && pb_driven(); ++n) {
        supply_screen_left(SUPPLY_BY_SUPPLY);
        CHECK(!supply_screen_off_pending());
        bn_ms(20u);
    }
    CHECK(n > 100u);
    supply_screen_left(SUPPLY_BY_SUPPLY);
    CHECK(supply_screen_off_pending());
    supply_screen_set_output(false);
    bn_down();
}

int main(void)
{
    RUN(an_output_of_nobodys_stays_while_a_batch_is_driven);
    RUN(the_axis_is_found_on_a_node_port);
    RUN(a_test_makes_its_slot_and_takes_it_back);
    RUN(nine_servos_with_one_hold_each);
    return test_summary("plane_batch_node");
}
