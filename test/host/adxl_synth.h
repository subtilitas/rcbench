/**
 * @file
 * @brief A synthetic ADXL345 for test_vibe_peak and test_vibe_dig: one axis at
 *         full resolution (3.9mg a count, the LSB 0 at 3,200Hz, held to 13
 *         bits), sampled on its own clock, which runs a set fraction fast or
 *         slow; the 1x, 2x and blade-pass of a rotor at a set rpm on the host's
 *         clock, a gravity offset and Gaussian noise; FIFO watermark marks
 *         every 16 samples, stamped late by a random 0 to max_late_us.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <math.h>
#include <stdint.h>

#define AS_PI 3.14159265358979323846

/** The rotor and the part. */
typedef struct {
    double rpm;          /* on the host's clock */
    double a1, p1;       /* 1x, g and degrees */
    double a2;           /* 2x, g */
    double ab;           /* blade-pass, g */
    int    blades;
    double offset_g;     /* gravity and zero-g offset on the axis */
    double noise_g;      /* rms */
    double drift;        /* the part's clock: +0.05 is 5% fast */
    uint32_t max_late_us;
} as_rotor_t;

/** The generator's state. */
typedef struct {
    as_rotor_t r;
    uint64_t rng;
    uint32_t k;          /* samples made */
} as_gen_t;

static inline double as_u(as_gen_t *g)
{
    g->rng ^= g->rng << 13;
    g->rng ^= g->rng >> 7;
    g->rng ^= g->rng << 17;
    return (double)(g->rng >> 11) / 9007199254740992.0;
}

static inline double as_n(as_gen_t *g)
{
    double u1 = as_u(g);
    if (u1 < 1e-300) {
        u1 = 1e-300;
    }
    return sqrt(-2.0 * log(u1)) * cos(2.0 * AS_PI * as_u(g));
}

static inline void as_init(as_gen_t *g, const as_rotor_t *r, uint64_t seed)
{
    g->r = *r;
    g->rng = seed ? seed : 1u;
    g->k = 0u;
}

/** The host's time of sample k, s. */
static inline double as_t(const as_gen_t *g, uint32_t k)
{
    return (double)k / (3200.0 * (1.0 + g->r.drift));
}

/** The next sample, counts. */
static inline int16_t as_next(as_gen_t *g)
{
    const double t = as_t(g, g->k++);
    const double w = 2.0 * AS_PI * g->r.rpm / 60.0 * t;
    double a = g->r.offset_g + g->r.a1 * sin(w + g->r.p1 * AS_PI / 180.0)
               + g->r.a2 * sin(2.0 * w + 0.7)
               + g->r.ab * sin(g->r.blades * w + 1.3) + g->r.noise_g * as_n(g);
    long c = lround(a / 0.0039);
    c = (c / 2) * 2;            /* the LSB is 0 at 3,200Hz */
    c = c > 4095 ? 4095 : (c < -4096 ? -4096 : c);
    return (int16_t)c;
}

/** The stamp of the watermark at sample count n, µs. */
static inline uint64_t as_stamp(as_gen_t *g, uint32_t n)
{
    const double late = g->r.max_late_us ? as_u(g) * g->r.max_late_us : 0.0;
    return (uint64_t)llround(1e6 + as_t(g, n) * 1e6 + late);
}
