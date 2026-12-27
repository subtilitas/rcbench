/**
 * @file
 * @brief The angle role's pure decisions
 *         (firmware/node/main/sensor/node_ang_policy.c).
 *
 * The failures this is about: a node ZERO that fights the panel's while
 * linked, a frame without NO_YAW or with UNCAL missing on a node that has
 * no calibration (RUDDER AUTO then trusts it), a steep axis not flagged,
 * a FIFO command that never answers and stops every frame, a calibration
 * record that comes back corrupted and is applied, and a face of the
 * calibration taken while the board still moved.  The node frame: a board
 * whose QMI8658 lies turned against the 1.85's reads the same physical
 * deflection with the other sign or on the other axis, and a calibration
 * taken in its chip axes is applied in the node frame.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "node_ang_policy.h"

#include <math.h>
#include <stdio.h>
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
    CHECK_EQ(nang_zero_local(&z, true, &h, false), NANG_ZERO_LINKED);
    CHECK(!z.set);
    CHECK_NEAR(nang_shown(&z, &h, HINGE_AXIS_X), 12.0f, 0.01f);
    CHECK_EQ(nang_zero_local(&z, false, &h, false), NANG_ZERO_TAKEN);
    CHECK(z.set);
    CHECK_NEAR(nang_shown(&z, &h, HINGE_AXIS_X), 0.0f, 0.01f);
    const hinge_t h2 = about_x(20.0f);
    CHECK_NEAR(nang_shown(&z, &h2, HINGE_AXIS_X), 8.0f, 0.01f);
    CHECK_EQ(nang_zero_local(&z, false, NULL, false), NANG_ZERO_NO_FRAME);
}

TEST_CASE(the_panels_zero_is_taken_linked_or_not)
{
    nang_zero_t z;
    nang_zero_init(&z);
    const hinge_t h = about_x(-170.0f);
    CHECK_EQ(nang_zero_panel(&z, &h, false), NANG_ZERO_TAKEN);
    const hinge_t h2 = about_x(175.0f);   /* across the wrap */
    CHECK_NEAR(nang_shown(&z, &h2, HINGE_AXIS_X), -15.0f, 0.01f);
    CHECK_EQ(nang_zero_panel(&z, NULL, false), NANG_ZERO_NO_FRAME);
}

