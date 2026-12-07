/*
 * The angle role's pure decisions (firmware/node/main/node_ang_policy.c).
 *
 * The failures this is about: a node ZERO that fights the panel's while
 * linked, a frame without NO_YAW or with UNCAL missing on a node that has
 * no calibration (RUDDER AUTO then trusts it), a steep axis not flagged,
 * a FIFO command that never answers and stops every frame, a calibration
 * record that comes back corrupted and is applied, and a face of the
 * calibration taken while the board still moved.  The node frame: a board
 * whose QMI8658 lies turned against the 1.85's (the C6-1.47) reads the
 * same physical deflection with the other sign or on the other axis, and
 * a calibration taken in its chip axes is applied in the node frame.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "node_ang_policy.h"

#include <math.h>
#include <string.h>

/** A frame of the board turned by @p deg about X, hinge level. */
static hinge_t about_x(float deg)
{
    const float r = deg * 3.14159265f / 180.0f;
    const float g[3] = { 0.0f, sinf(r), cosf(r) };
    hinge_t h;
    hinge_from_g(g, &h);
    return h;
}

TEST_CASE(the_nodes_own_zero_is_refused_while_linked)
{
    nang_zero_t z;
    nang_zero_init(&z);
    const hinge_t h = about_x(12.0f);
    CHECK_EQ(nang_zero_local(&z, true, &h), NANG_ZERO_LINKED);
    CHECK(!z.set);
    CHECK_NEAR(nang_shown(&z, &h, HINGE_AXIS_X), 12.0f, 0.01f);
    CHECK_EQ(nang_zero_local(&z, false, &h), NANG_ZERO_TAKEN);
    CHECK(z.set);
    CHECK_NEAR(nang_shown(&z, &h, HINGE_AXIS_X), 0.0f, 0.01f);
    const hinge_t h2 = about_x(20.0f);
    CHECK_NEAR(nang_shown(&z, &h2, HINGE_AXIS_X), 8.0f, 0.01f);
    CHECK_EQ(nang_zero_local(&z, false, NULL), NANG_ZERO_NO_FRAME);
}

TEST_CASE(the_panels_zero_is_taken_linked_or_not)
{
    nang_zero_t z;
    nang_zero_init(&z);
    const hinge_t h = about_x(-170.0f);
    CHECK_EQ(nang_zero_panel(&z, &h), NANG_ZERO_TAKEN);
    const hinge_t h2 = about_x(175.0f);   /* across the wrap */
    CHECK_NEAR(nang_shown(&z, &h2, HINGE_AXIS_X), -15.0f, 0.01f);
    CHECK_EQ(nang_zero_panel(&z, NULL), NANG_ZERO_NO_FRAME);
}

TEST_CASE(a_frame_always_says_no_yaw_and_flags_what_holds)
{
    const hinge_t h = about_x(30.0f);
    nang_frame_in_t in = { 7u, 123456u, 5u, false, false, false, 31.6f };
    rcnode_ang_t a;
    CHECK(nang_frame(&h, &in, &a));
    CHECK_EQ(a.hdr.type, RCNODE_T_ANG);
    CHECK_EQ(a.hdr.seq, 7u);
    CHECK_EQ(a.hdr.t_node, 123456u);
    CHECK_EQ(a.ang_x, 3000);
    CHECK_EQ(a.ang_y, 0);
    CHECK_EQ(a.qx, 10000u);
    CHECK_EQ(a.n, 5u);
    CHECK_EQ(a.temp, 32);
    CHECK_EQ(a.flags, RCNODE_ANF_NO_YAW | RCNODE_ANF_UNCAL);
    in.cal = true;
    in.clip = true;
    in.zeroed = true;
    CHECK(nang_frame(&h, &in, &a));
    CHECK_EQ(a.flags, RCNODE_ANF_NO_YAW | RCNODE_ANF_CLIP | RCNODE_ANF_ZEROED);
    uint8_t b[RCNODE_ANG_LEN];
    CHECK_EQ(rcnode_enc_ang(&a, b, sizeof b), RCNODE_ANG_LEN);
}

