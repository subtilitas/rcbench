/**
 * @file
 * @brief The node's one link: the first central keeps it, a second one is
 *        turned away with a reason it can show.  Pure C, under the host suite
 *        (test_nc_link); nc_ble.c runs it on NimBLE's connection events.
 *
 * | Event | Link free | Link taken |
 * | --- | --- | --- |
 * | a central connects | it is the link | it is turned away: the connection ends with NC_LINK_TAKEN, and nothing it sends is taken |
 * | a connection ends | nothing | the link's own: free again; another's: the link stands |
 *
 * The end is asked again every NC_LINK_AGAIN_MS until the connection is gone:
 * the controller may refuse it while it is busy.
 *
 * The reason names nobody.  A node that allows no second connection never
 * has one here: the controller refuses it, and the second central waits.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/** @brief No connection (NC_BLE_CONN_NONE). */
#define NC_LINK_NONE 0xFFFFu

/** @brief The HCI (host controller interface) reason a second central gets:
 *         0x14, the remote device ended the connection for low resources.  Its
 *         host reads RCNODE_DISC_TAKEN (rcnode.h). */
#define NC_LINK_TAKEN 0x14u

/** @brief The end of a second central's connection is asked again after this,
 *         ms. */
#define NC_LINK_AGAIN_MS 100u

/**
 * @brief Whether a new connection becomes the link.
 * @param link The link's handle, NC_LINK_NONE for none.
 * @param conn The new connection.
 * @return true when it does; false to end it with NC_LINK_TAKEN.
 */
static inline bool nc_link_takes(uint16_t link, uint16_t conn)
{
    return conn != NC_LINK_NONE && (link == NC_LINK_NONE || link == conn);
}

/**
 * @brief Whether an event or an access on @p conn is the link's.
 * @param link The link's handle, NC_LINK_NONE for none.
 * @param conn The connection.
 * @return true when it is; false: another central's, not taken.
 */
static inline bool nc_link_is(uint16_t link, uint16_t conn)
{
    return link != NC_LINK_NONE && link == conn;
}

/**
 * @brief Whether a read on @p conn is answered: the link's, or the host's own.
 *        NimBLE reads the value it notifies (ble_gatts_chr_updated()) with
 *        BLE_HS_CONN_HANDLE_NONE, which is NC_LINK_NONE.
 * @param link The link's handle, NC_LINK_NONE for none.
 * @param conn The connection.
 * @return true when a read on @p conn is answered.
 */
static inline bool nc_link_reads(uint16_t link, uint16_t conn)
{
    return conn == NC_LINK_NONE || nc_link_is(link, conn);
}
