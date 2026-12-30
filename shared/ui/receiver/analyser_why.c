/**
 * @file
 * @brief RECEIVER: why its line does not listen, and what its decoder's last
 *        counter counts, in words (analyser_why_int.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "analyser_why_int.h"

#include <stddef.h>

#include "link_pages_rx.h"
#include "rx_link.h"
#include "ui_text.h"

const char *analyser_tail_label(rxbus_id_t bus)
{
    if (bus == RXBUS_PPM) {
        return TR(AN_STAT_BAD_SLOT);
    }
    return rxbus_tail_is_crc(bus) ? TR(AN_STAT_BAD_CRC)
                                  : TR(AN_STAT_BAD_TAIL);
}

const char *analyser_why_link(uint8_t status, uint8_t refusal, bool no_beat)
{
    switch ((rx_link_status_t)status) {
    case RX_LINK_S_DOWN:     return TR(AN_WHY_DOWN);
    case RX_LINK_S_NO_PAGE:  return TR(AN_WHY_NO_PAGE);
    case RX_LINK_S_IDLE:
    case RX_LINK_S_OPENING:  return TR(AN_WHY_OPENING);
    case RX_LINK_S_STOPPED:  return TR(AN_WHY_STOPPED);
    case RX_LINK_S_NOT_BACK: return TR(AN_WHY_NOT_BACK);
    case RX_LINK_S_REFUSED:
        if (refusal == RX_LINK_REF_NO_REPLY) {
            return TR(AN_WHY_NO_REPLY);
        }
        switch ((link_rx_ref_t)refusal) {
        case LINK_RX_REF_BUSY:
        case LINK_RX_REF_HELD:   return TR(AN_WHY_HELD);
        case LINK_RX_REF_UNSAFE:
            /* The heartbeat or the latched failsafe: the way out differs. */
            return no_beat ? TR(AN_WHY_UNSAFE) : TR(AN_WHY_STILL_STOPPED);
        case LINK_RX_REF_NO_PIN: return TR(AN_WHY_NO_PIN);
        case LINK_RX_REF_BUS:    return TR(AN_WHY_NO_PPM);
        default:                 return TR(AN_WHY_REFUSED);
        }
    case RX_LINK_S_RUN:
    default:
        return NULL;
    }
}
