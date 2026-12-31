/**
 * @file
 * @brief The SUPPLY and PROG_SUPPLY pages (0x2A, 0x39): the PD mini on its
 *        UART (universal asynchronous receiver-transmitter) and the switch
 *        of the programming ports' own supply.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LINK_PAGES_SUPPLY_H
#define RCBENCH_LINK_PAGES_SUPPLY_H

/** @brief The first minor that serves SUPPLY. */
#define LINK_MINOR_SUPPLY 3u

/** @brief The first minor whose SUPPLY finds the module's rate itself, BAUD
 *         7, and has BAUD_FOUND and RESET. */
#define LINK_MINOR_SUPPLY_BAUD 4u

/**
 * @brief The first minor whose SUPPLY page holds the panel's OFF of a supply
 * a programming port holds back from the module while the port writes to the
 * servo's memory, SUPPLY_PAGE_WRITE_WAIT_MS at most, and refuses the port's
 * ON after that OFF until the port lets go; and whose HITEC page takes
 * LINK_HT_W_CMD_MORE.
 *
 * An older minor switches the module off at the panel's OFF, whatever the
 * port does, takes the port's ON after it, and refuses a HITEC command with
 * the bit with LINK_NACK_BAD_VALUE.
 */
#define LINK_MINOR_PORT_CUT 31u

/**
 * @brief The first minor with the PROG_SUPPLY page (LINK_PAGE_PROG_SUPPLY):
 * the switch of the programming ports' own supply on a board that has one
 * (the rbmod carrier's GPIO 21, the enable of its 5V buck M7).
 *
 * An older minor refuses the page with LINK_NACK_BAD_PAGE; the panel reads
 * and writes it from 4.32 only.
 */
#define LINK_MINOR_PROG_SUPPLY 32u

/* --- the SUPPLY page (protocol 4.3): a WeAct PD Power Mini V1 Buck on a
 *     PIO UART the IOmcu runs on two of its pins (shared/bench/
 *     pdmini.h).
 *
 *     ENABLE to BAUD are its wiring, one frame: 1 to drive it, the GPIO the
 *     UART transmits on (to the module's DM) and receives on (its DP), and
 *     the module's UART Baudrate setting, 0 to 6 for 9600 to 460800 baud,
 *     or 7 (protocol 4.4) to find it: the UART steps to the next rate
 *     after every WHO_AM_I without a valid answer, until a module has
 *     answered once, and BAUD_FOUND says which rate is in use.
 *
 *     RESET, written alone as 1 with OUTPUT 0, restarts the module
 *     (SYSTEM_RESET) once it has answered and its output reads off; it
 *     reads 0.
 *     Refused with BAD_VALUE: a pin that is reserved, bound to an output or
 *     the other pin, a baud out of range, or any change while the output is
 *     asked on or may be on (FLAGS bit 6).  The pins it takes are no
 *     output's while it holds them.
 *
 *     Protocol 4.5: a change while a module has answered is acknowledged
 *     and waits, ENABLE to BAUD reading the wiring in force and FLAGS bit 8
 *     set, for a state read of the module sent after it -- at most about
 *     1.2s.  That read showing the output off takes it; on, or failed,
 *     refuses it: bit 8 clears and bit 9 sets until the next wiring write.
 *     Such a change comes alone, without OUTPUT to SET_MA, and an ON is
 *     refused with BAD_VALUE while one waits.
 *
 *     OUTPUT to SET_MA are what it is to do, one frame: 1 for the output
 *     on, the set points in mV and mA, clamped to the module's 1 to 20V
 *     and 0.05 to 3A.  An ON is refused with NOT_ARMED without a live
 *     heartbeat, and the output goes off when the heartbeat stops.
 *
 *     Protocol 4.31: an OFF written while a programming port holds the
 *     page (bit 11) and writes to the servo's memory reads 0 at once and
 *     reaches the module when the write ends, 10000ms after the OFF at the
 *     latest; the heartbeat lost or the link silent switches it off at
 *     once.  From such an OFF until the port lets go of the page, the
 *     port's own ON is refused.
 *
 *     FLAGS onwards are read only, what the module last said: bit 0
 *     online, bit 1 output on, bits 3..2 the mode (0 normal, 1 constant
 *     current, 2 overcurrent), bit 4 an output that would not switch,
 *     bit 5 set points that would not take, bit 6 an output that is on or
 *     may be -- read on, an ON not yet confirmed, or an OFF owed to a
 *     module that stopped answering, bit 7 an output the module switched
 *     off by itself, held off until OUTPUT is written 0, bit 8 a wiring
 *     change waiting for its state read and bit 9 one refused by it
 *     (4.5), bit 10 an output switched off because its input read under
 *     the set point and 500mV on 2 input reads in a row, held off until
 *     OUTPUT is written 0 (4.5), bit 12 an input voltage read 1500ms ago
 *     or earlier (LINK_SP_INPUT_OLD);
 *     the output's voltage and current, the set points read back from it,
 *     the input's state and voltage, and the counts of readings taken and
 *     of transactions that failed, modulo 65536.
 *
 *     The wiring is kept in the IOmcu's flash and driven at boot with
 *     the output off, so a module left on is switched off after a restart;
 *     the command is not kept. */
