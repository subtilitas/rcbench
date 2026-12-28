/**
 * @file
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

#define SHARES 4u
#include "suite_share.h"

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
            CHECK(r->line);
            CHECK(r->line_ddeg > -300 && r->line_ddeg < 300);
            CHECK_EQ(r->way, 1u + (unsigned)PLANE_THROW_DOWN);
            CHECK(!r->own);
            CHECK(r->free_ma[0] > 0u && r->free_ma[1] > 0u);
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

/* The row ANGLE of READY; NULL without one. */
static const pb_check_t *angle_row(void)
{
    for (unsigned i = 0u; i < pb.rows; ++i) {
        if (strcmp(pb.row[i].label, TR(RDY_ANGLE)) == 0) {
            return &pb.row[i];
        }
    }
    return NULL;
}

/* READY takes its zero from the angle node alone.  The person's source is the
 * AS5600, whose last reading is held as the page lends the node, or the node
 * on its other axis.  Until the node reads, the row says that no angle is
 * there and the hold is not taken; then the surface at rest reads 0. */
TEST_CASE(the_zero_of_ready_is_none_of_the_source_before)
{
    for (int from = 0; from < 2; ++from) {
        (void)to_ready(0u, 0.0f, 0.0f, 0.0f);
        bp_clip(PLANE_K_AILERON_L1);
        bp.node_ok = false;             /* not a reading of it yet */
        pb_drop_cfg();
        for (int i = 0; i < 500 && servo_run_own(); ++i) {
            bp_ms(1u);
        }
        CHECK(!servo_run_own());
        CHECK_EQ(settings_get_int(SET_ANGLE_SOURCE), SERVO_ANGLE_AS5600);
        settings_set(SET_ENC_EN, 1.0f);
        if (from == 1) {
            settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_NODE);
            settings_set(SET_NOD_AXIS, 1.0f);
            servo_screen_set_node_axis(1u, false);
        }
        for (int i = 0; i < 500 && !pb.set; ++i) {
            const servo_test_enc_t e = {
                .valid = true, .raw = 2032u, .deg = 178.6f,
                .exact = from == 1, .taken_ms = g_rig.ms,
            };
            servo_screen_encoder(&e);
            float held = 0.0f;
            CHECK(servo_screen_log_angle(&held));
            bp_ms(1u);
        }
        CHECK(pb.set);
        const pb_check_t *r = angle_row();
        CHECK(r != NULL && r->bad);
        CHECK(r != NULL && strcmp(r->why, TR(RA_NO_ANGLE)) == 0);
        CHECK(!pb_ready());
        CHECK(!run_probe_zeroed());
        bp.node_ok = true;
        CHECK(bp_ready());
        r = angle_row();
        CHECK(r != NULL && !r->bad);
        CHECK(pb.st.angle);
        CHECK_NEAR(pb.st.angle_deg, 0.0, 0.2);
        bp_down();
        settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_AS5600);
        settings_set(SET_ENC_EN, 0.0f);
        settings_set(SET_NOD_AXIS, 0.0f);
        servo_screen_set_node_axis(0u, false);
    }
}

/* ANGLE counts from where the node stood as this READY opened: not from
 * level, and not from the zero of the surface before, whatever source and
 * axis a person has set. */
