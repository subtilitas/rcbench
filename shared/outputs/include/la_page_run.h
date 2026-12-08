/**
 * @file
 * @brief The capture source of the LA_CTL and LA_DATA pages (la_page.h) on
 *        the bench logic analyser's session (protocols/la, la_run.h): the
 *        session's figures as the pages report them, its byte stream as
 *        LA_DATA serves it, and the pages' ARM, STOP and CLEAR as the
 *        session's.
 *
 * The LA image (rcbench-iomcu-la) runs it; firmware/iomcu/src/iomcu_la.c
 * hands it the image's session.  Host-tested in test_la_page_run.
 *
 * Mapping:
 * - a session that runs reads LINK_LA_WAIT until its trigger fired, then
 *   LINK_LA_RUN; without a trigger it reads LINK_LA_RUN from the start.  A
 *   trigger the PIO program waits for (raw mode) is not seen by the CPU, so
 *   that capture reads LINK_LA_WAIT until it ends.  A finished session reads LINK_LA_RUN until its CRC-32
 *   covers the stream (la_run.c computes it in slices, a slice a pass),
 *   then LINK_LA_DONE: a fetch never starts on a CRC not yet known;
 * - GEN counts every capture the session starts, from the pages or from the
 *   console: a new start is a new stamp at arming (la_run_t::t0);
 * - la_run_arm()'s refusals: a running capture LINK_LA_REF_RUNNING, the
 *   bank LINK_LA_REF_ARMED, the configuration check LINK_LA_REF_CONFIG with
 *   its la_err_t and GPIO, the engine LINK_LA_REF_NO_ROOM.
 *
 * Pure C, no SDK (software development kit).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LA_PAGE_RUN_H
#define RCBENCH_LA_PAGE_RUN_H

#include <stdbool.h>
#include <stdint.h>

#include "la_page.h"
#include "la_run.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The source on one session. */
typedef struct {
    la_run_t *run;    /**< the session                                  */
    la_src_t  src;    /**< the source the pages call                    */
    uint16_t  gen;    /**< GEN: captures started                        */
    uint32_t  t0;     /**< the arming stamp GEN last counted            */
    bool      seen;   /**< @c t0 holds a capture's stamp                */
} la_page_run_t;

/**
 * @brief The source on @p r.
 *
 * @param a  The adapter.
 * @param r  The session.
 * @return   The source for la_page_init() or la_page_source().
 */
const la_src_t *la_page_run_init(la_page_run_t *a, la_run_t *r);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_LA_PAGE_RUN_H */
