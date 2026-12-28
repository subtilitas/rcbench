/**
 * @file
 * @brief PPM sum input decoder, fed edge streams that a generator in this file
 *         builds from channel widths, a frame length, a mark and a polarity.
 *
 * The generator is written apart from protocols/ppm; one test drives the
 * decoder from that module's output as a cross-check, and none uses it as the
 * oracle of a rule.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "ppm.h"
#include "ppmin.h"

typedef struct {
    uint32_t t;   /* time of the edge, us */
    bool level;   /* level after it */
} edge_t;

#define MAX_EDGES  4096u
#define MAX_FRAMES 128u

static edge_t g_e[MAX_EDGES];
static size_t g_ne;
static ppmin_frame_t g_fr[MAX_FRAMES];
static size_t g_nf;
static size_t g_at[MAX_FRAMES]; /* edge index each frame came out at */

static void stream_clear(void)
{
    g_ne = 0u;
    g_nf = 0u;
}

static void add(uint32_t t, bool level)
{
    g_e[g_ne].t = t;
    g_e[g_ne].level = level;
    ++g_ne;
}

/* One mark at t: the mark level, then the idle level after `mark` us. */
static void add_mark(uint32_t t, uint16_t mark, bool neg)
{
    add(t, !neg);
    add(t + mark, neg);
}

/* One frame from *t: a mark per channel, a terminating mark, a sync slot
 * that fills the frame to frame_us.  Advances *t by frame_us when the
 * channels leave room, else by their sum. */
static void frame(uint32_t *t, const uint16_t *w, unsigned n,
                  uint32_t frame_us, uint16_t mark, bool neg)
{
    uint32_t t0 = *t;
    uint32_t sum = 0u;

    for (unsigned i = 0u; i < n; ++i) {
        add_mark(*t, mark, neg);
        *t += w[i];
        sum += w[i];
    }
    add_mark(*t, mark, neg);
    *t = t0 + (frame_us > sum ? frame_us : sum + 2700u);
}

/* Widths of frame f: 1000us to 1990us, all different, moving with f. */
static void widths(uint16_t *w, unsigned n, unsigned f)
{
    for (unsigned i = 0u; i < n; ++i) {
        w[i] = (uint16_t)(1000u + ((i * 67u + f * 13u) % 100u) * 10u);
    }
}

static uint32_t g_seed = 1u;

/* A signed uniform error in [-j, j]. */
static int32_t jit(int32_t j)
{
    g_seed = g_seed * 1664525u + 1013904223u;
    return j == 0 ? 0 : (int32_t)((g_seed >> 16) % (uint32_t)(2 * j + 1)) - j;
}

/* Feeds the stream; by 16-bit stamps, or by deltas.  Every edge moves by an
 * error of up to `err` us.  Frames land in g_fr. */
static void feed(ppmin_t *d, bool stamps, int32_t err)
{
    uint32_t prev = 0u;

    for (size_t i = 0u; i < g_ne; ++i) {
        const uint32_t t = g_e[i].t + (uint32_t)jit(err);
        ppmin_frame_t f;
        bool got;

        if (stamps) {
            got = ppmin_stamp(d, g_e[i].level, (uint16_t)t, &f);
        } else {
            const uint32_t dl = i == 0u ? 0u : t - prev;
            got = ppmin_edge(d, g_e[i].level,
                             (uint16_t)(dl > 65535u ? 65535u : dl), &f);
        }
        prev = t;
        if (got && g_nf < MAX_FRAMES) {
            g_at[g_nf] = i;
            g_fr[g_nf++] = f;
        }
    }
}

static ppmin_stats_t stats(const ppmin_t *d)
{
    ppmin_stats_t s;

    ppmin_stats(d, &s);
    return s;
}

/* F frames of n channels from `start`, then the first mark of the next. */
static void build(unsigned n, unsigned frames_n, uint32_t frame_us,
                  uint16_t mark, bool neg, uint32_t start)
{
    uint32_t t = start;
    uint16_t w[PPMIN_CH_MAX + 2];

    stream_clear();
    for (unsigned f = 0u; f < frames_n; ++f) {
        widths(w, n, f);
        frame(&t, w, n, frame_us, mark, neg);
    }
    add_mark(t, mark, neg);
    /* The edge after that mark's rise or fall shows the frame before it. */
    add(t + 1000u, !neg);
}

