/**
 * @file node_bat.c
 * @brief The node's cell reading: the node core's (firmware/nodecore,
 *        nc_power.h) through the board's divider of 2, GPIO3 on the
 *        C6-Zero, IO9 on the ES3C28P, under the names node.h gives it.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"

#include "nc_power.h"

void node_bat_init(void)
{
    nc_bat_init();
}

uint16_t node_bat_read(void)
{
    return nc_bat_read();
}
