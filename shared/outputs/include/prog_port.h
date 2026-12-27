/**
 * @file prog_port.h
 * @brief The programming ports and their link page (0x33).
 *
 * A programming port is an output of its own kind.  It has its own pin, is
 * no slot of the OUTPUTS page and holds no channel of the CHANNELS page.
 * Its pin carries the port's function (FUNC, protocol 4.26) while no wire
 * page holds the port, or that page's wire protocol:
 *
 *   SERVO PWM    a servo pulse from the PWM (pulse-width modulation)
 *                generator, rendered while the bank is armed and the port's
 *                bit in LINK_PG_PWM is set.  The pulse is a channel of the
 *                bank (prog_port_channel()), so arming, clamping, slew, the
 *                500ms command timeout and the endpoints are the bank's.
 *   NONE         no driver: the pin is held for the port, parked as an
 *                input with its pull-down, and renders nothing.  Any free
 *                header pin; no PWM-pin or slice rule.
 *   DSHOT150, DSHOT300, DSHOT600 (4.28)
 *                plain DShot at 150, 300 or 600kbit/s from a PIO state
 *                machine of its own, rendered from the port's channel as
 *                a motor slot is: the channel's role is THROTTLE, so ARM
 *                THROTTLE arms it and the CONTROL page's throttle commands
 *                it.  Any free header pin; no PWM-pin or slice rule.  The
 *                page's CMD register is refused on such a port.
 *   PROGRAMMING  the wire protocol of the KST or HITEC page (kst_port.h,
 *                hitec_port.h), which takes the pin from the function and
 *                gives it back.
 *
 * A FUNC write is refused, as a PIN write is, while the bank is armed, a
 * wire page holds a port, the port's pulse is on or the port is the
 * TARGET.  The pulse and the TARGET name SERVO PWM ports only, so the
 * servo tester never drives a NONE or DShot port.  Port 0
 * starts as SERVO PWM, the others as NONE.
 *
 * The servo tester reaches a port three ways: LINK_PG_CMD is the manual
 * command, LINK_PG_TARGET points the SERVO page's sweep and hold at the
 * port (servo_page_target()), and a capture of the SERVO_SENSE page names
 * the port with LINK_SS_ARM_PORT.
 *
 * Pins.  A port's pin and a slot's pin are never the same: a PIN write
 * refuses a slot's pin, and prog_port_slots_check() refuses a slot on a
 * port's pin.  A SERVO PWM port's pin shares no PWM slice and no compare
 * register with a PWM slot's pin either, so neither can change the
 * other's frame rate.  Two SERVO PWM ports may share a slice; both then
 * run at PROG_PORT_RATE_HZ.  A NONE or DShot port's pin is under none of
 * the PWM rules.
 *
 * Rates.  Every port runs at PROG_PORT_RATE_HZ, 50Hz, except the TARGET
 * port while the SERVO page names a rate: that port alone runs at it
 * (protocol 4.19).  A slice counts against one wrap register, so a port
 * whose pin shares its slice with another port's pin takes no rate but
 * 50Hz (servo_page_write()), and no pin moves onto the slice of a TARGET
 * port that runs at another rate.
 *
 * The model holds LINK_PG_PORTS_MAX ports; a build names how many it has.
 *
 * Pure logic: binding a pin to the generator is the caller's.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_PROG_PORT_H
#define RCBENCH_PROG_PORT_H

#include <stdbool.h>
#include <stdint.h>

#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "outputs.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The bank channel of port 0; port n has the next n-th.
 *
 * Above the 16 channels of the CHANNELS and CHANNELS_HI pages and the bench
 * throttle's channel 16. */
#define PROG_PORT_CHANNEL0 (LINK_OUT_CHANNELS_ALL + 1u)
/** @brief A port's frame rate while the SERVO page names none. */
#define PROG_PORT_RATE_HZ 50u
/** @brief Port 0's pin on a board that has stored none: GP13, pad 17 of the
 *        bring-up module.
 *
 * Its PWM slice partner GP12 is reserved and the pin
 *  with its compare register, GP29, is not on the header. */
