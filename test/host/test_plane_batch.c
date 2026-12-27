/**
 * @file
 * @brief A plane's batch, step by step (plane_batch.h): the order, every step's
 *         ways on, and random walks against what a person must never see: a
 *         servo driven without its step, a run that starts by itself, a GO on a
 *         servo that was not centered since its last STOP, FAIL or error.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_rig.h"

#include "plane_batch.h"

static plane_t g_p;
static plane_batch_t g_b;

static void fit(plane_key_t key, unsigned n, unsigned port)
{
    CHECK_EQ(plane_set_servo(&g_p, key, id_of(n), NULL), PLANE_OK);
    CHECK_EQ(plane_set_port(&g_p, key, port, NULL), PLANE_OK);
}

/* A motor plane: 2 ailerons and the rudder with a port, the elevator
 * without, a tow hook without a hinge. */
static void motor(void)
{
    g_p = fresh(PLANE_MOTOR);
    CHECK_EQ(plane_set_count(&g_p, PLANE_ASK_FLAPS, 0u), PLANE_OK);
    CHECK_EQ(plane_set_count(&g_p, PLANE_ASK_OTHERS, 1u), PLANE_OK);
    fit(PLANE_K_AILERON_L1, 1u, 1u);
    fit(PLANE_K_AILERON_R1, 2u, 2u);
    fit(PLANE_K_ELEVATOR_1, 3u, 0u);
    fit(PLANE_K_RUDDER_1, 4u, 3u);
    fit(PLANE_K_OTHER_1, 5u, 4u);
}

static void start(plane_run_t run)
{
    motor();
    CHECK_EQ(plane_batch_start(&g_b, &g_p, run, 7u, 4u), PLANE_OK);
}

/* CENTER's row to its end, every servo at rest. */
static void center_all(void)
{
    CHECK(plane_batch_center(&g_b));
    while (plane_batch_centered(&g_b, PLANE_ENDED_PASS)) {
        CHECK_EQ(g_b.step, PLANE_STEP_CENTERING);
    }
}

static void passes(const char *run)
{
    CHECK(plane_batch_go(&g_b));
    CHECK(plane_batch_done(&g_b, PLANE_ENDED_PASS, run));
    CHECK_EQ(g_b.step, PLANE_STEP_RESULT);
}

TEST_CASE(the_order_is_ports_first_and_fins_last)
{
    motor();
    plane_key_t k[PLANE_SHOWN_MAX];
    CHECK_EQ(plane_batch_order(&g_p, PLANE_RUN_RUDDER_AUTO, 4u, k), 5u);
    CHECK_EQ(k[0], PLANE_K_AILERON_L1);
    CHECK_EQ(k[1], PLANE_K_AILERON_R1);
    CHECK_EQ(k[2], PLANE_K_OTHER_1);
    CHECK_EQ(k[3], PLANE_K_ELEVATOR_1);
    CHECK_EQ(k[4], PLANE_K_RUDDER_1);
    /* No angle, no side: the rudder with its port comes before the
     * elevator without one. */
    CHECK_EQ(plane_batch_order(&g_p, PLANE_RUN_LIMIT_RUN, 4u, k), 5u);
    CHECK_EQ(k[3], PLANE_K_RUDDER_1);
    CHECK_EQ(k[4], PLANE_K_ELEVATOR_1);
    /* A bench with 2 ports: the others are to be plugged in. */
    CHECK_EQ(plane_batch_order(&g_p, PLANE_RUN_LIMIT_RUN, 2u, NULL), 5u);
}

