/**
 * @file
 * @brief LIMIT RUN and RUDDER AUTO started on the SERVO screen on a port of a
 *        paired servo node in APP MODE: the 2s hold on the panel is the only
 *        one, by the node's own policy and grant (node_core_far.h).
 *
 * The rules: the grant of such a run ends with it, however it ends, and no
 * output is on after; where the node would refuse the grant its RUN card asks
 * as before and the READY card says so before the hold; SERVO and PLANE take
 * nothing over that the other left at the node.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_batch_core_rig.h"

#include "../../shared/ui/servo_run/servo_run_int.h"

static const servo_fn_t k_fn[2] = { SERVO_FN_LIMRUN, SERVO_FN_RAUTO };

static bool runs(void)
{
    return servo_screen_limit_running() || servo_screen_rauto_running();
}

/** @brief The rail and S@p k on, as SERVO NODE > POWER asks both. */
static void power_on(unsigned k)
{
    srvn_screen_ask(SRVN_REQ_RAIL, 1u, 0u, 0u);
    run_for(1000u);
    srvn_screen_ask(SRVN_REQ_PORT, 1u, (uint16_t)(1u << (k - 1u)), 0u);
    run_for(1000u);
}

/** @brief S@p k set up for a run by a person, @p fn on the screen, the node
 *         accepted, SAFE at @p mv, everything off. */
static void node_up(servo_fn_t fn, unsigned k, uint16_t mv)
{
    run_see = NULL;
    run_req = NULL;
    run_job = NULL;
    run_fresh(k);
    CHECK_EQ(run_bind_port(k), OUTPUTS_OK);
    run_up(fn);
    memset(&np, 0, sizeof(np));
    memset(&bn, 0, sizeof(bn));
    memset(np.src, RCNODE_SSRC_BENCH, sizeof(np.src));
    np.mv = mv;
    settings_set_text(SET_TEXT_SNODE_ADDR, BN_ADDR);
    servo_run_node_store(np_keep, NULL, NULL, 0u);
    run_req = ble_req;
    run_job = np_rio;
    ble_on_write(np_wrote);
    core_up(mv);
    run_see = halt_see;
    run_for(1000u);
    CHECK(np.accepted);
}

/** @brief node_up() with the rail and the port on. */
static void ready(servo_fn_t fn, unsigned k)
{
    node_up(fn, k, 5000u);
    power_on(k);
    CHECK(np.rail && np.ports == K_BIT);
}

/** @brief SERVO > LIMIT RUN shown. */
static void servo_shown(void)
{
    ui_router_goto(SCREEN_SERVO);
    scr = servo_screen();
    scr->enter();
    go(SERVO_FN_LIMRUN);
    run_for(500u);
}

/** @brief ARM on @p fn's READY card. */
static const char *arm_row(servo_fn_t fn)
{
    static rdy_row_t r;
    CHECK(fn == SERVO_FN_RAUTO ? rauto_ready_row((int)RAR_ARM, &r)
                               : lim_ready_row((int)LRR_ARM, &r));
    return r.value;
}

/** @brief The 2s hold on START.  @return servo_run_start()'s answer. */
static int held(void)
{
    hl_fresh();
    hl_press(false);
    for (int i = 0; i < 60 && hl_got < 0; ++i) {
        run_for(50u);
        if (ui_hold_tick(&hl_hold, 0.05f)) {
            hl_got = (int)servo_run_start(&hl_hold);
        }
    }
    hl_lift();
    return hl_got;
}

/** @brief The hold, and the run it starts.  @return whether it goes. */
static bool begun(void)
{
    CHECK_EQ(held(), SERVO_RUN_GO);
    for (int i = 0; i < 150 && !runs() && svs_seq_busy(); ++i) {
        run_for(100u);
    }
    return runs();
}

/** @brief The run past its first session, driving, the grant standing. */
static void driving(servo_fn_t fn, unsigned k)
{
    ready(fn, k);
    CHECK(begun());
    for (int i = 0; i < 600 && runs() && core_did()->arms < 2u; ++i) {
        run_for(100u);
    }
    CHECK(runs());
    CHECK(core_granted());
    CHECK(servo_run_node_go(NULL));
}