TEST_CASE(a_steep_axis_is_flagged)
{
    /* The hinge (X) raised 70°: qx = cos 70° = 0.34g; Y is gravity's. */
    const float g[3] = { -sinf(70.0f * 3.14159265f / 180.0f), 0.0f,
                         cosf(70.0f * 3.14159265f / 180.0f) };
    hinge_t h;
    hinge_from_g(g, &h);
    nang_frame_in_t in = { 0u, 0u, 5u, false, true, false, 20.0f };
    rcnode_ang_t a;
    CHECK(nang_frame(&h, &in, &a));
    CHECK((a.flags & RCNODE_ANF_STEEP_X) != 0u);
    CHECK((a.flags & RCNODE_ANF_STEEP_Y) == 0u);
    const float flat[3] = { 0.0f, 0.0f, 0.0f };   /* free fall: both */
    hinge_from_g(flat, &h);
    CHECK(nang_frame(&h, &in, &a));
    CHECK((a.flags & (RCNODE_ANF_STEEP_X | RCNODE_ANF_STEEP_Y))
          == (RCNODE_ANF_STEEP_X | RCNODE_ANF_STEEP_Y));
}

TEST_CASE(a_frame_refuses_what_the_packet_cannot_carry)
{
    hinge_t h = about_x(10.0f);
    nang_frame_in_t in = { 0u, 0u, 0u, false, true, false, 20.0f };
    rcnode_ang_t a;
    CHECK(!nang_frame(&h, &in, &a));         /* no sample */
    in.n = RCNODE_ANG_N_MAX + 1u;
    CHECK(!nang_frame(&h, &in, &a));
    in.n = 1u;
    h.ang_x = NAN;
    CHECK(!nang_frame(&h, &in, &a));
    CHECK(!nang_frame(NULL, &in, &a));
    CHECK_EQ(nang_temp(200.0f), 127);
    CHECK_EQ(nang_temp(-200.0f), -128);
    CHECK_EQ(nang_temp(-3.5f), -4);
    CHECK_EQ(nang_temp(NAN), 0);
}

TEST_CASE(the_fifo_read_tries_05h_then_0Dh_then_the_registers)
{
    nang_rd_t r;
    nang_rd_init(&r);
    CHECK_EQ(nang_rd_cmd(&r), 0x05u);
    for (unsigned k = 1u; k < NANG_RD_TRIES; ++k) {
        CHECK(!nang_rd_result(&r, false));
    }
    CHECK(nang_rd_result(&r, false));        /* the 5th miss: 0Dh */
    CHECK_EQ(nang_rd_cmd(&r), 0x0Du);
    for (unsigned k = 1u; k < NANG_RD_TRIES; ++k) {
        CHECK(!nang_rd_result(&r, false));
    }
    CHECK(nang_rd_result(&r, false));
    CHECK_EQ(r.mode, NANG_RD_REGS);
    CHECK_EQ(nang_rd_cmd(&r), 0u);
    CHECK(!nang_rd_result(&r, false));       /* the registers stay */
    CHECK_EQ(r.mode, NANG_RD_REGS);
}

TEST_CASE(the_first_command_that_answers_stays)
{
    nang_rd_t r;
    nang_rd_init(&r);
    CHECK(!nang_rd_result(&r, false));
    CHECK(nang_rd_result(&r, true));         /* 05h answers: logged once */
    CHECK(r.settled);
    CHECK(!nang_rd_result(&r, true));
    for (unsigned k = 0u; k < 3u * NANG_RD_TRIES; ++k) {
        (void)nang_rd_result(&r, false);     /* the sensor's trouble */
    }
    CHECK_EQ(nang_rd_cmd(&r), 0x05u);

    nang_rd_init(&r);
    for (unsigned k = 0u; k < NANG_RD_TRIES; ++k) {
        (void)nang_rd_result(&r, false);
    }
    CHECK(nang_rd_result(&r, true));         /* 0Dh answers */
    CHECK_EQ(nang_rd_cmd(&r), 0x0Du);
}

