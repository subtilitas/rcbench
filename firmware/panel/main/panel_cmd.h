/**
 * @file panel_cmd.h
 * @brief main.c: the screens' commands to the control task, its STOP and
 *        disarm requests, and the counts a command carries.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "motor_screen.h"
#include "out_bind.h"
#include "prog5v_box.h"
#include "servo_cmd.h"
#include "supply_own.h"

/**
 * @brief A disarm asked for.
 *
 * Set by the render loop and the control task, taken by the control task;
 * atomic.
 */
extern atomic_bool s_disarm_request;

/**
 * @brief The kinds of command a screen queues for the control task.
 *
 * PANEL_CMD_CLEAR is a start step's FAILSAFE CLEAR, ARM + START's
 * (servo_screen_take_clear()) or a supply's own ON (on_clear_take()): CLEAR
 * on the control page while SAFE; see apply_clear_cmd().
 */
typedef enum {
    PANEL_CMD_MOTOR = 0,  /**< MOTOR & ESC: an arm, a disarm, a throttle */
    PANEL_CMD_SERVO,      /**< SERVO: an arm, a disarm, a position       */
    PANEL_CMD_OUTPUTS,    /**< OUTPUTS: the protocols and their pins     */
    PANEL_CMD_SUPPLY,     /**< the supply's set points and its switch    */
    PANEL_CMD_PROG5V,     /**< the programming ports' 5V switch          */
    PANEL_CMD_CLEAR       /**< CLEAR on the control page                 */
} panel_cmd_kind_t;

/** @brief A screen's command, app_main to the control task over s_cmd_q. */
typedef struct {
    panel_cmd_kind_t kind;  /**< Which of the fields below is used. */
    /** @brief PANEL_CMD_MOTOR: the MOTOR & ESC screen's command. */
    motor_cmd_t      motor;
    /** @brief PANEL_CMD_SERVO: the SERVO screen's command. */
    servo_cmd_t      servo;
    outbind_t        bind;   /**< PANEL_CMD_OUTPUTS: the protocols and their pins */
    supply_cmd_t     supply; /**< PANEL_CMD_SUPPLY: set points and the switch */
    /** @brief PANEL_CMD_OUTPUTS: the binding's number, from 1 (cmd_queue.h). */
    uint32_t         outputs_seq;
    /** @brief Its number among the drives offered (cmdq_drive_offer()). */
    uint32_t         drive_no;
    prog5v_cmd_t     prog5v; /**< PANEL_CMD_PROG5V: the ports' 5V switch    */
    /**
     * @brief How many stops the sender had seen when it queued this.
     *
     * The queue and the stop latch cross between the two tasks
     * independently, so an arm can be queued from a gesture the sender
     * watched, and a stop be applied before that arm is drained: the arm
     * would then clear a latch that was set after it was asked for. An arm
     * carrying a count that is no longer current is out of date and is
     * dropped.
     */
    uint32_t         stops;
    /** @brief And how many of them an operator pressed, for the words of a
     *  refusal (cmd_say.h). */
    uint32_t         pressed;
    /** @brief And how many times it had been told to let go; see s_lets_go. */
    uint32_t         lets_go;
    /** @brief And how many STOP latches their reset had released
     *  (s_stop_resets): an arm or an ON of the supply or the ports' 5V
     *  queued while a STOP stood is not applied after the release. */
    uint32_t         resets;
    /** @brief And how many times the supply's output had been asked off; see
     *  s_supply_offs. */
    uint32_t         supply_offs;
    /** @brief And how many times the ports' 5V had been asked off
     *  (s_prog5v_offs): an ON queued before an OFF is not applied after
     *  it. */
    uint32_t         prog5v_offs;
    /** @brief And how many edits the PD mini's wiring had had
     *  (s_pdmini_edits): an ON queued before an edit on SETUP is not applied
     *  after it, even one undone since. */
    uint32_t         pdmini_edits;
    /** @brief And how many errors had been found (s_errors_found), for an ON
     *  of a supply, an ARM and what drives.  This count and pdmini_edits are
     *  those before the hold completed: an ON or an ARM that waited for the
     *  failsafe's CLEAR or a start's steps is refused for what came in the
     *  wait. */
    uint32_t         errors;
    /** @brief PANEL_CMD_CLEAR: of a supply's own ON, written with FAULT 01
     *  alone (start_clear.h). */
    bool             clear_alone;
    /** @brief PANEL_CMD_CLEAR: start_clear_withdrawn() as it was queued. */
    uint32_t         clear_withdrawn;
    /**
     * @brief And what the render side knew of the touch stream when it queued
     *        this: how many times it had dropped the screens' gestures for a
     *        loss (s_loss_gen); consumed_seq is the number of the last event
     *        it had taken off s_touch_q.
     *
     * An arm completes a hold, and a hold that completed on a
     * contact whose events went missing is an arm the operator may not
     * have made.  The render side cancels what it still holds when it
     * finds a loss, but an arm already handed over is past its reach, so
     * the control task compares these when it takes the arm and watches
     * it until the render side has seen the bench armed; see
     * touch_loss.h.  Only an arm: a loss makes no throttle or position
     * suspect, and a disarm is never dropped.
     */
    uint32_t         loss_gen;
    /**
     * @brief The number of the last touch event the render side had taken off
     *        s_touch_q.
     */
    uint32_t         consumed_seq;
} panel_cmd_t;

/**
 * @brief Whether a command is an ARM, MOTOR & ESC's or SERVO's.
 * @param pc the command
 * @return true for an ARM
 */
static inline bool panel_cmd_arms(const panel_cmd_t *pc)
{
    return (pc->kind == PANEL_CMD_MOTOR && pc->motor.kind == MOTOR_CMD_ARM)
           || (pc->kind == PANEL_CMD_SERVO
               && pc->servo.kind == SERVO_CMD_ARM);
}

/**
 * @brief A press the control task's own hit test did not see: the router's
 *        backstop STOP.
 *
 * Set by the render loop, taken by the control task; atomic.
 */
extern atomic_bool s_stop_request;

/**
 * @brief The s_touch_q number of a counted STOP, 0 for none.
 *
 * Written by the control task, cleared by the render loop too; atomic.
 */
extern atomic_uint s_stop_counted;

/**
 * @brief Times the panel has been told to let go: a disarm or a release of the
 *        servo's pin.
 *
 * Written by the render loop, read by the control task and the render loop;
 * atomic.
 */
extern atomic_uint s_lets_go;

/**
 * @brief STOP latches released by their reset (stop_reset_service()); a
 *        command queued before the latest release drives nothing after it.
 *
 * Written by the control task, read by the control task and the render loop;
 * atomic.
 */
extern atomic_uint s_stop_resets;

/**
 * @brief The ARMs dealt with, taken or refused, counted after the snapshot
 *        that shows what became of them (arms_taken_publish()); with
 *        s_arms_sent (panel_render.c) the flash gates count an ARM still in
 *        the queue (arm_live_or_coming()).
 *
 * Written by the control task, and by the render loop for an ARM a full queue
 * drops, read by the render loop, `blec` and the Bluetooth host task; atomic.
 */
extern atomic_uint s_arms_taken;

/**
 * @brief The screens' commands, panel_cmd_t.
 *
 * Queue, made before the tasks start: the render loop sends, the control task
 * takes; a full one drops its oldest (send_cmd()).
 */
extern QueueHandle_t s_cmd_q;
