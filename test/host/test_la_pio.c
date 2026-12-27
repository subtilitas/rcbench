/**
 * @file
 * @brief The bench logic analyser's (LA) PIO (programmable input/output)
 *         programs, run on the host (protocols/la/rp2350/la_edge.pio,
 *         la_raw.pio).
 *
 * The programs are assembled here from their source by a small assembler
 * for the instructions they use, and run by a cycle-counting model of one
 * state machine on GPIO 0 to 29: WAIT on the JMP pin, JMP always and on
 * X != Y, MOV between the pins, X, Y, the ISR and null, PUSH noblock and IN
 * from the pins with a right shift and autopush at 32 bits.  The IN pin
 * group is masked to the span's width (the RP2350's SHIFTCTRL.IN_COUNT).
 * The state machine runs once every n system cycles (the clock divider); a
 * pin reaches it two system cycles after it moves (the input synchroniser).
 * A DMA (direct memory access) model drains the RX FIFO (first in, first
 * out): in edge mode one state and, a set number of cycles later, its stamp
 * from a timer; in raw mode each word into a byte buffer, little-endian.
 * The assembled words are held to fixtures/la_edge_words.txt,
 * la_raw4_words.txt and la_raw8_words.txt, which the firmware build holds
 * pioasm's output to: the model runs what the chip runs.
 *
 * Under test:
 *  - edge mode: event 0 is the span at the start, the first change is the
 *    next push, 2 to 3 cycles after the edge, and every change after it is
 *    pushed once; a 2-cycle pulse (13.3ns at 150MHz) is seen at every
 *    phase, a 1-cycle pulse at every second; pins outside the span push
 *    nothing; the level wait holds every push until the trigger's pin is at
 *    the level, and the stream fires la_trig's LEVEL on event 0 and EDGE on
 *    the first change of a selected pin; a FIFO nobody drains keeps its
 *    depth and drops the rest;
 *  - the stamp: an edge's stamp at 1us lies within one tick of the edge
 *    with a DMA path of up to 32 cycles an event and bursts that fill the
 *    FIFO; at 83.3ns (12MHz) a 16-cycle DMA path already puts an isolated
 *    edge's stamp 2 ticks late;
 *  - raw mode: samples packed 4 bits (span of 1 to 4) and 8 bits (5 to 8)
 *    as la_fmt.h reads them, the bits above the span 0; one sample every n
 *    cycles at the divider limits 6 (25MHz) and 65,535; the level wait and
 *    the first-edge wait before sample 0.
 *
 * Not tested here, because the host has no PIO: that the chip's
 * synchroniser, IN_COUNT masking and DMA chaining behave as this model
 * says, and how many cycles the DMA chain takes (station measurement S3).
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "la_cfg.h"
#include "la_fmt.h"
#include "la_trig.h"

/* The sources and fixtures, relative to test/host, where ctest runs the
 * suite. */
#ifndef LA_EDGE_PIO
#define LA_EDGE_PIO   "../../protocols/la/rp2350/la_edge.pio"
#endif
#ifndef LA_RAW_PIO
#define LA_RAW_PIO    "../../protocols/la/rp2350/la_raw.pio"
#endif
#define LA_EDGE_WORDS "fixtures/la_edge_words.txt"
#define LA_RAW4_WORDS "fixtures/la_raw4_words.txt"
#define LA_RAW8_WORDS "fixtures/la_raw8_words.txt"

#define SYNC     2u          /* the input synchroniser, cycles */
#define SYS_HZ   150000000u  /* the system clock */
#define MAX_PROG 32u
#define MAX_LAB  16u

/* ---------------------------------------------------------- the assembler */

typedef struct {
    uint16_t w[MAX_PROG];
    unsigned len;
    unsigned wrap_target;
    unsigned wrap;
    char     lab[MAX_LAB][16];
    unsigned lab_at[MAX_LAB];
    unsigned nlab;
} prog_t;

/* The address of label @p name, or MAX_PROG. */
static unsigned label(const prog_t *p, const char *name)
{
    for (unsigned i = 0; i < p->nlab; ++i) {
        if (!strcmp(p->lab[i], name)) {
            return p->lab_at[i];
        }
    }
    return MAX_PROG;
}

static unsigned mov_code(const char *t, bool *inv)
{
    *inv = false;
    if (t[0] == '~' || t[0] == '!') {
        *inv = true;
        ++t;
    }
    if (!strcmp(t, "pins")) { return 0; }
    if (!strcmp(t, "x")) { return 1; }
    if (!strcmp(t, "y")) { return 2; }
    if (!strcmp(t, "null")) { return 3; }
    if (!strcmp(t, "isr")) { return 6; }
    if (!strcmp(t, "osr")) { return 7; }
    return 99;
}

/* Split @p line at spaces and commas into at most 6 tokens. */
static size_t split(char *line, char *tok[6])
{
    static char none[] = "";
    for (size_t i = 0; i < 6u; ++i) {
        tok[i] = none;
    }
    size_t n = 0;
    for (char *s = strtok(line, " \t,\r\n"); s != NULL && n < 6u;
         s = strtok(NULL, " \t,\r\n")) {
        tok[n++] = s;
    }
    return n;
}

/* One instruction from its tokens; false when the assembler does not
 * know it. */
