/**
 * @file
 * @brief The LED strip's 0.80A current cap (shared/ledstrip/ledstrip_cap.c).
 *
 * Under test: the figures of the plan's table (full white, orange and
 * teal at brightness 255, teal at 15%, all off); every uniform colour, all
 * 2^24 (r, g, b) on 28 LEDs; 10^6 frames of random bytes from a fixed
 * seed; frames with one LED at full white; every byte sum from 0 to
 * 21,420 in two frame shapes; the edge S = S_max and S_max + 1; S_max
 * exact for every strip length from 1 to 400 LEDs; strips of 1, 28, 29
 * and 300 LEDs and one whose idle current reaches the cap; a frame at
 * exactly 800,000µA; no byte written past the frame; every mode
 * (POWER over an F5B motor run, TEMPERATURE from -40C to 150C in 0.0625C
 * steps, OFF); and ls_check() refusing a frame that skipped ls_cap().
 *
 * After ls_limit() every frame's estimate is recomputed here from its
 * bytes, with this file's own arithmetic, and held to LS_CAP_UA.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "ledstrip.h"

/** The longest strip a case builds. */
#define MAX_N 400

static uint8_t buf[MAX_N * LS_BYTES_PER_LED];

/** The byte sum of a frame. */
static uint64_t sum_of(const uint8_t *grb, size_t n)
{
    uint64_t s = 0;
    for (size_t i = 0; i < n * LS_BYTES_PER_LED; ++i) {
        s += grb[i];
    }
    return s;
}

/** The estimate of a byte sum on n LEDs, µA, rounded up: this file's own. */
static uint64_t est_of_sum(uint64_t s, size_t n)
{
    return (uint64_t)n * 2100u + (s * 20000u + 254u) / 255u;
}

/** Every LED of a frame of n LEDs set to (r, g, b), in G, R, B order. */
static void fill(uint8_t *grb, size_t n, uint8_t r, uint8_t g, uint8_t b)
{
    for (size_t i = 0; i < n; ++i) {
        grb[3 * i + 0] = g;
        grb[3 * i + 1] = r;
        grb[3 * i + 2] = b;
    }
}

/** xorshift32: the random frames' fixed sequence. */
static uint32_t rng_state = 0x2026u;

static uint32_t rng(void)
{
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return x;
}

/**
 * Run ls_limit() on a frame and hold the result to the cap.  Returns 0
 * when it holds, 1 (and prints the first few) when it does not.
 */
static int limit_holds(uint8_t *grb, size_t n, const char *what)
{
    static int printed;
    uint32_t est = 0;
    const uint64_t s0 = sum_of(grb, n);
    const int32_t smax = ls_sum_max(n);
    const ls_cap_t r = ls_limit(grb, n, &est);
    const uint64_t s1 = sum_of(grb, n);
    const uint64_t mine = est_of_sum(s1, n);
    int bad = 0;
    if (smax < 0) {
        bad = r != LS_CAP_OFF || s1 != 0;
    } else {
        bad = r == LS_CAP_REFUSED || r == LS_CAP_OFF || mine > LS_CAP_UA
              || est != mine || s1 > (uint64_t)smax
              || (s0 <= (uint64_t)smax) != (r == LS_CAP_PASS);
    }
    if (bad && printed++ < 5) {
        printf("      %s: n %zu, sum %llu -> %llu, result %d, estimate "
               "%lluuA (ls says %luuA)\n",
               what, n, (unsigned long long)s0, (unsigned long long)s1,
               (int)r, (unsigned long long)mine, (unsigned long)est);
    }
    return bad;
}

TEST_CASE(full_white_comes_out_at_or_under_the_cap)
{
    fill(buf, LS_N, 255, 255, 255);
    CHECK_EQ(sum_of(buf, LS_N), 21420);
    CHECK_EQ(est_of_sum(21420, LS_N), 1738800); /* uncapped: 1.74A */
    uint32_t est = 0;
    CHECK_EQ(ls_limit(buf, LS_N, &est), LS_CAP_SCALED);
    for (size_t i = 0; i < LS_FRAME_BYTES; ++i) {
        CHECK_EQ(buf[i], 112);
    }
    CHECK_EQ(sum_of(buf, LS_N), 9408);
    CHECK(sum_of(buf, LS_N) <= (uint64_t)ls_sum_max(LS_N));
    CHECK_EQ(est, est_of_sum(9408, LS_N));
    CHECK_EQ(est, 796683);
    CHECK(est <= 800000);
    CHECK(est >= 780000); /* the cap does not over-scale */
    printf("      full white: 28 x (112, 112, 112), %luuA with %luuA "
           "idle\n", (unsigned long)est, (unsigned long)(LS_N * LS_I_Q_UA));
}

