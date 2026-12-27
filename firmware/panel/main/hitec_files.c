/**
 * @file
 * @brief The Hitec programmer's servo files on the card, in the folder
 *        BENCH/HITEC/CONF (CARD_HITEC_CONF): the logger task's service of the
 *        model's requests (hitec_card_run.h, panel_card_job.h).
 *
 * Hitec is a name or trademark of its owner; it is used here only to say
 * which servos this module works with.
 *
 * SPDX-License-Identifier: MIT
 */
#include "hitec_files.h"

#include "hitec_card_run.h"
#include "hitec_record.h"

/** @brief The hand-over (hitec_files.h). */
card_job_t        s_hitec_card = { .dir = CARD_HITEC_CONF };
/** @brief The request (hitec_files.h). */
hitec_card_req_t  s_hitec_card_req;
/** @brief The answer (hitec_files.h). */
hitec_card_done_t s_hitec_card_done;

/** @brief The card for hitec_card_run(). */
static const servo_store_io_t k_io = {
    .stem = HITEC_CARD_STEM,
    CARD_JOB_IO(s_hitec_card),
};

/**
 * @brief Run the request the render loop handed over (hitec_files.h).
 */
void hitec_card_serve(void)
{
    if (card_job_begin(&s_hitec_card)) {
        hitec_card_run(&k_io, &s_hitec_card_req, &s_hitec_card_done);
        card_job_end(&s_hitec_card);
    }
}

bool hitec_card_busy(void)
{
    return card_job_busy(&s_hitec_record) || card_job_busy(&s_hitec_card);
}
