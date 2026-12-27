/**
 * @file
 * @brief The accelerometer's 6-position calibration (shared/bench/acc_cal.c).
 *
 * The failures this is about: an offset or scale solved from the wrong
 * pair of faces, a face held on the wrong side accepted, a face held
 * tilted past the 2% |g| rule accepted, a refused solve that still leaves
 * a calibration in use, and a face's spread that misses one axis.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <math.h>

#include "acc_cal.h"

/* The 6 faces as a part with these offsets and scales reads them. */
static void faces_of(const float off[3], const float scale[3],
                     float face[ACC_CAL_FACES][3])
{
    for (int f = 0; f < ACC_CAL_FACES; ++f) {
        for (int a = 0; a < 3; ++a) {
            float truth = 0.0f;
            if (a == f / 2) {
                truth = (f % 2) == 0 ? 1.0f : -1.0f;
            }
            face[f][a] = truth * scale[a] + off[a];
        }
    }
}

TEST_CASE(an_ideal_part_solves_to_offset_0_and_scale_1)
{
    const float off[3] = {0.0f, 0.0f, 0.0f};
    const float sc[3] = {1.0f, 1.0f, 1.0f};
    float face[ACC_CAL_FACES][3];
    faces_of(off, sc, face);
    acc_cal_t c;
    float gm[ACC_CAL_FACES];
    int bad = -1;
    CHECK_EQ(acc_cal_solve(face, &c, gm, &bad), ACC_CAL_OK);
    CHECK(c.valid);
    CHECK_EQ(bad, -1);
    for (int a = 0; a < 3; ++a) {
        CHECK_NEAR(c.off[a], 0.0, 1e-7);
        CHECK_NEAR(c.scale[a], 1.0, 1e-7);
    }
    for (int f = 0; f < ACC_CAL_FACES; ++f) {
        CHECK_NEAR(gm[f], 1.0, 1e-6);
    }
    /* gmag and bad are optional. */
    CHECK_EQ(acc_cal_solve(face, &c, NULL, NULL), ACC_CAL_OK);
}

TEST_CASE(the_datasheets_worst_offsets_and_scales_come_back_exactly)
{
    /* Table 7: initial offset ±100mg, sensitivity ±6% at board level. */
    const float off[3] = {0.100f, -0.100f, 0.080f};
    const float sc[3] = {1.06f, 0.94f, 1.04f};
    float face[ACC_CAL_FACES][3];
    faces_of(off, sc, face);
    acc_cal_t c;
    CHECK_EQ(acc_cal_solve(face, &c, NULL, NULL), ACC_CAL_OK);
    for (int a = 0; a < 3; ++a) {
        CHECK_NEAR(c.off[a], off[a], 1e-6);
        CHECK_NEAR(c.scale[a], sc[a], 1e-6);
    }
    /* Each face, calibrated, reads its own ±1g and nothing else. */
    for (int f = 0; f < ACC_CAL_FACES; ++f) {
        float g[3];
        acc_cal_apply(&c, face[f], g);
        for (int a = 0; a < 3; ++a) {
            const double want = a == f / 2 ? ((f % 2) == 0 ? 1.0 : -1.0)
                                           : 0.0;
            CHECK_NEAR(g[a], want, 1e-6);
        }
    }
}

/* Puts a cross-axis reading of c (g) on one face; the asked axis keeps
 * its reading. */
static acc_cal_err_t solve_with_cross(int face_id, float cross, float *gm_out,
                                      int *bad)
{
    const float off[3] = {0.02f, -0.03f, 0.05f};
    const float sc[3] = {1.01f, 0.98f, 1.03f};
    float face[ACC_CAL_FACES][3];
    faces_of(off, sc, face);
    const int other = (face_id / 2 + 1) % 3;
    face[face_id][other] += cross * sc[other];
    acc_cal_t c;
    float gm[ACC_CAL_FACES];
    c.valid = true;
    const acc_cal_err_t e = acc_cal_solve(face, &c, gm, bad);
    *gm_out = gm[face_id];
    if (e != ACC_CAL_OK) {
        /* A refused solve leaves no calibration in use. */
        if (c.valid || c.off[0] != 0.0f || c.scale[0] != 1.0f) {
            return (acc_cal_err_t)99;
        }
    }
    return e;
}