TEST_CASE(the_plans_figures)
{
    CHECK_EQ(ls_sum_max(LS_N), 9450);
    uint32_t est = 0;

    /* orange (255, 89, 20) at 255: x 9,450 / 10,192 */
    fill(buf, LS_N, 255, 89, 20);
    CHECK_EQ(ls_limit(buf, LS_N, &est), LS_CAP_SCALED);
    CHECK_EQ(buf[1], 236);
    CHECK_EQ(buf[0], 82);
    CHECK_EQ(buf[2], 18);
    CHECK_EQ(sum_of(buf, LS_N), 9408);
    CHECK_EQ(est, 796683);

    /* teal (26, 217, 242) at 255 */
    fill(buf, LS_N, 26, 217, 242);
    CHECK_EQ(ls_limit(buf, LS_N, &est), LS_CAP_SCALED);
    CHECK_EQ(buf[1], 18);
    CHECK_EQ(buf[0], 151);
    CHECK_EQ(buf[2], 168);
    CHECK_EQ(sum_of(buf, LS_N), 9436);
    CHECK_EQ(est, est_of_sum(9436, LS_N));
    CHECK(est <= 800000);

    /* teal at B_min 38, floored to 3, 32, 36: under the cap */
    fill(buf, LS_N, 3, 32, 36);
    CHECK_EQ(ls_limit(buf, LS_N, &est), LS_CAP_PASS);
    CHECK_EQ(buf[0], 32);
    CHECK_EQ(buf[1], 3);
    CHECK_EQ(buf[2], 36);
    CHECK_EQ(est, 214722);

    /* all off: the idle current alone */
    fill(buf, LS_N, 0, 0, 0);
    CHECK_EQ(ls_limit(buf, LS_N, &est), LS_CAP_PASS);
    CHECK_EQ(est, 58800);
}

TEST_CASE(every_uniform_colour_on_28_leds)
{
    int bad = 0;
    long scaled = 0;
    uint8_t f[LS_FRAME_BYTES];
    for (uint32_t c = 0; c < (1u << 24); ++c) {
        const uint8_t r = (uint8_t)(c >> 16);
        const uint8_t g = (uint8_t)(c >> 8);
        const uint8_t b = (uint8_t)c;
        fill(f, LS_N, r, g, b);
        uint32_t est = 0;
        const ls_cap_t res = ls_limit(f, LS_N, &est);
        /* The frame stays uniform and is the floored scale of the input,
         * or the input itself. */
        const uint32_t s = 28u * ((uint32_t)r + g + b);
        uint8_t wr = r, wg = g, wb = b;
        if (s > 9450u) {
            wr = (uint8_t)(r * 9450u / s);
            wg = (uint8_t)(g * 9450u / s);
            wb = (uint8_t)(b * 9450u / s);
            ++scaled;
        }
        const uint64_t mine =
            est_of_sum(28u * ((uint32_t)wr + wg + wb), LS_N);
        if (res == LS_CAP_REFUSED || est != mine || mine > LS_CAP_UA
            || f[0] != wg || f[1] != wr || f[2] != wb
            || memcmp(f, f + 3, LS_FRAME_BYTES - 3) != 0) {
            if (bad++ < 5) {
                printf("      (%u, %u, %u): result %d, estimate %luuA\n",
                       r, g, b, (int)res, (unsigned long)est);
            }
        }
    }
    printf("      2^24 colours, %ld scaled, %d over the cap\n", scaled, bad);
    CHECK_EQ(bad, 0);
}

TEST_CASE(a_million_random_frames)
{
    int bad = 0;
    rng_state = 0x2026u;
    for (long k = 0; k < 1000000; ++k) {
        for (size_t i = 0; i < LS_FRAME_BYTES; i += 4) {
            const uint32_t v = rng();
            memcpy(buf + i, &v, 4);
        }
        bad += limit_holds(buf, LS_N, "random");
    }
    CHECK_EQ(bad, 0);
}

