/**
 * @file
 * @brief The bytes a pass takes from the line while the IOmcu decodes them,
 *         RX_PORT_DECODE_MAX, on the line's own ring (rxu_ring.c, rxu_edge.c):
 *         the test is the DMA that writes it.
 *
 * The page, its decoder, the pass-through and the bank run in the main loop's
 * order, with passes of 0.1ms to 1.4ms and stalls of up to 110ms.
 *
 *
 * Under test: at a full line no frame, no record and no byte is lost; what a
 * stall left is read within a bounded time; the ring written right round is
 * one LOST and the line goes on; bytes that wait neither make a live line
 * silent nor a dead one live; the 3-frame rule goes by the times on the line;
 * STOP, CLOSE and REFORMAT with bytes that wait.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "crsf.h"
#include "link_pages_rx.h"
#include "outputs.h"
#include "rx_frame_page.h"
#include "rx_pass.h"
#include "sbus.h"
#include "sumd.h"

/* ------------------------------------------------------------- the line */

static uint64_t g_ns;           /* the clock */
static uint32_t g_words[RXU_RING_ENTRIES], g_stamps[RXU_RING_ENTRIES];
static uint32_t g_head;         /* entries written since the open */
static rxu_ring_t g_ring;
static rxu_edge_t g_edge;
static bool     g_edges;
static uint32_t g_t0_us = 0xFFF00000u;  /* the 1us timer at 0: it wraps */

/* The receiver: frame @p n starts at g_first + n x g_period. */
static rxbus_id_t g_bus;
static uint64_t g_first, g_period, g_char;
static unsigned g_gap_at;       /* from this frame on, */
static uint64_t g_gap;          /* frames start this much later */
static uint64_t g_die;          /* no frame starts from here on */
static unsigned g_link;         /* this frame is a link report instead */
static uint64_t g_noise;        /* noise after the last frame: an entry every
                                 * so many ns, 0 for none */
static uint64_t g_noise_at;     /* the next one */
static bool     g_level;        /* the edge it is, on PPM */
static uint64_t g_fs_from, g_fs_to;   /* frames that start here: failsafe */
static bool     g_lie;          /* a false CRSF header before every frame */
static uint8_t  g_w[SUMD_FRAME_MAX];
static unsigned g_n, g_at;      /* its bytes, or edges, and the next one */
static unsigned g_frame;        /* frames begun */
static unsigned g_done;         /* frames whose last byte is in the ring */
static uint64_t g_done_ns;      /* when that was */
static uint64_t g_bytes;        /* entries written, all sessions */
static uint8_t  g_sent[400000]; /* the bytes, for the raw path */

static uint32_t us_of(uint64_t ns)
{
    return g_t0_us + (uint32_t)(ns / 1000u);
}

static uint16_t value(unsigned n)
{
    return (uint16_t)(1100u + (n * 7u) % 800u);
}

static void make_frame(uint64_t start)
{
    const bool fs = start >= g_fs_from && start < g_fs_to;

    if (g_bus == RXBUS_CRSF && g_frame == g_link) {
        static const uint8_t k_p[CRSF_LINK_PAYLOAD] = { 60u, 0u, 98u };

        g_n = (unsigned)crsf_encode(CRSF_TYPE_LINK_STATS, k_p, sizeof(k_p), g_w,
                                    sizeof(g_w));
    } else if (g_bus == RXBUS_CRSF) {
        uint16_t t[CRSF_CHANNELS];
        uint8_t p[CRSF_RC_PAYLOAD];

        for (unsigned i = 0u; i < CRSF_CHANNELS; ++i) {
            t[i] = crsf_from_us(value(g_frame));
        }
        crsf_pack_channels(t, p);
        g_n = (unsigned)crsf_encode(CRSF_TYPE_RC, p, sizeof(p), g_w,
                                    sizeof(g_w));
        if (g_lie) {
            memmove(g_w + 2, g_w, g_n);
            g_w[0] = CRSF_SYNC;
            g_w[1] = CRSF_LEN_MAX;
            g_n += 2u;
        }
    } else if (g_bus == RXBUS_SUMD) {
        sumd_frame_t f;

        memset(&f, 0, sizeof(f));
        f.n = 16u;
        f.failsafe = fs;
        for (unsigned i = 0u; i < f.n; ++i) {
            f.value[i] = sumd_from_us(value(g_frame));
        }
        g_n = (unsigned)sumd_encode(&f, g_w, sizeof(g_w));
    } else if (g_bus == RXBUS_SBUS) {
        sbus_frame_t f;

        memset(&f, 0, sizeof(f));
        f.failsafe = fs;
        for (unsigned i = 0u; i < SBUS_CHANNELS; ++i) {
            f.channel[i] = sbus_from_us(SBUS_SCALE_FUTABA, value(g_frame));
        }
        CHECK(sbus_encode(&f, g_w));
        g_n = SBUS_FRAME_BYTES;
    } else {
        g_n = 18u;              /* 8 slots and the sync: 9 marks, 18 edges */
    }
    g_at = 0u;
}

/* When entry g_at of the frame that starts at @p start is in the ring. */
static uint64_t entry_ns(uint64_t start)
{
    if (g_bus != RXBUS_PPM) {
        return start + (g_at + 1u) * g_char;
    }
    /* A rise at each slot's start, the fall 300us later. */
    return start + (uint64_t)(g_at / 2u) * value(g_frame) * 1000u
           + (g_at % 2u) * 300000u;
}

static uint32_t word(uint8_t b)
{
    if (g_bus == RXBUS_PPM) {
        return 1u - (g_at % 2u);
    }
    if (g_bus == RXBUS_SBUS) {
        return ((uint32_t)b << RXU_W_DATA_SHIFT_9) | (1u << RXU_W_STOP_BIT)
               | ((uint32_t)(unsigned)__builtin_parity(b) << RXU_W_PARITY_BIT);
    }
    return ((uint32_t)b << RXU_W_DATA_SHIFT_8) | (1u << RXU_W_STOP_BIT);
}

static void push(uint32_t w, uint8_t b, uint64_t at)
{
    g_words[g_head % RXU_RING_ENTRIES] = w;
    g_stamps[g_head % RXU_RING_ENTRIES] = us_of(at);
    ++g_head;
    if (g_bytes < sizeof(g_sent)) {
        g_sent[g_bytes] = b;
    }
    ++g_bytes;
}

