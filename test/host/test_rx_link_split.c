/**
 * @file
 * @brief A frame that the IOmcu carries in two records comes out whole,
 *         whatever idle there is between its bytes.
 *
 * The IOmcu stamps each record with the arrival of its first byte; the panel
 * (rx_link.c) stamps the bytes of a record one character time apart.  A
 * record that continues a burst must not open a gap in the decoder's eyes, or
 * a decoder with a gap rule (S.BUS 2000us, SUMD 1000us) drops the frame.
 *
 * Each frame is split at every possible byte, the real stamps carry a random
 * idle of 0 to 50% of a character time after every byte, and a fake IOmcu
 * answers the page reads with the records.  Records are in separate blocks;
 * the record boundary is the one under test, the block boundary is not.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_window.h"
#include "link_pages_rx.h"
#include "rx_link.h"
#include "rxbus_set.h"
#include "rxu_block.h"
#include "crsf.h"
#include "exbus.h"
#include "sbus.h"
#include "sumd.h"
#include "link_page_ids.h"
#include "link_pages_identity.h"

#define BLOCKS_MAX 8u
#define REC_MAX 56u
#define WIRE_MAX 128u   /* the longest packet of any bus */

static struct {
    uint8_t  blk[BLOCKS_MAX][LINK_RD_BYTES];
    unsigned n;       /* blocks queued */
    unsigned next;    /* the block now offered */
    uint8_t  bus;
} g;

static uint32_t g_rand;

static uint32_t rnd(void)
{
    g_rand = g_rand * 1664525u + 1013904223u;
    return g_rand >> 8;
}

static void put_record(uint8_t flags, uint32_t stamp, const uint8_t *d,
                       unsigned len)
{
    uint8_t *b = g.blk[g.n++];

    CHECK(g.n <= BLOCKS_MAX);
    memset(b, 0, LINK_RD_BYTES);
    b[0] = (uint8_t)len;
    b[1] = flags;
    b[2] = (uint8_t)stamp;
    b[3] = (uint8_t)(stamp >> 8);
    b[4] = (uint8_t)(stamp >> 16);
    b[5] = (uint8_t)(stamp >> 24);
    memcpy(b + 6, d, len);
}

static int xchg(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    (void)ctx;
    if (!link_window_ok(x->off, x->n)) {
        return RX_LINK_NO_ANSWER;
    }
    if (x->write) {
        if (x->page == LINK_PAGE_RX_CTL && x->off == LINK_RC_W_ACK
            && x->regs[0] == g.next + 1u) {
            ++g.next;
        }
        return RX_LINK_ACK;
    }
    if (x->page == LINK_PAGE_RX_CTL) {
        memset(regs, 0, LINK_RC_COUNT * sizeof(regs[0]));
        regs[LINK_RC_STATE] = LINK_RX_RUN;
        regs[LINK_RC_PORT] = 0u;
        regs[LINK_RC_BUS] = g.bus;
        return RX_LINK_ACK;
    }
    memset(regs, 0, LINK_RD_COUNT * sizeof(regs[0]));
    if (g.next < g.n) {
        regs[LINK_RD_SEQ] = (uint16_t)(g.next + 1u);
        for (unsigned i = 0; i < LINK_RD_BYTES / 2u; ++i) {
            regs[LINK_RD_DATA + i] = (uint16_t)(g.blk[g.next][2u * i]
                                    | (g.blk[g.next][2u * i + 1u] << 8));
        }
    }
    return RX_LINK_ACK;
}

/* One frame of @p n bytes at @p t0, real stamps with idle, cut at @p cut:
 * queues the records as the IOmcu would, @p first of them a new burst. */