TEST_CASE(the_sensor_state_follows_its_id_and_its_reads)
{
    CHECK_EQ(nang_sensor_id(false, 0u), RCNODE_SENSOR_ABSENT);
    CHECK_EQ(nang_sensor_id(true, 0x6Au), RCNODE_SENSOR_WRONG_ID);
    CHECK_EQ(nang_sensor_id(true, 0x05u), RCNODE_SENSOR_ONLINE);
    uint8_t fails = 0u;
    uint8_t st = RCNODE_SENSOR_ONLINE;
    for (unsigned k = 1u; k < NANG_OFFLINE_FRAMES; ++k) {
        st = nang_sensor_frame(st, &fails, false);
    }
    CHECK_EQ(st, RCNODE_SENSOR_ONLINE);
    st = nang_sensor_frame(st, &fails, false);
    CHECK_EQ(st, RCNODE_SENSOR_OFFLINE);
    st = nang_sensor_frame(st, &fails, true);
    CHECK_EQ(st, RCNODE_SENSOR_ONLINE);
    CHECK_EQ(fails, 0u);
    /* A part that never answered stays as it was. */
    st = nang_sensor_frame(RCNODE_SENSOR_ABSENT, &fails, false);
    CHECK_EQ(st, RCNODE_SENSOR_ABSENT);
}

TEST_CASE(the_calibration_record_round_trips)
{
    acc_cal_t c = { { 0.05f, -0.02f, 0.09f }, { 1.03f, 0.97f, 1.01f }, true };
    uint8_t b[NANG_CAL_LEN];
    CHECK(nang_cal_pack(&c, 86400u, NANG_CAL_RTC, b));
    acc_cal_t d;
    uint32_t when = 0u;
    uint8_t kind = 9u;
    CHECK(nang_cal_unpack(b, false, &d, &when, &kind));
    CHECK(d.valid);
    CHECK_EQ(when, 86400u);
    CHECK_EQ(kind, NANG_CAL_RTC);
    for (int k = 0; k < 3; ++k) {
        CHECK_FEQ(d.off[k], c.off[k]);
        CHECK_FEQ(d.scale[k], c.scale[k]);
    }
    c.valid = false;
    CHECK(!nang_cal_pack(&c, 0u, NANG_CAL_RUNTIME, b));
}

TEST_CASE(a_damaged_or_foreign_calibration_record_is_refused)
{
    acc_cal_t c = { { 0.05f, -0.02f, 0.09f }, { 1.03f, 0.97f, 1.01f }, true };
    uint8_t b[NANG_CAL_LEN];
    CHECK(nang_cal_pack(&c, 5u, NANG_CAL_RUNTIME, b));
    acc_cal_t d;
    for (size_t i = 0u; i < NANG_CAL_LEN; ++i) {
        uint8_t x[NANG_CAL_LEN];
        memcpy(x, b, sizeof x);
        x[i] ^= 0x10u;
        CHECK(!nang_cal_unpack(x, true, &d, NULL, NULL));
        CHECK(!d.valid);
        CHECK_FEQ(d.scale[0], 1.0f);
    }
    /* Values out of range, sum right: refused all the same. */
    c.off[2] = 0.30f;
    c.valid = true;
    CHECK(nang_cal_pack(&c, 5u, NANG_CAL_RUNTIME, b));
    CHECK(!nang_cal_unpack(b, true, &d, NULL, NULL));
    c.off[2] = 0.0f;
    c.scale[1] = 1.20f;
    CHECK(nang_cal_pack(&c, 5u, NANG_CAL_RUNTIME, b));
    CHECK(!nang_cal_unpack(b, true, &d, NULL, NULL));
    c.scale[1] = NAN;
    CHECK(nang_cal_pack(&c, 5u, NANG_CAL_RUNTIME, b));
    CHECK(!nang_cal_unpack(b, true, &d, NULL, NULL));
}

/** Add @p n samples of @p g with a wobble of @p wob on X, one every
 *  @p dt ms from @p t; returns the time after the last. */
static uint32_t feed(nang_cal_t *k, const float g[3], unsigned n, float wob,
                     uint32_t t, uint32_t dt)
{
    for (unsigned i = 0u; i < n; ++i) {
        const float s[3] = { g[0] + ((i & 1u) != 0u ? wob : 0.0f), g[1],
                             g[2] };
        nang_cal_add(k, s, t);
        t += dt;
    }
    return t;
}

