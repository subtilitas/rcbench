/**
 * @file fw_carrier.c
 * @brief The generic image on the rbmod carrier: the rule (fw_carrier.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "fw_carrier.h"

#include <stddef.h>

#include "link_pages_sense.h"

/**
 * @brief The INA3221 signal: pins 16/17, address 0x40, online with the
 *        INA3221's die ID and no wrong ID.
 *
 * @param f The facts.
 * @return true when it stands.
 */
static bool i3221_signal(const fw_carrier_facts_t *f)
{
    const uint16_t need = (uint16_t)(LINK_SN_I3221_ONLINE
                                     | LINK_SN_I3221_ID_OK);
    return f->sense_known && f->sda == FW_CARRIER_SDA
           && f->scl == FW_CARRIER_SCL && f->i3221_addr == FW_CARRIER_I3221
           && (f->sense_flags & need) == need
           && (f->sense_flags & (uint16_t)LINK_SN_I3221_ID_WRONG) == 0u
           && f->i3221_id == FW_CARRIER_I3221_ID;
}

/**
 * @brief The PD mini signal: pins 7/6 and the module answering.
 *
 * @param f The facts.
 * @return true when it stands.
 */
static bool pdmini_signal(const fw_carrier_facts_t *f)
{
    return f->supply_known && f->pd_tx == FW_CARRIER_PD_TX
           && f->pd_rx == FW_CARRIER_PD_RX && f->pd_online;
}

unsigned fw_carrier_signals(const fw_carrier_facts_t *f)
{
    if (f == NULL) {
        return 0u;
    }
    unsigned s = 0u;
    if (i3221_signal(f)) {
        s |= FW_CARRIER_SIG_I3221;
    }
    if (pdmini_signal(f)) {
        s |= FW_CARRIER_SIG_PDMINI;
    }
    return s;
}

bool fw_carrier_generic_on_rbmod(const fw_carrier_facts_t *f)
{
    return f != NULL && f->board == FW_CARRIER_GENERIC_BOARD && !f->la_image
           && (f->said || fw_carrier_signals(f) == FW_CARRIER_SIG_ALL);
}