TEST_CASE(every_shape_decodes_to_its_widths_in_both_polarities)
{
    static const uint8_t ns[] = {4, 8, 12, 16};
    static const uint32_t fl[] = {18000u, 22500u, 40000u};
    static const uint16_t marks[] = {100u, 300u, 500u};
    unsigned shapes = 0u;

    for (unsigned a = 0u; a < 4u; ++a) {
        for (unsigned b = 0u; b < 3u; ++b) {
            for (unsigned c = 0u; c < 3u; ++c) {
                for (unsigned neg = 0u; neg < 2u; ++neg) {
                    uint16_t w[PPMIN_CH_MAX];
                    uint32_t sum = 0u;
                    ppmin_t d;

                    for (unsigned f = 0u; f < 6u; ++f) {
                        uint32_t s1 = 0u;

                        widths(w, ns[a], f);
                        for (unsigned i = 0u; i < ns[a]; ++i) {
                            s1 += w[i];
                        }
                        sum = s1 > sum ? s1 : sum;
                    }
                    if (fl[b] < sum + 2700u) {
                        continue;
                    }
                    ++shapes;
                    build(ns[a], 6u, fl[b], marks[c], neg != 0u, 100u);
                    ppmin_init(&d);
                    feed(&d, neg != 0u, 0);
                    /* The first frame has no sync slot before it, the second
                     * waits for the lock: frames 3 to 6 are shown. */
                    CHECK_EQ(g_nf, 4u);
                    for (unsigned k = 0u; k < g_nf; ++k) {
                        uint16_t e[PPMIN_CH_MAX];
                        uint32_t es = 0u;

                        widths(e, ns[a], k + 2u);
                        for (unsigned i = 0u; i < ns[a]; ++i) {
                            es += e[i];
                            CHECK_EQ(g_fr[k].slot_us[i], e[i]);
                        }
                        CHECK_EQ(g_fr[k].n, ns[a]);
                        CHECK_EQ(g_fr[k].mark_us, marks[c]);
                        CHECK_EQ(g_fr[k].negative, neg != 0u);
                        /* A gap over 32767us is cut to it: 4 channels at
                         * 40ms. */
                        CHECK_EQ(g_fr[k].frame_us,
                                 (fl[b] - es - marks[c] > PPMIN_DELTA_MAX)
                                     ? es + PPMIN_DELTA_MAX + marks[c]
                                     : fl[b]);
                        CHECK(es + PPMIN_SYNC_MIN_US <= g_fr[k].frame_us);
                    }
                    CHECK_EQ(stats(&d).frames, 4u);
                    CHECK_EQ(stats(&d).pending, 1u);
                    CHECK_EQ(stats(&d).glitches + stats(&d).missed_edges
                                 + stats(&d).bad_slot + stats(&d).bad_count,
                             0u);
                }
            }
        }
    }
    CHECK(shapes >= 40u);
}

TEST_CASE(deltas_and_stamps_give_the_same_frames)
{
    ppmin_t a;
    ppmin_t b;

    build(8u, 5u, 22500u, 300u, false, 0u);
    ppmin_init(&a);
    feed(&a, false, 0);
    CHECK_EQ(g_nf, 3u);
    ppmin_init(&b);
    g_nf = 0u;
    feed(&b, true, 0);
    CHECK_EQ(g_nf, 3u);
    CHECK_EQ(stats(&a).frames, stats(&b).frames);
}

TEST_CASE(the_16_bit_stamp_wraps_inside_a_frame_and_inside_a_slot)
{
    /* Start 100us before the wrap: the first frames cross 65536 at several
     * places over the run. */
    for (uint32_t start = 65400u; start < 65400u + 3000u; start += 997u) {
        ppmin_t d;

        build(8u, 8u, 22500u, 300u, false, start);
        ppmin_init(&d);
        feed(&d, true, 0);
        CHECK_EQ(g_nf, 6u);
        for (unsigned k = 0u; k < g_nf; ++k) {
            uint16_t e[8];

            widths(e, 8u, k + 2u);
            CHECK_EQ(memcmp(g_fr[k].slot_us, e, sizeof(e)), 0);
        }
        CHECK_EQ(stats(&d).glitches + stats(&d).missed_edges + stats(&d).bad_slot
                     + stats(&d).bad_count,
                 0u);
    }
}

TEST_CASE(jitter_on_every_edge_moves_a_slot_by_twice_the_error_at_most)
{
    static const int32_t errs[] = {2, 10};

    for (unsigned e = 0u; e < 2u; ++e) {
        for (unsigned neg = 0u; neg < 2u; ++neg) {
            ppmin_t d;

            build(8u, 20u, 22500u, 300u, neg != 0u, 5000u);
            ppmin_init(&d);
            feed(&d, true, errs[e]);
            /* No frame is lost to the error. */
            CHECK_EQ(g_nf, 18u);
            for (unsigned k = 0u; k < g_nf; ++k) {
                uint16_t w[8];

                widths(w, 8u, k + 2u);
                for (unsigned i = 0u; i < 8u; ++i) {
                    const int32_t diff = (int32_t)g_fr[k].slot_us[i] - w[i];

                    CHECK(diff <= 2 * errs[e] && diff >= -2 * errs[e]);
                }
                const int32_t md = (int32_t)g_fr[k].mark_us - 300;

                CHECK(md <= 2 * errs[e] && md >= -2 * errs[e]);
                CHECK_EQ(g_fr[k].negative, neg != 0u);
            }
            CHECK_EQ(stats(&d).bad_slot + stats(&d).bad_count, 0u);
        }
    }
}

