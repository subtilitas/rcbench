/**
 * @file rx_port.h
 * @brief A receiver's bus on a programming port: takes the port's pin, runs
 *        one receiver line (protocols/rxuart) on it and carries the bytes it
 *        receives to the panel behind the RX_CTL and RX_DATA pages.
 *
 * Pure logic: the pin and the line are behind rx_port_hw_t.  docs/LinkRx.md
 * states the rules; a test pins each of them.
 *
 * The line is an input.  The page drives nothing, switches no supply
 * (PROG_SUPPLY stays the panel's PROG 5V box) and holds neither ARM nor the
 * SUPPLY page: while it holds a port, PWM on that port alone is blocked, and
 * the bench may arm and drive its other outputs.  Bus faults (parity, framing,
 * a lost byte) are counters; none of them switches an output off.
 *
 * | Event | Line | After |
 * |---|---|---|
 * | OPEN, free, safe | listening on the port's pin | RUN |
 * | STOP, ABORT | parked at once | held, STOPPED |
 * | heartbeat lost, link silent 200ms, a stop edge | parked at once | held, STOPPED |
 * | CLOSE | closed, the pin back to its port | FREE |
 * | CLOSE, the port refuses the pin | closed | NOT_BACK; CLOSE tries again |
 * | restart of the IOmcu | the chip's reset state | FREE |
 *
 * Bus 7 (LINK_RX_BUS_PPM, RXU_BUS_PPM, since 4.57) is the PPM (pulse-position
 * modulation) sum signal.  The line carries its edges, 2 bytes each
 * (rxu_edge.h), and the pump asks for an even number of bytes, so every
 * record holds whole edges: an even length, starting at a low byte, also after
 * a loss.  PARITY, FRAMING and ERR_PPM read 0.  The idle pull is up; a stop
 * parks the line and drains the ring like any bus.
 *
 * With LINK_RX_BUS_FRAMES (since 4.59) the line's frames are decoded on the
 * IOmcu (rx_frame_page.h): no record is stored, RX_DATA reads 0, DROPPED stays
 * 0, and the other counters count as on any line.
 *
 * Invariant, without that bit: every byte the line received before a stop is either readable
 * through RX_DATA until CLOSE, or counted: a byte lost on the line in LOST, a
 * record the queue could not hold in DROPPED; it is never silently gone.
 * A park runs an ordered stop: the line stops starting characters and waits
 * until what it has pushed is in the rings (quiesce, at most 2 character
 * times: 240us on S.BUS), then takes every entry the line's ring holds (at
 * most RXU_RING_ENTRIES, 2048; worst-case time on the chip not measured),
 * closes the burst under way and seals the block.  An acknowledgement that
 * frees room seals the record that waited for it.  test_rx_port's property
 * test checks it byte by byte over random sequences.
 *
 * Boundary: a character whose stop bit the state machine sampled before the
 * stop is received, and is readable or counted.  A character still being
 * shifted in is not received: it is neither readable nor counted.  An entry
 * that stays in the receive FIFO or lacks its stamp when the quiesce time
 * runs out is counted in LOST.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RX_PORT_H
#define RCBENCH_RX_PORT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "link_pages_rx.h"
#include "rxbus.h"
#include "rxu_block.h"
#include "rxu_burst.h"
#include "rxu_cfg.h"
#include "rxu_edge.h"
#include "rxu_ring.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What a pin hook returns for no pin. */
#define RX_PORT_NO_PIN 0xFFu
/** @brief Bytes a step takes from the line at most: 256, 6ms of the fastest
 *         bus. */
#define RX_PORT_PULL_MAX 256u
/** @brief And while the listener decodes them (rx_port_tap()): 64, 1.5ms of
 *         the fastest bus (42 bytes a ms at 420000 baud).  A pass of the main
 *         loop up to that long keeps up with a full line; what waits stays in
 *         the line's ring of RXU_RING_ENTRIES. */
#define RX_PORT_DECODE_MAX 64u
/** @brief Bytes one request of the pump asks the line for: even, so that the
 *         edge bus (RXU_BUS_PPM) returns whole edges, 2 bytes each. */
#define RX_PORT_PULL_CHUNK 32u
/** @brief rx_port_other(): bits from here up refuse every port. */
#define RX_PORT_OTHER_ALL 0xF0u
/** @name The bits rx_port_others() sets above the ports' own. */
/** @{ */
#define RX_PORT_OTHER_SERVO  0x10u /**< a KST or HITEC session holds a port  */
#define RX_PORT_OTHER_ESC    0x20u /**< the ESC_WIRE page holds a pin        */
#define RX_PORT_OTHER_YGE    0x40u /**< the YGE_PROG page holds a pin        */
#define RX_PORT_OTHER_UPDATE 0x80u /**< a firmware update holds the bench    */
/** @} */