static bool encode(const prog_t *p, char *t[6], uint16_t *w)
{
    if (!strcmp(t[0], "mov")) {
        bool inv_d, inv_s;
        const unsigned dst = mov_code(t[1], &inv_d);
        const unsigned src = mov_code(t[2], &inv_s);
        if (dst > 7u || src > 7u || inv_d) {
            return false;
        }
        *w = (uint16_t)(0xA000u | (dst << 5) | (inv_s ? 0x08u : 0u) | src);
        return true;
    }
    if (!strcmp(t[0], "jmp")) {
        unsigned cond = 0;
        const char *target = t[1];
        if (!strcmp(t[1], "x!=y")) {
            cond = 5;
            target = t[2];
        }
        const unsigned a = label(p, target);
        if (a >= MAX_PROG) {
            return false;
        }
        *w = (uint16_t)((cond << 5) | a);
        return true;
    }
    if (!strcmp(t[0], "wait")) {
        /* wait <polarity> jmppin: source 3 (RP2350). */
        if (strcmp(t[2], "jmppin") != 0 || (strcmp(t[1], "0") != 0
                                            && strcmp(t[1], "1") != 0)) {
            return false;
        }
        *w = (uint16_t)(0x2000u | (t[1][0] == '1' ? 0x80u : 0u) | 0x60u);
        return true;
    }
    if (!strcmp(t[0], "push")) {
        const bool block = !strcmp(t[1], "block");
        *w = (uint16_t)(0x8000u | (block ? 0x20u : 0u));
        return true;
    }
    if (!strcmp(t[0], "in")) {
        const long n = strtol(t[2], NULL, 10);
        if (strcmp(t[1], "pins") != 0 || n < 1 || n > 32) {
            return false;
        }
        *w = (uint16_t)(0x4000u | ((unsigned)n & 31u));
        return true;
    }
    return false;
}

/* The program @p name of @p path. */
static bool assemble(const char *path, const char *name, prog_t *p)
{
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        return false;
    }
    static char text[64][160];
    size_t lines = 0;
    bool in = false;
    char buf[160];
    while (fgets(buf, sizeof(buf), f) != NULL && lines < 64u) {
        char *c = strchr(buf, ';');
        if (c != NULL) {
            *c = '\0';
        }
        const char *s = buf;
        while (*s == ' ' || *s == '\t') {
            ++s;
        }
        if (!strncmp(s, ".program", 8)) {
            char tmp[160];
            snprintf(tmp, sizeof(tmp), "%s", s + 8);
            char *t[6];
            split(tmp, t);
            in = !strcmp(t[0], name);
            continue;
        }
        if (in && s[0] != '\0' && s[0] != '\n' && s[0] != '\r') {
            snprintf(text[lines++], sizeof(text[0]), "%s", s);
        }
    }
    fclose(f);

    memset(p, 0, sizeof(*p));
    /* Pass 1: labels, addresses and the wrap. */
    unsigned addr = 0;
    for (size_t i = 0; i < lines; ++i) {
        char tmp[160];
        snprintf(tmp, sizeof(tmp), "%s", text[i]);
        char *t[6];
        const size_t n = split(tmp, t);
        size_t k = (n > 0u && !strcmp(t[0], "public")) ? 1u : 0u;
        if (n > k && !strcmp(t[k], ".wrap_target")) {
            p->wrap_target = addr;
            continue;
        }
        if (n > k && !strcmp(t[k], ".wrap")) {
            p->wrap = addr - 1u;
            continue;
        }
        if (n > k && t[k][strlen(t[k]) - 1u] == ':') {
            t[k][strlen(t[k]) - 1u] = '\0';
            if (p->nlab >= MAX_LAB) {
                return false;
            }
            snprintf(p->lab[p->nlab], sizeof(p->lab[0]), "%s", t[k]);
            p->lab_at[p->nlab++] = addr;
            ++k;
        }
        if (n > k) {
            ++addr;
        }
    }
    /* Pass 2: the words. */
    for (size_t i = 0; i < lines; ++i) {
        char tmp[160];
        snprintf(tmp, sizeof(tmp), "%s", text[i]);
        char *t[6];
        const size_t n = split(tmp, t);
        size_t k = (n > 0u && !strcmp(t[0], "public")) ? 1u : 0u;
        if (n > k && t[k][0] == '.') {
            continue;
        }
        if (n > k && t[k][strlen(t[k]) - 1u] == ':') {
            ++k;
        }
        if (n <= k) {
            continue;
        }
        if (p->len >= MAX_PROG || !encode(p, &t[k], &p->w[p->len])) {
            return false;
        }
        ++p->len;
    }
    return p->len > 0u;
}

static bool same_as_fixture(const prog_t *p, const char *path)
{
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        return false;
    }
    unsigned v;
    unsigned n = 0;
    bool ok = true;
    while (fscanf(f, "%x", &v) == 1) {
        if (n >= p->len || p->w[n] != (uint16_t)v) {
            ok = false;
        }
        ++n;
    }
    fclose(f);
    return ok && n == p->len;
}

static prog_t edge_p, raw4_p, raw8_p;

static bool load(void)
{
    return assemble(LA_EDGE_PIO, "la_edge", &edge_p)
           && assemble(LA_RAW_PIO, "la_raw4", &raw4_p)
           && assemble(LA_RAW_PIO, "la_raw8", &raw8_p);
}

/* ------------------------------------------------------------- the model */

typedef struct {
    const prog_t *p;
    unsigned pc;
    uint32_t x, y, isr;
    unsigned isr_n;           /* bits shifted into the ISR */
    uint64_t x_cyc, isr_cyc;  /* the cycle the pins in X, the ISR were read */
    unsigned in_base;         /* IN_BASE, a GPIO */
    unsigned in_count;        /* IN_COUNT: the span's width */
    unsigned jmp_pin;         /* the JMP pin, a GPIO */
} sm_t;

typedef enum { ST_NONE, ST_PUSH, ST_STALL } step_t;