/* One frame of 4 channels with the width of channel 2 given, in a locked
 * stream of 4-channel frames; returns the counters afterwards. */
static ppmin_stats_t with_slot(uint16_t w2, ppmin_t *d)
{
    uint32_t t = 0u;
    uint16_t w[4];

    stream_clear();
    for (unsigned f = 0u; f < 5u; ++f) {
        widths(w, 4u, f);
        if (f == 3u) {
            w[1] = w2;
        }
        frame(&t, w, 4u, 22500u, 300u, false);
    }
    add_mark(t, 300u, false);
    ppmin_init(d);
    feed(d, false, 0);
    return stats(d);
}

TEST_CASE(a_channel_slot_is_700_to_2300_and_the_gap_to_the_sync_slot_is_bad)
{
    static const uint16_t good[] = {700u, 701u, 2299u, 2300u};
    static const uint16_t bad[] = {699u, 2301u, 2500u, 2699u};
    ppmin_t d;

    for (unsigned i = 0u; i < 4u; ++i) {
        const ppmin_stats_t s = with_slot(good[i], &d);

        CHECK_EQ(s.bad_slot, 0u);
        CHECK_EQ(s.frames, 3u);
        CHECK_EQ(g_fr[1].slot_us[1], good[i]);
    }
    for (unsigned i = 0u; i < 4u; ++i) {
        const ppmin_stats_t s = with_slot(bad[i], &d);

        /* Frame 4 is dropped; frame 5 follows the next sync and is shown. */
        CHECK_EQ(s.bad_slot, 1u);
        CHECK_EQ(s.frames, 2u);
    }
}

TEST_CASE(a_slot_of_2700_is_a_sync_slot_and_splits_the_frame)
{
    ppmin_t d;
    const ppmin_stats_t s = with_slot(2700u, &d);

    /* Channel 2 closes a frame of 1 channel; the 2 left before the true sync
     * are a frame of 2. */
    CHECK_EQ(s.bad_slot, 0u);
    CHECK_EQ(s.bad_count, 2u);
    CHECK_EQ(s.frames, 2u);
}

TEST_CASE(a_long_sync_slot_of_any_length_is_a_sync_slot)
{
    ppmin_t d;
    uint32_t t = 0u;
    uint16_t w[4];

    stream_clear();
    for (unsigned f = 0u; f < 5u; ++f) {
        widths(w, 4u, f);
        frame(&t, w, 4u, f == 3u ? 60000u : 22500u, 300u, true);
    }
    add_mark(t, 300u, true);
    add(t + 1000u, false);
    ppmin_init(&d);
    feed(&d, false, 0);
    CHECK_EQ(g_nf, 3u);
    CHECK_EQ(g_fr[0].frame_us, 22500u);
    /* The sync gap is cut at 32767us: the frame length is the 4 slots, the
     * cut gap and the mark. */
    widths(w, 4u, 3u);
    CHECK_EQ(g_fr[1].frame_us, (uint32_t)(w[0] + w[1] + w[2] + w[3])
                                   + PPMIN_DELTA_MAX + 300u);
    CHECK_EQ(g_fr[2].frame_us, 22500u);
    CHECK_EQ(stats(&d).bad_count, 0u);
}

TEST_CASE(a_stream_without_a_sync_slot_shows_nothing)
{
    ppmin_t d;
    uint32_t t = 0u;

    stream_clear();
    for (unsigned i = 0u; i < 200u; ++i) {
        add_mark(t, 300u, false);
        t += 1000u + (i % 7u) * 100u;
    }
    ppmin_init(&d);
    feed(&d, false, 0);
    CHECK_EQ(g_nf, 0u);
    CHECK_EQ(stats(&d).frames + stats(&d).bad_slot + stats(&d).bad_count
                 + stats(&d).pending,
             0u);
}

TEST_CASE(the_channel_count_is_4_to_16_and_17_slots_drop_the_frame)
{
    static const uint8_t ns[] = {1, 2, 3, 17, 18};

    for (unsigned i = 0u; i < 5u; ++i) {
        ppmin_t d;
        uint32_t t = 0u;
        uint16_t w[20];

        stream_clear();
        for (unsigned f = 0u; f < 6u; ++f) {
            widths(w, ns[i], f);
            frame(&t, w, ns[i], 40000u, 300u, false);
        }
        add_mark(t, 300u, false);
        ppmin_init(&d);
        feed(&d, false, 0);
        CHECK_EQ(g_nf, 0u);
        CHECK(stats(&d).bad_count >= 4u);
        CHECK_EQ(stats(&d).frames, 0u);
    }
    for (unsigned n = 4u; n <= 16u; ++n) {
        ppmin_t d;

        build(n, 6u, 40000u, 300u, false, 0u);
        ppmin_init(&d);
        feed(&d, false, 0);
        CHECK_EQ(g_nf, 4u);
        CHECK_EQ(g_fr[0].n, n);
    }
}

