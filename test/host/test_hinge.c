/**
 * @file
 * @brief The angle node's deflection maths (shared/bench/hinge.c), with its
 *         calibration (shared/bench/acc_cal.c) and the QMI8658's FIFO parse
 *         (shared/sense/qmi8658.c) in front of it.
 *
 * Gravity in the board's frame is made here by rotation matrices, not by
 * the formulas under test: the board tilted so its hinge rises by an
 * elevation, then turned about the hinge by a deflection.
 *
 * The failures this is about: an angle that drifts with the hinge's
 * elevation, the wrong sign on one axis, a steep hinge measured instead of
 * refused, offset and scale errors left in the angle, a jump at ±180°, and
 * a frame that averages the wrong samples.
 *
 * A hinge 5° off its axis reads a deflection of 30° 0.096° low when level,
 * and 0.54° low at an elevation of 30° after a ZERO.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <math.h>

#include "acc_cal.h"
#include "hinge.h"
#include "hinge_sim.h"
#include "qmi8658.h"

#define PI 3.14159265358979323846
#define D2R (PI / 180.0)

typedef struct {
    double m[3][3];
} m3_t;

/* The rotation by @p deg about the unit vector @p u (Rodrigues). */
static m3_t rot(const double u[3], double deg)
{
    const double c = cos(deg * D2R);
    const double s = sin(deg * D2R);
    const double t = 1.0 - c;
    m3_t r;
    r.m[0][0] = c + u[0] * u[0] * t;
    r.m[0][1] = u[0] * u[1] * t - u[2] * s;
    r.m[0][2] = u[0] * u[2] * t + u[1] * s;
    r.m[1][0] = u[1] * u[0] * t + u[2] * s;
    r.m[1][1] = c + u[1] * u[1] * t;
    r.m[1][2] = u[1] * u[2] * t - u[0] * s;
    r.m[2][0] = u[2] * u[0] * t - u[1] * s;
    r.m[2][1] = u[2] * u[1] * t + u[0] * s;
    r.m[2][2] = c + u[2] * u[2] * t;
    return r;
}

static m3_t mul(const m3_t *a, const m3_t *b)
{
    m3_t r;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            r.m[i][j] = 0.0;
            for (int k = 0; k < 3; ++k) {
                r.m[i][j] += a->m[i][k] * b->m[k][j];
            }
        }
    }
    return r;
}

/*
 * What the accelerometer reads, in g, for a board whose hinge lies in its
 * plane at @p mis_deg from the board's @p axis (turned about Z), with the
 * hinge raised @p elev_deg above horizontal and the board turned
 * @p defl_deg about the hinge.  At rest the board lies flat, Z up, and
 * reads +1g on Z.
 */
static void board_g(hinge_axis_t axis, double mis_deg, double elev_deg,
                    double defl_deg, float g[3])
{
    const double z[3] = {0.0, 0.0, 1.0};
    const double base = axis == HINGE_AXIS_X ? 0.0 : 90.0;
    const double a = (base + mis_deg) * D2R;
    /* The hinge in the board's frame, and the board-to-world rotation. */
    const double h[3] = {cos(a), sin(a), 0.0};
    /* Raise the hinge: turn the board about the horizontal line across
     * the hinge, so the hinge's end climbs by elev_deg. */
    const double across[3] = {sin(a), -cos(a), 0.0};
    const m3_t lift = rot(across, elev_deg);
    double hw[3];
    for (int i = 0; i < 3; ++i) {
        hw[i] = lift.m[i][0] * h[0] + lift.m[i][1] * h[1] + lift.m[i][2] * h[2];
    }
    const m3_t turn = rot(hw, defl_deg);
    const m3_t b2w = mul(&turn, &lift);
    /* Gravity's reading is +1g up in the world; the board sees b2w^T z. */
    for (int i = 0; i < 3; ++i) {
        g[i] = (float)(b2w.m[0][i] * z[0] + b2w.m[1][i] * z[1] +
                       b2w.m[2][i] * z[2]);
    }
}

static double ang_err(double got, double want)
{
    double d = fmod(got - want + 540.0, 360.0) - 180.0;
    return fabs(d);
}