/** @brief No grant on either side, no output on, and none comes on. */
static void over(const char *when)
{
    run_for(1500u);
    const unsigned ons = np.ons, arms = core_did()->arms;
    const bool off = np_off() && !core_granted() && !servo_run_node_go(NULL);
    run_for(6000u);
    if (!off || !np_off() || core_granted() || runs() || np.ons != ons
        || core_did()->arms != arms) {
        T_FAIL("%s: off %d then %d, grant %d, run %d, %u ONs and %u ARMs after",
               when, off, np_off(), core_granted(), runs(), np.ons - ons,
               core_did()->arms - arms);
    }
}

/* Both runs to their end: the servo's sessions between, no card, and nothing
 * left at the node. */
TEST_CASE(one_hold_on_servo_and_no_card)
{
    for (int f = 0; f < 2; ++f) {
        ready(k_fn[f], 3u);
        CHECK_STR_EQ(arm_row(k_fn[f]), TR(RDY_SEQ_ARM));
        CHECK(!servo_run_node_go(NULL));
        CHECK(begun());
        srv_go_t give;
        CHECK(servo_run_node_go(&give));
        CHECK_EQ(give.port, 3u);
        CHECK_EQ(give.mv[0], 5000u);
        CHECK_EQ(give.mv[1], 0u);
        for (int i = 0; i < 6000 && runs(); ++i) {
            CHECK(core_granted());
            run_for(100u);
        }
        CHECK(!runs());
        CHECK(has(report, f == 0 ? "Result:         FOUND"
                                 : "Result:         PASS"));
        CHECK(core_did()->arms >= 2u);
        CHECK_EQ(core_did()->cards, 0u);
        CHECK_EQ(run.offs, 0u);
        CHECK_EQ(run.clash, 0u);
        CHECK(!core_latched());
        over("its end");
        /* The end was the run's own: the next one needs the rail, then one
         * hold again. */
        power_on(3u);
        CHECK(np.rail);
        CHECK(begun());
        CHECK_EQ(core_did()->cards, 0u);
        CHECK(core_granted());
        run_stop(true);
        over("STOP");
        run_stop(false);
        down();
    }
}

/* A set point of 5.05V, which the RAIL row takes, is the run's too. */
TEST_CASE(the_grant_names_the_set_point_the_person_left)
{
    node_up(SERVO_FN_LIMRUN, 5u, 5050u);
    power_on(5u);
    CHECK(begun());
    srv_go_t give;
    CHECK(servo_run_node_go(&give));
    CHECK_EQ(give.mv[0], 5000u);
    CHECK_EQ(give.mv[1], 5050u);
    CHECK(core_granted());
    CHECK_EQ(core_did()->cards, 0u);
    down();
}

enum { E_BUTTON, E_STOP, E_NODE_STOP, E_NODE_OFF, E_CUT, E_APP, E_BOND,
       E_IOMCU, E_LEFT, E_ENDS };
static const char *const k_end[E_ENDS] = {
    "STOP RUN", "the panel's STOP", "STOP on the node", "RAIL OFF on the node",
    "the link", "APP MODE off", "the bond gone", "the node's IOmcu",
    "the screen left",
};

TEST_CASE(every_end_of_the_run_ends_its_grant)
{
    for (int f = 0; f < 2; ++f) {
        for (int e = 0; e < (int)E_ENDS; ++e) {
            driving(k_fn[f], 2u);
            switch (e) {
            case E_BUTTON:    CHECK(servo_run_stop()); break;
            case E_STOP:      run_stop(true); break;
            case E_NODE_STOP: core_stop(0u); break;
            case E_NODE_OFF:  core_off(RCNODE_SPT_RAIL); break;
            case E_CUT:       run_link(false); break;
            case E_APP:       core_app_mode(false); break;
            case E_BOND:      core_unbond(); run_bond_lost(); break;
            case E_IOMCU:     core_iomcu_mum(); break;
            default:          scr->leave(); break;
            }
            run_for(1000u);
            CHECK(np_off());        /* the node, whatever the panel knows */
            CHECK(!core_granted());
            for (int i = 0; i < 120 && runs(); ++i) {
                run_for(100u);      /* a session's own time at most */
            }
            CHECK(!runs());
            over(k_end[e]);
            CHECK_EQ(core_did()->cards, 0u);
            down();
        }
    }
}

