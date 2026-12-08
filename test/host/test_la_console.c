/*
 * The bench logic analyser's session and console words
 * (protocols/la/la_run.c, la_con.c) against a model of the pins, the bank
 * and the capture engine.
 *
 * Under test: every refusal of `la arm` (the bank ARMED, an ARM request
 * waiting, an update; the pin classes; a pin whose input is off; a running
 * capture; no PIO block or DMA channel) leaves every pad as it was; a free
 * pin is taken as a plain input with its pull and returns as found, an
 * isolated pad isolated again; a pin the bench holds is watched and never
 * written; an ARM request in each state; a taken pin found driving ends the
 * capture and stays as found; the edge copy, its lap, the first-edge and
 * UART triggers with the share before the trigger; raw samples; the
 * timeout; STOP and the failsafe counted while the capture runs; the
 * remote servo node's running ring with event 0 at the arming; `la pins`
 * and `la dump` paced by the console's room; the byte stream and its
 * CRC-32; an image's smaller buffer setting the capacities.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "la_cfg.h"
#include "la_con.h"
#include "la_run.h"

/* ------------------------------------------------------------- the model */

/** The model's function numbers: SIO and none, as on the RP2350. */
#define FN_SIO  5u
#define FN_NULL 31u
#define FN_PIO  6u

/** Pins the model has: the RP2350B's 48. */
#define NG 48u

/** A modelled pad. */
typedef struct {
    uint32_t fn;      /* the function */
    bool     out;     /* SIO output enable */
    bool     oe_over; /* output enable overridden */
    uint8_t  pull;    /* a la_pull_t */
    bool     ie;      /* input enable */
    bool     iso;     /* isolation latch */
    bool     latch;   /* SIO output latch */
    bool     held;    /* the bench holds it */
    unsigned writes;  /* take and restore calls on it */
} mpad_t;

static mpad_t   pad[NG];
static la_bank_t bank;
static uint64_t busy;
static uint64_t hold_mask;
static uint32_t now;
static la_start_t start_res;
static unsigned starts;
static unsigned halts;
static unsigned releases;
static bool     stall;

/** The engine's ring: 16 slots. */
#define RING 16u
static uint32_t ring_states[RING];
static uint32_t ring_stamps[RING];
static uint32_t ring_head;
static bool     ring_live;
/** The engine writes an event as it starts and the clock moves on 50us
 *  before la_run_arm() reads it again. */
static bool     start_event;
/** The engine laps the ring while the session copies it: the next read of
 *  the head returns it as it was, then 16 more events land. */
static bool     lap_in_copy;
/** The 16 events lap_in_copy writes, oldest first. */
static uint32_t lap_states[16], lap_stamps[16];
static uint32_t raw_head;
static uint8_t *raw_buf;

/** The console's lines. */
static char     lines[256][200];
static unsigned nlines;
static size_t   room_left;

/** The capture buffer: 96KiB, below the board table's 408KiB, so the
 *  session plans with this one (la_run_init()). */
static uint8_t buf[98304] __attribute__((aligned(4)));

static la_board_t small;  /* the carrier with a buffer of 100B */
static la_run_t   run;
static la_con_t   con;

static la_bank_t m_bank(void *ctx)
{
    (void)ctx;
    return bank;
}

static void m_pins(void *ctx, la_pinstate_t *s)
{
    const la_run_t *r = ctx;
    for (unsigned g = 0u; g < NG; g++) {
        const uint64_t bit = 1ull << g;
        if (pad[g].held) {
            s->held |= bit;
        }
        if ((pad[g].held || r->board->ring_width != 0u)
            && (!pad[g].ie || pad[g].iso)) {
            s->blind |= bit;
        }
    }
    s->busy = busy;
}

static void m_hold(void *ctx, uint64_t m)
{
    (void)ctx;
    hold_mask = m;
}

static void m_save(void *ctx, uint8_t g, la_pad_t *p)
{
    (void)ctx;
    p->ctrl = pad[g].fn | (pad[g].oe_over ? 0x100u : 0u);
    p->pad = (uint32_t)pad[g].pull | (pad[g].ie ? 4u : 0u)
             | (pad[g].iso ? 8u : 0u);
    p->out = (pad[g].latch ? 1u : 0u) | (pad[g].out ? 2u : 0u);
}

static void m_take(void *ctx, uint8_t g, la_pull_t pull)
{
    (void)ctx;
    pad[g].writes++;
    pad[g].out = false;
    pad[g].fn = FN_SIO;
    pad[g].oe_over = false;
    pad[g].ie = true;
    pad[g].iso = false;
    pad[g].pull = (uint8_t)pull;
}

static bool m_driven(void *ctx, uint8_t g)
{
    (void)ctx;
    return pad[g].fn != FN_SIO || pad[g].out || pad[g].oe_over;
}

static void m_restore(void *ctx, uint8_t g, const la_pad_t *p)
{
    (void)ctx;
    pad[g].writes++;
    pad[g].fn = p->ctrl & 0xFFu;
    pad[g].oe_over = (p->ctrl & 0x100u) != 0u;
    pad[g].pull = (uint8_t)(p->pad & 3u);
    pad[g].ie = (p->pad & 4u) != 0u;
    pad[g].iso = (p->pad & 8u) != 0u;
    pad[g].latch = (p->out & 1u) != 0u;
    pad[g].out = (p->out & 2u) != 0u;
}

static la_start_t m_start(void *ctx, const la_plan_t *p, const la_req_t *r,
                          void *b, la_ring_t *ring)
{
    (void)ctx;
    (void)p;
    starts++;
    if (start_res != LA_START_OK) {
        return start_res;
    }
    raw_buf = b;
    if (r->mode == LA_MODE_EDGE) {
        if (!ring_live) {
            memset(ring_states, 0, sizeof(ring_states));
            memset(ring_stamps, 0, sizeof(ring_stamps));
            ring_head = 0u;
        }
        ring->states = ring_states;
        ring->stamps = ring_stamps;
        ring->size = RING;
        ring->live = ring_live;
        if (start_event) {
            ring_states[0] = 0x1u;
            ring_stamps[0] = now;
            ring_head = 1u;
            now += 50u;
        }
    }
    raw_head = 0u;
    return LA_START_OK;
}

