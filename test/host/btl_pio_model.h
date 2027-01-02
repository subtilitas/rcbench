/**
 * @file
 * @brief A model of the PIO (programmable input/output) state machine of the
 *        telemetry line, for test_btl_pio.c.
 *
 * bm_assemble() reads protocols/btline/rp2350/btline.pio with an assembler
 * for the instructions it uses.  bm_run() steps the words one state machine
 * cycle at a time.  The wire is what the pad drives while it drives, else the
 * level the test gives (bm_edge(), bm_send()); the program sees it 1 cycle
 * late at most, as the input synchroniser delays it.  Levels are the state
 * machine's: 1 is the idle level.  Include it after greatest.h, once.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef BTL_PIO_MODEL_H
#define BTL_PIO_MODEL_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "btl_form.h"

#define BM_PROG_MAX 32u
#define BM_EDGES 4000u
#define BM_PADS 1000u
#define BM_FIFO 4u

static uint16_t bm_prog[BM_PROG_MAX];
static unsigned bm_len, bm_wrap_target, bm_wrap;
static unsigned bm_send_pc, bm_listen_pc, bm_count_pc;

typedef struct {
    char name[16];
    unsigned addr;
} bm_label_t;

static int bm_reg(const char *t)
{
    static const char *const names[] = { "pins", "x", "y", "null", "pindirs" };

    for (int i = 0; i < 5; ++i) {
        if (strcmp(t, names[i]) == 0) {
            return i;
        }
    }
    return -1;
}

/* One instruction without its delay; -1 when the assembler does not know it. */
static long bm_encode(char **tok, unsigned n, const bm_label_t *lab,
                      unsigned n_lab)
{
    if (n == 3u && !strcmp(tok[0], "jmp")) {
        const int cond = !strcmp(tok[1], "x--") ? 2
                         : !strcmp(tok[1], "y--") ? 4
                         : !strcmp(tok[1], "pin") ? 6
                                                  : -1;
        for (unsigned i = 0u; cond >= 0 && i < n_lab; ++i) {
            if (!strcmp(lab[i].name, tok[2])) {
                return (long)(((unsigned)cond << 5) | lab[i].addr);
            }
        }
        return -1;
    }
    if (n == 4u && !strcmp(tok[0], "wait") && !strcmp(tok[2], "pin")) {
        return (long)(0x2020u | ((unsigned)atoi(tok[1]) << 7)
                      | (unsigned)atoi(tok[3]));
    }
    if (n == 3u && bm_reg(tok[1]) >= 0) {
        const unsigned op = !strcmp(tok[0], "out") ? 0x6000u
                            : !strcmp(tok[0], "in") ? 0x4000u
                            : !strcmp(tok[0], "set") ? 0xE000u
                                                     : 0u;
        if (op != 0u) {
            return (long)(op | ((unsigned)bm_reg(tok[1]) << 5)
                          | ((unsigned)atoi(tok[2]) & 31u));
        }
    }
    return -1;
}

static bool bm_assemble(const char *path)
{
    static char text[BM_PROG_MAX][80];
    bm_label_t lab[8] = { 0 };
    unsigned n_lab = 0u, lines = 0u;
    char buf[200];
    FILE *f = fopen(path, "r");

    if (f == NULL) {
        return false;
    }
    while (fgets(buf, sizeof(buf), f) != NULL && lines < BM_PROG_MAX) {
        buf[strcspn(buf, ";\r\n")] = '\0';
        char *s = buf + strspn(buf, " \t");
        size_t len = strlen(s);

        while (len > 0u && s[len - 1u] == ' ') {
            s[--len] = '\0';
        }
        if (len == 0u || !strncmp(s, ".program", 8)) {
            continue;
        }
        if (!strcmp(s, ".wrap_target")) {
            bm_wrap_target = lines;
        } else if (!strcmp(s, ".wrap")) {
            bm_wrap = lines - 1u;
        } else if (s[len - 1u] == ':') {
            s[len - 1u] = '\0';
            s += !strncmp(s, "public ", 7) ? 7 : 0;
            snprintf(lab[n_lab].name, sizeof(lab[0].name), "%.15s", s);
            lab[n_lab++].addr = lines;
        } else {
            snprintf(text[lines++], sizeof(text[0]), "%.79s", s);
        }
    }
    fclose(f);
    for (unsigned i = 0u; i < n_lab; ++i) {
        unsigned *to = !strcmp(lab[i].name, "send") ? &bm_send_pc
                       : !strcmp(lab[i].name, "listen") ? &bm_listen_pc
                       : !strcmp(lab[i].name, "count") ? &bm_count_pc
                                                       : NULL;
        if (to != NULL) {
            *to = lab[i].addr;
        }
    }
    for (bm_len = 0u; bm_len < lines; ++bm_len) {
        char *tok[5];
        unsigned n = 0u, delay = 0u;

        for (char *p = strtok(text[bm_len], " \t,"); p != NULL && n < 5u;
             p = strtok(NULL, " \t,")) {
            if (p[0] == '[') {
                delay = (unsigned)atoi(p + 1);
            } else {
                tok[n++] = p;
            }
        }
        const long w = bm_encode(tok, n, lab, n_lab);

        if (w < 0) {
            return false;
        }
        bm_prog[bm_len] = (uint16_t)((unsigned)w | (delay << 8));
    }
    return bm_len > 0u;
}

/* ------------------------------------------------------------- the model */

typedef struct {
    double at;      /* cycles */
    bool   level;
} bm_edge_t;

typedef struct {
    uint64_t at;
    bool     dir, level;
} bm_pad_t;