/* The target moved to another port under the run: its grant is not for that
 * port, and ends. */
TEST_CASE(another_target_ends_the_grant)
{
    driving(SERVO_FN_LIMRUN, 2u);
    settings_set(SET_SERVO_TARGET, 7.0f);
    run_for(1000u);
    CHECK(!core_granted());
    CHECK(!servo_run_node_go(NULL));
    CHECK(np_off());
    down();
}

/* A run whose step hangs gives no word: the node ends it after 30s with every
 * output off. */
TEST_CASE(a_run_without_its_word_ends_at_the_node)
{
    driving(SERVO_FN_LIMRUN, 2u);
    core_mute(true);
    for (int i = 0; i < 400 && core_granted(); ++i) {
        run_for(100u);
    }
    CHECK(!core_granted());
    over("no word");
    down();
}

/* What the node would refuse the grant for goes by its RUN card, and the
 * READY card says so before the hold. */
TEST_CASE(where_no_grant_goes_the_card_asks_and_ready_says_so)
{
    for (int f = 0; f < 2; ++f) {
        for (int why = 0; why < 3; ++why) {
            ready(k_fn[f], 3u);
            if (why == 0) {
                core_app_mode(false);
                run_for(300u);
                srvn_screen_ask(SRVN_REQ_RAIL, 0u, 0u, 0u);
                run_for(300u);
                np.rail = true;         /* held on the node's own screen */
                np.ports = K_BIT;
                np.accepted = true;
            } else if (why == 1) {
                srvn_screen_ask(SRVN_REQ_PORT, 1u, 0x0010u, 0u);
            } else {
                np.mv = 5150u;          /* set there; the rail reads 5.0V */
            }
            run_for(500u);
            CHECK(srn_card_here());
            /* The set point refuses the hold by a row of its own: ARM waits
             * on it behind a dash. */
            CHECK_STR_EQ(arm_row(k_fn[f]),
                         why == 2 ? "--" : "2s HERE, 2s ON NODE");
            srn_go_begin();
            CHECK(!servo_run_node_go(NULL));
            if (why == 1) {
                CHECK_EQ(held(), SERVO_RUN_GO);
                CHECK(!servo_run_node_go(NULL));
                run_for(6000u);
                CHECK_EQ(core_did()->cards, 1u);
                CHECK_EQ(core_did()->arms, 0u);
                CHECK(!core_granted());
                run_stop(true);
                over("the card not held");
                run_stop(false);
            }
            down();
        }
    }
}

/* ARM NODE held before: START is refused, with no grant and no card, and the
 * ARM row announces none. */
TEST_CASE(an_armed_node_refuses_the_start)
{
    ready(SERVO_FN_LIMRUN, 3u);
    srvn_screen_ask(SRVN_REQ_ARM, 0u, 0u, 0u);
    run_for(1500u);
    CHECK_EQ(v.f.arm, RCNODE_SRV_ARMED);
    CHECK(!srn_card_here());
    CHECK_EQ(held(), SERVO_RUN_REFUSED);
    run_for(500u);
    CHECK(!servo_run_node_go(NULL));
    CHECK(!core_granted());
    CHECK_EQ(core_did()->cards, 0u);
    down();
}

/* The port freed on OUTPUTS under the finger: the start is refused, and its
 * number goes to no node. */
TEST_CASE(a_start_that_is_refused_gives_no_grant)
{
    ready(SERVO_FN_LIMRUN, 3u);
    CHECK_EQ(run_free_port(3u), OUTPUTS_OK);
    run_for(500u);
    CHECK_EQ(held(), SERVO_RUN_REFUSED);
    CHECK(!servo_run_node_go(NULL));
    run_for(500u);
    CHECK(!core_granted());
    CHECK_EQ(core_did()->arms, 0u);
    down();
}

/* Between SERVO and PLANE a run's end is lost on the way: the grant stands at
 * the node until the next hold's, which is the next run's alone. */