TEST_CASE(a_batch_goes_from_the_center_to_the_end)
{
    start(PLANE_RUN_RUDDER_AUTO);
    CHECK_EQ(plane_pos(&g_p, PLANE_K_OTHER_1)->state, PLANE_SKIPPED);
    CHECK_EQ(g_b.step, PLANE_STEP_CENTER);
    CHECK(g_b.all);
    CHECK_EQ(plane_batch_waiting(&g_b), 3u);    /* those with a port */
    unsigned at = 0u, left = 0u;
    CHECK_EQ(plane_batch_count(&g_b, &at, &left), 4u);
    CHECK_EQ(left, 4u);
    CHECK(!plane_batch_go(&g_b));
    CHECK(!plane_batch_next(&g_b));
    CHECK(!plane_batch_to(&g_b, PLANE_K_AILERON_R1));
    center_all();
    CHECK_EQ(g_b.step, PLANE_STEP_READY);
    CHECK_EQ(g_b.key, PLANE_K_AILERON_L1);
    CHECK_EQ(plane_batch_port(&g_b), 1u);
    passes("rudder auto_001.csv");
    CHECK(!g_b.node_off);
    CHECK(plane_batch_next(&g_b));
    CHECK_EQ(g_b.key, PLANE_K_AILERON_R1);
    CHECK_EQ(g_b.step, PLANE_STEP_READY);
    passes("rudder auto_001.csv");
    /* The elevator has no port: plugged in at the first aileron's. */
    CHECK(plane_batch_next(&g_b));
    CHECK_EQ(g_b.key, PLANE_K_ELEVATOR_1);
    CHECK_EQ(g_b.step, PLANE_STEP_PLUG);
    CHECK(!plane_batch_plugged(&g_b, 0u));
    CHECK(!plane_batch_plugged(&g_b, 5u));
    CHECK(plane_batch_plugged(&g_b, 1u));
    CHECK_EQ(g_b.step, PLANE_STEP_CENTER);
    CHECK(!g_b.all);
    CHECK_EQ(plane_batch_waiting(&g_b), 1u);
    center_all();
    CHECK_EQ(g_b.step, PLANE_STEP_READY);
    CHECK_EQ(plane_batch_port(&g_b), 1u);
    CHECK_EQ(plane_pos(&g_p, PLANE_K_ELEVATOR_1)->port, 0u);
    passes("");
    CHECK(plane_batch_next(&g_b));
    CHECK_EQ(g_b.key, PLANE_K_RUDDER_1);
    CHECK_EQ(g_b.step, PLANE_STEP_SIDE);
    CHECK(plane_batch_laid(&g_b));
    CHECK_EQ(g_b.step, PLANE_STEP_READY);
    passes("rudder auto_002.csv");
    CHECK(plane_batch_next(&g_b));
    CHECK_EQ(g_b.step, PLANE_STEP_END);
    CHECK(!plane_batch_skip(&g_b));
    /* The first aileron again: upright, and its port has the elevator. */
    CHECK(plane_batch_to(&g_b, PLANE_K_AILERON_L1));
    CHECK_EQ(g_b.step, PLANE_STEP_SIDE);
    CHECK(plane_batch_laid(&g_b));
    CHECK(!g_b.side);
    CHECK_EQ(g_b.step, PLANE_STEP_PLUG);
    CHECK_EQ(plane_pos(&g_p, PLANE_K_AILERON_L1)->state, PLANE_PASSED);
}

TEST_CASE(a_stop_a_fail_and_an_error_center_the_servo_again)
{
    static const struct {
        plane_ended_t e;
        plane_state_t st;
    } t[] = {
        { PLANE_ENDED_FAIL, PLANE_FAILED },
        { PLANE_ENDED_STOP, PLANE_OPEN },
        { PLANE_ENDED_ERROR, PLANE_OPEN },
        { PLANE_ENDED_MOVE, PLANE_OPEN },
    };
    for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); ++i) {
        start(PLANE_RUN_RUDDER_AUTO);
        center_all();
        CHECK(plane_batch_go(&g_b));
        CHECK(!plane_batch_next(&g_b));
        CHECK(!plane_batch_skip(&g_b));
        CHECK(!plane_batch_to(&g_b, PLANE_K_AILERON_R1));
        CHECK(plane_batch_done(&g_b, t[i].e, ""));
        CHECK_EQ(plane_pos(&g_p, PLANE_K_AILERON_L1)->state, t[i].st);
        CHECK(g_b.node_off);
        CHECK(plane_batch_to(&g_b, g_b.key));       /* REPEAT */
        CHECK_EQ(g_b.step, PLANE_STEP_CENTER);
        CHECK(g_b.node_off);
        CHECK_EQ(plane_batch_waiting(&g_b), 1u);
        center_all();
        CHECK_EQ(g_b.step, PLANE_STEP_READY);
        CHECK(!g_b.node_off);
        /* The other surface needs none. */
        CHECK(plane_batch_to(&g_b, PLANE_K_AILERON_R1));
        CHECK_EQ(g_b.step, PLANE_STEP_READY);
    }
}

TEST_CASE(a_stopped_position_comes_again_at_the_end)
{
    start(PLANE_RUN_LIMIT_RUN);
    center_all();
    CHECK(plane_batch_go(&g_b));
    CHECK(plane_batch_done(&g_b, PLANE_ENDED_STOP, ""));
    CHECK(plane_batch_next(&g_b));
    CHECK_EQ(g_b.key, PLANE_K_AILERON_R1);
    for (int i = 0; i < 4; ++i) {
        CHECK(plane_batch_skip(&g_b));
    }
    CHECK_EQ(g_b.key, PLANE_K_AILERON_L1);
    CHECK_EQ(g_b.step, PLANE_STEP_CENTER);
}

