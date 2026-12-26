/**
 * @file
 * @brief What the screens call a port of the bench: the place its plug goes
 *        into first, then what the port does.
 *
 * | Board                    | Place                | Programming port       |
 * | ------------------------ | -------------------- | ---------------------- |
 * | rbmod carrier            | `J1-1`, `J2-3`       | `J1-1 PROG PORT`       |
 * | module, its pins chosen  | `GPIO 13`            | `GPIO 13 PROG PORT 1`  |
 *
 * `J1-1` is the connector as the board prints it and the position in it,
 * from the board's connector table (outbind_roles_t::conns), so on the
 * carrier it follows the version chosen on LAYOUT: GPIO 0 is J1-1 on V2 and
 * J1-2 on V1.  J1 position n is port n of the IOmcu on both versions once the
 * IOmcu has told its version (carrier_rev_known()).  Until then, as on an
 * IOmcu older than link 4.61, a port of J1 is named by its GPIO: `GPIO 15
 * PROG PORT 4`, `GPIO 15`.  J2 is the same on both versions and always has
 * its positions.
 *
 * The functions with `bench` in their name take a port or a pin of THIS
 * bench only.  A programmer's session, or its record, may be on a servo
 * node: its place goes through port_name_session(), whose port_place_t says
 * which.
 *
 * Every screen, list, footer, READY card and alert that names a port of the
 * bench takes the name here.  Text only, no drawing; UI task.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief No GPIO: the pin of a port that has none, or whose pin is not
 *         read. */
#define PORT_NAME_NO_PIN 0xFFu

/** @brief port_place_t::node of a record that does not say whether its port is
 *         the bench's or a servo node's. */
#define PORT_NAME_NODE_OPEN 0xFFu

/** @brief The bytes of the longest text of port_name_session(). */
#define PORT_NAME_SESSION_SIZE 32u

/** @brief Where a programmer's session or a record is. */
typedef struct {
    uint8_t node; /**< 1 to 9 a servo node's S1 to S9; 0 a port of the bench;
                       PORT_NAME_NODE_OPEN not said                       */
    uint8_t port; /**< the bench's programming port, 1 to 4; 0 to name
                       @p gpio alone                                      */
    uint8_t gpio; /**< its pin, PORT_NAME_NO_PIN for none                 */
} port_place_t;

/** @brief How much of a programming port's name is wanted. */
typedef enum {
    PORT_NAME_SHORT = 0, /**< `J1-1`; `PORT 1` on a module                 */
    PORT_NAME_LINE,      /**< in a line of text: `J1-1`; `GPIO 13 PROG PORT 1`
                              on a module, or `PROG PORT 1` without a pin  */
    PORT_NAME_PORT,      /**< `J1-1 PROG PORT`; `PROG PORT 1` on a module  */
    PORT_NAME_LONG,      /**< `J1-1 PROG PORT`; `GPIO 13 PROG PORT 1`, or
                              `PROG PORT 1` without a pin                  */
    PORT_NAME_OFF,       /**< its pulse off: `J1-1 PROG PORT PWM OFF`;
                              `GPIO 13 PORT 1 PWM OFF`, or `PROG PORT 1 PWM
                              OFF` without a pin                           */
    PORT_NAME_OFF_SHORT, /**< the same in 20 cells: `J1-1 PWM OFF`;
                              `PROG PORT 1 PWM OFF`                        */
} port_name_form_t;

/**
 * @brief The connector and position GPIO @p gpio is on: `J1-1`; a connector
 *        of one position by its name alone, `S3`.
 * @param board the board's identity (outbind_roles())
 * @param gpio  the pin
 * @param buf   takes it, "" for none
 * @param cap   its size, 8 for every board
 * @return true on a board with connectors that has the pin on one; false for
 *         a pin of the rbmod carrier's J1 while the version is not known
 */
bool port_name_place(uint16_t board, uint8_t gpio, char *buf, size_t cap);

/**
 * @brief The label of a position in a drawing of the connector: as
 *        port_name_place(), whether or not the version is known.  The drawing
 *        shows the version it assumes and each position's GPIO.
 * @param board the board's identity (outbind_roles())
 * @param gpio  the pin
 * @param buf   takes it, "" for none
 * @param cap   its size, 8 for every board
 * @return true on a board with connectors that has the pin on one
 */
