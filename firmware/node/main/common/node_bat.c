/**
 * @file node_bat.c
 * @brief The node's cell reading: the running role's own where it has one
 *        (the balance role reads the cell on its ADC stream), else the node
 *        core's (firmware/nodecore, nc_power.h) through the board's divider
 *        of 2, GPIO3 on the C6-Zero, IO9 on the ES3C28P.
 *
 * The set-up runs once per start: a timer wake that stays up (a pack on
 * the power node) set it up in its quick check already, and a second
 * adc_oneshot_new_unit() on the claimed unit fails and would leave the
 * reading at NODE_BAT_ERR.  The role a timer wake takes from RTC memory
 * is the one the full start picks: every change of role restarts the node
 * through a full start, which keeps the role in RTC memory.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"

#include "nc_power.h"

/** @brief The set-up ran in this start. */
static bool s_bat_ready;

void node_bat_init(void)
{
    if (s_bat_ready) {
        return;
    }
    s_bat_ready = true;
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
