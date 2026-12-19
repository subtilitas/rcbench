/**
 * @file
 * @brief The panel's half of the SBUS_CTL page; see sbus_link.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "sbus_link.h"

#include "link_msg.h"
#include "link_pages.h"
#include "out_bind.h"

void sbus_link_init(sbus_link_t *l)
{
    if (l == NULL) {
        return;
    }
    *l = (sbus_link_t){ 0 };
}

void sbus_link_came_up(sbus_link_t *l, uint16_t minor, uint16_t capabilities)
{
    if (l == NULL) {
        return;
    }
    sbus_link_init(l);
    l->capable = minor >= LINK_MINOR_SBUS
                 && (capabilities & (uint16_t)LINK_CAP_SBUS_OUT) != 0u;
    outbind_set_sbus(l->capable);
}

void sbus_link_lost(sbus_link_t *l)
{
    if (l == NULL) {
        return;
    }
    l->sent_valid   = false;
    l->counts_valid = false;
}

/**
 * @brief Whether @p now_ms is at least SBUS_LINK_PERIOD_MS after @p last_ms.
 *
 * A difference of unsigned values, so it holds across the wrap of the 32-bit
 * millisecond clock at 2^32ms.
 *
 * @param now_ms The clock, ms.
 * @param last_ms An earlier clock, ms.
 * @return true when the period has passed.
 */
static bool period_over(uint32_t now_ms, uint32_t last_ms)
{
    return (uint32_t)(now_ms - last_ms) >= SBUS_LINK_PERIOD_MS;
}

void sbus_link_service(sbus_link_t *l, link_host_t *host,
                       const link_port_t *port, uint32_t now_ms,
                       uint8_t want)
{
    if (l == NULL || host == NULL || port == NULL || !l->capable) {
        return;
    }
    want = (uint8_t)(want & (uint8_t)LINK_SB_F_ALL);
    const bool changed = !l->sent_valid || want != l->sent;
    const bool barred  = l->refused && want == l->refused_flags;
    const bool due     = period_over(now_ms, l->last_ms);
    if (!(changed || due) || (barred && !due)) {
        return;
    }
    if (!barred) {
        const uint16_t reg = want;
        link_msg_t reply;
        if (link_write_acked(host, port, LINK_PAGE_SBUS_CTL, LINK_SB_FLAGS, 1u,
                             &reg, &reply)) {
            if (reply.op == LINK_OP_ACK) {
                l->sent       = want;
                l->sent_valid = true;
                l->refused    = false;
            } else {
                l->refused       = true;
                l->refused_flags = want;
            }
        }
    }
    l->last_ms = now_ms;
    if (!due && l->counts_valid) {
        return;
    }
    link_msg_t counts;
    if (link_read_window(host, port, LINK_PAGE_SBUS_CTL, LINK_SB_FRAMES, 2u,
                         &counts)
        && counts.op != LINK_OP_NACK && counts.count >= 2u) {
        l->frames       = counts.regs[0];
        l->not_sent     = counts.regs[1];
        l->counts_valid = true;
    }
}

bool sbus_link_counts(const sbus_link_t *l, uint16_t *frames,
                      uint16_t *not_sent)
{
    if (l == NULL || !l->counts_valid) {
        return false;
    }
    if (frames != NULL) {
        *frames = l->frames;
    }
    if (not_sent != NULL) {
        *not_sent = l->not_sent;
    }
    return true;
}