TEST_CASE(the_board_model_climbs_and_turns_the_way_it_says)
{
    float g[3];
    board_g(HINGE_AXIS_X, 0.0, 0.0, 0.0, g);
    CHECK_NEAR(g[2], 1.0, 1e-7);
    /* The X end raised 30°: X reads +sin 30°. */
    board_g(HINGE_AXIS_X, 0.0, 30.0, 0.0, g);
    CHECK_NEAR(g[0], 0.5, 1e-6);
    CHECK_NEAR(g[2], cos(30.0 * D2R), 1e-6);
    /* A right-hand turn about +X by 90°: +Y points up. */
    board_g(HINGE_AXIS_X, 0.0, 0.0, 90.0, g);
    CHECK_NEAR(g[1], 1.0, 1e-6);
    /* About +Y by 90°: -X points up. */
    board_g(HINGE_AXIS_Y, 0.0, 0.0, 90.0, g);
    CHECK_NEAR(g[0], -1.0, 1e-6);
}

TEST_CASE(turns_about_x_and_y_read_exactly_at_every_elevation_to_80_degrees)
{
    for (int axis = 0; axis < 2; ++axis) {
        for (int e = 0; e <= 80; e += 10) {
            for (int d = -175; d <= 180; d += 5) {
                float g[3];
                board_g((hinge_axis_t)axis, 0.0, e, d, g);
                hinge_t h;
                hinge_from_g(g, &h);
                const double tol = 0.002 / cos(e * D2R);
                const float got = hinge_angle(&h, (hinge_axis_t)axis);
                if (ang_err(got, d) > tol) {
                    T_FAIL("axis %d elev %d defl %d: got %.4f", axis, e, d,
                           (double)got);
                }
                CHECK(got >= -180.0f && got < 180.0f);
                CHECK_NEAR(hinge_q(&h, (hinge_axis_t)axis), cos(e * D2R),
                           1e-5);
                /* 60° is the edge itself (q 0.5g); its case has its
                 * own test. */
                const bool steep = axis == 0 ? h.steep_x : h.steep_y;
                if (e != 60) {
                    CHECK_EQ(steep, e > 60);
                }
            }
        }
    }
}

TEST_CASE(a_steep_hinge_is_refused_under_0g5_and_amber_under_0g87)
{
    float g[3];
    hinge_t h;
    board_g(HINGE_AXIS_X, 0.0, 59.9, 20.0, g);
    hinge_from_g(g, &h);
    CHECK(!h.steep_x);
    CHECK_EQ(hinge_grade(h.qx), HINGE_STEEP);
    board_g(HINGE_AXIS_X, 0.0, 60.1, 20.0, g);
    hinge_from_g(g, &h);
    CHECK(h.steep_x);
    CHECK_EQ(hinge_grade(h.qx), HINGE_TOO_STEEP);
    board_g(HINGE_AXIS_Y, 0.0, 29.0, -20.0, g);
    hinge_from_g(g, &h);
    CHECK_EQ(hinge_grade(h.qy), HINGE_GOOD);
    board_g(HINGE_AXIS_Y, 0.0, 31.0, -20.0, g);
    hinge_from_g(g, &h);
    CHECK_EQ(hinge_grade(h.qy), HINGE_STEEP);
    /* Vertical: gravity along the hinge, nothing to measure. */
    board_g(HINGE_AXIS_Y, 0.0, 90.0, 10.0, g);
    hinge_from_g(g, &h);
    CHECK(h.qy < 1e-6f);
    CHECK(h.steep_y);
    CHECK(!h.steep_x);
    /* The edges themselves. */
    CHECK_EQ(hinge_grade(0.50f), HINGE_STEEP);
    CHECK_EQ(hinge_grade(0.4999f), HINGE_TOO_STEEP);
    CHECK_EQ(hinge_grade(0.87f), HINGE_GOOD);
    CHECK_EQ(hinge_grade(0.8699f), HINGE_STEEP);
    CHECK_EQ(hinge_grade(1.2f), HINGE_GOOD);
    CHECK_EQ(hinge_grade(NAN), HINGE_TOO_STEEP);
}