static uint32_t m_head(void *ctx)
{
    const la_run_t *r = ctx;
    if (r->req.mode == LA_MODE_RAW) {
        return raw_head;
    }
    const uint32_t h = ring_head % RING;
    if (lap_in_copy) {
        lap_in_copy = false;
        for (uint32_t i = 0u; i < 16u; i++) {
            ring_states[ring_head % RING] = lap_states[i];
            ring_stamps[ring_head % RING] = lap_stamps[i];
            ring_head++;
        }
    }
    return h;
}

static bool m_stalled(void *ctx)
{
    (void)ctx;
    const bool s = stall;
    stall = false;
    return s;
}

static void m_halt(void *ctx)
{
    (void)ctx;
    halts++;
}

static void m_release(void *ctx)
{
    (void)ctx;
    releases++;
}

static uint32_t m_now(void *ctx)
{
    (void)ctx;
    return now;
}

static const la_ops_t k_pio_ops = {
    m_bank, m_pins, m_hold, m_save, m_take, m_driven, m_restore,
    m_start, m_head, m_stalled, m_halt, m_release, m_now,
};

/** Board 3: no pin taken. */
static const la_ops_t k_ring_ops = {
    m_bank, m_pins, m_hold, NULL, NULL, NULL, NULL,
    m_start, m_head, NULL, m_halt, m_release, m_now,
};

static void say(void *ctx, const char *fmt, ...)
{
    (void)ctx;
    if (nlines >= 256u) {
        return;
    }
    va_list ap;
    va_start(ap, fmt);
    (void)vsnprintf(lines[nlines], sizeof(lines[0]), fmt, ap);
    va_end(ap);
    const size_t n = strlen(lines[nlines]) + 1u;
    room_left = room_left > n ? room_left - n : 0u;
    nlines++;
}

static size_t room(void *ctx)
{
    (void)ctx;
    return room_left;
}

static const char *owner(void *ctx, uint8_t g)
{
    (void)ctx;
    return g == 13u ? "PROG port" : NULL;
}

static const la_con_io_t k_io = { say, room, owner, NULL };

/** Every pad a free plain pad: function none, isolated, no pull. */
static void reset(const la_board_t *b, const la_ops_t *ops)
{
    for (unsigned g = 0u; g < NG; g++) {
        memset(&pad[g], 0, sizeof(pad[g]));
        pad[g].fn = FN_NULL;
        pad[g].ie = true;
        pad[g].iso = true;
    }
    bank = LA_BANK_SAFE;
    busy = 0u;
    hold_mask = 0u;
    now = 1000u;
    start_res = LA_START_OK;
    starts = halts = releases = 0u;
    stall = false;
    ring_live = false;
    start_event = false;
    lap_in_copy = false;
    ring_head = 0u;
    raw_head = 0u;
    memset(ring_states, 0, sizeof(ring_states));
    memset(ring_stamps, 0, sizeof(ring_stamps));
    nlines = 0u;
    room_left = 100000u;
    memset(buf, 0xEE, sizeof(buf));
    small = la_board_rbmod;
    small.buf_bytes = 100u;
    la_run_init(&run, b, ops, &run, buf, sizeof(buf));
    la_con_init(&con, &run, &k_io);
}

/** A console line, split at spaces. */
static bool line(const char *text)
{
    static char copy[200];
    char *tok[16];
    unsigned n = 0u;
    (void)snprintf(copy, sizeof(copy), "%s", text);
    for (char *p = strtok(copy, " "); p != NULL && n < 16u;
         p = strtok(NULL, " ")) {
        tok[n++] = p;
    }
    return la_con_line(&con, tok, n);
}

/** The last line said, or "". */
static const char *last(void)
{
    return nlines == 0u ? "" : lines[nlines - 1u];
}

/** One main-loop pass, its console part included. */
static void pass(bool arm)
{
    la_run_pass(&run, arm);
    la_con_pass(&con);
}

/** The engine pushes an event. */
static void push(uint32_t state, uint32_t stamp)
{
    if ((int32_t)(stamp + 1u - now) > 0) {
        now = stamp + 1u;   /* the clock is past the stamp it wrote */
    }
    ring_states[ring_head % RING] = state;
    ring_stamps[ring_head % RING] = stamp;
    ring_head++;
}

/** A copy of a pad, to hold it unchanged. */
static bool same(const mpad_t *a, const mpad_t *b)
{
    return memcmp(a, b, sizeof(*a)) == 0;
}

/* ------------------------------------------------------------- the cases */

TEST_CASE(the_crc_is_ieee_802_3)
{
    const uint8_t v[] = { '1', '2', '3', '4', '5', '6', '7', '8', '9' };
    CHECK_EQ(la_crc32(0u, v, sizeof(v)), 0xCBF43926u);
    CHECK_EQ(la_crc32(la_crc32(0u, v, 4u), v + 4, 5u), 0xCBF43926u);
    CHECK_EQ(la_crc32(0u, v, 0u), 0u);
}

