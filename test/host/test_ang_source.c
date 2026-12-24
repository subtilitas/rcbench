/*
 * ANGLE SOURCE NODE on the panel's side of the link (ang_node.h): every
 * frame of the angle node goes to the node's own IMU model, whose reading
 * the frame task hands to the servo runs as the IMU's.
 *
 * The failures this is about: a model that reads the node's angles other
 * than the BWT901CL's model reads the same angles (filter, still time,
 * rate, stale time), an axis swapped, a yaw that is not 0.0, a zero that
 * differs from SETUP's zero or outlives its node, a stale stretch no run
 * learns of, NODE FILTER out of range, and a filter that carries an old
 * node's angle into a new link.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdint.h>
#include <string.h>

#include "hinge.h"
#include "greatest.h"

#include "ang_rig.h"
#include "imu_sensor.h"

static agr_t g;

static ang_reading_t reading(void)
{
    ang_reading_t r;
    ang_node_reading(&g.c, &r);
    return r;
}

static bool near(float a, float b)
{
    return fabsf(a - b) < 0.0005f;
}

/* A frame goes into the model: X as roll, Y as pitch, yaw 0.0; the angle
 * each axis hands to a run is the node's, signed as asked; on the 1.85, the
 * 1.69 and on a node in use on the discontinued C6-1.47 alike. */
TEST_CASE(a_frame_is_the_models_reading_x_as_roll_y_as_pitch)
{
    static const uint8_t k_boards[] = { RCNODE_BOARD_WS185,
                                        RCNODE_BOARD_WS169,
                                        RCNODE_BOARD_C6147 };
    for (size_t b = 0; b < sizeof k_boards; ++b) {
        agr_up(&g, k_boards[b], 1u);
        CHECK(!reading().r.valid);
        agr_frame(&g, 1234, -567, 0u);
        const ang_reading_t r = reading();
        CHECK(r.r.valid);
        CHECK_EQ(r.r.taken_ms, g.now);
        CHECK(near(r.r.angle[0], 12.34f));
        CHECK(near(r.r.angle[1], -5.67f));
        CHECK(near(r.r.angle[2], 0.0f));
        servo_angle_in_t in;
        memset(&in, 0, sizeof in);
        CHECK(imu_handout_angle(&r.r, IMU_AXIS_X, false, &in));
        CHECK(near(in.deg, 12.34f));
        CHECK(imu_handout_angle(&r.r, IMU_AXIS_Y, true, &in));
        CHECK(near(in.deg, 5.67f));
        CHECK_EQ(in.taken_ms, g.now);
    }
}

/* The same angles at the same times read the same on the node's model and
 * on a model fed as the BWT901CL's other sensors are (imu_feed_angles()):
 * filtered angle, still time, rate and age. */
TEST_CASE(the_node_reads_as_the_imus_model_reads_the_same_angles)
{
    agr_up(&g, RCNODE_BOARD_WS185, 4u);
    /* The same model as it stands before the first frame: its rate window
     * runs from the same point. */
    imu_t m;
    imu_init(&m);
    imu_set_filter(&m, 4);
    m.rate_from_ms = g.c.m.rate_from_ms;
    for (int i = 0; i < 150; ++i) {
        /* A step at frame 40, still after it, 20ms a frame. */
        const int16_t x = (int16_t)(i < 40 ? 0 : 1500);
        const int16_t y = (int16_t)(-250 + (i % 3));
        agr_frame(&g, x, y, 0u);
        imu_feed_angles(&m, (float)x / 100.0f, (float)y / 100.0f, 0.0f,
                        g.now);
        const ang_reading_t r = reading();
        for (int a = 0; a < 3; ++a) {
            CHECK(near(r.r.angle[a], m.r.angle[a]));
            CHECK_EQ(r.r.still_ms[a], m.r.still_ms[a]);
        }
        CHECK_EQ(r.r.rate_dhz, m.r.rate_dhz);
        CHECK_EQ(r.r.valid, m.r.valid);
        for (int k = 0; k < 20; ++k) {
            agr_run(&g, 1u);
            imu_tick(&m, g.now);
        }
    }
    /* 50 frames a second, as the node sends them. */
    CHECK_EQ(reading().r.rate_dhz, 500u);
    CHECK(reading().r.still_ms[0] >= 2000u);
}