/* The angle of @p axis after a ZERO at rest, as the panel's ZERO takes
 * it: a raised hinge off its axis reads a rest angle of
 * atan(tan e x sin δ), which the ZERO removes. */
static double zeroed(hinge_axis_t axis, double mis, double elev, double defl)
{
    float g[3];
    hinge_t h0;
    hinge_t h;
    board_g(axis, mis, elev, 0.0, g);
    hinge_from_g(g, &h0);
    board_g(axis, mis, elev, defl, g);
    hinge_from_g(g, &h);
    return hinge_rel_deg(hinge_angle(&h, axis), hinge_angle(&h0, axis));
}

TEST_CASE(a_hinge_5_degrees_off_its_axis_reads_30_degrees_within_0_1_when_level)
{
    /* The error at δ = 5° and 30° deflection, by elevation: 0.096° flat,
     * then it grows about as tan e (hinge.h). */
    const double want[5] = {0.096, 0.285, 0.536, 0.931, 1.734};
    for (int axis = 0; axis < 2; ++axis) {
        for (int i = 0; i < 5; ++i) {
            const double e = 15.0 * i;
            const double up = zeroed((hinge_axis_t)axis, 5.0, e, 30.0);
            const double dn = zeroed((hinge_axis_t)axis, -5.0, e, -30.0);
            CHECK_NEAR(30.0 - up, want[i], 0.002);
            CHECK_NEAR(30.0 + dn, want[i], 0.002);
        }
        CHECK(30.0 - zeroed((hinge_axis_t)axis, 5.0, 0.0, 30.0) < 0.1);
        /* Small deflections stay small: 5° reads within 0.05°. */
        CHECK(fabs(zeroed((hinge_axis_t)axis, 5.0, 30.0, 5.0) - 5.0) < 0.05);
    }
    /* Flat: atan(tan 30° x cos 5°) = 29.904°, no ZERO needed. */
    float g[3];
    hinge_t h;
    board_g(HINGE_AXIS_X, 5.0, 0.0, 30.0, g);
    hinge_from_g(g, &h);
    CHECK_NEAR(h.ang_x, atan(tan(30.0 * D2R) * cos(5.0 * D2R)) / D2R, 1e-3);
    CHECK(30.0 - h.ang_x > 0.09);
    /* Raised 30°, the rest angle before the ZERO. */
    board_g(HINGE_AXIS_X, 5.0, 30.0, 0.0, g);
    hinge_from_g(g, &h);
    CHECK_NEAR(h.ang_x, atan(tan(30.0 * D2R) * sin(5.0 * D2R)) / D2R, 1e-3);
}

/* A part with offsets and scales near the datasheet's worst (Table 7). */
static const float k_off[3] = {0.100f, -0.080f, 0.100f};
static const float k_sc[3] = {1.06f, 0.95f, 1.04f};

static void part_reads(const float truth[3], float out[3])
{
    for (int a = 0; a < 3; ++a) {
        out[a] = truth[a] * k_sc[a] + k_off[a];
    }
}

TEST_CASE(offset_and_scale_errors_leave_the_angle_after_calibration)
{
    float face[ACC_CAL_FACES][3];
    for (int f = 0; f < ACC_CAL_FACES; ++f) {
        float t[3] = {0.0f, 0.0f, 0.0f};
        t[f / 2] = (f % 2) == 0 ? 1.0f : -1.0f;
        part_reads(t, face[f]);
    }
    acc_cal_t cal;
    CHECK_EQ(acc_cal_solve(face, &cal, NULL, NULL), ACC_CAL_OK);
    double worst_raw = 0.0;
    double worst_cal = 0.0;
    for (int axis = 0; axis < 2; ++axis) {
        for (int e = 0; e <= 60; e += 30) {
            for (int d = -45; d <= 45; d += 15) {
                float t[3];
                float r[3];
                board_g((hinge_axis_t)axis, 0.0, e, d, t);
                part_reads(t, r);
                hinge_t raw;
                hinge_t fixed;
                CHECK(hinge_frame((const float (*)[3])r, 1u, NULL, &raw));
                CHECK(hinge_frame((const float (*)[3])r, 1u, &cal, &fixed));
                const double er = ang_err(hinge_angle(&raw, (hinge_axis_t)axis), d);
                const double ec =
                    ang_err(hinge_angle(&fixed, (hinge_axis_t)axis), d);
                worst_raw = er > worst_raw ? er : worst_raw;
                worst_cal = ec > worst_cal ? ec : worst_cal;
                CHECK_NEAR(hinge_q(&fixed, (hinge_axis_t)axis), cos(e * D2R),
                           1e-4);
            }
        }
    }
    CHECK(worst_raw > 3.0);
    CHECK(worst_cal < 0.01);
    /* The plan's example: 0.1g on Z alone turns 30° into 27.4°. */
    const float z_only[3] = {0.0f, 0.5f, (float)cos(30.0 * D2R) + 0.1f};
    hinge_t h;
    hinge_from_g(z_only, &h);
    CHECK_NEAR(h.ang_x, 27.4, 0.05);
}

