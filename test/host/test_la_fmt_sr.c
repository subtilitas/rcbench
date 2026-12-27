/**
 * @file
 * @brief The logic analyser's capture layouts (protocols/la/include/la_fmt.h)
 *         as sigrok session files (shared/la_sr/la_sr_cap.c): every layout
 *         built with la_fmt's own helpers, written through the adapter into
 *         la_sr, and read back through zlib sample by sample against a model of
 *         the levels.
 *
 * The failures under test: a sample that holds another level than the
 * model's at its time; a probe taken from the wrong state bit or named
 * after the wrong GPIO; a stamp that wraps at 2^32 and moves the time line
 * back; two changes on one stamp that become two edges; a change of an
 * unselected pin in the span that ends up as an edge; a raw nibble read
 * from the wrong half of its byte; a capture the adapter should refuse that
 * it writes instead.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "la_fmt.h"
#include "la_sr.h"
#include "la_sr_cap.h"
#include "la_sr_rd.h"

/** @brief A fixed time for the entries: 2026-12-08 00:00:00 UTC. */
#define MTIME 1796688000

/** @brief Events the edge captures here hold at most. */
#define EV_MAX 4096u

/* ------------------------------------------------------------ captures */

/** @brief An edge capture as la_fmt lays it out, and the model's view. */
typedef struct {
    uint8_t  buf[EV_MAX * LA_EVENT_BYTES_WIDE];
    uint32_t count;
    bool     wide;
    uint32_t stamp[EV_MAX];  /**< as written, wrapping                */
    uint32_t state[EV_MAX];  /**< as written                          */
} ecap_t;

static ecap_t g_e;
static la_sr_edge_t g_scratch[EV_MAX];
static uint32_t g_lcg = 2468u;

static uint32_t rnd(void)
{
    g_lcg = g_lcg * 1103515245u + 12345u;
    return g_lcg >> 8;
}

static void e_start(bool wide)
{
    memset(&g_e, 0, sizeof g_e);
    g_e.wide = wide;
}

static void e_add(uint32_t stamp, uint32_t state)
{
    if (g_e.count >= EV_MAX) {
        T_FAIL("more than %u events", EV_MAX);
        return;
    }
    g_e.stamp[g_e.count] = stamp;
    g_e.state[g_e.count] = state;
    g_e.count++;
}

/** @brief The events into la_fmt's layout, capacity = count. */
static la_sr_cap_t e_layout(uint8_t base, uint32_t mask, uint32_t hz)
{
    const uint32_t n = g_e.count;
    uint32_t *stamps = la_edge_stamps(g_e.buf);
    for (uint32_t i = 0u; i < n; i++) {
        stamps[i] = g_e.stamp[i];
    }
    if (g_e.wide) {
        uint32_t *s32 = (uint32_t *)(g_e.buf + (size_t)n * 4u);
        for (uint32_t i = 0u; i < n; i++) {
            s32[i] = g_e.state[i];
        }
    } else {
        uint8_t *s8 = la_edge_states(g_e.buf, n);
        for (uint32_t i = 0u; i < n; i++) {
            s8[i] = (uint8_t)g_e.state[i];
        }
    }
    /* The layout as la_fmt reads it back holds what was put in. */
    const la_edges_t view = {
        .stamps = la_edge_stamps(g_e.buf),
        .states = g_e.wide ? NULL : la_edge_states(g_e.buf, n),
        .states32 = g_e.wide ? (const uint32_t *)(g_e.buf + (size_t)n * 4u)
                             : NULL,
        .cap = n, .first = 0u, .count = n,
    };
    for (uint32_t i = 0u; i < n; i++) {
        uint32_t st = 0u;
        uint32_t ts = 0u;
        CHECK(la_edges_at(&view, i, &st, &ts));
        CHECK_EQ(ts, g_e.stamp[i]);
        CHECK_EQ(st, g_e.state[i] & (g_e.wide ? 0xFFFFFFFFu : 0xFFu));
    }
    const la_sr_cap_t c = {
        .fmt = g_e.wide ? LA_SR_FMT_WIDE : LA_SR_FMT_EDGE,
        .span_base = base, .mask = mask, .rate_hz = hz, .count = n,
        .data = g_e.buf,
        .bytes = n * (g_e.wide ? LA_EVENT_BYTES_WIDE : LA_EVENT_BYTES),
    };
    return c;
}

/** @brief The selected bits of @p state as probe levels, by the mask. */
static uint8_t probe_levels(uint32_t mask, uint32_t state)
{
    uint8_t v = 0u;
    unsigned k = 0u;
    for (unsigned b = 0u; b < 32u; b++) {
        if ((mask & (1u << b)) != 0u) {
            v |= (uint8_t)(((state >> b) & 1u) << k);
            k++;
        }
    }
    return v;
}

