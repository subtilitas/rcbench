/**
 * @file node_ble_far.h
 * @brief The panel's Bluetooth side and the servo node behind it, as one
 *        object of its own: the node controller (srv_node.h), the SERVO
 *        screen's session (servo_node_link.h) and a scripted node that takes
 *        the writes, opens its card and names its arm state.
 *
 * Apart from the suite's file, since snl_rig.h and the SERVO screen's rig
 * name the same helpers.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "rcnode.h"
#include "rio_pulse.h"
#include "servo_cmd.h"
#include "servo_node_link.h"
#include "srv_node.h"
#include "srvn_screen.h"

/** @brief A frame's fields as a node behind ble_core() has them. */
typedef struct {
    uint8_t  panel;  /**< RCNODE_SRV_LINKED and on */
    uint8_t  arm;    /**< RCNODE_SRV_SAFE and on */
    uint16_t flags;  /**< RCNODE_SF_* */
    uint8_t  events; /**< RCNODE_SEV_* */
    uint16_t set_mv; /**< the set point of its power report */
} ble_core_frame_t;

/** @brief A node of its own in place of the scripted one. */
typedef struct {
    void (*write)(const rcnode_ctl_t *w); /**< a write that arrived */
    /** @brief One ms of the node and of the panel's glue. */
    void (*ms)(srv_node_t *c, uint32_t now, ble_core_frame_t *f);
    void (*sent)(void);                   /**< a frame carried the events */
    /** @brief One ms of the node with the radio gone.  @return its arm. */
    uint8_t (*alone)(uint32_t now);
} ble_core_t;

/** @brief That node from now on.  @param core It; NULL the scripted one. */
void ble_core(const ble_core_t *core);

/** @brief Whether PLANE needs the node's tunnel now (servo_run_node_need()). */
bool ble_need(void);

/** @brief The far end's clock, ms. */
uint32_t ble_now(void);

/** @brief The node's IOmcu does what @p w asks: ble_on_write()'s suite.
 *  @param w The write the node let through. */
void ble_does(const rcnode_ctl_t *w);

/** @brief The node linked and SAFE at @p t0; its card taken @p card_ms
 *         after it opened, UINT32_MAX never. */
void ble_fresh(uint32_t t0, uint32_t card_ms);

/** @brief A card is taken @p card_ms after it opened from now on. */
void ble_card(uint32_t card_ms);

/** @brief One ms: @p seq and @p st where the programming port stands.
 *  @param ask Receives what the session asks of it. */
void ble_ms(uint32_t seq, uint8_t st, rio_pulse_ask_t *ask);

/** @brief The screen's command for port @p k, its range @p range. */
void ble_post(const servo_cmd_t *c, unsigned k, const snl_range_t *range);

/** @brief Whether a run stands on the port (servo_node_runs_scope()). */
void ble_scope(bool on);
/** @brief The panel's grants (RCNODE_OP_SRV_GRANT) taken since ble_fresh(). */
unsigned ble_goes(void);
/** @brief Writes a real node refuses for the grant that stands: another
 *         port's ON, a higher set point, an ARM without its number. */
unsigned ble_past(void);
/** @brief The longest time a grant stood without its word, ms. */
uint32_t ble_quiet_ms(void);
/** @brief The words that kept a grant, over all since ble_fresh(). */
unsigned ble_words(void);
/** @brief The grant that stands; op 0 for none. */
const rcnode_ctl_t *ble_go(void);

/** @brief SAFE asked by the screen. */
void ble_safe(void);

/** @brief A request of SERVO NODE's queue, as panel_srv.c hands it on.
 *  @return whether the controller took it. */
bool ble_req(const srvn_req_t *r);

/** @brief TEST's commands, as panel_srv.c hands them on. */
void ble_cmd(const uint16_t *cmd);

/** @brief Each write the node took goes to @p fn; NULL none. */
void ble_on_write(void (*fn)(const rcnode_ctl_t *w));

/** @brief The node's rail and ports in its frames. */
void ble_power(bool rail, uint16_t ports);

/** @brief A write is answered this many ms after it went, 0 at once. */
void ble_write_ms(uint32_t ms);

/** @brief The bond of the link, which stays up without it. */
void ble_bond(bool on);

/** @brief The node's IOmcu answers nothing: the node goes SAFE.
 *  @param lost It does not. */
void ble_iomcu_lost(bool lost);

/** @brief The controller's errors. */
uint32_t ble_errors(void);

/** @brief The controller's view of the node now. */
void ble_view(srv_view_t *out);

/** @brief The panel's STOP latched, or lifted. */
void ble_stop(bool on);

/** @brief The radio gone: no write arrives; the node goes SAFE by itself
 *         300ms after the last KEEPALIVE. */
void ble_cut(void);

/** @brief The node's arm state, RCNODE_SRV_*. */
uint8_t ble_arm(void);

/** @brief The session. */
const snl_t *ble_session(void);

/** @brief SRV_CMD writes the node took. */
unsigned ble_cmds(void);

/** @brief ARM cards the node opened. */
unsigned ble_cards(void);
