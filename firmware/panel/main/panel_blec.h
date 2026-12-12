/**
 * @file panel_blec.h
 * @brief The Bluetooth LE clients on the panel: one task, `blec`, that
 *        runs every client's link through the hub (bleuart_hub.h) on the
 *        one NimBLE host (panel_ble.h).
 *
 * Every BLEC_POLL_MS (5ms) the task takes, in this order: each client's
 * values and commands from the frame task; the host stack's events
 * (panel_ble_get()), each routed by the hub to its client; the hub's
 * timers; each client's actions, each through the hub to panel_ble_do(); a device
 * update's chunks, written straight to NimBLE (panel_devupd_blec_chunks());
 * each client's view, published for the frame task.  A client is a
 * bleuart machine with its owner in its tokens (bleu_setup()).
 *
 * The clients and their owners:
 *
 * | Owner | Client | Code |
 * | --- | --- | --- |
 * | 0 | the Bluetooth IMU | panel_imu.c |
 * | 1 | the M5Stack Dial | panel_dial.c |
 * | 2 | the power node | panel_pnode.c |
 * | 3 | the balance node | panel_bal.c |
 * | 4 | a wireless device's update | panel_devupd.c |
 * | 5 | the label printer | a stub in panel_blec.c: no machine, no action |
 * | 6 | the angle node | panel_ang.c |
 * | 7 | the servo node | panel_srv.c |
 *
 * A BLEU_ACT_WRITE_EXT (bleu_send_ext()) or BLEU_ACT_WRITE_NR_EXT
 * (bleu_send_ext_nr()) carries no bytes: the task asks the action's owner
 * for them and writes them with panel_ble_write_long() or
 * panel_ble_write_long_nr().  An owner without them gets the write
 * answered as refused.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

/** @brief The Bluetooth IMU's owner: 0, the one bleu_init() gives. */
#define PANEL_BLEC_IMU 0u
/** @brief The M5Stack Dial's owner (dial_ctl.h, DIAL_BLE_OWNER). */
#define PANEL_BLEC_DIAL 1u
/** @brief The power node's owner (pnode_ctl.h, PNODE_BLE_OWNER). */
#define PANEL_BLEC_PNODE 2u
/** @brief The balance node's owner (bal_ctl.h, BAL_BLE_OWNER). */
#define PANEL_BLEC_BAL 3u
/** @brief A wireless device's update (panel_devupd.h). */
#define PANEL_BLEC_UPD 4u
/** @brief The label printer. */
#define PANEL_BLEC_PRINT 5u
/** @brief The angle node's owner (ang_node.h, ANG_BLE_OWNER). */
#define PANEL_BLEC_ANG 6u
/** @brief The servo node's owner (srv_node.h, SRV_BLE_OWNER): the last. */
#define PANEL_BLEC_SRV 7u

/**
 * @brief Start the task, once, after every client's start function.  Later
 *        calls do nothing.
 */
void panel_blec_start(void);