TEST_CASE(one_led_at_full_white_passes_unchanged)
{
    for (size_t led = 0; led < LS_N; ++led) {
        memset(buf, 0, LS_FRAME_BYTES);
        memset(buf + 3 * led, 255, 3);
        uint32_t est = 0;
        CHECK_EQ(ls_limit(buf, LS_N, &est), LS_CAP_PASS);
        CHECK_EQ(sum_of(buf, LS_N), 765);
        CHECK_EQ(est, 58800 + 60000);
    }
}

TEST_CASE(every_byte_sum_in_two_shapes)
{
    int bad = 0;
    for (uint32_t s = 0; s <= LS_FRAME_BYTES * 255u; ++s) {
        /* packed: bytes of 255 from the start, the rest in one byte */
        memset(buf, 0, LS_FRAME_BYTES);
        uint32_t left = s;
        for (size_t i = 0; left > 0; ++i) {
            buf[i] = (uint8_t)(left > 255 ? 255 : left);
            left -= buf[i];
        }
        bad += limit_holds(buf, LS_N, "packed");
        /* spread: s / 84 in every byte, the remainder one count each */
        for (size_t i = 0; i < LS_FRAME_BYTES; ++i) {
            buf[i] = (uint8_t)(s / LS_FRAME_BYTES
                               + (i < s % LS_FRAME_BYTES ? 1 : 0));
        }
        bad += limit_holds(buf, LS_N, "spread");
    }
    CHECK_EQ(bad, 0);
}

TEST_CASE(s_max_passes_and_s_max_plus_1_is_scaled)
{
    const uint32_t smax = (uint32_t)ls_sum_max(LS_N);
    memset(buf, 0, LS_FRAME_BYTES);
    for (size_t i = 0; i < smax; ++i) {
        buf[i % LS_FRAME_BYTES]++;
    }
    CHECK_EQ(sum_of(buf, LS_N), smax);
    uint8_t keep[LS_FRAME_BYTES];
    memcpy(keep, buf, sizeof keep);
    CHECK_EQ(ls_limit(buf, LS_N, NULL), LS_CAP_PASS);
    CHECK(memcmp(keep, buf, sizeof keep) == 0);

    buf[0]++;
    CHECK_EQ(ls_cap(buf, LS_N), LS_CAP_SCALED);
    CHECK(sum_of(buf, LS_N) <= smax);
}

TEST_CASE(s_max_is_exact_for_every_strip_length)
{
    /* The largest sum within the cap: its estimate is at most the cap, one
     * count more is above it.  Past 380 LEDs the idle current alone
     * reaches the cap. */
    int bad = 0;
    for (size_t n = 1; n <= MAX_N; ++n) {
        const int32_t smax = ls_sum_max(n);
        if (n * 2100u >= 800000u) {
            bad += smax != -1;
            continue;
        }
        bad += smax < 0 || est_of_sum((uint64_t)smax, n) > 800000u
               || est_of_sum((uint64_t)smax + 1u, n) <= 800000u;
    }
    CHECK_EQ(bad, 0);
    CHECK_EQ(ls_sum_max(380), 25);
    CHECK_EQ(ls_sum_max(381), -1);
}

TEST_CASE(strips_of_1_28_29_and_300_leds)
{
    static const size_t lens[] = { 1, 28, 29, 300 };
    int bad = 0;
    rng_state = 0x5eedu;
    for (size_t k = 0; k < sizeof lens / sizeof lens[0]; ++k) {
        const size_t n = lens[k];
        memset(buf, 255, n * 3);
        bad += limit_holds(buf, n, "white");
        for (int j = 0; j < 10000; ++j) {
            for (size_t i = 0; i < n * 3; ++i) {
                buf[i] = (uint8_t)rng();
            }
            bad += limit_holds(buf, n, "random");
        }
    }
    CHECK_EQ(bad, 0);
    /* One LED at full white is 2.1 + 60mA: under the cap, unchanged. */
    memset(buf, 255, 3);
    CHECK_EQ(ls_limit(buf, 1, NULL), LS_CAP_PASS);
    CHECK_EQ(buf[0], 255);
}

TEST_CASE(idle_current_at_the_cap_gives_all_off)
{
    memset(buf, 255, 381 * 3);
    uint32_t est = 0;
    CHECK_EQ(ls_limit(buf, 381, &est), LS_CAP_OFF);
    CHECK_EQ(sum_of(buf, 381), 0);
    CHECK_EQ(est, 381u * 2100u);
    memset(buf, 7, 400 * 3);
    CHECK_EQ(ls_cap(buf, 400), LS_CAP_OFF);
    CHECK_EQ(sum_of(buf, 400), 0);
}