TEST_CASE(every_refusal_leaves_the_pads_and_the_engine_alone)
{
    static const struct {
        la_bank_t   bank;
        const char *cmd;
        const char *want;
    } k[] = {
        { LA_BANK_ARMED,   "la arm 13", "err la: the bank is ARMED" },
        { LA_BANK_PENDING, "la arm 13", "err la: an ARM request waits" },
        { LA_BANK_UPDATE,  "la arm 13",
          "err la: an update or a trial image holds the bank" },
        { LA_BANK_SAFE, "la arm 9", "err la: gpio 9 is on the CAN SPI" },
        { LA_BANK_SAFE, "la arm 26", "err la: gpio 26 is an ADC pin" },
        { LA_BANK_SAFE, "la arm 16", "err la: gpio 16 is on the sensor bus" },
        { LA_BANK_SAFE, "la arm 20",
          "err la: gpio 20 has no connector on this board" },
        { LA_BANK_SAFE, "la arm 7,13", "err la: span 7-13 holds gpio 8 on "
                                       "the CAN SPI" },
        { LA_BANK_SAFE, "la arm 2", "err la: gpio 2 reads 0, its input is off" },
        { LA_BANK_SAFE, "la arm 0,1,2,4,5", "err la: more than 4 pins" },
        { LA_BANK_SAFE, "la arm 13 raw", "err la: rate is below 2289Hz" },
        { LA_BANK_SAFE, "la arm 13 trig=level:14:1",
          "err la: trigger gpio 14 is not a selected pin" },
        { LA_BANK_SAFE, "la arm 13 trig=uart:13:19200:55AA112233445566778",
          "err la: bad trigger uart:13:19200:55AA112233" },
        { LA_BANK_SAFE, "la arm 13 trig=uart:13:19200:55AA11223344556677",
          "err la: the pattern holds 1 to 8 bytes" },
        { LA_BANK_SAFE, "la arm 13 pre=91%", "err la: pre is above 90%" },
        { LA_BANK_SAFE, "la arm 13 timeout=0",
          "err la: timeout is outside 1 to 600000ms" },
        { LA_BANK_SAFE, "la arm 13 pull=sideways", "err la: bad pull sideways" },
        { LA_BANK_SAFE, "la arm 13 fast", "err la: unknown option fast" },
        { LA_BANK_SAFE, "la arm x", "err la: bad pin list x" },
        { LA_BANK_SAFE, "la arm 13,", "err la: bad pin list 13," },
        { LA_BANK_SAFE, "la arm 13 rate=1M", "err la: bad rate 1M" },
        { LA_BANK_SAFE, "la arm 13 trig=fall", "err la: bad trigger fall" },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); i++) {
        reset(&la_board_rbmod, &k_pio_ops);
        /* GPIO 2, a plain DShot pad: held, its input off. */
        pad[2].held = true;
        pad[2].fn = FN_PIO;
        pad[2].ie = false;
        mpad_t before[NG];
        memcpy(before, pad, sizeof(pad));
        bank = k[i].bank;
        CHECK(line(k[i].cmd));
        CHECK_STR_EQ(last(), k[i].want);
        CHECK_EQ(starts, 0u);
        CHECK_EQ(hold_mask, 0u);
        CHECK(memcmp(before, pad, sizeof(pad)) == 0);
        CHECK_EQ(run.state, LA_IDLE);
    }
    reset(&la_board_rbmod, &k_pio_ops);
    CHECK(line("la arm"));
    CHECK(strncmp(last(), "err usage: la arm <gpio>", 24u) == 0);
    CHECK(line("la frobnicate"));
    CHECK(strncmp(last(), "err usage: la [pins|", 20u) == 0);
    CHECK(!line("ewline 13 tx"));
}

TEST_CASE(an_engine_refusal_gives_the_taken_pins_back)
{
    static const struct {
        la_start_t  res;
        const char *want;
    } k[] = {
        { LA_START_NO_PIO, "err la: no PIO block free" },
        { LA_START_NO_DMA, "err la: no DMA channel free" },
    };
    for (size_t i = 0u; i < 2u; i++) {
        reset(&la_board_rbmod, &k_pio_ops);
        const mpad_t was = pad[14];
        start_res = k[i].res;
        CHECK(line("la arm 14 pull=down"));
        CHECK_STR_EQ(last(), k[i].want);
        CHECK_EQ(starts, 1u);
        CHECK_EQ(hold_mask, 0u);
        CHECK_EQ(run.state, LA_IDLE);
        CHECK_EQ(pad[14].writes, 2u);
        pad[14].writes = 0u;
        CHECK(same(&pad[14], &was));
    }
}

TEST_CASE(a_free_pin_is_taken_and_returns_as_found)
{
    reset(&la_board_rbmod, &k_pio_ops);
    pad[14].latch = true;
    const mpad_t was = pad[14];
    CHECK(line("la arm 14 pull=up timeout=500"));
    CHECK_STR_EQ(last(), "la armed mode=edge pins=14 span=14-14 buf=98304B "
                         "max_events=19660 res=1us trig=edge pre=0% "
                         "pull=up timeout=500ms");
    CHECK_EQ(run.state, LA_RUNNING);
    CHECK_EQ(hold_mask, 1ull << 14);
    CHECK_EQ(pad[14].fn, FN_SIO);
    CHECK(!pad[14].out && !pad[14].iso && pad[14].ie);
    CHECK_EQ(pad[14].pull, LA_PULL_UP);
    /* A pass with nothing new keeps it running. */
    pass(false);
    CHECK_EQ(run.state, LA_RUNNING);
    CHECK(line("la stop"));
    CHECK_EQ(run.state, LA_DONE);
    CHECK_EQ(run.end, LA_END_STOP);
    CHECK_EQ(halts, 1u);
    CHECK_EQ(releases, 1u);
    CHECK_EQ(hold_mask, 0u);
    pad[14].writes = 0u;
    CHECK(same(&pad[14], &was));
    pass(false);
    CHECK_STR_EQ(last(), "la done end=stop events=0 dur_us=0 dropped=0 "
                         "overflow=0 offs=0 crc=0x00000000");
    CHECK(line("la stop"));
    CHECK_STR_EQ(last(), "err la: no capture runs");
}

