/**
 * @file panel_rnode.h
 * @brief The glue the Bluetooth LE clients share on the panel: for every
 *        client the Bluetooth state as its controller takes it; for the
 *        rcnode roles (panel_pnode.c, panel_bal.c, panel_ang.c, panel_srv.c)
 *        the console lines of SCAN, BIND, UNBIND and NAME, NODE ROLE's
 *        write, the frame task's check of a scan before it goes to the
 *        `blec` task, and the bind and the node's own name kept in SETUP.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "rnode_ctl.h"
#include "settings.h"
#include "ui_text.h"

/**
 * @brief The panel's Bluetooth state as the controllers take it.
 * @return The state.
 */
imu_radio_t panel_rnode_radio(void);

/**
 * @brief The console line of a scan request.
 * @param tag     The role's console tag.
 * @param r       The answer.
 * @param refused Scans refused while ARMED so far.
 */
void panel_rnode_log_scan(const char *tag, rnode_scan_t r, uint32_t refused);

/**
 * @brief The console line of a bind request.
 * @param tag  The role's console tag.
 * @param c    The core, after the request.
 * @param i    The index asked for.
 * @param ok   Whether it bound.
 * @param addr The role's bound address.
 * @param name The role's bound name.
 */
void panel_rnode_log_bind(const char *tag, const rnode_ctl_t *c, uint8_t i,
                          bool ok, const char *addr, const char *name);

/**
 * @brief The console line of an unbind request.
 * @param tag The role's console tag.
 * @param ok  Whether it unbound.
 * @param was The address bound before.
 */
void panel_rnode_log_unbind(const char *tag, bool ok, const char *was);

/**
 * @brief The console line of a NAME request.
 * @param tag The role's console tag.
 * @param r   The answer.
 */
void panel_rnode_log_name(const char *tag, ncl_req_t r);

/**
 * @brief NODE ROLE's command on the `blec` task: the ROLE write asked of
 *        the core (rnode_role()), with its console line.
 * @param tag   The role's console tag.
 * @param c     The core.
 * @param role  RCNODE_ROLE_* picked.
 * @param armed The bench is ARMED, or a switch to ARMED waits.
 */
void panel_rnode_role(const char *tag, rnode_ctl_t *c, uint8_t role,
                      bool armed);

/**
 * @brief The frame task's check of a command before it goes to the `blec`
 *        task: a scan while ARMED, or before Bluetooth can scan (starting,
 *        no sync, a failed C6), is refused with its text on the band.
 * @param cmd       The command.
 * @param armed     The bench is ARMED.
 * @param link      The role's link state (rnode_link_t's first values).
 * @param armed_txt The band's text for a scan while ARMED.
 * @param off_txt   The band's text for a scan without Bluetooth.
 * @return true when the command goes on.
 */
bool panel_rnode_pass(const rnode_cmd_t *cmd, bool armed, uint8_t link,
                      ui_text_id_t armed_txt, ui_text_id_t off_txt);

/**
 * @brief The bind and the node's own name kept in SETUP, each with a save
 *        asked.  A bind that ended goes in first, ADDR before NAME: each
 *        write posts both, and a post of the old address with the new
 *        count would unbind the node.  The node's own name goes into BOUND
 *        NODE's text while SAFE, so it shows while the node is away.
 * @param v        The frame's part of the view the `blec` task published.
 * @param seq      The binds the `blec` task counted.
 * @param kept     The binds the frame task kept in SETUP; updated.
 * @param armed    The bench is ARMED.
 * @param addr_id  SETUP's text of the bound address.
 * @param name_id  SETUP's text of the bound name.
 */
void panel_rnode_keep(const rnode_view_t *v, uint32_t seq, uint32_t *kept,
                      bool armed, setting_text_id_t addr_id,
                      setting_text_id_t name_id);