TEST_CASE(angles_wrap_at_plus_minus_180_and_quantise_to_0_01_degrees)
{
    CHECK_FEQ(hinge_wrap_deg(180.0f), -180.0f);
    CHECK_FEQ(hinge_wrap_deg(-180.0f), -180.0f);
    CHECK_FEQ(hinge_wrap_deg(540.0f), -180.0f);
    CHECK_FEQ(hinge_wrap_deg(-190.0f), 170.0f);
    CHECK_FEQ(hinge_wrap_deg(190.0f), -170.0f);
    CHECK_FEQ(hinge_wrap_deg(0.0f), 0.0f);
    CHECK_NEAR(hinge_wrap_deg(359.5f), -0.5, 1e-4);
    CHECK_NEAR(hinge_wrap_deg(-725.0f), -5.0, 1e-4);
    /* Just under -180°: rounds onto the range, never 180°. */
    const float under = nextafterf(-180.0f, -1000.0f);
    CHECK(hinge_wrap_deg(under) >= -180.0f && hinge_wrap_deg(under) < 180.0f);
    for (float x = -1.0e-3f; x < 1.0e-3f; x += 1.0e-5f) {
        const float w = hinge_wrap_deg(x - 180.0f);
        CHECK(w >= -180.0f && w < 180.0f);
    }
    /* Upside down: atan2 gives +180°, the frame -180°. */
    const float flip[3] = {0.0f, 0.0f, -1.0f};
    hinge_t h;
    hinge_from_g(flip, &h);
    CHECK_FEQ(h.ang_x, -180.0f);
    CHECK_FEQ(h.ang_y, -180.0f);
    /* Through 180° the angle steps from +179.x to -179.x, no jump in
     * size. */
    float g[3];
    board_g(HINGE_AXIS_X, 0.0, 0.0, 179.0, g);
    hinge_from_g(g, &h);
    CHECK_NEAR(h.ang_x, 179.0, 1e-3);
    board_g(HINGE_AXIS_X, 0.0, 0.0, 181.0, g);
    hinge_from_g(g, &h);
    CHECK_NEAR(h.ang_x, -179.0, 1e-3);
    /* The node's own ZERO across the seam. */
    CHECK_NEAR(hinge_rel_deg(-170.0f, 170.0f), 20.0, 1e-4);
    CHECK_NEAR(hinge_rel_deg(170.0f, -170.0f), -20.0, 1e-4);
    CHECK_NEAR(hinge_rel_deg(12.5f, 2.5f), 10.0, 1e-4);
    /* 0.01° steps: -18000 to 17999. */
    CHECK_EQ(hinge_cdeg(0.0f), 0);
    CHECK_EQ(hinge_cdeg(-0.004f), 0);
    CHECK_EQ(hinge_cdeg(12.34f), 1234);
    CHECK_EQ(hinge_cdeg(-12.34f), -1234);
    CHECK_EQ(hinge_cdeg(372.34f), 1234);
    CHECK_EQ(hinge_cdeg(179.99f), 17999);
    CHECK_EQ(hinge_cdeg(179.996f), -18000);
    CHECK_EQ(hinge_cdeg(180.0f), -18000);
    CHECK_EQ(hinge_cdeg(-180.0f), -18000);
    CHECK_EQ(hinge_cdeg(-179.99f), -17999);
    /* 0.0001g steps. */
    CHECK_EQ(hinge_q_steps(1.0f), 10000);
    CHECK_EQ(hinge_q_steps(0.5f), 5000);
    CHECK_EQ(hinge_q_steps(0.87f), 8700);
    CHECK_EQ(hinge_q_steps(6.5534f), 65534);
    CHECK_EQ(hinge_q_steps(7.0f), 65535);
    CHECK_EQ(hinge_q_steps(0.0f), 0);
    CHECK_EQ(hinge_q_steps(-1.0f), 0);
    CHECK_EQ(hinge_q_steps(NAN), 0);
}

