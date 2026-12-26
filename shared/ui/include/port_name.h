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
 * J1-2 on V1.  Port n of the IOmcu is J1 position n on both versions; an
 * IOmcu older than protocol 4.48 numbers its ports otherwise
 * (prog_choice_old_order()), and its port is named by its GPIO.  A servo
 * node's ports S1 to S9 are port_ref.h's.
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

/** @brief How much of a programming port's name is wanted. */
typedef enum {
    PORT_NAME_SHORT = 0, /**< `J1-1`; `PORT 1` on a module                 */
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
 * @return true on a board with connectors that has the pin on one
 */
bool port_name_place(uint16_t board, uint8_t gpio, char *buf, size_t cap);

/**
 * @brief The place of GPIO @p gpio on the bench's board: port_name_place(),
 *        or `GPIO 13` where the board has no connector for it.
 * @param gpio the pin; PORT_NAME_NO_PIN writes ""
 * @param buf  takes it
 * @param cap  its size
 * @return the length written
 */
size_t port_name_pin(uint8_t gpio, char *buf, size_t cap);

/**
 * @brief Programming port @p port of the bench.
 * @param port 1 to 4; any other writes ""
 * @param gpio its pin, PORT_NAME_NO_PIN for none; the carrier's port has its
 *             place without it
 * @param form how much of the name
 * @param buf  takes it
 * @param cap  its size
 */
void port_name_prog(unsigned port, uint8_t gpio, port_name_form_t form,
                    char *buf, size_t cap);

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