/* 4 frames of n0 channels, then `k` of n1, then 4 of n0, all in one run. */
static void count_change(unsigned n0, unsigned n1, unsigned k, ppmin_t *d)
{
    uint32_t t = 0u;
    uint16_t w[PPMIN_CH_MAX];

    stream_clear();
    for (unsigned f = 0u; f < 4u + k + 4u; ++f) {
        const unsigned n = (f >= 4u && f < 4u + k) ? n1 : n0;

        widths(w, n, f);
        frame(&t, w, n, 40000u, 300u, false);
    }
    add_mark(t, 300u, false);
    ppmin_init(d);
    feed(d, false, 0);
}

TEST_CASE(one_or_two_frames_with_another_count_are_dropped_and_the_lock_stays)
{
    for (unsigned k = 1u; k <= 2u; ++k) {
        ppmin_t d;

        count_change(8u, 6u, k, &d);
        CHECK_EQ(stats(&d).bad_count, k);
        /* 8 + k frames in all; the first has no sync slot before it and the
         * second pends: the 4 after the odd frames and the 2 before are
         * shown, all of 8 channels. */
        CHECK_EQ(g_nf, 6u);
        for (size_t i = 0u; i < g_nf; ++i) {
            CHECK_EQ(g_fr[i].n, 8u);
        }
    }
}

TEST_CASE(three_frames_in_a_row_with_a_new_count_move_the_lock)
{
    ppmin_t d;

    count_change(8u, 6u, 5u, &d);
    /* 2 frames of 8 are shown.  Of the 5 frames of 6, 2 are dropped and the
     * 3rd moves the lock, and so do the 2 after it.  The 4 frames of 8 that
     * follow are a change back: 2 dropped, the 3rd and the 4th shown. */
    CHECK_EQ(stats(&d).bad_count, 4u);
    CHECK_EQ(g_fr[0].n, 8u);
    CHECK_EQ(g_fr[1].n, 8u);
    CHECK_EQ(g_fr[2].n, 6u);
    CHECK_EQ(g_fr[3].n, 6u);
    CHECK_EQ(g_fr[4].n, 6u);
    CHECK_EQ(g_fr[5].n, 8u);
    CHECK_EQ(g_fr[6].n, 8u);
    CHECK_EQ(g_nf, 7u);
}

TEST_CASE(frames_with_alternating_counts_never_move_the_lock)
{
    ppmin_t d;
    uint32_t t = 0u;
    uint16_t w[16];

    stream_clear();
    for (unsigned f = 0u; f < 20u; ++f) {
        const unsigned n = (f < 3u || f % 2u == 0u) ? 8u : 7u;

        widths(w, n, f);
        frame(&t, w, n, 40000u, 300u, false);
    }
    add_mark(t, 300u, false);
    ppmin_init(&d);
    feed(&d, false, 0);
    for (size_t i = 0u; i < g_nf; ++i) {
        CHECK_EQ(g_fr[i].n, 8u);
    }
    CHECK(stats(&d).bad_count >= 8u);
}

TEST_CASE(a_missed_edge_is_two_edges_of_one_level_and_drops_one_frame)
{
    /* Remove each kind of edge, in the middle of frame 4 of 8. */
    for (unsigned neg = 0u; neg < 2u; ++neg) {
        for (unsigned which = 0u; which < 2u; ++which) {
            ppmin_t d;
            size_t at;

            build(8u, 8u, 22500u, 300u, neg != 0u, 0u);
            /* Frame 4 starts at edge 3 * 18 = 54; its channel 3 mark is
             * 4 edges on. */
            at = 54u + 4u + which;
            memmove(&g_e[at], &g_e[at + 1u], (g_ne - at - 1u) * sizeof(g_e[0]));
            --g_ne;
            ppmin_init(&d);
            feed(&d, false, 0);
            CHECK_EQ(stats(&d).missed_edges, 1u);
            CHECK_EQ(g_nf, 5u);
            for (size_t i = 0u; i < g_nf; ++i) {
                CHECK_EQ(g_fr[i].n, 8u);
            }
        }
    }
}

/* 8 frames of 8 channels of one width each, from time 0. */
static void flat(uint16_t width)
{
    uint32_t t = 0u;
    uint16_t w[8];

    stream_clear();
    for (unsigned i = 0u; i < 8u; ++i) {
        w[i] = width;
    }
    for (unsigned f = 0u; f < 8u; ++f) {
        frame(&t, w, 8u, 22500u, 300u, false);
    }
    add_mark(t, 300u, false);
    add(t + 1000u, true);
}

