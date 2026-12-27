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
 * PANEL_BLEC_CLIENTS() is the one list of the clients.  The owners, the hub's
 * entries and every call of a client by its kind come from it, so a new client
 * is a line there and its own file; its `frame` function, which takes what
 * its screens need, is called in panel_frame.c.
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

#include <stdbool.h>

#include "settings.h"

/**
 * @brief The clients, in the order they are started, polled, stepped and
 *        published: X(owner, name, slots...).
 *
 * The owner becomes PANEL_BLEC_<owner>, its number the line's place from 0,
 * and is the owner of the client's machine (bleu_setup()); each client's file
 * asserts it.  The name is the client's file and prefix: panel_<name>_start()
 * and panel_<name>_blec_poll(), _event(), _step() and _publish() are called
 * for each, so a client without one of them does not link.  The slots name
 * what only some clients have (panel_blec_client_t).
 */
/// @cond X_MACRO
#define PANEL_BLEC_CLIENTS(X)                                               \
    X(IMU,   imu,    .text_changed = panel_imu_text_changed,                \
                     .setting_changed = panel_imu_settings_changed,         \
                     .set_live = panel_imu_set_live)                        \
    X(DIAL,  dial,   .text_changed = panel_dial_text_changed,               \
                     .setting_changed = panel_dial_settings_changed)        \
    X(PNODE, pnode,  .text_changed = panel_pnode_text_changed,              \
                     .setting_changed = panel_pnode_settings_changed)       \
    X(BAL,   bal,    .text_changed = panel_bal_text_changed,                \
                     .setting_changed = panel_bal_settings_changed,         \
                     .set_live = panel_bal_set_live)                        \
    X(UPD,   devupd, .text_changed = NULL)                                  \
    X(PRINT, print,  .text_changed = panel_print_text_changed,              \
                     .ext = panel_print_blec_ext)                           \
    X(ANG,   ang,    .text_changed = panel_ang_text_changed,                \
                     .setting_changed = panel_ang_settings_changed,         \
                     .set_live = panel_ang_set_live)                        \
    X(SRV,   srv,    .text_changed = panel_srv_text_changed,                \
                     .setting_changed = panel_srv_settings_changed,         \
                     .ext = panel_srv_blec_ext)
/// @endcond

/** @brief The clients' owners, PANEL_BLEC_<owner>, and their count. */
typedef enum {
/// @cond X_MACRO
#define PANEL_BLEC_OWNER(owner, name, ...) PANEL_BLEC_##owner,
    PANEL_BLEC_CLIENTS(PANEL_BLEC_OWNER)
#undef PANEL_BLEC_OWNER
/// @endcond
    PANEL_BLEC_COUNT /**< the clients */
} panel_blec_owner_t;

/** @brief Start each client's controller, with the settings loaded; app_main,
 *         before panel_blec_start(). */
void panel_blec_boot(void);

/**
 * @brief A setting changed, to each client; each takes its own.  Render loop.
 * @param id The setting.
 */
void panel_blec_settings_changed(setting_id_t id);

/**
 * @brief A string changed, to each client; each takes its own.  Render loop.
 * @param id The string.
 */
void panel_blec_text_changed(setting_text_id_t id);

/**
 * @brief Whether the bench is ARMED or an arm waits, to each client that goes
 *        by that alone.  The Dial, the power node and the servo node have a
 *        state of their own (panel_supply.c).  Control task only.
 * @param live true then.
 */
void panel_blec_set_live(bool live);

/**
 * @brief Start the task, once, after panel_blec_boot().  Later calls do
 *        nothing.
 */
void panel_blec_start(void);
