/**
 * @file panel_rnode.c
 * @brief The glue every rcnode role shares on the panel (panel_rnode.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_rnode.h"

#include <string.h>

#include "esp_log.h"

#include "panel_ble.h"
#include "ui_screen.h"

imu_radio_t panel_rnode_radio(void)
{
    switch (panel_ble_state()) {
    case PANEL_BLE_STARTING: return IMU_RADIO_STARTING;
    case PANEL_BLE_NO_LINK:  return IMU_RADIO_NO_LINK;
    case PANEL_BLE_NO_SYNC:  return IMU_RADIO_NO_SYNC;
    case PANEL_BLE_READY:    return IMU_RADIO_READY;
    case PANEL_BLE_OFF:
    default:                 return IMU_RADIO_OFF;
    }
}

void panel_rnode_log_scan(const char *tag, rnode_scan_t r, uint32_t refused)
{
    if (r == RNODE_SCAN_ARMED) {
        ESP_LOGW(tag, "scan refused: the bench is ARMED (%u refused)",
                 (unsigned)refused);
    } else if (r == RNODE_SCAN_NOT_READY) {
        ESP_LOGW(tag, "scan refused: node OFF, no sync or a scan runs");
    } else {
        ESP_LOGI(tag, "scan for %ums", (unsigned)BLEU_SCAN_MS);
    }
}

void panel_rnode_log_bind(const char *tag, const rnode_ctl_t *c, uint8_t i,
                          bool ok, const char *addr, const char *name)
{
    if (ok) {
        ESP_LOGI(tag, "bound %s %s", addr, name);
    } else {
        ESP_LOGW(tag, "bind of %u refused: %s, %u listed (%u refused)",
                 (unsigned)i, c->b.scanning ? "a scan runs" : "not in the list",
                 (unsigned)c->found_n, (unsigned)c->bind_refused);
    }
}

void panel_rnode_log_unbind(const char *tag, bool ok, const char *was)
{
    if (ok) {
        ESP_LOGI(tag, "unbound %s", was);
    } else {
        ESP_LOGW(tag, "unbind refused: no node bound");
    }
}

void panel_rnode_log_name(const char *tag, ncl_req_t r)
{
    if (r != NCL_REQ_OK) {
        ESP_LOGW(tag, "NAME refused: %s", r == NCL_REQ_ARMED ? "ARMED"
                 : r == NCL_REQ_BAD ? "value" : "no settings from the node");
    } else {
        ESP_LOGI(tag, "NAME to the node");
    }
}

void panel_rnode_role(const char *tag, rnode_ctl_t *c, uint8_t role,
                      bool armed)
{
    const ncl_req_t r = rnode_role(c, role, armed);
    if (r != NCL_REQ_OK) {
        ESP_LOGW(tag, "ROLE %u refused: %s", (unsigned)role,
                 r == NCL_REQ_ARMED ? "ARMED" : r == NCL_REQ_BAD
                 ? "the image runs no such role"
                 : "no settings or no image kind from the node");
    } else {
        ESP_LOGI(tag, "ROLE %u to the node: it restarts in it",
                 (unsigned)role);
    }
}

/**
 * @brief Whether Bluetooth can scan for the node: synced and no C6 fault.
 * @param link The link (rnode_link_t's first values).
 * @return false while it starts, without Bluetooth or with a failed C6.
 */
static bool bt_ready(uint8_t link)
{
    return link != RNODE_LINK_OFF && link != RNODE_LINK_STARTING
           && link != RNODE_LINK_NO_BT && link != RNODE_LINK_C6_FAILED;
}

bool panel_rnode_pass(const rnode_cmd_t *cmd, bool armed, uint8_t link,
                      ui_text_id_t armed_txt, ui_text_id_t off_txt)
{
    if (cmd->kind == RNODE_CMD_SCAN && armed) {
        ui_router_set_alert(ui_tr(armed_txt));
        return false;
    }
    if (cmd->kind == RNODE_CMD_SCAN && !bt_ready(link)) {
        ui_router_set_alert(ui_tr(off_txt));
        return false;
    }
    return true;
}

void panel_rnode_keep(const rnode_view_t *v, uint32_t seq, uint32_t *kept,
                      bool armed, setting_text_id_t addr_id,
                      setting_text_id_t name_id)
{
    if (seq != *kept) {
        *kept = seq;
        settings_set_text(addr_id, v->bound_addr);
        settings_set_text(name_id, v->bound_name);
        settings_request_save();
    }
    if (!armed && v->have_cfg && v->bound_addr[0] != '\0'
        && strcmp(v->node_name, settings_text(name_id)) != 0) {
        settings_set_text(name_id, v->node_name);
        settings_request_save();
    }
}