TEST_CASE(a_servo_not_seen_waits_for_a_look)
{
    start(PLANE_RUN_LIMIT_RUN);
    CHECK(plane_batch_center(&g_b));
    CHECK(!plane_batch_centered(&g_b, PLANE_ENDED_FAIL));
    CHECK_EQ(g_b.step, PLANE_STEP_LOOK);
    CHECK(plane_batch_look_again(&g_b));
    CHECK_EQ(g_b.step, PLANE_STEP_CENTER);
    CHECK_EQ(plane_batch_waiting(&g_b), 4u);
    CHECK(plane_batch_center(&g_b));
    CHECK(!plane_batch_centered(&g_b, PLANE_ENDED_FAIL));
    CHECK(plane_batch_look_on(&g_b));
    /* The rest waits for a hold of its own. */
    CHECK_EQ(g_b.step, PLANE_STEP_CENTER);
    CHECK_EQ(plane_batch_waiting(&g_b), 3u);
    CHECK(plane_batch_center(&g_b));
    CHECK(!plane_batch_centered(&g_b, PLANE_ENDED_ERROR));
    CHECK_EQ(g_b.step, PLANE_STEP_CENTER);
    CHECK(g_b.said);
    CHECK_EQ(plane_batch_waiting(&g_b), 3u);
    CHECK_EQ(g_b.key, PLANE_K_AILERON_R1);
    CHECK(plane_batch_skip(&g_b));
    CHECK_EQ(plane_pos(&g_p, PLANE_K_AILERON_R1)->state, PLANE_SKIPPED);
    CHECK_EQ(plane_batch_waiting(&g_b), 2u);
}

TEST_CASE(a_batch_goes_on_after_a_power_loss)
{
    start(PLANE_RUN_RUDDER_AUTO);
    center_all();
    passes("rudder auto_001.csv");
    static plane_batch_t b;
    CHECK_EQ(plane_batch_open(&b, &g_p, 4u), PLANE_OK);
    CHECK_EQ(b.step, PLANE_STEP_CENTER);
    CHECK_EQ(b.key, PLANE_K_AILERON_R1);
    CHECK_EQ(plane_batch_waiting(&b), 2u);      /* the rest, anew */
    /* Every result in: the end, nothing to center. */
    for (int k = 0; k < (int)PLANE_KEYS; ++k) {
        (void)plane_set_result(&g_p, (plane_key_t)k, PLANE_SKIPPED, NULL);
    }
    CHECK_EQ(plane_batch_open(&b, &g_p, 4u), PLANE_OK);
    CHECK_EQ(b.step, PLANE_STEP_END);
}

/* Ports whose servo was another in the last batch: nothing goes on before a
 * person has plugged them in as drawn. */
TEST_CASE(a_replug_waits_for_a_person)
{
    start(PLANE_RUN_RUDDER_AUTO);
    plane_batch_rewire(&g_b, 0u);
    CHECK_EQ(g_b.step, PLANE_STEP_CENTER);          /* none differs */
    CHECK(!plane_batch_wired(&g_b));
    plane_batch_rewire(&g_b, 0xFFF0u);
    CHECK_EQ(g_b.step, PLANE_STEP_CENTER);          /* no port of the row */
    plane_batch_rewire(&g_b, 1u);
    CHECK_EQ(g_b.step, PLANE_STEP_WIRE);
    CHECK_EQ(g_b.wire, 1u);
    CHECK(!plane_batch_center(&g_b));
    CHECK(!plane_batch_next(&g_b));
    CHECK(!plane_batch_skip(&g_b));
    CHECK(!plane_batch_to(&g_b, PLANE_K_AILERON_R1));
    CHECK_EQ(g_b.step, PLANE_STEP_WIRE);
    CHECK(plane_batch_wired(&g_b));
    CHECK_EQ(g_b.step, PLANE_STEP_CENTER);
    CHECK_EQ(g_b.key, PLANE_K_AILERON_L1);
    CHECK_EQ(plane_batch_waiting(&g_b), 3u);
    CHECK(plane_batch_center(&g_b));
    plane_batch_rewire(&g_b, 1u);                   /* not while it drives */
    CHECK_EQ(g_b.step, PLANE_STEP_CENTERING);
    plane_batch_rewire(NULL, 1u);
    CHECK(!plane_batch_wired(NULL));
}

/* A batch at its END: the first position gone to from there waits for it. */
TEST_CASE(a_replug_waits_at_the_end_too)
{
    start(PLANE_RUN_RUDDER_AUTO);
    for (int k = 0; k < (int)PLANE_KEYS; ++k) {
        (void)plane_set_result(&g_p, (plane_key_t)k, PLANE_SKIPPED, NULL);
    }
    CHECK_EQ(plane_set_result(&g_p, PLANE_K_AILERON_L1, PLANE_FAILED, NULL),
             PLANE_OK);
    CHECK_EQ(plane_batch_open(&g_b, &g_p, 4u), PLANE_OK);
    plane_batch_rewire(&g_b, 1u);
    CHECK_EQ(g_b.step, PLANE_STEP_END);
    CHECK(plane_batch_to(&g_b, PLANE_K_AILERON_L1));
    CHECK_EQ(g_b.step, PLANE_STEP_WIRE);
    CHECK_EQ(g_b.key, PLANE_K_AILERON_L1);
    CHECK(!plane_batch_skip(&g_b));
    CHECK(!plane_batch_next(&g_b));
    CHECK(!plane_batch_to(&g_b, PLANE_K_AILERON_R1));
    CHECK(!plane_batch_center(&g_b));
    CHECK(plane_batch_wired(&g_b));
    CHECK_EQ(g_b.step, PLANE_STEP_CENTER);
    CHECK_EQ(g_b.key, PLANE_K_AILERON_L1);
    CHECK_EQ(plane_batch_waiting(&g_b), 1u);
}

