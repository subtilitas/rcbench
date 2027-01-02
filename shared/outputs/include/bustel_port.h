/**
 * @file
 * @brief A telemetry sensor of a model on a programming port: the poller
 *        behind the BUSTEL_CTL and BUSTEL_DATA pages.
 *
 * OPEN hands a programming port's pin to the telemetry line
 * (protocols/btline) and polls one sensor every SPORT_POLL_MS.  What the
 * sensor answers becomes a current and a voltage with their ages
 * (bustel_read.h).  SEARCH asks the 28 IDs once, 336ms, and lists the ones
 * that answer; the page then holds the port and sends nothing until an OPEN
 * names a sensor.
 *
 * The page measures.  It holds no ARM and no supply, and no value of it
 * feeds a limit or an error.  A wrong check byte, a silent sensor and a cut
 * answer are counted and switch nothing off.
 *
 * bustel_port_step() ends the polling in the pass a stop, a lost heartbeat, a
 * silent link or an update reaches it: the pad is an input before the call
 * returns, the values are unknown, and the page reads STOPPED until RESUME,
 * OPEN, SEARCH or CLOSE.
 *
 * The 5V of the programming ports is common to all of them, so the page and
 * every other wire page keep each other out (wire_set.h).
 *
 * Pure logic: the pin, the line and the clock are the caller's.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_BUSTEL_PORT_H
#define RCBENCH_BUSTEL_PORT_H

#include <stdbool.h>
#include <stdint.h>

#include "btl_form.h"
#include "bustel_read.h"
#include "link_pages_bustel.h"
#include "sport.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What a pin hook returns for no pin. */
#define BUSTEL_PORT_NO_PIN 0xFFu
/** @brief bustel_port_t::inst before a sensor of the kind answered. */
#define BUSTEL_PORT_NO_INST 0xFFu

/** @brief What the page needs from the hardware. */
typedef struct {
    void *ctx;        /**< the first argument of each hook                  */
    uint8_t ports;    /**< programming ports the build has                  */
    /** @brief The pin of a port the IOmcu holds now, else
     *         BUSTEL_PORT_NO_PIN. */
    uint8_t (*pin)(void *ctx, uint8_t port);
    /** @brief Take the pin from its port and open the line on it, parked.
     *         False when the line gets no resources; give() returns the
     *         pin. */
    bool (*take)(void *ctx, uint8_t pin, btl_form_id_t form);
    /** @brief Close the line and give the pin back to its port.  False when
     *         the port did not take it back. */
    bool (*give)(void *ctx, uint8_t port);
    /** @brief Send characters and receive what follows. */
    bool (*send)(void *ctx, const uint16_t *chars, unsigned n);
    /** @brief The characters received since the last call; *lost is set when
     *         some are missing. */
    unsigned (*recv)(void *ctx, btl_char_t *out, unsigned max, bool *lost);
    /** @brief The pad an input at once. */
    void (*park)(void *ctx);
    /** @brief The line's bit time error, ppm. */
    uint32_t (*err_ppm)(void *ctx);
} bustel_port_hw_t;

/** @brief One page. */
typedef struct {
    bustel_port_hw_t hw;      /**< the hardware                             */
    bustel_read_t read;       /**< the values and their intervals           */
    sport_rx_t    rx;         /**< the answer being received                */
    uint32_t now_ms;          /**< the clock at the last call               */
    uint32_t t0_ms;           /**< when this state began                    */
    uint32_t poll_ms;         /**< when the running poll went out           */
    uint32_t found;           /**< bit n: ID n answered the last search     */
    uint32_t polls;           /**< LINK_BTC_POLLS                           */
    uint32_t answers;         /**< LINK_BTC_ANSWERS                         */
    uint32_t bad;             /**< LINK_BTC_BAD                             */
    uint32_t silent;          /**< LINK_BTC_SILENT                          */
    uint16_t seq;             /**< LINK_BTC_SEQ                             */
    uint16_t last_cmd[LINK_BTC_W_COUNT]; /**< the frame last taken          */
    uint8_t  state;           /**< a link_bt_state_t                        */
    uint8_t  op;              /**< a link_bt_op_t                           */
    uint8_t  result;          /**< a link_bt_result_t                       */
    uint8_t  refusal;         /**< a link_bt_ref_t                          */
    uint8_t  pin;             /**< the GPIO, while has_pin                  */
    uint8_t  port;            /**< the port; BUSTEL_PORT_NO_PIN when free   */
    uint8_t  bus;             /**< a link_bt_bus_t; 0xFF when free          */
    uint8_t  id;              /**< the sensor; LINK_BT_NO_ID for none       */
    uint8_t  inst_v;          /**< the lowest voltage data ID's last digit  */
    uint8_t  inst_a;          /**< the lowest current data ID's             */
    uint8_t  other;           /**< bustel_port_other()                      */
    bool     has_pin;         /**< the line holds the pin                   */
    bool     safe;            /**< heartbeat trusted, link not silent       */
    bool     asked;           /**< a poll is out and its answer not judged  */
    bool     heard;           /**< a character came since the poll          */
    bool     answered;        /**< the answer of this poll is judged        */
} bustel_port_t;

