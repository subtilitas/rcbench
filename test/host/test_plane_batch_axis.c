/**
 * @file test_plane_batch_axis.c
 * @brief The angle node's axis at each position of a batch, on the simulated
 *        plane of plane_batch_run_rig.h with hinges of any stand
 *        (hinge_sim.h): the axis found by the first move, a hinge too steep,
 *        a node askew, a V tail.
 *
 * The failures this is about: a throw read about an axis that is not the
 * hinge's, and written to the servo; NODE AXIS of SETUP changed by a batch.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_batch_run_rig.h"

static plane_t g_p;

/* A new RUDDER AUTO batch up to the first READY, the first aileron's node as
 * it is told. */
static bp_servo_t *to_ready(uint8_t axis, float up, float chord, float turned)
{
    bp_up();
    bp_servo_t *s = &bp.servo[PLANE_K_AILERON_L1];
    s->axis = axis;
    s->tilt[0] = up;
    s->tilt[1] = chord;
    s->tilt[2] = turned;
    bp_open();
    bp_start(PLANE_RUN_RUDDER_AUTO, true);
    bp_center();
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
    return s;
}

/* Where the surface itself stood last at rest on either side, °: the ends of
 * the check at a run's end. */
static float g_end[2];

/* The hold and the run to its end; true when a person was asked. */
static bool run_it(void)
{
    bp_go();
    bool asked = false;
    float was = 0.0f;
    for (int i = 0; i < 12000 && pb_driven(); ++i) {
        bp_ms(50u);
        if (pb.ask && pb.asked.kind == SERVO_ASK_MOVE) {
            asked = true;
            bp_tap(PLANE_C_WAY, (int)PLANE_THROW_UP);
        }
        const float at = (ra.sv.position_us - 1500.0f) * DEG_PER_US;
        if (fabsf(at - was) < 0.001f && fabsf(at) > 10.0f) {
            g_end[at > 0.0f ? 1 : 0] = at;
        }
        was = at;
    }
    CHECK(!pb_driven());
    bp_ms(300u);
    return asked;
}

/* READY again after an end. */
static void again(void)
{
    bp_tap(PLANE_C_REPEAT, 0);
    if (pb.b.step == PLANE_STEP_CENTER) {
        bp_clip(PLANE_K_NONE);
        bp_center();
    }
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
}

/* The first GO of a position, the node either way round and the wing not
 * level: one hold, one question, a PASS, and the servo's ends give the throws
 * the plane asks for on the surface itself. */
TEST_CASE(the_first_run_finds_the_axis)
{
    for (int set = 0; set < 2; ++set) {
        for (uint8_t axis = 0u; axis < 2u; ++axis) {
            const bp_servo_t *s = to_ready(axis, 8.0f, 12.0f, 0.0f);
            (void)s;
            settings_set(SET_NOD_AXIS, (float)set);
            servo_screen_set_node_axis((uint8_t)set, false);
            pb_drop_cfg();
            CHECK(run_it());
            if (pb.b.ended != (uint8_t)PLANE_ENDED_PASS) {
                T_FAIL("NODE AXIS %d, node on %u: ended %u, %u", set, axis,
                       pb.b.ended, pb_row_now()->code);
                bp_down();
                continue;
            }
            CHECK(g_rig.sim.n_writes > 0u);
            CHECK(bp_plane(&g_p));
            const plane_learned_t *l = &g_p.pos[PLANE_K_AILERON_L1].learned;
            CHECK(l->known);
            CHECK_EQ(l->axis, axis);
            CHECK_EQ(l->at_1000us, PLANE_THROW_DOWN);
            const plane_row_t *r = pb_row_now();
            CHECK(r->throws);
            CHECK_NEAR(r->throw_ddeg[0] / 10.0, -18.0, 0.6);
            CHECK_NEAR(r->throw_ddeg[1] / 10.0, 20.0, 0.6);
            CHECK_NEAR(g_end[0], -18.0, 0.7);
            CHECK_NEAR(g_end[1], 20.0, 0.7);
            /* What SETUP holds is as it was. */
            pb_drop_cfg();
            bp_ms(300u);
            CHECK(!servo_run_own());
            CHECK_EQ(settings_get_int(SET_NOD_AXIS), set);
            CHECK_EQ(settings_get_int(SET_NOD_SIGN), 0);
            bp_down();
            settings_set(SET_NOD_AXIS, 0.0f);
            servo_screen_set_node_axis(0u, false);
        }
    }
}