TEST_CASE(a_missed_mark_merges_two_slots_and_the_count_catches_it)
{
    ppmin_t d;
    size_t at = 54u + 6u; /* both edges of the mark that starts channel 4 */

    /* 1000us and 1000us merge to 2000us: a channel slot, 7 in the frame. */
    flat(1000u);
    memmove(&g_e[at], &g_e[at + 2u], (g_ne - at - 2u) * sizeof(g_e[0]));
    g_ne -= 2u;
    ppmin_init(&d);
    feed(&d, false, 0);
    CHECK_EQ(stats(&d).bad_count, 1u);
    CHECK_EQ(stats(&d).bad_slot, 0u);
    CHECK_EQ(stats(&d).missed_edges, 0u);
    CHECK_EQ(g_nf, 5u);

    /* 1500us and 1500us merge to 3000us: a sync slot, so the frame splits
     * into 3 channels and 4. */
    flat(1500u);
    memmove(&g_e[at], &g_e[at + 2u], (g_ne - at - 2u) * sizeof(g_e[0]));
    g_ne -= 2u;
    ppmin_init(&d);
    g_nf = 0u;
    feed(&d, false, 0);
    CHECK_EQ(stats(&d).bad_count, 2u);
    CHECK_EQ(g_nf, 5u);
}

TEST_CASE(a_spurious_pulse_is_a_glitch_and_costs_the_frame_it_is_in)
{
    static const uint32_t at_us[] = {
        /* in the space of channel 3, in a mark, in the sync gap */
        3u * 22500u + 3000u + 700u,
        3u * 22500u + 3000u + 100u,
        3u * 22500u + 20000u,
    };

    for (unsigned neg = 0u; neg < 2u; ++neg) {
        for (unsigned i = 0u; i < 3u; ++i) {
            ppmin_t d;
            const uint32_t t = at_us[i];
            size_t j = 0u;

            build(8u, 8u, 22500u, 300u, neg != 0u, 0u);
            while (g_e[j].t < t) {
                ++j;
            }
            memmove(&g_e[j + 2u], &g_e[j], (g_ne - j) * sizeof(g_e[0]));
            g_e[j].t = t;
            g_e[j].level = g_e[j + 2u].level ? false : true;
            g_e[j + 1u].t = t + 5u;
            g_e[j + 1u].level = g_e[j + 2u].level;
            g_ne += 2u;
            ppmin_init(&d);
            feed(&d, false, 0);
            CHECK(stats(&d).glitches >= 1u);
            CHECK(g_nf <= 5u && g_nf >= 3u);
            for (size_t k = 0u; k < g_nf; ++k) {
                CHECK_EQ(g_fr[k].n, 8u);
            }
        }
    }
}

/* A pulse of `width` us that leaves the line's level at time t, inserted in
 * time order. */
static void pulse_at(uint32_t t, uint16_t width)
{
    size_t j = 0u;
    bool lvl;

    while (j < g_ne && g_e[j].t <= t) {
        ++j;
    }
    lvl = g_e[j - 1u].level;
    memmove(&g_e[j + 2u], &g_e[j], (g_ne - j) * sizeof(g_e[0]));
    g_e[j].t = t;
    g_e[j].level = !lvl;
    g_e[j + 1u].t = t + width;
    g_e[j + 1u].level = lvl;
    g_ne += 2u;
}

/* Every frame that came out is one of the frames of build(8, ...) with its
 * own widths, length, mark and polarity, and the counters agree. */
static void all_genuine(const ppmin_t *d, bool neg)
{
    for (size_t k = 0u; k < g_nf; ++k) {
        bool found = false;

        for (unsigned f = 0u; f < 16u; ++f) {
            uint16_t w[8];

            widths(w, 8u, f);
            if (memcmp(g_fr[k].slot_us, w, sizeof(w)) == 0) {
                found = true;
            }
        }
        CHECK(found);
        CHECK_EQ(g_fr[k].n, 8u);
        CHECK_EQ(g_fr[k].frame_us, 22500u);
        CHECK_EQ(g_fr[k].mark_us, 300u);
        CHECK_EQ(g_fr[k].negative, neg);
    }
    CHECK_EQ(stats(d).frames, (uint32_t)g_nf);
}

/* A frame is nothing until the pulse that ends its sync slot has passed the
 * glitch check: it comes out at the next edge, a falling edge whose
 * interval is 20us or more. */
TEST_CASE(a_frame_comes_out_at_the_edge_after_the_one_that_ends_its_sync_slot)
{
    for (unsigned neg = 0u; neg < 2u; ++neg) {
        ppmin_t d;

        build(8u, 8u, 22500u, 300u, neg != 0u, 0u);
        ppmin_init(&d);
        feed(&d, false, 0);
        CHECK_EQ(g_nf, 6u);
        for (size_t k = 0u; k < g_nf; ++k) {
            /* Edge 18 * (k + 3) + 1 ends the sync slot of generated frame
             * k + 2: the mark's end when it is the rise (negative), the next
             * edge after it otherwise. */
            CHECK_EQ(g_at[k], 18u * (k + 3u) + 1u + (neg != 0u ? 1u : 0u));
        }
        all_genuine(&d, neg != 0u);
    }
}

/* A spurious pulse that ends a sync slot early: in the gap (positive: a rise)
 * or inside the first mark of the next frame (negative: a rise in the low
 * mark).  Nothing comes out of it: not the frame, and not a changed length. */
