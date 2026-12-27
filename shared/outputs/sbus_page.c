/**
 * @file
 * @brief The SBUS_CTL page.
 *
 * See sbus_page.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "sbus_page.h"

#include <stddef.h>

#include "link_msg.h"
#include "link_pages_sbus.h"
#include "sbus.h"

void sbus_page_init(sbus_page_t *p)
{
    if (p != NULL) {
        p->flags = 0u;
        p->servo = 0u;
    }
}

void sbus_page_read(const sbus_page_t *p, uint16_t frames, uint16_t not_sent,
                    uint8_t off, uint8_t n, uint16_t *out)
{
    if (p == NULL || out == NULL
        || (unsigned)off + (unsigned)n > (unsigned)LINK_SB_COUNT) {
        return;
    }
    const uint16_t all[LINK_SB_COUNT] = {
        [LINK_SB_FLAGS]   = p->flags,
        [LINK_SB_FRAMES]  = frames,
        [LINK_SB_NOT_SENT] = not_sent,
        [LINK_SB_SERVO]   = p->servo,
    };
    for (uint8_t i = 0; i < n; ++i) {
        out[i] = all[off + i];
    }
}

uint8_t sbus_page_write(sbus_page_t *p, uint8_t off, uint8_t n,
                        const uint16_t *in, bool armed)
{
    if (p == NULL || in == NULL
        || (unsigned)off + (unsigned)n > (unsigned)LINK_SB_COUNT) {
        return (uint8_t)LINK_NACK_BAD_RANGE;
    }
    /* Registers 1 and 2 are counts: a window over either is refused. */
    if (off <= (uint8_t)LINK_SB_NOT_SENT
        && (unsigned)off + (unsigned)n > (unsigned)LINK_SB_FRAMES) {
        return (uint8_t)LINK_NACK_READ_ONLY;
    }
    if (n == 0u) {
        return 0u;
    }
    /* The whole window is judged before anything is stored. */
    for (uint8_t i = 0; i < n; ++i) {
        const uint8_t reg = (uint8_t)(off + i);
        if ((reg == (uint8_t)LINK_SB_FLAGS
             && ((in[i] & ~(uint16_t)LINK_SB_F_ALL) != 0u
                 || ((in[i] & (uint16_t)LINK_SB_F_SCALE)
                     >> LINK_SB_F_SCALE_SHIFT) >= (uint16_t)SBUS_SCALE_COUNT))
            || (reg == (uint8_t)LINK_SB_SERVO
                && in[i] > (uint16_t)LINK_SB_SERVO_MAX)) {
            return (uint8_t)LINK_NACK_BAD_VALUE;
        }
    }
    /* A scale change moves every servo on the line without a command: while
     * the bench is ARMED it waits for SAFE.  The digital channels and the
     * scale written as it stands are taken. */
    if (armed && off == (uint8_t)LINK_SB_FLAGS
        && (in[0] & (uint16_t)LINK_SB_F_SCALE)
               != (p->flags & (uint16_t)LINK_SB_F_SCALE)) {
        return (uint8_t)LINK_NACK_BUSY;
    }
    for (uint8_t i = 0; i < n; ++i) {
        if ((uint8_t)(off + i) == (uint8_t)LINK_SB_FLAGS) {
            p->flags = in[i];
        } else {
            p->servo = in[i];
        }
    }
    return 0u;
}

uint8_t sbus_page_flag_byte(const sbus_page_t *p)
{
    if (p == NULL) {
        return 0u;
    }
    return (uint8_t)(((p->flags & LINK_SB_F_CH17) != 0u ? SBUS_FLAG_CH17 : 0u)
                     | ((p->flags & LINK_SB_F_CH18) != 0u ? SBUS_FLAG_CH18
                                                           : 0u));
}

uint8_t sbus_page_scale(const sbus_page_t *p)
{
    if (p == NULL) {
        return 0u;
    }
    return (uint8_t)((p->flags & (uint16_t)LINK_SB_F_SCALE)
                     >> LINK_SB_F_SCALE_SHIFT);
}

bool sbus_page_servo_channel(const sbus_page_t *p, const outputs_t *o,
                             uint8_t *channel)
{
    if (p == NULL || o == NULL || channel == NULL || p->servo == 0u) {
        return false;
    }
    for (uint8_t i = 0; i < OUT_MAX_SLOTS; ++i) {
        const out_slot_t *s = &o->slot[i];
        if (s->driver == OUT_DRIVER_SBUS && p->servo <= s->channels
            && (unsigned)s->first_channel + p->servo - 1u
                   < OUT_MAX_CHANNELS) {
            *channel = (uint8_t)(s->first_channel + p->servo - 1u);
            return true;
        }
    }
    return false;
}

void sbus_page_aim(const sbus_page_t *p, outputs_t *o, servo_page_t *sv)
{
    if (p == NULL || o == NULL || sv == NULL) {
        return;
    }
    bool bound = false;
    for (uint8_t i = 0; i < OUT_MAX_SLOTS; ++i) {
        bound = bound || o->slot[i].driver == OUT_DRIVER_SBUS;
    }
    uint8_t ch = 0u;
    if (!bound) {
        (void)servo_page_target(sv, o, 0u, 0u);
        servo_page_block(sv, o, false);
    } else if (sbus_page_servo_channel(p, o, &ch)) {
        (void)servo_page_target(sv, o, ch, 1u);
        servo_page_block(sv, o, false);
    } else {
        /* Fail closed: an S.BUS line with no servo named has no target. */
        (void)servo_page_target(sv, o, 0u, 0u);
        servo_page_block(sv, o, true);
    }
}