TEST_CASE(a_held_pin_is_watched_and_never_written)
{
    reset(&la_board_rbmod, &k_pio_ops);
    pad[13].held = true;
    pad[13].fn = FN_PIO;
    pad[13].iso = false;
    pad[13].out = true;
    const mpad_t was = pad[13];
    CHECK(line("la arm 13,14 pull=down"));
    CHECK_STR_EQ(last(), "la armed mode=edge pins=13,14 span=13-14 "
                         "buf=98304B max_events=19660 res=1us trig=edge "
                         "pre=0% pull=down timeout=10000ms watch=13");
    CHECK_EQ(hold_mask, 1ull << 14);
    CHECK(same(&pad[13], &was));
    CHECK_EQ(pad[14].pull, LA_PULL_DOWN);
    /* The holder drives it: that is no reason to end. */
    push(0x0u, 1000u);
    push(0x1u, 1010u);
    pass(false);
    CHECK_EQ(run.state, LA_RUNNING);
    CHECK(line("la stop"));
    CHECK(same(&pad[13], &was));
    CHECK_EQ(pad[14].fn, FN_NULL);
}

TEST_CASE(a_taken_pin_found_driving_ends_the_capture_and_stays)
{
    reset(&la_board_rbmod, &k_pio_ops);
    CHECK(line("la arm 13,14"));
    push(0x0u, 1000u);
    pass(false);
    pad[14].out = true;   /* someone else's output now */
    now = 1500u;
    pass(false);
    CHECK_EQ(run.state, LA_DONE);
    CHECK_EQ(run.end, LA_END_PIN);
    CHECK(pad[14].out);
    CHECK_EQ(pad[14].fn, FN_SIO);
    CHECK_EQ(pad[13].fn, FN_NULL);
    CHECK(pad[13].iso);
    CHECK_EQ(hold_mask, 0u);
    pass(false);
    /* The stream: event 0's stamp 1000, then its state 0. */
    const uint8_t one[5] = { 0xE8u, 0x03u, 0x00u, 0x00u, 0x00u };
    char want[160];
    (void)snprintf(want, sizeof(want),
                   "la done end=pin events=1 dur_us=500 dropped=0 "
                   "overflow=0 offs=0 crc=0x%08lX lost=14",
                   (unsigned long)la_crc32(0u, one, sizeof(one)));
    CHECK_STR_EQ(last(), want);
}

TEST_CASE(an_arm_request_ends_a_capture_in_each_state)
{
    reset(&small, &k_pio_ops);
    /* Idle: nothing happens. */
    pass(true);
    CHECK_EQ(run.state, LA_IDLE);
    CHECK(line("la arm 13"));
    CHECK(line("la arm 13"));
    CHECK_STR_EQ(last(), "err la: a capture runs");
    push(0x0u, 1000u);
    push(0x1u, 1020u);
    pass(false);
    push(0x0u, 1030u);
    now = 1040u;
    /* The ARM: the capture ends in this pass, the last event included. */
    pass(true);
    CHECK_EQ(run.state, LA_DONE);
    CHECK_EQ(run.end, LA_END_ARMED);
    CHECK_EQ(hold_mask, 0u);
    CHECK_EQ(pad[13].fn, FN_NULL);
    la_status_t s;
    la_run_status(&run, &s);
    CHECK_EQ(s.count, 3u);
    CHECK(s.fired);
    CHECK_EQ(s.trig_event, 1u);
    /* Done: an ARM changes nothing, the data stays. */
    pass(true);
    pass(true);
    la_run_status(&run, &s);
    CHECK_EQ(s.state, LA_DONE);
    CHECK_EQ(s.count, 3u);
    CHECK(s.crc_ok);
    /* The bank ARMED refuses a new arm and keeps the data. */
    bank = LA_BANK_ARMED;
    CHECK(line("la arm 13"));
    CHECK_STR_EQ(last(), "err la: the bank is ARMED");
    la_run_status(&run, &s);
    CHECK_EQ(s.count, 3u);
    /* SAFE again: a new arm drops it. */
    bank = LA_BANK_SAFE;
    CHECK(line("la arm 13"));
    la_run_status(&run, &s);
    CHECK_EQ(s.state, LA_RUNNING);
    CHECK_EQ(s.count, 0u);
}

TEST_CASE(stop_and_failsafe_leave_the_capture_running)
{
    reset(&small, &k_pio_ops);
    CHECK(line("la arm 13"));
    la_run_note_off(&run);
    la_run_note_off(&run);
    pass(false);
    CHECK_EQ(run.state, LA_RUNNING);
    CHECK_EQ(run.offs, 2u);
    CHECK_EQ(hold_mask, 1ull << 13);
    stall = true;
    pass(false);
    CHECK(line("la stop"));
    pass(false);
    CHECK_STR_EQ(last(), "la done end=stop events=0 dur_us=0 dropped=1 "
                         "overflow=0 offs=2 crc=0x00000000");
    la_run_note_off(&run);
    CHECK_EQ(run.offs, 2u);
}