/* The IN pin group as the state machine reads it: masked to IN_COUNT. */
static uint32_t in_pins(const sm_t *s, uint32_t seen)
{
    const uint32_t m = s->in_count >= 32u ? 0xFFFFFFFFu
                                          : ((1u << s->in_count) - 1u);
    return (seen >> s->in_base) & m;
}

/* One instruction at a state machine cycle; @p seen the pins as the
 * synchroniser gives them, @p fifo_full whether the RX FIFO is full.  A
 * push hands its word and the cycle of its pins out. */
static step_t step(sm_t *s, uint32_t seen, uint64_t cyc, bool fifo_full,
                   uint32_t *word, uint64_t *word_cyc, unsigned *rxstall)
{
    const uint16_t w = s->p->w[s->pc];
    unsigned next = (s->pc == s->p->wrap) ? s->p->wrap_target : s->pc + 1u;
    step_t r = ST_NONE;
    switch (w >> 13) {
    case 0: {                                           /* JMP */
        const unsigned cond = (w >> 5) & 7u;
        if (cond == 0u || (cond == 5u && s->x != s->y)) {
            next = w & 31u;
        }
        break;
    }
    case 1: {                                           /* WAIT jmppin */
        const unsigned pol = (w >> 7) & 1u;
        if (((seen >> s->jmp_pin) & 1u) != pol) {
            return ST_STALL;                            /* pc stays */
        }
        break;
    }
    case 2: {                                           /* IN pins, n */
        const unsigned n = (w & 31u) == 0u ? 32u : (w & 31u);
        if (s->isr_n + n > 32u) {
            return ST_STALL;    /* a full ISR that autopush cannot empty */
        }
        const uint32_t m = n >= 32u ? 0xFFFFFFFFu : ((1u << n) - 1u);
        const uint32_t v = in_pins(s, seen) & m;
        s->isr = (n >= 32u) ? v : ((s->isr >> n) | (v << (32u - n)));
        if (s->isr_n == 0u) {
            s->isr_cyc = cyc;
        }
        s->isr_n += n;
        if (s->isr_n >= 32u) {                          /* autopush */
            if (fifo_full) {
                s->isr_n -= n;  /* the IN stalls with the ISR as it was */
                s->isr = (n >= 32u) ? 0u : (s->isr << n);
                return ST_STALL;
            }
            *word = s->isr;
            *word_cyc = s->isr_cyc;
            s->isr = 0u;
            s->isr_n = 0u;
            r = ST_PUSH;
        }
        break;
    }
    case 4:                                             /* PUSH noblock */
        if (fifo_full) {
            ++*rxstall;
        } else {
            *word = s->isr;
            *word_cyc = s->isr_cyc;
            r = ST_PUSH;
        }
        s->isr = 0u;
        s->isr_n = 0u;
        break;
    case 5: {                                           /* MOV */
        const unsigned dst = (w >> 5) & 7u;
        const unsigned src = w & 7u;
        uint32_t v = (src == 0u) ? in_pins(s, seen) : (src == 1u) ? s->x
                     : (src == 2u) ? s->y : (src == 6u) ? s->isr : 0u;
        uint64_t vc = (src == 0u) ? cyc : (src == 1u) ? s->x_cyc : s->isr_cyc;
        if ((w & 0x18u) == 0x08u) {
            v = ~v;
        }
        if (dst == 1u) {
            s->x = v;
            s->x_cyc = vc;
        } else if (dst == 2u) {
            s->y = v;
        } else if (dst == 6u) {
            s->isr = v;
            s->isr_cyc = vc;
            s->isr_n = 0u;      /* a MOV to the ISR clears its count */
        }
        break;
    }
    default:
        break;
    }
    s->pc = next;
    return r;
}

/* Input edges: at cycle t, the GPIOs in bits set to level. */
typedef struct { uint64_t t; uint32_t bits; bool high; } edge_t;

#define MAX_EDGES 20000u
static edge_t edges[MAX_EDGES];
static size_t nedges;

static void edge(uint64_t t, uint32_t bits, bool high)
{
    if (nedges < MAX_EDGES) {
        edges[nedges].t = t;
        edges[nedges].bits = bits;
        edges[nedges].high = high;
        ++nedges;
    }
}

/* A pulse on GPIO @p g from cycle @p t, @p len cycles, from a low line. */
static void pulse(uint64_t t, unsigned g, uint64_t len)
{
    edge(t, 1u << g, true);
    edge(t + len, 1u << g, false);
}

static int cmp_edge(const void *a, const void *b)
{
    const edge_t *x = a;
    const edge_t *y = b;
    return (x->t > y->t) - (x->t < y->t);
}

/* The GPIO levels from cycle @p t on; the edges sorted. */
static uint32_t levels_at(uint32_t start, uint64_t t)
{
    uint32_t v = start;
    for (size_t i = 0; i < nedges && edges[i].t <= t; ++i) {
        v = edges[i].high ? (v | edges[i].bits) : (v & ~edges[i].bits);
    }
    return v;
}

typedef struct {
    const prog_t *p;
    const char   *entry;      /* the public label the machine starts at */
    unsigned      in_base;
    unsigned      in_count;
    unsigned      jmp_pin;
    uint32_t      div;        /* the clock divider, 1 to 65,535 */
    unsigned      fifo;       /* RX FIFO depth: 4, or 8 joined */
    unsigned      dma_lat;    /* cycles a DMA event takes; 0 never */
    uint32_t      stamp_hz;   /* edge: the stamp clock */
    uint32_t      start;      /* the GPIO levels at the start */
    bool          raw;        /* drain words into the raw buffer */
} run_t;