/* Bytes, or edges, with no frame in them, from @p start on. */
static void noise(uint64_t start)
{
    if (g_noise_at < start) {
        g_noise_at = start;
        g_level = true;
    }
    while (g_noise_at <= g_ns) {
        push(g_bus == RXBUS_PPM ? (g_level ? 1u : 0u) : word(0x55u), 0x55u,
             g_noise_at);
        g_level = !g_level;
        g_noise_at += g_noise;
    }
}

/* The DMA up to the clock. */
static void wire(void)
{
    for (;;) {
        const uint64_t start = g_first + g_frame * g_period
                               + (g_frame >= g_gap_at ? g_gap : 0u);

        if (g_at == g_n) {
            if (start >= g_die) {
                if (g_noise != 0u) {
                    noise(start);
                }
                return;
            }
            make_frame(start);
        }
        if (entry_ns(start) > g_ns) {
            return;
        }
        push(word(g_w[g_at]), g_w[g_at], entry_ns(start));
        if (++g_at == g_n) {
            g_done_ns = entry_ns(start);
            ++g_done;
            ++g_frame;
        }
    }
}

static unsigned waiting(void)
{
    return (g_head - g_ring.tail) % RXU_RING_ENTRIES;
}

/* ------------------------------------------------------------- the hooks */

static uint8_t hk_pin(void *c, uint8_t port)
{
    (void)c;
    return port;
}

static bool line_open(uint8_t bus)
{
    g_head = 0u;
    memset(g_stamps, 0, sizeof(g_stamps));
    rxu_ring_init(&g_ring, bus == (uint8_t)RXBUS_SBUS, g_stamps);
    rxu_edge_init(&g_edge);
    g_edges = bus == (uint8_t)RXBUS_PPM;
    return true;
}

static bool hk_take(void *c, uint8_t port, uint8_t pin, uint8_t bus)
{
    (void)c;
    (void)port;
    (void)pin;
    return line_open(bus);
}

static bool hk_give(void *c)
{
    (void)c;
    return true;
}

static bool hk_reformat(void *c, uint8_t bus)
{
    (void)c;
    return line_open(bus);
}

static void hk_listen(void *c, bool on)
{
    (void)c;
    (void)on;
}

/* The line goes on while a pass reads it: 5us a request, so some bytes are
 * stamped after the clock the pass began with. */
static size_t hk_pull(void *c, rxu_ev_t *out, size_t max, bool *lost)
{
    size_t n;

    (void)c;
    g_ns += 5000u;
    wire();
    n = g_edges ? rxu_edge_take(&g_edge, &g_ring, g_words, g_stamps, g_head,
                                out, max)
                : rxu_ring_take(&g_ring, g_words, g_stamps, g_head, out, max);
    *lost = rxu_ring_take_lost(&g_ring);
    return n;
}

static uint32_t hk_now_us(void *c)
{
    (void)c;
    return us_of(g_ns);
}

static uint32_t hk_ppm(void *c)
{
    (void)c;
    return 0u;
}

/* ---------------------------------------------------------- the main loop */

static rx_port_t       g_p;
static outputs_t       g_bank;
static rx_pass_t       g_pass;
static rx_frame_page_t g_fp;
static uint16_t        g_seq;
static uint32_t        g_lag;      /* the longest lag a pass left */
static unsigned        g_most;     /* the most bytes a pass took */

static uint32_t g_ms0 = 0xFFFFF000u;    /* the ms clock at 0 */
static uint32_t g_ms;              /* the loop's clock, read once a pass */

static uint32_t ms_of(void)
{
    return g_ms;
}

static void clock_read(void)
{
    g_ms = g_ms0 + (uint32_t)(g_ns / 1000000u);
}

static uint16_t ctl(unsigned r)
{
    uint16_t v = 0u;

    rx_port_read(&g_p, (uint8_t)r, 1u, &v);
    return v;
}

static uint32_t bytes(void)
{
    return ctl(LINK_RC_BYTES_LO) | ((uint32_t)ctl(LINK_RC_BYTES_HI) << 16);
}

static uint16_t pass_reg(unsigned r)
{
    uint16_t v = 0u;

    rx_pass_read(&g_pass, (uint8_t)r, 1u, &v, ms_of());
    return v;
}

static uint16_t frame_reg(unsigned r)
{
    uint16_t all[LINK_RF_COUNT];

    rx_frame_page_read(&g_fp, 0u, LINK_RF_COUNT, all, ms_of());
    return all[r];
}

static bool line_run(void)
{
    return rx_port_state(&g_p) == LINK_RX_RUN;
}

static uint8_t cmd(link_rx_op_t op, unsigned bus)
{
    const uint16_t f[4] = { (uint16_t)op, ++g_seq, 0u, (uint16_t)bus };
    const uint8_t nack = rx_pass_rx_ctl_write(&g_pass, &g_p, 0u, 4u, f, ms_of());

    CHECK_EQ(nack, 0u);
    CHECK_EQ(ctl(LINK_RC_RESULT) >> 8, 0u);
    rx_pass_step(&g_pass, line_run(), ms_of());
    rx_frame_page_line(&g_fp, &g_p, ms_of());
    return nack;
}

/* The bus's silence, ms: 100, on CRSF 250. */
static uint32_t silence(void)
{
    return rxbus_silent_ms(g_bus);
}

/* What holds after every pass, whatever waits in the ring: no pulse and no
 * FAILSAFE from twice the silence after the frame it rests on, and no return to
 * LIVE on a frame that ended the silence ago or longer. */
static void check_age(unsigned was)
{
    const unsigned is = pass_reg(LINK_RP_STATE);
    const uint32_t good = ms_of() - g_pass.last_good_ms;

    if (is == LINK_RXP_LIVE || is == LINK_RXP_HOLD) {
        CHECK(good < 2u * silence());
        CHECK(good < silence() || was == LINK_RXP_LIVE || was == LINK_RXP_HOLD);
    }
    if (is == LINK_RXP_FAILSAFE) {
        CHECK(ms_of() - g_pass.last_frame_ms < 2u * silence());
    }
}