TEST_CASE(an_edge_capture_fills_its_buffer_and_reads_back)
{
    reset(&small, &k_pio_ops);
    CHECK(line("la arm 13,14 trig=none"));
    /* 100B: 20 events of 5B.  The ring of 16 wraps on the way. */
    uint32_t want_stamp[25];
    uint8_t want_state[25];
    for (uint32_t i = 0u; i < 25u; i++) {
        want_stamp[i] = 2000u + 7u * i;
        want_state[i] = (uint8_t)(i & 3u);
        push(want_state[i], want_stamp[i]);
        if ((i % 5u) == 4u) {
            pass(false);
        }
    }
    CHECK_EQ(run.state, LA_DONE);
    CHECK_EQ(run.end, LA_END_FULL);
    la_status_t s;
    la_run_status(&run, &s);
    CHECK_EQ(s.count, 20u);
    CHECK_EQ(s.bytes, 100u);
    CHECK_EQ(s.state_bytes, 1u);
    CHECK_EQ(s.trig_event, 0u);
    CHECK_EQ(s.overflow, 0u);
    uint8_t got[100];
    CHECK_EQ(la_run_read(&run, 0u, got, sizeof(got)), 100u);
    for (uint32_t i = 0u; i < 20u; i++) {
        const uint32_t st = (uint32_t)got[4u * i] | ((uint32_t)got[4u * i + 1u] << 8)
                            | ((uint32_t)got[4u * i + 2u] << 16)
                            | ((uint32_t)got[4u * i + 3u] << 24);
        CHECK_EQ(st, want_stamp[i]);
        CHECK_EQ(got[80u + i], want_state[i]);
    }
    CHECK_EQ(la_run_read(&run, 100u, got, 1u), 0u);
    CHECK_EQ(la_run_read(&run, 98u, got, 10u), 2u);
    /* The CRC over passes of 512B, then the done line. */
    pass(false);
    CHECK_EQ(la_run_read(&run, 0u, got, sizeof(got)), 100u);
    char want[160];
    (void)snprintf(want, sizeof(want),
                   "la done end=full events=20 dur_us=1134 dropped=0 "
                   "overflow=0 offs=0 crc=0x%08lX",
                   (unsigned long)la_crc32(0u, got, sizeof(got)));
    CHECK_STR_EQ(last(), want);
    CHECK(line("la"));
    CHECK_STR_EQ(last(), want);
}

TEST_CASE(a_lap_of_the_ring_is_counted_and_the_copy_goes_on)
{
    reset(&la_board_rbmod, &k_pio_ops);
    CHECK(line("la arm 13 trig=none"));
    push(0x0u, 1000u);
    pass(false);
    /* 17 events with no pass: the ring of 16 laps. */
    for (uint32_t i = 0u; i < 17u; i++) {
        push(i & 1u, 1100u + i);
    }
    pass(false);
    CHECK_EQ(run.overflow, 1u);
    push(0x1u, 1300u);
    push(0x0u, 1301u);
    pass(false);
    CHECK_EQ(run.overflow, 1u);
    la_status_t s;
    la_run_status(&run, &s);
    /* Event 0, then the two after the lap. */
    CHECK_EQ(s.count, 3u);
    CHECK(line("la stop"));
    pass(false);
    CHECK(strstr(last(), "overflow=1") != NULL);
}

TEST_CASE(an_event_at_the_engine_s_start_is_not_before_the_origin)
{
    reset(&la_board_rbmod, &k_pio_ops);
    start_event = true;
    CHECK(line("la arm 13 trig=none"));
    pass(false);
    la_status_t s;
    la_run_status(&run, &s);
    CHECK(s.fired);
    CHECK_EQ(s.trig_event, 0u);
    CHECK_EQ(s.trig_us, 0u);
    CHECK_STR_EQ(last(), "la trig t=0 event=0");
}

TEST_CASE(the_first_edge_trigger_names_a_selected_pin_s_change)
{
    reset(&la_board_rbmod, &k_pio_ops);
    /* Span 13 to 15, 14 not selected. */
    CHECK(line("la arm 13,15"));
    push(0x0u, 5000u);
    push(0x2u, 5010u);   /* GPIO 14 */
    push(0x3u, 5020u);   /* GPIO 13 */
    pass(false);
    CHECK_STR_EQ(last(), "la trig t=4020 event=2");
    la_status_t s;
    la_run_status(&run, &s);
    CHECK_EQ(s.trig_event, 2u);
    CHECK_EQ(s.trig_us, 4020u);
    CHECK_EQ(s.mask, 0x5u);
}

/* The edges of one 8N1 byte on bit 0 of the state, from @p t, 4 ticks a
 * bit, the other bits of the state @p rest. */
static uint32_t uart_byte(uint8_t v, uint32_t t, uint32_t rest)
{
    uint32_t level = 1u;
    const uint32_t bits = ((uint32_t)v << 1) | 0x200u;
    for (uint32_t b = 0u; b < 10u; b++) {
        const uint32_t l = (bits >> b) & 1u;
        if (l != level) {
            push(rest | l, t + 4u * b);
            level = l;
        }
    }
    return t + 40u;
}

TEST_CASE(a_uart_trigger_keeps_its_share_before_in_a_ring)
{
    reset(&small, &k_pio_ops);
    /* 250,000 baud: 4 ticks a bit at 1us.  The ring holds 16 events of the
     * 20 the 100B would hold: a power of two. */
    CHECK(line("la arm 13,14 trig=uart:13:250000:A5 pre=25%"));
    CHECK(strstr(last(), "max_events=16") != NULL);
    CHECK(strstr(last(), "trig=uart:13:250000:A5 pre=25%") != NULL);
    uint32_t t = 3000u;
    push(0x1u, t);                         /* event 0: the line idle high */
    for (uint32_t i = 0u; i < 20u; i++) {  /* GPIO 14 toggles */
        push(0x1u | ((i & 1u) == 0u ? 2u : 0u), t += 5u);
        if ((i % 6u) == 5u) {
            pass(false);
        }
    }
    pass(false);
    const uint32_t start_bit = ring_head;  /* the stream's event count */
    t = uart_byte(0xA5u, t + 10u, 0u);
    pass(false);
    CHECK_EQ(run.state, LA_RUNNING);
    for (uint32_t i = 0u; i < 12u && run.state == LA_RUNNING; i++) {
        push(0x1u | ((i & 1u) == 0u ? 2u : 0u), t += 5u);
        pass(false);
    }
    CHECK_EQ(run.state, LA_DONE);
    CHECK_EQ(run.end, LA_END_FULL);
    la_status_t s;
    la_run_status(&run, &s);
    CHECK_EQ(s.count, 16u);
    CHECK_EQ(s.pre, 4u);
    CHECK_EQ(s.trig_event, 4u);
    CHECK_EQ(run.trig_total, start_bit);
    /* The record's event 4 is the start bit's fall; the 12 after it from
     * there on, the byte's 8 edges included. */
    uint8_t got[80];
    CHECK_EQ(la_run_read(&run, 0u, got, sizeof(got)), 80u);
    CHECK_EQ(got[64u + 4u] & 1u, 0u);
    CHECK_EQ(got[64u + 3u] & 1u, 1u);
}

