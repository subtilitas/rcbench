/**
 * @file
 * @brief A model of the PIO (programmable input/output) state machine of the
 *         receiver line, for test_rxu_pio.c.
 *
 * assemble() reads one program of protocols/rxuart/rp2350/rxu_line.pio with
 * an assembler for the instructions it uses; model_run() steps the program
 * one state machine cycle at a time against the wire the test gives
 * (ext_edge(), ext_byte() in the suite).  The wire is what the state machine
 * reads: an inverted bus is given to it inverted by the pad, so the test
 * gives the idle level high.  The program starts at its public label
 * `sample` when it has one (the edge program rxu_ppm), else at its first
 * instruction; Y starts as all ones, as the firmware leaves it for the edge
 * program.  The pad is one pin: MOV from the pins reads 0 or 1, as with an IN
 * count of 1.  test_rxu_pio.c and test_rxu_ppm_pio.c say what the model
 * covers and what it leaves to the chip.  Include it after greatest.h, once
 * per suite.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RXU_PIO_MODEL_H
#define RXU_PIO_MODEL_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PROG 32u

/* ---------------------------------------------------------- the assembler */

static uint16_t prog[MAX_PROG];
static unsigned prog_len;
static unsigned wrap_target;
static unsigned wrap_at;
static unsigned entry_at;

typedef struct {
    char name[16];
    unsigned addr;
} label_t;

/* A source of IN; -1 when unknown. */
static int in_src(const char *t)
{
    static const char *const names[] = { "pins", "x", "y", "null" };

    for (int i = 0; i < 4; ++i) {
        if (strcmp(t, names[i]) == 0) {
            return i;
        }
    }
    return -1;
}

static int cond_code(const char *t)
{
    if (strcmp(t, "x--") == 0) { return 2; }
    if (strcmp(t, "pin") == 0) { return 6; }
    if (strcmp(t, "x!=y") == 0) { return 5; }
    return -1;
}

/* A register of MOV, as its destination or source field; -1 when unknown. */
static int mov_reg(const char *t, bool dest)
{
    if (strcmp(t, "x") == 0) { return 1; }
    if (strcmp(t, "y") == 0) { return 2; }
    if (dest && strcmp(t, "isr") == 0) { return 6; }
    if (!dest && strcmp(t, "pins") == 0) { return 0; }
    if (!dest && strcmp(t, "null") == 0) { return 3; }
    return -1;
}

/* One instruction; -1 when the assembler does not know it. */
static long encode(char **tok, unsigned n, const label_t *labels,
                   unsigned n_labels)
{
    if (n >= 2u && strcmp(tok[0], "jmp") == 0) {
        const int cond = n == 3u ? cond_code(tok[1]) : 0;

        for (unsigned j = 0; cond >= 0 && j < n_labels; ++j) {
            if (strcmp(labels[j].name, tok[n - 1u]) == 0) {
                return (long)(((unsigned)cond << 5) | labels[j].addr);
            }
        }
        return -1;
    }
    if (n == 3u && strcmp(tok[0], "mov") == 0) {
        const int d = mov_reg(tok[1], true);
        const int r = mov_reg(tok[2], false);

        return d < 0 || r < 0 ? -1 : (long)(0xA000u | ((unsigned)d << 5)
                                            | (unsigned)r);
    }
    if (n == 2u && strcmp(tok[0], "push") == 0
        && strcmp(tok[1], "noblock") == 0) {
        return 0x8000;
    }
    if (n == 4u && strcmp(tok[0], "wait") == 0
        && strcmp(tok[2], "pin") == 0) {
        /* wait <polarity> pin <index>: source 1, the IN pin mapping */
        return (long)(0x2000u | ((unsigned)atoi(tok[1]) << 7) | (1u << 5)
                      | ((unsigned)atoi(tok[3]) & 31u));
    }
    if (n == 3u && strcmp(tok[0], "set") == 0 && strcmp(tok[1], "x") == 0) {
        return (long)(0xE020u | ((unsigned)atoi(tok[2]) & 31u));
    }
    if (n == 3u && strcmp(tok[0], "in") == 0) {
        const int r = in_src(tok[1]);
        const unsigned bits = (unsigned)atoi(tok[2]);

        return r < 0 || bits == 0u || bits > 32u
                   ? -1
                   : (long)(0x4000u | ((unsigned)r << 5) | (bits & 31u));
    }
    return -1;
}

/* Assemble the program called @p name of the .pio file at @p path. */
static bool assemble(const char *path, const char *name)
{
    static char text[64][96];
    label_t labels[16];
    unsigned n_labels = 0;
    unsigned lines = 0;
    unsigned addr = 0;
    bool in_prog = false;
    char buf[200];

    entry_at = 0u;
    FILE *f = fopen(path, "r");

    if (f == NULL) {
        return false;
    }
    while (fgets(buf, sizeof(buf), f) != NULL) {
        char *c = strchr(buf, ';');
        char *s = buf;
        size_t len;

        if (c != NULL) {
            *c = '\0';
        }
        while (*s == ' ' || *s == '\t') {
            ++s;
        }
        len = strlen(s);
        while (len > 0u && strchr(" \t\r\n", s[len - 1u]) != NULL) {
            s[--len] = '\0';
        }
        if (len == 0u) {
            continue;
        }
        if (strncmp(s, ".program", 8) == 0) {
            in_prog = strcmp(s + 9, name) == 0;
            continue;
        }
        if (!in_prog) {
            continue;
        }
        if (strncmp(s, "public ", 7) == 0) {
            s += 7;
            len -= 7u;
            if (strcmp(s, "sample:") == 0) {
                entry_at = addr;
            }
        }
        if (strcmp(s, ".wrap_target") == 0) {
            wrap_target = addr;
        } else if (strcmp(s, ".wrap") == 0) {
            wrap_at = addr - 1u;
        } else if (s[len - 1u] == ':') {
            s[len - 1u] = '\0';
            strcpy(labels[n_labels].name, s);
            labels[n_labels++].addr = addr;
        } else {
            strcpy(text[lines++], s);
            ++addr;
        }
    }
    fclose(f);

    prog_len = 0;
    for (unsigned i = 0; i < lines; ++i) {
        char *tok[6];
        unsigned n = 0;
        unsigned delay = 0;

        for (char *p = strtok(text[i], " \t,"); p != NULL && n < 6u;
             p = strtok(NULL, " \t,")) {
            if (p[0] == '[') {
                delay = (unsigned)atoi(p + 1);
            } else {
                tok[n++] = p;
            }
        }
        const long w = encode(tok, n, labels, n_labels);

        if (w < 0) {
            return false;
        }
        prog[prog_len++] = (uint16_t)((unsigned)w | (delay << 8));
    }
    return prog_len > 0u;
}