TEST_CASE(a_face_whose_calibrated_g_is_off_by_more_than_2_percent_is_refused)
{
    /* sqrt(1 + c²) = 1.02 at c = 0.2010g: a face tilted 11.6°. */
    for (int f = 0; f < ACC_CAL_FACES; ++f) {
        float gm = 0.0f;
        int bad = -1;
        CHECK_EQ(solve_with_cross(f, 0.195f, &gm, &bad), ACC_CAL_OK);
        CHECK_NEAR(gm, 1.0188, 1e-3);
        CHECK(gm <= 1.0f + ACC_CAL_GMAG_TOL);
        bad = -1;
        CHECK_EQ(solve_with_cross(f, 0.207f, &gm, &bad), ACC_CAL_E_GMAG);
        CHECK_NEAR(gm, 1.0212, 1e-3);
        CHECK(gm > 1.0f + ACC_CAL_GMAG_TOL);
        CHECK_EQ(bad, f);
        /* Either sign of the tilt. */
        CHECK_EQ(solve_with_cross(f, -0.207f, &gm, &bad), ACC_CAL_E_GMAG);
    }
}

TEST_CASE(a_face_on_the_wrong_side_or_too_weak_is_refused_by_its_index)
{
    const float off[3] = {0.0f, 0.0f, 0.0f};
    const float sc[3] = {1.0f, 1.0f, 1.0f};
    float face[ACC_CAL_FACES][3];
    acc_cal_t c;
    int bad = -1;
    /* Y_UP and Y_DN swapped: Y_UP is the first wrong face. */
    faces_of(off, sc, face);
    face[ACC_CAL_Y_UP][1] = -1.0f;
    face[ACC_CAL_Y_DN][1] = 1.0f;
    CHECK_EQ(acc_cal_solve(face, &c, NULL, &bad), ACC_CAL_E_FACE);
    CHECK_EQ(bad, ACC_CAL_Y_UP);
    CHECK(!c.valid);
    /* Z_DN held with Z at -0.69g: under 0.70g. */
    faces_of(off, sc, face);
    face[ACC_CAL_Z_DN][2] = -0.69f;
    CHECK_EQ(acc_cal_solve(face, &c, NULL, &bad), ACC_CAL_E_FACE);
    CHECK_EQ(bad, ACC_CAL_Z_DN);
    /* X_DN with Y larger than X: the board on another face. */
    faces_of(off, sc, face);
    face[ACC_CAL_X_DN][0] = -0.75f;
    face[ACC_CAL_X_DN][1] = 0.80f;
    CHECK_EQ(acc_cal_solve(face, &c, NULL, &bad), ACC_CAL_E_FACE);
    CHECK_EQ(bad, ACC_CAL_X_DN);
    /* Without a bad pointer the outcome is the same. */
    CHECK_EQ(acc_cal_solve(face, &c, NULL, NULL), ACC_CAL_E_FACE);
}

TEST_CASE(an_offset_or_scale_out_of_range_is_refused_by_its_axis)
{
    float face[ACC_CAL_FACES][3];
    acc_cal_t c;
    int bad = -1;
    const float sc1[3] = {1.0f, 1.0f, 1.0f};
    const float off_y[3] = {0.0f, 0.28f, 0.0f};
    faces_of(off_y, sc1, face);
    CHECK_EQ(acc_cal_solve(face, &c, NULL, &bad), ACC_CAL_E_RANGE);
    CHECK_EQ(bad, 1);
    const float off0[3] = {0.0f, 0.0f, 0.0f};
    const float sc_z[3] = {1.0f, 1.0f, 1.2f};
    faces_of(off0, sc_z, face);
    CHECK_EQ(acc_cal_solve(face, &c, NULL, &bad), ACC_CAL_E_RANGE);
    CHECK_EQ(bad, 2);
    const float sc_x[3] = {0.8f, 1.0f, 1.0f};
    faces_of(off0, sc_x, face);
    CHECK_EQ(acc_cal_solve(face, &c, NULL, &bad), ACC_CAL_E_RANGE);
    CHECK_EQ(bad, 0);
    CHECK(!c.valid);
    CHECK_EQ(acc_cal_solve(face, &c, NULL, NULL), ACC_CAL_E_RANGE);
}

