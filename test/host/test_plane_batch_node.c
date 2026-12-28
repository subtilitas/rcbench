/**
 * @file
 * @brief A whole batch of a plane on a servo node(9x) (plane_batch_node_rig.h): the
 *        node set up and given back by the holds alone.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "supply_screen.h"
#include "plane_batch_node_rig.h"
#include "servo_end_ask.h"
#include "link_pages_control.h"
#include "../../shared/ui/servo_run/servo_end_ask_test.h"
#include "../../shared/ui/supply/supply_screen_test.h"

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

/** @brief What is driven to its end, 20ms by 20ms: from the end of a run until
 *         its port is back the page is never the running one, says that all is
 *         off only where the node is, and has STOP RUN only while another
 *         servo of the row comes by itself.
 *  @param when for the report  @return the looks at a run that was over */
static unsigned ends_named(const char *when)
{
    unsigned over = 0u, off = 0u;
    for (int i = 0; i < 60000 && pb_driven(); ++i) {
        bn_ms(20u);
        if (pb.ask && pb.asked.kind == SERVO_ASK_MOVE) {
            bn_tap(PLANE_C_WAY, (int)PLANE_THROW_UP);
        }
        const bool done = pb_driven()
                          && (pb.chain || pb.st.state == SERVO_RUN_ST_ENDING
                              || pb.st.state == SERVO_RUN_ST_DONE);
        const bool said = pb.fine.power == (uint8_t)SERVO_RUN_PW_OFF;
        if (pb.over != done || (done && said && !np_off())
            || (pb_driven() && bn_shows(PLANE_C_HOLD, 0)
                                   == (done && !pb_row_goes_on()))) {
            T_FAIL("%s: over %d of %d, off %d %d, STOP RUN %d", when, pb.over,
                   done, said, np_off(), bn_shows(PLANE_C_HOLD, 0));
            return 0u;
        }
        over += done ? 1u : 0u;
        off += done && said ? 1u : 0u;
    }
    CHECK(off > 0u);
    return over;
}

/* CENTER of a row of two, RUDDER AUTO and LIMIT RUN on the node's ports. */
TEST_CASE(a_port_on_its_way_back_is_no_run)
{
    for (int kind = 0; kind < 2; ++kind) {
        bn_up(2u, 30u, RCNODE_SSRC_BENCH);
        bn_open();
        bn_start(kind == 0 ? PLANE_RUN_RUDDER_AUTO : PLANE_RUN_LIMIT_RUN,
                 kind == 0);
        CHECK(bn_ready());
        bn_hold();
        CHECK(ends_named("CENTER") > 5u);
        CHECK_EQ(pb.b.step, PLANE_STEP_READY);
        CHECK(bn_ready());
        bn_hold();
        CHECK(ends_named(kind == 0 ? "RUDDER AUTO" : "LIMIT RUN") > 5u);
        CHECK_EQ(pb.b.step, PLANE_STEP_RESULT);
        bn_all_off("after the runs");
        bn_down();
    }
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

/* LIMIT RUN's question on an end near the center, on a servo node port: the
 * port drives nothing while it stands, the rail stays on, for no session of
 * the panel switches it.  2s write the end; left, the run ends with all off. */
TEST_CASE(an_end_near_the_center_is_asked_about_on_a_node)
{
    for (int yes = 0; yes < 2; ++yes) {
        bn_up(1u, 30u, RCNODE_SSRC_BENCH);
        bn.port[1].sv.cfg.stop_lo_us = 1400u;
        run.sv = bn.port[1].sv;
        bn_open();
        bn_start(PLANE_RUN_LIMIT_RUN, true);
        CHECK(bn_go());
        CHECK_EQ(pb.b.step, PLANE_STEP_READY);
        CHECK(bn_ready());
        bn_hold();
        for (int i = 0; i < 6000 && pb_driven() && !ea_shown(); ++i) {
            bn_ms(60u);
        }
        CHECK(ea_shown());
        bn_ms(4000u);
        CHECK(ea_shown());
        CHECK(!servo_run_node_go(NULL));    /* the node's own card */
        CHECK_STR_EQ(ea_supply_text(), TR(EA_SUP_NODE));
        CHECK(np.rail && !outputs_driving(&nio.bank));
        const unsigned ons = np.ons;
        gfx_rect_t r = ea_rect(pb_ask_area(),
                               yes != 0 ? EA_WRITE : EA_LEAVE,
                               SERVO_LIMRUN_LO);
        CHECK(r.w > 0);
        ev(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN, 1);
        bn_ms(yes != 0 ? 2120u : 60u);
        ev(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP, 1);
        bn_ms(40u);
        if (yes == 0) {
            CHECK_EQ(np.ons, ons);
            r = ea_rect(pb_ask_area(), EA_GO, 0u);
            CHECK(r.w == 0 || ea_shown());
            if (r.w > 0) {              /* the other end binds: stopped */
                bn_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN);
                bn_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_UP);
            }
        }
        CHECK(!ea_shown());
        CHECK(bn_run_out());
        CHECK_EQ(pb.b.ended == PLANE_ENDED_PASS, yes != 0);
        bn_all_off("after the question");
        bn_down();
    }
}

/* SEARCH ONLY with a servo behind the node's port that no programmer reads:
 * the session through the tunnel ends without an answer, the port goes back
 * to its pulse, and the search has both ends.  SEARCH+PROG ends there. */