TEST_CASE(servo_and_plane_take_over_no_grant)
{
    for (int first = 0; first < 2; ++first) {
        up(1u);
        srv_go_t a, b;
        for (int turn = 0; turn < 2; ++turn) {
            srv_go_t *give = turn == 0 ? &a : &b;
            const bool plane = (first == 0) == (turn == 0);
            const unsigned arms = core_did()->arms;
            if (plane) {
                if (turn != 0) {
                    scr->leave();
                    run_for(500u);
                    CHECK_EQ(run_free_port(1u), OUTPUTS_OK);
                    bn_open();
                }
                bn_start(PLANE_RUN_LIMIT_RUN, false);
                CHECK(bn_ready());
                CHECK_EQ(core_did()->arms, arms);   /* none by what is left */
                bn_hold();
                bn_ms(1500u);
                CHECK(servo_run_node_go(give));
                core_lose_end(turn == 0);
                CHECK(servo_run_stop());
            } else {
                scr->leave();
                for (int i = 0; i < 200 && (servo_run_node_owed() != NULL
                                            || servo_run_node_returns()
                                                   != NULL); ++i) {
                    bn_ms(100u);
                }
                CHECK_EQ(run_bind_port(1u), OUTPUTS_OK);
                settings_set(SET_SERVO_TARGET, 5.0f);
                servo_shown();
                srvn_screen_ask(SRVN_REQ_SETMV, 0u, 5000u, 0u);
                run_for(500u);
                power_on(1u);
                CHECK_EQ(core_did()->arms, arms);
                CHECK(begun());
                CHECK(servo_run_node_go(give));
                core_lose_end(turn == 0);
                CHECK(servo_run_stop());
            }
            run_for(2000u);
            CHECK(np_off());
            CHECK_EQ(core_granted(), turn == 0);    /* its END is lost */
        }
        CHECK(b.run != a.run);
        CHECK(!core_granted());
        CHECK_EQ(core_did()->cards, 0u);
        down();
    }
}

/** @brief The rail asked on by a completed hold, as SERVO NODE > POWER does. */
static void rail_held(void)
{
    srvn_screen_ask(SRVN_REQ_RAIL, 1u, 0u, servo_run_node_number());
}

/* After an error or a STOP the way back is the one before there were grants:
 * RAIL ON and the port by their holds, then START's.  Nothing comes on by
 * itself, and an ON that no hold vouches for is refused as before. */
TEST_CASE(after_a_stop_the_rails_own_hold_is_enough)
{
    for (int f = 0; f < 2; ++f) {
        for (int e = 0; e < 2; ++e) {
            driving(k_fn[f], 2u);
            if (e == 0) {
                run_stop(true);
            } else {
                run.blind = f != 0;             /* the angle source */
                run.sv.position_us = f != 0 ? run.sv.position_us : 1500.0f;
                core_stop(0u);
            }
            run_for(3000u);
            CHECK(!runs() && np_off());
            const unsigned ons = np.ons, arms = core_did()->arms;
            rail_held();                        /* under the panel's STOP */
            run_for(1000u);
            CHECK(np_off());
            reset();
            run.blind = false;
            run_for(3000u);
            CHECK(np_off());                    /* nor by the reset */
            CHECK_EQ(np.ons, ons);
            CHECK(np.accepted);
            srvn_screen_ask(SRVN_REQ_RAIL, 1u, 0u, 0u);
            run_for(1000u);
            CHECK(np_off());                    /* no hold's */
            rail_held();
            run_for(1000u);
            CHECK(np.rail);
            CHECK(!core_granted());
            srvn_screen_ask(SRVN_REQ_PORT, 1u, K_BIT, servo_run_node_number());
            run_for(1000u);
            CHECK_EQ(np.ports, K_BIT);
            CHECK_EQ(core_did()->arms, arms);
            CHECK_EQ(v.f.arm, RCNODE_SRV_SAFE);
            CHECK(begun());
            CHECK(core_granted());
            CHECK_EQ(core_did()->cards, 0u);
            CHECK_EQ(run.offs, 0u);
            down();
        }
    }
}

/* A hold for an ON gives nothing with APP MODE off or without the bond, and
 * its ON is none after a STOP that came while it waited to go. */