/* What a run records. */
#define MAX_EV 20000u
static uint32_t ev_state[MAX_EV];
static uint32_t ev_stamp[MAX_EV];
static uint64_t ev_cyc[MAX_EV];        /* the cycle the pins were read */
static uint64_t ev_stamp_cyc[MAX_EV];  /* the cycle the stamp was read */
static size_t   nev;
static unsigned rxstall;

#define RAW_BYTES 4096u
static uint8_t  raw_buf[RAW_BYTES];
static size_t   raw_len;
static uint64_t samp_cyc[RAW_BYTES * 2u];
static size_t   nsamp;

static uint32_t stamp_of(uint64_t cyc, uint32_t hz)
{
    return (uint32_t)(cyc * hz / SYS_HZ);
}

static void run(uint64_t cycles, const run_t *rc)
{
    qsort(edges, nedges, sizeof(edges[0]), cmp_edge);
    nev = 0;
    rxstall = 0;
    raw_len = 0;
    nsamp = 0;
    memset(raw_buf, 0, sizeof(raw_buf));

    sm_t s;
    memset(&s, 0, sizeof(s));
    s.p = rc->p;
    s.pc = label(rc->p, rc->entry);
    s.in_base = rc->in_base;
    s.in_count = rc->in_count;
    s.jmp_pin = rc->jmp_pin;
    uint32_t in = rc->start;
    uint32_t hist[SYNC + 1u];
    for (unsigned i = 0; i <= SYNC; ++i) {
        hist[i] = in;
    }
    uint32_t fifo[8];
    uint64_t fifo_cyc[8];
    unsigned nf = 0;
    uint64_t dma_free = 0;
    size_t ei = 0;
    for (uint64_t cyc = 0; cyc < cycles; ++cyc) {
        while (ei < nedges && edges[ei].t <= cyc) {
            in = edges[ei].high ? (in | edges[ei].bits)
                                : (in & ~edges[ei].bits);
            ++ei;
        }
        for (unsigned i = 0; i < SYNC; ++i) {
            hist[i] = hist[i + 1u];
        }
        hist[SYNC] = in;
        const uint32_t seen = hist[0];
        if (cyc % rc->div == 0u) {
            const unsigned pc = s.pc;
            uint32_t w = 0u;
            uint64_t wc = 0u;
            const step_t r = step(&s, seen, cyc, nf >= rc->fifo, &w, &wc,
                                  &rxstall);
            if (r == ST_PUSH) {
                fifo[nf] = w;
                fifo_cyc[nf] = wc;
                ++nf;
            }
            /* Every sample of the raw programs: the IN's cycle. */
            if (r != ST_STALL && (rc->p->w[pc] >> 13) == 2u
                && nsamp < RAW_BYTES * 2u) {
                samp_cyc[nsamp++] = cyc;
            }
        }
        if (nf == 0u) {
            continue;
        }
        if (rc->raw) {
            /* One channel, the words in order, little-endian. */
            for (unsigned b = 0; b < 4u && raw_len < RAW_BYTES; ++b) {
                raw_buf[raw_len++] = (uint8_t)(fifo[0] >> (8u * b));
            }
            memmove(&fifo[0], &fifo[1], (nf - 1u) * sizeof(fifo[0]));
            memmove(&fifo_cyc[0], &fifo_cyc[1], (nf - 1u) * sizeof(fifo_cyc[0]));
            --nf;
        } else if (rc->dma_lat != 0u && cyc >= dma_free) {
            /* The state now; the chained channel reads the stamp dma_lat
             * cycles on. */
            if (nev < MAX_EV) {
                ev_state[nev] = fifo[0];
                ev_cyc[nev] = fifo_cyc[0];
                ev_stamp_cyc[nev] = cyc + rc->dma_lat;
                ev_stamp[nev] = stamp_of(cyc + rc->dma_lat, rc->stamp_hz);
                ++nev;
            }
            memmove(&fifo[0], &fifo[1], (nf - 1u) * sizeof(fifo[0]));
            memmove(&fifo_cyc[0], &fifo_cyc[1], (nf - 1u) * sizeof(fifo_cyc[0]));
            --nf;
            dma_free = cyc + rc->dma_lat;
        }
    }
    /* A FIFO nobody drained: what it holds counts as kept. */
    if (!rc->raw && rc->dma_lat == 0u) {
        for (unsigned i = 0; i < nf && nev < MAX_EV; ++i) {
            ev_state[nev] = fifo[i];
            ev_cyc[nev] = fifo_cyc[i];
            ++nev;
        }
    }
}

static uint64_t rng = 0x9E3779B97F4A7C15ull;
static uint32_t rnd(void)
{
    rng ^= rng << 13;
    rng ^= rng >> 7;
    rng ^= rng << 17;
    return (uint32_t)(rng >> 16);
}

/* An edge run on GPIO @p base, @p width wide, from @p entry, 1us stamps. */
static run_t edge_run(unsigned base, unsigned width, const char *entry)
{
    const run_t rc = { &edge_p, entry, base, width, base, 1u, 4u, 4u,
                       la_board_module.stamp_hz, 0u, false };
    return rc;
}

/* ------------------------------------------------------------------ cases */

