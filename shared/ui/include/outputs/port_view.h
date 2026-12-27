/**
 * @file
 * @brief The programming ports as the screens see them, and the operator's asks
 * that change one (protocol 4.26).
 *
 * The control task reads the IOmcu's PROG page (prog_link.h) and hands
 * the UI task what each port holds: its PIN register, whether the IOmcu
 * refused that pin, and its FUNC.  both views of OUTPUTS draw from this
 * view.  A port's PIN and FUNC are the IOmcu's, kept in its flash; a
 * screen changes one only by asking (port_view_ask()), which the control
 * task carries to prog_link_ask() and writes on a bench at rest.  The
 * outcome comes back here and the screens say it in words
 * (port_view_ask_line()).
 *
 * Until the page is read after a link-up the ports are not known: count
 * PORT_VIEW_UNKNOWN, no pin and no function.  A screen shows them as not
 * read, never as free.
 *
 * Pure state, no I/O.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "link_pages_prog.h"
#include "prog_link.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The port count while no IOmcu has reported its ports. */
#define PORT_VIEW_UNKNOWN 0xFFu
/** @brief The pin of a port that has none. */
#define PORT_VIEW_NO_PIN  0xFFu
/** @brief The function of a port that has not been read. */
#define PORT_VIEW_FN_UNKNOWN 0xFFu

/** @brief What the screens know of the IOmcu's programming ports. */
typedef struct {
    uint8_t count;                      /**< ports the IOmcu has, 0 for no
                                             page, PORT_VIEW_UNKNOWN      */
    bool    has_func;                   /**< it takes FUNC (4.26)         */
    bool    has_dshot;                  /**< FUNC takes DShot (4.28)      */
    uint8_t pin[LINK_PG_PORTS_MAX];     /**< the PIN register              */
    uint8_t func[LINK_PG_PORTS_MAX];    /**< a link_pg_func_t              */
    uint8_t refused;                    /**< bit n: the pin is refused     */
} port_view_t;

/**
 * @brief Nothing known: what the screens start with and show with no link.
 *
 * @param v receives the view
 */
void port_view_unknown(port_view_t *v);

/**
 * @brief The view as the control task last read it; a change bumps
 *  port_view_revision().
 *
 * @param v the view
 */
void port_view_set(const port_view_t *v);
/**
 * @brief The view as last set.
 *
 * @return The view.
 */
const port_view_t *port_view_get(void);
/**
 * @brief Counts the changes of the view.
 *
 * @return The count.
 */
uint32_t port_view_revision(void);

/**
 * @brief Whether port @p port is one the IOmcu has, as last read.
 *
 * @param port the port
 * @return true when port @p port is one the IOmcu has, as last read
 */
bool port_view_has(uint8_t port);

/**
 * @brief Port @p port's function, PORT_VIEW_FN_UNKNOWN while not known.
 *
 * @param port the port
 * @return the function
 */
uint8_t port_view_func(uint8_t port);

/**
 * @brief Whether port @p port is under the SERVO PWM rules: its function is
 *  SERVO PWM, or not known yet (the stricter rule).
 *
 * @param port the port
 * @return true when port @p port is under the SERVO PWM rules
 */
bool port_view_pwm(uint8_t port);

/**
 * @brief Whether port @p port's function is DSHOT150, DSHOT300 or DSHOT600.
 *
 * @param port the port
 * @return true when port @p port's function is DSHOT150, DSHOT300 or DSHOT600
 */
bool port_view_dshot(uint8_t port);

/**
 * @brief Function @p fn's name as the screens write it: SERVO PWM and NONE in
 *  the panel's language, the DShot rates by their catalogue names, the
 *  same in every language; "?" for a value no IOmcu sends.
 *
 * @param fn the function
 * @return the name
 */
const char *port_view_fn_name(uint8_t fn);

/**
 * @brief Takes an ask of port_view_ask() to the control task.
 * @param seq   the ask's number, 1 to 255; port_view_set_ask_state() names it
 *              back
 * @param port  the port, from 0
 * @param kind  the register asked for
 * @param value the GPIO, LINK_PG_PIN_NONE or the function
 * @return true when the control task took it
 */
typedef bool (*port_view_ask_fn)(uint8_t seq, uint8_t port,
                                 prog_link_ask_kind_t kind, uint16_t value);
/**
 * @brief Sets where an ask goes.
 *
 * @param fn The hook.
 */
void port_view_set_ask(port_view_ask_fn fn);

/**
 * @brief Ask for port @p port's PIN (a GPIO, or LINK_PG_PIN_NONE) or FUNC.
 * False with no hook, a port the view does not have, a FUNC the IOmcu
 * does not take, or the hook refusing it.  Taken, the ask waits
 * (PROG_LINK_ASK_WAITING) until port_view_set_ask_state() reports it.
 *
 * @param port the port
 * @param kind the register asked for
 * @param value the GPIO, LINK_PG_PIN_NONE or the function
 * @return true when the ask was taken
 */
bool port_view_ask(uint8_t port, prog_link_ask_kind_t kind, uint16_t value);

/**
 * @brief The control task's word on the ask numbered @p seq; a word about an
 *  older ask is ignored.
 *
 * @param seq the ask's number
 * @param st the state
 */
void port_view_set_ask_state(uint8_t seq, prog_link_ask_state_t st);

/**
 * @brief What the last ask waits on, for its line.
 *
 * @param wait A prog_link_wait_t.
 */
void port_view_set_ask_wait(prog_link_wait_t wait);

/**
 * @brief The last ask: where it stands, and its port and kind (may be NULL).
 *
 * @param port receives the ask's port; may be NULL
 * @param kind receives its kind; may be NULL
 * @return the state
 */
prog_link_ask_state_t port_view_ask_state(uint8_t *port, uint8_t *kind);

/**
 * @brief The number the last ask carried.
 *
 * @return the number
 */
uint8_t port_view_ask_seq(void);

/**
 * @brief The line a screen shows for port @p port's last ask: what it waits on,
 * refused, or the link lost before the write.  False and
 * an empty string when the last ask was for another port, is done, or
 * there was none.  The amber line under the port's rows.
 *
 * @param port The port.
 * @param buf  Takes the line.
 * @param cap  Its size.
 * @return true when there is a line.
 */
bool port_view_ask_line(uint8_t port, char *buf, size_t cap);

#ifdef __cplusplus
}
#endif