/**
 * @brief Write @p c, read it back, and hold every sample to the model: the
 *        level of the last event whose time falls on or before the sample.
 */
static void edge_round_trip(const la_sr_cap_t *c, la_sr_cap_info_t *info)
{
    sink_t s;
    sink_init(&s);
    zc_t z;
    la_sr_comp_t comp;
    zc_init(&z, &comp);
    la_sr_t w;
    const la_sr_err_t r = la_sr_cap_write(&w, c, g_scratch, EV_MAX, MTIME,
                                          sink_put, &s, &comp, info);
    CHECK_EQ(r, LA_SR_OK);
    zc_free(&z);
    if (r != LA_SR_OK) {
        free(s.b);
        return;
    }
    rd_t rd;
    size_t n = 0u;
    uint8_t *got = rd_samples(&s, &rd, &n);
    CHECK_EQ((uint64_t)n, info->samples);
    /* The model on its own unwrapped time line. */
    const uint64_t t0 = g_e.stamp[0];
    size_t e = 0u;
    uint8_t level = probe_levels(c->mask, g_e.state[0]);
    uint64_t tn = t0;
    for (size_t j = 0u; got != NULL && j < n; j++) {
        while (e + 1u < g_e.count) {
            const uint64_t next = tn
                + (uint32_t)(g_e.stamp[e + 1u] - g_e.stamp[e]);
            if ((next - t0) / info->div > j) {
                break;
            }
            e++;
            tn = next;
            level = probe_levels(c->mask, g_e.state[e]);
        }
        if (got[j] != level) {
            T_FAIL("sample %zu: %u, the model says %u", j, got[j], level);
            break;
        }
    }
    free(got);
    rd_free(&rd);
    free(s.b);
}

/* ------------------------------------------------------------ edge cases */

TEST_CASE(edge_one_pin_reads_back_sample_by_sample)
{
    e_start(false);
    uint32_t t = 1000u;
    uint8_t v = 0u;
    for (unsigned i = 0u; i < 600u; i++) {
        e_add(t, v);
        t += 1u + rnd() % 97u;
        v ^= 1u;
    }
    la_sr_cap_t c = e_layout(13u, 0x1u, 1000000u);
    la_sr_cap_info_t info;
    edge_round_trip(&c, &info);
    CHECK_EQ(info.probes, 1u);
    CHECK_STR_EQ(info.name[0], "GP13");
    CHECK_EQ(info.div, 1u);
    CHECK_EQ(info.samplerate_hz, 1000000u);
    CHECK_EQ(info.edges, 599u);
    CHECK_EQ(info.dropped, 0u);
    /* The capture ends one tick after its last event. */
    CHECK_EQ(info.samples, (uint64_t)(g_e.stamp[599] - g_e.stamp[0]) + 1u);
}

TEST_CASE(edge_span_pin_not_selected_is_dropped)
{
    /* A span of GP13 to GP15; GP13 and GP15 selected, GP14 toggles alone
     * every other event. */
    e_start(false);
    uint32_t t = 50u;
    uint32_t st = 0u;
    unsigned span_only = 0u;
    for (unsigned i = 0u; i < 400u; i++) {
        e_add(t, st);
        t += 3u + rnd() % 40u;
        const uint32_t pick = rnd() % 3u;
        st ^= 1u << pick;
        if (pick == 1u) {
            span_only++;
        }
    }
    /* The last change counted above is never added as an event. */
    const uint32_t last_pick_was_span =
        ((st ^ g_e.state[399]) == 2u) ? 1u : 0u;
    la_sr_cap_t c = e_layout(13u, 0x5u, 1000000u);
    la_sr_cap_info_t info;
    edge_round_trip(&c, &info);
    CHECK_EQ(info.probes, 2u);
    CHECK_STR_EQ(info.name[0], "GP13");
    CHECK_STR_EQ(info.name[1], "GP15");
    CHECK_EQ(info.dropped, span_only - last_pick_was_span);
    CHECK_EQ(info.edges + info.dropped, 399u);
}

TEST_CASE(edge_stamps_wrap_at_2_to_the_32)
{
    e_start(false);
    uint32_t t = 0xFFFFF000u;
    uint8_t v = 1u;
    for (unsigned i = 0u; i < 300u; i++) {
        e_add(t, v);
        t += 20u + rnd() % 30u;   /* wraps a third of the way in */
        v ^= 1u;
    }
    CHECK(g_e.stamp[299] < g_e.stamp[0]);
    la_sr_cap_t c = e_layout(22u, 0x1u, 1000000u);
    la_sr_cap_info_t info;
    edge_round_trip(&c, &info);
    CHECK_EQ(info.edges, 299u);
    CHECK_EQ(info.samples,
             (uint64_t)(uint32_t)(g_e.stamp[299] - g_e.stamp[0]) + 1u);
}

