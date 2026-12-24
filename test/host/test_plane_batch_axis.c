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
#include "servo_run_probe.h"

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

/* Where the surface itself stood last at rest at 1000us and at 2000us, °: the
 * check at a run's end.  The run comes to them from 16us further out. */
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
        if (fabsf(at - was) < 0.001f && fabsf(at) > 10.0f
            && (ra.cmd == 1000u || ra.cmd == 2000u)) {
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

/* GO, up to the first move's question. */
static void to_question(void)
{
    bp_go();
    for (int i = 0; i < 6000 && pb_driven() && !pb.ask; ++i) {
        bp_ms(50u);
    }
    CHECK(pb.ask);
}

/* One hinge line a run, and never without the first move's question.  From the
 * line on the angle is of gravity alone: an axis' own angle, still valid and
 * long at rest, is not taken for it, and an axis too steep does not end it. */
TEST_CASE(the_line_is_taken_once_a_run)
{
    (void)to_ready(1u, 0.0f, 0.0f, 0.0f);
    CHECK(!servo_run_about_line(1u, 90.0f));
    to_question();
    float line = 0.0f;
    CHECK(run_probe_line(&line));
    CHECK_NEAR(line, 90.0f, 0.5f);
    CHECK(strstr(run_probe_info(), "&angle=NODE Y+&") != NULL);
    CHECK(strstr(run_probe_info(), "&line=0.0") != NULL);
    CHECK(!servo_run_about_line(0u, 0.0f));
    CHECK(run_probe_line(&line));
    CHECK_NEAR(line, 90.0f, 0.5f);
    CHECK_EQ(settings_get_int(SET_NOD_AXIS), 0);
    bp_ms(100u);
    servo_run_status(&pb.st);
    const float was = pb.st.angle_deg;
    CHECK(fabsf(was) > 3.0f);
    servo_test_enc_t e = { .valid = true, .exact = true, .deg = 77.0f,
                           .raw = 876u, .still_ms = 1000u };
    e.taken_ms = g_rig.ms;
    e.grav.state = SERVO_GRAV_OK;
    hinge_sim_g(0.0f, bp_raw(PLANE_K_AILERON_L1), 90.0f, e.grav.g);
    servo_screen_encoder(&e);
    servo_run_status(&pb.st);
    CHECK_NEAR(pb.st.angle_deg, was, 0.01);
    e.valid = false;
    servo_screen_encoder(&e);
    servo_run_status(&pb.st);
    CHECK(pb.st.angle);
    CHECK_NEAR(pb.st.angle_deg, was, 0.01);
    /* Gravity that moved is not at rest, whatever the axis says. */
    e.valid = true;
    hinge_sim_g(0.0f, 9.0f, 90.0f, e.grav.g);
    servo_screen_encoder(&e);
    CHECK_EQ(run_probe_still(), 0u);
    e.grav.state = SERVO_GRAV_NONE;     /* the node is silent */
    servo_screen_encoder(&e);
    servo_run_status(&pb.st);
    CHECK(!pb.st.angle);
    CHECK(run_probe_zeroed());
    CHECK(pb_stop());
    CHECK(!run_probe_line(&line));
    e.grav.state = SERVO_GRAV_OK;       /* the line's zero is none of X */
    servo_screen_encoder(&e);
    CHECK(!run_probe_zeroed());
    bp_all_off("STOP at the question");
    CHECK(!run_probe_line(&line));            /* the axis' angle again */
    bp_down();
}

/* The run does not take the line: nothing is written, 904. */
TEST_CASE(a_line_refused_ends_before_a_write)
{
    (void)to_ready(0u, 0.0f, 0.0f, 0.0f);
    const unsigned writes = g_rig.sim.n_writes;
    bp_go();
    for (int i = 0; i < 12000 && pb_driven(); ++i) {
        bp_ms(50u);
        CHECK(!pb.ask);
        run_probe_line_taken();
    }
    CHECK_EQ(pb.b.ended, PLANE_ENDED_MOVE);
    CHECK_EQ(pb_row_now()->code, PLANE_WHY_NO_LINE);
    CHECK_EQ(g_rig.sim.n_writes, writes);
    bp_all_off("no line");
    bp_down();
}

/* What was said of a run that STOP ended is gone; the next one finds the line
 * anew. */
TEST_CASE(a_node_clipped_on_anew_is_found_anew)
{
    bp_servo_t *sv = to_ready(1u, 0.0f, 0.0f, 0.0f);
    for (int i = 0; i < 2; ++i) {
        to_question();
        CHECK_EQ(pb.set_axis, i == 0 ? 1u : 0u);
        CHECK(pb_stop());
        bp_all_off("STOP");
        sv->axis = 0u;
        again();
    }
    CHECK(run_it());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
    bp_down();
}

/* The node any way round on hinges of any height, with a reading's noise: the
 * throws read are the surface's own to 2%, and the servo's ends give the ones
 * asked for; or the run ends before a write.  So does the second run, which
 * knows the direction. */
TEST_CASE(a_node_off_the_line_reads_the_true_throw)
{
    static const float k_up[] = { 0.0f, 30.0f, 45.0f, 55.0f };
    static const float k_off[] = { 3.0f, 5.0f, 10.0f, 15.0f, 25.0f, 26.0f };
    unsigned passed = 0u;
    srand(5);
    for (size_t u = 0u; u < sizeof(k_up) / sizeof(k_up[0]); ++u) {
        for (size_t o = 0u; o < sizeof(k_off) / sizeof(k_off[0]); ++o) {
            const float off = o % 2u == 0u ? k_off[o] : -k_off[o];
            (void)to_ready((uint8_t)(o / 3u), k_up[u], 5.0f, off);
            bp.noise_g = HINGE_NOISE_G;
            for (int n = 0; n < 2; ++n) {
                const unsigned writes = g_rig.sim.n_writes;
                g_end[0] = g_end[1] = 0.0f;
                const bool asked = run_it();
                if (pb.b.ended != (uint8_t)PLANE_ENDED_PASS) {
                    printf("hinge %.0f, node %.0f: ended %u, %u\n",
                           (double)k_up[u], (double)off, pb.b.ended,
                           pb_row_now()->code);
                    CHECK_EQ(pb.b.ended, PLANE_ENDED_MOVE);
                    CHECK_EQ(g_rig.sim.n_writes, writes);
                    break;
                }
                CHECK_EQ(asked, n == 0);
                ++passed;
                const plane_row_t *r = pb_row_now();
                for (unsigned k = 0u; k < 2u; ++k) {
                    const float read = (float)r->throw_ddeg[k] / 10.0f;
                    if (fabsf(read - g_end[k]) > 0.02f * fabsf(g_end[k])) {
                        T_FAIL("hinge %.0f, node %.0f: reads %.1f, is %.2f",
                               (double)k_up[u], (double)off, (double)read,
                               (double)g_end[k]);
                    }
                }
                CHECK_NEAR(g_end[0], -18.0, 0.9);
                CHECK_NEAR(g_end[1], 20.0, 0.9);
                if (n == 0) {
                    again();
                }
            }
            bp.noise_g = 0.0f;
            bp_down();
        }
    }
    printf("throws: %u of 48 runs passed\n", passed);
    CHECK(passed >= 44u);
}

/* A hinge near 60° with the node off it: the search swings one axis of the node
 * under 0.50g, and the angle about the line stays.  No run ends too steep after
 * a write. */
TEST_CASE(no_steep_end_after_a_write)
{
    static const float k[][2] = { { 55.0f, 15.0f }, { 57.0f, 10.0f },
                                  { 58.0f, 5.0f }, { 59.0f, 3.0f },
                                  { 59.0f, -26.0f } };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        for (int chord = -5; chord <= 5; chord += 5) {
            (void)to_ready(0u, k[i][0], (float)chord, k[i][1]);
            const unsigned writes = g_rig.sim.n_writes;
            (void)run_it();
            if (pb.b.ended != (uint8_t)PLANE_ENDED_PASS
                && g_rig.sim.n_writes != writes) {
                T_FAIL("hinge %.0f, node %.0f, chord %d: ended %u, %u",
                       (double)k[i][0], (double)k[i][1], chord, pb.b.ended,
                       pb_row_now()->code);
            }
            if (chord == 0) {
                CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
            }
            bp_down();
        }
    }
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
                                              TR(PB_LAY_LEVEL)) == 0);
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