TEST_CASE(a_face_is_taken_after_2s_held_still)
{
    nang_cal_t k;
    nang_cal_init(&k);
    CHECK_EQ(nang_cal_take(&k, 0u), NANG_FACE_NONE);
    CHECK(!nang_cal_begin(&k, 6, 0u));
    CHECK(!nang_cal_begin(&k, -1, 0u));
    CHECK(nang_cal_begin(&k, ACC_CAL_Z_UP, 1000u));
    const float up[3] = { 0.01f, -0.02f, 1.04f };
    uint32_t t = feed(&k, up, 250u, 0.004f, 1000u, 4u);   /* to 1996ms */
    CHECK_EQ(nang_cal_take(&k, 2000u), NANG_FACE_BUSY);
    t = feed(&k, up, 250u, 0.004f, t, 4u);
    CHECK_EQ(nang_cal_take(&k, 3000u), NANG_FACE_TAKEN);
    CHECK_EQ(t, 3000u);
    CHECK_EQ(k.have, 1u << ACC_CAL_Z_UP);
    CHECK_NEAR(k.mean[ACC_CAL_Z_UP][2], 1.04f, 1e-4f);
    CHECK_EQ(nang_cal_take(&k, 3001u), NANG_FACE_NONE);
}

TEST_CASE(a_face_that_moved_begins_again)
{
    nang_cal_t k;
    nang_cal_init(&k);
    CHECK(nang_cal_begin(&k, ACC_CAL_X_UP, 0u));
    const float g[3] = { 1.0f, 0.0f, 0.0f };
    feed(&k, g, 100u, 0.006f, 0u, 4u);
    CHECK_EQ(nang_cal_take(&k, 400u), NANG_FACE_SHAKY);
    CHECK_EQ(k.have, 0u);
    feed(&k, g, 501u, 0.001f, 400u, 4u);                /* 400 to 2400ms */
    CHECK_EQ(nang_cal_take(&k, 2399u), NANG_FACE_BUSY);  /* from 400ms */
    CHECK_EQ(nang_cal_take(&k, 2400u), NANG_FACE_TAKEN);
}

TEST_CASE(the_solve_waits_for_all_six_faces)
{
    nang_cal_t k;
    nang_cal_init(&k);
    static const float faces[ACC_CAL_FACES][3] = {
        { 1.05f, 0.0f, 0.02f }, { -0.95f, 0.0f, 0.02f },
        { 0.05f, 0.98f, 0.02f }, { 0.05f, -1.02f, 0.02f },
        { 0.05f, 0.0f, 1.08f }, { 0.05f, 0.0f, -1.04f },
    };
    acc_cal_t c;
    int bad = -1;
    for (int f = 0; f < ACC_CAL_FACES; ++f) {
        CHECK_EQ(nang_cal_solve(&k, &c, NULL, &bad), ACC_CAL_E_ARG);
        CHECK_EQ(bad, f);
        CHECK(nang_cal_begin(&k, f, 0u));
        feed(&k, faces[f], 101u, 0.0f, 0u, 20u);    /* one a frame */
        CHECK_EQ(nang_cal_take(&k, NANG_FACE_MS), NANG_FACE_TAKEN);
    }
    float gmag[ACC_CAL_FACES];
    CHECK_EQ(nang_cal_solve(&k, &c, gmag, &bad), ACC_CAL_OK);
    CHECK(c.valid);
    CHECK_NEAR(c.off[2], 0.02f, 1e-4f);
    CHECK_NEAR(c.scale[2], 1.06f, 1e-4f);
}

TEST_CASE(a_face_needs_samples_through_the_whole_2s)
{
    nang_cal_t k;
    nang_cal_init(&k);
    const float g[3] = { 0.0f, 0.0f, 1.0f };
    /* One sample, then the sensor stops: never taken. */
    CHECK(nang_cal_begin(&k, ACC_CAL_Z_UP, 0u));
    nang_cal_add(&k, g, 0u);
    CHECK_EQ(nang_cal_take(&k, 2000u), NANG_FACE_GAP);
    CHECK_EQ(k.have, 0u);
    /* A gap over NANG_FACE_GAP_MS between samples begins the 2s again. */
    uint32_t t = feed(&k, g, 50u, 0.0f, 2000u, 20u);    /* 2000 to 2980 */
    t = feed(&k, g, 50u, 0.0f, t + NANG_FACE_GAP_MS, 20u);
    CHECK_EQ(nang_cal_take(&k, t - 20u), NANG_FACE_BUSY);
    t = feed(&k, g, 60u, 0.0f, t, 20u);
    CHECK(t - (2980u + 20u + NANG_FACE_GAP_MS) >= NANG_FACE_MS);
    CHECK_EQ(nang_cal_take(&k, t - 20u), NANG_FACE_TAKEN);
    /* Too few samples over the 2s, each within the gap: not taken. */
    CHECK(nang_cal_begin(&k, ACC_CAL_Z_DN, 10000u));
    const float d[3] = { 0.0f, 0.0f, -1.0f };
    feed(&k, d, 25u, 0.0f, 10000u, 90u);                /* 10000 to 12160 */
    CHECK_EQ(nang_cal_take(&k, 12160u), NANG_FACE_BUSY);
    /* Samples that stopped before the take: begun again. */
    CHECK(nang_cal_begin(&k, ACC_CAL_X_UP, 20000u));
    const float x[3] = { 1.0f, 0.0f, 0.0f };
    feed(&k, x, 101u, 0.0f, 20000u, 20u);               /* to 22000 */
    CHECK_EQ(nang_cal_take(&k, 22000u + NANG_FACE_GAP_MS + 1u), NANG_FACE_GAP);
}