/* The reading is stale 300ms after the last frame; the frame that ends a
 * stale stretch counts a gap timed at the stale point, so a run learns of
 * a stretch the frame task did not see. */
TEST_CASE(a_stale_stretch_counts_a_gap_timed_at_300ms)
{
    agr_up(&g, RCNODE_BOARD_WS185, 1u);
    agr_frame(&g, 100, 0, 0u);
    const uint32_t t = g.now;
    agr_run(&g, 299u);
    CHECK(reading().r.valid);
    agr_frame(&g, 100, 0, 0u);      /* 299ms: no gap */
    CHECK_EQ(reading().gaps, 0u);
    const uint32_t t2 = g.now;
    agr_run(&g, 300u);
    CHECK(!reading().r.valid);
    agr_run(&g, 100u);
    agr_frame(&g, 200, 0, 0u);
    const ang_reading_t r = reading();
    CHECK(r.r.valid);
    CHECK_EQ(r.gaps, 1u);
    CHECK_EQ(r.gap_at_ms, t2 + 300u);
    (void)t;
    /* The handout gives the gap first, then the reading. */
    imu_handout_t h;
    imu_handout_reset(&h);
    CHECK_EQ(imu_handout_next(&h, &r.r, 0u), IMU_HAND_READING);
    agr_frame(&g, 300, 0, 0u);
    const ang_reading_t r2 = reading();
    CHECK_EQ(imu_handout_next(&h, &r2.r, r.gaps), IMU_HAND_GAP);
    CHECK_EQ(imu_handout_next(&h, &r2.r, r.gaps), IMU_HAND_READING);
    CHECK_EQ(imu_handout_next(&h, &r2.r, r.gaps), IMU_HAND_NONE);
}

/* ZERO: the model's zero is the frame's angles, the angle SETUP shows from
 * it and the one a run reads agree; RCNODE_OP_ZERO goes to the node once;
 * CLEAR ZERO and an unbind drop it; each counts a new generation. */
TEST_CASE(zero_is_the_frames_angles_and_its_generation_counts)
{
    agr_up(&g, RCNODE_BOARD_C6147, 1u);
    agr_frame(&g, 1000, -2000, 0u);
    const uint32_t gen0 = reading().zero_gen;
    CHECK(ang_node_zero(&g.c, g.now));
    /* A run's first move counts from the zero, as its angle does; gravity is
     * the one measured. */
    const ang_reading_t z = reading();
    servo_node_axes_t za;
    ang_node_axes(&z, &za);
    CHECK(za.valid && za.level);
    for (int k = 0; k < 2; ++k) {
        servo_angle_in_t zi;
        CHECK(ang_handout_angle(&z, (imu_axis_t)k, false, &zi));
        CHECK(near(za.deg[k], 0.0f) && near(zi.deg, 0.0f));
    }
    float zg[3];
    CHECK(hinge_gravity(z.r.angle[0], z.r.angle[1], zg));
    CHECK(near(za.g[1], zg[1]) && fabsf(zg[1]) > 0.02f);
    CHECK_EQ(reading().zero_gen, gen0 + 1u);
    for (int i = 0; i < 20; ++i) {
        agr_run(&g, 20u);
        agr_frame(&g, 1000, -2000, 0u);
    }
    CHECK_EQ(g.zeros, 1u);
    agr_frame(&g, 1150, -1900, 0u);
    const ang_reading_t r = reading();
    CHECK(r.r.zeroed);
    CHECK(near(imu_deg(&r.r, IMU_AXIS_X, false), 1.50f));
    CHECK(near(imu_deg(&r.r, IMU_AXIS_Y, false), 1.00f));
    ang_view_t v;
    ang_node_view(&g.c, g.now, &v);
    CHECK_EQ(v.ang_x, 150);
    CHECK_EQ(v.ang_y, 100);
    CHECK(ang_node_unzero(&g.c));
    CHECK_EQ(reading().zero_gen, gen0 + 2u);
    CHECK(!reading().r.zeroed);
    ang_reading_t now = reading();
    CHECK(near(imu_deg(&now.r, IMU_AXIS_X, false), 11.50f));
    /* A zero across the wrap at ±180°. */
    agr_frame(&g, 17950, 0, 0u);
    CHECK(ang_node_zero(&g.c, g.now));
    agr_frame(&g, -17950, 0, 0u);
    now = reading();
    CHECK(near(imu_deg(&now.r, IMU_AXIS_X, false), 1.00f));
    /* An unbind takes the zero with the node: a new generation. */
    const uint32_t gen1 = reading().zero_gen;
    CHECK(ang_node_unbind(&g.c, g.now));
    CHECK_EQ(reading().zero_gen, gen1 + 1u);
    CHECK(!reading().r.valid);
    CHECK(!reading().r.zeroed);
}