/* ------------------------------------------------------------- the model */

#define MAX_EXT 6000u
#define MAX_RX  512u

typedef struct {
    double ns;         /* after cycle 0 */
    bool level;
} ext_t;

typedef struct {
    /* what the test gives */
    uint32_t div256;
    uint32_t sys_hz;
    ext_t ext[MAX_EXT];
    unsigned n_ext;
    bool ext0;              /* the wire before the first change */
    unsigned rx_room;       /* words the receive channel takes */
    /* what the run leaves */
    uint32_t rx[MAX_RX];    /* the words, as the channel writes them */
    uint64_t rx_at[MAX_RX]; /* the cycle each was pushed */
    unsigned n_rx;
    unsigned dropped;       /* words a full receive FIFO did not take */
} model_t;

static bool ext_level(const model_t *m, uint64_t t, unsigned *cursor)
{
    const double ns = (double)t * 1e9 / ((double)m->sys_hz * 256.0);

    while (*cursor < m->n_ext && m->ext[*cursor].ns <= ns) {
        ++*cursor;
    }
    return *cursor == 0u ? m->ext0 : m->ext[*cursor - 1u].level;
}

static void model_run(model_t *m, uint64_t max_cycles)
{
    unsigned cursor = 0;
    uint32_t x = 0;
    uint32_t y = 0xFFFFFFFFu;
    uint32_t isr = 0;
    uint32_t rxf[4];
    unsigned n_rxf = 0;
    unsigned pc = entry_at;
    unsigned delay = 0;

    m->n_rx = 0;
    m->dropped = 0;

    for (uint64_t cyc = 0; cyc < max_cycles; ++cyc) {
        /* The channel: faster than a state machine cycle. */
        while (n_rxf > 0u && m->n_rx < m->rx_room && m->n_rx < MAX_RX) {
            m->rx_at[m->n_rx] = cyc;
            m->rx[m->n_rx++] = rxf[0];
            memmove(&rxf[0], &rxf[1], (n_rxf - 1u) * sizeof(rxf[0]));
            --n_rxf;
        }
        if (delay > 0u) {
            --delay;
            continue;
        }
        {
            const uint16_t w = prog[pc];
            unsigned next = pc == wrap_at ? wrap_target : pc + 1u;
            const unsigned arg = w & 31u;
            const unsigned sel = (w >> 5) & 7u;
            const uint64_t t_now = (uint64_t)cyc * m->div256;
            const uint64_t t_in = t_now > 512u ? t_now - 512u : 0u;
            /* Read 2 system cycles late: the input synchroniser. */
            const bool wire = ext_level(m, t_in, &cursor);
            bool stalled = false;

            switch (w >> 13) {
            case 0: {                                           /* JMP */
                bool take = true;

                if (sel == 2u) {
                    take = x != 0u;
                    --x;
                } else if (sel == 5u) {
                    take = x != y;
                } else if (sel == 6u) {
                    take = wire;
                }
                if (take) {
                    next = arg;
                }
                break;
            }
            case 1:                                             /* WAIT */
                /* polarity bit 7, source PIN (bits 6 to 5 = 1) */
                stalled = wire != (((w >> 7) & 1u) != 0u);
                break;
            case 2: {                                           /* IN */
                const uint32_t v = sel == 0u ? (wire ? 1u : 0u)
                                   : sel == 1u ? x
                                               : 0u;
                const unsigned bits = arg == 0u ? 32u : arg;

                const uint32_t mask = bits == 32u ? 0xFFFFFFFFu
                                                  : ((1u << bits) - 1u);

                isr = bits == 32u ? (v & mask)
                                  : (isr >> bits) | ((v & mask) << (32u - bits));
                break;
            }
            case 5: {                                           /* MOV */
                const unsigned dst = (w >> 5) & 7u;
                const unsigned src = w & 7u;
                const uint32_t v = src == 0u ? (wire ? 1u : 0u)
                                   : src == 1u ? x
                                   : src == 2u ? y
                                               : 0u;

                if (dst == 1u) {
                    x = v;
                } else if (dst == 2u) {
                    y = v;
                } else {
                    isr = v;
                }
                break;
            }
            case 4:                                             /* PUSH */
                if (n_rxf == 4u) {
                    ++m->dropped;
                } else {
                    rxf[n_rxf++] = isr;
                }
                isr = 0;
                break;
            default:                                            /* SET X */
                x = arg;
                break;
            }
            if (!stalled) {
                pc = next;
                delay = (w >> 8) & 31u;
            }
        }
    }
}

#endif /* RXU_PIO_MODEL_H */
