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
    l->servo_valid  = false;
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

/**
 * @brief Writes register @p reg with @p value and records the answer.
 *
 * @param host The link host.
 * @param port The link port.
 * @param reg The register, LINK_SB_FLAGS or LINK_SB_SERVO.
 * @param value The value.
 * @param sent Receives @p value when the IOmcu acknowledged it.
 * @param valid Set when it did.
 * @param refused Set when the IOmcu refused it, cleared when it took it.
 * @param refused_to Receives @p value when it was refused.
 */
static void put(link_host_t *host, const link_port_t *port, uint8_t reg,
                uint8_t value, uint8_t *sent, bool *valid, bool *refused,
                uint8_t *refused_to)
{
    const uint16_t v = value;
    link_msg_t reply;
    if (!link_write_acked(host, port, LINK_PAGE_SBUS_CTL, reg, 1u, &v,
                          &reply)) {
        return;
    }
    if (reply.op == LINK_OP_ACK) {
        *sent    = value;
        *valid   = true;
        *refused = false;
    } else {
        *refused    = true;
        *refused_to = value;
    }
}

void sbus_link_service(sbus_link_t *l, link_host_t *host,
                       const link_port_t *port, uint32_t now_ms,
                       uint8_t want, uint8_t servo)
{
    if (l == NULL || host == NULL || port == NULL || !l->capable) {
        return;
    }
    want  = (uint8_t)(want & (uint8_t)LINK_SB_F_ALL);
    servo = (servo > (uint8_t)LINK_SB_SERVO_MAX) ? 0u : servo;
    const bool due = period_over(now_ms, l->last_ms);
    const bool flags_old = l->sent_valid && want == l->sent;
    const bool servo_old = l->servo_valid && servo == l->servo_sent;
    const bool flags_go = (!flags_old || due)
                          && !(l->refused && want == l->refused_flags);
    const bool servo_go = (!servo_old || due)
                          && !(l->servo_refused
                               && servo == l->servo_refused_to);
    if (!flags_go && !servo_go && !due) {
        return;
    }
    if (flags_go) {
        put(host, port, (uint8_t)LINK_SB_FLAGS, want, &l->sent,
            &l->sent_valid, &l->refused, &l->refused_flags);
    }
    if (servo_go) {
        put(host, port, (uint8_t)LINK_SB_SERVO, servo, &l->servo_sent,
            &l->servo_valid, &l->servo_refused, &l->servo_refused_to);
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

bool sbus_link_servo_acked(const sbus_link_t *l, uint8_t *servo)
{
    if (l == NULL || !l->servo_valid) {
        return false;
    }
    if (servo != NULL) {
        *servo = l->servo_sent;
    }
    return true;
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