#define PROG_PORT_DEFAULT_PIN 13u
/** @brief What prog_port_pin() returns for a port that holds no pin. */
#define PROG_PORT_NO_PIN 0xFFu

/** @brief The registers of one port that are kept in flash: PIN, SLEW, MIN_US,
 *  MAX_US.  FUNC is kept apart, in one word (prog_port_kept_func()). */
#define PROG_PORT_KEPT 4u
#define PROG_PORT_KEPT_COUNT (LINK_PG_PORTS_MAX * PROG_PORT_KEPT)   /**< kept registers of all ports */

/**
 * @brief The state of the programming ports: the PROG page's registers and
 *        which ports hold their pin.
 */
typedef struct {
    uint16_t regs[LINK_PG_REGS];   /**< the PROG page's registers */
    uint8_t  count;     /**< ports this build has */
    uint8_t  bound;     /**< bit n: the generator has port n's pin */
    uint8_t  blocked;   /**< bit n: the kept pin was taken at start; the
                             port does not hold it */
    uint16_t hz;        /**< the SERVO page's rate, 0 for none
                             (prog_port_rate()); 0 after a TARGET
                             change (prog_port_write())            */
    bool     frozen;    /**< prog_port_freeze(): no register is written */
} prog_port_t;

/** @brief @p count ports, 0 to LINK_PG_PORTS_MAX, none with a pin, all at
 *  PROG_PORT_RATE_HZ.
 *
 * @param p     The port model to set up.
 * @param count Ports the build has, 0 to LINK_PG_PORTS_MAX; a larger value is
 *              clamped.
 */
void prog_port_init(prog_port_t *p, uint8_t count);

/** @brief The kept function word of a board that has stored none: every port at
 *  its default function (SERVO PWM for port 0, NONE for the others). */
#define PROG_PORT_FUNC_UNSTORED 0u

/** @brief The kept registers of a board that has stored none: port 0 on
 *  @p pin0 (LINK_PG_PIN_NONE for none), the others without a pin, slew 0,
 *  LINK_CC_DEFAULT_MIN to LINK_CC_DEFAULT_MAX.
 *
 * @param kept Receives PROG_PORT_KEPT_COUNT kept registers, written in place.
 * @param pin0 The pin of port 0, or LINK_PG_PIN_NONE for none.
 */
void prog_port_defaults(uint16_t *kept, uint16_t pin0);

/**
 * @brief Take the kept registers at start, after the slots and the other pin
 *        holders are restored.
 *
 * A value no write would take becomes its default, except a slew above
 * LINK_CC_SLEW_MAX, which becomes LINK_CC_SLEW_MAX.  A pin that is taken (a
 * slot's, one in @p taken, reserved in @p o, or beside a PWM slot in the
 * silicon) stays on the page and is not held: LINK_PG_FLAGS says refused until
 * another pin is written.  Sets the role, slew and endpoints of each port's
 * channel in @p o.
 *
 * @param p     The port model to restore into.
 * @param kept  PROG_PORT_KEPT_COUNT kept registers, as prog_port_kept() wrote
 *              them.
 * @param o     The outputs model whose port channels are set.
 * @param taken Bit n: pin n is held by another holder beyond the slots and the
 *              bank's reservation.
 */
void prog_port_restore(prog_port_t *p, const uint16_t *kept, outputs_t *o,
                       uint64_t taken);

/**
 * @brief As prog_port_restore(), with each port's function from the kept word
 * @p func_word (prog_port_kept_func()): bits 4n to 4n + 3 hold 1 + port
 * n's FUNC; 0, or a value no write would take, is the port's default.
 *
 * A kept pin is judged under its port's function: a SERVO PWM port's pin
 * must be a pin of the generator.
 *
 * @param p         The port model to restore into.
 * @param kept      PROG_PORT_KEPT_COUNT kept registers, as prog_port_kept()
 *                  wrote them.
 * @param func_word The kept function word, as prog_port_kept_func() wrote it.
 * @param o         The outputs model whose port channels are set.
 * @param taken     Bit n: pin n is held by another holder beyond the slots and
 *                  the bank's reservation.
 */
