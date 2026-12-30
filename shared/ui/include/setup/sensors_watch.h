/**
 * @file
 * @brief What a WATCHES row of SETUP > SENSORS says and in which order its
 *        keys step, on a board whose ports and outputs have a place.
 *
 * The rows keep PORT n and OUT n: the programming port's and the output
 * channel's number on the link.  On the rbmod carrier a person reads the
 * place instead, J1-4 or J2-1 (port_name.h), and the keys run through the
 * outputs and then the ports in the order of their positions (port_order.h).
 * A channel no output has keeps its number and stands behind them.  The value
 * kept and sent stays the link's number.
 *
 * On a module, whose pins are chosen, the rows read and step as the schema
 * says.  UI task.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "settings.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The place of what WATCHES option @p option names: `J1-4`, `J2-1`.
 * @param option a SENS_W_ value
 * @param out    takes it, "" without one
 * @param n      its size, 16 for every place
 * @return false for an option with no place: a rail, the supply, a channel on
 *         no output, a channel of an output that carries several, and every
 *         option on a module
 */
bool sensors_watch_place(int option, char *out, size_t n);

/**
 * @brief The value a WATCHES row shows: ui_setlist_host_t's value().
 * @param id  the setting
 * @param out takes the place
 * @param n   its size
 * @return false for any other row, and for a value with no place
 */
bool sensors_watch_value(setting_id_t id, char *out, size_t n);

/**
 * @brief A WATCHES row stepped by place: ui_setlist_host_t's step().
 * @param id    the setting
 * @param steps the steps, negative for the one before; the list is a ring
 * @return false for any other row and on a module: nothing is stepped
 */
bool sensors_watch_step(setting_id_t id, int steps);

#ifdef __cplusplus
}
#endif
