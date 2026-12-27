/**
 * @file
 * @brief The servo pulse on a programming port of the servo node's IOmcu
 *        during a LIMIT RUN or RUDDER AUTO on `NODE S<k>`: the port that
 *        runs the run's programmer sessions renders its pulses as well, as
 *        the panel's own PROG PORT does for a servo on J1, so one owner
 *        holds the pin throughout (prog_port.h).  The writes go through the
 *        page tunnel (rio.h) to the node IOmcu's PROG page; neither the
 *        node nor its IOmcu needs more than the pages they serve.
 *
 * What the node session (servo_node_link.h) asks, and what goes:
 *
 * - A new ask, the node SAFE: the PROG page is read.  The port must hold
 *   S<k>'s pin with FUNC SERVO PWM.  Then SLEW 0 and the run's pulse range
 *   where they differ, the command to the middle, and the port's bit alone
 *   in PWM.  READY after the last acknowledgement; the session asks ARM
 *   only then.  A refusal or a port that does not hold is REFUSED, nothing
 *   armed.  While the node does not read SAFE or a session holds the tunnel
 *   the ask waits; the session gives it up after SNL_PREP_MS (1000ms).
 * - READY and the session ARMED: the port's CMD on each change and every
 *   RIO_PULSE_REFRESH_MS (100ms).  The tunnel is held: no snapshot pass
 *   and no programmer exchange between two commands
 *   (rio_pulse_driving()).  The IOmcu changes no PIN, FUNC or slot while
 *   ARMED, so each command taken renews the paused snapshot's age.
 * - A command refused, or none taken for RIO_PULSE_STALE_MS (400ms, inside
 *   the IOmcu's 500ms command timeout), is an error (rio_pulse_errors()):
 *   the panel's STOP latches, both IOmcus go SAFE and every output off.  The
 *   gap counts from when the last command taken was sent, and a command
 *   taken at its end does not excuse it: the channel may have gone to rest
 *   meanwhile.  An exchange unanswered is one of the context's
 *   (rio_errors()).
 * - The ask gone: PWM 0, again every RIO_PULSE_OFF_MS (500ms) until it is
 *   acknowledged; a failure of it is no error, as the bank is SAFE.  A bit
 *   the snapshot shows without an ask is cleared the same way: one left by
 *   a link that ended would pulse at the next ARM of another port.
 *
 * Every function is called on the `rio` task.  Pure C, under the host suite
 * (test_rio_pulse, test_servo_node_start).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "rio.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Times. @{ */
#define RIO_PULSE_REFRESH_MS 100u /**< an unchanged command goes again */
#define RIO_PULSE_STALE_MS   400u /**< no command taken: an error */
#define RIO_PULSE_OFF_MS     500u /**< PWM 0 again until acknowledged */
/** @} */

/** @brief What the node session asks of the port. */
typedef struct {
    bool     on;      /**< a session stands on the port */
    bool     drive;   /**< it is ARMED and names a command */
    uint8_t  k;       /**< the node port, 1 to 9 */
    uint8_t  port;    /**< the IOmcu's programming port, from 0 */
    uint16_t min_us;  /**< the pulse of a command of 0 */
    uint16_t max_us;  /**< the pulse of a command of LINK_CH_SPAN */
    uint16_t cmd;     /**< the command, 0 to LINK_CH_SPAN */
    uint32_t seq;     /**< one more for each session */
} rio_pulse_ask_t;

/** @brief Where an ask stands. */
typedef enum {
    RIO_PULSE_IDLE = 0, /**< none, or not taken yet */
    RIO_PULSE_READY,    /**< the port is set up: ARM may go */
    RIO_PULSE_REFUSED,  /**< it is not, or a command failed */
} rio_pulse_st_t;

/** @brief What the other tasks say, every pass. */
typedef struct {
    rio_pulse_ask_t ask;  /**< the session's */
    uint8_t  board;       /**< the node IOmcu's board */
    bool     node_safe;   /**< the node's frame reads SAFE */
    bool     stopped;     /**< the panel's STOP latched or touch dead */
    uint32_t now;         /**< the clock, ms */
} rio_pulse_in_t;

/** @brief The module.  Its members are private but for the tests. */
typedef struct {
    uint8_t  st;       /**< rio_pulse_st_t of seq */
    uint32_t seq;      /**< the ask taken last */
    bool     any;      /**< seq holds one */
    bool     bit;      /**< PWM may hold a bit this module wrote */
    bool     driving;  /**< the last pass drove */
    uint32_t gen;      /**< the link the port was set up on */
    bool     sent;     /**< cmd was taken in this drive */
    uint16_t cmd;      /**< the command taken last */
    uint32_t cmd_ms;   /**< when it was sent, or the drive's start */
    bool     off_any;  /**< off_ms holds a try */
    uint32_t off_ms;   /**< PWM 0 tried last */
    uint32_t errors;   /**< commands refused or none taken, counted */
} rio_pulse_t;

/**
 * @brief Set up: no ask, nothing owed.
 * @param p The module; NULL does nothing.
 */
void rio_pulse_init(rio_pulse_t *p);

/**
 * @brief One pass, after the programmers' passes of the task's turn.
 * @param p  The module; NULL does nothing.
 * @param r  The context.
 * @param in What the other tasks say.
 */
void rio_pulse_pass(rio_pulse_t *p, rio_t *r, const rio_pulse_in_t *in);

/**
 * @brief Whether the port drives now: no other exchange may go between two
 *        commands, and no programmer session starts.
 * @param p  The module.
 * @param in What the other tasks say now.
 * @return true when the port drives now.
 */
bool rio_pulse_driving(const rio_pulse_t *p, const rio_pulse_in_t *in);

/**
 * @brief Where the ask @p seq stands.
 * @param p   The module.
 * @param seq The ask.
 * @return rio_pulse_st_t; RIO_PULSE_IDLE while another was taken last.
 */
uint8_t rio_pulse_state(const rio_pulse_t *p, uint32_t seq);

/**
 * @brief The module's errors, counted: each new one is an error of the
 *        panel.
 * @param p The module.  @return The count; 0 for NULL.
 */
uint32_t rio_pulse_errors(const rio_pulse_t *p);

#ifdef __cplusplus
}
#endif