void prog_port_restore_fn(prog_port_t *p, const uint16_t *kept,
                          uint16_t func_word, outputs_t *o, uint64_t taken);

/** @brief The functions as they stand, as the kept word: bits 4n to 4n + 3 hold
 *  1 + port n's FUNC, never 0.
 *
 * @param p The port model.
 * @return The kept function word; PROG_PORT_FUNC_UNSTORED for a NULL p.
 */
uint16_t prog_port_kept_func(const prog_port_t *p);

/**
 * @brief The kept registers as they stand, PROG_PORT_KEPT_COUNT of them.
 *
 * @param p    The port model.
 * @param kept Receives PROG_PORT_KEPT_COUNT registers, written in place.
 */
void prog_port_kept(const prog_port_t *p, uint16_t *kept);

/**
 * @brief A write of the page: 0, or the LINK_NACK_* reason with nothing
 *        changed.
 *
 * @p taken: the pins other holders have beyond the slots and the bank's
 * reservation.  @p locked: no PIN or FUNC may change now (the bank is
 * armed or asked to arm, or a wire page holds a port).  A PIN or FUNC
 * change is also refused for a port whose PWM bit is set or that is the
 * TARGET, before or after the frame.  A FUNC above LINK_PG_FN_NONE, and
 * any register of a port the build does not have, is BAD_VALUE.  A PIN is
 * judged under the FUNC the frame leaves its port with.
 *
 * PWM and TARGET name only SERVO PWM ports whose pin the generator has
 * (prog_port_bound()), and not a port whose PIN or FUNC the same frame
 * changes.
 *
 * No port whose PWM bit the write leaves set may have an endpoint longer
 * than its frame carries: MIN_US and MAX_US at most out_pwm_pulse_max() of
 * the rate the write leaves the port at (prog_port_port_hz()), 1784us at
 * 560Hz (BAD_VALUE, protocol 4.16).  This covers a range written to a
 * pulsing port and a pulse switched on under a range that does not fit.
 *
 * A TARGET change returns the SERVO rate to 0 (servo_page_target()), so
 * every port is judged at PROG_PORT_RATE_HZ after one, and the write sets
 * the rate prog_port_rate() last named to 0 as well: prog_port_port_hz()
 * then names the rate each port runs at once the write is in force, before
 * the SERVO page has followed the TARGET.  Refused as well
 * (BAD_VALUE, protocol 4.19): a TARGET change away from the standard servo
 * ports while they run at a SERVO rate, when a PWM slot back at its own
 * rate would carry a pulse longer than its frame (outputs_pulse_check());
 * and a PIN that puts a port on the PWM slice of the TARGET port while
 * that port runs at a rate other than PROG_PORT_RATE_HZ.
 *
 * @param p      The port model, updated when the write is applied.
 * @param off    First register of the window; below LINK_PG_PWM is read-only.
 * @param n      Number of registers in the window; 0 applies nothing.
 * @param in     The n register values to write.
 * @param o      The outputs model whose port channels are set.
 * @param taken  Bit n: pin n is held by another holder beyond the slots and the
 *               bank's reservation.
 * @param locked True refuses every PIN and FUNC change.
 * @param now_ms Current time in milliseconds, passed on for a CMD write.
 * @return 0 when the write is applied; otherwise the LINK_NACK_* reason:
 *         LINK_NACK_BAD_RANGE for a NULL argument or a window beyond
 *         LINK_PG_REGS, LINK_NACK_READ_ONLY for a window below LINK_PG_PWM,
 *         LINK_NACK_BAD_VALUE for a value refused as described above.
 */
uint8_t prog_port_write(prog_port_t *p, uint8_t off, uint8_t n,
                        const uint16_t *in, outputs_t *o, uint64_t taken,
                        bool locked, uint32_t now_ms);

