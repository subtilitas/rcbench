/**
 * @file
 * @brief The settings the control task goes by, published by the render loop
 *        as one set; see panel_control_settings.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_control_settings.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "outputs.h"

/** @brief Guards s_set: the set does not fit an atomic word, so it is copied
 *         under a spinlock both ways, as the phase tap's set-up is. */
static portMUX_TYPE s_set_mux = portMUX_INITIALIZER_UNLOCKED;
/** @brief The set as published, guarded by s_set_mux. */
static control_settings_t s_set;
/** @brief A setting of the set changed and is not published.  Render loop
 *         only. */
static bool s_edited = true;
/** @brief The set of this pass.  Control task only. */
static control_settings_t s_pass;

void control_settings_edited(setting_id_t id)
{
    switch (id) {
    case SET_HW_STOP:        case SET_SENSE_CLIP:     case SET_I228_SRC:
    case SET_SBUS_CH17:      case SET_SBUS_CH18:      case SET_SBUS_IN_SCALE:
    case SET_SBUS_OUT_SCALE: case SET_SBUS_ID:        case SET_SERVO_TARGET:
    case SET_OUT_RAMP:       case SET_LIPO_WATCH:     case SET_BTEL_EN:
    case SET_BTEL_PORT:      case SET_BTEL_ID:        case SET_BAL_LIMIT:
        s_edited = true;
        break;
    default:
        break;
    }
}

void control_settings_publish(void)
{
    if (!s_edited) {
        return;
    }
    s_edited = false;
    const control_settings_t w = {
        .hw_stop      = settings_get_bool(SET_HW_STOP),
        .lipo_watch   = settings_get_bool(SET_LIPO_WATCH),
        .sense_clip   = settings_get_bool(SET_SENSE_CLIP),
        .i228_node    = settings_get_int(SET_I228_SRC) == I228_SRC_SERVO_NODE,
        .sbus_ch17    = settings_get_bool(SET_SBUS_CH17),
        .sbus_ch18    = settings_get_bool(SET_SBUS_CH18),
        .sbus_in      = (uint8_t)settings_get_int(SET_SBUS_IN_SCALE),
        .sbus_out     = (uint8_t)settings_get_int(SET_SBUS_OUT_SCALE),
        .sbus_id      = (uint8_t)settings_get_int(SET_SBUS_ID),
        .btel_on      = settings_get_bool(SET_BTEL_EN),
        .btel_port    = (uint8_t)settings_get_int(SET_BTEL_PORT),
        .btel_id      = (uint8_t)settings_get_int(SET_BTEL_ID),
        .servo_target = (int16_t)settings_get_int(SET_SERVO_TARGET),
        .ramp = (uint16_t)((uint32_t)OUT_SPAN
                           * (uint32_t)settings_get_int(SET_OUT_RAMP) / 100u),
        .bal_limit    = settings_get_bool(SET_BAL_LIMIT),
    };
    taskENTER_CRITICAL(&s_set_mux);
    s_set = w;
    taskEXIT_CRITICAL(&s_set_mux);
}

void control_settings_take(void)
{
    taskENTER_CRITICAL(&s_set_mux);
    s_pass = s_set;
    taskEXIT_CRITICAL(&s_set_mux);
}

const control_settings_t *control_settings(void)
{
    return &s_pass;
}

int control_servo_target(void)
{
    taskENTER_CRITICAL(&s_set_mux);
    const int t = s_set.servo_target;
    taskEXIT_CRITICAL(&s_set_mux);
    return t;
}