TEST_CASE(a_glitch_that_ends_the_sync_slot_early_publishes_nothing)
{
    for (unsigned neg = 0u; neg < 2u; ++neg) {
        ppmin_t d;
        /* Frame 4 starts at 4 * 22500; the next one 22500 later. */
        const uint32_t t = neg != 0u ? 5u * 22500u + 100u : 5u * 22500u - 2500u;

        build(8u, 8u, 22500u, 300u, neg != 0u, 0u);
        pulse_at(t, 5u);
        ppmin_init(&d);
        feed(&d, false, 0);
        CHECK_EQ(stats(&d).glitches, 1u);
        /* Frames 2 and 3 before the pulse, 6 and 7 after the decoder found a
         * sync slot again. */
        CHECK_EQ(g_nf, 4u);
        all_genuine(&d, neg != 0u);
    }
}

TEST_CASE(a_glitch_at_the_sync_end_does_not_move_the_lock_or_the_counters)
{
    for (unsigned neg = 0u; neg < 2u; ++neg) {
        ppmin_t d;
        const uint32_t t = neg != 0u ? 3u * 22500u + 100u : 3u * 22500u - 2500u;

        /* The pulse is at the closure that would show the first frame. */
        build(8u, 10u, 22500u, 300u, neg != 0u, 0u);
        pulse_at(t, 5u);
        ppmin_init(&d);
        feed(&d, false, 0);
        CHECK_EQ(stats(&d).glitches, 1u);
        CHECK_EQ(stats(&d).bad_count + stats(&d).bad_slot, 0u);
        all_genuine(&d, neg != 0u);
        CHECK(g_nf >= 1u);
        /* The first frame shown is the 2nd of a run of 2 frames the glitch
         * did not touch. */
        CHECK_EQ(stats(&d).pending, 2u);
    }
}

TEST_CASE(a_glitch_in_a_slot_or_right_after_the_sync_slot_shows_no_wrong_frame)
{
    /* In the space of channel 3 of frame 4, and 400us after the sync slot's
     * last edge, the space after its mark, in both polarities. */
    static const uint32_t at_us[] = {4u * 22500u + 2200u, 5u * 22500u + 500u};

    for (unsigned neg = 0u; neg < 2u; ++neg) {
        for (unsigned i = 0u; i < 2u; ++i) {
            ppmin_t d;

            build(8u, 8u, 22500u, 300u, neg != 0u, 0u);
            pulse_at(at_us[i], 5u);
            ppmin_init(&d);
            feed(&d, false, 0);
            CHECK_EQ(stats(&d).glitches, 1u);
            CHECK(g_nf >= 3u && g_nf <= 5u);
            all_genuine(&d, neg != 0u);
        }
    }
}

TEST_CASE(a_resync_between_the_sync_edge_and_the_next_edge_drops_the_frame)
{
    for (unsigned neg = 0u; neg < 2u; ++neg) {
        ppmin_t d;
        ppmin_frame_t f;
        /* The edge that ends the sync slot of generated frame 4. */
        const size_t cut = 18u * 5u + (neg != 0u ? 1u : 0u);

        build(8u, 8u, 22500u, 300u, neg != 0u, 0u);
        ppmin_init(&d);
        for (size_t i = 0u; i <= cut; ++i) {
            const uint32_t dl = i == 0u ? 0u : g_e[i].t - g_e[i - 1u].t;

            if (ppmin_edge(&d, g_e[i].level, (uint16_t)dl, &f)) {
                g_fr[g_nf++] = f;
            }
        }
        CHECK_EQ(g_nf, 2u);
        ppmin_resync(&d);
        CHECK_EQ(stats(&d).frames, 2u);
        for (size_t i = cut + 1u; i < g_ne; ++i) {
            const uint32_t dl = i == cut + 1u ? 0u : g_e[i].t - g_e[i - 1u].t;

            if (ppmin_edge(&d, g_e[i].level, (uint16_t)dl, &f)) {
                g_fr[g_nf++] = f;
            }
        }
        all_genuine(&d, neg != 0u);
        CHECK_EQ(stats(&d).restarts, 1u);
        /* Frame 4 is gone; the next sync slot starts frame 6. */
        CHECK_EQ(g_nf, 4u);
    }
}

TEST_CASE(a_dip_in_the_mark_before_the_sync_slot_costs_only_its_own_frame)
{
    for (unsigned neg = 0u; neg < 2u; ++neg) {
        ppmin_t d;
        /* The terminating mark of frame 4 is edges 18 * 4 + 16 and + 17. */
        const size_t at = 18u * 4u + 16u;

        flat(1100u);
        if (neg != 0u) {
            for (size_t i = 0u; i < g_ne; ++i) {
                g_e[i].level = !g_e[i].level;
            }
        }
        /* The mark level leaves for 5us, 100us into the mark. */
        memmove(&g_e[at + 3u], &g_e[at + 1u], (g_ne - at - 1u) * sizeof(g_e[0]));
        g_e[at + 1u].t = g_e[at].t + 100u;
        g_e[at + 1u].level = g_e[at + 3u].level;
        g_e[at + 2u].t = g_e[at].t + 105u;
        g_e[at + 2u].level = g_e[at].level;
        g_ne += 2u;
        ppmin_init(&d);
        feed(&d, false, 0);
        CHECK_EQ(stats(&d).glitches, 1u);
        CHECK_EQ(g_nf, 5u);
    }
}