/* Two ports to look at, one servo to run: its own port is asked for alone,
 * the other one before that is driven; a servo plugged in there by a person
 * is known. */
TEST_CASE(a_replug_asks_for_the_port_that_is_driven)
{
    start(PLANE_RUN_RUDDER_AUTO);
    for (int k = 0; k < (int)PLANE_KEYS; ++k) {
        (void)plane_set_result(&g_p, (plane_key_t)k, PLANE_SKIPPED, NULL);
    }
    CHECK_EQ(plane_batch_open(&g_b, &g_p, 4u), PLANE_OK);
    plane_batch_rewire(&g_b, 7u);
    CHECK(plane_batch_to(&g_b, PLANE_K_AILERON_R1));
    CHECK_EQ(g_b.step, PLANE_STEP_WIRE);
    CHECK_EQ(g_b.due, 2u);
    CHECK(plane_batch_wired(&g_b));
    CHECK_EQ(g_b.step, PLANE_STEP_CENTER);
    CHECK_EQ(g_b.wire, 5u);
    CHECK(plane_batch_to(&g_b, PLANE_K_AILERON_L1));
    CHECK_EQ(g_b.step, PLANE_STEP_WIRE);
    CHECK_EQ(g_b.due, 1u);
    CHECK(plane_batch_wired(&g_b));
    /* No port of its own: nothing to look at, and P3 is then known. */
    CHECK(plane_batch_to(&g_b, PLANE_K_ELEVATOR_1));
    CHECK_EQ(g_b.step, PLANE_STEP_PLUG);
    CHECK(plane_batch_plugged(&g_b, 3u));
    CHECK_EQ(g_b.wire, 0u);
    CHECK_EQ(g_b.step, PLANE_STEP_CENTER);
}

/* Before the first servo: a servo left out gets no hold, and one taken in
 * again waits once more, with or without a port; one past the row is
 * neither. */
TEST_CASE(a_servo_is_left_out_before_the_first_hold)
{
    start(PLANE_RUN_RUDDER_AUTO);
    CHECK(plane_batch_leave_out(&g_b, PLANE_K_ELEVATOR_1));     /* no port */
    CHECK_EQ(plane_pos(&g_p, PLANE_K_ELEVATOR_1)->state, PLANE_SKIPPED);
    CHECK_EQ(plane_batch_waiting(&g_b), 3u);
    CHECK(plane_batch_leave_out(&g_b, PLANE_K_ELEVATOR_1));
    CHECK_EQ(plane_pos(&g_p, PLANE_K_ELEVATOR_1)->state, PLANE_OPEN);
    CHECK_EQ(plane_batch_waiting(&g_b), 3u);
    CHECK(!plane_batch_leave_out(&g_b, PLANE_K_OTHER_1));    /* no hinge */
    CHECK(plane_batch_leave_out(&g_b, PLANE_K_AILERON_L1));
    CHECK_EQ(plane_pos(&g_p, PLANE_K_AILERON_L1)->state, PLANE_SKIPPED);
    CHECK_EQ(plane_batch_waiting(&g_b), 2u);
    CHECK_EQ(g_b.key, PLANE_K_AILERON_R1);
    CHECK(plane_batch_leave_out(&g_b, PLANE_K_AILERON_L1));
    CHECK_EQ(plane_pos(&g_p, PLANE_K_AILERON_L1)->state, PLANE_OPEN);
    CHECK_EQ(plane_batch_waiting(&g_b), 3u);
    CHECK_EQ(g_b.key, PLANE_K_AILERON_L1);
    /* All of them out: the batch goes on to the one without a port. */
    CHECK(plane_batch_leave_out(&g_b, PLANE_K_AILERON_L1));
    CHECK(plane_batch_leave_out(&g_b, PLANE_K_AILERON_R1));
    CHECK(plane_batch_leave_out(&g_b, PLANE_K_RUDDER_1));
    CHECK_EQ(g_b.step, PLANE_STEP_PLUG);
    CHECK_EQ(g_b.key, PLANE_K_ELEVATOR_1);
    CHECK(!plane_batch_leave_out(&g_b, PLANE_K_AILERON_L1));
    start(PLANE_RUN_LIMIT_RUN);
    CHECK(plane_batch_center(&g_b));
    CHECK(!plane_batch_leave_out(&g_b, PLANE_K_AILERON_R1));
}