/* A heavy surface that comes up to its center in 4s, the node on the axis the
 * run does not read yet: the zero is where it came to rest. */
TEST_CASE(the_zero_waits_for_the_axis_that_moves)
{
    (void)to_ready(1u, 0.0f, 0.0f, 0.0f);
    bp.sag_deg = -8.0f;
    CHECK(run_it());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
    CHECK_NEAR(g_end[0], -18.0, 0.7);
    CHECK_NEAR(g_end[1], 20.0, 0.7);
    bp_down();
}

/* The other axis once a run, and never without the first move's question; a
 * reading of the axis before the change is no angle. */
TEST_CASE(the_axis_changes_once_a_run)
{
    (void)to_ready(1u, 0.0f, 0.0f, 0.0f);
    CHECK(!servo_run_turn_axis(1u));
    bp_go();
    for (int i = 0; i < 6000 && pb_driven() && !pb.ask; ++i) {
        CHECK(!servo_run_turn_axis(1u));
        bp_ms(50u);
    }
    CHECK(pb.ask);
    CHECK_EQ(settings_get_int(SET_NOD_AXIS), 1);
    CHECK(servo_run_turn_axis(1u));         /* the one it reads */
    CHECK(!servo_run_turn_axis(0u));
    CHECK(!servo_run_turn_axis(2u));
    CHECK_EQ(settings_get_int(SET_NOD_AXIS), 1);
    bp_ms(100u);
    servo_test_enc_t e = { .valid = true, .exact = true, .deg = 77.0f,
                           .raw = 876u, .still_ms = 1000u, .axis = 1u };
    e.taken_ms = g_rig.ms;
    servo_run_status(&pb.st);
    const float was = pb.st.angle_deg;
    servo_screen_encoder(&e);
    servo_run_status(&pb.st);
    CHECK_NEAR(pb.st.angle_deg, was, 0.01);
    e.axis = 2u;
    servo_screen_encoder(&e);
    servo_run_status(&pb.st);
    CHECK(fabsf(pb.st.angle_deg - was) > 20.0f);
    CHECK(pb_stop());
    bp_all_off("STOP at the question");
    bp_down();
}

/* What was said of a run that STOP ended is gone; the next one starts on the
 * axis seen, and takes another one again. */
TEST_CASE(a_node_clipped_on_anew_is_found_anew)
{
    bp_servo_t *s = to_ready(1u, 0.0f, 0.0f, 0.0f);
    for (int i = 0; i < 2; ++i) {
        bp_go();
        for (int k = 0; k < 6000 && pb_driven() && !pb.ask; ++k) {
            bp_ms(50u);
        }
        CHECK(pb.ask);
        CHECK_EQ(pb.set_axis, i == 0 ? 1u : 0u);
        CHECK(pb_stop());
        bp_all_off("STOP");
        s->axis = 0u;
        again();
    }
    CHECK(run_it());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
    bp_down();
}

/* Askew: neither axis along the hinge.  27° off and more, at 100us of a
 * surface: nothing is written.  Under it the run goes on. */
TEST_CASE(a_node_askew_ends_before_a_write)
{
    static const struct { float turned; bool ends; } k[] = {
        { 15.0f, false }, { 35.0f, true }, { 45.0f, true }, { -45.0f, true },
        { 60.0f, true }, { 80.0f, false },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        (void)to_ready(0u, 0.0f, 5.0f, k[i].turned);
        const unsigned writes = g_rig.sim.n_writes;
        const bool asked = run_it();
        CHECK_EQ(asked, !k[i].ends);
        if (k[i].ends) {
            CHECK_EQ(pb.b.ended, PLANE_ENDED_MOVE);
            CHECK_EQ(pb_row_now()->code, PLANE_WHY_NODE_ASKEW);
            CHECK_EQ(g_rig.sim.n_writes, writes);
            bp_all_off("askew");
            CHECK(bp_plane(&g_p));
            CHECK(!g_p.pos[PLANE_K_AILERON_L1].learned.known);
        } else if (pb.b.ended != (uint8_t)PLANE_ENDED_PASS) {
            T_FAIL("%.0f°: ended %u, %u", (double)k[i].turned, pb.b.ended,
                   pb_row_now()->code);
        }
        bp_down();
    }
}