/**
 * @brief Read a window of the PROG page's registers into @p out.
 *
 * @param p   The port model.
 * @param off First register of the window.
 * @param n   Number of registers to read.
 * @param out Receives n register values; left unchanged for a NULL p or out, or
 *            a window beyond LINK_PG_REGS.
 */
void prog_port_read(const prog_port_t *p, uint8_t off, uint8_t n,
                    uint16_t *out);

/**
 * @brief Undo a write the silicon could not follow: the page as @p was, and
 *        each port's channel in @p o with the slew and endpoints of that page.
 *
 * A command the write carried stays commanded.
 *
 * @param p   The port model, overwritten with @p was.
 * @param was The port model as it stood before the write that failed.
 * @param o   The outputs model whose port channels are set.
 */
void prog_port_revert(prog_port_t *p, const prog_port_t *was, outputs_t *o);

/** @brief Tell the page which ports' pins are held by their function, bit n for
 *        port n: bound to the generator for SERVO PWM, parked for NONE, or held
 *        by a wire page.
 *
 * A port that loses its pin loses its PWM bit and, if
 *  it was the TARGET, the target returns to the standard servo ports.
 *
 * @param p    The port model.
 * @param mask Bit n for port n: bound to the generator for SERVO PWM, parked
 *             for NONE, or held by a wire page.
 */
void prog_port_bound(prog_port_t *p, uint8_t mask);

/**
 * @brief The number of ports the model holds.
 *
 * @param p The port model, or NULL.
 * @return The port count; 0 for a NULL p.
 */
uint8_t prog_port_count(const prog_port_t *p);

/** @brief Port @p port's function, a link_pg_func_t; NONE for a port the model
 *  does not hold.
 *
 * @param p    The port model, or NULL.
 * @param port Port index, 0 to LINK_PG_PORTS_MAX - 1.
 * @return The function, a link_pg_func_t value; LINK_PG_FN_NONE for a NULL p or
 *         a port of LINK_PG_PORTS_MAX or more.
 */
uint8_t prog_port_func(const prog_port_t *p, uint8_t port);

/** @brief The SERVO PWM ports whose pin the generator has, bit n for port n:
 *  the ports a pulse bit and the TARGET may name.
 *
 * @param p The port model.
 * @return Bit n set for port n when it is a SERVO PWM port whose pin is bound;
 *         0 for a NULL p.
 */
uint8_t prog_port_pwm_ports(const prog_port_t *p);

/** @brief The NONE ports that hold a pin, bit n for port n: the pins the
 *  caller parks as inputs.
 *
 * @param p The port model.
 * @return Bit n set for port n when it is a NONE port that holds a pin; 0 for a
 *         NULL p.
 */
uint8_t prog_port_parked(const prog_port_t *p);

/** @brief The DShot ports that hold a pin (FUNC DSHOT150 to DSHOT600, 4.28),
 *        bit
 *  n for port n: the pins the caller binds to a DShot state machine.
 *
 * @param p The port model.
 * @return Bit n set for port n when it is a DShot port that holds a pin; 0 for
 *         a NULL p.
 */
uint8_t prog_port_dshot(const prog_port_t *p);

/**
 * @brief Port @p port's DShot bit rate in kbit/s, 0 for another function.
 *
 * @param p    The port model, or NULL.
 * @param port Port index, 0 to LINK_PG_PORTS_MAX - 1.
 * @return The bit rate in kbit/s; 0 for a NULL p, a port of LINK_PG_PORTS_MAX
 *         or more, or a function that is not DShot.
 */
uint16_t prog_port_kbit(const prog_port_t *p, uint8_t port);

/**
 * @brief The pin port @p port holds, or PROG_PORT_NO_PIN.
 *
 * @param p    The port model, or NULL.
 * @param port Port index.
 * @return The pin the port holds, or PROG_PORT_NO_PIN for a NULL p or a port
 *         that holds no pin.
 */
uint8_t prog_port_pin(const prog_port_t *p, uint8_t port);

