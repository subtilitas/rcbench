/**
 * @file
 * @brief The servo node(9x)'s bring-up words in the IOMCU_CONSOLE build of
 *        IOMCU_BOARD=rsn9 (docs/BenchConsole.md, "The rsn9 carrier's
 *        bring-up"):
 *
 *   `rsn9 status`                the controller, the pins and the cut
 *   `rsn9 status kv`             the same as one key=value line (rsn9_kv.h)
 *   `rsn9 scan`                  both I2C buses, the expected addresses marked
 *   `rsn9 adc [avdd MV]`         VIN and RAIL raw and in mV; ADC_AVDD set
 *   `rsn9 rail V|off`            the rail at a set point through POWER
 *   `rsn9 port 1-9 on|off`       one port at a time through POWER
 *   `rsn9 test f7|f8|f9a|f9b|ports|all`  start-up tests with their times
 *
 * `rail` and `port` are POWER page writes: they take the page's rules as a
 * panel's write does (a live heartbeat, a chip of the A4 stepping, the
 * port switches, no throttle on the port).  `test` takes the same rules,
 * the bank SAFE and RAIL 0.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RSN9_CONSOLE_H
#define RSN9_CONSOLE_H

#include <stdbool.h>

#include "link_dev.h"

/**
 * @brief The link device the words write the POWER page through.
 * @param dev the IOmcu's link device
 */
void rsn9_console_init(const link_dev_t *dev);

/**
 * @brief A console line that starts with `rsn9`.
 * @param ctx unused
 * @param tok the line's tokens
 * @param n   how many
 * @return true when the line was one of these words
 */
bool rsn9_console_line(void *ctx, char **tok, unsigned n);

/**
 * @brief One pass: the end of a test run, reported once.
 */
void rsn9_console_pass(void);

#endif /* RSN9_CONSOLE_H */