TEST_CASE(a_stale_frame_is_no_frame)
{
    CHECK(nang_frame_fresh(true, 1000u, 1000u));
    CHECK(nang_frame_fresh(true, 1000u, 1000u + NANG_FRAME_STALE_MS));
    CHECK(!nang_frame_fresh(true, 1000u, 1001u + NANG_FRAME_STALE_MS));
    CHECK(!nang_frame_fresh(false, 1000u, 1000u));
    CHECK(nang_frame_fresh(true, 0xFFFFFFF0u, 20u));    /* across the wrap */
}

TEST_CASE(a_face_is_taken_across_the_ms_clocks_wrap)
{
    nang_cal_t k;
    nang_cal_init(&k);
    const float g[3] = { 0.0f, 0.0f, 1.0f };
    const uint32_t t0 = 0xFFFFFC18u;                    /* 1000ms before */
    CHECK(nang_cal_begin(&k, ACC_CAL_Z_UP, t0));
    const uint32_t t = feed(&k, g, 101u, 0.0f, t0, 20u);
    CHECK_EQ(nang_cal_take(&k, t0 + 1000u), NANG_FACE_BUSY);
    CHECK_EQ(nang_cal_take(&k, t - 20u), NANG_FACE_TAKEN);   /* 1000ms */
}

/** @brief The 1.85's map: its chip axes are the node frame
 *  (nc_board_ws185.h). */
static const int k_ws185[3] = { 1, 2, 3 };
/** @brief The C6-1.47's map (nc_board_c6147.h): node X chip -Y, node Y
 *  chip X, node Z chip Z. */
static const int k_c6147[3] = { -2, 1, 3 };

TEST_CASE(an_axis_map_is_a_proper_rotation)
{
    CHECK(nang_axes_proper(k_ws185));
    CHECK(nang_axes_proper(k_c6147));
    CHECK(nang_axes_identity(k_ws185));
    CHECK(!nang_axes_identity(k_c6147));
    CHECK_EQ(NANG_AXES_DET(1, 2, 3), 1);
    CHECK_EQ(NANG_AXES_DET(-2, 1, 3), 1);
    CHECK_EQ(NANG_AXES_DET(2, 1, 3), -1);      /* a mirror */
    CHECK_EQ(NANG_AXES_DET(1, 2, -3), -1);     /* Z flipped alone */
    CHECK_EQ(NANG_AXES_DET(1, 1, 3), 0);       /* one chip axis twice */
    const int mirror[3] = { 2, 1, 3 };
    const int twice[3] = { 1, 1, 3 };
    const int zero[3] = { 0, 2, 3 };
    const int four[3] = { 4, 2, 3 };
    CHECK(!nang_axes_proper(mirror));
    CHECK(!nang_axes_proper(twice));
    CHECK(!nang_axes_proper(zero));
    CHECK(!nang_axes_proper(four));
    CHECK(!nang_axes_proper(NULL));
    /* A map that is not proper leaves the sample as it is. */
    float v[3] = { 0.1f, 0.2f, 0.3f };
    nang_axes_apply(mirror, v, v);
    CHECK_FEQ(v[0], 0.1f);
    CHECK_FEQ(v[1], 0.2f);
    CHECK_FEQ(v[2], 0.3f);
    /* In place: node X = chip -Y, node Y = chip X, node Z = chip Z. */
    nang_axes_apply(k_c6147, v, v);
    CHECK_FEQ(v[0], -0.2f);
    CHECK_FEQ(v[1], 0.1f);
    CHECK_FEQ(v[2], 0.3f);
}