static uint32_t queue_frame(const uint8_t *w, unsigned n, unsigned cut,
                            uint32_t t0, uint32_t char_us, bool new_burst)
{
    uint32_t at[WIRE_MAX + 1u];
    uint32_t t = t0;
    unsigned i = 0u;
    bool first = new_burst;

    for (unsigned k = 0; k < n; ++k) {
        at[k] = t;
        t += char_us + (rnd() % (char_us / 2u + 1u));
    }
    while (i < n) {
        const unsigned end = (i < cut && cut < n) ? cut : n;
        unsigned len = end - i;

        if (len > REC_MAX) {
            len = REC_MAX;
        }
        put_record(first ? 0u : (uint8_t)RX_LINK_F_CONT, at[i], w + i, len);
        first = false;
        i += len;
    }
    return t;
}

static rx_link_feed_t run(rxbus_set_t *set, rxbus_id_t id)
{
    rx_link_t l;
    rx_link_feed_t f;
    uint32_t ms = 1000u;

    rxbus_set_init(set);
    rx_link_init(&l, rxbus_set_get(set, id));
    rx_link_came_up(&l, RX_LINK_MINOR, LINK_CAP_RECEIVER);
    rx_link_want(&l, true, 0u, rxbus_set_get(set, id));
    for (unsigned i = 0; i < 40u + 4u * g.n; ++i) {
        ms += RX_LINK_POLL_MS;
        (void)rx_link_service(&l, ms, xchg, NULL);
    }
    rx_link_feed(&l, ms, &f);
    return f;
}

static unsigned make_wire(rxbus_id_t id, unsigned variant, uint8_t *w)
{
    if (id == RXBUS_SBUS) {
        sbus_frame_t f;

        memset(&f, 0, sizeof(f));
        for (unsigned i = 0; i < SBUS_CHANNELS; ++i) {
            f.channel[i] = (uint16_t)(172u + 97u * i + variant);
        }
        CHECK(sbus_encode(&f, w));
        return SBUS_FRAME_BYTES;
    }
    if (id == RXBUS_CRSF) {
        uint8_t pay[CRSF_PAYLOAD_MAX];
        uint16_t ticks[CRSF_CHANNELS];

        (void)variant;
        for (unsigned i = 0; i < CRSF_CHANNELS; ++i) {
            ticks[i] = (uint16_t)(172u + 97u * i);
        }
        crsf_pack_channels(ticks, pay);
        return (unsigned)crsf_encode(CRSF_TYPE_RC, pay, CRSF_RC_PAYLOAD, w,
                                     WIRE_MAX);
    }
    if (id == RXBUS_EXBUS || id == RXBUS_EXBUS_FAST) {
        uint16_t c[EXBUS_CH_MAX] = { 0 };
        const unsigned n = variant == 0u ? 16u : 60u;

        for (unsigned i = 0; i < n; ++i) {
            c[i] = exbus_from_us((uint16_t)(1000u + 7u * i));
        }
        return (unsigned)exbus_encode_channels(EXBUS_KIND_NO_ANSWER, 3u, c, n,
                                               w, WIRE_MAX);
    }
    {
        sumd_frame_t f;
        const unsigned n = variant == 0u ? 2u : variant == 1u ? 8u
                                          : variant == 2u ? 16u : 32u;

        memset(&f, 0, sizeof(f));
        f.n = (uint8_t)n;
        for (unsigned i = 0; i < n; ++i) {
            f.value[i] = sumd_from_us((uint16_t)(1000u + 20u * i));
        }
        return (unsigned)sumd_encode(&f, w, WIRE_MAX);
    }
}

/* Every cut of every frame, 24 seeds of idle each. */
static void every_cut(rxbus_id_t id, unsigned variants)
{
    const uint32_t cu = rxbus_char_us(id);

    for (unsigned v = 0; v < variants; ++v) {
        uint8_t w[WIRE_MAX];
        const unsigned n = make_wire(id, v, w);

        for (unsigned cut = 1; cut < n; ++cut) {
            for (unsigned seed = 0; seed < 24u; ++seed) {
                rxbus_set_t set;
                rx_link_feed_t f;

                memset(&g, 0, sizeof(g));
                g.bus = (uint8_t)id;
                g_rand = seed * 7919u + cut;
                (void)queue_frame(w, n, cut, 1000u + seed, cu, true);
                f = run(&set, id);
                if (f.stats.frames != 1u) {
                    CHECK_EQ(f.stats.frames, 1u);
                    printf("  bus %u frame %u bytes cut %u seed %u\n",
                           (unsigned)id, n, cut, seed);
                    return;
                }
            }
        }
    }
}

