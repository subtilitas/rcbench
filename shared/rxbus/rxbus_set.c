/**
 * @file
 * @brief The receiver bus decoders and the pick of one.  See rxbus_set.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rxbus_set.h"

void rxbus_set_init(rxbus_set_t *set)
{
    if (set == NULL) {
        return;
    }
    (void)rxbus_sbus_init(&set->sbus);
    (void)rxbus_sumd_init(&set->sumd);
    (void)rxbus_crsf_init(&set->crsf);
    (void)rxbus_exbus_init(&set->exbus, RXBUS_EXBUS);
    (void)rxbus_exbus_init(&set->exbus_fast, RXBUS_EXBUS_FAST);
    (void)rxbus_ppm_init(&set->ppm);
}

rxbus_t *rxbus_set_get(rxbus_set_t *set, rxbus_id_t id)
{
    if (set == NULL) {
        return NULL;
    }
    switch (id) {
    case RXBUS_SBUS: return &set->sbus.base;
    case RXBUS_SUMD: return &set->sumd.base;
    case RXBUS_CRSF: return &set->crsf.base;
    case RXBUS_EXBUS: return &set->exbus.base;
    case RXBUS_EXBUS_FAST: return &set->exbus_fast.base;
    case RXBUS_PPM: return &set->ppm.base;
    default:         return NULL;
    }
}

void rxbus_set_sbus_scale(rxbus_set_t *set, unsigned scale)
{
    if (set != NULL) {
        rxbus_sbus_scale(&set->sbus, scale);
    }
}