/** @brief The boards' angle signs (NC_ANG_SIGN): the 1.85 +1, the
 *  C6-1.47 -1 (nc_board_c6147.h, its clip). @{ */
#define SIGN_WS185 1
#define SIGN_C6147 (-1)
/** @} */

/**
 * @brief One board's angle, zeroed, for a sample in the node frame: the
 *        chip's reading on that board, through the map, the maths and the
 *        board's sign.
 * @param c6147 the C6-1.47 (else the 1.85)
 * @param node  the sample in the node frame, g
 * @param zero  the zero's sample in the node frame, g
 * @param axis  the hinge's axis
 * @param map   whether the map applies (false: the chip's axes as they are)
 * @param sign  whether the board's sign applies
 * @return the angle from the zero, °
 */
static float board_deg(bool c6147, const float node[3], const float zero[3],
                       hinge_axis_t axis, bool map, bool sign)
{
    float a[2][3];
    const float *in[2] = { zero, node };
    for (int i = 0; i < 2; ++i) {
        /* The chip's reading, written out from the silkscreens: the 1.85's
         * chip axes are the node's; the C6-1.47's chip X is node Y, its
         * chip Y node -X, its chip Z node Z. */
        float chip[3] = { in[i][0], in[i][1], in[i][2] };
        if (c6147) {
            chip[0] = in[i][1];
            chip[1] = -in[i][0];
            chip[2] = in[i][2];
        }
        if (map) {
            nang_axes_apply(c6147 ? k_c6147 : k_ws185, chip, a[i]);
        } else {
            memcpy(a[i], chip, sizeof chip);
        }
    }
    hinge_t z;
    hinge_t h;
    hinge_from_g(a[0], &z);
    hinge_from_g(a[1], &h);
    if (sign) {
        const int sg = c6147 ? SIGN_C6147 : SIGN_WS185;
        nang_ang_sign(&z, sg);
        nang_ang_sign(&h, sg);
    }
    return hinge_rel_deg(hinge_angle(&h, axis), hinge_angle(&z, axis));
}

/** Screen up, level: the accelerometer reads +1g on the axis that points
 *  up, the back faces down: node -Z up. */
static const float k_level[3] = { 0.0f, 0.0f, -1.0f };

/** The up vector in the node frame, the node's @p axis end or edge
 *  (0 X, 1 Y) on side @p side (+1, -1) lowered by @p deg, screen up. */
static void lowered(int axis, int side, float deg, float g[3])
{
    const float r = deg * 3.14159265f / 180.0f;
    g[0] = 0.0f;
    g[1] = 0.0f;
    g[2] = -cosf(r);
    g[axis] = -(float)side * sinf(r);   /* up leans away from that side */
}

TEST_CASE(the_map_gives_both_boards_one_node_frame)
{
    for (int d = 5; d <= 40; d += 5) {
        float ex[3];
        float ey[3];
        lowered(1, +1, (float)d, ex);   /* the +Y edge down: about X */
        lowered(0, -1, (float)d, ey);   /* the USB-C end down: about Y */
        for (int b = 0; b < 2; ++b) {
            const bool c6 = b == 1;
            CHECK_NEAR(board_deg(c6, ex, k_level, HINGE_AXIS_X, true, false),
                       (float)d, 0.01f);
            CHECK_NEAR(board_deg(c6, ey, k_level, HINGE_AXIS_Y, true, false),
                       (float)d, 0.01f);
        }
        /* Without the map the C6-1.47 reads a hinge along the USB-C line
         * on its chip Y, with the other sign. */
        CHECK_NEAR(board_deg(true, ex, k_level, HINGE_AXIS_Y, false, false),
                   -(float)d, 0.01f);
    }
}

