/**
 * @file link_pages_power.h
 * @brief The POWER page (0x43, protocol 4.41): the servo rail's master
 *        switch and the 9 port switches of the remote servo node's IOmcu
 *        (board 3).
 *
 * Included by link_pages.h.  The rules in code are shared/outputs/
 * power_page.h; docs/Link.md describes the page.  Only board 3 serves it:
 * an IOmcu of board 1 or 2 refuses it with LINK_NACK_BAD_PAGE.
 *
 *   RAIL       0 or 1: the master rail switch as asked.  Written by the
 *              panel.  1 wants a live heartbeat (LINK_NACK_NOT_ARMED), the
 *              INA3221s' critical limits written (LINK_NACK_BUSY) and a chip
 *              of the A4 stepping (LINK_NACK_NOT_ARMED).  0 is always taken
 *              and reads 0 at once; while a programming session writes to
 *              the servo's memory its port stays on until the write ends,
 *              10000ms at most, and PORT_ON shows it.  A programming
 *              session switches RAIL and its own PORT_WANT bit itself for
 *              its power cycles; while it holds the port a write that
 *              would switch that port on is refused (LINK_NACK_BUSY), and
 *              so is a new PORT_WANT bit while the session runs the rail
 *              at another voltage.
 *   FITTED     bit k: a power switch on port k.  0 on a carrier without
 *              them, where every port follows the rail.  Read only.
 *   PORT_ON    bit k: port k on as driven, a port held on for a write
 *              included.  Read only.
 *   PORT_WANT  bit k: the panel asks for port k.  A new bit wants a live
 *              heartbeat (LINK_NACK_NOT_ARMED); a bit for a port whose
 *              output is bound as a throttle is refused
 *              (LINK_NACK_BAD_VALUE).  Clearing bits is always taken.
 *   TRIPPED    what cut the rail, kept until the next RAIL 1:
 *              LINK_PW_TRIP_CF(k), LINK_PW_TRIP_CRIT_N, LINK_PW_TRIP_THERMAL,
 *              LINK_PW_TRIP_LIMIT.  Read only.
 *   BEC        bit k: port k read LINK_PW_BEC_MV or more at the last BEC
 *              check (rail and every port off).  Read only.
 *
 * From protocol 4.44 (LINK_MINOR_RSN9_RAIL) board 4, the rsn9 carrier,
 * serves 13 registers (LINK_PW_COUNT_RSN9): its rail is a converter with a
 * set point and a controller of its own (shared/rsn9/rsn9_rail.h).  Board
 * 3 serves the first 6 and refuses the rest with LINK_NACK_BAD_RANGE.
 *
 *   RAIL_MV    the rail's set point, LINK_PW_MV_MIN to LINK_PW_MV_MAX mV;
 *              LINK_PW_MV_DEFAULT at the start.  Written by the panel;
 *              another value is refused (LINK_NACK_BAD_VALUE).  A change
 *              while the rail runs moves it at once.
 *   STATE      the controller's state (rsn9_state_t).  Read only.
 *   REASON     the controller's last failure (rsn9_reason_t), kept until
 *              the next RAIL 1 is taken.  Read only.
 *   VIN_MV     VIN, mV.  Read only.
 *   RAIL_V_MV  RAIL as measured, mV.  Read only.
 *   HB_PAUSE   the heartbeat pause the IOmcu asks of the display (rule F8
 *              of the rsn9 integration notes): bits 15-12 a sequence that
 *              counts each request, bits 11-0 the pause in ms.  The display
 *              pauses its heartbeat once per new sequence, for at most
 *              LINK_PW_PAUSE_MAX_MS.  Read only.
 *   CHECK      the start-up tests: bits 8-0 the ports whose switch the
 *              port check found, LINK_PW_CK_CHECKED, LINK_PW_CK_MISMATCH,
 *              LINK_PW_CK_TESTED.  Read only.
 *
 * From protocol 4.45 (LINK_MINOR_PORT_BITS) boards 3 and 4 take two
 * write-only registers that change PORT_WANT bit by bit in one step, so a
 * writer does not read PORT_WANT first.  Each is written alone, one
 * register a write (LINK_NACK_BAD_RANGE otherwise); a bit past port 9 is
 * refused (LINK_NACK_BAD_VALUE).  Both read 0.  Board 3 reads 0 for
 * registers 6 to 12 too and refuses writes to them (LINK_NACK_BAD_RANGE).
 *
 *   PORT_SET   bits to add.  The write is judged as the panel's PORT_WANT
 *              write of PORT_WANT as it reads (a session's claimed bit
 *              included) with these bits added: each new bit by the same
 *              rules, the whole write refused with the same NACK when one
 *              is.
 *   PORT_CLR   bits to clear; always taken.  Clearing a session's claimed
 *              bit is the panel's OFF of that output; a port held on for a
 *              session's write stays on as for any OFF.
 *
 * RAIL 0 still switches every port off; PORT_WANT keeps its meaning.
 *
 * From protocol 4.49 (LINK_MINOR_RAIL_MA) board 4 serves ten more
 * registers (LINK_PW_COUNT_CRIT, 25 registers); board 3 refuses them
 * (LINK_NACK_BAD_RANGE).
 *
 *   RAIL_MA    (15, read only) the converter's output current limit (the
 *              TPS55285's IOUT_LIMIT) as the controller wrote it last, mA:
 *              taken from the PD contract, 500mA at least
 *              (shared/rsn9/rsn9_parts.c, rsn9_ilim_ma()); 0 before the
 *              first write.  A write that reaches it is refused with
 *              LINK_NACK_READ_ONLY.
 *   CRIT_MA k  (16 + k, k 0 to 8) port k's INA3221 critical limit in mA,
 *              the one in force: CRIT_N low cuts the converter in hardware
 *              when port k's current passes it.  A write takes 0 (back to
 *              LINK_PW_CRIT_MAX, the default) or LINK_PW_CRIT_MIN to
 *              LINK_PW_CRIT_MAX, in any bank state, whole or not at all;
 *              anything else is LINK_NACK_BAD_VALUE.  Not kept: every
 *              start is LINK_PW_CRIT_MAX on every port.
 *
 * On board 4 RAIL 1 is also refused (LINK_NACK_BAD_VALUE) without port
 * switches (SW_FITTED high, or none found by the port check) and while a
 * failed start-up test holds the controller; REASON then says why.
 * TRIPPED carries LINK_PW_TRIP_RAIL when the controller stopped the rail.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef LINK_PAGES_POWER_H
#define LINK_PAGES_POWER_H

/** @brief Registers of the POWER page. */
enum {
    LINK_PW_RAIL      = 0, /**< the master rail switch, 0 or 1          */
    LINK_PW_FITTED    = 1, /**< bit k: a switch on port k               */
    LINK_PW_PORT_ON   = 2, /**< bit k: port k on as driven              */
    LINK_PW_PORT_WANT = 3, /**< bit k: the panel asks for port k        */
    LINK_PW_TRIPPED   = 4, /**< what cut the rail, LINK_PW_TRIP_*       */
    LINK_PW_BEC       = 5, /**< bit k: port k at LINK_PW_BEC_MV or more  */
    LINK_PW_COUNT     = 6,
    LINK_PW_RAIL_MV   = 6,  /**< board 4: the set point, mV             */
    LINK_PW_STATE     = 7,  /**< board 4: the controller's state        */
    LINK_PW_REASON    = 8,  /**< board 4: its last failure              */
    LINK_PW_VIN_MV    = 9,  /**< board 4: VIN, mV                       */
    LINK_PW_RAIL_V_MV = 10, /**< board 4: RAIL as measured, mV          */
    LINK_PW_HB_PAUSE  = 11, /**< board 4: the F8 heartbeat pause asked  */
    LINK_PW_CHECK     = 12, /**< board 4: the start-up tests' result    */
    LINK_PW_COUNT_RSN9 = 13, /**< registers up to CHECK, board 4 before 4.45 */
    LINK_PW_PORT_SET  = 13, /**< boards 3 and 4 (4.45): bits to add to PORT_WANT, write only */
    LINK_PW_PORT_CLR  = 14, /**< boards 3 and 4 (4.45): bits to clear from PORT_WANT, write only */
    LINK_PW_COUNT_BITS = 15, /**< registers up to PORT_CLR (4.45) */
    LINK_PW_RAIL_MA   = 15, /**< board 4 (4.49): the converter's current limit, mA, read only */
    LINK_PW_COUNT_MA  = 16, /**< registers up to RAIL_MA, as the servo node polls them */
    LINK_PW_CRIT_MA0  = 16, /**< board 4 (4.49): port 0's critical limit, mA; port k at 16 + k */
    LINK_PW_COUNT_CRIT = 25, /**< registers up to the last port's CRIT_MA
                                  (4.49) */
};
/** @brief Port @p k's CRIT_MA register. */
#define LINK_PW_CRIT_MA(k) ((unsigned)LINK_PW_CRIT_MA0 + (unsigned)(k))
#define LINK_PW_CRIT_MIN 100u   /**< the lowest CRIT_MA, mA (RSN9_CRIT_MIN_MA) */
#define LINK_PW_CRIT_MAX 4000u  /**< the highest CRIT_MA and the default, mA (RSN9_CRIT_MA) */