TEST_CASE(a_frame_always_says_no_yaw_and_flags_what_holds)
{
    const hinge_t h = about_x(30.0f);
    nang_frame_in_t in = { 7u, 123456u, 5u, false, false, false, 31.6f, false, 0, false };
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
    nang_frame_in_t in = { 0u, 0u, 5u, false, true, false, 20.0f, false, 0, false };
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
    nang_frame_in_t in = { 0u, 0u, 0u, false, true, false, 20.0f, false, 0, false };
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

TEST_CASE(the_fifo_read_tries_05h_then_the_registers_never_0Dh)
{
    nang_rd_t r;
    nang_rd_init(&r);
    CHECK_EQ(nang_rd_cmd(&r), 0x05u);
    for (unsigned k = 1u; k < NANG_RD_TRIES; ++k) {
        CHECK(!nang_rd_result(&r, false));
        CHECK_EQ(nang_rd_cmd(&r), 0x05u);
    }
    /* The 5th miss: the registers.  0Dh configures the pedometer on the
     * QMI8658A (Rev A Table 28) and is never sent. */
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
    for (unsigned k = 0u; k < 3u * NANG_RD_TRIES; ++k) {
        (void)nang_rd_result(&r, false);
        CHECK(nang_rd_cmd(&r) != 0x0Du);
    }
    CHECK_EQ(nang_rd_cmd(&r), 0u);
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
    const float tilt[3] = { 1.0f, 0.009f, 0.0f };      /* 9mg on Y */
    uint32_t t = feed(&k, g, 50u, 0.0f, 0u, 4u);       /* 0 to 196ms */
    t = feed(&k, tilt, 50u, 0.0f, t, 4u);              /* 200 to 396ms */
    CHECK_EQ(nang_cal_take(&k, 400u), NANG_FACE_SHAKY);
    CHECK_EQ(k.have, 0u);
    uint16_t mg = 0u;
    CHECK_EQ(nang_cal_why(&k, 400u, &mg), NANG_FACE_SHAKY);
    CHECK_EQ(mg, 9u);
    CHECK_EQ(nang_cal_why(&k, 400u + NANG_WHY_MS - 1u, NULL),
             NANG_FACE_SHAKY);
    CHECK_EQ(nang_cal_why(&k, 400u + NANG_WHY_MS, NULL), NANG_FACE_NONE);
    feed(&k, g, 501u, 0.001f, t, 4u);                  /* 400 to 2400ms */
    CHECK_EQ(nang_cal_take(&k, 2399u), NANG_FACE_BUSY);  /* from 400ms */
    /* 2400ms opened a block of 1 sample: it waits for more. */
    CHECK_EQ(nang_cal_take(&k, 2400u), NANG_FACE_BUSY);
    feed(&k, g, 9u, 0.001f, 2404u, 4u);                /* to 2436ms */
    CHECK_EQ(nang_cal_take(&k, 2436u), NANG_FACE_TAKEN);
    CHECK_EQ(nang_cal_why(&k, 2436u, NULL), NANG_FACE_NONE);  /* no face */
    /* A tilt under NANG_STILL_G: still. */
    CHECK(nang_cal_begin(&k, ACC_CAL_X_DN, 5000u));
    CHECK_EQ(nang_cal_why(&k, 5000u, NULL), NANG_FACE_NONE);
    const float dn[3] = { -1.0f, 0.0f, 0.0f };
    const float dn7[3] = { -1.0f, 0.007f, 0.0f };
    t = feed(&k, dn, 250u, 0.0f, 5000u, 4u);
    (void)feed(&k, dn7, 260u, 0.0f, t, 4u);             /* to 7036ms */
    CHECK_NEAR(nang_cal_spread(&k), 0.007f, 1e-4f);
    CHECK_EQ(nang_cal_take(&k, 7036u), NANG_FACE_TAKEN);
}

/* ------------------------------------------------ a simulated QMI8658 */

/** A seeded generator: xorshift32, then Box-Muller. */
typedef struct {
    uint32_t s;      /* the state, never 0 */
    float    spare;  /* the second normal of a pair */
    bool     have;   /* spare holds one */
} sim_rng_t;

static uint32_t sim_u32(sim_rng_t *r)
{
    uint32_t x = r->s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    r->s = x;
    return x;
}

/** A uniform number in (0, 1]. */
static float sim_unit(sim_rng_t *r)
{
    return ((float)(sim_u32(r) >> 8) + 1.0f) / 16777216.0f;
}

/** A normal number, mean 0, standard deviation 1. */
static float sim_normal(sim_rng_t *r)
{
    if (r->have) {
        r->have = false;
        return r->spare;
    }
    const float m = sqrtf(-2.0f * logf(sim_unit(r)));
    const float a = 6.2831853f * sim_unit(r);
    r->spare = m * sinf(a);
    r->have = true;
    return m * cosf(a);
}

/** The node on the table or in a hand: 250Hz samples of 1g on Z, noise,
 *  16,384 LSB/g, read in FIFO batches every 20ms (+-2ms), each batch's
 *  samples stamped with the read's time, as node_ang.c frame() does. */
typedef struct {
    sim_rng_t rng;
    float     noise_g;     /* white noise per axis, rms, g */
    float     lpf;         /* the first-order low-pass's coefficient, 0
                              off */
    float     y[3];        /* its state */
    float     trem_g;      /* tremor amplitude, g */
    float     trem_hz;     /* tremor frequency, Hz */
    float     wander_g;    /* a slow sway's amplitude, g */
    uint32_t  n;           /* samples made */
} sim_t;

/** The share of white noise's rms the filter passes: sqrt(a / (2 - a))
 *  for its coefficient a = 0.2045. */
#define SIM_LPF_RMS 0.3375f

static void sim_init(sim_t *m, uint32_t seed, float noise_g, bool lpf)
{
    memset(m, 0, sizeof *m);
    m->rng.s = seed * 2654435761u + 1u;
    m->noise_g = noise_g;
    /* 9.1Hz at 250Hz: 1 - exp(-2 pi 9.1 / 250) */
    m->lpf = lpf ? 0.2045f : 0.0f;
}

/** The next 250Hz sample, g. */
static void sim_sample(sim_t *m, float g[3])
{
    static const float k_base[3] = { 0.003f, -0.012f, 1.017f };
    const float t = (float)m->n / 250.0f;
    m->n++;
    for (int a = 0; a < 3; ++a) {
        /* Motion and noise both pass the chip's low-pass filter. */
        float v = m->noise_g * sim_normal(&m->rng)
                  + m->trem_g * sinf(6.2831853f * m->trem_hz * t + (float)a)
                  + m->wander_g * sinf(6.2831853f * 0.7f * t
                                       + 0.5f * (float)a);
        if (m->lpf > 0.0f) {
            m->y[a] += m->lpf * (v - m->y[a]);
            v = m->y[a];
        }
        v += k_base[a];
        g[a] = roundf(v * 16384.0f) / 16384.0f;   /* the chip's LSB */
    }
}

/** The most nang_cal_spread() any take of sim_face() saw, g. */
static float s_sim_most;

/** Run a face for at most @p limit ms: a FIFO batch every 20ms +-2ms, a
 *  take every 20ms 7ms after the batches' grid, as the display polls.
 *  Returns the ms from the begin to TAKEN, 0 never; counts the
 *  begin-agains in @p shaky. */
static uint32_t sim_face(sim_t *m, uint32_t limit, unsigned *shaky,
                         float mean[3], float raw_spread[1])
{
    nang_cal_t k;
    nang_cal_init(&k);
    const uint32_t t0 = 100000u;
    (void)nang_cal_begin(&k, ACC_CAL_Z_UP, t0);
    acc_cal_face_t raw;
    acc_cal_face_reset(&raw);
    uint32_t made_us = 0u;   /* the samples the chip made so far, in us */
    *shaky = 0u;
    for (uint32_t f = 1u; f * 20u <= limit; ++f) {
        const int jit = (int)(sim_u32(&m->rng) % 5u) - 2;
        const uint32_t now = t0 + f * 20u + (uint32_t)jit;
        /* The samples made up to now, 4ms apart, in one batch. */
        while (made_us + 4000u <= (now - t0) * 1000u) {
            float g[3];
            sim_sample(m, g);
            nang_cal_add(&k, g, now);
            acc_cal_face_add(&raw, g);
            made_us += 4000u;
        }
        const uint32_t take = t0 + f * 20u + 7u;
        const float sp = nang_cal_spread(&k);
        s_sim_most = sp > s_sim_most ? sp : s_sim_most;
        const nang_face_res_t r = nang_cal_take(&k, take);
        if (r == NANG_FACE_TAKEN) {
            memcpy(mean, k.mean[ACC_CAL_Z_UP], 3u * sizeof(float));
            raw_spread[0] = acc_cal_face_spread(&raw);
            return take - t0;
        }
        if (r == NANG_FACE_SHAKY) {
            ++*shaky;
        }
    }
    raw_spread[0] = acc_cal_face_spread(&raw);
    return 0u;
}

TEST_CASE(a_node_lying_still_takes_every_face_in_2_0_to_2_2s)
{
    /* The QMI8658's noise, 150 to 200ug/sqrt(Hz): 200ug/sqrt(Hz) over
     * the 125Hz Nyquist band is 2.24mg rms per axis, the low-pass filter
     * out; in, a first order at 9.1Hz leaves 0.76mg.  3.0mg rms stands
     * for a part 1.34 times noisier than the datasheet.  The raw samples of every
     * window spread past ACC_CAL_STILL_G (5mg): the gathering of rc4
     * began again at once.  Their 40ms means stay under NANG_STILL_G. */
    static const struct {
        float noise_g;
        bool  lpf;
    } k_case[] = { { 0.00224f, false }, { 0.00224f, true },
                   { 0.00168f, false }, { 0.00300f, false } };
    s_sim_most = 0.0f;
    uint32_t slowest = 0u;
    uint32_t fastest = 0xFFFFFFFFu;
    float raw_least = 1.0f;
    for (size_t c = 0u; c < sizeof k_case / sizeof k_case[0]; ++c) {
        for (uint32_t seed = 1u; seed <= 200u; ++seed) {
            sim_t m;
            sim_init(&m, seed, k_case[c].noise_g, k_case[c].lpf);
            unsigned shaky = 0u;
            float mean[3];
            float raw = 0.0f;
            const uint32_t ms = sim_face(&m, 3000u, &shaky, mean, &raw);
            CHECK(ms >= NANG_FACE_MS && ms <= 2200u);
            CHECK_EQ(shaky, 0u);
            CHECK_NEAR(mean[2], 1.017f, 0.001f);
            slowest = ms > slowest ? ms : slowest;
            fastest = ms < fastest ? ms : fastest;
            if (!k_case[c].lpf && raw < raw_least) {
                raw_least = raw;
            }
        }
    }
    printf("      still table, 800 faces: taken after %u to %ums; 40ms"
           " means spread %.1fmg at most; raw spread without the"
           " low-pass filter %.1fmg at least\n",
           (unsigned)fastest, (unsigned)slowest,
           (double)s_sim_most * 1000.0, (double)raw_least * 1000.0);
    CHECK(s_sim_most < NANG_STILL_G);
    CHECK(raw_least >= ACC_CAL_STILL_G);   /* the old rule never took one */
}

TEST_CASE(a_noisier_part_with_its_filter_on)
{
    /* The node runs the 9.1Hz filter.  At the datasheet's 200ug/sqrt(Hz)
     * (2.24mg rms of white noise before the filter, 0.76mg after) the old
     * rule took about 3 faces in 4.  A part 1.34 to 3.6 times noisier (3 to 8mg
     * rms before the filter) reproduces the report: the old rule takes
     * no face.  The 40ms means take every face at 3mg first time, most at
     * 5 and 6mg and every one within 10s; at 8mg few first time: the
     * limit of NANG_STILL_G. */
    static const struct {
        float    noise_g;   /* white noise's rms before the filter */
        unsigned first_min; /* of 200, taken without a begin-again */
        unsigned old_max;   /* of 200, the old rule took at most */
        bool     all;       /* every face taken within 10s */
    } k_case[] = { { 0.00224f, 200u, 200u, true },
                   { 0.003f, 200u, 0u, true },
                   { 0.005f, 195u, 0u, true },
                   { 0.006f, 170u, 0u, true },
                   { 0.008f, 15u, 0u, false } };
    for (size_t c = 0u; c < sizeof k_case / sizeof k_case[0]; ++c) {
        unsigned first = 0u;
        unsigned old_rule = 0u;
        uint32_t slowest = 0u;
        for (uint32_t seed = 1u; seed <= 200u; ++seed) {
            sim_t m;
            sim_init(&m, seed, k_case[c].noise_g, true);
            unsigned shaky = 0u;
            float mean[3];
            float raw = 0.0f;
            const uint32_t ms = sim_face(&m, 10000u, &shaky, mean, &raw);
            CHECK(!k_case[c].all || ms >= NANG_FACE_MS);
            first += shaky == 0u ? 1u : 0u;
            slowest = ms > slowest ? ms : slowest;
            /* The old rule: every raw sample of the 2s within 5mg. */
            sim_init(&m, seed, k_case[c].noise_g, true);
            acc_cal_face_t f;
            acc_cal_face_reset(&f);
            for (unsigned i = 0u; i < 500u; ++i) {
                float g[3];
                sim_sample(&m, g);
                acc_cal_face_add(&f, g);
            }
            old_rule += acc_cal_face_spread(&f) < ACC_CAL_STILL_G ? 1u : 0u;
        }
        printf("      filter on, %.1fmg rms before it (%.2fmg after): %u of 200"
               " taken first time, all by %ums; old rule %u of 200\n",
               (double)k_case[c].noise_g * 1000.0,
               (double)(k_case[c].noise_g * SIM_LPF_RMS) * 1000.0, first,
               (unsigned)slowest, old_rule);
        CHECK(first >= k_case[c].first_min);
        CHECK(old_rule <= k_case[c].old_max);
    }
}

TEST_CASE(a_hand_held_node_never_takes_a_face)
{
    /* Tremor 4 to 12Hz at 20mg, and a slow sway of 10mg at 0.7Hz, both
     * over the table's noise: 10s each, never taken. */
    static const float k_hz[] = { 4.0f, 6.0f, 8.0f, 10.0f, 12.0f };
    for (size_t h = 0u; h < sizeof k_hz / sizeof k_hz[0]; ++h) {
        for (uint32_t seed = 1u; seed <= 20u; ++seed) {
            sim_t m;
            sim_init(&m, seed, 0.00224f, (seed & 1u) != 0u);
            m.trem_g = 0.020f;
            m.trem_hz = k_hz[h];
            unsigned shaky = 0u;
            float mean[3];
            float raw = 0.0f;
            CHECK_EQ(sim_face(&m, 10000u, &shaky, mean, &raw), 0u);
            CHECK(shaky > 0u);
        }
    }
    for (uint32_t seed = 1u; seed <= 20u; ++seed) {
        sim_t m;
        sim_init(&m, seed, 0.00224f, false);
        m.wander_g = 0.010f;
        unsigned shaky = 0u;
        float mean[3];
        float raw = 0.0f;
        CHECK_EQ(sim_face(&m, 10000u, &shaky, mean, &raw), 0u);
        CHECK(shaky > 0u);
    }
}

TEST_CASE(a_knock_in_the_last_batches_begins_again)
{
    /* Batches of 5 every 20ms from 0ms; the take 7ms after each.  A knock
     * on the last batch before the 2s, or the one before it, or both, is
     * seen before the face is taken: its block counts at take time. */
    static const float k_knock[] = { 0.1f, 0.3f, 0.5f, 1.0f };
    static const unsigned k_which[] = { 1u, 2u, 3u };   /* bits: f 100, 99 */
    const float g[3] = { 0.0f, 0.0f, 1.0f };
    for (size_t c = 0u; c < sizeof k_knock / sizeof k_knock[0]; ++c) {
        for (size_t w = 0u; w < sizeof k_which / sizeof k_which[0]; ++w) {
            nang_cal_t k;
            nang_cal_init(&k);
            CHECK(nang_cal_begin(&k, ACC_CAL_Z_UP, 0u));
            nang_face_res_t last = NANG_FACE_BUSY;
            for (uint32_t f = 0u; f <= 100u && last == NANG_FACE_BUSY;
                 ++f) {
                const bool hit = (f == 100u && (k_which[w] & 1u) != 0u)
                                 || (f == 99u && (k_which[w] & 2u) != 0u);
                for (unsigned i = 0u; i < 5u; ++i) {
                    float s[3] = { g[0], g[1], g[2] };
                    s[2] += hit ? k_knock[c] : 0.0f;
                    nang_cal_add(&k, s, f * 20u);
                }
                last = nang_cal_take(&k, f * 20u + 7u);
            }
            CHECK_EQ(last, NANG_FACE_SHAKY);
            CHECK_EQ(k.have, 0u);
        }
    }
    /* Still throughout: taken at 2007ms, the last block's 5 samples
     * counted. */
    nang_cal_t k;
    nang_cal_init(&k);
    CHECK(nang_cal_begin(&k, ACC_CAL_Z_UP, 0u));
    nang_face_res_t last = NANG_FACE_BUSY;
    uint32_t f = 0u;
    for (; f <= 100u && last == NANG_FACE_BUSY; ++f) {
        for (unsigned i = 0u; i < 5u; ++i) {
            nang_cal_add(&k, g, f * 20u);
        }
        last = nang_cal_take(&k, f * 20u + 7u);
    }
    CHECK_EQ(last, NANG_FACE_TAKEN);
    CHECK_EQ(f, 101u);
}

TEST_CASE(a_block_too_short_to_count_waits_for_the_next_batch)
{
    /* Blocks of 10; past 2s the block under way holds 1 sample, under
     * half of 10: the take waits, and the next batch's take sees it. */
    nang_cal_t k;
    nang_cal_init(&k);
    CHECK(nang_cal_begin(&k, ACC_CAL_Z_UP, 0u));
    const float g[3] = { 0.0f, 0.0f, 1.0f };
    const float knock[3] = { 0.0f, 0.0f, 1.5f };
    uint32_t t = feed(&k, g, 500u, 0.0f, 0u, 4u);      /* 0 to 1996ms */
    nang_cal_add(&k, knock, t);                        /* 2000ms, alone */
    CHECK_EQ(nang_cal_take(&k, 2001u), NANG_FACE_BUSY);
    for (unsigned i = 0u; i < 4u; ++i) {
        nang_cal_add(&k, knock, 2020u);
    }
    CHECK_EQ(nang_cal_take(&k, 2021u), NANG_FACE_SHAKY);
}

TEST_CASE(a_single_outlier_is_absorbed_and_a_knock_begins_again)
{
    /* Blocks of 10 samples (2 frames of 5): one sample 40mg off moves
     * its block's mean 4mg and the face's mean 0.08mg: taken.  One 200mg
     * off moves its block 20mg: begun again. */
    const float g[3] = { 0.0f, 0.0f, 1.0f };
    static const struct {
        float off_g;
        nang_face_res_t res;
    } k_case[] = { { 0.040f, NANG_FACE_TAKEN }, { 0.200f, NANG_FACE_SHAKY } };
    for (size_t c = 0u; c < 2u; ++c) {
        nang_cal_t k;
        nang_cal_init(&k);
        CHECK(nang_cal_begin(&k, ACC_CAL_Z_UP, 0u));
        nang_face_res_t last = NANG_FACE_BUSY;
        for (uint32_t f = 0u; f <= 100u && last == NANG_FACE_BUSY; ++f) {
            for (unsigned i = 0u; i < 5u; ++i) {
                float s[3] = { g[0], g[1], g[2] };
                if (f == 40u && i == 2u) {
                    s[2] += k_case[c].off_g;
                }
                nang_cal_add(&k, s, f * 20u);
            }
            last = nang_cal_take(&k, f * 20u + 7u);
        }
        CHECK_EQ(last, k_case[c].res);
        if (last == NANG_FACE_TAKEN) {
            CHECK_NEAR(k.mean[ACC_CAL_Z_UP][2], 1.0f, 0.0001f);
        }
    }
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
    CHECK_EQ(nang_cal_why(&k, 2000u, NULL), NANG_FACE_GAP);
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
/** @brief The map of a part turned by 90° about Z: node X chip -Y, node Y
 *  chip X, node Z chip Z. */
static const int k_turned[3] = { -2, 1, 3 };

TEST_CASE(an_axis_map_is_a_proper_rotation)
{
    CHECK(nang_axes_proper(k_ws185));
    CHECK(nang_axes_proper(k_turned));
    CHECK(nang_axes_identity(k_ws185));
    CHECK(!nang_axes_identity(k_turned));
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
    nang_axes_apply(k_turned, v, v);
    CHECK_FEQ(v[0], -0.2f);
    CHECK_FEQ(v[1], 0.1f);
    CHECK_FEQ(v[2], 0.3f);
}

/** @brief The angle signs (NC_ANG_SIGN): the 1.85 +1, a mount with the
 *  USB-C end toward the leading edge -1. @{ */
#define SIGN_WS185  1
#define SIGN_TURNED (-1) /**< the turned part's mount */
/** @} */

/**
 * @brief One board's angle, zeroed, for a sample in the node frame: the
 *        chip's reading on that board, through the map, the maths and the
 *        board's sign.
 * @param turned the turned part (else the 1.85)
 * @param node  the sample in the node frame, g
 * @param zero  the zero's sample in the node frame, g
 * @param axis  the hinge's axis
 * @param map   whether the map applies (false: the chip's axes as they are)
 * @param sign  whether the board's sign applies
 * @return the angle from the zero, °
 */
static float board_deg(bool turned, const float node[3], const float zero[3],
                       hinge_axis_t axis, bool map, bool sign)
{
    float a[2][3];
    const float *in[2] = { zero, node };
    for (int i = 0; i < 2; ++i) {
        /* The chip's reading, written out: the 1.85's chip axes are the
         * node's; the turned part's chip X is node Y, its chip Y node -X,
         * its chip Z node Z. */
        float chip[3] = { in[i][0], in[i][1], in[i][2] };
        if (turned) {
            chip[0] = in[i][1];
            chip[1] = -in[i][0];
            chip[2] = in[i][2];
        }
        if (map) {
            nang_axes_apply(turned ? k_turned : k_ws185, chip, a[i]);
        } else {
            memcpy(a[i], chip, sizeof chip);
        }
    }
    hinge_t z;
    hinge_t h;
    hinge_from_g(a[0], &z);
    hinge_from_g(a[1], &h);
    if (sign) {
        const int sg = turned ? SIGN_TURNED : SIGN_WS185;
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

TEST_CASE(the_map_gives_both_mounts_one_node_frame)
{
    for (int d = 5; d <= 40; d += 5) {
        float ex[3];
        float ey[3];
        lowered(1, +1, (float)d, ex);   /* the +Y edge down: about X */
        lowered(0, -1, (float)d, ey);   /* the USB-C end down: about Y */
        for (int b = 0; b < 2; ++b) {
            const bool tu = b == 1;
            CHECK_NEAR(board_deg(tu, ex, k_level, HINGE_AXIS_X, true, false),
                       (float)d, 0.01f);
            CHECK_NEAR(board_deg(tu, ey, k_level, HINGE_AXIS_Y, true, false),
                       (float)d, 0.01f);
        }
        /* Without the map the turned part reads a hinge along the USB-C
         * line on its chip Y, with the other sign. */
        CHECK_NEAR(board_deg(true, ex, k_level, HINGE_AXIS_Y, false, false),
                   -(float)d, 0.01f);
    }
}

TEST_CASE(trailing_edge_down_reads_positive_in_each_mount)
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
        /* The turned part: hinge along node Y, the USB-C end toward the
         * leading edge, so the trailing edge going down lowers the node's
         * +X end.  Without the sign that reads -d; with it +d. */
        lowered(0, +1, (float)d, g);
        CHECK_NEAR(board_deg(true, g, k_level, HINGE_AXIS_Y, true, false),
                   -(float)d, 0.01f);
        CHECK_NEAR(board_deg(true, g, k_level, HINGE_AXIS_Y, true, true),
                   (float)d, 0.01f);
        /* AXIS X there: the node's -Y edge down reads positive. */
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
    CHECK(!nang_cal_unpack(b, false, &d, NULL, NULL));  /* a turned part */
    CHECK(!d.valid);
    b[2] = 3u;
    CHECK(!nang_cal_unpack(b, true, &d, NULL, NULL));   /* a later layout */
}

/* ------------------------------------------------------------ the warm-up */

TEST_CASE(both_zeros_are_refused_while_warming)
{
    nang_zero_t z;
    nang_zero_init(&z);
    const hinge_t h = about_x(5.0f);
    CHECK_EQ(nang_zero_local(&z, false, &h, true), NANG_ZERO_WARMING);
    CHECK_EQ(nang_zero_panel(&z, &h, true), NANG_ZERO_WARMING);
    CHECK(!z.set);
    /* Linked first, then no frame, then the warm-up. */
    CHECK_EQ(nang_zero_local(&z, true, &h, true), NANG_ZERO_LINKED);
    CHECK_EQ(nang_zero_local(&z, false, NULL, true), NANG_ZERO_NO_FRAME);
    CHECK_EQ(nang_zero_panel(&z, NULL, true), NANG_ZERO_NO_FRAME);
    CHECK_EQ(nang_zero_panel(&z, &h, false), NANG_ZERO_TAKEN);
}

TEST_CASE(a_warming_frame_carries_the_flag_and_the_rate)
{
    const hinge_t h = about_x(3.0f);
    nang_frame_in_t in = { .n = 5u, .cal = true, .temp_c = 31.0f,
                           .warming = true, .warm = -4 };
    rcnode_ang_t a;
    CHECK(nang_frame(&h, &in, &a));
    CHECK((a.flags & RCNODE_ANF_WARMING) != 0u);
    CHECK_EQ(a.warm, -4);
    CHECK_EQ(a.flags & RCNODE_ANF_ZERO_REFUSED, 0u);
    in.zero_refused = true;
    CHECK(nang_frame(&h, &in, &a));
    CHECK((a.flags & RCNODE_ANF_ZERO_REFUSED) != 0u);
    in.zero_refused = false;
    in.warming = false;
    in.warm = 0;
    CHECK(nang_frame(&h, &in, &a));
    CHECK_EQ(a.flags & RCNODE_ANF_WARMING, 0u);
    CHECK_EQ(a.warm, 0);
}

/** Feed @p c at seconds @p from to @p to, inclusive. */
static void warm_feed(nang_warm_t *w, uint32_t from, uint32_t to, float c)
{
    for (uint32_t t = from; t <= to; ++t) {
        nang_warm_add(w, t, c);
    }
}

TEST_CASE(a_steady_temperature_is_stable_once_the_window_is_full)
{
    nang_warm_t w;
    nang_warm_init(&w, 0u);
    CHECK_EQ(nang_warm_state(&w), NANG_WARM_UNKNOWN);
    CHECK(nang_warm_blocks(&w));
    CHECK(!nang_warm_rate(&w, NULL));
    warm_feed(&w, 0u, NANG_WARM_WIN_S - 2u, 30.0f);
    CHECK_EQ(nang_warm_state(&w), NANG_WARM_WARMING);   /* 119 readings */
    int8_t r = 99;
    CHECK(nang_warm_rate(&w, &r));
    CHECK_EQ(r, 0);
    nang_warm_add(&w, NANG_WARM_WIN_S - 1u, 30.0f);
    CHECK_EQ(nang_warm_state(&w), NANG_WARM_STABLE);
    CHECK(!nang_warm_blocks(&w));
}

/**
 * The window's readings at seconds 21 to 119, a slope of exactly
 * 64/75 LSB/s (0.2°C/min) when @p d is 121: y = t, the first raised and
 * the last lowered by @p d, so the slope is 1 - 98d/80850 LSB/s.  The
 * other seconds read nothing; at 140 the window (21 to 140) is full.
 */
static nang_warm_state_t warm_at_limit(int d, int sign, uint32_t until)
{
    nang_warm_t w;
    nang_warm_init(&w, 0u);
    warm_feed(&w, 0u, 20u, NAN);
    for (int t = 0; t <= 98; ++t) {
        int y = t + (t == 0 ? d : t == 98 ? -d : 0);
        nang_warm_add(&w, 21u + (uint32_t)t,
                      20.0f + (float)(sign * y) / 256.0f);
    }
    warm_feed(&w, 120u, until, NAN);
    return nang_warm_state(&w);
}

TEST_CASE(exactly_0_2_per_minute_is_stable_and_steeper_warms)
{
    CHECK_EQ(warm_at_limit(121, 1, 140u), NANG_WARM_STABLE);
    CHECK_EQ(warm_at_limit(121, -1, 140u), NANG_WARM_STABLE);
    CHECK_EQ(warm_at_limit(120, 1, 140u), NANG_WARM_WARMING);
    CHECK_EQ(warm_at_limit(120, -1, 140u), NANG_WARM_WARMING);
    /* A second short of a full window since the first reading. */
    CHECK_EQ(warm_at_limit(121, 1, 139u), NANG_WARM_WARMING);
}

TEST_CASE(a_falling_temperature_warms_as_a_rising_one)
{
    nang_warm_t w;
    nang_warm_init(&w, 0u);
    for (uint32_t t = 0u; t < 300u; ++t) {
        nang_warm_add(&w, t, 40.0f - 0.5f * (float)t / 60.0f);
    }
    CHECK_EQ(nang_warm_state(&w), NANG_WARM_WARMING);
    int8_t r = 0;
    CHECK(nang_warm_rate(&w, &r));
    CHECK_EQ(r, -5);
    for (uint32_t t = 300u; t < 300u + NANG_WARM_WIN_S; ++t) {
        nang_warm_add(&w, t, 37.5f);
    }
    CHECK_EQ(nang_warm_state(&w), NANG_WARM_STABLE);
}

TEST_CASE(one_coarse_step_and_noise_do_not_hold_warming)
{
    /* One 0.25°C step in the middle of the window reads 0.1875°C/min. */
    nang_warm_t w;
    nang_warm_init(&w, 0u);
    warm_feed(&w, 0u, 59u, 30.0f);
    warm_feed(&w, 60u, 119u, 30.25f);
    CHECK_EQ(nang_warm_state(&w), NANG_WARM_STABLE);
    int8_t r = 0;
    CHECK(nang_warm_rate(&w, &r));
    CHECK_EQ(r, 2);
    /* Readings in 0.25°C steps, 0.25°C either side at random. */
    nang_warm_init(&w, 0u);
    uint32_t lcg = 12345u;
    for (uint32_t t = 0u; t < 600u; ++t) {
        lcg = lcg * 1103515245u + 12345u;
        const int k = (int)((lcg >> 16) % 3u) - 1;
        nang_warm_add(&w, t, 30.0f + 0.25f * (float)k);
        if (t >= NANG_WARM_WIN_S - 1u) {
            CHECK_EQ(nang_warm_state(&w), NANG_WARM_STABLE);
        }
    }
}

TEST_CASE(stable_warms_again_only_past_0_3_per_minute)
{
    nang_warm_t w;
    nang_warm_init(&w, 0u);
    warm_feed(&w, 0u, 119u, 30.0f);
    CHECK_EQ(nang_warm_state(&w), NANG_WARM_STABLE);
    /* 1 LSB/s is 0.234°C/min: over 0.2, under 0.3. */
    int y = 30 * 256;
    for (uint32_t t = 120u; t < 400u; ++t) {
        nang_warm_add(&w, t, (float)(++y) / 256.0f);
    }
    CHECK_EQ(nang_warm_state(&w), NANG_WARM_STABLE);
    /* 2 LSB/s is 0.469°C/min. */
    uint32_t t = 400u;
    for (; nang_warm_state(&w) == NANG_WARM_STABLE && t < 600u; ++t) {
        y += 2;
        nang_warm_add(&w, t, (float)y / 256.0f);
    }
    CHECK_EQ(nang_warm_state(&w), NANG_WARM_WARMING);
    CHECK(t < 520u);
    /* The new stretch has its own cap from where it began. */
    const uint32_t began = t - 1u;
    for (; t < began + NANG_WARM_CAP_S; ++t) {
        y += 2;
        nang_warm_add(&w, t, (float)y / 256.0f);
        CHECK(nang_warm_blocks(&w));
    }
    nang_warm_add(&w, t, (float)(y + 2) / 256.0f);
    CHECK_EQ(nang_warm_state(&w), NANG_WARM_CAPPED);
}

TEST_CASE(gaps_up_to_half_the_window_still_give_a_verdict)
{
    nang_warm_t w;
    nang_warm_init(&w, 0u);
    for (uint32_t t = 0u; t < NANG_WARM_WIN_S; ++t) {
        nang_warm_add(&w, t, (t % 2u) == 0u ? 30.0f : NAN);
    }
    CHECK_EQ(nang_warm_state(&w), NANG_WARM_STABLE);   /* 60 of 120 */
    nang_warm_init(&w, 0u);
    for (uint32_t t = 0u; t < 300u; ++t) {
        nang_warm_add(&w, t, (t % 3u) == 0u ? 30.0f : NAN);
    }
    CHECK_EQ(nang_warm_state(&w), NANG_WARM_WARMING);   /* 40 of 120 */
    /* A failed read in a second already read empties the slot. */
    nang_warm_init(&w, 0u);
    nang_warm_add(&w, 0u, 30.0f);
    nang_warm_add(&w, 0u, INFINITY);
    CHECK(!nang_warm_rate(&w, NULL));
}

TEST_CASE(the_warm_up_never_blocks_past_its_cap)
{
    /* No temperature at all: UNKNOWN up to the cap. */
    nang_warm_t w;
    nang_warm_init(&w, 0u);
    warm_feed(&w, 0u, NANG_WARM_CAP_S - 1u, NAN);
    CHECK_EQ(nang_warm_state(&w), NANG_WARM_UNKNOWN);
    CHECK(nang_warm_blocks(&w));
    nang_warm_add(&w, NANG_WARM_CAP_S, NAN);
    CHECK_EQ(nang_warm_state(&w), NANG_WARM_CAPPED);
    CHECK(!nang_warm_blocks(&w));
    /* A temperature that keeps rising at 1°C/min. */
    nang_warm_init(&w, 0u);
    for (uint32_t t = 0u; t < NANG_WARM_CAP_S; ++t) {
        nang_warm_add(&w, t, 25.0f + (float)t / 60.0f);
    }
    CHECK_EQ(nang_warm_state(&w), NANG_WARM_WARMING);
    nang_warm_add(&w, NANG_WARM_CAP_S, 35.0f);
    CHECK_EQ(nang_warm_state(&w), NANG_WARM_CAPPED);
    /* It settles: STABLE once a window reads under 0.2°C/min. */
    warm_feed(&w, NANG_WARM_CAP_S + 1u, NANG_WARM_CAP_S + 200u, 35.0f);
    CHECK_EQ(nang_warm_state(&w), NANG_WARM_STABLE);
    /* A clock that runs back is held. */
    nang_warm_add(&w, 5u, 35.0f);
    CHECK_EQ(w.now_s, NANG_WARM_CAP_S + 200u);
}

TEST_CASE(the_rate_is_held_to_the_frames_byte)
{
    nang_warm_t w;
    nang_warm_init(&w, 0u);
    for (uint32_t t = 0u; t < 60u; ++t) {
        nang_warm_add(&w, t, 20.0f + 20.0f * (float)t / 60.0f); /* 20°C/min */
    }
    int8_t r = 0;
    CHECK(nang_warm_rate(&w, &r));
    CHECK_EQ(r, 127);
    nang_warm_init(&w, 0u);
    for (uint32_t t = 0u; t < 60u; ++t) {
        nang_warm_add(&w, t, 60.0f - 20.0f * (float)t / 60.0f);
    }
    CHECK(nang_warm_rate(&w, &r));
    CHECK_EQ(r, -127);
}

/** @brief The axis' store: what a read answers. */
static struct {
    ncore_read_t got;
    uint8_t      v;
    bool         takes;
    unsigned     writes;
} g_axis;

/** @brief A read; the byte comes with an error too: not to be used. */
static ncore_read_t axis_get(void *ctx, const ncore_rec_t *r, void *buf,
                             size_t n)
{
    (void)ctx;
    (void)n;
    CHECK_STR_EQ(r->ns, "ang");
    CHECK_STR_EQ(r->key, "axis");
    *(uint8_t *)buf = g_axis.v;
    return g_axis.got;
}

/** @brief A write. */
static bool axis_set(void *ctx, const ncore_rec_t *r, const void *buf,
                     size_t n)
{
    (void)ctx;
    (void)r;
    (void)n;
    ++g_axis.writes;
    g_axis.v = *(const uint8_t *)buf;
    return g_axis.takes;
}

/* A node whose axis cannot be read may turn about Y: X serves, and no frame
 * passes as calibrated until somebody chooses. */
TEST_CASE(an_axis_that_cannot_be_read_marks_every_frame)
{
    const ncore_store_t s = { axis_get, axis_set, NULL, NULL };
    static const struct {
        ncore_read_t got;
        uint8_t      v;
        uint8_t      axis;
        hinge_axis_t used;
        bool         cal;
    } k_case[] = {
        { NCORE_READ_NONE, 1u, HINGE_AXIS_X, HINGE_AXIS_X, true },
        { NCORE_READ_OK, 0u, HINGE_AXIS_X, HINGE_AXIS_X, true },
        { NCORE_READ_OK, 1u, HINGE_AXIS_Y, HINGE_AXIS_Y, true },
        { NCORE_READ_OK, 2u, NANG_AXIS_UNREAD, HINGE_AXIS_X, false },
        { NCORE_READ_OK, 255u, NANG_AXIS_UNREAD, HINGE_AXIS_X, false },
        { NCORE_READ_ERROR, 1u, NANG_AXIS_UNREAD, HINGE_AXIS_X, false },
    };
    for (size_t i = 0; i < sizeof k_case / sizeof k_case[0]; ++i) {
        g_axis.got = k_case[i].got;
        g_axis.v = k_case[i].v;
        const uint8_t a = nang_axis_load(&s);
        CHECK_EQ(a, k_case[i].axis);
        CHECK_EQ(nang_axis_used(a), k_case[i].used);
        CHECK_EQ(nang_cal_holds(true, a), k_case[i].cal);
        CHECK(!nang_cal_holds(false, a));
    }
    CHECK_EQ(nang_axis_load(NULL), NANG_AXIS_UNREAD);
    /* A save of the other settings writes no axis nobody chose. */
    g_axis.writes = 0u;
    g_axis.takes = false;
    CHECK(nang_axis_save(&s, NANG_AXIS_UNREAD));
    CHECK_EQ(g_axis.writes, 0u);
    CHECK(!nang_axis_save(&s, HINGE_AXIS_Y));
    g_axis.takes = true;
    CHECK(nang_axis_save(&s, HINGE_AXIS_Y));
    CHECK_EQ(g_axis.v, HINGE_AXIS_Y);
}

int main(void)
{
    RUN(the_nodes_own_zero_is_refused_while_linked);
    RUN(the_panels_zero_is_taken_linked_or_not);
    RUN(both_zeros_are_refused_while_warming);
    RUN(a_warming_frame_carries_the_flag_and_the_rate);
    RUN(a_steady_temperature_is_stable_once_the_window_is_full);
    RUN(exactly_0_2_per_minute_is_stable_and_steeper_warms);
    RUN(a_falling_temperature_warms_as_a_rising_one);
    RUN(one_coarse_step_and_noise_do_not_hold_warming);
    RUN(stable_warms_again_only_past_0_3_per_minute);
    RUN(gaps_up_to_half_the_window_still_give_a_verdict);
    RUN(the_warm_up_never_blocks_past_its_cap);
    RUN(the_rate_is_held_to_the_frames_byte);
    RUN(a_frame_always_says_no_yaw_and_flags_what_holds);
    RUN(a_steep_axis_is_flagged);
    RUN(a_frame_refuses_what_the_packet_cannot_carry);
    RUN(the_fifo_read_tries_05h_then_the_registers_never_0Dh);
    RUN(the_first_command_that_answers_stays);
    RUN(the_sensor_state_follows_its_id_and_its_reads);
    RUN(the_calibration_record_round_trips);
    RUN(a_damaged_or_foreign_calibration_record_is_refused);
    RUN(a_face_is_taken_after_2s_held_still);
    RUN(a_face_that_moved_begins_again);
    RUN(a_node_lying_still_takes_every_face_in_2_0_to_2_2s);
    RUN(a_noisier_part_with_its_filter_on);
    RUN(a_hand_held_node_never_takes_a_face);
    RUN(a_single_outlier_is_absorbed_and_a_knock_begins_again);
    RUN(a_knock_in_the_last_batches_begins_again);
    RUN(a_block_too_short_to_count_waits_for_the_next_batch);
    RUN(a_face_needs_samples_through_the_whole_2s);
    RUN(a_stale_frame_is_no_frame);
    RUN(a_face_is_taken_across_the_ms_clocks_wrap);
    RUN(the_solve_waits_for_all_six_faces);
    RUN(an_axis_map_is_a_proper_rotation);
    RUN(the_map_gives_both_mounts_one_node_frame);
    RUN(trailing_edge_down_reads_positive_in_each_mount);
    RUN(a_calibration_in_the_chip_axes_holds_only_where_they_are_the_nodes);
    RUN(an_axis_that_cannot_be_read_marks_every_frame);
    return test_summary("node_ang_policy");
}
