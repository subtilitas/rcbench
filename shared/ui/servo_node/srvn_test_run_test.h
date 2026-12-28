/**
 * @file
 * @brief The test seam of srvn_test_run.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "srvn_test_run.h"

/**
 * @brief The CSV's header row.
 * @param cfg The run's settings.
 * @param buf Receives it.  @param n Its size.
 * @return The length.
 */
size_t snt_csv_header(const snt_cfg_t *cfg, char *buf, size_t n);

/**
 * @brief Report line @p i of the run, in the language showing.
 * @param t   The run.
 * @param i   The line, from 0.
 * @param buf Receives it.  @param n Its size.
 * @return false past the last line.
 */
bool snt_report_line(const snt_t *t, unsigned i, char *buf, size_t n);

/**
 * @brief The commands a state holds the run's channels at.
 * @param t   The run.
 * @param out Receives RCNODE_SRV_CH commands; RCNODE_CMD_NONE for the
 *            channels outside the run.
 */
void snt_commands(const snt_t *t, uint16_t *out);