/* One pass, @p us after the one before. */
static void pass(uint32_t us)
{
    const unsigned state = pass_reg(LINK_RP_STATE);
    uint32_t was;

    g_ns += us * 1000ull;
    clock_read();
    wire();
    was = bytes();
    rx_port_step(&g_p, true, false, ms_of());
    if (bytes() - was > g_most) {
        g_most = bytes() - was;
    }
    rx_pass_step(&g_pass, line_run(), ms_of());
    rx_frame_page_line(&g_fp, &g_p, ms_of());
    outputs_step(&g_bank, ms_of());
    check_age(state);
    if (g_pass.mem.lag_ms > g_lag) {
        g_lag = g_pass.mem.lag_ms;
    }
}

static void enable(void)
{
    const rx_pass_ctx_t c = { .armed = false, .line_run = line_run(),
                              .bus = g_p.bus };
    const uint16_t w[2] = { 1u, 1u };

    CHECK_EQ(rx_pass_write(&g_pass, (uint8_t)LINK_RP_ENABLE, 2u, w, &c,
                           ms_of()), 0u);
}

/* The receiver of @p bus, a frame every @p period_ns, on an open line; @p how
 * is LINK_RX_BUS_FRAMES or 0. */
static void line_fresh(rxbus_id_t bus, uint64_t period_ns, unsigned how)
{
    const rx_port_hw_t x = {
        .ports = 1u, .frames = true, .pin = hk_pin, .take = hk_take,
        .give = hk_give, .reformat = hk_reformat, .listen = hk_listen,
        .pull = hk_pull, .now_us = hk_now_us, .err_ppm = hk_ppm,
    };
    const out_slot_t s = { .driver = OUT_DRIVER_PWM, .first_channel = 0u,
                           .channels = 1u, .pin = 2u, .rate_hz = 50u };

    g_ns = 0u;
    clock_read();
    g_bus = bus;
    g_period = period_ns;
    g_first = 5000000u;
    g_gap = 0u;
    g_gap_at = 0u;
    g_lie = false;
    g_link = UINT32_MAX;
    g_noise = 0u;
    g_noise_at = 0u;
    g_die = UINT64_MAX;
    g_fs_from = g_fs_to = 0u;
    g_char = bus == RXBUS_CRSF ? 23810u     /* 420000 baud, 8N1 */
           : bus == RXBUS_SUMD ? 86806u
                               : 120000u;
    g_n = g_at = 0u;
    g_frame = g_done = 0u;
    g_bytes = 0u;
    g_lag = 0u;
    g_most = 0u;
    g_seq = 0u;
    CHECK(rx_port_init(&g_p, &x));
    outputs_init(&g_bank, ms_of());
    CHECK(outputs_configure(&g_bank, 0u, &s));
    rx_pass_init(&g_pass, &g_bank);
    rx_frame_page_init(&g_fp, &g_pass.mem);
    rx_port_tap(&g_p, rx_frames_tap, rx_frames_tap_lost, &g_pass.mem);
    rx_port_step(&g_p, true, false, ms_of());
    (void)cmd(LINK_RX_OP_OPEN, (unsigned)bus | how);
}

/* Passes of 1ms until nothing waits; returns how many. */
static unsigned catch_up(uint32_t us)
{
    unsigned n = 0u;

    do {
        pass(us);
        ++n;
    } while (g_pass.mem.lag_ms != 0u && n < 1000u);
    return n;
}

/* CRSF frames with no byte time between them: a full line at 420000 baud. */
#define FULL (26u * 23810u)

static uint32_t g_rnd;

static uint32_t roll(uint32_t n)
{
    g_rnd = g_rnd * 1103515245u + 12345u;
    return (g_rnd >> 16) % n;
}

/* ---------------------------------------------------------------- the cases */

TEST_CASE(a_full_line_loses_no_frame_with_passes_of_100us_to_1400us)
{
    for (unsigned us = 100u; us <= 1500u; us += 100u) {
        uint32_t frames;

        line_fresh(RXBUS_CRSF, FULL, LINK_RX_BUS_FRAMES);
        while (g_ns < 5000000000ull) {
            /* The last round's passes are of any length up to 1.4ms. */
            pass(us > 1400u ? 100u + roll(1301u) : us);
            CHECK(waiting() < 2u * RX_PORT_DECODE_MAX);
        }
        g_die = g_ns;
        for (unsigned i = 0u; i < 4u; ++i) {
            pass(1000u);
        }
        frames = frame_reg(LINK_RF_FRAMES_LO);
        CHECK(g_done > 8000u);
        CHECK_EQ(frames, g_done);
        CHECK_EQ(frame_reg(LINK_RF_US), crsf_to_us(crsf_from_us(value(g_done - 1u))));
        CHECK_EQ(frame_reg(LINK_RF_RESYNC) + frame_reg(LINK_RF_BAD)
                     + frame_reg(LINK_RF_CUT), 0u);
        CHECK_EQ(ctl(LINK_RC_LOST), 0u);
        CHECK_EQ(bytes(), (uint32_t)g_bytes);
        CHECK(g_most <= RX_PORT_DECODE_MAX);
    }
}

/* The records RX_DATA carries beside the pass-through: every byte, in order. */
TEST_CASE(the_raw_records_beside_the_pass_through_hold_every_byte)
{
    static const struct { rxbus_id_t bus; uint64_t period; } k[] = {
        { RXBUS_SBUS, 3000000u }, { RXBUS_SUMD, 3500000u }
    };

    for (unsigned b = 0u; b < 2u; ++b) {
        for (unsigned us = 100u; us <= 1400u; us += 325u) {
            uint32_t got = 0u;
            unsigned wrong = 0u;

            line_fresh(k[b].bus, k[b].period, 0u);
            enable();
            while (g_ns < 3200000000ull) {
                uint16_t d[LINK_RD_COUNT];
                uint8_t blk[LINK_RD_BYTES];

                if (g_ns < 3000000000ull) {
                    pass(roll(200u) == 0u ? 30000u : us);
                } else {
                    g_die = g_ns < g_die ? g_ns : g_die;
                    pass(us);
                }
                rx_port_data_read(&g_p, 0u, LINK_RD_COUNT, d);
                if (d[0] == 0u) {
                    continue;
                }
                for (unsigned i = 0u; i < LINK_RD_BYTES; ++i) {
                    blk[i] = (uint8_t)(d[1u + i / 2u] >> ((i % 2u) * 8u));
                }
                for (unsigned at = 0u; at + 6u < LINK_RD_BYTES && blk[at] != 0u;
                     at += 6u + blk[at]) {
                    for (unsigned i = 0u; i < blk[at]; ++i) {
                        wrong += blk[at + 6u + i] != g_sent[got];
                        ++got;
                    }
                }
                CHECK_EQ(rx_port_write(&g_p, LINK_RC_W_ACK, 1u, d, ms_of()), 0u);
            }
            CHECK_EQ(wrong, 0u);
            CHECK_EQ(got, (uint32_t)g_bytes);
            CHECK_EQ(ctl(LINK_RC_DROPPED) + ctl(LINK_RC_LOST), 0u);
            CHECK(g_most <= RX_PORT_DECODE_MAX);
            CHECK_EQ(pass_reg(LINK_RP_BAD), 0u);
        }
    }
}

