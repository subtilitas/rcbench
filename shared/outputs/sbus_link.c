/**
 * @file
 * @brief The panel's half of the SBUS_CTL page; see sbus_link.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "sbus_link.h"

#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_rx.h"
#include "link_pages_sbus.h"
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
    l->scale_ok = l->capable && minor >= LINK_MINOR_SBUS_SCALE;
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
    l->busy         = false;    /* what it answered BUSY to is stale */
    l->confirm_tried = false;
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

/** @brief What a write of FLAGS came to. */
typedef enum {
    PUT_NO_ANSWER,  /**< no answer: the IOmcu may or may not have taken it  */
    PUT_ACK,        /**< taken                                              */
    PUT_BUSY,       /**< answered BUSY: nothing changed there               */
    PUT_REFUSED     /**< answered with another refusal: nothing changed     */
} put_t;

/**
 * @brief Writes FLAGS with @p value and records the answer.
 *
 * An ACK sets what the IOmcu holds and clears a BUSY and a refusal.  No
 * answer leaves it unknown: the write may have reached the IOmcu.
 *
 * @param l The state.
 * @param host The link host.
 * @param port The link port.
 * @param value The value.
 * @return What the write came to.
 */
static put_t put_flags(sbus_link_t *l, link_host_t *host,
                       const link_port_t *port, uint8_t value)
{
    const uint16_t v = value;
    link_msg_t reply;
    if (!link_write_acked(host, port, LINK_PAGE_SBUS_CTL,
                          (uint8_t)LINK_SB_FLAGS, 1u, &v, &reply)) {
        l->sent_valid = false;
        return PUT_NO_ANSWER;
    }
    if (reply.op == LINK_OP_ACK) {
        l->sent      = value;
        l->sent_valid = true;
        l->refused   = false;
        l->busy      = false;
        return PUT_ACK;
    }
    if (reply.regs[0] == (uint16_t)LINK_NACK_BUSY) {
        return PUT_BUSY;
    }
    l->refused       = true;
    l->refused_flags = value;
    return PUT_REFUSED;
}

/**
 * @brief Reads FLAGS back and takes the IOmcu's value as what it holds.
 *
 * It reads as written (the scale from 4.56; an older IOmcu holds the two
 * digital channels).  A read that does not come back leaves the value
 * unknown.
 *
 * @param l The state.
 * @param host The link host.
 * @param port The link port.
 * @param now_ms The clock, ms.
 */
static void confirm_flags(sbus_link_t *l, link_host_t *host,
                          const link_port_t *port, uint32_t now_ms)
{
    link_msg_t r;
    l->confirm_ms = now_ms;
    l->confirm_tried = true;
    l->sent_valid = false;
    if (link_read_window(host, port, LINK_PAGE_SBUS_CTL,
                         (uint8_t)LINK_SB_FLAGS, 1u, &r)
        && r.op != LINK_OP_NACK && r.count >= 1u
        && (r.regs[0] & ~(uint16_t)LINK_SB_F_ALL) == 0u) {
        l->sent = (uint8_t)r.regs[0];
        l->sent_valid = true;
    }
}

/**
 * @brief Reads SERVO back and takes the IOmcu's value as the acknowledged one.
 *
 * What the IOmcu holds is what the gate has to rely on: a write whose answer
 * was lost may have changed it, a refused one has not.  A read that does not
 * come back leaves the value unknown.
 *
 * @param l The state.
 * @param host The link host.
 * @param port The link port.
 */
static void confirm_servo(sbus_link_t *l, link_host_t *host,
                          const link_port_t *port)
{
    link_msg_t r;
    l->servo_valid = false;
    if (link_read_window(host, port, LINK_PAGE_SBUS_CTL, LINK_SB_SERVO, 1u, &r)
        && r.op != LINK_OP_NACK && r.count >= 1u
        && r.regs[0] <= (uint16_t)LINK_SB_SERVO_MAX) {
        l->servo_sent  = (uint8_t)r.regs[0];
        l->servo_valid = true;
    }
}

