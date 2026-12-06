/**
 * @file node_ang.c
 * @brief The angle role on the Waveshare ESP32-S3-Touch-LCD-1.85
 *        (node.h): the role the board's table offers beside the power role.
 *
 * The role advertises as rcbench-ang-XXXX with role 4, answers INFO and
 * STATUS, and takes the angle role's control writes (rcnode's
 * rcnode_ctl_for_role()).  It reads no sensor yet: the QMI8658's FIFO,
 * the 20ms frames (RCNODE_T_ANG) and the calibration are the next slice's;
 * its STATUS names the sensor RCNODE_SENSOR_NONE and STREAM stays empty.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"

#if NODE_HAS_ANG

#include <stdio.h>

#include "esp_log.h"

/** @brief The log's tag. */
static const char *TAG = "ang";

/** @brief Start the role: no sensor yet. */
static void ang_start(void)
{
    ESP_LOGI(TAG, "angle role: no sensor read in this image");
}

/**
 * @brief The role's control writes: RUN and ZERO are taken and change
 *        nothing yet.
 * @param c The write.
 */
static void ang_control(const rcnode_ctl_t *c)
{
    ESP_LOGI(TAG, "control 0x%02X taken, nothing to do", (unsigned)c->op);
}

/**
 * @brief The role's status: no sensor.
 * @param s The status.
 */
static void ang_status(rcnode_status_t *s)
{
    s->sensor = RCNODE_SENSOR_NONE;
}

/**
 * @brief The role's part of INFO: none.
 * @param i The info.
 */
static void ang_info(rcnode_info_t *i)
{
    (void)i;
}

/**
 * @brief The role's part of the console line.
 * @param buf The buffer.
 * @param n   Its size.
 */
static void ang_line(char *buf, size_t n)
{
    (void)snprintf(buf, n, "no sensor");
}

/** @brief Nothing holds the node in the role.  @return false. */
static bool ang_busy(void)
{
    return false;
}

/** @brief Nothing to put to sleep. */
static void ang_sleep(void)
{
}

/**
 * @brief No timer wake: the board never sleeps on its own.
 * @param vbus_uv Receives 0.
 * @return false.
 */
static bool ang_wake(int32_t *vbus_uv)
{
    *vbus_uv = 0;
    return false;
}

const node_role_t node_role_ang = {
    .role    = RCNODE_ROLE_ANGLE,
    .word    = "ang",
    .timer_wake = false,
    .start   = ang_start,
    .control = ang_control,
    .status  = ang_status,
    .info    = ang_info,
    .line    = ang_line,
    .busy    = ang_busy,
    .sleep   = ang_sleep,
    .wake    = ang_wake,
};

#endif /* NODE_HAS_ANG */