/* A line nobody decodes keeps the 256 bytes a pass. */
TEST_CASE(a_line_that_is_not_decoded_takes_256_bytes_a_pass)
{
    line_fresh(RXBUS_CRSF, FULL, 0u);
    pass(20000u);
    CHECK_EQ(g_most, RX_PORT_PULL_MAX);
    CHECK_EQ(g_pass.mem.lag_ms != 0u, true);
    line_fresh(RXBUS_CRSF, FULL, LINK_RX_BUS_FRAMES);
    pass(20000u);
    CHECK_EQ(g_most, RX_PORT_DECODE_MAX);
    /* PPM: 64 bytes are 32 whole edges. */
    line_fresh(RXBUS_PPM, 20000000u, 0u);
    enable();
    for (unsigned i = 0u; i < 10u; ++i) {
        pass(60000u);
        CHECK(bytes() % 2u == 0u);
    }
    CHECK_EQ(g_most, RX_PORT_DECODE_MAX);
}

/* What a stall left is read while the line goes on, at a full line and passes
 * of 1ms: 64 bytes a pass less the 42 that arrive. */
TEST_CASE(a_stall_is_caught_up_with_and_loses_nothing)
{
    static const struct { uint32_t ms; unsigned most; } k[] = {
        { 6u, 9u }, { 20u, 36u }, { 45u, 84u }
    };

    for (unsigned i = 0u; i < 3u; ++i) {
        unsigned n;

        line_fresh(RXBUS_CRSF, FULL, LINK_RX_BUS_FRAMES);
        for (unsigned t = 0u; t < 100u; ++t) {
            pass(1000u);
        }
        CHECK(g_lag == 0u);
        pass(k[i].ms * 1000u);
        CHECK(g_pass.mem.lag_ms + 3u >= k[i].ms);
        CHECK(g_pass.mem.lag_ms <= k[i].ms);
        /* The ages are the line's: no frame looks old while bytes wait. */
        CHECK(frame_reg(LINK_RF_AGE_MS) < 3u);
        n = 1u + catch_up(1000u);
        CHECK(n <= k[i].most);
        CHECK(n + 2u >= k[i].most);
        g_die = g_ns;
        for (unsigned t = 0u; t < 4u; ++t) {
            pass(1000u);
        }
        CHECK_EQ(frame_reg(LINK_RF_FRAMES_LO), g_done);
        CHECK_EQ(frame_reg(LINK_RF_RESYNC) + ctl(LINK_RC_LOST), 0u);
        CHECK_EQ(bytes(), (uint32_t)g_bytes);
    }
}

/* The ring holds 2047 bytes, 48.7ms of a full line.  Past it the ring is given
 * up: one LOST, the frame in progress dropped, and the line goes on. */
TEST_CASE(a_stall_past_the_ring_is_one_loss_and_the_line_goes_on)
{
    uint32_t before;

    line_fresh(RXBUS_CRSF, FULL, LINK_RX_BUS_FRAMES);
    for (unsigned t = 0u; t < 20u; ++t) {
        pass(1000u);
    }
    pass(48000u);
    CHECK_EQ(ctl(LINK_RC_LOST), 0u);
    CHECK(waiting() > 1900u);
    (void)catch_up(1000u);
    CHECK_EQ(ctl(LINK_RC_LOST), 0u);
    CHECK_EQ(frame_reg(LINK_RF_CUT), 0u);
    before = frame_reg(LINK_RF_FRAMES_LO);
    pass(60000u);
    CHECK_EQ(ctl(LINK_RC_LOST), 1u);
    CHECK_EQ(frame_reg(LINK_RF_CUT), 1u);
    CHECK_EQ(g_pass.mem.lag_ms, 0u);
    CHECK_EQ(waiting(), 0u);
    for (unsigned t = 0u; t < 100u; ++t) {
        pass(1000u);
    }
    CHECK_EQ(ctl(LINK_RC_LOST), 1u);
    CHECK(frame_reg(LINK_RF_FRAMES_LO) >= before + 150u);
    CHECK(frame_reg(LINK_RF_RESYNC) < 26u);
}

/* The ages count from the frame's and the report's own time, whenever they were
 * read. */
TEST_CASE(the_ages_are_from_the_time_on_the_line)
{
    uint32_t age;

    line_fresh(RXBUS_CRSF, FULL, LINK_RX_BUS_FRAMES);
    g_link = 3u;                        /* ends about 8ms after the start */
    pass(1000u);
    pass(40000u);
    CHECK_EQ(frame_reg(LINK_RF_FLAGS) & LINK_RF_F_LINK, 0u);
    g_die = g_ns;
    (void)catch_up(1000u);
    CHECK((frame_reg(LINK_RF_FLAGS) & LINK_RF_F_LINK) != 0u);
    age = (uint32_t)((g_ns - (g_first + 3u * g_period)) / 1000000u);
    CHECK(frame_reg(LINK_RF_LINK_AGE_MS) <= age + 1u);
    CHECK(frame_reg(LINK_RF_LINK_AGE_MS) + 3u >= age);
    age = (uint32_t)((g_ns - g_done_ns) / 1000000u);
    CHECK(age > 10u);
    CHECK(frame_reg(LINK_RF_AGE_MS) <= age + 1u);
    CHECK(frame_reg(LINK_RF_AGE_MS) + 1u >= age);
}

