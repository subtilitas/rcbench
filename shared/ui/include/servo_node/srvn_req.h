/**
 * @file
 * @brief The SERVO NODE screen's requests to the servo node's controller
 *        (srv_node.h): what a tap, a press or a 2s hold on the screen asks
 *        for, carried from the frame task to the `blec` task
 *        (firmware/panel/main/panel_srv.c) and applied there, and the
 *        channel stream's rate the screen sets.  Pure C, under the host
 *        suite (test_srvn_screen).
 *
 * The stream's rate: srvn_req_win_steps() gives 1 step (a window packet
 * every 50ms, 20 a second) while SERVO NODE is on top or a run on a node
 * port goes, and 2 steps (every 100ms) otherwise.  The stream runs on every link whose node takes it
 * (srv_node.h): the loss of it while the node is ARMED is an error, so
 * it never stops; at 2 steps it costs half the radio while no screen
 * reads the channels, and 300ms without a packet (SRV_WIN_STALE_MS) still
 * spans 2 lost packets.  The rail packet (RCNODE_T_SRV_PW) is asked for
 * while the screen is on top (srv_node_pw_want()).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "srv_node.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What a request asks for. */
typedef enum {
    SRVN_REQ_NONE = 0, /**< nothing */
    SRVN_REQ_RAIL,     /**< the rail: on ON or OFF */
    SRVN_REQ_PORT,     /**< the ports of mask a: on ON or OFF, one write each */
    SRVN_REQ_SETMV,    /**< the set point a mV; on: the 2s hold came first */
    SRVN_REQ_SOURCE,   /**< the channels of mask a to on (RCNODE_SSRC_*) */
    SRVN_REQ_PEAKS,    /**< reset on (RCNODE_SPK_*) */
    SRVN_REQ_ARM,      /**< ARM, after the footer's 2s hold */
    SRVN_REQ_SAFE,     /**< SAFE, on the press */
    SRVN_REQ_STALL,    /**< the stall rule: channels a, threshold b mA,
                            on windows in a row; a of 0 ends it */
    SRVN_REQ_ARM_RUN,  /**< TEST's ARM: LINK_ARM_SURFACE on board 4, so no
                            THROTTLE role is armed by a test run */
} srvn_req_kind_t;

/** @brief One request. */
typedef struct {
    uint8_t  kind; /**< srvn_req_kind_t */
    uint8_t  on;   /**< ON (1) or OFF (0); the hold flag; the source; the
                        peaks' bits */
    uint16_t a;    /**< the mask or the set point */
    uint16_t b;    /**< STALL's threshold, mA; the rail's or a port's ON or a set
                        point by a person's 2s hold: its number
                        (srv_node_held()); 0 for the others */
} srvn_req_t;

/**
 * @brief Whether a request switches something off or to SAFE: the rail's
 *        or a port's OFF, SOURCE OFF, SAFE.  Such a request is never
 *        dropped for another (srvn_screen_take()).
 * @param r The request; NULL is not.
 * @return true for an OFF.
 */
bool srvn_req_is_off(const srvn_req_t *r);

/**
 * @brief Whether a SAFE that passed the queue voids a request behind it.
 *
 * SETUP's SAFE goes past the queue, so none is lost to a full one.  An ARM
 * posted before it would then be taken after it.  Each request carries how
 * many SAFEs its sender had counted.
 * @param r     The request; NULL is not.
 * @param stamp The SAFEs counted at its post.
 * @param safes The SAFEs served; the counts wrap at 2^32.
 * @return true for an ARM posted before the last SAFE.
 */
bool srvn_req_void(const srvn_req_t *r, uint32_t stamp, uint32_t safes);

/**
 * @brief A request taken from the queue: a stop or an error after its post
 *        takes the number of its hold, which is none any more.
 * @param r     The request.
 * @param stamp The stops and errors counted at its post.
 * @param stops Those counted now; the counts wrap at 2^32.
 */
void srvn_req_stops(srvn_req_t *r, uint32_t stamp, uint32_t stops);

/**
 * @brief Hand a request to the controller.
 *
 * Runs in the task that owns the controller (the panel's blec task), never
 * in the frame task: the bench's pair state relies on every ARM and SAFE
 * of the node being a call there.
 * @param c      The controller.
 * @param r      The request.
 * @param now_ms The clock, ms.
 * @return Whether the controller took it: for ARM SRV_ARM_OK; false for
 *         a NULL argument or SRVN_REQ_NONE.
 */
bool srvn_req_apply(srv_node_t *c, const srvn_req_t *r, uint32_t now_ms);

/**
 * @brief The stream's rate for the screen's state.
 * @param open SERVO NODE is on top.
 * @param run  A run on a node port goes, SERVO's or SERVO NODE > TEST's:
 *             its stall row counts every 50ms sense window.
 * @return 1 while open or in a run, else 2 (steps of RCNODE_SRV_WIN_MS).
 */
uint8_t srvn_req_win_steps(bool open, bool run);

#ifdef __cplusplus
}
#endif