TEST_CASE(check_refuses_a_frame_that_skipped_the_cap)
{
    memset(buf, 0, LS_FRAME_BYTES);
    for (size_t i = 0; i < 9451u; ++i) {
        buf[i % LS_FRAME_BYTES]++;
    }
    CHECK_EQ(ls_estimate_ua(buf, LS_N), 800055);
    CHECK(!ls_check(buf, LS_N));
    CHECK_EQ(sum_of(buf, LS_N), 0);

    /* At S_max the check lets the frame through unchanged. */
    for (size_t i = 0; i < 9450u; ++i) {
        buf[i % LS_FRAME_BYTES]++;
    }
    CHECK(ls_check(buf, LS_N));
    CHECK_EQ(sum_of(buf, LS_N), 9450);

    /* The estimate saturates instead of wrapping: 72,000 LEDs at full
     * white are 151.2A idle and 4,320A of channels. */
    const size_t n = 72000;
    uint8_t *big = malloc(n * LS_BYTES_PER_LED);
    REQUIRE_ALLOC(big);
    memset(big, 255, n * LS_BYTES_PER_LED);
    CHECK_EQ(ls_estimate_ua(big, n), UINT32_MAX);
    CHECK(!ls_check(big, n));
    CHECK_EQ(big[0], 0);
    free(big);
}

TEST_CASE(a_frame_at_exactly_the_cap_passes_the_check)
{
    /* 40 LEDs at a byte sum of 9,129: 84,000 + 716,000µA. */
    memset(buf, 0, 40 * 3);
    for (size_t i = 0; i < 9129u; ++i) {
        buf[i % (40 * 3)]++;
    }
    CHECK_EQ(ls_estimate_ua(buf, 40), 800000);
    CHECK(ls_check(buf, 40));
    CHECK_EQ(sum_of(buf, 40), 9129);
    uint32_t est = 0;
    CHECK_EQ(ls_limit(buf, 40, &est), LS_CAP_PASS);
    CHECK_EQ(est, 800000);
    /* 49 LEDs at 8,888: 799,999µA. */
    memset(buf, 0, 49 * 3);
    for (size_t i = 0; i < 8888u; ++i) {
        buf[i % (49 * 3)]++;
    }
    CHECK_EQ(ls_estimate_ua(buf, 49), 799999);
    CHECK(ls_check(buf, 49));
}

TEST_CASE(the_cap_writes_only_its_own_bytes)
{
    /* A guard after the frame stays as it was, scaled or not. */
    memset(buf, 0xA5, sizeof buf);
    memset(buf, 255, LS_FRAME_BYTES);
    CHECK_EQ(ls_limit(buf, LS_N, NULL), LS_CAP_SCALED);
    CHECK_EQ(buf[LS_FRAME_BYTES], 0xA5);
    CHECK_EQ(buf[LS_FRAME_BYTES - 1], 112);
    memset(buf, 255, 381 * 3);
    CHECK_EQ(ls_limit(buf, 381, NULL), LS_CAP_OFF);
    CHECK_EQ(buf[381 * 3], 0xA5);
}

/** A frame a mode builds: within the cap and through ls_check(). */
static int mode_holds(ls_mode_t mode, const ls_input_t *in)
{
    ls_frame_t f;
    const ls_cap_t r = ls_build(&f, mode, in);
    uint8_t copy[LS_FRAME_BYTES];
    memcpy(copy, f.grb, sizeof copy);
    return r == LS_CAP_REFUSED || r == LS_CAP_OFF || !ls_check(copy, LS_N)
           || memcmp(copy, f.grb, sizeof copy) != 0
           || est_of_sum(sum_of(f.grb, LS_N), LS_N) > LS_CAP_UA;
}

/* The F5B run of the plan's mock-up: (ms, A) and (ms, V), read by hand
 * from a LogView plot (rc-network.de, 2019-04-20), 10S at 40.2V. */