/**
 * @brief Prepare a free page.
 * @param p  the page, zeroed first
 * @param hw the hooks, copied
 * @return false for a NULL, no ports or a hook missing
 */
bool bustel_port_init(bustel_port_t *p, const bustel_port_hw_t *hw);

/**
 * @brief A write of BUSTEL_CTL: the 4 registers of a command.
 * @param p      the page
 * @param off    the first register: 0
 * @param n      registers: LINK_BTC_W_COUNT
 * @param in     their values
 * @param now_ms the clock, ms
 * @return 0, or the LINK_NACK_* reason with nothing changed
 */
uint8_t bustel_port_write(bustel_port_t *p, uint8_t off, uint8_t n,
                          const uint16_t *in, uint32_t now_ms);

/**
 * @brief A read of BUSTEL_CTL.
 * @param p   the page
 * @param off the first register
 * @param n   registers
 * @param out takes them; left alone for a window past LINK_BTC_COUNT
 */
void bustel_port_read(const bustel_port_t *p, uint8_t off, uint8_t n,
                      uint16_t *out);

/**
 * @brief A read of BUSTEL_DATA.
 * @param p      the page
 * @param off    the first register
 * @param n      registers
 * @param out    takes them; left alone for a window past LINK_BTD_COUNT
 * @param now_ms the clock, ms
 */
void bustel_port_data(const bustel_port_t *p, uint8_t off, uint8_t n,
                      uint16_t *out, uint32_t now_ms);

/**
 * @brief One pass: a stop, the answer's characters, the next poll.
 * @param p      the page
 * @param safe   the heartbeat is trusted and the link is not silent; false
 *               ends the polling at once
 * @param stop   the bank was switched off or an update runs; ends the polling
 *               at once
 * @param now_ms the clock, ms
 */
void bustel_port_step(bustel_port_t *p, bool safe, bool stop,
                      uint32_t now_ms);

/**
 * @brief Where the page is.
 * @param p the page, may be NULL
 * @return its state; LINK_BT_FREE for NULL
 */
link_bt_state_t bustel_port_state(const bustel_port_t *p);

/**
 * @brief The programming port whose pin the page holds: its PWM is off and
 *        the PROG page's pulse does not reach it.  The page holds no ARM.
 * @param p the page, may be NULL
 * @return bit n for port n; 0 else
 */
uint8_t bustel_port_pin_mask(const bustel_port_t *p);

/**
 * @brief Whether a change of a port's pin or function must be refused: the
 *        page holds that port, and the change moves its pin or its function.
 * @param p        the page, may be NULL
 * @param port     the programming port the write touched
 * @param pin_was  its pin before the write
 * @param pin_now  its pin after
 * @param func_was its function before
 * @param func_now its function after
 * @return true to undo the write
 */
bool bustel_port_rebind_refused(const bustel_port_t *p, uint8_t port,
                                uint8_t pin_was, uint8_t pin_now,
                                uint8_t func_was, uint8_t func_now);

/**
 * @brief Whether the page holds a port: every other wire page then refuses
 *        every port.
 * @param p the page, may be NULL
 * @return true in every state but free
 */
bool bustel_port_hold(const bustel_port_t *p);

/**
 * @brief What else has the bench: OPEN and SEARCH are refused for port n
 *        while bit n is set, and for every port while a bit from 4 up is.
 * @param p    the page, may be NULL
 * @param mask wire_bustel_others()
 */
void bustel_port_other(bustel_port_t *p, uint8_t mask);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_BUSTEL_PORT_H */