/**
 * @brief A listener of every byte the line receives while it listens: the
 *        pass-through of a bus receiver to the PWM outputs (rx_pass.c).
 *
 * Called from rx_port_step() for each byte it takes from the line, in the
 * order they arrived, before the byte joins a burst.  A byte taken while a
 * stop drains the line is not given to it.
 *
 * The last call of a step has no byte: it says how far behind the line the
 * step left the listener.  While bytes wait, the line has been read only up to
 * the last byte given, so a listener that judges silence does it at that
 * time, not at the clock's.
 *
 * @param ctx     The listener's.
 * @param ev      The byte, its flags and its 1us stamp; NULL at the end of the
 *                step.
 * @param now_ms  The clock of this pass, ms.
 * @param late_ms Whole ms since the byte arrived; with no byte, 0 when the
 *                line was read to its end, else the last byte's.
 * @return true when the listener decodes the bytes: the step then takes
 *         RX_PORT_DECODE_MAX of them at most.  Not read with no byte.
 */
typedef bool (*rx_port_tap_fn)(void *ctx, const rxu_ev_t *ev, uint32_t now_ms,
                               uint32_t late_ms);

/**
 * @brief Called when the line reports bytes lost where no byte says so (a
 *        ring written right round, a stalled FIFO).
 *
 * @param ctx The listener's.
 */
typedef void (*rx_port_lost_fn)(void *ctx);

/** @brief What the port needs from the hardware. */
typedef struct {
    void *ctx;        /**< the first argument of each hook                  */
    uint8_t ports;    /**< programming ports the build has                  */
    bool    frames;   /**< the build decodes frames: LINK_RX_BUS_FRAMES is
                           taken for the buses of rxbus_on_iomcu()          */
    /** @brief The pin of a programming port the IOmcu holds now, else
     *  RX_PORT_NO_PIN. */
    uint8_t (*pin)(void *ctx, uint8_t port);
    /** @brief Take the pin from its port and open the line on it, parked,
     *  for the bus.  False when the line gets no resources; give() returns
     *  the pin. */
    bool (*take)(void *ctx, uint8_t port, uint8_t pin, uint8_t bus);
    /** @brief Close the line and give the pin back to its port.  False when
     *  the port did not take it back. */
    bool (*give)(void *ctx);
    /** @brief Change the open line to another bus's baud, character format
     *  and input level, parked, with the pin still the line's: the port gets
     *  no pin back.  False when the line gets no resources; the line is then
     *  closed and the pin still held. */
    bool (*reformat)(void *ctx, uint8_t bus);
    /** @brief The line parked (false) or listening (true). */
    void (*listen)(void *ctx, bool on);
    /** @brief Optional.  Called by a stop before the last pull: the line
     *  starts no new character, waits until what it received is in the
     *  rings, and stops its channels; pull() still returns the rings'
     *  bytes.  False when an entry did not arrive in time: it is counted
     *  in LOST. */
    bool (*quiesce)(void *ctx);
    /** @brief The bytes received since the last call, up to @p max.  *lost is
     *  set when bytes were lost where no byte can say so. */
    size_t (*pull)(void *ctx, rxu_ev_t *out, size_t max, bool *lost);
    /** @brief The 1us timer the bytes' stamps come from. */
    uint32_t (*now_us)(void *ctx);
    /** @brief The line's bit time error, ppm. */
    uint32_t (*err_ppm)(void *ctx);
} rx_port_hw_t;

/** @brief One page.  Not to be moved after rx_port_init(). */
typedef struct {
    rx_port_hw_t hw;                  /**< the hardware                     */
    rxu_block_t  blocks;              /**< sealed blocks and the one filling */
    rxu_burst_t  burst;               /**< the burst being collected        */
    uint32_t t0_ms;                   /**< when this state began            */
    uint32_t now_ms;                  /**< the clock at the last call       */
    uint16_t seq;                     /**< LINK_RC_SEQ                      */
    uint16_t session;                 /**< counts the starts afresh of the
                                           line's records: OPEN, REFORMAT
                                           and the way back to free; wraps  */
    uint16_t last_cmd[LINK_RC_W_CMD_FRAME]; /**< the frame last taken       */
    uint8_t  state;                   /**< a link_rx_state_t                */
    uint8_t  op;                      /**< a link_rx_op_t                   */
    uint8_t  result;                  /**< a link_rx_result_t               */
    uint8_t  refusal;                 /**< a link_rx_ref_t                  */
    uint8_t  line;                    /**< a link_rx_line_t                 */
    uint8_t  pin;                     /**< the GPIO                         */
    uint8_t  port;                    /**< the port; RX_PORT_NO_PIN free    */
    uint8_t  bus;                     /**< the bus; 0xFF free               */
    uint8_t  other;                   /**< rx_port_other()                  */
    rx_port_tap_fn  tap;              /**< the listener of every byte, or NULL */
    rx_port_lost_fn tap_lost;         /**< and of a loss, or NULL           */
    void    *tap_ctx;                 /**< their context                    */
    bool     safe;                    /**< heartbeat trusted, link not silent */
    bool     has_pin;                 /**< the line holds the pin           */
    bool     stopped;                 /**< LINK_RC_F_STOPPED                */
    bool     frames;                  /**< LINK_RC_F_FRAMES                 */
} rx_port_t;