/* One servo alone, on a port and without one, after others were left out. */
TEST_CASE(a_position_without_a_servo_is_not_left_out)
{
    start(PLANE_RUN_RUDDER_AUTO);
    CHECK_EQ(plane_set_servo(&g_p, PLANE_K_ELEVATOR_1, "", NULL), PLANE_OK);
    CHECK_EQ(plane_batch_start(&g_b, &g_p, PLANE_RUN_RUDDER_AUTO, 1u, 4u),
             PLANE_OK);
    CHECK_EQ(g_b.step, PLANE_STEP_CENTER);
    CHECK(!plane_batch_leave_out(&g_b, PLANE_K_ELEVATOR_1));
    CHECK_EQ(plane_batch_waiting(&g_b), 3u);
}

TEST_CASE(one_servo_runs_alone)
{
    static const plane_key_t k_one[] = { PLANE_K_AILERON_R1,
                                         PLANE_K_ELEVATOR_1 };
    for (int i = 0; i < 2; ++i) {
        start(PLANE_RUN_RUDDER_AUTO);
        CHECK(plane_batch_leave_out(&g_b, k_one[i]));
        CHECK(!plane_batch_only(&g_b, PLANE_K_OTHER_1));    /* no hinge */
        CHECK(plane_batch_only(&g_b, k_one[i]));
        unsigned open = 0u;
        for (int k = 0; k < (int)PLANE_KEYS; ++k) {
            open += plane_batch_takes(&g_p, (plane_key_t)k,
                                      PLANE_RUN_RUDDER_AUTO)
                            && g_p.pos[k].state == (uint8_t)PLANE_OPEN
                        ? 1u : 0u;
        }
        CHECK_EQ(open, 1u);
        CHECK_EQ(g_b.key, k_one[i]);
        CHECK_EQ(g_b.step, i == 0 ? PLANE_STEP_CENTER : PLANE_STEP_PLUG);
        CHECK_EQ(plane_batch_waiting(&g_b), i == 0 ? 1u : 0u);
    }
    CHECK(!plane_batch_only(&g_b, PLANE_K_AILERON_L1));     /* PLUG */
    CHECK(!plane_batch_only(NULL, PLANE_K_AILERON_L1));
    start(PLANE_RUN_LIMIT_RUN);
    CHECK(plane_batch_center(&g_b));
    CHECK(!plane_batch_only(&g_b, PLANE_K_AILERON_R1));
}

/* Where the node goes: to the next surface when that is ready for it, off
 * when its servo is to be plugged in or centered first. */
TEST_CASE(the_next_surface_is_known_before_it_comes)
{
    start(PLANE_RUN_RUDDER_AUTO);
    center_all();
    CHECK_EQ(plane_batch_after(&g_b), PLANE_K_AILERON_R1);
    passes("");
    CHECK_EQ(plane_batch_after(&g_b), PLANE_K_AILERON_R1);
    CHECK(plane_batch_moves_on(&g_b));
    CHECK(plane_batch_next(&g_b));
    passes("");
    CHECK_EQ(plane_batch_after(&g_b), PLANE_K_ELEVATOR_1);
    CHECK(!plane_batch_moves_on(&g_b));
    CHECK(plane_batch_next(&g_b));
    CHECK(plane_batch_plugged(&g_b, 1u));
    CHECK_EQ(plane_batch_port_of(&g_b, PLANE_K_ELEVATOR_1), 1u);
    CHECK_EQ(plane_batch_port_of(&g_b, PLANE_K_AILERON_L1), 0u);
    center_all();
    passes("");
    CHECK_EQ(plane_batch_after(&g_b), PLANE_K_RUDDER_1);
    CHECK(plane_batch_moves_on(&g_b));
    CHECK(plane_batch_next(&g_b));
    CHECK(plane_batch_laid(&g_b));
    passes("");
    CHECK_EQ(plane_batch_after(&g_b), PLANE_K_NONE);
    CHECK(!plane_batch_moves_on(&g_b));
    CHECK_EQ(plane_batch_after(NULL), PLANE_K_NONE);
}