enum {
    LINK_SP_ENABLE    = 0, /**< 1: a module on the wiring below */
    LINK_SP_TX_PIN    = 1, /**< the IOmcu's TX GPIO */
    LINK_SP_RX_PIN    = 2, /**< its RX GPIO */
    LINK_SP_BAUD      = 3, /**< the rate's code */
    LINK_SP_OUTPUT    = 4, /**< 1 asks the output on, 0 off */
    LINK_SP_SET_MV    = 5, /**< the voltage asked, mV */
    LINK_SP_SET_MA    = 6,   /**< the current limit asked, mA */
    LINK_SP_FLAGS     = 7,   /**< read only from here */
    LINK_SP_V_MV      = 8,   /**< the output's voltage, mV */
    LINK_SP_I_MA      = 9,   /**< the output's current, mA */
    LINK_SP_SET_MV_RB = 10,  /**< the voltage set, read back, mV */
    LINK_SP_SET_MA_RB = 11,  /**< the current limit read back, mA */
    LINK_SP_IN_STATE  = 12,  /**< what feeds the input: 4 QC, 5 PD, 6 DC */
    LINK_SP_VIN_MV    = 13,  /**< the input's voltage, mV */
    LINK_SP_SAMPLES   = 14,  /**< readings taken, modulo 65536 */
    LINK_SP_ERRORS    = 15,   /**< transactions failed, modulo 65536 */
    LINK_SP_BAUD_FOUND = 16,  /**< protocol 4.4: the rate in use, 0..6, 7 none */
    LINK_SP_RESET     = 17,   /**< protocol 4.4: write 1 to restart the module */
    LINK_SP_COUNT     = 18,
};
#define LINK_SP_ONLINE  0x01u  /**< FLAGS bit 0: the module answers */
#define LINK_SP_ON      0x02u  /**< FLAGS bit 1: the output is on */
#define LINK_SP_MODE(f) (((f) >> 2) & 3u)  /**< FLAGS bits 3..2: 0 normal, 1 constant current, 2 overcurrent */
#define LINK_SP_STUCK   0x10u  /**< FLAGS bit 4: an output that would not switch */
#define LINK_SP_SET_STUCK 0x20u  /**< FLAGS bit 5: set points that would not take */
#define LINK_SP_LIVE      0x40u  /**< FLAGS bit 6: the output is on or may be */
#define LINK_SP_TRIPPED   0x80u  /**< FLAGS bit 7: the module switched the output off by itself */
#define LINK_SP_WIRE_WAIT    0x100u  /**< protocol 4.5 */
#define LINK_SP_WIRE_REFUSED 0x200u  /**< protocol 4.5 */
#define LINK_SP_SAGGED       0x400u  /**< protocol 4.5 */
/**
 * @brief Protocol 4.13: a programming port holds OUTPUT, SET_MV and SET_MA.
 *
 * A write of them is refused unless it leaves OUTPUT 0 and SET_MV no higher.
 */
#define LINK_SP_PORT         0x800u
/**
 * @brief FLAGS bit 12: VIN_MV was read 1500ms ago or earlier.
 *
 * The module answers its other requests and not the input's.  VIN_MV keeps
 * the last reading, which the set points' caps go by; 0 there means not read
 * and would lift them.  An IOmcu that does not know the bit reads 0: the age
 * is not known then.  An older panel ignores it, so it has no minor.
 */
#define LINK_SP_INPUT_OLD    0x1000u

/* --- the PROG_SUPPLY page (protocol 4.32): the programming ports' own
 *     supply, on a board that switches one with a pin of the IOmcu (the
 *     rbmod carrier: GPIO 21, the enable of its 5V buck M7).  It follows the
 *     SUPPLY page's rules for a programming port:
 *
 *     OUTPUT  1 switches the supply on, 0 off.  ON is refused with
 *             LINK_NACK_NOT_ARMED without a live heartbeat, and with
 *             LINK_NACK_BAD_VALUE on a board without the switch and while a
 *             programming port holds the supply (FLAGS bit 2).  OFF is
 *             always taken; while a port writes to the servo's memory it is
 *             held back from the pin until the write ends,
 *             SUPPLY_PAGE_WRITE_WAIT_MS at most (FLAGS bit 3), and the
 *             port's own ON is refused after it until the port lets go.
 *             The IOmcu switches the supply off on its own when the
 *             heartbeat or the link goes, and at start.  An OFF waits for
 *             the end of a frame a port has on the wire,
 *             SUPPLY_PAGE_OFF_WAIT_MS at most.  Not kept.
 *     FLAGS   read only: bit 0 the board has the switch, bit 1 the pin
 *             drives the supply on, bit 2 a programming port holds it,
 *             bit 3 the panel's OFF waits for a port's write.
 *     PIN     read only: the GPIO that switches it, LINK_PS_NO_PIN without.
 *     MV      read only: the voltage it gives, in mV, 0 without.
 *     PANEL   1 written alone: the panel knows the page.  Refused with
 *             LINK_NACK_NOT_ARMED without a live heartbeat, LINK_NACK_BAD_VALUE
 *             for any other value.  A programming port gets the supply only
 *             while it reads 1; the heartbeat lost sets it 0.  A panel
 *             before 4.32 never writes it, so its ports never get the
 *             supply. */
enum {
    LINK_PS_OUTPUT = 0,   /**< 1 asks the supply on, 0 off */
    LINK_PS_FLAGS  = 1,   /**< read only from here to MV */
    LINK_PS_PIN    = 2,   /**< the GPIO, or LINK_PS_NO_PIN */
    LINK_PS_MV     = 3,   /**< the voltage it gives, mV */
    LINK_PS_PANEL  = 4,   /**< 1: the panel knows the page */
    LINK_PS_COUNT  = 5,
};
#define LINK_PS_FITTED 0x01u  /**< the board has the switch               */
#define LINK_PS_ON     0x02u  /**< the pin drives the supply on           */
#define LINK_PS_PORT   0x04u  /**< a programming port holds it            */
#define LINK_PS_HELD   0x08u  /**< the panel's OFF waits for a port write */
#define LINK_PS_NO_PIN 0xFFu  /**< PIN of a board without the switch      */

#endif /* RCBENCH_LINK_PAGES_SUPPLY_H */