/* Another node, or none, is another source: OFF, an unbind and a bind
 * raise the generation with no zero set too, so RUDDER drops a zero it
 * took on the node before; a new link to the same node does not. */
TEST_CASE(off_an_unbind_and_a_bind_raise_the_generation)
{
    agr_up(&g, RCNODE_BOARD_WS185, 1u);
    agr_frame(&g, 10, 10, 0u);
    uint32_t gen = reading().zero_gen;
    agr_drop(&g);
    agr_run(&g, 1000u);
    CHECK_EQ(reading().zero_gen, gen);
    agr_config(&g, false, AGR_ADDR);
    CHECK(!reading().r.valid);
    CHECK(reading().zero_gen != gen);
    gen = reading().zero_gen;
    agr_config(&g, true, AGR_ADDR);
    CHECK(!ang_node_zero(&g.c, g.now));     /* no current frame */
    CHECK(ang_node_unbind(&g.c, g.now));
    CHECK(reading().zero_gen != gen);
    gen = reading().zero_gen;
    agr_config(&g, true, "A0:B1:C2:7F:3A:22 R");
    CHECK(reading().zero_gen != gen);
}

/* The steep flag of the axis a run reads makes its angle no reading; the
 * other axis' flag does not. */
TEST_CASE(a_steep_hinge_on_the_axis_read_is_no_reading)
{
    agr_up(&g, RCNODE_BOARD_WS185, 1u);
    agr_frame(&g, 1234, -567, RCNODE_ANF_STEEP_Y);
    const ang_reading_t r = reading();
    CHECK(r.r.valid);
    CHECK((r.flags & RCNODE_ANF_STEEP_Y) != 0u);
    CHECK((r.flags & RCNODE_ANF_STEEP_X) == 0u);
    servo_angle_in_t in;
    memset(&in, 0, sizeof in);
    CHECK(ang_handout_angle(&r, IMU_AXIS_X, false, &in));
    CHECK(in.valid);
    CHECK(near(in.deg, 12.34f));
    memset(&in, 0, sizeof in);
    CHECK(!ang_handout_angle(&r, IMU_AXIS_Y, false, &in));
    CHECK(!in.valid);
    agr_frame(&g, 1234, -567, RCNODE_ANF_STEEP_X);
    const ang_reading_t x = reading();
    CHECK(!ang_handout_angle(&x, IMU_AXIS_X, true, &in));
    CHECK(ang_handout_angle(&x, IMU_AXIS_Y, true, &in));
    CHECK(near(in.deg, 5.67f));
    CHECK(!ang_handout_angle(NULL, IMU_AXIS_X, false, &in));
    /* Both axes for a run's first move, the steep ones named. */
    servo_node_axes_t a;
    ang_node_axes(&r, &a);
    CHECK(a.valid);
    CHECK(near(a.deg[0], 12.34f) && near(a.deg[1], -5.67f));
    CHECK(a.level && a.g[2] > 0.9f);
    CHECK_EQ(a.steep, SERVO_NODE_STEEP_Y);
    CHECK_EQ(a.still_ms[1], imu_still_ms(&r.r, IMU_AXIS_Y));
    ang_node_axes(&x, &a);
    CHECK_EQ(a.steep, SERVO_NODE_STEEP_X);
    ang_node_axes(NULL, &a);
    CHECK(!a.valid && a.steep == 0u);
}