TEST_CASE(an_sbus_frame_cut_at_any_byte_comes_out_whole_with_idle_between_bytes)
{
    every_cut(RXBUS_SBUS, 1u);
}

TEST_CASE(a_sumd_frame_cut_at_any_byte_comes_out_whole_with_idle_between_bytes)
{
    every_cut(RXBUS_SUMD, 4u);
}

TEST_CASE(a_crsf_rc_frame_cut_at_any_byte_comes_out_whole_with_idle_between_bytes)
{
    every_cut(RXBUS_CRSF, 1u);
}

TEST_CASE(an_exbus_packet_cut_at_any_byte_comes_out_whole_with_idle_between_bytes)
{
    every_cut(RXBUS_EXBUS, 2u);
    every_cut(RXBUS_EXBUS_FAST, 2u);
}

TEST_CASE(frames_in_separate_bursts_keep_their_real_gap_and_all_come_out)
{
    for (unsigned k = 0; k < 2u; ++k) {
        const rxbus_id_t id = k == 0u ? RXBUS_SBUS : RXBUS_SUMD;
        const uint32_t cu = rxbus_char_us(id);
        const uint32_t period = k == 0u ? 7000u : 10000u;
        uint8_t w[WIRE_MAX];
        const unsigned n = make_wire(id, k == 0u ? 0u : 3u, w);
        rxbus_set_t set;
        rx_link_feed_t f;
        uint32_t t = 5000u;

        memset(&g, 0, sizeof(g));
        g.bus = (uint8_t)id;
        g_rand = 99u;
        /* 3 frames, each cut at a different byte, 7ms or 10ms apart; every
         * frame needs 1 or 2 blocks of its own. */
        for (unsigned i = 0; i < 3u; ++i) {
            (void)queue_frame(w, n, 10u + 15u * i, t, cu, true);
            t += period;
        }
        f = run(&set, id);
        CHECK_EQ(f.stats.frames, 3u);
        CHECK_EQ(f.gen, 3u);
    }
}

TEST_CASE(a_record_after_lost_bytes_keeps_its_own_stamp_and_drops_the_half_frame)
{
    uint8_t w[WIRE_MAX];
    const unsigned n = make_wire(RXBUS_SUMD, 3u, w);
    rxbus_set_t set;
    rx_link_feed_t f;

    memset(&g, 0, sizeof(g));
    g.bus = (uint8_t)RXBUS_SUMD;
    /* The first 20 bytes, then a continuation flagged LOST: the frame is not
     * rebuilt from the two halves. */
    put_record(0u, 1000u, w, 20u);
    put_record((uint8_t)(RX_LINK_F_CONT | RX_LINK_F_LOST), 6000u, w + 20u,
               n - 20u);
    f = run(&set, RXBUS_SUMD);
    CHECK_EQ(f.stats.frames, 0u);
    CHECK(!f.have);
}

int main(void)
{
    RUN(an_sbus_frame_cut_at_any_byte_comes_out_whole_with_idle_between_bytes);
    RUN(a_sumd_frame_cut_at_any_byte_comes_out_whole_with_idle_between_bytes);
    RUN(a_crsf_rc_frame_cut_at_any_byte_comes_out_whole_with_idle_between_bytes);
    RUN(an_exbus_packet_cut_at_any_byte_comes_out_whole_with_idle_between_bytes);
    RUN(frames_in_separate_bursts_keep_their_real_gap_and_all_come_out);
    RUN(a_record_after_lost_bytes_keeps_its_own_stamp_and_drops_the_half_frame);
    return test_summary("rx_link_split");
}