bool port_name_position(uint16_t board, uint8_t gpio, char *buf, size_t cap);

/**
 * @brief Whether the positions of J1 are known: what a drawing of the
 *        carrier may claim of J1's GPIOs and of the order of S, + and GND.
 * @return true off the rbmod carrier, and on it with the version told
 */
bool port_name_j1_known(void);

/**
 * @brief What the names follow, as one number: the board, the carrier's
 *        version, whether it is known, and the IOmcu's port order.
 * @return it; another number when a name may have changed
 */
unsigned port_name_state(void);

/**
 * @brief Whether port_name_state() moved since the last call with @p seen.
 * @param seen the number seen last; takes the one now
 * @return true when what shows a port's name must be drawn again
 */
bool port_name_moved(unsigned *seen);

/**
 * @brief The place of GPIO @p gpio on the bench's board: port_name_place(),
 *        or `GPIO 13` where the board has no connector for it.
 * @param gpio the pin; PORT_NAME_NO_PIN writes ""
 * @param buf  takes it
 * @param cap  its size
 * @return the length written
 */
size_t port_name_bench_pin(uint8_t gpio, char *buf, size_t cap);

/**
 * @brief Programming port @p port of the bench.
 * @param port 1 to 4; any other writes ""
 * @param gpio its pin, PORT_NAME_NO_PIN for none; the carrier's port has its
 *             place without it
 * @param form how much of the name
 * @param buf  takes it
 * @param cap  its size
 */
void port_name_bench_port(unsigned port, uint8_t gpio, port_name_form_t form,
                    char *buf, size_t cap);

/**
 * @brief The place of a programmer's session or record: `J1-1 PROG PORT` on
 *        the bench in the form asked for, `NODE S3` on a servo node.  With
 *        PORT_NAME_NODE_OPEN the GPIO, `GPIO 13`; one that is no programming
 *        port of the bench's board is `GPIO 18 of the servo node`.
 * @param at   the place
 * @param form how much of a bench port's name
 * @param buf  takes it
 * @param cap  its size, PORT_NAME_SESSION_SIZE for every text
 */
void port_name_session(port_place_t at, port_name_form_t form, char *buf,
                       size_t cap);

/**
 * @brief An output slot of the ESC wire with its place: `J2-3 SLOT 1`,
 *        `GPIO 2 SLOT 1`, or `SLOT 1` without a pin.
 * @param slot from 1
 * @param gpio its pin, PORT_NAME_NO_PIN for none
 * @param buf  takes it
 * @param cap  its size
 */
void port_name_slot(unsigned slot, uint8_t gpio, char *buf, size_t cap);

/**
 * @brief Programming port @p port as an entry of a list, PORT_NAME_LONG with
 *        the pin last read from the IOmcu (port_view_get()).
 * @param port 1 to 4; any other writes ""
 * @param buf  takes it
 * @param cap  its size
 */
void port_name_listed(unsigned port, char *buf, size_t cap);

/**
 * @brief The servo outputs as a whole, where a person chooses them: `J2 SERVO
 *        OUTPUTS` on the carrier, `OUTPUTS` on a module.
 * @param buf takes it
 * @param cap its size
 */
void port_name_outputs(char *buf, size_t cap);

/**
 * @brief The connector of the servo outputs, `J2`; `OUTPUTS` on a module.
 * @param buf takes it
 * @param cap its size
 */
void port_name_outputs_short(char *buf, size_t cap);

/**
 * @brief The places of @p pins in at most @p cells characters: `J2-1,2,4`;
 *        on a module `GPIO 2 GPIO 4` (ui_pinlist()).  What does not fit is
 *        counted, `+2`.
 * @param out   takes the text; NULL writes nothing
 * @param size  its bytes
 * @param pins  the pins, bit n GPIO n
 * @param cells the most characters
 * @return the length written
 */
size_t port_name_pins(char *out, size_t size, uint64_t pins, unsigned cells);

#ifdef __cplusplus
}
#endif