TEST_CASE(a_dropped_frame_ends_the_run_of_frames_with_a_new_count)
{
    static const uint8_t ns[] = {8, 8, 8, 8, 6, 6, 6, 6, 6, 8, 8, 8};
    ppmin_t d;
    uint32_t t = 0u;
    uint16_t w[8];

    stream_clear();
    for (unsigned f = 0u; f < sizeof(ns); ++f) {
        widths(w, ns[f], f);
        if (f == 6u) {
            w[2] = 2500u; /* a bad slot in the third frame with 6 channels */
        }
        frame(&t, w, ns[f], 40000u, 300u, false);
    }
    add_mark(t, 300u, false);
    ppmin_init(&d);
    feed(&d, false, 0);
    CHECK_EQ(stats(&d).bad_slot, 1u);
    /* 6, 6 dropped; the bad frame; 6, 6 dropped again: the lock stays at 8. */
    CHECK_EQ(stats(&d).bad_count, 4u);
    for (size_t i = 0u; i < g_nf; ++i) {
        CHECK_EQ(g_fr[i].n, 8u);
    }
}

TEST_CASE(the_mark_is_the_mean_of_the_marks_rounded_to_the_nearest_us)
{
    ppmin_t d;
    uint32_t t = 0u;

    stream_clear();
    for (unsigned f = 0u; f < 5u; ++f) {
        uint16_t w[8];

        widths(w, 8u, f);
        for (unsigned i = 0u; i < 8u; ++i) {
            /* 5 marks of 101us and 4 of 100us in 9: the mean is 100.56us. */
            add_mark(t, i < 5u ? 101u : 100u, false);
            t += w[i];
        }
        add_mark(t, 100u, false);
        t += 20000u;
    }
    add_mark(t, 100u, false);
    ppmin_init(&d);
    feed(&d, false, 0);
    CHECK_EQ(g_nf, 3u);
    CHECK_EQ(g_fr[0].mark_us, 101u);
    CHECK_EQ(g_fr[1].mark_us, 101u);
}

TEST_CASE(an_interval_of_20us_passes_and_19us_is_a_glitch)
{
    ppmin_t d;

    build(8u, 6u, 22500u, 20u, false, 0u);
    ppmin_init(&d);
    feed(&d, false, 0);
    CHECK_EQ(g_nf, 4u);
    CHECK_EQ(g_fr[0].mark_us, 20u);
    CHECK_EQ(stats(&d).glitches, 0u);

    build(8u, 6u, 22500u, 19u, false, 0u);
    ppmin_init(&d);
    feed(&d, false, 0);
    CHECK_EQ(g_nf, 0u);
    CHECK(stats(&d).glitches >= 6u);
}

TEST_CASE(a_stuck_line_shows_nothing_and_counts_nothing)
{
    ppmin_t d;
    ppmin_frame_t f;

    ppmin_init(&d);
    CHECK_EQ(stats(&d).frames + stats(&d).glitches + stats(&d).missed_edges, 0u);
    /* One edge, then the same level 40ms later: a missed edge, no frame. */
    CHECK(!ppmin_edge(&d, true, 0u, &f));
    CHECK(!ppmin_edge(&d, true, 40000u, &f));
    CHECK(!ppmin_edge(&d, true, 40000u, &f));
    CHECK_EQ(stats(&d).missed_edges, 2u);
    CHECK_EQ(stats(&d).frames + stats(&d).bad_slot + stats(&d).bad_count, 0u);
}

TEST_CASE(a_saturated_interval_reads_as_a_sync_gap_and_longer_ones_are_cut)
{
    ppmin_t d;
    uint32_t t = 0u;
    uint16_t w[8];

    stream_clear();
    for (unsigned f = 0u; f < 6u; ++f) {
        widths(w, 8u, f);
        frame(&t, w, 8u, f == 3u ? 100000u : 22500u, 300u, false);
    }
    add_mark(t, 300u, false);
    ppmin_init(&d);
    feed(&d, false, 0);
    /* The gap of frame 4 is longer than the largest interval; 65535 is cut
     * to 32767 and is still a sync gap. */
    CHECK_EQ(g_nf, 4u);
    CHECK_EQ(stats(&d).bad_slot + stats(&d).bad_count, 0u);
}