/* With NODE FILTER 50, 2s of frames at 90° flagged steep on X and then a
 * level frame at 0°: the level frame seeds the filter, so the first angle
 * handed out is 0°, not a mix with the steep stretch. */
TEST_CASE(a_steep_stretch_leaves_nothing_in_the_filter)
{
    agr_up(&g, RCNODE_BOARD_WS185, 50u);
    agr_frame(&g, 0, 0, 0u);
    for (int k = 0; k < 100; ++k) {
        agr_run(&g, 20u);
        agr_frame(&g, 9000, 0, RCNODE_ANF_STEEP_X);
    }
    agr_run(&g, 20u);
    agr_frame(&g, 0, 0, 0u);
    const ang_reading_t r = reading();
    servo_angle_in_t in;
    memset(&in, 0, sizeof in);
    CHECK(ang_handout_angle(&r, IMU_AXIS_X, false, &in));
    CHECK(near(in.deg, 0.0f));
}

/* NODE FILTER is held to 1 to 50; the first frame of a link seeds it, so
 * a node that comes back at another angle reads that angle at once. */
TEST_CASE(the_filter_is_held_to_its_range_and_seeded_on_each_link)
{
    agr_up(&g, RCNODE_BOARD_WS185, 0u);
    CHECK_EQ(g.c.cfg.filter, 1u);
    agr_up(&g, RCNODE_BOARD_WS185, 99u);
    CHECK_EQ(g.c.cfg.filter, 50u);
    agr_up(&g, RCNODE_BOARD_WS185, 5u);
    agr_frame(&g, 0, 0, 0u);
    agr_run(&g, 20u);
    agr_frame(&g, 1000, 0, 0u);
    CHECK(near(reading().r.angle[0], 2.0f));    /* 10° / 5 */
    agr_drop(&g);
    agr_run(&g, 5000u);
    CHECK(!reading().r.valid);
    agr_frame(&g, 2000, 0, 0u);
    CHECK(reading().r.valid);
    CHECK(near(reading().r.angle[0], 20.0f));
}

/* NULL in, nothing out; NULL controller, a reading that is not valid. */
TEST_CASE(null_arguments)
{
    ang_node_reading(&g.c, NULL);
    ang_reading_t r;
    memset(&r, 0x5A, sizeof r);
    ang_node_reading(NULL, &r);
    CHECK(!r.r.valid);
    CHECK_EQ(r.gaps, 0u);
    CHECK_EQ(r.zero_gen, 0u);
}

int main(void)
{
    RUN(a_frame_is_the_models_reading_x_as_roll_y_as_pitch);
    RUN(the_node_reads_as_the_imus_model_reads_the_same_angles);
    RUN(a_stale_stretch_counts_a_gap_timed_at_300ms);
    RUN(zero_is_the_frames_angles_and_its_generation_counts);
    RUN(off_an_unbind_and_a_bind_raise_the_generation);
    RUN(a_steep_hinge_on_the_axis_read_is_no_reading);
    RUN(a_steep_stretch_leaves_nothing_in_the_filter);
    RUN(the_filter_is_held_to_its_range_and_seeded_on_each_link);
    RUN(null_arguments);
    return test_summary("ang_source");
}
