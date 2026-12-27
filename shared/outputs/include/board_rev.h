/**
 * @file
 * @brief The BOARD page's rules on the IOmcu (link_pages_board.h): whether a
 *        write is taken, and what the PROG and SENSE_MAP pages hold after
 *        the rbmod carrier's version changed.
 *
 * Every kept value stays on its GPIO: the wires did not move.  Port n of one
 * version is port rbmod_order_port() of the other.
 *
 * Pure logic, host-tested; firmware/iomcu/src/iomcu_board.c applies it.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_BOARD_REV_H
#define RCBENCH_BOARD_REV_H

#include <stdbool.h>
#include <stdint.h>

#include "link_pages_prog.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The registers board_rev_prog() gives: from LINK_PG_PORT0 to the
 *         page's end. */
#define BOARD_REV_PROG_REGS \
    ((unsigned)LINK_PG_REGS - (unsigned)LINK_PG_PORT0)

/**
 * @brief Judges a write of the BOARD page.
 * @param off first register
 * @param n registers
 * @param in the values
 * @param rev the version in force
 * @param busy something forbids a change now (link_pages_board.h)
 * @return 0 when it is taken; LINK_NACK_BAD_RANGE off the page or for NULL,
 *         LINK_NACK_BAD_VALUE for no version, LINK_NACK_BUSY for another
 *         version while @p busy
 */
uint8_t board_rev_judge(uint8_t off, uint8_t n, const uint16_t *in,
                        uint8_t rev, bool busy);

/**
 * @brief The PROG page's ports on version @p to: each port's PIN is that
 *        version's, its CMD, SLEW and endpoints are those of the port that
 *        had the GPIO, and every FUNC is NONE.
 * @param was the PROG page on version @p from, LINK_PG_REGS registers
 * @param from the version in force
 * @param to the version wanted
 * @param out takes BOARD_REV_PROG_REGS registers, for a write at
 *            LINK_PG_PORT0
 */
void board_rev_prog(const uint16_t *was, uint8_t from, uint8_t to,
                    uint16_t *out);

/**
 * @brief Moves each SENSE_MAP watch of a programming port to the number its
 *        GPIO has on version @p to.
 * @param map the page, LINK_SM_KEPT registers
 * @param from the version in force
 * @param to the version wanted
 * @return true when a watch moved
 */
bool board_rev_watches(uint16_t *map, uint8_t from, uint8_t to);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_BOARD_REV_H */