TEST_CASE(the_programs_assemble_to_the_words_pioasm_gives)
{
    CHECK(load());
    CHECK(same_as_fixture(&edge_p, LA_EDGE_WORDS));
    CHECK(same_as_fixture(&raw4_p, LA_RAW4_WORDS));
    CHECK(same_as_fixture(&raw8_p, LA_RAW8_WORDS));
    CHECK_EQ(edge_p.len, 9u);
    CHECK_EQ(label(&edge_p, "high"), 0u);
    CHECK_EQ(label(&edge_p, "low"), 2u);
    CHECK_EQ(label(&edge_p, "start"), 3u);
    CHECK_EQ(label(&edge_p, "sample"), 7u);
    CHECK_EQ(edge_p.wrap_target, 7u);
    CHECK_EQ(edge_p.wrap, 8u);
    const prog_t *raw[2] = { &raw4_p, &raw8_p };
    for (unsigned i = 0; i < 2u; ++i) {
        CHECK_EQ(raw[i]->len, 8u);
        CHECK_EQ(label(raw[i], "high"), 0u);
        CHECK_EQ(label(raw[i], "edge"), 2u);
        CHECK_EQ(label(raw[i], "low"), 6u);
        CHECK_EQ(label(raw[i], "start"), 7u);
        CHECK_EQ(raw[i]->wrap_target, 7u);
        CHECK_EQ(raw[i]->wrap, 7u);
    }
}

TEST_CASE(event_0_is_the_start_and_the_first_change_the_next_push)
{
    CHECK(load());
    /* The carrier's J1 span GPIO 13 to 15; 13 and 15 high at the start,
     * 14 rises at cycle 1,000 and nothing moves before. */
    nedges = 0;
    edge(1000u, 1u << 14, true);
    run_t rc = edge_run(13u, 3u, "start");
    rc.start = (1u << 13) | (1u << 15);
    run(1200u, &rc);
    CHECK_EQ(nev, 2u);
    CHECK_EQ(ev_state[0], 0x5u);
    CHECK_EQ(ev_cyc[0], 0u);
    CHECK_EQ(ev_stamp[0], 0u);
    CHECK_EQ(ev_state[1], 0x7u);
    CHECK(ev_cyc[1] >= 1000u + SYNC && ev_cyc[1] <= 1000u + SYNC + 1u);
    CHECK_EQ(ev_stamp[1], (1000u + 2u * SYNC + 4u) / 150u);
}

TEST_CASE(every_change_is_pushed_once_within_3_cycles)
{
    CHECK(load());
    nedges = 0;
    uint64_t t = 100;
    uint32_t lvl = 1u << 14;
    static uint32_t expect[3001];
    static uint64_t at[3001];
    expect[0] = (lvl >> 13) & 7u;
    at[0] = 0;
    /* Edges 6 cycles apart or more: the 5-cycle push path and the
     * synchroniser's phase between them. */
    for (unsigned i = 1; i <= 3000u; ++i) {
        const unsigned g = 13u + rnd() % 3u;
        const bool high = (lvl & (1u << g)) == 0u;
        lvl ^= 1u << g;
        edge(t, 1u << g, high);
        expect[i] = (lvl >> 13) & 7u;
        at[i] = t;
        t += 6u + rnd() % 40u;
    }
    run_t rc = edge_run(13u, 3u, "start");
    rc.start = 1u << 14;
    run(t + 50u, &rc);
    CHECK_EQ(nev, 3001u);
    CHECK_EQ(rxstall, 0u);
    size_t bad = 0;
    for (size_t i = 0; i < nev && i <= 3000u; ++i) {
        if (ev_state[i] != expect[i]
            || (i > 0u && (ev_cyc[i] < at[i] + SYNC
                           || ev_cyc[i] > at[i] + SYNC + 1u))
            || (i > 0u && ev_state[i] == ev_state[i - 1u])) {
            if (bad++ < 3u) {
                T_FAIL("event %zu: state %x at %llu, want %x at %llu", i,
                       ev_state[i], (unsigned long long)ev_cyc[i],
                       expect[i], (unsigned long long)at[i]);
            }
        }
    }
    CHECK_EQ(bad, 0u);
}

TEST_CASE(a_2_cycle_pulse_is_seen_at_every_phase_a_1_cycle_at_every_second)
{
    CHECK(load());
    unsigned seen1 = 0;
    for (unsigned ph = 0; ph < 8u; ++ph) {
        /* 13.3ns at 150MHz: 2 cycles. */
        nedges = 0;
        pulse(500u + ph, 14u, 2u);
        run_t rc = edge_run(13u, 3u, "start");
        run(700u, &rc);
        CHECK_EQ(nev, 3u);
        CHECK_EQ(ev_state[1], 0x2u);
        CHECK_EQ(ev_state[2], 0x0u);
        /* 6.7ns: 1 cycle. */
        nedges = 0;
        pulse(500u + ph, 14u, 1u);
        run(700u, &rc);
        CHECK(nev == 1u || nev == 3u);
        seen1 += nev == 3u ? 1u : 0u;
    }
    CHECK_EQ(seen1, 4u);
}

TEST_CASE(pins_outside_the_span_push_nothing)
{
    CHECK(load());
    nedges = 0;
    /* GPIO 12 below the span and 16 above it toggle; 13 to 15 stay. */
    for (unsigned i = 0; i < 200u; ++i) {
        pulse(100u + 20u * i, 12u, 7u);
        pulse(105u + 20u * i, 16u, 9u);
    }
    run_t rc = edge_run(13u, 3u, "start");
    run(5000u, &rc);
    CHECK_EQ(nev, 1u);
    CHECK_EQ(ev_state[0], 0u);
}