TEST_CASE(the_rails_hold_gives_no_other_central_anything)
{
    for (int why = 0; why < 4; ++why) {
        driving(SERVO_FN_LIMRUN, 2u);
        run_stop(true);
        run_for(2000u);
        reset();
        run_for(3000u);
        CHECK(np_off() && np.accepted);
        if (why == 0) {
            core_app_mode(false);
        } else if (why == 1) {
            core_unbond();
        } else if (why == 2) {
            core_mute(true);            /* its GRANT is lost, not its ON */
        }
        if (why == 3) {
            rail_held();
            run_stop(true);             /* before the controller's next turn */
            run_for(500u);
            reset();
        } else {
            rail_held();
        }
        run_for(5000u);
        CHECK(np_off());
        CHECK(!core_granted());
        down();
    }
}

/** @brief A run ended by the panel's STOP, the STOP reset. */
static void after_a_stop(void)
{
    driving(SERVO_FN_LIMRUN, 2u);
    run_stop(true);
    run_for(2000u);
    reset();
    run_for(3000u);
    CHECK(np_off() && np.accepted);
}

/* After a STOP a higher set point needs its hold's number as an ON does: the
 * rail then comes on at the new voltage, not at the old one first. */
TEST_CASE(after_a_stop_a_held_set_point_is_taken)
{
    after_a_stop();
    srvn_screen_ask(SRVN_REQ_SETMV, 0u, 6000u, 0u);
    run_for(1000u);
    CHECK_EQ(np.mv, 5000u);                     /* no hold's */
    srvn_screen_ask(SRVN_REQ_SETMV, 1u, 6000u, servo_run_node_number());
    run_for(1000u);
    CHECK_EQ(np.mv, 6000u);
    CHECK(np_off() && !core_granted());
    rail_held();
    run_for(1000u);
    CHECK(np.rail);
    CHECK_EQ(np.mv, 6000u);
    down();
}

/* The grant of a hold for an ON lasts a few writes.  The node's RUN page does
 * not come for it, so an OFF pressed on the node at any ms of it acts. */
TEST_CASE(an_off_pressed_during_a_holds_grant_acts)
{
    after_a_stop();
    core_link(60u);
    ble_write_ms(30u);
    run_for(500u);
    unsigned stood = 0u;
    for (uint32_t at = 0u; at < 400u; ++at) {
        rail_held();
        run_for(700u);
        CHECK(np.rail);
        srvn_screen_ask(SRVN_REQ_PORT, 1u, K_BIT, servo_run_node_number());
        bool next = false;
        for (uint32_t ms = 0u; ms < at; ++ms) {
            run_for(1u);
            stood += core_granted() ? 1u : 0u;
            if (core_page(&next) != 0u) {
                T_FAIL("the page at %ums", (unsigned)ms);
                down();
                return;
            }
        }
        const bool rail = at % 2u != 0u;
        core_off(rail ? RCNODE_SPT_RAIL : K_BIT);
        for (unsigned ms = 0u; ms < 3000u; ms += 20u) {
            run_for(20u);
            if (rail ? np.rail : np.ports != 0u) {
                T_FAIL("%s OFF at %ums: on %ums later", rail ? "RAIL" : "PORT",
                       (unsigned)at, ms);
                break;
            }
        }
        core_off(K_BIT);
        run_for(20u);
        core_off(RCNODE_SPT_RAIL);
        run_for(3000u);
    }
    CHECK(stood > 0u);
    down();
}

int main(void)
{
    RUN(one_hold_on_servo_and_no_card);
    RUN(the_grant_names_the_set_point_the_person_left);
    RUN(every_end_of_the_run_ends_its_grant);
    RUN(another_target_ends_the_grant);
    RUN(a_run_without_its_word_ends_at_the_node);
    RUN(where_no_grant_goes_the_card_asks_and_ready_says_so);
    RUN(an_armed_node_refuses_the_start);
    RUN(a_start_that_is_refused_gives_no_grant);
    RUN(servo_and_plane_take_over_no_grant);
    RUN(after_a_stop_the_rails_own_hold_is_enough);
    RUN(the_rails_hold_gives_no_other_central_anything);
    RUN(after_a_stop_a_held_set_point_is_taken);
    RUN(an_off_pressed_during_a_holds_grant_acts);
    return test_summary("servo_node_free");
}