static const int32_t RUN_A[][2] = {
    { 0, 0 }, { 101, 2200 }, { 151, 23200 }, { 251, 62000 },
    { 302, 100800 }, { 352, 177000 }, { 402, 195700 }, { 452, 190200 },
    { 553, 179200 }, { 653, 165900 }, { 754, 154900 }, { 854, 150500 },
    { 955, 144500 }, { 1055, 136600 }, { 1156, 127800 }, { 1256, 120700 },
    { 1357, 115600 }, { 1457, 110800 }, { 1548, 107500 }, { 1598, 65500 },
    { 1648, 3800 }, { 1698, -11700 }, { 1749, -21200 }, { 1799, -24900 },
    { 1849, -11700 }, { 1899, 0 }, { 2663, 0 },
};
static const int32_t RUN_V[][2] = {
    { 0, 40260 }, { 101, 40220 }, { 151, 39880 }, { 201, 39190 },
    { 251, 38340 }, { 302, 37240 }, { 352, 34940 }, { 402, 34380 },
    { 452, 34300 }, { 553, 34420 }, { 754, 34540 }, { 854, 34500 },
    { 955, 34460 }, { 1055, 34520 }, { 1156, 34580 }, { 1256, 34580 },
    { 1357, 34660 }, { 1457, 34700 }, { 1548, 34720 }, { 1598, 36900 },
    { 1648, 38540 }, { 1698, 39140 }, { 1749, 39700 }, { 1799, 39830 },
    { 1849, 39580 }, { 1899, 39260 }, { 1950, 39260 }, { 2000, 39300 },
    { 2663, 39420 },
};

/** Linear interpolation of a (ms, value) table at t ms. */
static int64_t at(const int32_t (*tab)[2], size_t len, int32_t t)
{
    for (size_t i = 1; i < len; ++i) {
        if (t <= tab[i][0]) {
            const int64_t t0 = tab[i - 1][0], t1 = tab[i][0];
            const int64_t v0 = tab[i - 1][1], v1 = tab[i][1];
            return v0 + (v1 - v0) * (t - t0) / (t1 - t0);
        }
    }
    return tab[len - 1][1];
}

TEST_CASE(every_mode_stays_within_the_cap)
{
    int bad = 0;
    int lit = 0;
    ls_input_t in = { 0 };

    /* POWER over the F5B run, one frame a 20ms window, the peak as the
     * run's highest window power so far. */
    for (int32_t t = 0; t <= 2663; t += 20) {
        const int64_t ma = at(RUN_A, sizeof RUN_A / sizeof RUN_A[0], t);
        const int64_t mv = at(RUN_V, sizeof RUN_V / sizeof RUN_V[0], t);
        in.power_mw = (int32_t)(ma * mv / 1000);
        if (in.power_mw > in.peak_mw) {
            in.peak_mw = in.power_mw;
        }
        bad += mode_holds(LS_MODE_POWER, &in);
        lit += ls_share(LS_MODE_POWER, &in) > 0;
    }
    CHECK(in.peak_mw > 6000000); /* the run's peak is above 6kW */
    CHECK(lit > 50);

    /* TEMPERATURE from -40C to 150C in 0.0625C steps, and no sensor. */
    in.temp_ok = true;
    for (int32_t t = -40 * 16; t <= 150 * 16; ++t) {
        in.temp_x16 = t;
        bad += mode_holds(LS_MODE_TEMP, &in);
    }
    in.temp_ok = false;
    bad += mode_holds(LS_MODE_TEMP, &in);

    /* OFF, an unknown mode and no input. */
    bad += mode_holds(LS_MODE_OFF, &in);
    bad += mode_holds((ls_mode_t)7, &in);
    bad += mode_holds(LS_MODE_POWER, NULL);

    /* Every share at its own brightness. */
    in.peak_mw = 1000000;
    for (int32_t p = 0; p <= 1000000; p += 500) {
        in.power_mw = p;
        bad += mode_holds(LS_MODE_POWER, &in);
    }
    CHECK_EQ(bad, 0);
}

int main(void)
{
    RUN(full_white_comes_out_at_or_under_the_cap);
    RUN(the_plans_figures);
    RUN(every_uniform_colour_on_28_leds);
    RUN(a_million_random_frames);
    RUN(one_led_at_full_white_passes_unchanged);
    RUN(every_byte_sum_in_two_shapes);
    RUN(s_max_passes_and_s_max_plus_1_is_scaled);
    RUN(s_max_is_exact_for_every_strip_length);
    RUN(strips_of_1_28_29_and_300_leds);
    RUN(idle_current_at_the_cap_gives_all_off);
    RUN(check_refuses_a_frame_that_skipped_the_cap);
    RUN(a_frame_at_exactly_the_cap_passes_the_check);
    RUN(the_cap_writes_only_its_own_bytes);
    RUN(every_mode_stays_within_the_cap);
    return test_summary("ledstrip_cap");
}
