/**
 * @file
 * @brief panel_control_settings.c: the settings the control task goes by, as
 *        one set.
 *
 * The settings model is the render loop's, and its values are plain floats.
 * The render loop publishes the whole set after an edit, so the settings of
 * one edit arrive together, and the control task takes it once a pass, so one
 * pass sees one state.  No function the control task reaches reads the model
 * (test/tools/test_control_settings.py).
 *
 * SERVO's target has a second reader, control_servo_target(): an order is
 * judged against the target last published, not against the pass's.  The
 * render loop publishes before it queues an order, so that target is never
 * older than the order.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "settings.h"

/** @brief INA228 SOURCE's option SERVO NODE, the third of `i228_src`. */
#define I228_SRC_SERVO_NODE 2

/** @brief The settings the control task goes by. */
typedef struct {
    bool     hw_stop;      /**< SET_HW_STOP: a hardware stop is fitted   */
    bool     lipo_watch;   /**< SET_LIPO_WATCH: a 4S pack is the input   */
    bool     sense_clip;   /**< SET_SENSE_CLIP: range warnings           */
    bool     i228_node;    /**< SET_I228_SRC names the servo node        */
    bool     sbus_ch17;    /**< SET_SBUS_CH17                            */
    bool     sbus_ch18;    /**< SET_SBUS_CH18                            */
    uint8_t  sbus_in;      /**< SET_SBUS_IN_SCALE, an option             */
    uint8_t  sbus_out;     /**< SET_SBUS_OUT_SCALE, an option            */
    uint8_t  sbus_id;      /**< SET_SBUS_ID, an option                   */
    bool     btel_on;      /**< SET_BTEL_EN: a telemetry sensor is polled */
    uint8_t  btel_port;    /**< SET_BTEL_PORT, 0 to 3; 4 none chosen     */
    uint8_t  btel_id;      /**< SET_BTEL_ID, 1 to 28; 0 none chosen      */
    int16_t  servo_target; /**< SET_SERVO_TARGET                         */
    uint16_t ramp;         /**< SET_OUT_RAMP, 5 to 300%/s, in OUT_SPAN per
                                second: the slew of the modelled bench's
                                throttle, read while the link is down.  An
                                IOmcu that answers renders the raw command:
                                outbind_to_chan_cfg() writes no
                                LINK_CC_SLEW (docs/Safety.md)            */
    bool     bal_limit;    /**< SET_BAL_LIMIT: BASELINE's throttle is the
                                trial runs' limit (rpm_limit.h)          */
} control_settings_t;

/**
 * @brief A setting changed: the set is published by the next
 *        control_settings_publish() if the setting is one of it.  Render
 *        loop; app_main during the start-up.
 * @param id The setting.
 */
void control_settings_edited(setting_id_t id);

/**
 * @brief Publishes the set if one of its settings changed since the last
 *        call; the first call publishes always.  Before the control task
 *        starts, once a frame, and before orders are queued.  Render loop;
 *        app_main during the start-up.
 */
void control_settings_publish(void);

/** @brief Takes the published set for this pass.  Control task only: at the
 *         top of a pass. */
void control_settings_take(void);

/**
 * @brief The set this pass goes by.  Control task only.
 * @return The set control_settings_take() took.
 */
const control_settings_t *control_settings(void);

/**
 * @brief SERVO's target as last published, for the verdict on an order.  Any
 *        task.
 * @return SET_SERVO_TARGET.
 */
int control_servo_target(void);