TEST_CASE(a_lap_drops_the_uart_byte_in_progress)
{
    reset(&small, &k_pio_ops);
    CHECK(line("la arm 13 trig=uart:13:250000:FF pre=25%"));
    push(0x1u, 3000u);   /* event 0: idle high */
    pass(false);
    push(0x0u, 3010u);   /* a start bit */
    pass(false);
    push(0x1u, 3014u);   /* data bit 0 high */
    pass(false);
    /* 17 transitions with no pass: the ring of 16 laps, and the low data
     * bits among them are lost. */
    for (uint32_t i = 0u; i < 17u; i++) {
        push((i & 1u) != 0u ? 0x1u : 0x0u, 3015u + i);
    }
    pass(false);
    CHECK_EQ(run.overflow, 1u);
    push(0x1u, 3100u);
    pass(false);
    now = 3190u;
    pass(false);
    /* The line held high from 3014 is not taken as the byte 0xFF. */
    CHECK(!run.fired);
    /* A whole 0xFF after the lap fires, at its start bit's event in the
     * record: event 0, the start bit, the rise, 3100, then this fall. */
    uart_byte(0xFFu, 3200u, 0u);
    pass(false);
    now = 3300u;
    pass(false);
    CHECK(run.fired);
    CHECK_EQ(run.trig_total, 4u);
    CHECK_EQ(run.trig_stamp, 3200u);
}

TEST_CASE(a_reported_stall_drops_the_uart_byte_in_progress)
{
    /* The stall in the pass that takes the byte's edges. */
    reset(&small, &k_pio_ops);
    CHECK(line("la arm 13 trig=uart:13:250000:FF pre=25%"));
    push(0x1u, 3000u);   /* idle high */
    pass(false);
    push(0x0u, 3010u);   /* a start bit */
    push(0x1u, 3014u);   /* a rise */
    stall = true;        /* a state lost among them */
    pass(false);
    CHECK_EQ(run.dropped, 1u);
    now = 3190u;
    pass(false);
    pass(false);
    CHECK(!run.fired);
    /* The stall in a pass after them: the FIFO held the gap. */
    reset(&small, &k_pio_ops);
    CHECK(line("la arm 13 trig=uart:13:250000:FF pre=25%"));
    push(0x1u, 3000u);
    pass(false);
    push(0x0u, 3010u);
    push(0x1u, 3014u);
    pass(false);
    stall = true;
    pass(false);
    now = 3190u;
    pass(false);
    CHECK(!run.fired);
    /* A whole 0xFF after the drop fires, at its record index. */
    uart_byte(0xFFu, 3200u, 0u);
    pass(false);
    now = 3300u;
    pass(false);
    CHECK(run.fired);
    CHECK_EQ(run.trig_total, 3u);
}

TEST_CASE(a_stall_before_the_end_reaches_the_trigger)
{
    /* la stop, then an ARM request: each end's last drain reads the loss
     * first. */
    for (int how = 0; how < 2; how++) {
        reset(&small, &k_pio_ops);
        CHECK(line("la arm 13 trig=uart:13:250000:FF pre=25%"));
        push(0x1u, 3000u);   /* idle high */
        pass(false);
        push(0x0u, 3010u);   /* a start bit */
        push(0x1u, 3014u);   /* a rise */
        pass(false);
        push(0x1u, 3100u);   /* past the stop bit, after a lost state */
        stall = true;
        if (how == 0) {
            CHECK(line("la stop"));
        } else {
            pass(true);
        }
        CHECK_EQ(run.state, LA_DONE);
        CHECK_EQ(run.dropped, 1u);
        CHECK(!run.fired);
        CHECK_EQ(run.end, how == 0 ? LA_END_STOP : LA_END_ARMED);
    }
}

TEST_CASE(a_trigger_fired_in_a_copy_that_lapped_is_taken_back)
{
    reset(&small, &k_pio_ops);
    CHECK(line("la arm 13 trig=uart:13:250000:FF pre=25%"));
    push(0x1u, 3000u);   /* idle high */
    pass(false);
    push(0x0u, 3010u);
    push(0x0u, 3011u);
    push(0x0u, 3012u);
    /* While the copy runs the engine laps: slots 1 to 3 then read as a
     * start bit, a rise and an edge past the stop bit, 0xFF. */
    for (uint32_t i = 0u; i < 16u; i++) {
        lap_states[i] = i & 1u;
        lap_stamps[i] = 3020u + i;
    }
    lap_states[13] = 0x0u;
    lap_stamps[13] = 3010u;
    lap_states[14] = 0x1u;
    lap_stamps[14] = 3014u;
    lap_states[15] = 0x1u;
    lap_stamps[15] = 3100u;
    lap_in_copy = true;
    pass(false);
    CHECK_EQ(run.overflow, 1u);
    CHECK(!run.fired);
    for (unsigned i = 0u; i < nlines; i++) {
        CHECK(strncmp(lines[i], "la trig", 7u) != 0);
    }
}

TEST_CASE(the_timeout_ends_a_capture_and_keeps_its_data)
{
    reset(&small, &k_pio_ops);
    CHECK(line("la arm 13 trig=level:13:1 timeout=2"));
    CHECK(strstr(last(), "trig=level:13:1") != NULL);
    push(0x1u, 1100u);
    now = 2999u;
    pass(false);
    CHECK_EQ(run.state, LA_RUNNING);
    now = 3000u;
    pass(false);
    CHECK_EQ(run.state, LA_DONE);
    CHECK_EQ(run.end, LA_END_TIMEOUT);
    la_status_t s;
    la_run_status(&run, &s);
    CHECK_EQ(s.count, 1u);
    CHECK_EQ(s.trig_event, 0u);
    CHECK_EQ(s.dur_us, 2000u);
}

