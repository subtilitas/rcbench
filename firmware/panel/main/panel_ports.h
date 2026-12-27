/**
 * @file panel_ports.h
 * @brief panel_ports.c: the PROG ports and the rbmod carrier's version, for
 *        the screens.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Publish the PROG page's ports to the screens' mail box; control
 *        task.
 */
void prog_ports_publish(void);

/** @brief Tell the mail box the PROG page is gone; control task. */
void prog_ports_lost(void);

/**
 * @brief Hand the screens the hook they post their asks with; render loop.
 */
void prog_ports_init_screens(void);

/**
 * @brief Hand the screens the ports' view and the PROGRAM list's ports;
 *        render loop.
 */
void prog_ports_to_screens(void);

/** @brief An IOmcu answered: the rbmod carrier's version read (BOARD,
 *         board_rev_link.h).  Control task, before any port is read.
 *  @param board its board
 *  @param minor its protocol minor
 *  @param la    it runs the logic analyser image */
void board_rev_came_up(uint16_t board, uint16_t minor, bool la);

/** @brief The link is lost: the version is not known.  Control task. */
void board_rev_lost(void);

/** @brief The one exchange the BOARD page owes, if any.  Control task, every
 *         poll of a linked bench.
 *  @return true when the version in force changed: the ports and the watches
 *          are read again */
bool board_rev_service(void);

/** @brief The version in force to the UI: LAYOUT's choice, the roles and the
 *         port numbers kept (ui_board_rev_step()).  Render task, once a frame
 *         before a port number is read.
 *  @param live ARMED or a supply on, or either on its way
 *  @return true when a kept number or the version moved */
bool board_rev_frame(bool live);