/* The buses of the pass-through, a frame every... */
static const struct { rxbus_id_t bus; uint64_t period; } k_bus[] = {
    { RXBUS_SBUS, 7000000u },
    { RXBUS_SBUS, 14000000u },
    { RXBUS_SUMD, 10000000u },
    { RXBUS_PPM, 22500000u },
    { RXBUS_CRSF, 6666667u },
};
#define BUSES (sizeof(k_bus) / sizeof(k_bus[0]))

/* The pass-through LIVE on bus @p b, the bank armed.  CRSF as the panel opens
 * it: beside the page of the newest frame. */
static void live(unsigned b)
{
    line_fresh(k_bus[b].bus, k_bus[b].period,
               k_bus[b].bus == RXBUS_CRSF ? LINK_RX_BUS_FRAMES : 0u);
    enable();
    outputs_arm_roles(&g_bank, OUT_ROLE_BIT(OUT_ROLE_SURFACE), ms_of());
    for (unsigned t = 0u; t < 400u; ++t) {
        pass(1000u);
    }
    CHECK_EQ(pass_reg(LINK_RP_STATE), LINK_RXP_LIVE);
    CHECK_EQ(pass_reg(LINK_RP_PULSING), 1u);
}

TEST_CASE(a_live_line_stays_live_through_any_stall_the_ring_holds)
{
    for (unsigned b = 0u; b < BUSES; ++b) {
        for (unsigned ms = 5u; ms <= 170u; ms += 15u) {
            if (k_bus[b].bus == RXBUS_SUMD && ms > 165u) {
                continue;               /* SUMD's ring holds 178ms of bytes */
            }
            live(b);
            pass(ms * 1000u);
            for (unsigned t = 0u; t < 300u; ++t) {
                CHECK_EQ(pass_reg(LINK_RP_STATE), LINK_RXP_LIVE);
                CHECK_EQ(pass_reg(LINK_RP_PULSING), 1u);
                pass(1000u);
            }
            CHECK_EQ(g_pass.mem.lag_ms, 0u);
            CHECK_EQ(pass_reg(LINK_RP_BAD), 0u);
            CHECK_EQ(ctl(LINK_RC_LOST), 0u);
        }
    }
}

/* The receiver dies at any point of a period, with no stall and with one that
 * ends before, at and after the timeout: SILENT comes the bus's silence after
 * the last frame's end, or as soon as what waited is read. */
TEST_CASE(a_dead_line_is_silent_the_timeout_after_its_last_frame)
{
    static const unsigned k_stall[] = { 0u, 20u, 60u, 95u, 110u, 150u };

    for (unsigned b = 0u; b < BUSES; ++b) {
        for (unsigned s = 0u; s < 6u; ++s) {
            for (unsigned at = 0u; at < 23u; at += 3u) {
                uint64_t due;
                uint64_t end;
                unsigned n = 0u;

                live(b);
                g_die = g_ns + at * 1000000u;
                pass(1000u);
                if (k_stall[s] != 0u) {
                    pass((k_stall[s] + silence() - 100u) * 1000u);
                }
                end = g_ns;
                if (waiting() == 0u
                    && ms_of() - g_pass.last_good_ms >= silence()) {
                    /* Read to its end in the pass that found it dead. */
                    CHECK_EQ(pass_reg(LINK_RP_STATE), LINK_RXP_SILENT);
                }
                while (pass_reg(LINK_RP_STATE) == LINK_RXP_LIVE && n < 500u) {
                    pass(1000u);
                    ++n;
                }
                CHECK_EQ(pass_reg(LINK_RP_STATE), LINK_RXP_SILENT);
                CHECK_EQ(pass_reg(LINK_RP_PULSING), 0u);
                /* PPM shows a frame at the edge after the one that ends it. */
                due = (uint64_t)(g_pass.last_good_ms - g_ms0) * 1000000u;
                CHECK(due <= g_done_ns + 1000000u);
                CHECK(due + 25000000u >= g_done_ns);
                due += silence() * 1000000ull;
                CHECK(g_ns + 1000000u >= due);
                CHECK(g_ns <= (due > end ? due + 2000000u
                                         : end + 32u * 1000000u));
            }
        }
    }
}

/* 2 frames, the silence and 20ms more, frames again, all read after one stall: the run
 * of good frames starts again after the gap, as it does with no stall. */
TEST_CASE(a_gap_on_the_line_ends_the_run_of_good_frames_inside_a_backlog)
{
    for (unsigned i = 0u; i < 4u; ++i) {
        const unsigned stall = i % 2u;
        unsigned good = 0u;
        uint64_t again;                 /* when frame 2 starts, ns */

        line_fresh(i < 2u ? RXBUS_SBUS : RXBUS_CRSF, 7000000u, 0u);
        g_gap_at = 2u;
        g_gap = (silence() + 20u) * 1000000ull;
        again = g_first + 2u * g_period + g_gap;
        pass(1000u);
        enable();
        if (stall == 0u) {
            while (g_ns < again - 1000000u) {
                pass(1000u);
            }
            CHECK_EQ(pass_reg(LINK_RP_FRAMES), 2u);
            CHECK_EQ(pass_reg(LINK_RP_STATE), LINK_RXP_SILENT);
        }
        if (stall != 0u) {
            pass((uint32_t)(again / 1000u) + 16000u);
        }
        for (unsigned t = 0u; t < 100u; ++t) {
            good = pass_reg(LINK_RP_FRAMES);
            CHECK_EQ(pass_reg(LINK_RP_STATE) == LINK_RXP_LIVE, good >= 5u);
            pass(300u);
        }
        CHECK(good >= 5u);
    }
}

/* The failsafe flag in a backlog: the state follows the frames in their order
 * and ends with the third good one. */
TEST_CASE(failsafe_is_entered_and_left_by_the_frames_of_a_backlog)
{
    for (unsigned b = 0u; b < 3u; ++b) {
        for (unsigned stall = 0u; stall < 2u; ++stall) {
            uint32_t before;
            bool fs = false;

            live(b);
            g_fs_from = g_ns + 10000000u;
            g_fs_to = g_fs_from + 40000000u;
            before = pass_reg(LINK_RP_FRAMES);
            if (stall != 0u) {
                pass(90000u);
            }
            for (unsigned t = 0u; t < 1200u; ++t) {
                const unsigned st = pass_reg(LINK_RP_STATE);

                fs = fs || st == LINK_RXP_FAILSAFE;
                CHECK(st == LINK_RXP_LIVE || st == LINK_RXP_FAILSAFE);
                CHECK_EQ(pass_reg(LINK_RP_PULSING), st == LINK_RXP_LIVE);
                pass(100u);
            }
            CHECK(fs);
            CHECK_EQ(pass_reg(LINK_RP_STATE), LINK_RXP_LIVE);
            CHECK(pass_reg(LINK_RP_FRAMES) > before + 3u);
            CHECK_EQ(pass_reg(LINK_RP_BAD), 0u);
        }
    }
}

