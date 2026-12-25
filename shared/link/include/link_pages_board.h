/**
 * @file link_pages_board.h
 * @brief The BOARD page (0x50, since 4.61): which version of the rbmod
 *        carrier the IOmcu is soldered on.
 *
 * Included by link_pages.h.  V1 and V2 wire J1's four positions to the same
 * GPIOs in another order, so the version decides which GPIO programming port
 * n is on.  The IOmcu of board 2 serves the page; every other board and an
 * older IOmcu refuse it with LINK_NACK_BAD_PAGE.  The rules in code are
 * shared/outputs/board_rev.h; docs/Link.md describes the page.
 *
 * BOARD, read and written: REV, LINK_BR_V1 or LINK_BR_V2.  It is kept in the
 * IOmcu's flash; V2 with nothing kept.
 *
 * A write of the value in force is taken and changes nothing.  Another value
 * moves programming port n to the GPIO of J1 position n on that version, with
 * its slew and endpoints and a SENSE_MAP watch of it staying on their GPIO;
 * it sets every FUNC to NONE, and PROG's PWM and TARGET to 0.  It is refused
 * with LINK_NACK_BUSY while the bank is ARMED or asked to arm, while a
 * programmer or the receiver line holds a port, while the PD mini's output or
 * the ports' own supply is asked on, and while a firmware update runs; with
 * LINK_NACK_BAD_VALUE for any other number.  Refused for one of these it
 * changes nothing.  LINK_NACK_BAD_VALUE also answers a version whose pins the
 * silicon does not give: the version, the pins and the watches stay, and
 * PROG's PWM and TARGET are at 0.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef LINK_PAGES_BOARD_H
#define LINK_PAGES_BOARD_H

/** @brief The first minor with BOARD. */
#define LINK_MINOR_BOARD_REV 61u

/** @brief Registers of BOARD. */
enum {
    LINK_BR_REV = 0,   /**< the carrier's version, LINK_BR_V1 or LINK_BR_V2 */
    LINK_BR_COUNT      /**< registers                                       */
};

#define LINK_BR_V1 1u  /**< J1 positions 1 to 4 on GPIO 15, 0, 13, 14 */
#define LINK_BR_V2 2u  /**< J1 positions 1 to 4 on GPIO 0, 13, 14, 15 */

#endif /* LINK_PAGES_BOARD_H */
