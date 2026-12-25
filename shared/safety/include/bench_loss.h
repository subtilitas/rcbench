/**
 * @file
 * @brief How often the panel lost its IOmcu, and how often a new fault came:
 *        counts that a reader on a slower clock compares.
 *
 * The control task polls the IOmcu several times in a frame of the screens. A
 * loss of the link that is over before the next frame leaves no trace in the
 * state the frame copies.  It stands in the count: a reader keeps the count
 * of a moment and finds any other one later.
 *
 * Only what the control task sees is counted.  A fault that comes and goes
 * between two reads of the IOmcu's status page is in no count.
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_BENCH_LOSS_H
#define RCBENCH_BENCH_LOSS_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The counts, and the state they were last stepped with.  Zeroed: no
 *         link yet, nothing lost. */
typedef struct {
    bool     up;     /**< the link at the last step                       */
    uint16_t bits;   /**< the fault bits at the last step                 */
    uint32_t links;  /**< times the link went from up to down             */
    uint32_t faults; /**< steps in which a bit came that did not stand    */
} bench_loss_t;

/**
 * @brief One step: a loss counts once, however long it lasts.
 * @param l      The counts.
 * @param up     Whether the IOmcu answers.
 * @param faults The fault bits as the band shows them; 0 without a link.
 */
void bench_loss_step(bench_loss_t *l, bool up, uint16_t faults);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_BENCH_LOSS_H */