/**
 * @brief Refuse every write of the page with LINK_NACK_BUSY: the ESC_WIRE page
 *        holds a pin, and a port it gives back has what it had.
 * @param p      The port model, or NULL.
 * @param frozen True while the page holds a pin.
 */
void prog_port_freeze(prog_port_t *p, bool frozen);

/**
 * @brief The pin the ESC_WIRE page may take: the opposite rule of
 *        prog_port_wire_pin(), a DShot port's pin, where an ESC is on the lead.
 * @param p     The port model, or NULL.
 * @param port  Port index, 0 to LINK_PG_PORTS_MAX - 1.
 * @param bound Bit n for port n: the port's pin is held by the IOmcu.
 * @return The pin, or PROG_PORT_NO_PIN.
 */
uint8_t prog_port_esc_pin(const prog_port_t *p, uint8_t port, uint8_t bound);

/** @brief The pin a wire page (KST, HITEC) may take for a session on port
 *  @p port: the port's pin while the IOmcu holds it (@p bound, bit n, as
 *  outputs_hw_ports_bound() says), PROG_PORT_NO_PIN otherwise and for a
 *  DShot port, whose lead goes to an ESC.
 *
 * @param p     The port model, or NULL.
 * @param port  Port index, 0 to LINK_PG_PORTS_MAX - 1.
 * @param bound Bit n for port n: the port's pin is held by the IOmcu
 *              (outputs_hw_ports_bound()).
 * @return The pin for the wire page, or PROG_PORT_NO_PIN (see above).
 */
uint8_t prog_port_wire_pin(const prog_port_t *p, uint8_t port, uint8_t bound);

/**
 * @brief Every pin the ports hold, one bit per pin.
 *
 * @param p The port model, or NULL.
 * @return One bit per pin the ports hold; 0 for a NULL p.
 */
uint64_t prog_port_pins(const prog_port_t *p);

/**
 * @brief Bit n: port n's pulse is switched on.
 *
 * @param p The port model, or NULL.
 * @return The pulse bits, bit n for port n; 0 for a NULL p.
 */
uint8_t prog_port_pwm(const prog_port_t *p);

/** @brief The bank channels of the ports whose pulse is switched on, bit c for
 *  channel c: what servo_page_ports() is told.
 *
 * @param p The port model, or NULL.
 * @return Bit c set for each bank channel c of a port whose pulse is on; 0 for
 *         a NULL p.
 */
uint32_t prog_port_pwm_channels(const prog_port_t *p);

/** @brief The bank channels of the ports whose pin shares a PWM slice with
 *        another port's pin, bit c for channel c: what servo_page_ports() is
 *  told as held at PROG_PORT_RATE_HZ.
 *
 * @param p The port model, or NULL.
 * @return Bit c set for each bank channel c of a port whose pin shares a PWM
 *         slice with another port's pin; 0 for a NULL p.
 */
uint32_t prog_port_sliced_channels(const prog_port_t *p);

/** @brief The SERVO page's frame rate, 0 while it names none.
 *
 * It reaches the
 *  TARGET port only; a write is judged against it.
 *
 * @param p  The port model, or NULL; a NULL p is ignored.
 * @param hz The SERVO page's frame rate in Hz, 0 for none.
 */
void prog_port_rate(prog_port_t *p, uint16_t hz);

/** @brief The frame rate port @p port runs at: the SERVO page's rate for the
 *  TARGET port while it names one, PROG_PORT_RATE_HZ otherwise.
 *
 * @param p    The port model, or NULL.
 * @param port Port index.
 * @return The frame rate of the port in Hz; PROG_PORT_RATE_HZ for a NULL p.
 */
uint16_t prog_port_port_hz(const prog_port_t *p, uint8_t port);

/**
 * @brief 0 for the standard servo ports, 1 + n for port n.
 *
 * @param p The port model, or NULL.
 * @return 1 + n for the TARGET port n, 0 for the standard servo ports; 0 for a
 *         NULL p.
 */
uint8_t prog_port_target(const prog_port_t *p);

