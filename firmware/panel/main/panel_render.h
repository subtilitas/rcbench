/**
 * @file panel_render.h
 * @brief panel_render.c: the render loop's services, the touch drain and the
 *        queueing of commands.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "dial_ctl.h"
#include "out_bind.h"
#include "shot_gate.h"
#include "ui_screen.h"

/**
 * @brief s_stop_resets as the render loop's frame began; the commands it
 *        flushes carry this.
 *
 * Render loop only.
 */
extern uint32_t s_render_resets;

/**
 * @brief The snapshot's pressed STOPs as the render loop's frame began; the
 *        commands it flushes carry this.
 *
 * Render loop only.
 */
extern uint32_t s_render_pressed;

/**
 * @brief Step the count of errors the programmers' starts are stamped with
 *        (cmd_asked_step()): once a frame, before their services and before
 *        the frame's touch events.  Render loop only.
 */
void prog_asked_frame(void);

/** @brief Serve the servo programmer's model, once a frame on app_main. */
void kst_ui_service(void);

/** @brief The Hitec programmer's model, once a frame on app_main. */
void hitec_ui_service(void);

/** @brief The ESC programmer in the render loop: fed, and its commands queued. */
void esc_ui_service(void);

/** @brief Programming for YGE ESCs in the render loop: fed, its commands
 *         queued, and its card requests handed to the log task. */
void yge_ui_service(void);

/** @brief Touch events lost from s_touch_q, counted.  Render loop only. */
extern unsigned s_tq_lost;

/**
 * @brief Whether the supply's output is on, or an ON for it waits in the
 *        queue.
 * @return true while the output is on or an ON waits in the queue
 */
bool supply_live_or_coming(void);

/**
 * @brief Whether the bench is ARMED, an arm waits for the line to settle,
 *        or an ARM is queued and not yet dealt with (flash_gate_arm()):
 *        flash_gate_open()'s armed, read at the moment it is asked, from any
 *        task but the control task.
 * @return true while armed or an arm is under way
 */
bool arm_live_or_coming(void);

/** @brief Whether the programming ports' own supply is live (s_psup_live)
 *         or an ON for it waits in the queue: what the PROG 5V box reads
 *         as an ON on its way (prog5v_box_set_on_coming()).
 *  @return true while the ports' 5V is on, owed or coming */
bool prog5v_live_or_coming(void);

/** @brief supply_live_or_coming(), the programming ports' own supply live
 *         (s_psup_live), or the PD mini's output on behind a port with its
 *         OFF owed (s_supply_port_on): what the install, update and flash
 *         gates wait on.
 *  @return true while either supply is on or coming */
bool supplies_live_or_coming(void);

/**
 * @brief Publish the supply screen's limits and set points for the control
 *        task; every frame.
 */
void publish_supply_levels(void);

/** @brief Hand a servo test's lines to the logger; every frame. */
void test_lines_service(void);

/** @brief The rotary knob's motion, taken at the start of a frame. */
typedef struct {
    int            steps;  /**< Steps turned; signed. */
    ui_screen_id_t route;  /**< The screen the knob was turned on. */
    /** @brief The router's navigation count when the motion was taken. */
    uint32_t       navigations;
    /** @brief The M5Stack Dial's detents and gestures of the frame
     *         (panel_dial_take()). */
    dial_input_t   dial;
} knob_turn_t;

/**
 * @brief Take the rotary knob's motion with the screen it was turned on and
 *        the router's navigation count; start of a frame.
 * @return the motion
 */
knob_turn_t knob_take(void);

/**
 * @brief Apply a motion taken at the start of the frame to the slider of the
 *        screen on top; end of the frame.
 * @param turn what knob_take() returned
 * @param frame_lost whether the frame lost touch events
 * @param facts the frame's facts of the bench, for Dim after's rule on the
 *        Dial's input
 */
void knob_apply(const knob_turn_t *turn, bool frame_lost,
                const shot_facts_t *facts);

/**
 * @brief Hand the screens' queued commands to the control task; once a frame.
 * @param stops_now the stop count the commands carry
 */
void flush_screen_commands(uint32_t stops_now);

bool drain_touch(uint32_t stops_now, const shot_facts_t *facts);

/**
 * @brief Once a frame, after the frame's touch: the backlight at the duty
 *        Dim after gives (screen_dim_step()), set only when it changes.
 * @param facts  this frame's facts of the screenshot gate (panel_shot_frame())
 */
void backlight_service(const shot_facts_t *facts);

/**
 * @brief Print Dim after's state on the console, one line
 *        (screen_dim_line()).  Render loop only; the console's schedule
 *        calls it once every PERF_WINDOW_FRAMES frames (panel_perf.h).
 */
void backlight_line(void);

/**
 * @brief Queue the outputs screen's choice for the control task.
 * @param b the choice
 */
void outputs_apply(const outbind_t *b);