/* ENABLE while bytes wait: no time before it counts as silence. */
TEST_CASE(enable_with_bytes_waiting_is_not_silent)
{
    line_fresh(RXBUS_SBUS, 7000000u, 0u);
    pass(1000u);
    enable();
    pass(200000u);
    CHECK(g_pass.mem.lag_ms > 100u);
    enable();
    {
        const rx_pass_ctx_t c = { .line_run = true, .bus = g_p.bus };
        const uint16_t off = 0u;

        CHECK_EQ(rx_pass_write(&g_pass, (uint8_t)LINK_RP_ENABLE, 1u, &off, &c,
                               ms_of()), 0u);
    }
    enable();
    /* No byte came since: the time the line has been read to is before the
     * ENABLE. */
    rx_pass_step(&g_pass, true, ms_of());
    CHECK_EQ(pass_reg(LINK_RP_STATE), LINK_RXP_WAIT);
    for (unsigned t = 0u; t < 100u; ++t) {
        pass(1000u);
        CHECK(pass_reg(LINK_RP_STATE) != LINK_RXP_SILENT);
        CHECK(pass_reg(LINK_RP_STATE) != LINK_RXP_LIVE
              || pass_reg(LINK_RP_FRAMES) >= 3u);
    }
    CHECK_EQ(pass_reg(LINK_RP_STATE), LINK_RXP_LIVE);
}

/* ENABLE, one good frame read, a stall, and the line dies in it with noise
 * after its last frame.  Frames read the silence or more after they ended do
 * not make the 3: the outputs do not start on a receiver that is gone. */
TEST_CASE(frames_as_old_as_the_silence_do_not_start_the_outputs)
{
    for (unsigned b = 1u; b < BUSES; ++b) {
        unsigned old = 0u;

        for (unsigned ms = 85u; ms <= 205u; ms += 3u) {
            uint32_t age;
            bool lived = false;

            line_fresh(k_bus[b].bus, k_bus[b].period, 0u);
            enable();
            while (pass_reg(LINK_RP_FRAMES) == 0u) {
                pass(500u);
            }
            g_noise = 400000u;
            g_die = g_ns + 3u * g_period;
            pass((ms + silence() - 100u) * 1000u);
            age = (uint32_t)((g_ns - g_done_ns) / 1000000u);
            for (unsigned t = 0u; t < 400u; ++t) {
                lived = lived || pass_reg(LINK_RP_STATE) == LINK_RXP_LIVE;
                pass(1000u);
            }
            CHECK(pass_reg(LINK_RP_FRAMES) >= 3u);
            CHECK_EQ(ctl(LINK_RC_LOST), 0u);
            CHECK_EQ(pass_reg(LINK_RP_STATE), LINK_RXP_SILENT);
            if (age >= silence()) {
                CHECK(!lived);
                ++old;
            }
        }
        CHECK(old >= 3u);
    }
}

/* Passes of 4ms with a stall of 89ms at almost every one, on a line that died
 * with noise after its last frame: a pass reads less than arrives, and the
 * time the line has been read to stays behind.  The pulse, and FAILSAFE, end
 * by the clock, twice the silence after the last frame and one pass; also where the clock
 * wraps in between. */
TEST_CASE(noise_on_a_dead_line_holds_no_state_past_twice_the_silence)
{
    static const uint32_t k_ms0[] = {
        0xFFFFF000u, 0u - 450u, 0u - 550u, 0u - 700u, 0u - 850u
    };

    for (unsigned b = 0u; b < BUSES; ++b) {
        for (unsigned fs = 0u; fs < (k_bus[b].bus == RXBUS_PPM
                                     || k_bus[b].bus == RXBUS_CRSF ? 1u : 2u);
             ++fs) {
            for (unsigned w = 0u; w < 5u; ++w) {
                const unsigned from = fs != 0u ? LINK_RXP_FAILSAFE
                                               : LINK_RXP_LIVE;
                uint64_t end = 0u;
                unsigned most = 0u;

                g_ms0 = k_ms0[w];
                live(b);
                if (fs != 0u) {
                    g_fs_from = g_ns;
                    g_fs_to = UINT64_MAX;
                    /* FAILSAFE frames keep the state past any limit. */
                    for (unsigned t = 0u; t < 350u; ++t) {
                        pass(1000u);
                    }
                }
                CHECK_EQ(pass_reg(LINK_RP_STATE), from);
                g_noise = 400000u;
                g_die = g_ns;
                for (unsigned t = 0u; t < 12u; ++t) {
                    unsigned st;

                    pass(t % 5u == 4u ? 4000u : 93000u);
                    st = pass_reg(LINK_RP_STATE);
                    if (g_pass.mem.lag_ms > most) {
                        most = g_pass.mem.lag_ms;
                    }
                    if (st == LINK_RXP_SILENT && end == 0u) {
                        end = g_ns;
                    }
                    CHECK(end == 0u || st == LINK_RXP_SILENT);
                }
                CHECK(most > 2u * silence());
                CHECK_EQ(ctl(LINK_RC_LOST), 0u);
                CHECK(end != 0u);
                CHECK(end <= g_done_ns + (2u * silence() + 94u) * 1000000ull);
                CHECK_EQ(pass_reg(LINK_RP_PULSING), 0u);
            }
        }
    }
    g_ms0 = 0xFFFFF000u;
}

/* Stalls of up to 150ms again and again on a live line, 40 passes of 1ms in
 * between: never SILENT, also where the clock wraps. */