/* A search's findings are results: the position does not come again. */
TEST_CASE(free_and_binds_are_results)
{
    start(PLANE_RUN_LIMIT_RUN);
    center_all();
    CHECK(plane_batch_go(&g_b));
    CHECK(plane_batch_done(&g_b, PLANE_ENDED_FREE, ""));
    CHECK(!g_b.node_off);
    CHECK(plane_batch_next(&g_b));
    CHECK(plane_batch_go(&g_b));
    CHECK(plane_batch_done(&g_b, PLANE_ENDED_BINDS, ""));
    CHECK_EQ(plane_pos(&g_p, PLANE_K_AILERON_L1)->state, PLANE_FREE);
    CHECK_EQ(plane_pos(&g_p, PLANE_K_AILERON_R1)->state, PLANE_BINDS);
    CHECK(plane_batch_next(&g_b));
    CHECK_EQ(g_b.key, PLANE_K_OTHER_1);
    CHECK(plane_batch_to(&g_b, PLANE_K_AILERON_R1));
    CHECK_EQ(g_b.step, PLANE_STEP_READY);
    /* Cut on its way back: the result stands, the center does not. */
    CHECK(plane_batch_go(&g_b));
    plane_batch_adrift(&g_b);
    CHECK_EQ(g_b.step, PLANE_STEP_RUNNING);
    CHECK(plane_batch_done(&g_b, PLANE_ENDED_FREE, ""));
    plane_batch_adrift(&g_b);
    CHECK(g_b.node_off);
    CHECK_EQ(plane_pos(&g_p, PLANE_K_AILERON_R1)->state, PLANE_FREE);
    CHECK(plane_batch_to(&g_b, PLANE_K_AILERON_R1));
    CHECK_EQ(g_b.step, PLANE_STEP_CENTER);
}

TEST_CASE(a_plane_without_a_part_starts_no_batch)
{
    plane_t p = fresh(PLANE_HELICOPTER);
    CHECK_EQ(plane_batch_start(&g_b, &p, PLANE_RUN_TEST, 0u, 4u),
             PLANE_ERR_NO_SERVO);
    CHECK_EQ(plane_batch_open(&g_b, &p, 4u), PLANE_ERR_NO_BATCH);
    CHECK_EQ(plane_set_servo(&p, PLANE_K_SWASH_1, id_of(1u), NULL), PLANE_OK);
    CHECK_EQ(plane_batch_start(&g_b, &p, PLANE_RUN_RUDDER_AUTO, 0u, 4u),
             PLANE_ERR_NO_SERVO);
    CHECK_EQ(p.run, PLANE_RUN_NONE);
    CHECK_EQ(plane_batch_start(&g_b, &p, PLANE_RUN_NONE, 0u, 4u),
             PLANE_ERR_ARG);
    CHECK_EQ(plane_batch_start(&g_b, &p, PLANE_RUN_TEST, 1000u, 4u),
             PLANE_ERR_BATCH);
    CHECK_EQ(plane_batch_start(&g_b, &p, PLANE_RUN_TEST, 0u, 4u), PLANE_OK);
    CHECK_EQ(g_b.key, PLANE_K_SWASH_1);
    CHECK_EQ(g_b.step, PLANE_STEP_PLUG);
    CHECK_EQ(plane_batch_start(NULL, &p, PLANE_RUN_TEST, 0u, 4u),
             PLANE_ERR_ARG);
    plane_batch_close(&g_b);
    CHECK(!plane_batch_next(&g_b));
    CHECK(!plane_batch_skip(&g_b));
    CHECK(!plane_batch_to(&g_b, PLANE_K_SWASH_1));
    CHECK_EQ(plane_batch_count(&g_b, NULL, NULL), 0u);
}

/* FINE CENTER of each aileron and the elevator after CENTER's row, before its
 * first run; one ended early is centered anew by its own hold. */
TEST_CASE(fine_center_comes_right_before_its_own_run)
{
    bool want[PLANE_KEYS] = { false };
    want[PLANE_K_AILERON_L1] = want[PLANE_K_AILERON_R1] = true;
    want[PLANE_K_ELEVATOR_1] = true;
    start(PLANE_RUN_RUDDER_AUTO);
    plane_batch_fine(&g_b, want);
    CHECK(!plane_batch_fining(&g_b));
    CHECK(!plane_batch_straight(&g_b));
    center_all();
    CHECK_EQ(g_b.step, PLANE_STEP_FINE);
    CHECK_EQ(g_b.key, PLANE_K_AILERON_L1);
    CHECK(!plane_batch_go(&g_b));
    CHECK(!plane_batch_fined(&g_b, PLANE_ENDED_PASS));
    CHECK(plane_batch_fining(&g_b));
    CHECK_EQ(g_b.step, PLANE_STEP_FINING);
    CHECK(!plane_batch_next(&g_b));
    CHECK(!plane_batch_skip(&g_b));
    CHECK(!plane_batch_to(&g_b, PLANE_K_AILERON_R1));
    /* Stopped: the same page, said why; its next hold centers it. */
    CHECK(plane_batch_fined(&g_b, PLANE_ENDED_STOP));
    CHECK_EQ(g_b.step, PLANE_STEP_FINE);
    CHECK(g_b.said && !g_b.centered[PLANE_K_AILERON_L1]);
    CHECK(plane_batch_fining(&g_b));
    CHECK(!g_b.said);
    CHECK(plane_batch_fined(&g_b, PLANE_ENDED_PASS));
    /* Its own run follows, then the next surface: the node off before it. */
    CHECK_EQ(g_b.step, PLANE_STEP_READY);
    CHECK_EQ(g_b.key, PLANE_K_AILERON_L1);
    passes("");
    CHECK_EQ(plane_batch_after(&g_b), PLANE_K_AILERON_R1);
    CHECK(!plane_batch_moves_on(&g_b));
    CHECK(plane_batch_next(&g_b));
    CHECK_EQ(g_b.key, PLANE_K_AILERON_R1);
    CHECK_EQ(g_b.step, PLANE_STEP_FINE);
    CHECK(plane_batch_straight(&g_b));      /* no hold where it is straight */
    CHECK_EQ(g_b.step, PLANE_STEP_READY);
    passes("");
    /* One plugged in later: its hold is the one that centers. */
    CHECK(plane_batch_next(&g_b));
    CHECK(plane_batch_plugged(&g_b, 1u));
    CHECK_EQ(g_b.step, PLANE_STEP_FINE);
    CHECK(!g_b.centered[PLANE_K_ELEVATOR_1]);
    CHECK(plane_batch_fining(&g_b));
    CHECK(plane_batch_fined(&g_b, PLANE_ENDED_PASS));
    CHECK_EQ(g_b.step, PLANE_STEP_READY);
    /* Called straight with everything off, it is not centered yet. */
    want[PLANE_K_AILERON_L1] = want[PLANE_K_AILERON_R1] = false;
    plane_batch_fine(&g_b, want);
    CHECK(plane_batch_to(&g_b, PLANE_K_ELEVATOR_1));
    CHECK(plane_batch_fining(&g_b));
    CHECK(plane_batch_fined(&g_b, PLANE_ENDED_ERROR));
    CHECK(plane_batch_straight(&g_b));
    CHECK_EQ(g_b.step, PLANE_STEP_CENTER);
    CHECK_EQ(plane_batch_waiting(&g_b), 1u);
}