TEST_CASE(a_frame_is_the_mean_of_its_window_then_the_angles)
{
    /* 5 samples of 30° about X, with ±3mg of symmetric noise. */
    float g0[3];
    board_g(HINGE_AXIS_X, 0.0, 0.0, 30.0, g0);
    float s[5][3];
    const float noise[5] = {0.003f, -0.003f, 0.001f, -0.001f, 0.0f};
    for (int i = 0; i < 5; ++i) {
        for (int a = 0; a < 3; ++a) {
            s[i][a] = g0[a] + noise[(i + a) % 5];
        }
    }
    float m[3];
    CHECK(hinge_mean((const float (*)[3])s, 5u, m));
    for (int a = 0; a < 3; ++a) {
        CHECK_NEAR(m[a], g0[a], 1e-6);
    }
    hinge_t h;
    CHECK(hinge_frame((const float (*)[3])s, 5u, NULL, &h));
    CHECK_NEAR(h.ang_x, 30.0, 1e-3);
    CHECK_NEAR(h.qx, 1.0, 1e-5);
    /* A not-valid calibration is none. */
    acc_cal_t none;
    acc_cal_identity(&none);
    none.off[2] = 0.5f;
    hinge_t h2;
    CHECK(hinge_frame((const float (*)[3])s, 5u, &none, &h2));
    CHECK_FEQ(h2.ang_x, h.ang_x);
    /* Refusals. */
    CHECK(!hinge_mean((const float (*)[3])s, 0u, m));
    CHECK(!hinge_mean(NULL, 5u, m));
    CHECK(!hinge_mean((const float (*)[3])s, 5u, NULL));
    CHECK(!hinge_frame((const float (*)[3])s, 0u, NULL, &h));
    CHECK(!hinge_frame((const float (*)[3])s, 5u, NULL, NULL));
}

TEST_CASE(fifo_bytes_through_calibration_give_the_deflection)
{
    /* 5 samples at 250Hz, -20° about Y with the hinge raised 30°, on the
     * part of the calibration case, encoded as the FIFO gives them. */
    float t[3];
    float r[3];
    board_g(HINGE_AXIS_Y, 0.0, 30.0, -20.0, t);
    part_reads(t, r);
    uint8_t b[5 * QMI8658_ACC_FRAME];
    size_t n = 0;
    for (int i = 0; i < 5; ++i) {
        for (int a = 0; a < 3; ++a) {
            const long v = lroundf(r[a] * 16384.0f) + (i - 2);
            const uint16_t u = (uint16_t)(int16_t)v;
            b[n++] = (uint8_t)(u & 0xFFu);
            b[n++] = (uint8_t)(u >> 8);
        }
    }
    qmi8658_raw3_t raw[8];
    const size_t k = qmi8658_fifo_parse_acc(b, n, raw, 8u);
    CHECK_EQ(k, 5u);
    float g[8][3];
    for (size_t i = 0; i < k; ++i) {
        CHECK(!qmi8658_clipped(&raw[i]));
        qmi8658_acc_g(&raw[i], QMI8658_AFS_2G, g[i]);
    }
    float face[ACC_CAL_FACES][3];
    for (int f = 0; f < ACC_CAL_FACES; ++f) {
        float ft[3] = {0.0f, 0.0f, 0.0f};
        ft[f / 2] = (f % 2) == 0 ? 1.0f : -1.0f;
        part_reads(ft, face[f]);
    }
    acc_cal_t cal;
    CHECK_EQ(acc_cal_solve(face, &cal, NULL, NULL), ACC_CAL_OK);
    hinge_t h;
    CHECK(hinge_frame((const float (*)[3])g, k, &cal, &h));
    /* One LSB is 61µg: well under 0.01° at q = 0.87g. */
    CHECK_NEAR(h.ang_y, -20.0, 0.01);
    CHECK_NEAR(h.qy, cos(30.0 * D2R), 1e-3);
    CHECK_EQ(hinge_grade(h.qy), HINGE_STEEP);
    CHECK(!h.steep_y);
}