/**
 * @brief The bank channel of @p port.
 *
 * @param port Port index.
 * @return The bank channel of the port, PROG_PORT_CHANNEL0 + port.
 */
uint8_t prog_port_channel(uint8_t port);

/**
 * @brief Whether the OUTPUTS page @p slots may be taken beside the ports: 0, or
 *        LINK_NACK_BAD_VALUE for a slot on a port's pin, a PWM slot on a SERVO
 *        PWM port pin's slice, or a bound slot whose channel range reaches a
 *        port's bank channel (PROG_PORT_CHANNEL0 to PROG_PORT_CHANNEL0 +
 *        LINK_PG_PORTS_MAX - 1).
 *
 * @param p     The port model, or NULL.
 * @param slots The OUTPUTS slot registers, LINK_OUT_SLOTS_ALL slots of
 *              LINK_OS_STRIDE registers each.
 * @return 0 when the slots may be taken; LINK_NACK_BAD_VALUE for a NULL slots
 *         or a refused slot (see above). 0 for a NULL p.
 */
uint8_t prog_port_slots_check(const prog_port_t *p, const uint16_t *slots);

/**
 * @brief As prog_port_slots_check(), with the ports in @p yield judged as
 *        FUNC NONE: what the page holds once prog_port_yield() has run.
 *
 * @param p     The port model, or NULL.
 * @param slots The OUTPUTS slot registers.
 * @param yield Bit n for port n.
 * @return 0, or LINK_NACK_BAD_VALUE as prog_port_slots_check().
 */
uint8_t prog_port_slots_check_yield(const prog_port_t *p,
                                    const uint16_t *slots, uint8_t yield);

/**
 * @brief The SERVO PWM ports a PWM slot of @p slots shares a slice with, on
 *        another pin: the ports that give way on a board with soldered pins
 *        (prog_port_yield()), where the binding of the servo outputs comes
 *        first.
 *
 * @param p     The port model, or NULL.
 * @param slots The OUTPUTS slot registers, as prog_port_slots_check().
 * @return Bit n for port n; 0 for a NULL argument.
 */
uint8_t prog_port_slots_yield(const prog_port_t *p, const uint16_t *slots);

/** @brief What prog_port_yield() changed, for prog_port_unyield(). */
typedef struct {
    uint8_t  ports;  /**< the ports that gave way, bit n for port n */
    uint16_t pwm;    /**< LINK_PG_PWM before                        */
    uint16_t target; /**< LINK_PG_TARGET before                     */
    uint16_t hz;     /**< the rate before                           */
} prog_port_yield_t;

/**
 * @brief Ports @p ports back to FUNC NONE, their pulse off, and the TARGET 0
 *        when it names one of them: what a binding of the rbmod carrier's
 *        outputs does to a SERVO PWM port on its slice.
 *
 * @param p     The port model; NULL is ignored.
 * @param ports Bit n for port n, each a SERVO PWM port.
 * @param was   Takes what changed, for prog_port_unyield(); may be NULL.
 */
void prog_port_yield(prog_port_t *p, uint8_t ports, prog_port_yield_t *was);

/**
 * @brief Undo prog_port_yield(): the ports SERVO PWM again, the pulse bits,
 *        TARGET and rate as before.  For a binding the silicon refused.
 *
 * @param p   The port model; NULL is ignored.
 * @param was What prog_port_yield() recorded; NULL is ignored.
 */
void prog_port_unyield(prog_port_t *p, const prog_port_yield_t *was);

/**
 * @brief Unbinds every slot of @p slots whose channel range reaches a port's
 *        bank channel, for a stored page read at start.
 *
 * Returns how many.
 *
 * @param slots The OUTPUTS slot registers, LINK_OUT_SLOTS_ALL slots of
 *              LINK_OS_STRIDE registers each; a slot on a port's channel has
 *              its driver cleared in place.
 * @return The number of slots unbound; 0 for NULL slots.
 */
unsigned prog_port_slots_free(uint16_t *slots);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_PROG_PORT_H */
