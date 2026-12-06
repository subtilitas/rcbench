/*
 * The angle role's pure decisions (firmware/node/main/node_ang_policy.c).
 *
 * The failures this is about: a node ZERO that fights the panel's while
 * linked, a frame without NO_YAW or with UNCAL missing on a node that has
 * no calibration (RUDDER AUTO then trusts it), a steep axis not flagged,
 * a FIFO command that never answers and stops every frame, a calibration
 * record that comes back corrupted and is applied, and a face of the
 * calibration taken while the board still moved.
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
    CHECK(nang_cal_unpack(b, &d, &when, &kind));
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
        CHECK(!nang_cal_unpack(x, &d, NULL, NULL));
        CHECK(!d.valid);
        CHECK_FEQ(d.scale[0], 1.0f);
    }
    /* Values out of range, sum right: refused all the same. */
    c.off[2] = 0.30f;
    c.valid = true;
    CHECK(nang_cal_pack(&c, 5u, NANG_CAL_RUNTIME, b));
    CHECK(!nang_cal_unpack(b, &d, NULL, NULL));
    c.off[2] = 0.0f;
    c.scale[1] = 1.20f;
    CHECK(nang_cal_pack(&c, 5u, NANG_CAL_RUNTIME, b));
    CHECK(!nang_cal_unpack(b, &d, NULL, NULL));
    c.scale[1] = NAN;
    CHECK(nang_cal_pack(&c, 5u, NANG_CAL_RUNTIME, b));
    CHECK(!nang_cal_unpack(b, &d, NULL, NULL));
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

TEST_CASE(the_readout_and_the_hint_fit_the_boot_face)
{
    char b[24];
    nang_readout(b, sizeof b, -12.44f);
    CHECK_STR_EQ(b, "-12.4");
    nang_readout(b, sizeof b, -0.04f);
    CHECK_STR_EQ(b, "0.0");
    nang_readout(b, sizeof b, -180.0f);
    CHECK_STR_EQ(b, "-180.0");
    nang_readout(b, sizeof b, 179.96f);
    CHECK_STR_EQ(b, "-180.0");               /* rounds across the wrap */
    nang_readout(b, sizeof b, NAN);
    CHECK_STR_EQ(b, "--");
    CHECK(strlen("-180.0") <= NANG_READOUT_MAX);

    const hinge_t h = about_x(5.0f);
    nang_hint(b, sizeof b, true, &h, HINGE_AXIS_X, false);
    CHECK_STR_EQ(b, "X 1.00g UNCAL");
    nang_hint(b, sizeof b, true, &h, HINGE_AXIS_X, true);
    CHECK_STR_EQ(b, "X 1.00g");
    hinge_t s = h;
    s.qy = 0.62f;
    nang_hint(b, sizeof b, true, &s, HINGE_AXIS_Y, false);
    CHECK_STR_EQ(b, "Y STEEP 0.62g");        /* UNCAL does not fit */
    s.qy = 0.30f;
    nang_hint(b, sizeof b, true, &s, HINGE_AXIS_Y, true);
    CHECK_STR_EQ(b, "Y TOO STEEP");
    nang_hint(b, sizeof b, false, &h, HINGE_AXIS_X, true);
    CHECK_STR_EQ(b, "NO IMU");
    nang_hint(b, sizeof b, true, NULL, HINGE_AXIS_X, true);
    CHECK_STR_EQ(b, "X --");
    char tiny[4];
    nang_hint(tiny, sizeof tiny, true, &h, HINGE_AXIS_X, false);
    CHECK_EQ(strlen(tiny), 3u);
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
    RUN(the_readout_and_the_hint_fit_the_boot_face);
    return test_summary("node_ang_policy");
}