TEST_CASE(edge_two_changes_on_one_stamp_are_one)
{
    e_start(false);
    e_add(100u, 0x0u);
    e_add(110u, 0x1u);
    e_add(110u, 0x3u);   /* the same stamp: 0x3 stands */
    e_add(120u, 0x2u);
    e_add(120u, 0x3u);   /* and back to the level before: no edge */
    e_add(130u, 0x0u);
    e_add(130u, 0x0u);   /* a repeat on one stamp: merged, no change */
    la_sr_cap_t c = e_layout(0u, 0x3u, 1000000u);
    la_sr_cap_info_t info;
    edge_round_trip(&c, &info);
    CHECK_EQ(info.edges, 2u);    /* 110 to 3, 130 to 0 */
    CHECK_EQ(info.merged, 3u);
    CHECK_EQ(info.samples, 31u);
}

TEST_CASE(edge_change_on_the_first_stamp_is_the_start)
{
    e_start(false);
    e_add(7u, 0x0u);
    e_add(7u, 0x1u);
    e_add(9u, 0x0u);
    la_sr_cap_t c = e_layout(0u, 0x1u, 1000000u);
    la_sr_cap_info_t info;
    edge_round_trip(&c, &info);
    CHECK_EQ(info.edges, 1u);
    CHECK_EQ(info.merged, 1u);
}

TEST_CASE(wide_layout_reads_bits_past_the_first_byte)
{
    /* The servo node's layout: bit k is GPIO 16 + k. */
    e_start(true);
    uint32_t t = 0u;
    uint32_t st = 0u;
    for (unsigned i = 0u; i < 200u; i++) {
        e_add(t, st);
        t += 5u + rnd() % 11u;
        st ^= (rnd() & 1u) ? (1u << 17) : 1u;
        st ^= (rnd() & 1u) ? (1u << 4) : 0u;   /* unselected */
    }
    la_sr_cap_t c = e_layout(16u, (1u << 0) | (1u << 17), 1000000u);
    la_sr_cap_info_t info;
    edge_round_trip(&c, &info);
    CHECK_EQ(info.probes, 2u);
    CHECK_STR_EQ(info.name[0], "GP16");
    CHECK_STR_EQ(info.name[1], "GP33");
}

TEST_CASE(edge_long_gap_takes_a_divisor)
{
    /* 70s at 1MHz is past the 64MiB cap: every second tick is a sample. */
    e_start(false);
    e_add(0u, 0u);
    e_add(10u, 1u);
    e_add(70000000u, 0u);
    la_sr_cap_t c = e_layout(13u, 0x1u, 1000000u);
    la_sr_cap_info_t info;
    edge_round_trip(&c, &info);
    CHECK_EQ(info.div, 2u);
    CHECK_EQ(info.samplerate_hz, 500000u);
    CHECK_EQ(info.samples, 35000001u);
}

TEST_CASE(edge_metadata_names_the_rate_and_the_probes)
{
    e_start(false);
    e_add(0u, 0u);
    e_add(5u, 0x8u);
    la_sr_cap_t c = e_layout(13u, 0x9u, 1000000u);
    sink_t s;
    sink_init(&s);
    la_sr_t w;
    la_sr_cap_info_t info;
    CHECK_EQ(la_sr_cap_write(&w, &c, g_scratch, EV_MAX, MTIME, sink_put, &s,
                             NULL, &info), LA_SR_OK);
    rd_t rd;
    CHECK(rd_archive(s.b, s.n, &rd) == NULL);
    if (rd.n < 2u) {
        T_FAIL("no metadata entry");
        rd_free(&rd);
        free(s.b);
        return;
    }
    char meta[1024];
    const size_t m = rd.e[1].usize < sizeof meta - 1u ? rd.e[1].usize
                                                      : sizeof meta - 1u;
    memcpy(meta, rd.e[1].data, m);
    meta[m] = '\0';
    CHECK(strstr(meta, "samplerate=1 MHz\n") != NULL);
    CHECK(strstr(meta, "total probes=2\n") != NULL);
    CHECK(strstr(meta, "probe1=GP13\n") != NULL);
    CHECK(strstr(meta, "probe2=GP16\n") != NULL);
    rd_free(&rd);
    free(s.b);
}

/* ------------------------------------------------------------ raw */

