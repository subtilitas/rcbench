/**
 * @file
 * @brief The PROG page (0x33): the programming ports, their pins, functions and
 *        pulses.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LINK_PAGES_PROG_H
#define RCBENCH_LINK_PAGES_PROG_H

#include <stdint.h>

/**
 * @brief The first minor that serves PROG, names a programming port in a KST
 * command and in CAP_ARM, and says in SUPPLY FLAGS that a port holds the
 * supply.
 */
#define LINK_MINOR_PROG 13u

/**
 * @brief The first minor whose PROG page has a FUNC register per port
 * (LINK_PG_FUNC0, LINK_PG_REGS 28) and the parked flag in FLAGS.
 *
 * An older minor's page has LINK_PG_REGS_V424 registers, refuses a longer read
 * with LINK_NACK_BAD_RANGE and runs every port's pin as SERVO PWM.
 */
#define LINK_MINOR_PROG_FUNC 26u

/**
 * @brief The first minor whose PROG page takes FUNC DSHOT150, DSHOT300 and
 * DSHOT600 (LINK_PG_FN_DSHOT150 on) and sets LINK_PG_F_DSHOT in FLAGS.
 *
 * An older minor refuses those values with LINK_NACK_BAD_VALUE.  4.27 is
 * SENSE_LIMIT's.
 */
#define LINK_MINOR_PROG_DSHOT 28u

/**
 * @brief The first minor whose rbmod carrier takes FUNC SERVO PWM on its
 *        programming ports.
 *
 * A port's FUNC there is NONE or SERVO PWM (board_fix.h): the servo tester
 * and the limit search drive the port's pulse.  An older carrier holds FUNC
 * at NONE and refuses SERVO PWM with LINK_NACK_BAD_VALUE, so the panel
 * offers the choice of a programming port only to 4.36 or later.
 */
#define LINK_MINOR_CARRIER_PWM 36u

/**
 * @brief The first minor whose rbmod carrier numbers its ports in the
 *        order of the connector: programming port n is J1 position 5 - n
 *        (GPIO 0, 13, 14, 15 on V2, GPIO 15, 0, 13, 14 on V1) and servo
 *        output n is J2 position 5 - n (GPIO 5, 4, 2, 1), position 1 the
 *        leftmost from the front.
 *
 * An older carrier numbers its programming ports GPIO 13, 14, 15, 0, so a
 * port number means another pin there.  The panel offers the choice of a
 * programming port on the carrier only to 4.48 or later (prog_choice.h).
 * Nothing on the wire changes shape.
 */
#define LINK_MINOR_RBMOD_PORTS 48u

/**
 * @brief The PROG page (0x33, since 4.13): the programming ports.
 *
 * A programming port is an output of its own kind with its own pin.  It is no
 * slot of the OUTPUTS page and no channel of the CHANNELS page.  While no wire
 * page (KST, HITEC) holds it, its pin carries the port's function, FUNC (from
 * 4.26; SERVO PWM on an older IOmcu): a servo pulse from the PWM (pulse-width
 * modulation) generator, switched by its bit in LINK_PG_PWM, or nothing, the
 * pin parked as an input with its pull-down.  A wire page that holds the port
 * has the pin, never both.  shared/outputs/prog_port.h holds the rules.
 *
 * Registers 0 to 3 are the page's own; LINK_PG_STRIDE registers per port
 * follow from LINK_PG_PORT0, then one FUNC register per port from
 * LINK_PG_FUNC0.  PIN, SLEW, MIN_US, MAX_US and FUNC are kept in flash;
 * PWM, TARGET and CMD are not.
 */
enum {
    LINK_PG_COUNT  = 0,  /**< read only: the ports this build has */
    LINK_PG_FLAGS  = 1,  /**< read only: bit n, port n's pin is bound to
                              the PWM generator; bit 4 + n (from 4.26),
                              port n's pin is parked (FUNC NONE); bit
                              8 + n, port n's pin is refused */
    LINK_PG_PWM    = 2,  /**< bit n: port n renders its pulse while the
                              bank is armed */
    LINK_PG_TARGET = 3,  /**< what the SERVO page's rate, sweep and hold
                              command: 0 the standard servo ports, 1 + n
                              port n; a change sets the SERVO rate to 0 */
    LINK_PG_PORT0  = 4,     /**< port 0's LINK_PG_STRIDE registers */
    LINK_PG_REGS_V424 = 24, /**< the page of an IOmcu older than 4.26 */
    LINK_PG_FUNC0  = 24, /**< from 4.26: port n's FUNC is LINK_PG_FUNC0 + n,
                              a link_pg_func_t */
    LINK_PG_REGS   = 28, /**< the page from 4.26 */
};
/**
 * @brief Register offsets of the PROG page: per-port fields and the function of
 * each port.
 */
