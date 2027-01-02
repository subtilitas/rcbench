/**
 * @file
 * @brief FORMAT CARD's card task on the host: an fmt_io_t over a card in
 *        memory (fm_fake.h) that runs each request at once or when the test
 *        says so, as panel_fmt.c runs it on the panel's card task, with the
 *        slot, the bench and the format's answer under the test's hand.
 *
 * Used by test_fmt_screen.c, render_fmt.c and the browser simulator.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_FMT_HOST_IO_H
#define RCBENCH_FMT_HOST_IO_H

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "card_fmt.h"
#include "fm_fake.h"
#include "fmt_screen.h"

/** @brief The card task, its card and the bench. */
typedef struct {
    fk_card_t own;           /**< a card of its own                       */
    fk_card_t *card;         /**< the card: own, or another task's         */
    fm_io_t   io;            /**< its functions                           */
    fmt_now_t now;           /**< the slot and the bench as they answer    */
    fmt_now_t slot;          /**< what a look finds in the slot: now's card
                                  from the next count on                  */
    bool      defer;         /**< a request waits for fmth_run()          */
    bool      refuse;        /**< submit() takes none                     */
    card_fmt_req_t *held;    /**< the request that waits                  */
    card_fmt_code_t answer;  /**< how the next format ends                */
    uint32_t  done;          /**< progress() answers these                */
    uint32_t  total;         /**< and these                               */
    unsigned  counts;        /**< counts run                              */
    unsigned  formats;       /**< formats run                             */
    unsigned  cancels;       /**< cancel() calls                          */
    card_fmt_req_t last;     /**< the last format as it was asked         */
    char      work[CARD_FMT_WORK];  /**< the count's room                 */
} fmth_t;

/** @brief card_fmt_count()'s stop: none. @param ctx unused @return false */
static inline bool fmth_go_on(void *ctx)
{
    (void)ctx;
    return false;
}

/** @brief card_fmt_fn: the card emptied, or left as it is where the format
 *         ends early; a failed write leaves it unformatted.
 *  @param req the request @param ctx the fmth_t @return its answer */
static inline card_fmt_code_t fmth_format(card_fmt_req_t *req, void *ctx)
{
    fmth_t *h = ctx;
    ++h->formats;
    if (h->answer == CARD_FMT_WRITE) {
        h->card->in = false;
        h->now.state = h->slot.state = CARD_STATE_NO_FAT;
        h->now.fs_type = h->slot.fs_type = 0u;
    }
    if (h->answer != CARD_FMT_OK) {
        return h->answer;
    }
    const unsigned mount = h->card->mount + 1u;
    fk_free(h->card);
    fk_init(h->card);
    h->card->mount = mount;
    h->now.mount = h->slot.mount = mount;
    h->now.state = h->slot.state = CARD_STATE_MOUNTED;
    h->now.fs_type = h->slot.fs_type = req->fs_type =
        (h->now.sectors >= CARD_FMT_EXFAT_SECTORS) ? 4u : 3u;
    req->sectors = h->now.sectors;
    return CARD_FMT_OK;
}

/** @brief Run the request that waits. @param h the task
 *  @return false with none */
static inline bool fmth_run(fmth_t *h)
{
    card_fmt_req_t *req = h->held;
    if (req == NULL) {
        return false;
    }
    if (req->ask == CARD_FMT_COUNT) {
        ++h->counts;
        const card_fmt_busy_t busy = h->now.busy;
        h->now = h->slot;
        h->now.busy = busy;
        req->key = h->now.key;
        req->mount = h->now.mount;
        h->card->mount = h->now.mount;
        h->card->in = h->now.state == CARD_STATE_MOUNTED;
        if (h->card->in) {
            (void)card_fmt_count(&h->io, req->mount, &req->count, h->work,
                                 sizeof(h->work), fmth_go_on, NULL);
        }
    } else {
        h->last = *req;
        card_fmt_run(&h->io, req, fmth_format, h);
    }
    h->held = NULL;
    return true;
}

/** @brief fmt_io_t submit. @param req the request @param ctx the fmth_t
 *  @return false while one waits or none is taken */
static inline bool fmth_submit(card_fmt_req_t *req, void *ctx)
{
    fmth_t *h = ctx;
    if (h->held != NULL || h->refuse) {
        return false;
    }
    h->held = req;
    if (!h->defer) {
        (void)fmth_run(h);
    }
    return true;
}

/** @brief fmt_io_t idle. @param ctx the fmth_t @return none waits */
static inline bool fmth_idle(void *ctx)
{
    return ((fmth_t *)ctx)->held == NULL;
}

/** @brief fmt_io_t progress. @param done takes it @param total takes it
 *  @param ctx the fmth_t */
static inline void fmth_progress(uint32_t *done, uint32_t *total, void *ctx)
{
    *done = ((fmth_t *)ctx)->done;
    *total = ((fmth_t *)ctx)->total;
}

/** @brief fmt_io_t cancel. @param ctx the fmth_t */
static inline void fmth_cancel(void *ctx) { ++((fmth_t *)ctx)->cancels; }

/** @brief fmt_io_t now. @param out takes it @param ctx the fmth_t */
static inline void fmth_now(fmt_now_t *out, void *ctx)
{
    *out = ((fmth_t *)ctx)->now;
}

/** @brief A 64GB exFAT card named @p name, mounted, on an idle bench.
 *  @param h the task @param name the label @param card the card; NULL for an
 *  empty one of its own @return the screen's io */
static inline fmt_io_t fmth_init(fmth_t *h, const char *name, fk_card_t *card)
{
    memset(h, 0, sizeof(*h));
    h->card = card;
    if (card == NULL) {
        h->card = &h->own;
        fk_init(h->card);
    }
    h->io = fk_io(h->card);
    h->slot = (fmt_now_t){ .state = CARD_STATE_MOUNTED, .key = 0x64u,
                           .mount = h->card->mount, .sectors = 124735488u,
                           .fs_type = 4u };
    (void)snprintf(h->slot.name, sizeof(h->slot.name), "%s", name);
    h->now = h->slot;
    return (fmt_io_t){ .submit = fmth_submit, .idle = fmth_idle,
                       .progress = fmth_progress, .cancel = fmth_cancel,
                       .now = fmth_now, .ctx = h };
}

#endif
