/**
 * @file on_clear.h
 * @brief FAILSAFE CLEAR ahead of a supply's own ON: SUPPLY's OUTPUT ON and
 *        PROG 5V ON, and RECEIVER's servo supply and PROG 5V ON.
 *
 * After a panel restart the IOmcu holds its link failsafe (FAULT 01) and
 * refuses every supply's ON.  The completed 2s hold asks its ON of its
 * screen as ever.  While FAULT 01 stands the ON waits there and the steps of
 * servo_start_seq.h run with need.on_only: CLEAR asked once, FAULT 01 read
 * clear within SERVO_SEQ_CLEAR_MS (500ms), the ON let go.  The CLEAR
 * switches nothing on; the ON is the supply's own.
 *
 * With FAULT 01 the CLEAR is asked only where the link is up, the bench is
 * SAFE, no other fault stands and no programmer holds a port; otherwise the
 * ON is refused with its reason.  The same is asked again on every frame of
 * the wait, and by the control task as it writes (start_clear.h).  A STOP
 * ends the wait with the ON dropped, and its own alert stands.  An ON its
 * screen dropped -- its OFF, a leave, a touch loss, a port that took the
 * supply -- ends it too.  A CLEAR still queued goes with the ON
 * (start_clear_withdraw()).  SUPPLY's model switches no IOmcu: its ON asks
 * none.  Without FAULT 01, and under a latched STOP, which
 * the control task names, an ON passes unchanged.
 *
 * UI task only.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_ON_CLEAR_H
#define RCBENCH_ON_CLEAR_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The supplies that wait. */
typedef enum {
    ON_CLEAR_PD = 0, /**< the PD mini's output    */
    ON_CLEAR_P5,     /**< the programming ports' 5V */
    ON_CLEAR_COUNT   /**< the count               */
} on_clear_supply_t;

/** @brief Nothing waits and no CLEAR is asked: a fresh start. */
void on_clear_reset(void);

/**
 * @brief A supply's 2s hold completed and its screen holds the ON
 *        (supply_screen_on_waits(), prog5v_box_on_waits()).  Decides whether
 *        it passes, waits for the CLEAR or is refused.
 * @param k The supply.
 */
void on_clear_ask(on_clear_supply_t k);

/**
 * @brief Whether a supply's ON waits for the CLEAR: its screen hands it to
 *        nobody.
 * @param k The supply.
 * @return true while it does.
 */
bool on_clear_waits(on_clear_supply_t k);

/**
 * @brief One frame, after the screen's tick: the steps against STATUS.
 * @param dt_s The frame's time, s.
 */
void on_clear_tick(float dt_s);

/**
 * @brief Whether a CLEAR is to be written, once each.
 * @return true once after the steps asked it.
 */
bool on_clear_take(void);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_ON_CLEAR_H */
