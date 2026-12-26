/**
 * @file
 * @brief The control task's half of the S.BUS output's page: the flag
 *        channels CH17 and CH18 written to SBUS_CTL, and its frame counts
 *        read back (sbus_link.h).
 *
 * The flags are SERVO's two settings SET_SBUS_CH17 and SET_SBUS_CH18; they
 * are OFF at every start (sbus_boot()), and sbus_pass() hands their state
 * to the link module every pass of the control task.  The counts go to the
 * SERVO screen through sbus_counts().
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdatomic.h>

#include "link_host.h"
#include "link_pages.h"
#include "out_bind.h"
#include "outputs.h"
#include "panel_bench.h"
#include "panel_link.h"
#include "panel_outputs.h"
#include "panel_poll.h"
#include "panel_sbus.h"
#include "panel_time.h"
#include "sbus_link.h"
#include "servo_link.h"
#include "settings.h"

/** @brief The page's module (4.52).  Control task only. */
static sbus_link_t s_sbus_link;
/** @brief The link as last seen, for the edge. */
static bool        s_sbus_up;
/** @brief The IOmcu answered its identity read: bit 31 set, the minor in
 *         bits 16 to 30, the capability bitmap in bits 0 to 15; 0 for none
 *         new.  Written by the polling task, taken by the control task. */
static atomic_uint s_sbus_ident;
/** @brief The counts for the screen: bit 32 set when read, the frames in
 *         bits 0 to 15 and the not-sent count in bits 16 to 31. */
static atomic_ullong s_sbus_counts;
/** @brief The IOmcu sends FUTABA only and the setting asks for another. */
static atomic_bool s_sbus_scale_old;

void sbus_boot(void)
{
    /* CH17 and CH18 are OFF at every start, as the IOmcu's page is. */
    settings_set(SET_SBUS_CH17, 0.0f);
    settings_set(SET_SBUS_CH18, 0.0f);
    sbus_link_init(&s_sbus_link);
    s_sbus_up = false;
}

void sbus_came_up(uint16_t minor, uint16_t caps)
{
    atomic_store(&s_sbus_ident,
                 0x80000000u | ((unsigned)minor << 16) | (unsigned)caps);
}

/** @brief Tells servo_link which SERVO value the IOmcu acknowledged; the
 *         SERVO screen's commands wait for it to name their servo. */
static void publish_servo_ack(void)
{
    uint8_t acked = 0u;
    const bool known = sbus_link_servo_acked(&s_sbus_link, &acked);
    servo_link_sbus_ack(known, acked);
}

__attribute__((noinline)) void sbus_pass(bool link_up)
{
    const unsigned ident = atomic_exchange(&s_sbus_ident, 0u);
    if ((ident & 0x80000000u) != 0u) {
        sbus_link_came_up(&s_sbus_link, (uint16_t)((ident >> 16) & 0x7FFFu),
                          (uint16_t)(ident & 0xFFFFu));
    }
    if (s_sbus_up && !link_up) {
        sbus_link_lost(&s_sbus_link);
        atomic_store(&s_sbus_counts, 0ull);
        atomic_store(&s_sbus_scale_old, false);
    }
    s_sbus_up = link_up;
    publish_servo_ack();
    if (!link_up) {
        return;
    }
    uint8_t want = 0u;
    want |= settings_get_bool(SET_SBUS_CH17) ? (uint8_t)LINK_SB_F_CH17 : 0u;
    want |= settings_get_bool(SET_SBUS_CH18) ? (uint8_t)LINK_SB_F_CH18 : 0u;
    /* The scale of the output: bits 2 to 3, dropped for an IOmcu before
     * 4.56 by the link module. */
    want |= (uint8_t)((unsigned)settings_get_int(SET_SBUS_OUT_SCALE)
                      << LINK_SB_F_SCALE_SHIFT);
    /* The sweep and the hold command the servo the SERVO screen drives on
     * an S.BUS output: its ID while TARGET is OUTPUTS and the surface pins
     * are bound as S.BUS, else every surface. */
    uint8_t servo = 0u;
    const unsigned proto = atomic_load(&s_servo_proto);
    if (settings_get_int(SET_SERVO_TARGET) == 0 && atomic_load(&s_servo_pins_known)
        && proto < OUTBIND_PROTOS
        && outbind_protos()[proto].driver == OUT_DRIVER_SBUS) {
        servo = (uint8_t)(settings_get_int(SET_SBUS_ID) + 1);
    }
    sbus_link_service(&s_sbus_link, &s_host, &k_port, now_ms(), want,
                      outputs_armed(&s_out), servo);
    publish_servo_ack();
    atomic_store(&s_sbus_scale_old, sbus_link_scale_old(&s_sbus_link));
    uint16_t frames = 0u, not_sent = 0u;
    if (sbus_link_counts(&s_sbus_link, &frames, &not_sent)) {
        atomic_store(&s_sbus_counts, (1ull << 32) | ((unsigned long long)not_sent << 16)
                                         | frames);
    }
}

bool sbus_counts(uint16_t *frames, uint16_t *not_sent)
{
    const unsigned long long v = atomic_load(&s_sbus_counts);
    if ((v >> 32) == 0ull) {
        return false;
    }
    *frames   = (uint16_t)(v & 0xFFFFu);
    *not_sent = (uint16_t)((v >> 16) & 0xFFFFu);
    return true;
}

bool sbus_scale_old(void)
{
    return atomic_load(&s_sbus_scale_old);
}
