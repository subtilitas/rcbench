/**
 * @file test_servo_node_line.c
 * @brief The angle about a hinge line from the angle node's gravity
 *        (servo_node_line.h): its rest, its mean, its zero and its sign.
 *
 * The failures this is about: a move taken for a rest, readings of two rests
 * in one mean, and an angle on where the node has none.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"
#include "hinge_sim.h"
#include "servo_node_line.h"

static servo_node_line_t l;

/* A reading 20ms after the last one: the hinge level, the node turned off it. */
static servo_test_enc_t read_at(float chord, float node)
{
    servo_test_enc_t e = { .taken_ms = l.at_ms + 20u, .still_ms = 7777u };
    e.grav.state = SERVO_GRAV_OK;
    e.grav.n = 1u;
    hinge_sim_g(0.0f, chord, node, e.grav.g);
    servo_line_reading(&l, &e);
    return e;
}

/* n readings at rest. */
static servo_test_enc_t rest(float chord, float node, int n)
{
    servo_test_enc_t e = { 0 };
    for (int i = 0; i < n; ++i) {
        e = read_at(chord, node);
    }
    return e;
}

static void fresh(void)
{
    memset(&l, 0, sizeof(l));
    l.at_ms = 0xFFFFFF00u;              /* the clock wraps within a rest */
}

TEST_CASE(a_rest_counts_from_its_first_reading)
{
    fresh();
    CHECK_EQ(servo_line_still_ms(&l), 0u);
    CHECK_EQ(servo_line_mean(&l).state, SERVO_GRAV_NONE);
    (void)rest(5.0f, 0.0f, 1);
    CHECK_EQ(servo_line_still_ms(&l), 0u);
    CHECK_EQ(servo_line_mean(&l).n, 1u);
    (void)rest(5.0f, 0.0f, 25);
    CHECK_EQ(servo_line_still_ms(&l), 500u);
    CHECK_EQ(servo_line_mean(&l).n, SERVO_LINE_MEAN_N);
    (void)rest(5.4f, 0.0f, 1);          /* within 0.5° */
    CHECK_EQ(servo_line_still_ms(&l), 520u);
    (void)rest(5.6f, 0.0f, 1);
    CHECK_EQ(servo_line_still_ms(&l), 0u);
    /* A reading lost between two: the angle between is not known. */
    (void)rest(5.6f, 0.0f, 10);
    CHECK_EQ(servo_line_still_ms(&l), 200u);
    servo_test_enc_t e = { .gap = true, .taken_ms = l.at_ms + 20u };
    e.grav = l.now;
    servo_line_reading(&l, &e);
    CHECK_EQ(servo_line_still_ms(&l), 0u);
    CHECK_EQ(servo_line_mean(&l).n, 1u);
    /* No gravity, no rest: silent or upright. */
    (void)rest(5.6f, 0.0f, 10);
    e.gap = false;
    e.grav.state = SERVO_GRAV_UPRIGHT;
    servo_line_reading(&l, &e);
    CHECK_EQ(servo_line_still_ms(&l), 0u);
    CHECK_EQ(servo_line_mean(&l).state, SERVO_GRAV_UPRIGHT);
    fresh();
    (void)rest(0.0f, 0.0f, 4000);
    CHECK_EQ(servo_line_still_ms(&l), 60000u);
}

TEST_CASE(the_mean_is_of_this_rest_alone)
{
    fresh();
    (void)rest(0.0f, 0.0f, 40);
    (void)rest(10.0f, 0.0f, 3);
    servo_grav_t m = servo_line_mean(&l);
    CHECK_NEAR(m.g[1], sinf(10.0f * 0.0174533f), 0.0001f);
    CHECK_EQ(m.n, 1u);
    for (int i = 0; i < 16; ++i) {      /* 9.9° and 10.1° in turn */
        (void)read_at(i % 2 == 0 ? 9.9f : 10.1f, 0.0f);
    }
    m = servo_line_mean(&l);
    CHECK_EQ(m.n, SERVO_LINE_MEAN_N);
    CHECK_NEAR(m.g[1], sinf(10.0f * 0.0174533f), 0.0001f);
}

/* From the zero, with the sign, the short way round for a node upside down. */
TEST_CASE(the_angle_is_about_the_line_from_its_zero)
{
    for (int neg = 0; neg < 2; ++neg) {
        for (int up = 0; up <= 180; up += 180) {
            fresh();
            float zero[3];
            servo_test_enc_t e, out;
            hinge_sim_g(0.0f, (float)up - 3.0f, 26.0f, zero);
            CHECK(servo_line_set(&l, -26.0f, zero, neg == 1));
            CHECK_EQ(l.gen, 1u);
            e = rest((float)up + 9.0f, 26.0f, 30);
            servo_line_enc(&l, &e, &out);
            CHECK(out.valid && out.exact);
            CHECK_NEAR(out.deg, neg == 1 ? -12.0f : 12.0f, 0.01f);
            CHECK_EQ(out.still_ms, 580u);   /* its own, not the axis' */
            CHECK_EQ(out.taken_ms, e.taken_ms);
            e.grav.state = SERVO_GRAV_NONE;
            servo_line_reading(&l, &e);
            servo_line_enc(&l, &e, &out);
            CHECK(!out.valid);
            servo_line_clear(&l);
            CHECK(!l.on);
            CHECK_EQ(l.gen, 2u);
            servo_line_clear(&l);
            CHECK_EQ(l.gen, 2u);
        }
    }
    /* A zero with no angle about the line changes nothing. */
    float steep[3];
    fresh();
    hinge_sim_g(70.0f, 0.0f, 0.0f, steep);
    CHECK(!servo_line_set(&l, 0.0f, steep, false));
    CHECK(!l.on && l.gen == 0u);
}

int main(void)
{
    RUN(a_rest_counts_from_its_first_reading);
    RUN(the_mean_is_of_this_rest_alone);
    RUN(the_angle_is_about_the_line_from_its_zero);
    return test_summary("servo_node_line");
}
