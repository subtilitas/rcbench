/**
 * @file
 * @brief The bench logic analyser's (LA) console words: `la`, `la pins`,
 *        `la arm ...`, `la stop`, `la clear`, `la dump [<first> <count>]`.
 *
 * The words parse a tokenised line, call the session (la_run.h) and write
 * one line per fact through la_con_io_t::say.  Refusals start with
 * `err la: ` or `err usage: `.  `la pins` and `la dump` can run to many
 * lines: la_con_pass() writes them a few at a time while the console's
 * output has room (la_con_io_t::room), and writes the session's news, the
 * `la trig` and `la done` lines.
 *
 * Lines:
 *
 * ```
 * la idle
 * la running mode=edge pins=13 events=120 dur_us=345000 trig=wait
 * la armed mode=edge pins=13,14 span=13-14 buf=65536B max_events=13107 res=1us trig=edge pre=0% pull=none timeout=10000ms
 * la trig t=1234567 event=1811
 * la done end=full events=13107 dur_us=2840112 dropped=0 overflow=0 offs=0 crc=0x1C2D3E4F
 * la pin 13 free
 * la pin 7 held SUPPLY
 * la dump 000000 <64 hex digits>
 * la dump end bytes=65535
 * ```
 *
 * Pure C, no SDK (software development kit).  Host-tested in
 * test_la_console.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LA_CON_H
#define RCBENCH_LA_CON_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "la_run.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Bytes of the capture one `la dump` line shows. */
#define LA_CON_DUMP_LINE 32u
/** @brief Room a paced line needs in the console's output, bytes. */
#define LA_CON_LINE_ROOM 100u
/** @brief Paced lines one pass writes, at most. */
#define LA_CON_LINES_PER_PASS 8u

/** @brief The console the words write to. */
typedef struct {
    /** @brief One line, formatted as printf() does; its end is added. */
    void (*say)(void *ctx, const char *fmt, ...)
#if defined(__GNUC__)
        __attribute__((format(printf, 2, 3)))
#endif
        ;
    /** @brief Bytes the output takes now; NULL for no limit. */
    size_t (*room)(void *ctx);
    /** @brief Who holds a pin, for `la pins`; NULL or a NULL answer: "the bench". */
    const char *(*owner)(void *ctx, uint8_t gpio);
    void *ctx; /**< the callbacks' argument */
} la_con_io_t;

/** @brief A listing that runs over passes. */
typedef enum {
    LA_JOB_NONE = 0, /**< none */
    LA_JOB_PINS = 1, /**< `la pins` */
    LA_JOB_DUMP = 2, /**< `la dump` */
} la_job_t;

/** @brief The console words' state. */
typedef struct {
    la_run_t          *run;  /**< the session */
    const la_con_io_t *io;   /**< the console */
    la_job_t           job;  /**< the listing that runs */
    uint32_t           at;   /**< its next pin or byte */
    uint32_t           end;  /**< its end */
} la_con_t;

/**
 * @brief The words on a session and a console.
 *
 * @param c    The words' state.
 * @param run  The session.
 * @param io   The console.
 */
void la_con_init(la_con_t *c, la_run_t *run, const la_con_io_t *io);

/**
 * @brief A tokenised console line.
 *
 * @param c    The words' state.
 * @param tok  The line's tokens.
 * @param n    How many.
 * @return     true when the line starts with `la`.
 */
bool la_con_line(la_con_t *c, char **tok, unsigned n);

/**
 * @brief Once a pass: the session's news and the running listing's next
 *        lines.
 *
 * @param c  The words' state.
 */
void la_con_pass(la_con_t *c);

/**
 * @brief The tokens after `la arm` as a request.
 *
 * @param tok  The tokens from the pin list on.
 * @param n    How many.
 * @param q    The request, out: the console's defaults and the tokens.
 * @param why  What did not parse, out; may be NULL.
 * @param wn   Its size.
 * @return     false when a token did not parse.
 */
bool la_con_parse_arm(char **tok, unsigned n, la_req_t *q, char *why,
                      size_t wn);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_LA_CON_H */
