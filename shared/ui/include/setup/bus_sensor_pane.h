/**
 * @file
 * @brief SETUP > SENSORS > BUS SENSOR: a model's telemetry sensor on a
 *        programming port (bustel_link.h), its rows after the enable row.
 *
 * - Port: the programming port, from a list;
 * - Port 5V, on a board that switches it: a 2s hold switches it on, a tap
 *   off.  It stays on when SETUP is left while the sensor is ON, as the
 *   sensor feeds MOTOR & ESC and the log from there; the band shows it;
 * - Search: every ID once.  Without a sensor chosen the search runs by
 *   itself, and the only sensor found is taken;
 * - Sensor: the one polled, a list of those found;
 * - Reading, Power, Age, New value every, Speed: the values.  Unknown reads
 *   `--`, never 0;
 * - Bus: FrSky S.Port.
 *
 * The panel hands the sensor's feed in each frame
 * (bus_sensor_pane_set_view()) and takes the search
 * (bus_sensor_pane_take_search()).  MOTOR & ESC reads the same view.
 *
 * State of the frame task.  Pure C, host-tested in test_bus_sensor_pane.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "bustel_link.h"
#include "gfx.h"
#include "ui_setlist.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Rows after the enable row at most. */
#define BUS_SENSOR_ROWS_MAX 10

/**
 * @brief The sensor's feed, once a frame.
 * @param f The feed; NULL reads as OFF.
 */
void bus_sensor_pane_set_view(const bustel_feed_t *f);

/**
 * @brief The feed last handed in.
 * @return The feed, never NULL.
 */
const bustel_feed_t *bus_sensor_pane_view(void);

/**
 * @brief Whether Search was tapped since the last call.
 * @return true once for one tap or more.
 */
bool bus_sensor_pane_take_search(void);

/**
 * @brief The rows after the enable row.
 * @param out Receives them; NULL counts them.
 * @param max Room in @p out.
 * @return The rows; 0 while the sensor is OFF.
 */
int bus_sensor_pane_rows(const ui_setlist_custom_t **out, int max);

/**
 * @brief The state word of the entry in the left list, and its colour: OFF
 *        dim, a reading green, what waits dim, what needs the user amber.
 * @param buf Receives the words.
 * @param n   Its size.
 * @param ink Receives the colour.
 * @return @p buf.
 */
const char *bus_sensor_pane_state(char *buf, size_t n, gfx_color_t *ink);

/**
 * @brief The voltage and the current, `--` for one that is unknown.
 * @param buf Receives `23.28V 36.00A`.
 * @param n   Its size.
 * @return @p buf.
 */
const char *bus_sensor_pane_reading(char *buf, size_t n);

#ifdef __cplusplus
}
#endif