TEST_CASE(null_and_values_that_are_not_finite_are_refused)
{
    const float off[3] = {0.0f, 0.0f, 0.0f};
    const float sc[3] = {1.0f, 1.0f, 1.0f};
    float face[ACC_CAL_FACES][3];
    faces_of(off, sc, face);
    acc_cal_t c;
    CHECK_EQ(acc_cal_solve(NULL, &c, NULL, NULL), ACC_CAL_E_ARG);
    CHECK_EQ(acc_cal_solve(face, NULL, NULL, NULL), ACC_CAL_E_ARG);
    face[ACC_CAL_Z_UP][0] = NAN;
    CHECK_EQ(acc_cal_solve(face, &c, NULL, NULL), ACC_CAL_E_ARG);
    face[ACC_CAL_Z_UP][0] = INFINITY;
    CHECK_EQ(acc_cal_solve(face, &c, NULL, NULL), ACC_CAL_E_ARG);
    CHECK(!c.valid);
}

TEST_CASE(without_a_valid_calibration_a_reading_passes_unchanged)
{
    const float in[3] = {0.1f, -0.2f, 0.97f};
    float out[3];
    acc_cal_apply(NULL, in, out);
    for (int a = 0; a < 3; ++a) {
        CHECK_FEQ(out[a], in[a]);
    }
    acc_cal_t c;
    acc_cal_identity(&c);
    c.off[0] = 0.5f;  /* not valid: ignored */
    acc_cal_apply(&c, in, out);
    for (int a = 0; a < 3; ++a) {
        CHECK_FEQ(out[a], in[a]);
    }
    c.valid = true;
    c.scale[0] = 0.5f;
    float io[3] = {1.5f, 2.0f, 3.0f};
    acc_cal_apply(&c, io, io);  /* in place */
    CHECK_FEQ(io[0], 2.0f);
    CHECK_FEQ(io[1], 2.0f);
    CHECK_FEQ(io[2], 3.0f);
}

TEST_CASE(a_face_gathers_mean_and_spread_over_all_three_axes)
{
    acc_cal_face_t f;
    acc_cal_face_reset(&f);
    float m[3];
    CHECK(!acc_cal_face_mean(&f, m));
    CHECK_FEQ(acc_cal_face_spread(&f), 0.0f);
    const float s1[3] = {0.010f, -0.020f, 1.000f};
    acc_cal_face_add(&f, s1);
    CHECK_FEQ(acc_cal_face_spread(&f), 0.0f);
    /* 500 samples, 2s at 250Hz, Z wandering ±2mg: still. */
    acc_cal_face_reset(&f);
    for (int i = 0; i < 500; ++i) {
        const float d = (i % 2) == 0 ? 0.002f : -0.002f;
        const float s[3] = {0.010f, -0.020f, 1.000f + d};
        acc_cal_face_add(&f, s);
    }
    CHECK_EQ(f.n, 500u);
    CHECK(acc_cal_face_mean(&f, m));
    CHECK_NEAR(m[0], 0.010, 1e-5);
    CHECK_NEAR(m[1], -0.020, 1e-5);
    CHECK_NEAR(m[2], 1.000, 1e-5);
    CHECK_NEAR(acc_cal_face_spread(&f), 0.004, 1e-6);
    CHECK(acc_cal_face_spread(&f) < ACC_CAL_STILL_G);
    /* One sample off by 6mg on X: not still, whichever axis moves. */
    const float jolt[3] = {0.016f, -0.020f, 1.000f};
    acc_cal_face_add(&f, jolt);
    CHECK_NEAR(acc_cal_face_spread(&f), 0.006, 1e-6);
    CHECK(acc_cal_face_spread(&f) >= ACC_CAL_STILL_G);
    /* A low one on Y too. */
    const float dip[3] = {0.010f, -0.030f, 1.000f};
    acc_cal_face_add(&f, dip);
    CHECK_NEAR(acc_cal_face_spread(&f), 0.010, 1e-6);
}

int main(void)
{
    RUN(an_ideal_part_solves_to_offset_0_and_scale_1);
    RUN(the_datasheets_worst_offsets_and_scales_come_back_exactly);
    RUN(a_face_whose_calibrated_g_is_off_by_more_than_2_percent_is_refused);
    RUN(a_face_on_the_wrong_side_or_too_weak_is_refused_by_its_index);
    RUN(an_offset_or_scale_out_of_range_is_refused_by_its_axis);
    RUN(null_and_values_that_are_not_finite_are_refused);
    RUN(without_a_valid_calibration_a_reading_passes_unchanged);
    RUN(a_face_gathers_mean_and_spread_over_all_three_axes);
    return test_summary("acc_cal");
}
