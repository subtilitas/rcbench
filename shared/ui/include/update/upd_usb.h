/**
 * @file
 * @brief UPDATES' rows for the parts the panel does not update: the servo
 *        node and the angle node.  Each bound node has a row that says how
 *        it is updated, over USB with the web flasher, and which version it
 *        reported while it is linked.
 *
 * The servo node's update over Bluetooth LE is not offered.  A row is
 * information: it takes no press and has no control.  The application hands
 * UPDATES one view per node (upd_usb_set()) every frame, as it does for the
 * wireless devices (upd_dev.h); a node that is not bound has no row.
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_UPD_USB_H
#define RCBENCH_UPD_USB_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "fw_version.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The nodes that have a row, in the order of the rows. */
typedef enum {
    UPD_USB_SERVO = 0, /**< the servo node, bound on SETUP > WIRELESS */
    UPD_USB_ANGLE,     /**< the angle node, bound there too             */
    UPD_USB_COUNT,     /**< the count of rows                            */
} upd_usb_id_t;

/** @brief The board number the servo node's INFO names for the servo
 *         node(9x): 9 servo ports and a rail of its own. */
#define UPD_USB_BOARD_9X 4u

/** @brief What a row shows of its node. */
typedef struct {
    bool         bound; /**< an address is kept: the row stands          */
    bool         known; /**< the node is linked and reported a version   */
    uint8_t      board; /**< the board its INFO named, 0 while unread    */
    fw_version_t running; /**< the version it reported; meaningful with
                               known                                      */
} upd_usb_view_t;

/** @brief Bytes of a row's version text, the terminator included. */
#define UPD_USB_VER_MAX 24

/**
 * @brief Hand a row what to show.  A view that differs from the one shown
 *        draws UPDATES anew; the same view again does not.
 * @param id the node
 * @param v  the view; NULL or an id out of range does nothing
 */
void upd_usb_set(upd_usb_id_t id, const upd_usb_view_t *v);

/** @brief Every row empty: the panel's start and the tests. */
void upd_usb_reset(void);

/**
 * @brief What a row shows.
 * @param id the node
 * @return the view; the servo node's for an id out of range
 */
const upd_usb_view_t *upd_usb_view(upd_usb_id_t id);

/**
 * @brief The rows that stand: the bound nodes, in order.
 * @param out the node of each row, UPD_USB_COUNT entries at most; NULL
 *            counts only
 * @return how many rows stand, 0 to UPD_USB_COUNT
 */
unsigned upd_usb_shown(upd_usb_id_t *out);

/**
 * @brief A row's name in the language shown: the servo node(9x) by its own
 *        name once its INFO says so.
 * @param id the node
 * @return the text
 */
const char *upd_usb_name(upd_usb_id_t id);

/**
 * @brief A row's version text.
 * @param id  the node
 * @param out the text: the version the node reported, or "-"
 * @param n   bytes of @p out
 */
void upd_usb_ver(upd_usb_id_t id, char *out, size_t n);

/** @brief The word at the right of a row: how the node is updated.
 *  @return the text, in the language shown */
const char *upd_usb_tag(void);

/** @brief The line under a row's name: where the update is done.
 *  @return the text, in the language shown */
const char *upd_usb_where(void);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_UPD_USB_H */