TEST_CASE(the_angle_of_ready_says_what_it_counts_from)
{
    for (int own = 0; own < 2; ++own) {
        bp_servo_t *s = to_ready(0u, 0.0f, 5.0f, 0.0f);
        settings_set(SET_ANGLE_SOURCE,
                     (float)(own != 0 ? SERVO_ANGLE_NODE
                                      : SERVO_ANGLE_AS5600));
        pb_drop_cfg();
        bp_clip(PLANE_K_AILERON_L1);
        CHECK(bp_ready());
        const pb_check_t *r = angle_row();
        CHECK(r != NULL && strcmp(r->value, "0.0° FROM START") == 0);
        s->tilt[1] = 4.0f;              /* moved by hand, 1° */
        bp_ms(500u);
        r = angle_row();
        CHECK(r != NULL && (strcmp(r->value, "-1.0° FROM START") == 0
                            || strcmp(r->value, "1.0° FROM START") == 0));
        s->tilt[1] = 24.0f;
        bp_ms(500u);
        r = angle_row();
        CHECK(r != NULL && strstr(r->value, "19° FROM START") != NULL);
        /* The next position's page: from its own first reading, after a run
         * and after none. */
        if (own != 0) {
            s->tilt[1] = 5.0f;
            CHECK(run_it());
            CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
            bp_tap(PLANE_C_GO_ON, 0);
        } else {
            bp_tap(PLANE_C_SKIP, 0);
        }
        CHECK_EQ(pb.b.step, PLANE_STEP_READY);
        CHECK(bp_ready());
        r = angle_row();
        CHECK(r != NULL && strcmp(r->value, "0.0° FROM START") == 0);
        bp_down();
        settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_AS5600);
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
    static const float room[2] = { -80.0f, 80.0f };
    CHECK(!servo_run_about_line(1u, 90.0f, room));
    to_question();
    float line = 0.0f;
    CHECK(run_probe_line(&line));
    CHECK_NEAR(line, 90.0f, 0.5f);
    CHECK(strstr(run_probe_info(), "&angle=NODE Y+&") != NULL);
    CHECK(strstr(run_probe_info(), "&line=0.0") != NULL);
    CHECK(!servo_run_about_line(0u, 0.0f, room));
    CHECK(run_probe_line(&line));
    CHECK_NEAR(line, 90.0f, 0.5f);
    CHECK_EQ(settings_get_int(SET_NOD_AXIS), 0);
    run_probe_line_again(false);        /* RUDDER AUTO outside a batch */
    CHECK(!servo_run_about_line(1u, 90.0f, room));
    run_probe_line_again(true);
    CHECK(servo_run_about_line(1u, line, room));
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

/* The first aileron's pair as if a run had learned it: the angle falls when the
 * surface goes up, or not.  The servo turns the angle up with the pulse. */
static void known(bool neg)
{
    const plane_learned_t l = {
        .known = true, .axis = 0u, .neg = neg,
        .at_1000us = neg ? PLANE_THROW_UP : PLANE_THROW_DOWN,
    };
    CHECK_EQ(plane_set_learned(plane_ctl_edit(), PLANE_K_AILERON_L1, &l),
             PLANE_OK);
    pb_drop_cfg();
    bp_ms(300u);
}

/* With the pair known the run takes the line and goes on in one step.  Its
 * first move has the pair's sign, and no other angle is on show: the axis' own,
 * 15° off and with another zero, is not, in the frame before the next
 * reading. */
TEST_CASE(the_first_move_has_the_sign_of_the_angle)
{
    for (int neg = 0; neg < 2; ++neg) {
        float line = 0.0f;
        (void)to_ready(0u, 0.0f, 15.0f, 0.0f);
        known(neg == 1);
        bp_go();
        for (int i = 0; i < 300000 && pb_driven() && !run_probe_line(&line);
             ++i) {
            bp_ms(1u);
        }
        CHECK(run_probe_line(&line));
        CHECK(!pb.ask);
        servo_run_status(&pb.st);
        CHECK(!pb.st.angle);
        const float went = run_probe_first_move();
        CHECK(fabsf(went) > 3.0f);
        CHECK_EQ(went < 0.0f, neg == 1);
        CHECK(pb_stop());
        bp_down();
    }
}

/* The first aileron's servo as a run with a RESERVE left it: its pulse range,
 * its two end points and REVERSION. */
static void held_from(uint8_t reserve_pct, uint16_t left, uint16_t right,
                      bool rev)
{
    kst_image_t img;
    uint16_t p[2], raw;
    uint8_t *reg = bp.at[bp_port] == PLANE_K_AILERON_L1
                       ? g_rig.sim.reg : bp.servo[PLANE_K_AILERON_L1].reg;
    memcpy(img.r, reg, sizeof(img.r));
    servo_rauto_kst_pulses(reserve_pct, 15000u, p);
    CHECK(kst_field_raw_from_display(KST_F_PULSE_LOWER, p[0], &raw));
    CHECK(kst_field_set(&img, KST_F_PULSE_LOWER, raw));
    CHECK(kst_field_raw_from_display(KST_F_PULSE_UPPER, p[1], &raw));
    CHECK(kst_field_set(&img, KST_F_PULSE_UPPER, raw));
    CHECK(kst_field_set(&img, KST_F_LEFT_ANGLE, left));
    CHECK(kst_field_set(&img, KST_F_RIGHT_ANGLE, right));
    CHECK(kst_field_set(&img, KST_F_REVERSION, rev ? 1u : 0u));
    memcpy(reg, img.r, sizeof(img.r));
}

/* The servo holds the wide pulse range of a run with RESERVE and end points of
 * 150, this run writes the range of RESERVE 0: its first move is small, and the
 * new range takes the surface further than the first move's rate tells.  Off
 * level by so much that this is too near upright, the run ends once the servo
 * is read, 907 and nothing written; at 50° it passes. */
TEST_CASE(a_new_pulse_range_is_held_against_upright_before_a_write)
{
    static const float k_chord[] = { 50.0f, 52.0f, 54.0f, -50.0f, -52.0f,
                                     -54.0f };
    static const uint8_t k_reserve[] = { 20u, 50u };
    for (size_t r = 0u; r < 2u; ++r) {
        for (size_t c = 0u; c < sizeof(k_chord) / sizeof(k_chord[0]); ++c) {
            for (int neg = 0; neg < 2; ++neg) {
                (void)to_ready(0u, 0.0f, k_chord[c], 0.0f);
                settings_set(SET_NOD_SIGN, (float)neg);
                servo_screen_set_node_axis(0u, neg == 1);
                held_from(k_reserve[r], 150u, 150u, false);
                const unsigned writes = g_rig.sim.n_writes;
                CHECK(run_it());
                const bool ends = fabsf(k_chord[c]) > 51.0f;
                const plane_row_t *w = pb_row_now();
                if (pb.b.ended != (ends ? PLANE_ENDED_MOVE : PLANE_ENDED_PASS)
                    || (ends && (g_rig.sim.n_writes != writes
                                 || w->code != PLANE_WHY_HINGE_STEEP))) {
                    T_FAIL("reserve %u, chord %.0f: ended %u, %u, %u writes",
                           k_reserve[r], (double)k_chord[c], pb.b.ended,
                           w->code, g_rig.sim.n_writes - writes);
                }
                if (ends) {
                    CHECK(!pb.res.held.on);
                    bp_all_off("too steep in the new range");
                }
                bp_down();
                settings_set(SET_NOD_SIGN, 0.0f);
                servo_screen_set_node_axis(0u, false);
            }
        }
    }
}

/* The two end points differ: 14° up at 2000us and 36° down at 1000us, on a
 * servo set to REVERSION with the two registers the other way round.  Only the
 * side that comes too near upright ends the run, whichever sign the pair has. */
TEST_CASE(each_side_is_held_against_upright_on_its_own)
{
    for (int i = 0; i < 8; ++i) {
        const bool near_up = (i & 1) != 0, neg = (i & 2) != 0;
        const bool rev = (i & 4) != 0;
        if (rev && !near_up) {
            continue;   /* either register can be the upper one's */
        }
        (void)to_ready(0u, 0.0f, near_up ? -52.0f : 52.0f, 0.0f);
        known(neg);
        held_from(20u, rev ? 60u : 150u, rev ? 150u : 60u, rev);
        const unsigned writes = g_rig.sim.n_writes;
        CHECK(!run_it());
        if (near_up) {
            CHECK_EQ(pb.b.ended, PLANE_ENDED_MOVE);
            CHECK_EQ(pb_row_now()->code, PLANE_WHY_HINGE_STEEP);
            CHECK_EQ(g_rig.sim.n_writes, writes);
        } else {
            CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
        }
        bp_down();
    }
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
    unsigned passed = 0u, runs = 0u, n_pos = 0u;
    for (size_t u = 0u; u < sizeof(k_up) / sizeof(k_up[0]); ++u) {
        for (size_t o = 0u; o < sizeof(k_off) / sizeof(k_off[0]); ++o) {
            const float off = o % 2u == 0u ? k_off[o] : -k_off[o];
            if (!share_mine(n_pos++)) {
                continue;
            }
            hinge_noise_seed(5u + n_pos);   /* the same in any share */
            runs += 2u;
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
    printf("throws: %u of %u runs passed\n", passed, runs);
    CHECK_EQ(runs, 48u / SHARES);
    CHECK(passed >= 44u / SHARES);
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
/* servo_screen_int.h's: whether the run has read the servo yet.  The header's
 * short names are this file's own ones. */
bool lim_seam_found(uint16_t value[2]);

/* GO, and the hinge upright once the run has written: it fails after it. */
static void fail_after_a_write(bp_servo_t *sv)
{
    const unsigned writes = g_rig.sim.n_writes;
    bp_go();
    for (int i = 0; i < 12000 && pb_driven(); ++i) {
        bp_ms(50u);
        if (pb.ask) {
            bp_tap(pb.asked.kind == SERVO_ASK_MOVE ? PLANE_C_WAY
                                                 : PLANE_C_TAKE, 0);
        }
        if (g_rig.sim.n_writes > writes && ra.armed && run_probe_ends_moved()) {
            sv->tilt[0] = 75.0f;        /* written, measured: no angle */
        }
    }
    CHECK_EQ(pb.b.ended, PLANE_ENDED_ERROR);
    CHECK(g_rig.sim.n_writes > writes);
    sv->tilt[0] = 0.0f;
}

/* GO, and STOP as soon as the run has read the servo: nothing written. */
static void stop_after_the_read(void)
{
    const unsigned writes = g_rig.sim.n_writes;
    uint16_t v[2];
    bool anew = false;              /* the last run's read is gone */
    bp_go();
    for (int i = 0; i < 5000 && pb_driven()
                    && !(anew && lim_seam_found(v)); ++i) {
        anew = anew || !lim_seam_found(v);
        bp_ms(20u);
        if (pb.ask) {
            bp_tap(pb.asked.kind == SERVO_ASK_MOVE ? PLANE_C_WAY
                                                 : PLANE_C_TAKE, 0);
        }
    }
    CHECK(anew && lim_seam_found(v));
    CHECK(pb_stop());
    CHECK(bp_run_out());
    CHECK(pb.res.read);
    CHECK_EQ(g_rig.sim.n_writes, writes);
    bp_ms(500u);
}

/* The two end points of the servo that runs, set by hand. */
static void set_ends(uint16_t left, uint16_t right)
{
    kst_image_t img;
    uint8_t *reg = bp.at[bp_port] == PLANE_K_AILERON_L1
                       ? g_rig.sim.reg : bp.servo[PLANE_K_AILERON_L1].reg;
    memcpy(img.r, reg, sizeof(img.r));
    CHECK(kst_field_set(&img, KST_F_LEFT_ANGLE, left));
    CHECK(kst_field_set(&img, KST_F_RIGHT_ANGLE, right));
    memcpy(reg, img.r, sizeof(img.r));
}

static void failed_from(uint16_t from)
{
    bp_servo_t *sv = to_ready(0u, 0.0f, 0.0f, 0.0f);
    if (from != 0u) {
        held_from(10u, from, from, false);
    }
    fail_after_a_write(sv);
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
    /* Kept on the card, and by a repeat that is stopped before it wrote. */
    static plane_batch_data_t d;
    CHECK(pb.res.read);
    CHECK_EQ(pb.res.found[0], h->was[0]);
    CHECK(bp_batch(1u, &d));
    const plane_row_t *r = &d.row[PLANE_K_AILERON_L1];
    CHECK_EQ(r->restore[0], h->was[0]);
    CHECK_EQ(r->restore[1], h->was[1]);
    CHECK(r->restore[0] != 0u);
    const uint16_t was[2] = { h->was[0], h->was[1] };
    if (from != 0u) {
        /* More travel than before the run: they are not back in the servo. */
        CHECK(h->now[0] >= was[0] && h->now[1] >= was[1]);
    }
    again();
    stop_after_the_read();
    CHECK(bp_batch(1u, &d));
    CHECK_EQ(r->state, PLANE_OPEN);
    CHECK_EQ(r->restore[0], was[0]);
    CHECK_EQ(r->restore[1], was[1]);
    /* One of the two is back, the other is not. */
    for (int side = 0; side < 2; ++side) {
        const uint16_t off = from == 0u ? 143u : 67u;
        set_ends(side == 0 ? off : was[0], side == 1 ? off : was[1]);
        again();
        stop_after_the_read();
        CHECK_EQ(pb_row_now()->restore[0], was[0]);
        CHECK_EQ(pb_row_now()->restore[1], was[1]);
    }
    if (from != 0u) {
        set_ends(67u, 65u);
        /* A second failure keeps the values of before the first. */
        again();
        fail_after_a_write(sv);
        CHECK(pb.res.held.on);
        CHECK(pb.res.found[0] != was[0]);
        CHECK_EQ(pb_row_now()->restore[0], was[0]);
        CHECK_EQ(pb_row_now()->restore[1], was[1]);
    }
    CHECK(!pb_put_back());
    again();
    (void)run_it();
    CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
    bp_ms(500u);
    CHECK(bp_batch(1u, &d));
    CHECK_EQ(r->restore[0], 0u);
    CHECK_EQ(r->restore[1], 0u);
    CHECK(!pb.res.held.on);
    CHECK(!servo_run_held_text(&pb.res.held, SERVO_RUN_HELD_RESTORE, is,
                               sizeof(is)));
    bp_down();
}

TEST_CASE(a_failed_run_names_the_values_it_left)
{
    failed_from(0u);
}

/* The same where the run gave the servo more travel than it had. */
TEST_CASE(more_travel_than_before_is_no_restore)
{
    failed_from(60u);
}

/** @brief A step of a session with the programmer to its end, 20s at most. */
static void prog_step(void)
{
    kst_panel_run_t r = KST_PANEL_RUN_BUSY;
    for (int i = 0; i < 1000 && r == KST_PANEL_RUN_BUSY; ++i) {
        bp_ms(20u);
        r = kst_panel_run_poll();
    }
    CHECK_EQ(r, KST_PANEL_RUN_OK);
}

/* The values written back in a session of the servo's page: the batch's row
 * learns it, at once and after a restart of the panel in between. */
TEST_CASE(a_row_learns_of_a_restore_after_a_restart)
{
    static uint8_t mem[2][SERVO_ORIG_BYTES];
    static plane_batch_data_t d;
    for (int boot = 0; boot < 2; ++boot) {
        bp_servo_t *sv = to_ready(0u, 0.0f, 0.0f, 0.0f);
        memset(mem, 0, sizeof(mem));
        servo_orig_keep_start(mem, NULL, 0u);
        const uint16_t was[2] = { servo(KST_F_LEFT_ANGLE),
                                  servo(KST_F_RIGHT_ANGLE) };
        kst_image_t img;
        int32_t lo = 0, hi = 0;
        memcpy(img.r, g_rig.sim.reg, sizeof(img.r));
        CHECK(kst_field_display(KST_F_PULSE_LOWER,
                                kst_field_get(&img, KST_F_PULSE_LOWER), &lo));
        CHECK(kst_field_display(KST_F_PULSE_UPPER,
                                kst_field_get(&img, KST_F_PULSE_UPPER), &hi));
        fail_after_a_write(sv);
        bp_all_off("failed after a write");
        CHECK(!pb_put_back());
        const plane_row_t *r = pb_row_now();
        CHECK_EQ(r->restore[0], was[0]);
        CHECK_EQ(r->restore[1], was[1]);
        if (boot != 0) {
            servo_orig_keep_start(mem, NULL, 0u);
        }
        CHECK(!servo_run_put_back(r->servo, was));
        kst_panel_run_begin();
        CHECK_EQ(kst_panel_run_connect(true, 5000u, 1000u), KST_PROG_MSG_NONE);
        prog_step();
        bp_ms(100u);
        /* RESTORE.  The batch's label is not at hand on the page: the
         * record is picked from the list. */
        servo_orig_list_t l;
        memset(&l, 0, sizeof(l));
        (void)servo_orig_get(&l, mem[0], SERVO_ORIG_BYTES);
        (void)servo_orig_get(&l, mem[1], SERVO_ORIG_BYTES);
        CHECK_EQ(l.n, 1u);
        CHECK_EQ(servo_orig_keep_count(true), 1u);
        CHECK(servo_orig_keep_pick(l.rec[0].no));
        if (servo(KST_F_LEFT_ANGLE) != was[0]
            || servo(KST_F_RIGHT_ANGLE) != was[1]) {
            CHECK_EQ(kst_panel_run_write(was[0], was[1]), KST_PROG_MSG_NONE);
            prog_step();
            bp_ms(100u);
        }
        CHECK_EQ(kst_panel_run_pulses((uint16_t)lo, (uint16_t)hi),
                 KST_PROG_MSG_NONE);
        prog_step();
        bp_ms(100u);
        CHECK_EQ(kst_panel_run_leave(), KST_PROG_MSG_NONE);
        prog_step();
        kst_panel_run_end();
        if (boot != 0) {
            servo_orig_keep_start(mem, NULL, 0u);
        }
        bp_ms(1000u);
        CHECK_EQ(pb_row_now()->restore[0], 0u);
        CHECK_EQ(pb_row_now()->restore[1], 0u);
        CHECK(bp_batch(1u, &d));
        CHECK_EQ(d.row[PLANE_K_AILERON_L1].restore[0], 0u);
        bp_down();
    }
}

/* The left servo fails after a write, the right one of the same model then
 * passes: its values, the ones the left one had before, are not the left
 * one's.  With the same settings (set 0) and with another dead band (1). */
TEST_CASE(another_servos_pass_leaves_the_restore_owed)
{
    static uint8_t mem[2][SERVO_ORIG_BYTES];
    static plane_batch_data_t d;
    for (int set = 0; set < 2; ++set) {
        bp_servo_t *sv = to_ready(0u, 0.0f, 0.0f, 0.0f);
        memset(mem, 0, sizeof(mem));
        servo_orig_keep_start(mem, NULL, 0u);
        const uint16_t was[2] = { servo(KST_F_LEFT_ANGLE),
                                  servo(KST_F_RIGHT_ANGLE) };
        if (set == 1) {
            kst_image_t img;
            uint8_t *reg = bp.servo[PLANE_K_AILERON_R1].reg;
            memcpy(img.r, reg, sizeof(img.r));
            CHECK(kst_field_set(&img, KST_F_DEAD_BAND,
                                (uint16_t)(kst_field_get(&img, KST_F_DEAD_BAND)
                                           + 1u)));
            memcpy(reg, img.r, sizeof(img.r));
        }
        fail_after_a_write(sv);
        bp_ms(500u);
        CHECK_EQ(pb_row_now()->restore[0], was[0]);
        bp_tap(PLANE_C_GO_ON, 0);
        CHECK_EQ(pb.b.key, PLANE_K_AILERON_R1);
        if (pb.b.step == PLANE_STEP_CENTER) {
            bp_clip(PLANE_K_NONE);
            bp_center();
        }
        (void)run_it();
        CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
        CHECK_EQ(pb.res.found[0], was[0]);  /* it held the left one's */
        CHECK_EQ(pb.res.found[1], was[1]);
        bp_ms(500u);
        for (int boot = 0; boot < 2; ++boot) {
            CHECK(!pb_put_back());
            CHECK(!servo_run_put_back("KST_X10-0000A", was));
            CHECK(bp_batch(1u, &d));
            CHECK_EQ(d.row[PLANE_K_AILERON_L1].restore[0], was[0]);
            CHECK_EQ(d.row[PLANE_K_AILERON_L1].restore[1], was[1]);
            CHECK_EQ(d.row[PLANE_K_AILERON_R1].restore[0], 0u);
            servo_orig_keep_start(mem, NULL, 0u);
        }
        bp_down();
    }
}

/* A servo that went to another position before the next save takes its values
 * along. */
TEST_CASE(the_values_to_restore_go_with_the_servo)
{
    bp_servo_t *sv = to_ready(0u, 0.0f, 0.0f, 0.0f);
    fail_after_a_write(sv);
    bp_ms(500u);
    const plane_row_t was = *pb_row_now();
    CHECK(was.restore[0] != 0u);
    plane_t *p = plane_ctl_edit();
    const plane_batch_data_t *d = plane_ctl_batch();
    char other[SERVO_ID_SIZE];
    memcpy(other, p->pos[PLANE_K_AILERON_R1].servo, sizeof(other));
    CHECK_EQ(plane_set_servo(p, PLANE_K_AILERON_L1, "", NULL), PLANE_OK);
    CHECK_EQ(plane_set_servo(p, PLANE_K_AILERON_R1, "", NULL), PLANE_OK);
    CHECK_EQ(plane_set_servo(p, PLANE_K_AILERON_R1, was.servo, NULL),
             PLANE_OK);
    CHECK_EQ(plane_set_servo(p, PLANE_K_AILERON_L1, other, NULL), PLANE_OK);
    pb_owe_save();
    const plane_row_t *r = &d->row[PLANE_K_AILERON_R1];
    CHECK_STR_EQ(r->servo, was.servo);
    CHECK_EQ(r->restore[0], was.restore[0]);
    CHECK_EQ(r->restore[1], was.restore[1]);
    CHECK_EQ(r->maker, was.maker);
    CHECK_EQ(r->code, 0u);                  /* no result with it */
    CHECK_STR_EQ(d->row[PLANE_K_AILERON_L1].servo, other);
    CHECK_EQ(d->row[PLANE_K_AILERON_L1].restore[0], 0u);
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

int main(int argc, char **argv)
{
    share_init(argc, argv);
    RUN_IN(2u, the_first_run_finds_the_axis);
    RUN_IN(0u, the_zero_of_ready_is_none_of_the_source_before);
    RUN_IN(3u, the_angle_of_ready_says_what_it_counts_from);
    RUN_IN(3u, the_zero_waits_for_the_axis_that_moves);
    RUN_IN(0u, the_line_is_taken_once_a_run);
    RUN_IN(0u, the_first_move_has_the_sign_of_the_angle);
    RUN_IN(1u, a_new_pulse_range_is_held_against_upright_before_a_write);
    RUN_IN(1u, each_side_is_held_against_upright_on_its_own);
    RUN_IN(0u, a_line_refused_ends_before_a_write);
    RUN_IN(2u, a_node_clipped_on_anew_is_found_anew);
    RUN_IN(3u, a_node_askew_ends_before_a_write);
    RUN_IN(2u, a_hinge_too_steep_keeps_the_hold_back);
    RUN_IN(1u, a_hinge_that_turns_too_steep_is_named);
    RUN_IN(3u, a_failed_run_names_the_values_it_left);
    RUN_IN(3u, more_travel_than_before_is_no_restore);
    RUN_IN(3u, a_row_learns_of_a_restore_after_a_restart);
    RUN_IN(3u, another_servos_pass_leaves_the_restore_owed);
    RUN_IN(2u, the_values_to_restore_go_with_the_servo);
    RUN_IN(3u, a_surface_near_upright_ends_before_a_write);
    RUN(a_node_off_the_line_reads_the_true_throw);  /* its positions dealt out */
    RUN_IN(0u, no_steep_end_after_a_write);
    RUN_IN(0u, a_silent_node_is_not_a_steep_hinge);
    return test_summary("plane_batch_axis");
}