TEST_CASE(the_level_wait_holds_every_push_until_the_pin_is_at_the_level)
{
    CHECK(load());
    /* GPIO 13 toggles from cycle 100 on; 14, the trigger's pin, rises at
     * 1,500. */
    nedges = 0;
    for (unsigned i = 0; i < 40u; ++i) {
        pulse(100u + 50u * i, 13u, 25u);
    }
    edge(1500u, 1u << 14, true);
    run_t rc = edge_run(13u, 3u, "high");
    rc.jmp_pin = 14u;
    run(2200u, &rc);
    CHECK(nev > 1u);
    CHECK(ev_cyc[0] >= 1500u + SYNC + 1u && ev_cyc[0] <= 1500u + SYNC + 2u);
    CHECK((ev_state[0] & 0x2u) != 0u);
    for (size_t i = 1; i < nev; ++i) {
        CHECK((ev_state[i] & 0x2u) != 0u);
    }
    /* The stream fires la_trig's LEVEL on event 0. */
    la_req_t r;
    la_plan_t p;
    la_req_default(&r);
    r.pin_count = 2u;
    r.pins[0] = 13u;
    r.pins[1] = 14u;
    r.trig.kind = LA_TRIG_LEVEL;
    r.trig.gpio = 14u;
    r.trig.level = 1u;
    CHECK_EQ(la_cfg_check(&la_board_rbmod, &r, NULL, &p), LA_OK);
    la_trig_t tr;
    la_trig_init(&tr, &r.trig, &p);
    for (size_t i = 0; i < nev && !tr.fired; ++i) {
        (void)la_trig_event(&tr, ev_state[i], ev_stamp[i]);
    }
    CHECK(tr.fired);
    CHECK_EQ(tr.index, 0u);

    /* `low`: 14 high at the start, falls at 1,500. */
    nedges = 0;
    edge(1500u, 1u << 14, false);
    rc.p = &edge_p;
    rc.entry = "low";
    rc.start = 1u << 14;
    run(1700u, &rc);
    CHECK_EQ(nev, 1u);
    CHECK_EQ(ev_state[0], 0u);
    CHECK(ev_cyc[0] >= 1500u + SYNC + 1u && ev_cyc[0] <= 1500u + SYNC + 2u);

    /* Already at the level: event 0 at once, after the wait and the jump
     * to `start`. */
    nedges = 0;
    rc.entry = "high";
    run(100u, &rc);
    CHECK_EQ(nev, 1u);
    CHECK_EQ(ev_cyc[0], 2u);
    CHECK_EQ(ev_state[0], 0x2u);
}

TEST_CASE(the_stream_fires_edge_on_the_first_change_of_a_selected_pin)
{
    CHECK(load());
    /* 13 and 15 selected; 14 inside the span, unselected, moves first. */
    nedges = 0;
    pulse(300u, 14u, 40u);
    edge(700u, 1u << 15, true);
    run_t rc = edge_run(13u, 3u, "start");
    run(900u, &rc);
    CHECK_EQ(nev, 4u);
    la_req_t r;
    la_plan_t p;
    la_req_default(&r);
    r.pin_count = 2u;
    r.pins[0] = 13u;
    r.pins[1] = 15u;
    CHECK_EQ(la_cfg_check(&la_board_rbmod, &r, NULL, &p), LA_OK);
    CHECK_EQ(p.pre, 0u);
    la_trig_t tr;
    la_trig_init(&tr, &r.trig, &p);
    for (size_t i = 0; i < nev && !tr.fired; ++i) {
        (void)la_trig_event(&tr, ev_state[i], ev_stamp[i]);
    }
    CHECK(tr.fired);
    CHECK_EQ(tr.index, 3u);
    CHECK_EQ(ev_state[3], 0x4u);
}

TEST_CASE(a_fifo_nobody_drains_keeps_its_depth_and_drops_the_rest)
{
    CHECK(load());
    const unsigned depth[2] = { 4u, 8u };
    for (unsigned d = 0; d < 2u; ++d) {
        nedges = 0;
        for (unsigned i = 0; i < 20u; ++i) {
            pulse(100u + 30u * i, 14u, 15u);
        }
        run_t rc = edge_run(13u, 3u, "start");
        rc.fifo = depth[d];
        rc.dma_lat = 0u;
        run(1000u, &rc);
        CHECK_EQ(nev, depth[d]);
        CHECK_EQ(rxstall, 41u - depth[d]);
    }
}

/* Edges in bursts of @p burst, 6 cycles apart, bursts 300 to 600 cycles
 * apart, on GPIO 14; the largest stamp error in ticks and the largest lag
 * in cycles from edge to stamp read. */
static void stamp_error(unsigned dma_lat, uint32_t hz, unsigned burst,
                        uint32_t *err_max, uint64_t *lag_max, bool *order)
{
    nedges = 0;
    uint64_t t = 1000;
    bool high = true;
    static uint64_t at[2000];
    unsigned n = 0;
    while (n + burst < 2000u) {
        for (unsigned k = 0; k < burst; ++k) {
            edge(t, 1u << 14, high);
            high = !high;
            at[++n] = t;
            t += 6u;
        }
        t += 300u + rnd() % 300u;
    }
    run_t rc = edge_run(13u, 3u, "start");
    rc.dma_lat = dma_lat;
    rc.stamp_hz = hz;
    run(t + 1000u, &rc);
    *err_max = 0u;
    *lag_max = 0u;
    *order = nev == (size_t)n + 1u && rxstall == 0u;
    for (size_t i = 1; i < nev && i <= n; ++i) {
        const uint32_t e = ev_stamp[i] - stamp_of(at[i], hz);
        if (e > *err_max) {
            *err_max = e;
        }
        if (ev_stamp_cyc[i] - at[i] > *lag_max) {
            *lag_max = ev_stamp_cyc[i] - at[i];
        }
        if (ev_stamp[i] < ev_stamp[i - 1u]) {
            *order = false;
        }
    }
}