/* A V tail's hinge up to 60° runs with the plane upright; over that READY
 * says that it is too steep, whichever way round the node sits. */
TEST_CASE(a_hinge_too_steep_keeps_the_hold_back)
{
    for (uint8_t axis = 0u; axis < 2u; ++axis) {
        for (int up = 35; up <= 75; up += 10) {
            (void)to_ready(axis, (float)up, 10.0f, 0.0f);
            bp_clip(PLANE_K_AILERON_L1);
            if (up <= 55) {
                CHECK(run_it());
                CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
                CHECK_NEAR(pb_row_now()->throw_ddeg[1] / 10.0, 20.0, 0.6);
            } else {
                bp_ms(3000u);
                CHECK(!pb_ready());
                bool named = false;
                for (unsigned i = 0u; i < pb.rows; ++i) {
                    named = named || (pb.row[i].bad
                                    && strcmp(pb.row[i].why,
                                              TR(RA_NODE_STEEP)) == 0);
                }
                CHECK(named);
                bp_hold();
                CHECK_EQ(pb.b.step, PLANE_STEP_READY);
                bp_all_off("too steep");
            }
            bp_down();
        }
    }
}

/* The plane tipped over in a run: an error, everything off, and the reason is
 * the hinge and not a silent node. */
TEST_CASE(a_hinge_that_turns_too_steep_is_named)
{
    for (int at = 0; at < 2; ++at) {
        bp_servo_t *s = to_ready(0u, 0.0f, 0.0f, 0.0f);
        const unsigned writes = g_rig.sim.n_writes;
        bp_go();
        for (int i = 0; i < 12000 && pb_driven(); ++i) {
            bp_ms(50u);
            if (at == 0 && pb.st.state == SERVO_RUN_ST_RUNNING) {
                s->tilt[0] = 70.0f;     /* before the first move's end */
            }
            if (pb.ask) {
                bp_tap(PLANE_C_WAY, (int)PLANE_THROW_UP);
                s->tilt[0] = 70.0f;
            }
        }
        CHECK(!pb_driven());
        CHECK_EQ(pb.b.ended, PLANE_ENDED_ERROR);
        CHECK_EQ(pb_row_now()->code, PLANE_WHY_HINGE_STEEP);
        if (at == 0) {
            CHECK_EQ(g_rig.sim.n_writes, writes);
        }
        bp_all_off("tipped over");
        bp_down();
    }
}

/* The other axis turns too steep within the first move: which one the hinge lies
 * along is not sure any more, and nothing is written. */
TEST_CASE(an_axis_that_turns_too_steep_ends_the_first_move)
{
    (void)to_ready(0u, 0.0f, 58.0f, 0.0f);
    const unsigned writes = g_rig.sim.n_writes;
    CHECK(!run_it());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_MOVE);
    CHECK_EQ(pb_row_now()->code, PLANE_WHY_HINGE_STEEP);
    CHECK_EQ(g_rig.sim.n_writes, writes);
    bp_all_off("steep in the first move");
    bp_down();
}

/* A node that is silent stays one, and so does a node that is off. */
TEST_CASE(a_silent_node_is_not_a_steep_hinge)
{
    (void)to_ready(0u, 0.0f, 0.0f, 0.0f);
    bp_go();
    for (int i = 0; i < 6000 && pb_driven() && !pb.ask; ++i) {
        bp_ms(50u);
    }
    bp.node_ok = false;
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_ERROR);
    CHECK(pb_row_now()->code < 900u && pb_row_now()->code != 0u);
    bp_down();
}

int main(void)
{
    RUN(the_first_run_finds_the_axis);
    RUN(the_zero_waits_for_the_axis_that_moves);
    RUN(the_axis_changes_once_a_run);
    RUN(a_node_clipped_on_anew_is_found_anew);
    RUN(a_node_askew_ends_before_a_write);
    RUN(a_hinge_too_steep_keeps_the_hold_back);
    RUN(a_hinge_that_turns_too_steep_is_named);
    RUN(an_axis_that_turns_too_steep_ends_the_first_move);
    RUN(a_silent_node_is_not_a_steep_hinge);
    return test_summary("plane_batch_axis");
}