/** @brief The first minor with board 4's registers 6 to 12. */
#define LINK_MINOR_RSN9_RAIL 44u
/** @brief The first minor with PORT_SET and PORT_CLR on boards 3 and 4. */
#define LINK_MINOR_PORT_BITS 45u
/** @brief The first minor with board 4's RAIL_MA. */
#define LINK_MINOR_RAIL_MA   49u

/** @brief RAIL_MV: the lowest set point, mV. */
#define LINK_PW_MV_MIN       800u
/** @brief RAIL_MV: the highest set point, mV. */
#define LINK_PW_MV_MAX       8400u
/** @brief RAIL_MV at the start, mV. */
#define LINK_PW_MV_DEFAULT   5000u
/** @brief HB_PAUSE: the longest pause the display takes, ms. */
#define LINK_PW_PAUSE_MAX_MS 500u
/** @brief HB_PAUSE: the sequence's field. */
#define LINK_PW_PAUSE_SEQ(r) ((unsigned)(r) >> 12)
/** @brief HB_PAUSE: the pause's field, ms. */
#define LINK_PW_PAUSE_MS(r)  ((unsigned)(r) & 0x0FFFu)
/** @brief CHECK: the port check has run to its end. */
#define LINK_PW_CK_CHECKED   0x0200u
/** @brief CHECK: the ports found differ from what SW_FITTED says. */
#define LINK_PW_CK_MISMATCH  0x0400u
/** @brief CHECK: every start-up test passed since the IOmcu started. */
#define LINK_PW_CK_TESTED    0x0800u
/** @brief STATE: the rail off, nothing asked (rsn9_state_t OFF). */
#define LINK_PW_STATE_OFF    0u
/** @brief STATE: the rail at its set point (rsn9_state_t RUN). */
#define LINK_PW_STATE_RUN    8u
/** @brief STATE: stopped with a reason (rsn9_state_t FAULT).  Every other
 *         value is a start, a start-up test or a retry after a block. */
#define LINK_PW_STATE_FAULT  10u

/** @brief The ports of the page: SERVO OUT 1 to 9. */
#define LINK_PW_PORTS     9u
/** @brief Every port's bit. */
#define LINK_PW_PORT_ALL  0x01FFu

/** @brief TRIPPED: channel @p k's (0 to 8) critical alert flag was read. */
#define LINK_PW_TRIP_CF(k)   ((uint16_t)(1u << (unsigned)(k)))
/** @brief TRIPPED: the INA3221s' critical alert line was low. */
#define LINK_PW_TRIP_CRIT_N  0x0200u
/** @brief TRIPPED: a switch was found in its thermal shutdown. */
#define LINK_PW_TRIP_THERMAL 0x0400u
/** @brief TRIPPED: a channel's window passed its SENSE_LIMIT. */
#define LINK_PW_TRIP_LIMIT   0x0800u
/** @brief TRIPPED: board 4's rail controller stopped the rail; REASON
 *         says why. */
#define LINK_PW_TRIP_RAIL    0x1000u

/** @brief The bus voltage at which the BEC check sets a port's bit, mV. */
#define LINK_PW_BEC_MV       500u

#endif /* LINK_PAGES_POWER_H */