TEST_CASE(a_1us_stamp_lies_within_one_tick_of_its_edge)
{
    CHECK(load());
    const unsigned lat[3] = { 4u, 16u, 32u };
    for (unsigned i = 0; i < 3u; ++i) {
        uint32_t err;
        uint64_t lag;
        bool order;
        /* Bursts of 4: the RX FIFO fills while the DMA serves the first. */
        stamp_error(lat[i], la_board_module.stamp_hz, 4u, &err, &lag, &order);
        CHECK(order);
        CHECK(err <= 1u);
        /* Synchroniser, sample, push path, 3 queued events, the stamp. */
        CHECK(lag <= 2u * SYNC + 4u + 4u * lat[i]);
    }
}

TEST_CASE(an_83ns_stamp_is_2_ticks_late_behind_a_16_cycle_dma_path)
{
    CHECK(load());
    uint32_t err;
    uint64_t lag;
    bool order;
    /* TIMER1 from clk_ref (12MHz) divided by 1: 12.5 cycles a tick.  One
     * edge at a time: 2 to 3 cycles to the sample, 4 to the push, 16 to
     * the stamp. */
    stamp_error(16u, 12000000u, 1u, &err, &lag, &order);
    CHECK(order);
    CHECK_EQ(err, 2u);
    CHECK(lag >= 22u && lag <= 23u);
}

/* A raw run: the plan's span and divider, from @p entry. */
static run_t raw_run(const la_plan_t *p, const char *entry)
{
    const run_t rc = { p->sample_bits == 4u ? &raw4_p : &raw8_p, entry,
                       p->span_base, p->span_width, p->span_base,
                       p->divider, 4u, 1u, 0u, 0u, true };
    return rc;
}

/* A raw plan on board 1 for @p pins at @p rate. */
static la_err_t raw_plan(const uint8_t *pins, uint8_t n, uint32_t rate,
                         la_plan_t *p)
{
    la_req_t r;
    la_req_default(&r);
    r.mode = LA_MODE_RAW;
    r.trig.kind = LA_TRIG_NONE;
    r.pin_count = n;
    memcpy(r.pins, pins, n);
    r.rate_hz = rate;
    return la_cfg_check(&la_board_module, &r, NULL, p);
}

/* Every sample of the last run against the pins @p SYNC cycles before its
 * IN; the samples @p div cycles apart. */
static bool raw_matches(const la_plan_t *p, uint32_t start)
{
    const uint32_t m = (1u << p->span_width) - 1u;
    const size_t samples = raw_len * 8u / p->sample_bits;
    if (samples == 0u || samples > nsamp) {
        return false;
    }
    for (size_t k = 0; k < samples; ++k) {
        const uint8_t got = la_raw_get(raw_buf, p->sample_bits, (uint32_t)k);
        const uint32_t lv = samp_cyc[k] < SYNC
                            ? start : levels_at(start, samp_cyc[k] - SYNC);
        const uint32_t want = (lv >> p->span_base) & m;
        if (got != want) {
            printf("      sample %zu at %llu: %x, want %x\n", k,
                   (unsigned long long)samp_cyc[k], got, want);
            return false;
        }
        if (k > 0u && samp_cyc[k] - samp_cyc[k - 1u] != p->divider) {
            printf("      sample %zu: %llu cycles after the last\n", k,
                   (unsigned long long)(samp_cyc[k] - samp_cyc[k - 1u]));
            return false;
        }
    }
    return true;
}

TEST_CASE(raw_packs_4_bits_a_sample_for_a_span_of_3)
{
    CHECK(load());
    const uint8_t pins[3] = { 13u, 14u, 15u };
    la_plan_t p;
    CHECK_EQ(raw_plan(pins, 3u, 25000000u, &p), LA_OK);
    CHECK_EQ(p.sample_bits, 4u);
    CHECK_EQ(p.divider, 6u);
    nedges = 0;
    /* GPIO 12 to 16 at random; 12 and 16 lie outside the span. */
    for (uint64_t t = 20; t < 12000u; t += 3u + rnd() % 30u) {
        edge(t, 1u << (12u + rnd() % 5u), (rnd() & 1u) != 0u);
    }
    run_t rc = raw_run(&p, "start");
    rc.start = 1u << 16;
    run(12000u, &rc);
    CHECK(raw_len >= 990u);
    CHECK(raw_matches(&p, rc.start));
    /* Bit 3 is above the span: GPIO 16 moved and reads 0. */
    unsigned high3 = 0;
    for (uint32_t k = 0; k < raw_len * 2u; ++k) {
        high3 += (la_raw_get(raw_buf, 4u, k) & 0x8u) != 0u ? 1u : 0u;
    }
    CHECK_EQ(high3, 0u);
    /* Sample 0 in byte 0's low nibble, sample 1 in its high nibble. */
    CHECK_EQ(raw_buf[0] & 0x0Fu, la_raw_get(raw_buf, 4u, 0u));
    CHECK_EQ(raw_buf[0] >> 4, la_raw_get(raw_buf, 4u, 1u));
    CHECK_EQ(samp_cyc[0], 0u);
}

TEST_CASE(raw_packs_8_bits_a_sample_for_a_span_of_7)
{
    CHECK(load());
    /* GPIO 0 and 6 selected: the span 0 to 6. */
    const uint8_t pins[2] = { 0u, 6u };
    la_plan_t p;
    CHECK_EQ(raw_plan(pins, 2u, SYS_HZ / 7u, &p), LA_OK);
    CHECK_EQ(p.sample_bits, 8u);
    CHECK_EQ(p.span_width, 7u);
    CHECK_EQ(p.divider, 7u);
    nedges = 0;
    for (uint64_t t = 20; t < 20000u; t += 2u + rnd() % 20u) {
        edge(t, 1u << (rnd() % 8u), (rnd() & 1u) != 0u);
    }
    run_t rc = raw_run(&p, "start");
    run(20000u, &rc);
    CHECK(raw_len >= 2840u);
    CHECK(raw_matches(&p, 0u));
    unsigned high7 = 0;
    for (size_t k = 0; k < raw_len; ++k) {
        high7 += (raw_buf[k] & 0x80u) != 0u ? 1u : 0u;
    }
    CHECK_EQ(high7, 0u);
}