/* Gravity's direction out of the two angles, every stand but near vertical,
 * upside down too. */
TEST_CASE(gravity_comes_back_out_of_the_two_angles)
{
    for (int a = -170; a <= 180; a += 7) {
        for (int b = -80; b <= 80; b += 5) {
            const float r = 0.01745329252f;
            const float g[3] = { sinf((float)b * r),
                                 cosf((float)b * r) * sinf((float)a * r),
                                 cosf((float)b * r) * cosf((float)a * r) };
            hinge_t h;
            hinge_from_g(g, &h);
            float o[3] = { 9.0f, 9.0f, 9.0f };
            if (hinge_gravity(h.ang_x, h.ang_y, o)) {
                for (int i = 0; i < 3; ++i) {
                    CHECK_NEAR(o[i], g[i], 0.0005f);
                }
            } else {
                CHECK(fabsf(g[2]) < 0.0501f);
                CHECK_NEAR(o[0], 9.0f, 0.0f);
            }
        }
    }
}

/* The hinge a turn was about: its way off the X axis and over level, the turn
 * itself and the stand before, for a wing, a V tail and near a fin; a turn too
 * small shows none.  The angle about that line is the surface's own. */
TEST_CASE(a_turn_shows_its_hinge)
{
    for (int up = 0; up <= 60; up += 10) {
        for (int off = -85; off <= 90; off += 5) {
            for (int chord = -40; chord <= 40; chord += 20) {
                float g[3], k[3], deg = 0.0f, deg2 = 0.0f;
                hinge_line_t h;
                hinge_sim_g((float)up, (float)chord, (float)off, g);
                hinge_sim_g((float)up, (float)chord + 10.0f, (float)off, k);
                hinge_line(g, 1u, k, 1u, &h);
                CHECK(h.known);
                CHECK(h.off_deg >= -45.0f && h.off_deg < 135.0f);
                /* The node's X axis is off by off, so the hinge by -off. */
                const float d = hinge_wrap_deg(2.0f * (h.off_deg + (float)off))
                                / 2.0f;
                CHECK_NEAR(d, 0.0f, 0.05f);
                CHECK_NEAR(h.up_deg, (float)up, 0.1f);
                CHECK_NEAR(fabsf(h.turn_deg), 10.0f, 0.01f);
                CHECK_NEAR(fabsf(h.chord_deg), fabsf((float)chord), 0.05f);
                CHECK(hinge_about(g, h.off_deg, &deg));
                CHECK_NEAR(hinge_wrap_deg(2.0f * (h.chord_deg - deg)), 0.0f,
                           0.05f);
                CHECK(hinge_about(k, h.off_deg, &deg2));
                CHECK_NEAR(deg2 - deg, h.turn_deg, 0.01f);
            }
        }
    }
    /* Along an axis it is that axis' angle, with its sign. */
    float g[3], deg = 0.0f;
    hinge_t axis;
    hinge_sim_g(20.0f, 33.0f, 12.0f, g);
    hinge_from_g(g, &axis);
    CHECK(hinge_about(g, 0.0f, &deg));
    CHECK_NEAR(deg, axis.ang_x, 0.001f);
    CHECK(hinge_about(g, 90.0f, &deg));
    CHECK_NEAR(deg, axis.ang_y, 0.001f);
    /* No angle about a hinge over 63°. */
    hinge_sim_g(62.9f, 0.0f, 0.0f, g);
    CHECK(hinge_about(g, 0.0f, &deg));
    hinge_sim_g(63.6f, 0.0f, 0.0f, g);
    deg = 7.0f;
    CHECK(!hinge_about(g, 0.0f, &deg));
    CHECK_NEAR(deg, 7.0f, 0.0f);
    hinge_line_t h;
    const float flat[3] = { 0.0f, 0.0f, 1.0f };
    const float little[3] = { 0.0f, 0.0104f, 1.0f };
    const float enough[3] = { 0.0f, 0.0106f, 1.0f };
    hinge_line(flat, 1u, little, 1u, &h);
    CHECK(!h.known);
    hinge_line(flat, 1u, enough, 1u, &h);
    CHECK(h.known);
    CHECK_NEAR(h.off_deg, 0.0f, 0.1f);
}