static struct {
    /* what the test gives */
    uint32_t  tx[BTL_TX_WORDS];
    unsigned  n_tx;
    bm_edge_t edge[BM_EDGES];
    unsigned  n_edge;
    unsigned  push_bits;
    bool      dma_dead;      /* nothing leaves the receive FIFO */
    /* the machine */
    uint64_t  cyc;
    uint32_t  x, y, isr, osr;
    unsigned  pc, osr_n, isr_n, delay, tx_at, next_edge;
    bool      dir, latch, outside;
    uint32_t  fifo[BM_FIFO];
    unsigned  n_fifo;
    /* what it leaves */
    uint32_t  rx[BTL_RX_MAX];
    uint64_t  rx_at[BTL_RX_MAX];
    unsigned  n_rx;
    bool      stalled;
    bm_pad_t  pad[BM_PADS];
    unsigned  n_pad;
    uint64_t  release;       /* the cycle the pad was let go */
} bm;

/* The machine as the driver starts it. */
static void bm_reset(const btl_form_t *form, unsigned pc)
{
    memset(&bm, 0, sizeof(bm));
    bm.latch = true;
    bm.outside = true;
    bm.osr_n = 32u;
    bm.push_bits = btl_push_bits(form);
    bm.pc = pc;
    bm_prog[bm_count_pc] =
        (uint16_t)((bm_prog[bm_count_pc] & ~31u) | btl_count(form));
}

static void bm_edge(double at, bool level)
{
    CHECK(bm.n_edge < BM_EDGES);
    if (bm.n_edge < BM_EDGES) {
        bm.edge[bm.n_edge].at = at;
        bm.edge[bm.n_edge++].level = level;
    }
}

/* A character of @p bits wire bits, least significant first, from a sender
 * with @p len cycles a bit.  Returns the time behind it. */
static double bm_send(double at, uint32_t ch, unsigned bits, double len)
{
    for (unsigned i = 0u; i < bits; ++i) {
        bm_edge(at + i * len, ((ch >> i) & 1u) != 0u);
    }
    return at + bits * len;
}

static void bm_run(uint64_t end)
{
    for (; bm.cyc < end; ++bm.cyc) {
        while (bm.next_edge < bm.n_edge
               && bm.edge[bm.next_edge].at <= (double)bm.cyc - 1.0) {
            bm.outside = bm.edge[bm.next_edge++].level;
        }
        if (bm.n_fifo > 0u && !bm.dma_dead && bm.n_rx < BTL_RX_MAX) {
            bm.rx_at[bm.n_rx] = bm.cyc;
            bm.rx[bm.n_rx++] = bm.fifo[0];
            --bm.n_fifo;
            memmove(&bm.fifo[0], &bm.fifo[1], bm.n_fifo * sizeof(bm.fifo[0]));
        }
        if (bm.osr_n >= 32u && bm.tx_at < bm.n_tx) {
            bm.osr = bm.tx[bm.tx_at++];
            bm.osr_n = 0u;
        }
        if (bm.delay > 0u) {
            --bm.delay;
            continue;
        }
        const uint16_t w = bm_prog[bm.pc];
        const unsigned sel = (w >> 5) & 7u;
        const unsigned arg = w & 31u;
        const unsigned bits = arg == 0u ? 32u : arg;
        const bool wire = bm.dir ? bm.latch : bm.outside;
        const bool was_dir = bm.dir, was_latch = bm.latch;
        unsigned next = bm.pc == bm_wrap ? bm_wrap_target : bm.pc + 1u;

        switch (w >> 13) {
        case 0: {                                               /* jmp */
            bool take = wire;

            if (sel == 2u) {
                take = bm.x-- != 0u;
            } else if (sel == 4u) {
                take = bm.y-- != 0u;
            }
            next = take ? arg : next;
            break;
        }
        case 1:                                                 /* wait pin */
            if (wire != ((w & 0x80u) != 0u)) {
                continue;
            }
            break;
        case 2:                                                 /* in pins */
            if (bm.isr_n + 1u >= bm.push_bits && bm.n_fifo == BM_FIFO) {
                bm.stalled = true;
                continue;
            }
            bm.isr = (bm.isr >> 1) | ((wire ? 1u : 0u) << 31);
            if (++bm.isr_n >= bm.push_bits) {
                bm.fifo[bm.n_fifo++] = bm.isr;
                bm.isr = 0u;
                bm.isr_n = 0u;
            }
            break;
        case 3:                                                 /* out */
            if (bm.osr_n >= 32u) {
                continue;
            }
            if (sel == 2u) {
                bm.y = bm.osr;
            } else {
                bm.latch = (bm.osr & 1u) != 0u;
            }
            bm.osr = bits == 32u ? 0u : bm.osr >> bits;
            bm.osr_n += bits;
            break;
        default:                                                /* set */
            if (sel == 1u) {
                bm.x = arg;
            } else {
                bm.dir = arg != 0u;
                bm.release = bm.dir ? 0u : bm.cyc;
            }
            break;
        }
        bm.pc = next;
        bm.delay = (w >> 8) & 31u;
        if ((was_dir != bm.dir || was_latch != bm.latch)
            && bm.n_pad < BM_PADS) {
            bm.pad[bm.n_pad].at = bm.cyc;
            bm.pad[bm.n_pad].dir = bm.dir;
            bm.pad[bm.n_pad++].level = bm.latch;
        }
    }
}

/* The pad at a cycle: 1 or 0 driven, -1 let go. */
static int bm_pad_at(uint64_t cyc)
{
    int v = -1;

    for (unsigned i = 0u; i < bm.n_pad && bm.pad[i].at <= cyc; ++i) {
        v = !bm.pad[i].dir ? -1 : bm.pad[i].level ? 1 : 0;
    }
    return v;
}

#endif /* BTL_PIO_MODEL_H */