/* A servo left out of CENTER's row has none; SKIP leaves this position. */
TEST_CASE(fine_center_leaves_out_what_is_skipped)
{
    bool want[PLANE_KEYS] = { false };
    want[PLANE_K_AILERON_L1] = want[PLANE_K_AILERON_R1] = true;
    start(PLANE_RUN_RUDDER_AUTO);
    plane_batch_fine(&g_b, want);
    CHECK(plane_batch_leave_out(&g_b, PLANE_K_AILERON_L1));
    center_all();
    CHECK_EQ(g_b.step, PLANE_STEP_FINE);
    CHECK_EQ(g_b.key, PLANE_K_AILERON_R1);
    CHECK(plane_batch_skip(&g_b));
    CHECK(g_b.step != (uint8_t)PLANE_STEP_FINE);
    CHECK(!g_b.all);
}

/* Without a FINE CENTER, as in LIMIT RUN and while the direction of a servo is
 * not known: 400 random batches of 120 taps, every step, position and place
 * of the angle node hashed.  The sum is the one of the batch before the step
 * went from a round after CENTER's row to each surface's own turn. */
TEST_CASE(a_batch_without_the_step_goes_as_it_did)
{
    unsigned r = 20261225u;
    uint32_t h = 2166136261u;
    const bool none[PLANE_KEYS] = { false };
    for (int walk = 0; walk < 400; ++walk) {
        start(walk % 2 ? PLANE_RUN_RUDDER_AUTO : PLANE_RUN_LIMIT_RUN);
        plane_batch_fine(&g_b, none);
        for (int i = 0; i < 120; ++i) {
            r = r * 1103515245u + 12345u;
            const unsigned what = (r >> 16) % 14u, arg = (r >> 20) % 5u;
            const plane_key_t key = (plane_key_t)((r >> 23) % PLANE_KEYS);
            bool did = false;
            switch (what) {
            case 0:
            case 1:  did = plane_batch_center(&g_b); break;
            case 2:
            case 3:  did = plane_batch_centered(
                         &g_b, (plane_ended_t)(arg == 4u ? 0u : arg)); break;
            case 4:  did = plane_batch_look_on(&g_b); break;
            case 5:  did = plane_batch_look_again(&g_b); break;
            case 6:  did = plane_batch_plugged(&g_b, arg); break;
            case 7:  did = plane_batch_laid(&g_b); break;
            case 8:  did = plane_batch_go(&g_b); break;
            case 9:  did = plane_batch_done(
                         &g_b, (plane_ended_t)(arg == 4u ? 0u : arg), ""); break;
            case 10: did = plane_batch_next(&g_b); break;
            case 11: did = arg == 0u && plane_batch_skip(&g_b); break;
            case 12: did = plane_batch_to(&g_b, key); break;
            default: did = arg == 0u ? plane_batch_leave_out(&g_b, key)
                                     : plane_batch_wired(&g_b); break;
            }
            const uint32_t is[] = {
                did, g_b.step, (uint32_t)g_b.key, g_b.node_off, g_b.all,
                g_b.said, plane_batch_moves_on(&g_b),
                (uint32_t)plane_batch_after(&g_b),
            };
            for (unsigned n = 0u; n < sizeof(is) / sizeof(is[0]); ++n) {
                h = (h ^ is[n]) * 16777619u;
            }
        }
    }
    CHECK_EQ(h, 772090598u);
}