enum {
    LINK_PG_PIN    = 0,  /**< per port: the IOmcu GPIO, or
                              LINK_PG_PIN_NONE */
    LINK_PG_CMD    = 1,  /**< the command, 0 to 1000 */
    LINK_PG_SLEW   = 2,  /**< as LINK_CC_SLEW */
    LINK_PG_MIN_US = 3,  /**< as LINK_CC_MIN_US */
    LINK_PG_MAX_US = 4,  /**< as LINK_CC_MAX_US */
    LINK_PG_STRIDE = 5,  /**< registers a port */
};
/**
 * @brief A port's function: what its pin carries while no wire page holds it.
 *
 * DSHOT150 to DSHOT600 from 4.28 (LINK_MINOR_PROG_DSHOT); an older IOmcu
 * refuses them with LINK_NACK_BAD_VALUE.
 */
typedef enum {
    LINK_PG_FN_SERVO_PWM = 0, /**< the servo pulse; a PWM pin only */
    LINK_PG_FN_NONE      = 1, /**< no driver: an input with its pull-down;
                                   any free header pin */
    LINK_PG_FN_DSHOT150  = 2, /**< plain DShot at 150kbit/s: the port's
                                   channel a throttle, a PIO state machine
                                   of its own; any free header pin */
    LINK_PG_FN_DSHOT300  = 3, /**< the same at 300kbit/s */
    LINK_PG_FN_DSHOT600  = 4, /**< the same at 600kbit/s */
    LINK_PG_FN_COUNT     = 5,
} link_pg_func_t;
/** @brief The functions an IOmcu of 4.26 and 4.27 takes. */
#define LINK_PG_FN_COUNT_V426 2u
/** @brief Whether @p fn is one of the DShot functions. */
#define LINK_PG_FN_IS_DSHOT(fn) \
    ((unsigned)(fn) - (unsigned)LINK_PG_FN_DSHOT150 \
     <= (unsigned)LINK_PG_FN_DSHOT600 - (unsigned)LINK_PG_FN_DSHOT150)
/** @brief A DShot function's bit rate in kbit/s, 0 for another function. */
#define LINK_PG_FN_KBIT(fn) \
    ((unsigned)(fn) == (unsigned)LINK_PG_FN_DSHOT150 ? 150u \
     : (unsigned)(fn) == (unsigned)LINK_PG_FN_DSHOT300 ? 300u \
     : (unsigned)(fn) == (unsigned)LINK_PG_FN_DSHOT600 ? 600u : 0u)
/** @brief Ports the page has room for. */
#define LINK_PG_PORTS_MAX 4u
#define LINK_PG_PIN_NONE  0xFFFFu  /**< a port with no pin */
/** @brief The register @p r of port @p port's block. */
#define LINK_PG_REG(port, r) \
    ((uint8_t)(LINK_PG_PORT0 + (unsigned)(port) * LINK_PG_STRIDE + (r)))
#define LINK_PG_FUNC(port) ((uint8_t)(LINK_PG_FUNC0 + (unsigned)(port)))  /**< the register that holds port @p port's function */
#define LINK_PG_F_BOUND(port)   ((uint16_t)(1u << (unsigned)(port)))  /**< the FLAGS bit of port @p port: its pin is bound to the PWM generator */
#define LINK_PG_F_PARKED(port)  ((uint16_t)(0x10u << (unsigned)(port)))  /**< the FLAGS bit of port @p port: its pin is parked (4 + n) */
#define LINK_PG_F_REFUSED(port) ((uint16_t)(0x100u << (unsigned)(port)))  /**< the FLAGS bit of port @p port: its pin is refused (8 + n) */
/** @brief From 4.28: port n's DShot driver holds its pin. */
#define LINK_PG_F_DSHOT(port)   ((uint16_t)(0x1000u << (unsigned)(port)))

#endif /* RCBENCH_LINK_PAGES_PROG_H */
