/**
 * @file
 * @brief The build configuration of the servo image for the LCDWIKI ES3C28P as
 *         far as firmware/node/main/common/node.h reads it: the host suite's
 *         stand-in for ESP-IDF's generated sdkconfig.h (test_node_srv_ble).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#define CONFIG_RCNODE_BOARD_ES3C28P 1
#define CONFIG_RCNODE_ROLE_SERVO    1