/* A random person: whatever is tapped, a servo is driven in CENTERING, FINING
 * and RUNNING alone, they are entered by center(), fining() and go() alone, and a GO is
 * offered only where the servo is centered, plugged in and the plane lies
 * right. */
TEST_CASE(random_walks_never_drive_a_servo_by_themselves)
{
    unsigned r = 12345u;
    bool dirty[PLANE_KEYS];
    for (int walk = 0; walk < 400; ++walk) {
        start(walk % 2 ? PLANE_RUN_RUDDER_AUTO : PLANE_RUN_LIMIT_RUN);
        memset(dirty, 1, sizeof(dirty));
        bool want[PLANE_KEYS];
        for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
            want[k] = walk % 4 == 1 && k % 3u != 0u;
        }
        plane_batch_fine(&g_b, want);
        for (int i = 0; i < 120; ++i) {
            r = r * 1103515245u + 12345u;
            const unsigned what = (r >> 16) % 14u, arg = (r >> 20) % 5u;
            const uint8_t was = g_b.step;
            const plane_key_t key = g_b.key;
            bool may = false;
            switch (what) {
            case 0: may = plane_batch_center(&g_b); break;
            case 1:
                may = plane_batch_centered(&g_b, (plane_ended_t)(arg % 4u));
                if (was == PLANE_STEP_CENTERING && arg % 4u == 0u) {
                    dirty[key] = false;
                }
                break;
            case 2: (void)plane_batch_look_again(&g_b); break;
            case 3:
                if (plane_batch_look_on(&g_b)) {
                    dirty[key] = false;
                }
                break;
            case 4:
                if (plane_batch_plugged(&g_b, arg)) {
                    dirty[key] = true;
                }
                break;
            case 5: (void)plane_batch_laid(&g_b); break;
            case 6:
                may = plane_batch_go(&g_b);
                if (may) {
                    CHECK(!dirty[key]);
                }
                break;
            case 7:
                if (plane_batch_done(&g_b, (plane_ended_t)arg, "")) {
                    dirty[key] = arg != 0u;
                }
                break;
            case 8: (void)plane_batch_next(&g_b); break;
            case 9: (void)plane_batch_skip(&g_b); break;
            case 10: may = plane_batch_fining(&g_b); break;
            case 11:
                if (plane_batch_fined(&g_b, (plane_ended_t)(arg % 4u))) {
                    dirty[key] = arg % 4u != 0u;
                }
                break;
            case 12: (void)plane_batch_straight(&g_b); break;
            default:
                (void)plane_batch_to(&g_b, (plane_key_t)((r >> 18)
                                                        % PLANE_KEYS));
                break;
            }
            const bool on = g_b.step == PLANE_STEP_CENTERING
                            || g_b.step == PLANE_STEP_FINING
                            || g_b.step == PLANE_STEP_RUNNING;
            CHECK(!on || may || (g_b.step == was && g_b.key == key));
            if (g_b.step == PLANE_STEP_READY) {
                CHECK(!dirty[g_b.key]);
                CHECK(plane_batch_port(&g_b) != 0u);
                CHECK_EQ(plane_batch_takes(&g_p, g_b.key,
                                           (plane_run_t)g_p.run), true);
            }
            if (g_b.step == PLANE_STEP_END) {
                CHECK_EQ(plane_next_open(&g_p), PLANE_K_NONE);
            }
        }
    }
}

int main(void)
{
    RUN(the_order_is_ports_first_and_fins_last);
    RUN(a_batch_goes_from_the_center_to_the_end);
    RUN(a_stop_a_fail_and_an_error_center_the_servo_again);
    RUN(a_stopped_position_comes_again_at_the_end);
    RUN(a_servo_not_seen_waits_for_a_look);
    RUN(a_batch_goes_on_after_a_power_loss);
    RUN(a_replug_waits_for_a_person);
    RUN(a_replug_waits_at_the_end_too);
    RUN(a_replug_asks_for_the_port_that_is_driven);
    RUN(a_servo_is_left_out_before_the_first_hold);
    RUN(a_position_without_a_servo_is_not_left_out);
    RUN(one_servo_runs_alone);
    RUN(the_next_surface_is_known_before_it_comes);
    RUN(free_and_binds_are_results);
    RUN(a_plane_without_a_part_starts_no_batch);
    RUN(fine_center_comes_right_before_its_own_run);
    RUN(fine_center_leaves_out_what_is_skipped);
    RUN(a_batch_without_the_step_goes_as_it_did);
    RUN(random_walks_never_drive_a_servo_by_themselves);
    return test_summary("plane_batch");
}