TEST_CASE(a_resync_drops_the_frame_in_progress_and_keeps_the_lock)
{
    ppmin_t d;
    ppmin_frame_t f;
    size_t i = 0u;
    unsigned shown = 0u;

    build(8u, 12u, 22500u, 300u, false, 0u);
    ppmin_init(&d);
    for (; i < g_ne; ++i) {
        const uint32_t dl = i == 0u ? 0u : g_e[i].t - g_e[i - 1u].t;

        if (i == 18u * 6u + 9u) {
            ppmin_resync(&d);
        }
        shown += ppmin_edge(&d, g_e[i].level, (uint16_t)dl, &f) ? 1u : 0u;
    }
    CHECK_EQ(stats(&d).restarts, 1u);
    CHECK_EQ(stats(&d).pending, 1u);
    /* Frames 3 to 12 are shown but frame 7 (the one cut); the sync slot that
     * ends it starts frame 8 again, and the lock needs no second pending. */
    CHECK_EQ(shown, 9u);
}

TEST_CASE(the_output_module_drives_the_decoder)
{
    uint16_t ch[8] = {1000u, 1250u, 1500u, 1750u, 2000u, 1100u, 1900u, 1500u};
    uint16_t runs[32];
    const size_t nr = ppm_frame(ch, 8u, NULL, runs, 32u);
    ppmin_t d;
    uint32_t t = 0u;

    CHECK(nr > 0u);
    stream_clear();
    for (unsigned f = 0u; f < 6u; ++f) {
        bool level = true;

        for (size_t i = 0u; i < nr; ++i) {
            add(t, level);
            level = !level;
            t += runs[i];
        }
    }
    add(t, true);
    add(t + 300u, false);
    ppmin_init(&d);
    feed(&d, true, 0);
    CHECK_EQ(g_nf, 4u);
    for (size_t k = 0u; k < g_nf; ++k) {
        CHECK_EQ(g_fr[k].n, 8u);
        CHECK_EQ(memcmp(g_fr[k].slot_us, ch, sizeof(ch)), 0);
        CHECK_EQ(g_fr[k].mark_us, 300u);
        CHECK_EQ(g_fr[k].frame_us, 22500u);
        CHECK(!g_fr[k].negative);
    }
}

TEST_CASE(init_clears_the_lock_and_the_counters)
{
    ppmin_t d;

    build(8u, 6u, 22500u, 300u, false, 0u);
    ppmin_init(&d);
    feed(&d, false, 0);
    CHECK(stats(&d).frames > 0u);
    ppmin_init(&d);
    CHECK_EQ(stats(&d).frames + stats(&d).pending + stats(&d).restarts, 0u);
    g_nf = 0u;
    feed(&d, false, 0);
    CHECK_EQ(g_nf, 4u);
    CHECK_EQ(stats(&d).pending, 1u);
}

int main(void)
{
    RUN(every_shape_decodes_to_its_widths_in_both_polarities);
    RUN(deltas_and_stamps_give_the_same_frames);
    RUN(the_16_bit_stamp_wraps_inside_a_frame_and_inside_a_slot);
    RUN(jitter_on_every_edge_moves_a_slot_by_twice_the_error_at_most);
    RUN(a_channel_slot_is_700_to_2300_and_the_gap_to_the_sync_slot_is_bad);
    RUN(a_slot_of_2700_is_a_sync_slot_and_splits_the_frame);
    RUN(a_long_sync_slot_of_any_length_is_a_sync_slot);
    RUN(a_stream_without_a_sync_slot_shows_nothing);
    RUN(the_channel_count_is_4_to_16_and_17_slots_drop_the_frame);
    RUN(one_or_two_frames_with_another_count_are_dropped_and_the_lock_stays);
    RUN(three_frames_in_a_row_with_a_new_count_move_the_lock);
    RUN(frames_with_alternating_counts_never_move_the_lock);
    RUN(a_missed_edge_is_two_edges_of_one_level_and_drops_one_frame);
    RUN(a_missed_mark_merges_two_slots_and_the_count_catches_it);
    RUN(a_spurious_pulse_is_a_glitch_and_costs_the_frame_it_is_in);
    RUN(a_frame_comes_out_at_the_edge_after_the_one_that_ends_its_sync_slot);
    RUN(a_glitch_that_ends_the_sync_slot_early_publishes_nothing);
    RUN(a_glitch_at_the_sync_end_does_not_move_the_lock_or_the_counters);
    RUN(a_glitch_in_a_slot_or_right_after_the_sync_slot_shows_no_wrong_frame);
    RUN(a_resync_between_the_sync_edge_and_the_next_edge_drops_the_frame);
    RUN(a_dip_in_the_mark_before_the_sync_slot_costs_only_its_own_frame);
    RUN(a_dropped_frame_ends_the_run_of_frames_with_a_new_count);
    RUN(the_mark_is_the_mean_of_the_marks_rounded_to_the_nearest_us);
    RUN(an_interval_of_20us_passes_and_19us_is_a_glitch);
    RUN(a_stuck_line_shows_nothing_and_counts_nothing);
    RUN(a_saturated_interval_reads_as_a_sync_gap_and_longer_ones_are_cut);
    RUN(a_resync_drops_the_frame_in_progress_and_keeps_the_lock);
    RUN(the_output_module_drives_the_decoder);
    RUN(init_clears_the_lock_and_the_counters);
    return test_summary("ppmin");
}