/* A run that fails after a write: the card names what the servo holds against
 * before and RESTORE, as LIMIT RUN's does, and the next run that passes ends
 * it. */
TEST_CASE(a_failed_run_names_the_values_it_left)
{
    bp_servo_t *sv = to_ready(0u, 0.0f, 0.0f, 0.0f);
    const unsigned writes = g_rig.sim.n_writes;
    bp_go();
    for (int i = 0; i < 12000 && pb_driven(); ++i) {
        bp_ms(50u);
        if (pb.ask) {
            bp_tap(PLANE_C_WAY, (int)PLANE_THROW_UP);
        }
        if (g_rig.sim.n_writes > writes && ra.armed && run_probe_ends_moved()) {
            sv->tilt[0] = 75.0f;        /* written, measured: no angle */
        }
    }
    CHECK_EQ(pb.b.ended, PLANE_ENDED_ERROR);
    CHECK(g_rig.sim.n_writes > writes);
    const servo_run_held_t *h = &pb.res.held;
    CHECK(h->on);
    CHECK(h->was[0] != h->now[0] || h->was[1] != h->now[1]);
    char is[96], want[96];
    CHECK(servo_run_held_text(h, SERVO_RUN_HELD_VALUES, is, sizeof(is)));
    snprintf(want, sizeof(want), "LEFT %u>%u  RIGHT %u>%u",
             (unsigned)h->was[0], (unsigned)h->now[0], (unsigned)h->was[1],
             (unsigned)h->now[1]);
    CHECK_STR_EQ(is, want);
    CHECK(servo_run_held_text(h, SERVO_RUN_HELD_RESTORE, is, sizeof(is)));
    CHECK_STR_EQ(is, "RESTORE IN KST BEFORE A NEW RUN");
    bp_all_off("failed after a write");
    scr->render(&cv, 0);
    sv->tilt[0] = 0.0f;
    again();
    (void)run_it();
    CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
    CHECK(!pb.res.held.on);
    CHECK(!servo_run_held_text(&pb.res.held, SERVO_RUN_HELD_RESTORE, is,
                               sizeof(is)));
    bp_down();
}