TEST_CASE(raw_mode_counts_the_samples_the_engine_wrote)
{
    reset(&small, &k_pio_ops);
    CHECK(line("la arm 13,14 raw rate=1000000 trig=edge"));
    CHECK_STR_EQ(last(), "la armed mode=raw pins=13,14 span=13-14 buf=100B "
                         "max_samples=200 rate=1000000Hz trig=edge "
                         "pull=none timeout=10000ms");
    for (uint32_t k = 0u; k < 100u; k++) {
        raw_buf[k] = (uint8_t)k;
    }
    raw_head = 64u;
    pass(false);
    la_status_t s;
    la_run_status(&run, &s);
    CHECK_EQ(s.count, 64u);
    CHECK(s.fired);
    CHECK_EQ(s.trig_event, 0u);
    CHECK(line("la"));
    CHECK_STR_EQ(last(), "la running mode=raw pins=13,14 samples=64 "
                         "dur_us=0 trig=0");
    raw_head = 200u;
    pass(false);
    CHECK_EQ(run.end, LA_END_FULL);
    la_run_status(&run, &s);
    CHECK_EQ(s.bytes, 100u);
    uint8_t got[100];
    CHECK_EQ(la_run_read(&run, 0u, got, sizeof(got)), 100u);
    CHECK_EQ(got[99], 99u);
    /* A stop part-way keeps what the engine wrote. */
    CHECK(line("la arm 13 raw rate=1000000 trig=none"));
    raw_head = 7u;
    CHECK(line("la stop"));
    la_run_status(&run, &s);
    CHECK_EQ(s.count, 7u);
    CHECK_EQ(s.bytes, 3u);
}

TEST_CASE(the_node_reads_its_running_ring_and_takes_no_pin)
{
    reset(&la_board_rsn, &k_ring_ops);
    for (unsigned g = 16u; g <= 33u; g++) {
        pad[g].iso = false;   /* the pass-through's pads */
    }
    ring_live = true;
    /* The pass-through ran before: its newest state is GPIO 17 high. */
    push(0x0u, 400u);
    push(0x2u, 500u);
    now = 900u;
    CHECK(line("la arm 17 trig=none pre=0%"));
    CHECK_STR_EQ(last(), "la armed mode=edge pins=17 span=16-33 buf=32768B "
                         "max_events=4096 res=1us trig=none pre=0% "
                         "pull=none timeout=10000ms");
    CHECK_EQ(hold_mask, 0u);
    CHECK_EQ(pad[17].writes, 0u);
    push(0x0u, 950u);
    pass(false);
    CHECK(line("la stop"));
    pass(false);
    la_status_t s;
    la_run_status(&run, &s);
    CHECK_EQ(s.count, 2u);
    CHECK_EQ(s.state_bytes, 4u);
    CHECK_EQ(s.bytes, 16u);
    uint8_t got[16];
    CHECK_EQ(la_run_read(&run, 0u, got, sizeof(got)), 16u);
    CHECK_EQ(got[0], (uint8_t)900u);       /* event 0 at the arming */
    CHECK_EQ(got[1], (uint8_t)(900u >> 8));
    CHECK_EQ(got[8], 0x2u);                 /* its state, the newest */
    CHECK_EQ(got[12], 0x0u);
    /* Raw mode needs a program the node has not. */
    CHECK(line("la arm 17 raw rate=1000000"));
    CHECK_STR_EQ(last(), "err la: raw mode needs a PIO program, this board "
                         "captures edges");
    /* No pass-through capture: the engine says so. */
    start_res = LA_START_NO_RING;
    CHECK(line("la arm 17"));
    CHECK_STR_EQ(last(), "err la: the pass-through capture does not run");
}

TEST_CASE(la_pins_lists_the_board_at_the_console_s_pace)
{
    reset(&la_board_rbmod, &k_pio_ops);
    pad[13].held = true;
    pad[13].iso = false;
    pad[2].held = true;
    pad[2].ie = false;
    busy = 1ull << 18;
    room_left = 50u;
    CHECK(line("la pins"));
    pass(false);
    CHECK_EQ(nlines, 0u);
    room_left = 100000u;
    for (int i = 0; i < 10; i++) {
        pass(false);
    }
    /* GPIO 0 to 29 less 23 to 25 not on the board. */
    CHECK_EQ(nlines, 27u);
    CHECK_STR_EQ(lines[0], "la pin 0 free");
    CHECK_STR_EQ(lines[2], "la pin 2 blind the bench");
    CHECK_STR_EQ(lines[8], "la pin 8 reserved CAN SPI");
    CHECK_STR_EQ(lines[13], "la pin 13 held PROG port");
    CHECK_STR_EQ(lines[16], "la pin 16 reserved sensor bus");
    CHECK_STR_EQ(lines[18], "la pin 18 busy the bench");
    CHECK_STR_EQ(lines[20], "la pin 20 reserved no connector");
    CHECK_STR_EQ(lines[23], "la pin 26 adc");
}

