/**
 * @file
 * @brief A model of the PIO (programmable input/output) state machine, the
 *        receive FIFO (first in, first out) and the DMA (direct memory
 *        access) ring of the pulse input, for test_pulse_pio.c.
 *
 * pm_assemble() reads protocols/pulse_in/rp2350/pulse_cap.pio with an
 * assembler for the instructions it uses.  pm_run() steps the words one
 * clock cycle at a time against the edges the test gives (pm_edge()), and
 * can be called again to go on.  The pin is read 2 cycles after it moves, as
 * the input synchroniser delays it.  Include it after greatest.h, once per
 * suite.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef PULSE_PIO_MODEL_H
#define PULSE_PIO_MODEL_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pulse_in.h"

/* ---------------------------------------------------------- the assembler */

#define PM_PROG_MAX 32u

static uint16_t pm_prog[PM_PROG_MAX];
static unsigned pm_len, pm_wrap_target, pm_wrap, pm_high;

typedef struct {
    char name[16];
    unsigned addr;
} pm_label_t;

/* One instruction without its delay; -1 when the assembler does not know it. */
static long pm_encode(char **tok, unsigned n, const pm_label_t *lab,
                      unsigned n_lab)
{
    if (n == 1u && !strcmp(tok[0], "nop")) {
        return 0xA042;
    }
    if (n == 2u && !strcmp(tok[0], "push") && !strcmp(tok[1], "noblock")) {
        return 0x8000;
    }
    if (n == 3u && !strcmp(tok[0], "mov")) {
        if (!strcmp(tok[1], "isr") && !strcmp(tok[2], "x")) {
            return 0xA0C1;
        }
        if (!strcmp(tok[1], "y") && !strcmp(tok[2], "osr")) {
            return 0xA047;
        }
        return -1;
    }
    if (n == 3u && !strcmp(tok[0], "jmp")) {
        const long cond = !strcmp(tok[1], "x--") ? 2
                          : !strcmp(tok[1], "y--") ? 4
                          : !strcmp(tok[1], "pin") ? 6
                                                   : -1;
        for (unsigned i = 0; cond >= 0 && i < n_lab; ++i) {
            if (!strcmp(lab[i].name, tok[2])) {
                return (cond << 5) | (long)lab[i].addr;
            }
        }
    }
    return -1;
}

static bool pm_assemble(const char *path)
{
    static char text[PM_PROG_MAX][80];
    pm_label_t lab[8] = { { "", 0u } };
    unsigned n_lab = 0, lines = 0;
    bool in_prog = false;
    char buf[200];
    FILE *f = fopen(path, "r");

    if (f == NULL) {
        return false;
    }
    while (fgets(buf, sizeof(buf), f) != NULL && lines < PM_PROG_MAX) {
        buf[strcspn(buf, ";\r\n")] = '\0';
        char *s = buf + strspn(buf, " \t");
        size_t len = strlen(s);
        while (len > 0u && s[len - 1u] == ' ') {
            s[--len] = '\0';
        }
        if (!strncmp(s, ".program", 8)) {
            in_prog = true;
        } else if (!in_prog || len == 0u) {
            continue;
        } else if (!strcmp(s, ".wrap_target")) {
            pm_wrap_target = lines;
        } else if (!strcmp(s, ".wrap")) {
            pm_wrap = lines - 1u;
        } else if (s[len - 1u] == ':') {
            s[len - 1u] = '\0';
            if (!strcmp(s, "public high")) {
                pm_high = lines;
            }
            s += !strncmp(s, "public ", 7) ? 7 : 0;
            snprintf(lab[n_lab].name, sizeof(lab[0].name), "%.15s", s);
            lab[n_lab++].addr = lines;
        } else {
            snprintf(text[lines++], sizeof(text[0]), "%.79s", s);
        }
    }
    fclose(f);

    for (pm_len = 0; pm_len < lines; ++pm_len) {
        char *tok[4];
        unsigned n = 0, delay = 0;
        for (char *p = strtok(text[pm_len], " \t,"); p != NULL && n < 4u;
             p = strtok(NULL, " \t,")) {
            if (p[0] == '[') {
                delay = (unsigned)atoi(p + 1);
            } else {
                tok[n++] = p;
            }
        }
        const long w = pm_encode(tok, n, lab, n_lab);
        if (w < 0) {
            return false;
        }
        pm_prog[pm_len] = (uint16_t)((unsigned)w | (delay << 8));
    }
    return pm_len > 0u;
}