TEST_CASE(trailing_edge_down_reads_positive_in_each_boards_mount)
{
    for (int d = 5; d <= 40; d += 5) {
        float g[3];
        /* The 1.85, sign +1: the +Y edge down on AXIS X, the USB-C end
         * (node -X) down on AXIS Y read positive, as before. */
        lowered(1, +1, (float)d, g);
        CHECK_NEAR(board_deg(false, g, k_level, HINGE_AXIS_X, true, true),
                   (float)d, 0.01f);
        lowered(0, -1, (float)d, g);
        CHECK_NEAR(board_deg(false, g, k_level, HINGE_AXIS_Y, true, true),
                   (float)d, 0.01f);
        /* The C6-1.47 in its clip: hinge along node Y, the USB-C end toward
         * the leading edge, so the trailing edge going down lowers the
         * node's +X end.  Without the sign that reads -d (the film's
         * -10.0 at 10° down); with it +d. */
        lowered(0, +1, (float)d, g);
        CHECK_NEAR(board_deg(true, g, k_level, HINGE_AXIS_Y, true, false),
                   -(float)d, 0.01f);
        CHECK_NEAR(board_deg(true, g, k_level, HINGE_AXIS_Y, true, true),
                   (float)d, 0.01f);
        /* AXIS X on the C6-1.47: the node's -Y edge down reads positive. */
        lowered(1, -1, (float)d, g);
        CHECK_NEAR(board_deg(true, g, k_level, HINGE_AXIS_X, true, true),
                   (float)d, 0.01f);
    }
    /* The sign leaves q and the flags; -180° stays in range. */
    hinge_t h = { -180.0f, 30.0f, 0.9f, 0.6f, false, true };
    nang_ang_sign(&h, -1);
    CHECK_FEQ(h.ang_x, -180.0f);
    CHECK_FEQ(h.ang_y, -30.0f);
    CHECK_FEQ(h.qx, 0.9f);
    CHECK(h.steep_y);
    nang_ang_sign(&h, 1);
    CHECK_FEQ(h.ang_y, -30.0f);
    nang_ang_sign(NULL, -1);
}

TEST_CASE(a_calibration_in_the_chip_axes_holds_only_where_they_are_the_nodes)
{
    acc_cal_t c = { { 0.05f, -0.02f, 0.09f }, { 1.03f, 0.97f, 1.01f }, true };
    uint8_t b[NANG_CAL_LEN];
    CHECK(nang_cal_pack(&c, 5u, NANG_CAL_RUNTIME, b));
    CHECK_EQ(b[2], NANG_CAL_VER_NODE);
    acc_cal_t d;
    CHECK(nang_cal_unpack(b, false, &d, NULL, NULL));
    CHECK(nang_cal_unpack(b, true, &d, NULL, NULL));
    /* The same record as version 1 wrote it: the version byte and the
     * sum over it. */
    b[2] = NANG_CAL_VER_CHIP;
    uint32_t s1 = 0u;
    uint32_t s2 = 0u;
    for (size_t i = 0u; i < 32u; ++i) {
        s1 = (s1 + b[i]) % 255u;
        s2 = (s2 + s1) % 255u;
    }
    b[32] = (uint8_t)s1;
    b[33] = (uint8_t)s2;
    CHECK(nang_cal_unpack(b, true, &d, NULL, NULL));    /* the 1.85 */
    CHECK(d.valid);
    CHECK(!nang_cal_unpack(b, false, &d, NULL, NULL));  /* the C6-1.47 */
    CHECK(!d.valid);
    b[2] = 3u;
    CHECK(!nang_cal_unpack(b, true, &d, NULL, NULL));   /* a later layout */
}

int main(void)
{
    RUN(the_nodes_own_zero_is_refused_while_linked);
    RUN(the_panels_zero_is_taken_linked_or_not);
    RUN(a_frame_always_says_no_yaw_and_flags_what_holds);
    RUN(a_steep_axis_is_flagged);
    RUN(a_frame_refuses_what_the_packet_cannot_carry);
    RUN(the_fifo_read_tries_05h_then_0Dh_then_the_registers);
    RUN(the_first_command_that_answers_stays);
    RUN(the_sensor_state_follows_its_id_and_its_reads);
    RUN(the_calibration_record_round_trips);
    RUN(a_damaged_or_foreign_calibration_record_is_refused);
    RUN(a_face_is_taken_after_2s_held_still);
    RUN(a_face_that_moved_begins_again);
    RUN(a_face_needs_samples_through_the_whole_2s);
    RUN(a_stale_frame_is_no_frame);
    RUN(a_face_is_taken_across_the_ms_clocks_wrap);
    RUN(the_solve_waits_for_all_six_faces);
    RUN(an_axis_map_is_a_proper_rotation);
    RUN(the_map_gives_both_boards_one_node_frame);
    RUN(trailing_edge_down_reads_positive_in_each_boards_mount);
    RUN(a_calibration_in_the_chip_axes_holds_only_where_they_are_the_nodes);
    return test_summary("node_ang_policy");
}
