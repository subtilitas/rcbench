/**
 * @file node_bat.c
 * @brief The node's cell reading: the running role's own where it has one
 *        (the balance role reads the cell on its ADC stream), else the node
 *        core's (firmware/nodecore, nc_power.h) through the board's divider
 *        of 2, GPIO3 on the C6-Zero, IO9 on the ES3C28P.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"

#include "nc_power.h"

void node_bat_init(void)
{
    if (node_role != NULL && node_role->bat_init != NULL) {
        node_role->bat_init();
    } else {
        nc_bat_init();
    }
}

uint16_t node_bat_read(void)
{
    if (node_role != NULL && node_role->bat_read != NULL) {
        return node_role->bat_read();
    }
    return nc_bat_read();
}