TEST_CASE(raw_runs_at_the_dividers_6_and_65535)
{
    CHECK(load());
    const uint8_t pins[1] = { 14u };
    la_plan_t p;
    /* 25MHz: one sample every 6 cycles. */
    CHECK_EQ(raw_plan(pins, 1u, 25000000u, &p), LA_OK);
    CHECK_EQ(p.divider, LA_DIV_MIN);
    nedges = 0;
    for (unsigned i = 0; i < 100u; ++i) {
        pulse(10u + 13u * i, 14u, 5u);
    }
    run_t rc = raw_run(&p, "start");
    run(1400u, &rc);
    CHECK(raw_matches(&p, 0u));
    CHECK_EQ(nsamp, 1400u / 6u + 1u);
    /* The lowest rate la_cfg takes at 150MHz, 2,289Hz, is the divider
     * 65,531; the model runs the limit itself, 65,535, the largest whole
     * divider the clock divider's 16-bit integer field holds: one sample
     * every 65,535 cycles, 32 samples. */
    CHECK_EQ(raw_plan(pins, 1u, 2289u, &p), LA_OK);
    CHECK_EQ(p.divider, 65531u);
    p.divider = LA_DIV_MAX;
    nedges = 0;
    for (unsigned i = 0; i < 16u; ++i) {
        pulse(30000u + 131070u * i, 14u, 65535u);
    }
    rc = raw_run(&p, "start");
    run(32u * 65535u, &rc);
    CHECK_EQ(raw_len, 16u);
    CHECK(raw_matches(&p, 0u));
    /* The pulses straddle every second sample. */
    CHECK_EQ(raw_buf[0], 0x10u);
    /* One step past each limit is refused (la_cfg). */
    CHECK_EQ(raw_plan(pins, 1u, 25000001u, &p), LA_E_RATE_HIGH);
    CHECK_EQ(raw_plan(pins, 1u, 2288u, &p), LA_E_RATE_LOW);
}

TEST_CASE(raw_waits_for_the_level_and_for_the_first_edge)
{
    CHECK(load());
    const uint8_t pins[2] = { 13u, 14u };
    la_plan_t p;
    CHECK_EQ(raw_plan(pins, 2u, SYS_HZ / 10u, &p), LA_OK);
    CHECK_EQ(p.divider, 10u);
    /* Level: 14 rises at 2,003; 13 toggles before and after. */
    nedges = 0;
    for (unsigned i = 0; i < 100u; ++i) {
        pulse(50u + 40u * i, 13u, 20u);
    }
    edge(2003u, 1u << 14, true);
    run_t rc = raw_run(&p, "high");
    rc.jmp_pin = 14u;
    run(5000u, &rc);
    CHECK(nsamp > 0u);
    /* The wait sees the pin at the first divided cycle from 2,005, 2,010;
     * the jump to `start` runs at 2,020, the IN at 2,030. */
    CHECK_EQ(samp_cyc[0], 2030u);
    CHECK((la_raw_get(raw_buf, 4u, 0u) & 0x2u) != 0u);
    CHECK(raw_matches(&p, 0u));
    /* `low`: 14 falls at 2,003. */
    nedges = 0;
    edge(2003u, 1u << 14, false);
    rc.entry = "low";
    rc.start = 1u << 14;
    run(3000u, &rc);
    /* `low` falls through to `start`: the IN at 2,020. */
    CHECK_EQ(samp_cyc[0], 2020u);
    CHECK_EQ(la_raw_get(raw_buf, 4u, 0u), 0u);

    /* First edge: 13 and 14 still until 13 rises at 3,001. */
    for (unsigned ph = 0; ph < 30u; ++ph) {
        nedges = 0;
        edge(3001u + ph, 1u << 13, true);
        rc.entry = "edge";
        rc.start = 1u << 14;
        run(4000u, &rc);
        const uint64_t seen = 3001u + ph + SYNC;
        CHECK(nsamp > 0u);
        CHECK(samp_cyc[0] >= seen + 2u * p.divider
              && samp_cyc[0] <= seen + 5u * p.divider);
        CHECK_EQ(la_raw_get(raw_buf, 4u, 0u), 0x3u);
    }
}

int main(void)
{
    RUN(the_programs_assemble_to_the_words_pioasm_gives);
    RUN(event_0_is_the_start_and_the_first_change_the_next_push);
    RUN(every_change_is_pushed_once_within_3_cycles);
    RUN(a_2_cycle_pulse_is_seen_at_every_phase_a_1_cycle_at_every_second);
    RUN(pins_outside_the_span_push_nothing);
    RUN(the_level_wait_holds_every_push_until_the_pin_is_at_the_level);
    RUN(the_stream_fires_edge_on_the_first_change_of_a_selected_pin);
    RUN(a_fifo_nobody_drains_keeps_its_depth_and_drops_the_rest);
    RUN(a_1us_stamp_lies_within_one_tick_of_its_edge);
    RUN(an_83ns_stamp_is_2_ticks_late_behind_a_16_cycle_dma_path);
    RUN(raw_packs_4_bits_a_sample_for_a_span_of_3);
    RUN(raw_packs_8_bits_a_sample_for_a_span_of_7);
    RUN(raw_runs_at_the_dividers_6_and_65535);
    RUN(raw_waits_for_the_level_and_for_the_first_edge);
    return test_summary("la_pio");
}
