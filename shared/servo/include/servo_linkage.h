/**
 * @file
 * @brief The linkage between a servo and its surface: how much of the
 *        servo's travel the surface uses, and which lever to change by what
 *        factor where it uses too little or cannot reach its target.
 *
 * The one number measured is the ratio of the two levers, the servo arm and
 * the rudder horn: the angle the surface turns at a pulse, and the share of
 * the servo's full travel the servo turned for it.
 *
 *     full angle of a side = angle measured x full value / value before
 *     travel used          = target / full angle
 *
 * The angle is linear in the end value, the model of servo_rudder_auto.h.  A
 * reserve past the end pulse, RUDDER AUTO's MARGIN, lies on the target and on
 * the full angle alike and cancels out.  The larger of the two sides' shares
 * decides: that side needs the travel.
 *
 * For a rod that stands square to both levers at neutral
 *
 *     sin(surface) = servo arm / rudder horn x sin(servo)
 *
 * so the factor on the ratio that puts the target at the end of the servo's
 * travel is
 *
 *     k = sin(target x (1 + reserve)) / sin(full angle x (1 + reserve))
 *
 * the larger of the two sides'.  The servo arm changes by k, rounded up to
 * 0.1, or the rudder horn by 1 / k, rounded down to 0.1: the target stays in
 * reach.  Each advice comes with the travel used after it, as 0.1 is a coarse
 * step for a small factor.
 *
 * It asks for no length and no lever angle; a linkage that is not square at
 * neutral misses the share given for the advice.  Pure C: no servo is driven
 * and none is written.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The travel used from which the levers fit, %. */
#define SERVO_LINKAGE_GOOD_PCT 80u
/** @brief The largest share given, %. */
#define SERVO_LINKAGE_PCT_MAX  999u
/** @brief The largest factor given, 0.1. */
#define SERVO_LINKAGE_X_MAX    99u
/** @brief The full value of a KST or Chaservo servo's two end registers that
 *         FULL TRAVEL starts with. */
#define SERVO_LINKAGE_FULL_KST 150u

/** @brief What was measured of a side, and what is asked of it. */
typedef struct {
    float    target_deg;  /**< the angle asked for at the end pulse, °       */
    float    got_deg;     /**< the angle measured there, along the side, °   */
    uint16_t value;       /**< the servo's end value at that measure; 0 for a
                               servo whose travel is as it is                */
} servo_linkage_side_t;

/** @brief What the levers are. */
typedef enum {
    SERVO_LINKAGE_GOOD = 0, /**< the surface uses enough of the travel       */
    SERVO_LINKAGE_LITTLE,   /**< under SERVO_LINKAGE_GOOD_PCT: servo arm
                                 shorter or rudder horn longer               */
    SERVO_LINKAGE_SHORT,    /**< the target is out of reach: servo arm longer
                                 or rudder horn shorter                      */
} servo_linkage_verdict_t;

/** @brief A lever to change. */
typedef struct {
    uint16_t x10;         /**< by this factor, 0.1; 0 none to give           */
    uint16_t then_pct;    /**< the travel used after it, %                   */
} servo_linkage_lever_t;

/** @brief The check's result. */
typedef struct {
    bool     known;       /**< both sides measured; else all else is 0       */
    uint8_t  verdict;     /**< a servo_linkage_verdict_t                     */
    uint16_t used_pct;    /**< the travel used, the larger side's, %         */
    uint16_t side_pct[2]; /**< each side's, %                                */
    float    target_deg[2]; /**< each side's target, °                       */
    float    full_deg[2]; /**< each side's angle at the full travel, °       */
    uint16_t full;        /**< the full value used; 0 the travel as it is    */
    servo_linkage_lever_t arm;  /**< the servo arm                           */
    servo_linkage_lever_t horn; /**< the rudder horn                         */
} servo_linkage_t;

/**
 * @brief Check the levers.
 * @param side        The sides at 1000us and at 2000us.
 * @param full        The full end value; a larger @c value of a side wins.  0:
 *                    each side's value is its full one.
 * @param reserve_pct The reserve past the end pulses, %.
 * @param out         Receives the result; cleared, @c known false, for a NULL
 *                    @p side and for a side whose target or angle is not above
 *                    0, or is no number, or whose value is 0 with a @p full.
 */
void servo_linkage_check(const servo_linkage_side_t side[2], uint16_t full,
                         uint8_t reserve_pct, servo_linkage_t *out);

/**
 * @brief What a share says of the levers.
 * @param used_pct The travel used, %.
 * @return GOOD from SERVO_LINKAGE_GOOD_PCT to 100%
 */
servo_linkage_verdict_t servo_linkage_verdict(uint16_t used_pct);

/**
 * @brief The pair of a run's `info` cell (log_info.h): the share, each factor
 *        there is and the full value used, "linkage=44% arm 0.5x horn 2.0x
 *        full 150"; "full as read" without one.
 * @param l   The result.
 * @param buf Receives it; "" for a result not known.
 * @param n   Size of @p buf, bytes; SERVO_LINKAGE_WORD_SIZE holds each.
 */
void servo_linkage_word(const servo_linkage_t *l, char *buf, size_t n);
/** @brief Bytes of servo_linkage_word()'s longest text and its terminator. */
#define SERVO_LINKAGE_WORD_SIZE 48u

#ifdef __cplusplus
}
#endif
