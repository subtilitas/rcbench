/**
 * @file
 * @brief Every receiver bus decoder the panel has, in one place, and the
 *        pick of one by its id.
 *
 * The control task holds one rxbus_set_t.  rx_link_want() is handed the
 * decoder of the bus the screen asks for (rxbus_set_get()); a bus the panel
 * has no decoder for gives NULL.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RXBUS_SET_H
#define RCBENCH_RXBUS_SET_H

#include "rxbus.h"
#include "rxbus_crsf.h"
#include "rxbus_exbus.h"
#include "rxbus_ppm.h"
#include "rxbus_sbus.h"
#include "rxbus_sumd.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The decoders, one object each. */
typedef struct {
    rxbus_sbus_t sbus; /**< S.BUS */
    rxbus_sumd_t sumd; /**< SUMD  */
    rxbus_crsf_t crsf; /**< CRSF  */
    rxbus_exbus_t exbus;      /**< EX Bus at 125000 baud */
    rxbus_exbus_t exbus_fast; /**< EX Bus at 250000 baud */
    rxbus_ppm_t ppm;   /**< PPM sum signal */
} rxbus_set_t;

/**
 * @brief Sets every decoder up, counters cleared.
 * @param set The set.  NULL is ignored.
 */
void rxbus_set_init(rxbus_set_t *set);

/**
 * @brief The decoder of a bus.
 * @param set The set.
 * @param id  The bus.
 * @return Its interface; NULL for a bus the panel has no decoder for
 *         (rxbus_decoded()), for an id past the table and for a NULL set.
 */
rxbus_t *rxbus_set_get(rxbus_set_t *set, rxbus_id_t id);

/**
 * @brief Chooses the S.BUS decoder's scale convention (rxbus_sbus_scale()).
 * @param set   The set.  NULL is ignored.
 * @param scale An sbus_scale_t.
 */
void rxbus_set_sbus_scale(rxbus_set_t *set, unsigned scale);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_RXBUS_SET_H */
