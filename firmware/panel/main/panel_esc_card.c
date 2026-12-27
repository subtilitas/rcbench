/**
 * @file
 * @brief The ESC programmers' files on the card: the logger task runs what
 *        the render loop handed over (esc_card.h, yge_card.h,
 *        panel_card_job.h), and replaces the record of a write of the signal
 *        wire.  The files stand in CARD_ESCW_CONF for the signal wire, in
 *        CARD_YGE_CONF for programming for YGE ESCs.
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_esc_card.h"

#include "openyge_file.h"

/** @brief The hand-over (panel_esc_card.h). */
card_job_t      s_esc_card = { .dir = CARD_ESCW_CONF };
/** @brief The request (panel_esc_card.h). */
esc_card_req_t  s_esc_card_req;
/** @brief The answer (panel_esc_card.h). */
esc_card_done_t s_esc_card_done;

/** @brief The card for esc_card_run(). */
static const servo_store_io_t k_io = {
    .stem = EW_FILE_STEM,
    .tagged = true,
    CARD_JOB_IO(s_esc_card),
    .remove = card_job_remove,
};

/**
 * @brief The record of a write: ESCW.NEW, then the name ESCW.TXT
 *        (card_job_replace()).
 */
static void record_write(void)
{
    s_esc_card_done.op = (uint8_t)ESC_CARD_RECORD;
    s_esc_card_done.id = s_esc_card_req.id;
    s_esc_card_done.count = 0u;
    s_esc_card_done.total = 0u;
    s_esc_card_done.len = 0u;
    s_esc_card_done.name[0] = '\0';
    if (!card_job_mounted(&s_esc_card)) {
        s_esc_card_done.result = (uint8_t)ESC_CARD_DONE_NO_CARD;
        return;
    }
    const bool ok = card_job_replace(&s_esc_card, EW_FILE_STEM ".NEW",
                                     EW_FILE_STEM SERVO_STORE_EXT,
                                     s_esc_card_req.text, s_esc_card_req.len);

    s_esc_card_done.result = (uint8_t)(ok ? ESC_CARD_DONE_OK : ESC_CARD_DONE_WRITE);
}

/**
 * @brief Run the request the render loop handed over (panel_esc_card.h).
 */
void esc_card_serve(void)
{
    if (!card_job_begin(&s_esc_card)) {
        return;
    }
    if (s_esc_card_req.op == (uint8_t)ESC_CARD_RECORD) {
        record_write();
    } else if (esc_card_volume_check(&s_esc_card_req, s_esc_card.mount,
                                     &s_esc_card_done)) {
        esc_card_run(&k_io, &s_esc_card_req, &s_esc_card_done);
    }
    s_esc_card_done.mount = s_esc_card.mount;
    card_job_end(&s_esc_card);
}

bool esc_card_busy(void)
{
    return card_job_busy(&s_esc_card);
}

/* ---------------------------------------------- programming for YGE ESCs */

/** @brief The hand-over (panel_esc_card.h). */
card_job_t      s_yge_card = { .dir = CARD_YGE_CONF };
/** @brief The request (panel_esc_card.h). */
yge_card_req_t  s_yge_card_req;
/** @brief The answer (panel_esc_card.h). */
yge_card_done_t s_yge_card_done;

/** @brief The card for yge_card_run(): BENCH/YGE/CONF, YGE001 to YGE999. */
static const servo_store_io_t k_yge_io = {
    .stem = OY_FILE_STEM,
    .tagged = true,
    CARD_JOB_IO(s_yge_card),
    .remove = card_job_remove,
};

/**
 * @brief Run the request of programming for YGE ESCs the render loop handed
 *        over (panel_esc_card.h).
 */
void yge_card_serve(void)
{
    if (card_job_begin(&s_yge_card)) {
        yge_card_run(&k_yge_io, &s_yge_card_req, &s_yge_card_done);
        card_job_end(&s_yge_card);
    }
}

bool yge_card_busy(void)
{
    return card_job_busy(&s_yge_card);
}