/**
 * @brief Writes SERVO and confirms what the IOmcu holds by reading it back.
 *
 * The acknowledged value is invalid from the moment the write starts and is
 * valid again only when the read after it returns a value; so a write that
 * reached the IOmcu with its answer lost, a refused write and a write that
 * got no answer all end in the value the IOmcu holds, or in unknown.
 *
 * @param l The state.
 * @param host The link host.
 * @param port The link port.
 * @param servo The value to write.
 */
static void put_servo(sbus_link_t *l, link_host_t *host,
                      const link_port_t *port, uint8_t servo)
{
    const uint16_t v = servo;
    link_msg_t reply;
    l->servo_valid = false;
    if (link_write_acked(host, port, LINK_PAGE_SBUS_CTL, LINK_SB_SERVO, 1u, &v,
                         &reply)) {
        l->servo_refused = (reply.op != LINK_OP_ACK);
        if (l->servo_refused) {
            l->servo_refused_to = servo;
        }
    }
    confirm_servo(l, host, port);
}

void sbus_link_service(sbus_link_t *l, link_host_t *host,
                       const link_port_t *port, uint32_t now_ms,
                       uint8_t want, bool armed, uint8_t servo)
{
    if (l == NULL || host == NULL || port == NULL || !l->capable) {
        return;
    }
    want  = (uint8_t)(want & (uint8_t)LINK_SB_F_ALL);
    l->scale_want = (uint8_t)((want & (uint8_t)LINK_SB_F_SCALE)
                              >> LINK_SB_F_SCALE_SHIFT);
    if (!l->scale_ok) {
        /* An IOmcu before 4.56 refuses a scale bit with BAD_VALUE. */
        want = (uint8_t)(want & (uint8_t)LINK_SB_F_DIGITAL);
    }
    servo = (servo > (uint8_t)LINK_SB_SERVO_MAX) ? 0u : servo;
    /* What the IOmcu holds is unknown after a write whose answer did not
     * come, and before the first one.  While ARMED a scale is never asked
     * of an unknown IOmcu: its FLAGS are read first, once a period. */
    if (armed && !l->sent_valid
        && (!l->confirm_tried || period_over(now_ms, l->confirm_ms))) {
        confirm_flags(l, host, port, now_ms);
    }
    if (armed && l->sent_valid) {
        /* The scale the IOmcu holds stays: its change waits for SAFE. */
        want = (uint8_t)((want & ~(uint8_t)LINK_SB_F_SCALE)
                         | (l->sent & (uint8_t)LINK_SB_F_SCALE));
    }
    const bool due = period_over(now_ms, l->last_ms);
    const bool flags_old = l->sent_valid && want == l->sent;
    const bool servo_old = l->servo_valid && servo == l->servo_sent;
    const bool flags_go = (!flags_old || due)
                          && !(armed && !l->sent_valid)
                          && !(l->refused && want == l->refused_flags)
                          && !(l->busy && want == l->busy_flags
                               && (armed
                                   || !period_over(now_ms, l->busy_ms)));
    const bool servo_go = (!servo_old || due)
                          && !(l->servo_refused
                               && servo == l->servo_refused_to);
    if (!flags_go && !servo_go && !due) {
        return;
    }
    if (flags_go) {
        const put_t r = put_flags(l, host, port, want);

        if (r == PUT_BUSY) {
            l->busy = true;
            l->busy_flags = want;
            l->busy_ms = now_ms;
        } else if (r == PUT_NO_ANSWER) {
            confirm_flags(l, host, port, now_ms);   /* did it arrive? */
        }
    }
    if (servo_go) {
        put_servo(l, host, port, servo);
    } else if (!l->servo_valid && due) {
        confirm_servo(l, host, port);       /* unknown: read it, once a period */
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

bool sbus_link_scale_old(const sbus_link_t *l)
{
    return l != NULL && l->capable && !l->scale_ok && l->scale_want != 0u;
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