/* A surface so far off level that the run's way would take it near upright: the
 * hinge is level, and the first move ends the run before a write, as too steep
 * and not as a node that did not move.  More than 60° off, READY says so. */
TEST_CASE(a_surface_near_upright_ends_before_a_write)
{
    for (int chord = -55; chord <= 55; chord += 110) {
        (void)to_ready(0u, 0.0f, (float)chord, 0.0f);
        const unsigned writes = g_rig.sim.n_writes;
        CHECK(!run_it());
        CHECK_EQ(pb.b.ended, PLANE_ENDED_MOVE);
        CHECK_EQ(pb_row_now()->code, PLANE_WHY_HINGE_STEEP);
        CHECK_EQ(g_rig.sim.n_writes, writes);
        bp_all_off("near upright");
        bp_down();
    }
    (void)to_ready(0u, 0.0f, 62.0f, 0.0f);
    bp_clip(PLANE_K_AILERON_L1);
    bp_ms(3000u);
    CHECK(!pb_ready());
    bp_down();
    (void)to_ready(0u, 0.0f, 89.0f, 0.0f);      /* no direction at all */
    bp_clip(PLANE_K_AILERON_L1);
    bp_ms(3000u);
    CHECK(!pb_ready());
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
    RUN(the_line_is_taken_once_a_run);
    RUN(a_line_refused_ends_before_a_write);
    RUN(a_node_clipped_on_anew_is_found_anew);
    RUN(a_node_askew_ends_before_a_write);
    RUN(a_hinge_too_steep_keeps_the_hold_back);
    RUN(a_hinge_that_turns_too_steep_is_named);
    RUN(a_failed_run_names_the_values_it_left);
    RUN(a_surface_near_upright_ends_before_a_write);
    RUN(a_node_off_the_line_reads_the_true_throw);
    RUN(no_steep_end_after_a_write);
    RUN(a_silent_node_is_not_a_steep_hinge);
    return test_summary("plane_batch_axis");
}