TEST_CASE(a_live_line_with_stalls_of_up_to_150ms_is_never_silent)
{
    for (unsigned b = 0u; b < BUSES; ++b) {
        for (unsigned w = 0u; w < 2u; ++w) {
            g_ms0 = w == 0u ? 0xFFFFF000u : 0u - 1200u;
            live(b);
            for (unsigned i = 0u; i < 30u; ++i) {
                pass(1000u * (i % 3u == 0u ? 150u : 1u + roll(150u)));
                for (unsigned t = 0u; t < 40u; ++t) {
                    CHECK_EQ(pass_reg(LINK_RP_STATE), LINK_RXP_LIVE);
                    pass(1000u);
                }
            }
            CHECK_EQ(ctl(LINK_RC_LOST), 0u);
        }
    }
    g_ms0 = 0xFFFFF000u;
}

/* One S.BUS frame straight into the decoder, its bytes @p late_ms old. */
static void frame_late(uint32_t late_ms)
{
    make_frame(0u);
    for (unsigned i = 0u; i < g_n; ++i) {
        const rxu_ev_t ev = { .stamp_us = i * 120u, .byte = g_w[i] };

        (void)rx_frames_tap(&g_pass.mem, &ev, ms_of(), late_ms);
    }
}

/* The two limits to the ms, while bytes wait. */
TEST_CASE(a_frame_counts_below_100ms_and_a_state_lasts_below_200ms)
{
    for (unsigned late = 99u; late <= 100u; ++late) {
        line_fresh(RXBUS_SBUS, 14000000u, 0u);
        g_die = 0u;
        g_ns = 1000000000u;
        clock_read();
        enable();
        /* Frames older than the ENABLE leave WAIT as it is. */
        frame_late(250u);
        (void)rx_frames_tap(&g_pass.mem, NULL, ms_of(), 250u);
        rx_pass_step(&g_pass, true, ms_of());
        CHECK_EQ(pass_reg(LINK_RP_STATE), LINK_RXP_WAIT);
        for (unsigned i = 0u; i < 3u; ++i) {
            frame_late(late);
        }
        CHECK_EQ(pass_reg(LINK_RP_FRAMES), 4u);
        CHECK_EQ(pass_reg(LINK_RP_STATE),
                 late < 100u ? LINK_RXP_LIVE : LINK_RXP_WAIT);
    }
    for (unsigned i = 0u; i < 3u; ++i) {
        frame_late(0u);
    }
    (void)rx_frames_tap(&g_pass.mem, NULL, ms_of(), 1000u);
    rx_pass_step(&g_pass, true, ms_of() + 199u);
    CHECK_EQ(pass_reg(LINK_RP_STATE), LINK_RXP_LIVE);
    rx_pass_step(&g_pass, true, ms_of() + 200u);
    CHECK_EQ(pass_reg(LINK_RP_STATE), LINK_RXP_SILENT);
}

/* A step whose clock was read before the frame's: the frame is not old. */
TEST_CASE(a_clock_behind_the_last_frame_is_no_silence)
{
    live(0u);
    for (unsigned t = 0u; t < 100u && g_pass.last_good_ms != ms_of(); ++t) {
        pass(1000u);
    }
    CHECK_EQ(g_pass.last_good_ms, ms_of());
    rx_pass_step(&g_pass, true, ms_of() - 1u);
    CHECK_EQ(pass_reg(LINK_RP_STATE), LINK_RXP_LIVE);
}

/* A STOP with bytes waiting: none of them reaches the decoder, every one is
 * counted, and as records every one is readable. */
TEST_CASE(a_stop_with_bytes_waiting_applies_none_and_counts_all)
{
    uint16_t pulse;
    uint32_t frames;

    live(0u);
    pass(60000u);
    CHECK(waiting() > 100u);
    frames = g_pass.mem.sbus.dec.frames;
    pulse = outputs_pulse_us(&g_bank, 0u);
    (void)cmd(LINK_RX_OP_STOP, 0u);
    CHECK_EQ(ctl(LINK_RC_STATE), LINK_RX_STOPPED);
    CHECK_EQ(waiting(), 0u);
    CHECK_EQ(bytes(), (uint32_t)g_bytes);
    CHECK_EQ(g_pass.mem.sbus.dec.frames, frames);
    CHECK_EQ(pass_reg(LINK_RP_STATE), LINK_RXP_OFF);
    CHECK_EQ(g_pass.mem.lag_ms, 0u);
    CHECK(pulse != 0u);

    line_fresh(RXBUS_CRSF, FULL, LINK_RX_BUS_FRAMES);
    pass(30000u);
    frames = frame_reg(LINK_RF_FRAMES_LO);
    CHECK(frames < 3u);
    (void)cmd(LINK_RX_OP_STOP, 0u);
    CHECK_EQ(bytes(), (uint32_t)g_bytes);
    CHECK_EQ(frame_reg(LINK_RF_FRAMES_LO), frames);
    CHECK_EQ(frame_reg(LINK_RF_FLAGS) & LINK_RF_F_ON, 0u);
    /* Its age is the true one: the line has been read to its end. */
    CHECK(frame_reg(LINK_RF_AGE_MS) > 20u);
}

TEST_CASE(a_close_and_a_reformat_drop_what_waits)
{
    line_fresh(RXBUS_CRSF, FULL, LINK_RX_BUS_FRAMES);
    pass(40000u);
    CHECK(g_pass.mem.lag_ms > 30u);
    (void)cmd(LINK_RX_OP_REFORMAT, RXBUS_SUMD | LINK_RX_BUS_FRAMES);
    CHECK_EQ(g_pass.mem.lag_ms, 0u);
    /* The receiver speaks SUMD from here. */
    g_bus = RXBUS_SUMD;
    g_char = 86806u;
    g_period = 10000000u;
    g_n = g_at = 0u;
    g_frame = 0u;
    g_done = 0u;
    g_first = g_ns + 1000000u;
    for (unsigned t = 0u; t < 100u; ++t) {
        pass(1000u);
    }
    CHECK_EQ(frame_reg(LINK_RF_FRAMES_LO), g_done);
    CHECK(g_done >= 9u);
    CHECK_EQ(frame_reg(LINK_RF_RESYNC) + frame_reg(LINK_RF_BAD), 0u);

    pass(60000u);
    CHECK(g_pass.mem.lag_ms > 30u);
    (void)cmd(LINK_RX_OP_CLOSE, 0u);
    CHECK_EQ(ctl(LINK_RC_STATE), LINK_RX_FREE);
    CHECK_EQ(bytes(), 0u);
    CHECK_EQ(g_pass.mem.lag_ms, 0u);
    CHECK_EQ(frame_reg(LINK_RF_FRAMES_LO), 0u);
    CHECK_EQ(frame_reg(LINK_RF_AGE_MS), 0xFFFFu);
}