/**
 * @brief Prepare a free page.
 * @param p  the page, zeroed first
 * @param hw the hooks, copied
 * @return false for a NULL, no ports, or a hook missing
 */
bool rx_port_init(rx_port_t *p, const rx_port_hw_t *hw);

/**
 * @brief Sets the listener of the line's bytes, or clears it with NULLs.
 *
 * @param p    the page
 * @param tap  called for each byte taken while the line listens, or NULL
 * @param lost called for a loss on the line, or NULL
 * @param ctx  their first argument
 */
void rx_port_tap(rx_port_t *p, rx_port_tap_fn tap, rx_port_lost_fn lost,
                 void *ctx);

/**
 * @brief A write of RX_CTL.  A window that starts in registers 0 to 3 is a
 *        command and has to be exactly those 4; register 4 alone is an
 *        acknowledgement.
 * @param p      the page
 * @param off    the first register
 * @param n      registers
 * @param in     their values
 * @param now_ms the clock, ms
 * @return 0, or the LINK_NACK_* reason with nothing changed
 */
uint8_t rx_port_write(rx_port_t *p, uint8_t off, uint8_t n,
                      const uint16_t *in, uint32_t now_ms);

/**
 * @brief A read of RX_CTL.
 * @param p   the page
 * @param off the first register
 * @param n   registers
 * @param out takes them; left alone for a window past LINK_RC_COUNT
 */
void rx_port_read(const rx_port_t *p, uint8_t off, uint8_t n, uint16_t *out);

/**
 * @brief A read of RX_DATA: the oldest block waiting.  It consumes nothing.
 * @param p   the page
 * @param off the first register
 * @param n   registers
 * @param out takes them; left alone for a window past LINK_RD_COUNT
 */
void rx_port_data_read(const rx_port_t *p, uint8_t off, uint8_t n,
                       uint16_t *out);

/**
 * @brief One pass: the bytes the line received into records and blocks, and
 *        a stop.
 * @param p      the page
 * @param safe   the heartbeat is trusted and the link is not silent; false
 *               parks the line at once
 * @param stop   the bank was switched off or an update started; parks the
 *               line at once
 * @param now_ms the clock, ms
 */
void rx_port_step(rx_port_t *p, bool safe, bool stop, uint32_t now_ms);

/**
 * @brief Where the page is.
 * @param p the page, may be NULL
 * @return its state; LINK_RX_FREE for NULL
 */
link_rx_state_t rx_port_state(const rx_port_t *p);

/**
 * @brief The programming port whose pin the page holds: its PWM is blocked
 *        and the PROG page's pulse does not reach it.  The page holds no ARM:
 *        this is not a quiet mask.
 * @param p the page, may be NULL
 * @return bit n for port n; 0 else
 */
uint8_t rx_port_pin_mask(const rx_port_t *p);

/**
 * @brief Whether a change of a port's pin or function must be refused: the
 *        port is the one the page holds and the change moves its pin or its
 *        function.  The PROG page undoes such a write (LINK_NACK_BUSY); a
 *        change of any other port is not refused, and no ARM is held.
 * @param p        the page, or NULL
 * @param port     the programming port the write touched
 * @param pin_was  its pin before the write
 * @param pin_now  its pin after
 * @param func_was its function before
 * @param func_now its function after
 * @return true to undo the write
 */
bool rx_port_rebind_refused(const rx_port_t *p, uint8_t port, uint8_t pin_was,
                            uint8_t pin_now, uint8_t func_was,
                            uint8_t func_now);

/**
 * @brief Whether the page holds a port: every other wire page refuses every
 *        port, since the 5V of the ports is common to all of them.
 * @param p the page, may be NULL
 * @return true in every state but free
 */
bool rx_port_hold(const rx_port_t *p);

/**
 * @brief What else has the bench: OPEN is refused for port n while bit n is
 *        set, and for every port while a bit of RX_PORT_OTHER_ALL is.
 * @param p    the page, may be NULL
 * @param mask the ports refused, and RX_PORT_OTHER_ALL bits
 */
void rx_port_other(rx_port_t *p, uint8_t mask);

/**
 * @brief The mask rx_port_other() takes, as iomcu.h's ports_exclusive()
 *        builds it.
 * @param servo_ports KST's and HITEC's quiet masks
 * @param esc         the ESC_WIRE page is held (esc_port_supply_hold())
 * @param yge         the YGE_PROG page is held (yge_port_supply_hold())
 * @param update      a firmware update holds the bench
 * @param rail        the ports whose CONNECT the node's rail refuses, bit n
 *                    for port n
 * @return the mask
 */
uint8_t rx_port_others(uint8_t servo_ports, bool esc, bool yge, bool update,
                       uint8_t rail);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_RX_PORT_H */