/**
 * @brief Write a raw capture of @p n samples packed @p bits a sample with
 *        la_raw_put(), read it back, hold every sample to the model.
 */
static void raw_round_trip(uint8_t bits, uint32_t n, uint32_t mask,
                           unsigned want_probes)
{
    uint8_t *buf = calloc((size_t)n + 1u, 1u);
    uint8_t *ref = malloc((size_t)n + 1u);
    REQUIRE_ALLOC(buf);
    REQUIRE_ALLOC(ref);
    uint8_t v = 0u;
    for (uint32_t k = 0u; k < n; k++) {
        if (rnd() % 7u == 0u) {
            v = (uint8_t)rnd();
        }
        const uint8_t put = (bits == 4u) ? (uint8_t)(v & 0x0Fu) : v;
        la_raw_put(buf, bits, k, put);
        ref[k] = probe_levels(mask, put);
        CHECK_EQ(la_raw_get(buf, bits, k), put);
    }
    const la_sr_cap_t c = {
        .fmt = (bits == 4u) ? LA_SR_FMT_RAW4 : LA_SR_FMT_RAW8,
        .span_base = 2u, .mask = mask, .rate_hz = 25000000u, .count = n,
        .data = buf,
        .bytes = (bits == 4u) ? (n + 1u) / 2u : n,
    };
    sink_t s;
    sink_init(&s);
    zc_t z;
    la_sr_comp_t comp;
    zc_init(&z, &comp);
    la_sr_t w;
    la_sr_cap_info_t info;
    CHECK_EQ(la_sr_cap_write(&w, &c, NULL, 0u, MTIME, sink_put, &s, &comp,
                             &info), LA_SR_OK);
    zc_free(&z);
    CHECK_EQ(info.probes, want_probes);
    CHECK_EQ(info.samplerate_hz, 25000000u);
    CHECK_EQ(info.samples, (uint64_t)n);
    rd_t rd;
    size_t got_n = 0u;
    uint8_t *got = rd_samples(&s, &rd, &got_n);
    CHECK_EQ(got_n, (size_t)n);
    for (size_t k = 0u; got != NULL && k < got_n && k < n; k++) {
        if (got[k] != ref[k]) {
            T_FAIL("raw sample %zu: %u, the model says %u", k, got[k],
                   ref[k]);
            break;
        }
    }
    free(got);
    rd_free(&rd);
    free(s.b);
    free(buf);
    free(ref);
}

TEST_CASE(raw4_odd_count_reads_both_nibbles)
{
    raw_round_trip(4u, 100001u, 0xAu, 2u);   /* GP3 and GP5 */
}

TEST_CASE(raw4_all_four_bits)
{
    raw_round_trip(4u, 4096u, 0xFu, 4u);
}

TEST_CASE(raw8_eight_probes)
{
    raw_round_trip(8u, 300000u, 0xFFu, 8u);
}

TEST_CASE(raw8_selected_bits_only)
{
    raw_round_trip(8u, 777u, 0x41u, 2u);   /* GP2 and GP8 */
}

/* ------------------------------------------------------------ the ends */

TEST_CASE(empty_capture_is_a_whole_archive)
{
    const la_sr_cap_t c = {
        .fmt = LA_SR_FMT_EDGE, .span_base = 13u, .mask = 1u,
        .rate_hz = 1000000u, .count = 0u, .data = NULL, .bytes = 0u,
    };
    sink_t s;
    sink_init(&s);
    la_sr_t w;
    la_sr_cap_info_t info;
    CHECK_EQ(la_sr_cap_write(&w, &c, NULL, 0u, MTIME, sink_put, &s, NULL,
                             &info), LA_SR_OK);
    CHECK_EQ(info.samples, 0u);
    rd_t rd;
    size_t n = 1u;
    uint8_t *got = rd_samples(&s, &rd, &n);
    CHECK_EQ(n, 0u);
    free(got);
    rd_free(&rd);
    free(s.b);
}

TEST_CASE(one_event_is_one_sample)
{
    e_start(false);
    e_add(0xDEADBEEFu, 1u);
    la_sr_cap_t c = e_layout(13u, 0x1u, 1000000u);
    la_sr_cap_info_t info;
    edge_round_trip(&c, &info);
    CHECK_EQ(info.samples, 1u);
    CHECK_EQ(info.edges, 0u);
}