/* The silence and the frame after it fall between two passes: the frame is the
 * first of 3 and carries no LIVE on, on every bus. */
TEST_CASE(a_frame_read_in_the_pass_that_ends_the_silence_is_the_first_of_3)
{
    for (unsigned b = 0u; b < BUSES; ++b) {
        for (unsigned w = 0u; w < 2u; ++w) {
            const uint32_t period = (uint32_t)(k_bus[b].period / 1000000u);
            unsigned before;

            g_ms0 = w == 0u ? 0xFFFFF000u : 0u - 400u - silence();
            live(b);
            g_gap_at = g_frame + (g_at != g_n ? 1u : 0u);
            g_gap = silence() * 1000000ull;
            while (ms_of() - g_pass.last_good_ms < silence() - 1u) {
                pass(1000u);
            }
            CHECK_EQ(pass_reg(LINK_RP_STATE), LINK_RXP_LIVE);
            before = pass_reg(LINK_RP_FRAMES);
            pass((period + 5u) * 1000u);
            CHECK(k_bus[b].bus == RXBUS_PPM
                  || pass_reg(LINK_RP_FRAMES) == before + 1u);
            for (unsigned t = 0u; t < 400u; ++t) {
                const bool on = pass_reg(LINK_RP_FRAMES) - before >= 3u;

                CHECK_EQ(pass_reg(LINK_RP_STATE) == LINK_RXP_LIVE, on);
                CHECK_EQ(pass_reg(LINK_RP_PULSING), on ? 1u : 0u);
                pass(250u);
            }
            CHECK_EQ(pass_reg(LINK_RP_STATE), LINK_RXP_LIVE);
        }
    }
    g_ms0 = 0xFFFFF000u;
}

/* CRSF at every rate, clean and with a false header (0xC8, 62) before every
 * frame, the main loop stalled for 9ms or 30ms twice a second.  A false header
 * holds the frames behind it until 64 bytes are there or the line is idle,
 * whichever comes first; the outputs never leave LIVE and no value gets older
 * than that.  A clean line loses no frame.  Behind a false header one frame in
 * hundreds goes: the 8 bits of the CRC match by chance and the 64 bytes pass
 * for a frame of another type, 3 channels frames among them. */
TEST_CASE(a_false_header_before_every_crsf_frame_keeps_the_outputs_live)
{
    static const unsigned k_hz[] = { 25u, 50u, 150u, 250u, 500u, 1000u };
    static const unsigned k_stall[] = { 0u, 9u, 30u };

    for (unsigned r = 0u; r < 6u; ++r) {
        for (unsigned v = 0u; v < 6u; ++v) {
            const uint32_t stall = k_stall[v % 3u];
            const uint32_t period = 1000u / k_hz[r];
            uint32_t oldest = 0u;
            unsigned dark = 0u;

            line_fresh(RXBUS_CRSF, 1000000000ull / k_hz[r],
                       LINK_RX_BUS_FRAMES);
            enable();
            outputs_arm_roles(&g_bank, OUT_ROLE_BIT(OUT_ROLE_SURFACE), ms_of());
            for (unsigned t = 0u; t < 4000u; ++t) {
                /* From a LIVE pass-through on: a wrong CRC restarts the
                 * count of 3. */
                g_lie = v >= 3u && t >= 200u;
                pass(stall != 0u && t % 500u == 499u ? stall * 1000u : 1000u);
                if (t >= 200u) {
                    const uint32_t age = ms_of() - g_pass.last_good_ms;

                    oldest = age > oldest ? age : oldest;
                    dark += pass_reg(LINK_RP_PULSING) != 1u;
                }
            }
            g_die = g_ns;
            for (unsigned t = 0u; t < 60u; ++t) {
                pass(1000u);
            }
            const unsigned chance = g_pass.mem.crsf.dec.frames
                                    - g_pass.mem.crsf.rc_frames;

            CHECK(g_lie || chance == 0u);
            CHECK(chance <= g_done / 200u);
            CHECK(pass_reg(LINK_RP_FRAMES) <= g_done);
            CHECK(pass_reg(LINK_RP_FRAMES) + 3u * chance >= g_done);
            CHECK_EQ(dark, 0u);
            CHECK(g_lie || pass_reg(LINK_RP_BAD) == 0u);
            CHECK(oldest <= stall + 2u
                                + (!g_lie ? period
                                   : period < 2u * RX_FRAMES_IDLE_MS
                                       ? 6u * period
                                       : period + RX_FRAMES_IDLE_MS));
        }
    }
}

int main(void)
{
    RUN(a_full_line_loses_no_frame_with_passes_of_100us_to_1400us);
    RUN(the_raw_records_beside_the_pass_through_hold_every_byte);
    RUN(a_line_that_is_not_decoded_takes_256_bytes_a_pass);
    RUN(a_stall_is_caught_up_with_and_loses_nothing);
    RUN(a_stall_past_the_ring_is_one_loss_and_the_line_goes_on);
    RUN(the_ages_are_from_the_time_on_the_line);
    RUN(a_live_line_stays_live_through_any_stall_the_ring_holds);
    RUN(a_dead_line_is_silent_the_timeout_after_its_last_frame);
    RUN(a_gap_on_the_line_ends_the_run_of_good_frames_inside_a_backlog);
    RUN(failsafe_is_entered_and_left_by_the_frames_of_a_backlog);
    RUN(enable_with_bytes_waiting_is_not_silent);
    RUN(frames_as_old_as_the_silence_do_not_start_the_outputs);
    RUN(noise_on_a_dead_line_holds_no_state_past_twice_the_silence);
    RUN(a_live_line_with_stalls_of_up_to_150ms_is_never_silent);
    RUN(a_frame_counts_below_100ms_and_a_state_lasts_below_200ms);
    RUN(a_clock_behind_the_last_frame_is_no_silence);
    RUN(a_stop_with_bytes_waiting_applies_none_and_counts_all);
    RUN(a_close_and_a_reformat_drop_what_waits);
    RUN(a_frame_read_in_the_pass_that_ends_the_silence_is_the_first_of_3);
    RUN(a_false_header_before_every_crsf_frame_keeps_the_outputs_live);
    return test_summary("rx_pass_bound");
}