/* ------------------------------------------------------------- the model */

#define PM_EDGES 400000u
#define PM_FIFO  8u          /* the receive FIFO with the transmit one's room */
#define PM_SYNC  2u          /* the input synchroniser, cycles */

typedef struct {
    uint64_t at;             /* cycle */
    bool     level;
} pm_edge_t;

static pm_edge_t pm_edges[PM_EDGES];

static struct {
    /* what the test gives */
    unsigned n_edges;
    unsigned dma_lat;        /* cycles from a push to the ring; 0: never */
    /* the machine */
    uint64_t cyc;
    uint32_t x, y, isr, osr;
    unsigned pc, next_edge;
    bool     pin;
    uint32_t fifo[PM_FIFO];
    uint64_t ready[PM_FIFO];
    unsigned n_fifo;
    /* what it leaves */
    uint32_t ring[PULSE_IN_RING_WORDS];
    uint32_t pushed;         /* words in the ring since the start */
    bool     dropped;        /* FDEBUG.RXSTALL */
    uint64_t last_dec;
    uint32_t bad_dec;        /* decrements not 4 cycles after the one before */
} pm;

/* A machine at its entry, as pulse_cap_start() leaves it. */
static void pm_reset(uint32_t hold, bool level, uint32_t x)
{
    memset(&pm, 0, sizeof(pm));
    pm.dma_lat = 12u;
    pm.osr = hold - 1u;
    pm.pin = level;
    pm.x = x;
    pm.pc = pm_high;
}

static void pm_edge(uint64_t at, bool level)
{
    CHECK(pm.n_edges < PM_EDGES);
    if (pm.n_edges < PM_EDGES) {
        pm_edges[pm.n_edges].at = at;
        pm_edges[pm.n_edges++].level = level;
    }
}

static void pm_jump(unsigned cond, unsigned to)
{
    bool take = pm.pin;

    if (cond == 2u) {
        take = pm.x != 0u;
        --pm.x;
        if (pm.last_dec != 0u && pm.cyc - pm.last_dec != 4u) {
            ++pm.bad_dec;
        }
        pm.last_dec = pm.cyc;
    } else if (cond == 4u) {
        take = pm.y != 0u;
        --pm.y;
    }
    if (take) {
        pm.pc = to;
    }
}

/* Go on until cycle @p end. */
static void pm_run(uint64_t end)
{
    while (pm.cyc < end) {
        while (pm.n_fifo > 0u && pm.dma_lat != 0u && pm.ready[0] <= pm.cyc) {
            pm.ring[pm.pushed++ % PULSE_IN_RING_WORDS] = pm.fifo[0];
            --pm.n_fifo;
            memmove(&pm.fifo[0], &pm.fifo[1], pm.n_fifo * sizeof(pm.fifo[0]));
            memmove(&pm.ready[0], &pm.ready[1],
                    pm.n_fifo * sizeof(pm.ready[0]));
        }
        while (pm.next_edge < pm.n_edges
               && pm_edges[pm.next_edge].at + PM_SYNC <= pm.cyc) {
            pm.pin = pm_edges[pm.next_edge++].level;
        }
        const uint16_t w = pm_prog[pm.pc];
        pm.pc = pm.pc == pm_wrap ? pm_wrap_target : pm.pc + 1u;
        switch (w & 0xE0FFu) {
        case 0xA0C1u: pm.isr = pm.x; break;             /* mov isr, x     */
        case 0xA047u: pm.y = pm.osr; break;             /* mov y, osr     */
        case 0xA042u: break;                            /* nop            */
        case 0x8000u:                                   /* push noblock   */
            if (pm.n_fifo == PM_FIFO) {
                pm.dropped = true;
            } else {
                pm.ready[pm.n_fifo] = pm.cyc + pm.dma_lat;
                pm.fifo[pm.n_fifo++] = pm.isr;
            }
            pm.isr = 0u;
            break;
        default: pm_jump((w >> 5) & 7u, w & 31u); break;
        }
        pm.cyc += 1u + ((w >> 8) & 31u);
    }
}

#endif /* PULSE_PIO_MODEL_H */