/* The error told for a line holds: 95% of 2000 noisy first moves show the line
 * within it, and a throw read about a line that is off by it misses by what
 * hinge_line_miss() says. */
TEST_CASE(the_error_told_for_a_line_holds)
{
    hinge_noise_seed(11u);
    for (int up = 0; up <= 60; up += 15) {
        for (int chord = -20; chord <= 20; chord += 20) {
            float g[3], k[3];
            hinge_line_t h, n;
            hinge_sim_g((float)up, (float)chord, 7.0f, g);
            hinge_sim_g((float)up, (float)chord + 3.0f, 7.0f, k);
            hinge_line(g, 1u, k, 1u, &h);
            unsigned in = 0u;
            for (int i = 0; i < 2000; ++i) {
                float a[2], b[2], p[3], q[3];
                (void)hinge_sim_read(g, HINGE_NOISE_G, a);
                (void)hinge_sim_read(k, HINGE_NOISE_G, b);
                CHECK(hinge_gravity(a[0], a[1], p));
                CHECK(hinge_gravity(b[0], b[1], q));
                hinge_line(p, 1u, q, 1u, &n);
                in += fabsf(n.off_deg - h.off_deg) <= h.err_deg ? 1u : 0u;
            }
            if (in < 1860u) {
                T_FAIL("hinge %d, chord %d: %u of 2000 within %.2f", up, chord,
                       in, (double)h.err_deg);
            }
            hinge_line_t many;
            hinge_line(g, 9u, k, 9u, &many);
            CHECK_NEAR(many.err_deg, h.err_deg / 3.0f, 0.1f);
            float most = 0.0f;
            for (int way = -1; way <= 1; way += 2) {
                for (int side = -1; side <= 1; side += 2) {
                    float e[3], z0 = 0.0f, z1 = 0.0f;
                    const float off = h.off_deg + (float)side * many.err_deg;
                    hinge_sim_g((float)up, (float)(chord + way * 20), 7.0f, e);
                    CHECK(hinge_about(g, off, &z0));
                    CHECK(hinge_about(e, off, &z1));
                    const float miss = fabsf(fabsf(z1 - z0) - 20.0f);
                    most = miss > most ? miss : most;
                }
            }
            CHECK_NEAR(hinge_line_miss(&many, 20.0f), most, 0.01f + 0.1f * most);
        }
    }
}

int main(void)
{
    RUN(the_board_model_climbs_and_turns_the_way_it_says);
    RUN(turns_about_x_and_y_read_exactly_at_every_elevation_to_80_degrees);
    RUN(a_steep_hinge_is_refused_under_0g5_and_amber_under_0g87);
    RUN(a_hinge_5_degrees_off_its_axis_reads_30_degrees_within_0_1_when_level);
    RUN(offset_and_scale_errors_leave_the_angle_after_calibration);
    RUN(angles_wrap_at_plus_minus_180_and_quantise_to_0_01_degrees);
    RUN(a_frame_is_the_mean_of_its_window_then_the_angles);
    RUN(fifo_bytes_through_calibration_give_the_deflection);
    RUN(gravity_comes_back_out_of_the_two_angles);
    RUN(a_turn_shows_its_hinge);
    RUN(the_error_told_for_a_line_holds);
    return test_summary("hinge");
}