TEST_CASE(refused_captures)
{
    e_start(false);
    e_add(0u, 0u);
    e_add(4u, 1u);
    const la_sr_cap_t good = e_layout(13u, 0x1u, 1000000u);
    la_sr_cap_info_t info;
    la_sr_t w;
    sink_t s;
    sink_init(&s);
    la_sr_cap_t c = good;
    c.mask = 0u;
    CHECK_EQ(la_sr_cap_check(&c, &info), LA_SR_ARG);
    c = good;
    c.mask = 1u << 8;    /* past an 8-bit state */
    CHECK_EQ(la_sr_cap_check(&c, &info), LA_SR_ARG);
    c = good;
    c.fmt = LA_SR_FMT_RAW4;
    c.mask = 1u << 4;    /* past a nibble */
    CHECK_EQ(la_sr_cap_check(&c, &info), LA_SR_ARG);
    c = good;
    c.fmt = LA_SR_FMT_WIDE;
    c.mask = 0x1FFu;     /* nine probes */
    c.bytes = 16u;
    CHECK_EQ(la_sr_cap_check(&c, &info), LA_SR_ARG);
    c = good;
    c.bytes = 9u;        /* two events take 10 */
    CHECK_EQ(la_sr_cap_check(&c, &info), LA_SR_ARG);
    c = good;
    c.rate_hz = 0u;
    CHECK_EQ(la_sr_cap_check(&c, &info), LA_SR_ARG);
    c = good;
    c.fmt = LA_SR_FMT_NONE;
    CHECK_EQ(la_sr_cap_check(&c, &info), LA_SR_ARG);
    c = good;
    c.span_base = 99u;
    c.mask = 0x2u;       /* GPIO 100 has no 2-digit name */
    CHECK_EQ(la_sr_cap_check(&c, &info), LA_SR_ARG);
    CHECK_EQ(la_sr_cap_check(NULL, &info), LA_SR_ARG);
    /* An edge capture needs room for its events. */
    CHECK_EQ(la_sr_cap_write(&w, &good, g_scratch, 1u, MTIME, sink_put, &s,
                             NULL, &info), LA_SR_ARG);
    CHECK_EQ(la_sr_cap_write(&w, &good, NULL, 0u, MTIME, sink_put, &s, NULL,
                             &info), LA_SR_ARG);
    CHECK_EQ(la_sr_cap_write(NULL, &good, g_scratch, EV_MAX, MTIME,
                             sink_put, &s, NULL, &info), LA_SR_ARG);
    CHECK_EQ(s.n, 0u);
    /* The info pointer may be NULL. */
    CHECK_EQ(la_sr_cap_write(&w, &good, g_scratch, EV_MAX, MTIME, sink_put,
                             &s, NULL, NULL), LA_SR_OK);
    free(s.b);
    CHECK_STR_EQ(la_sr_fmt_name(LA_SR_FMT_EDGE), "edge");
    CHECK_STR_EQ(la_sr_fmt_name(LA_SR_FMT_WIDE), "wide edge");
    CHECK_STR_EQ(la_sr_fmt_name(LA_SR_FMT_RAW4), "raw 4-bit");
    CHECK_STR_EQ(la_sr_fmt_name(LA_SR_FMT_RAW8), "raw 8-bit");
    CHECK_STR_EQ(la_sr_fmt_name((la_sr_fmt_t)9), "none");
}

TEST_CASE(a_failing_sink_fails_the_write)
{
    e_start(false);
    for (unsigned i = 0u; i < 50u; i++) {
        e_add(i * 3u, i & 1u);
    }
    la_sr_cap_t c = e_layout(13u, 0x1u, 1000000u);
    sink_t s;
    sink_init(&s);
    s.fail_at = 40u;
    la_sr_t w;
    CHECK_EQ(la_sr_cap_write(&w, &c, g_scratch, EV_MAX, MTIME, sink_put, &s,
                             NULL, NULL), LA_SR_WRITE);
    free(s.b);
}

int main(void)
{
    RUN(edge_one_pin_reads_back_sample_by_sample);
    RUN(edge_span_pin_not_selected_is_dropped);
    RUN(edge_stamps_wrap_at_2_to_the_32);
    RUN(edge_two_changes_on_one_stamp_are_one);
    RUN(edge_change_on_the_first_stamp_is_the_start);
    RUN(wide_layout_reads_bits_past_the_first_byte);
    RUN(edge_long_gap_takes_a_divisor);
    RUN(edge_metadata_names_the_rate_and_the_probes);
    RUN(raw4_odd_count_reads_both_nibbles);
    RUN(raw4_all_four_bits);
    RUN(raw8_eight_probes);
    RUN(raw8_selected_bits_only);
    RUN(empty_capture_is_a_whole_archive);
    RUN(one_event_is_one_sample);
    RUN(refused_captures);
    RUN(a_failing_sink_fails_the_write);
    return test_summary("la_fmt_sr");
}
