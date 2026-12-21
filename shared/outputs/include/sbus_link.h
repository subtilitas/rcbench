/**
 * @file
 * @brief The panel's half of the SBUS_CTL page (protocol 4.52): the two flag
 *        bits CH17 and CH18 the S.BUS frame carries and the servo the SERVO
 *        page's sweep and hold command, written to the IOmcu, and the frame
 *        counts read back.
 *
 * The IOmcu starts with both flags 0 and SERVO 0.  The panel writes FLAGS and
 * SERVO, each in a write of its own, when the wanted value differs from the
 * last one acknowledged and at least every
 * SBUS_LINK_PERIOD_MS (1,000ms) otherwise, so an IOmcu that restarted holds
 * the wanted value again within that time.  A refused write is not sent again
 * until the wanted value changes or the IOmcu comes up again.  The frame and
 * not-sent counts are read in the same pass.  An IOmcu that reports no
 * LINK_CAP_SBUS_OUT is sent nothing and the two S.BUS entries are not
 * offered (outbind_set_sbus()).
 *
 * FLAGS also carries the scale of the output (bits 2 to 3, LINK_SB_F_SCALE)
 * from an IOmcu of 4.56 or later.  An older IOmcu refuses a scale bit with
 * BAD_VALUE: it is sent the two digital channels only, works in the FUTABA
 * scale, and sbus_link_scale_old() says so for the screen.
 *
 * A scale change moves every servo on the line without a command, so it is
 * not sent while the bench is ARMED: the scale bits of that write are the
 * last acknowledged ones, and a write the IOmcu answers BUSY is not sent
 * again while ARMED nor within SBUS_LINK_PERIOD_MS.  The change goes with the
 * first pass at SAFE.
 *
 * A write of FLAGS whose answer does not come leaves what the IOmcu holds
 * unknown, as the SERVO write does: FLAGS are read back at once.  While ARMED
 * and unknown no FLAGS write goes, and a scale is never asked of an IOmcu
 * the panel has not read: FLAGS are read first, once a period.  The panel
 * relies on the value the IOmcu holds, not on that of an unanswered write.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "link_host.h"
#include "link_port.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The time between two writes of an unchanged FLAGS value, ms. */
#define SBUS_LINK_PERIOD_MS 1000u

/** @brief The state of the panel's half of SBUS_CTL. */
typedef struct {
    bool     capable;     /**< the IOmcu reports LINK_CAP_SBUS_OUT        */
    bool     scale_ok;    /**< and takes the scale (4.56 or later)        */
    uint8_t  scale_want;  /**< the scale of the last service call         */
    bool     sent_valid;  /**< @c sent is what the IOmcu holds            */
    bool     refused;     /**< the write of @c refused_flags was refused  */
    uint8_t  sent;        /**< the FLAGS value last acknowledged          */
    uint8_t  refused_flags; /**< the value the IOmcu refused              */
    bool     busy;        /**< the IOmcu answered BUSY to @c busy_flags    */
    uint8_t  busy_flags;  /**< the value it answered BUSY to: not sent
                               again while ARMED, nor within
                               SBUS_LINK_PERIOD_MS                         */
    bool     confirm_tried; /**< FLAGS were read back since the link came up */
    uint32_t confirm_ms;  /**< when, ms                                    */
    uint32_t busy_ms;     /**< when it answered                            */
    bool     servo_valid;   /**< @c servo_sent is what the IOmcu holds    */
    bool     servo_refused; /**< the write of @c servo_refused_to was refused */
    uint8_t  servo_sent;    /**< the SERVO value last acknowledged        */
    uint8_t  servo_refused_to; /**< the SERVO value the IOmcu refused     */
    uint32_t last_ms;     /**< the clock of the last pass that talked     */
    bool     counts_valid; /**< @c frames and @c not_sent were read       */
    uint16_t frames;      /**< S.BUS frames sent, modulo 65536            */
    uint16_t not_sent;    /**< due times that found the pin busy, modulo 65536 */
} sbus_link_t;

/**
 * @brief Starts @p l with no IOmcu known.
 *
 * @param l The state.
 */
void sbus_link_init(sbus_link_t *l);

/**
 * @brief An IOmcu started answering: whether it sends S.BUS.
 *
 * Tells the protocol list through outbind_set_sbus() and owes a write of
 * FLAGS.
 *
 * @param l The state.
 * @param minor The protocol minor the IOmcu reports.
 * @param capabilities Its IDENTITY capability bits.
 */
void sbus_link_came_up(sbus_link_t *l, uint16_t minor, uint16_t capabilities);

/**
 * @brief The link went down: the value the IOmcu holds is not known, and the
 *        counts are not shown.
 *
 * @param l The state.
 */
void sbus_link_lost(sbus_link_t *l);

/**
 * @brief One pass of the control task: writes FLAGS when it is due, and
 *        reads the counts.
 *
 * Does nothing without LINK_CAP_SBUS_OUT.  At most one write and one read a
 * pass, and neither more often than SBUS_LINK_PERIOD_MS unless the wanted
 * value changed.
 *
 * @param l The state.
 * @param host The link host.
 * @param port The link port.
 * @param now_ms The clock, ms.
 * @param want The FLAGS value the operator wants: LINK_SB_F_CH17 (bit 0),
 *        LINK_SB_F_CH18 (bit 1) and the scale in LINK_SB_F_SCALE (bits 2 to
 *        3); other bits are dropped, and the scale bits are dropped for an
 *        IOmcu before 4.56.
 * @param armed The bench is ARMED for any role: no changed scale is sent.
 * @param servo The S.BUS channel the SERVO page's sweep and hold are to
 *        command, 1 to LINK_SB_SERVO_MAX; 0 for every surface.  Larger
 *        values are sent as 0.
 */
void sbus_link_service(sbus_link_t *l, link_host_t *host,
                       const link_port_t *port, uint32_t now_ms,
                       uint8_t want, bool armed, uint8_t servo);

/**
 * @brief Whether the IOmcu sends S.BUS in the FUTABA scale although another
 *        is wanted: it has the output but not the scale (before 4.56).
 *
 * @param l The state.
 * @return true when the last service call wanted a scale other than FUTABA
 *         and the IOmcu cannot take it.
 */
bool sbus_link_scale_old(const sbus_link_t *l);

/**
 * @brief The SERVO value the IOmcu last acknowledged.
 *
 * Not known after sbus_link_came_up() (the IOmcu holds 0 at every start and
 * this end has not written yet) and after sbus_link_lost().
 *
 * @param l The state.
 * @param servo Receives the value, 0 to LINK_SB_SERVO_MAX; may be NULL.
 * @return true when a write of SERVO was acknowledged since then.
 */
bool sbus_link_servo_acked(const sbus_link_t *l, uint8_t *servo);

/**
 * @brief The counts last read.
 *
 * @param l The state.
 * @param frames Receives the frames sent, modulo 65536.
 * @param not_sent Receives the due times that found the pin busy.
 * @return true when they were read since the IOmcu came up.
 */
bool sbus_link_counts(const sbus_link_t *l, uint16_t *frames,
                      uint16_t *not_sent);

#ifdef __cplusplus
}
#endif