TEST_CASE(la_dump_shows_the_stream_32_bytes_a_line)
{
    reset(&small, &k_pio_ops);
    CHECK(line("la dump"));
    CHECK_STR_EQ(last(), "err la: no capture to dump");
    CHECK(line("la arm 13 trig=none timeout=600000"));
    CHECK(line("la dump"));
    CHECK_STR_EQ(last(), "err la: a capture runs");
    for (uint32_t i = 0u; i < 20u; i++) {
        push(i & 1u, 0x01020304u + i);
        if ((i % 8u) == 7u) {
            pass(false);
        }
    }
    pass(false);
    pass(false);
    nlines = 0u;
    CHECK(line("la dump 0 70"));
    room_left = 150u;
    pass(false);
    CHECK_EQ(nlines, 1u);
    CHECK_STR_EQ(lines[0], "la dump 000000 04030201050302010603020107030201"
                           "0803020109030201"
                           "0A0302010B030201");
    room_left = 100000u;
    pass(false);
    CHECK_EQ(nlines, 4u);
    CHECK_STR_EQ(lines[2], "la dump 000040 140302011503");
    CHECK_STR_EQ(lines[3], "la dump end bytes=70");
    nlines = 0u;
    CHECK(line("la dump 96 100"));
    pass(false);
    CHECK_STR_EQ(lines[0], "la dump 000060 00010001");
    CHECK_STR_EQ(lines[1], "la dump end bytes=100");
    CHECK(line("la dump 5"));
    CHECK_STR_EQ(last(), "err usage: la dump [<first> <count>]");
    CHECK(line("la clear"));
    CHECK_STR_EQ(last(), "la cleared");
    CHECK(line("la"));
    CHECK_STR_EQ(last(), "la idle");
    CHECK_EQ(la_run_read(&run, 0u, (uint8_t[4]){ 0 }, 4u), 0u);
    CHECK(line("la arm 13"));
    CHECK(line("la clear"));
    CHECK_STR_EQ(last(), "err la: a capture runs");
}

TEST_CASE(a_smaller_buffer_sets_the_capacities)
{
    reset(&la_board_rbmod, &k_pio_ops);
    /* An image that gives 1,000B of the table's 98,304. */
    la_run_init(&run, &la_board_rbmod, &k_pio_ops, &run, buf, 1000u);
    CHECK(line("la arm 13"));
    CHECK(strstr(last(), "buf=1000B max_events=200 ") != NULL);
    CHECK(line("la stop"));
    CHECK(line("la arm 13 raw rate=25000000 trig=none"));
    CHECK(strstr(last(), "buf=1000B max_samples=2000 rate=25000000Hz")
          != NULL);
    /* A larger buffer keeps the table's. */
    CHECK(line("la stop"));
    la_run_init(&run, &small, &k_pio_ops, &run, buf, sizeof(buf));
    CHECK(line("la arm 13"));
    CHECK(strstr(last(), "buf=100B max_events=20 ") != NULL);
}

TEST_CASE(the_arm_parse_takes_each_option)
{
    char *tok[8];
    char a[] = "13,14";
    char b[] = "raw";
    char c[] = "rate=0x100";
    char d[] = "pre=25";
    char e[] = "pull=up";
    char f[] = "timeout=600000";
    char g[] = "trig=uart:14:9600:00ff";
    la_req_t q;
    char why[64];
    tok[0] = a;
    tok[1] = b;
    tok[2] = c;
    tok[3] = d;
    tok[4] = e;
    tok[5] = f;
    tok[6] = g;
    CHECK(la_con_parse_arm(tok, 7u, &q, why, sizeof(why)));
    CHECK_EQ(q.pin_count, 2u);
    CHECK_EQ(q.pins[1], 14u);
    CHECK_EQ(q.mode, LA_MODE_RAW);
    CHECK_EQ(q.rate_hz, 256u);
    CHECK_EQ(q.pre_pct, 25u);
    CHECK_EQ(q.pull, LA_PULL_UP);
    CHECK_EQ(q.timeout_ms, 600000u);
    CHECK_EQ(q.trig.kind, LA_TRIG_UART);
    CHECK_EQ(q.trig.gpio, 14u);
    CHECK_EQ(q.trig.baud, 9600u);
    CHECK_EQ(q.trig.len, 2u);
    CHECK_EQ(q.trig.pattern[1], 0xFFu);
    char h[] = "rate=4294967296";
    tok[1] = h;
    CHECK(!la_con_parse_arm(tok, 2u, &q, why, sizeof(why)));
    CHECK_STR_EQ(why, "bad rate 4294967296");
    CHECK(!la_con_parse_arm(tok, 0u, &q, why, sizeof(why)));
}

int main(void)
{
    RUN(the_crc_is_ieee_802_3);
    RUN(every_refusal_leaves_the_pads_and_the_engine_alone);
    RUN(an_engine_refusal_gives_the_taken_pins_back);
    RUN(a_free_pin_is_taken_and_returns_as_found);
    RUN(a_held_pin_is_watched_and_never_written);
    RUN(a_taken_pin_found_driving_ends_the_capture_and_stays);
    RUN(an_arm_request_ends_a_capture_in_each_state);
    RUN(stop_and_failsafe_leave_the_capture_running);
    RUN(an_edge_capture_fills_its_buffer_and_reads_back);
    RUN(a_lap_of_the_ring_is_counted_and_the_copy_goes_on);
    RUN(an_event_at_the_engine_s_start_is_not_before_the_origin);
    RUN(the_first_edge_trigger_names_a_selected_pin_s_change);
    RUN(a_uart_trigger_keeps_its_share_before_in_a_ring);
    RUN(a_lap_drops_the_uart_byte_in_progress);
    RUN(a_reported_stall_drops_the_uart_byte_in_progress);
    RUN(a_stall_before_the_end_reaches_the_trigger);
    RUN(a_trigger_fired_in_a_copy_that_lapped_is_taken_back);
    RUN(the_timeout_ends_a_capture_and_keeps_its_data);
    RUN(raw_mode_counts_the_samples_the_engine_wrote);
    RUN(the_node_reads_its_running_ring_and_takes_no_pin);
    RUN(la_pins_lists_the_board_at_the_console_s_pace);
    RUN(la_dump_shows_the_stream_32_bytes_a_line);
    RUN(a_smaller_buffer_sets_the_capacities);
    RUN(the_arm_parse_takes_each_option);
    return test_summary("la_console");
}