TEST_CASE(a_search_on_a_node_needs_no_answer)
{
    for (int writes = 0; writes < 2; ++writes) {
        bn_up(1u, 30u, RCNODE_SSRC_BENCH);
        run.plain = true;
        bn_open();
        CHECK_EQ(plane_set_servo(plane_ctl_edit(), PLANE_K_AILERON_L1,
                                 "ACME-00001", NULL), PLANE_OK);
        bn_start(PLANE_RUN_LIMIT_RUN, writes != 0);
        CHECK(bn_go());
        CHECK_EQ(pb.b.step, PLANE_STEP_READY);
        if (writes != 0) {
            bn_tap(PLANE_C_MAKER, PLANE_MAKER_KST); /* no other one asked */
        }
        CHECK(bn_go());
        const plane_row_t *r = pb_row_now();
        CHECK_EQ(pb.b.ended == PLANE_ENDED_FREE
                     || pb.b.ended == PLANE_ENDED_BINDS, writes == 0);
        CHECK_EQ(r->code, writes != 0 ? SERVO_RUN_C_NO_SERVO : 0u);
        CHECK_EQ(r->ends, writes == 0);
        CHECK(!r->ident.known);
        CHECK_EQ(pb_unread(r, pb.run), writes == 0);
        CHECK_EQ(run.stopped, writes != 0);     /* that one is an error */
        CHECK(np_off());
        if (run.stopped) {
            run_stop(false);
            np.accepted = true;     /* held on the node again */
        }
        bn_all_off("without an answer");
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

/** @brief The set points a grant has to name for @p kind. */
static bool names(const rcnode_ctl_t *g, uint16_t mv)
{
    bool named = false;
    for (unsigned i = 0u; i < RCNODE_GRANT_MVS; ++i) {
        named = named || g->run_mv[i] == mv;
    }
    return named;
}

/* A node that takes the panel's hold: every kind of a batch, CENTER's row
 * too, runs with the holds here alone.  Each port has its own grant, for its
 * port and its voltages, and nothing goes past it; none stands between two
 * runs or after them. */
TEST_CASE(the_hold_here_alone_runs_every_kind)
{
    static const plane_run_t k_kind[] = { PLANE_RUN_LIMIT_RUN,
                                          PLANE_RUN_RUDDER_AUTO,
                                          PLANE_RUN_TEST };
    for (unsigned i = 0u; i < 3u; ++i) {
        bn_up(3u, 30u, RCNODE_SSRC_BENCH);
        for (unsigned k = 0u; k < 10u && k_kind[i] == PLANE_RUN_TEST; ++k) {
            bn.port[k].sv.cfg.limit_lo_us = 1150u;
            bn.port[k].sv.cfg.limit_hi_us = 1850u;
        }
        run.sv = bn.port[1].sv;
        v.f.flags |= RCNODE_SF_RUN_FREE;
        push();
        bn_open();
        bn_start(k_kind[i], false);
        if (i == 1u) {
            servo_run_node_go_seed(UINT16_MAX);     /* the number wraps past 0 */
        }
        CHECK(!servo_run_node_card());
        CHECK(!servo_run_node_go(NULL));
        CHECK(bn_go());                         /* CENTER, S1 to S3 */
        CHECK_EQ(ble_goes(), 3u);
        CHECK_EQ(ble_go()->op, 0u);
        for (unsigned n = 0u; n < 3u; ++n) {
            CHECK_EQ(pb.b.step, PLANE_STEP_READY);
            const unsigned k = plane_batch_port(&pb.b);
            CHECK(bn_ready());
            bn_hold();
            for (int ms = 0; ms < 60000 && ble_go()->op == 0u; ms += 50) {
                bn_ms(50u);
            }
            CHECK_EQ(ble_go()->run_port, k);
            CHECK(i != 1u || ble_go()->run == 4u + n);
            CHECK_EQ(ble_go()->arm, LINK_ARM_SURFACE);
            CHECK(names(ble_go(), 5000u));
            CHECK_EQ(names(ble_go(), 6000u),
                     k_kind[i] == PLANE_RUN_TEST
                         && settings_get_bool(SET_SERVO_STEP_60));
            CHECK(bn_run_out());
            bn_ms(100u);
            CHECK(pb.b.ended == PLANE_ENDED_PASS || pb.b.ended == PLANE_ENDED_FREE
                  || pb.b.ended == PLANE_ENDED_BINDS);
            CHECK_EQ(ble_goes(), 4u + n);
            CHECK_EQ(ble_go()->op, 0u);         /* over with the run */
            CHECK(!servo_run_node_go(NULL));
            bn_all_off("after a run");
            bn_on();
        }
        CHECK_EQ(ble_cards(), 0u);
        CHECK_EQ(ble_past(), 0u);
        /* The word goes on from every step of a run: the node ends a grant
         * after 30000ms without one. */
        CHECK(ble_words() > 0u);
        CHECK(ble_quiet_ms() < 7000u);
        CHECK_EQ(run.errors, 0u);
        v.f.flags &= (uint16_t)~RCNODE_SF_RUN_FREE;
        push();
        CHECK(servo_run_node_card());               /* an older node */
        bn_down();
    }
}

int main(void)
{
    RUN(an_output_of_nobodys_stays_while_a_batch_is_driven);
    RUN(the_hold_here_alone_runs_every_kind);
    RUN(the_axis_is_found_on_a_node_port);
    RUN(a_port_on_its_way_back_is_no_run);
    RUN(a_test_makes_its_slot_and_takes_it_back);
    RUN(an_end_near_the_center_is_asked_about_on_a_node);
    RUN(a_search_on_a_node_needs_no_answer);
    RUN(nine_servos_with_one_hold_each);
    return test_summary("plane_batch_node");
}
