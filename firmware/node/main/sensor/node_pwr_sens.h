/**
 * @file
 * @brief The power role's INA228 as the node finds and ranges it: the search
 *        of 0x40 to 0x4F, the shunt setting and its range.  Pure C over
 *        shared/sense's bus and driver, under the host suite
 *        (test_node_pwr_sens).
 *
 * The search.  The INA228's address is any of 0x40 to 0x4F (A0 and A1,
 * SLYS021A Table 7-2): the MATEK I2C-INA-BM ships at 0x45, other boards
 * mostly at 0x40.  At the start, and each time the part is to be probed
 * again, the node reads MANUFACTURER_ID (3Eh) and DEVICE_ID (3Fh) from
 * 0x40 upwards and takes the first address that answers 5449h ("TI") and
 * the INA228's die 228h in DEVICE_ID bits 15-4 (ina228_identity_ok()).
 * One address a call, so a tick of 1130µs carries at most two 2-byte
 * reads of the search; an address that does not answer costs its NACK
 * (not acknowledged) address byte.  The search's transactions go to the
 * wire directly and reach the bus's stuck rule through sense_bus_note(): a
 * NACK is a missing address and is not counted in the bus's errors.  A
 * held line or a timeout asks the same address again at the next call;
 * while the bus is stuck the search waits, and the recovery's test
 * transaction may be its own.  Nothing outside 0x40 to 0x4F is addressed: the display
 * board's FT6336G (0x38) and ES8311 (0x18) are never asked.
 *
 * Found, the driver (ina228.h) is set up at that address and probes the
 * part at the next call.  A probe that fails, and a part that goes
 * offline or is found reset (sense_part_lost()), start the search again
 * SENSE_RETRY_MS on.  A search that ends without an INA228 leaves the
 * state SENSE_PART_ABSENT, or SENSE_PART_WRONG_ID when a part answered
 * 5449h with another die (an INA238, say), and starts again SENSE_RETRY_MS
 * after its end.
 *
 * A fixed address.  The node's SETUP and the panel can fix the address
 * (RCNODE_OP_I228, node_store.h): the search then asks that one address,
 * with the same check, and nothing else.  psens_set_addr() ends the
 * binding and starts the search at the next step.  A stored setting out of
 * range reads as AUTO.
 *
 * The shunt.  A setting of the node in µΩ, RCNODE_SHUNT_MIN_UOHM (50) to
 * RCNODE_SHUNT_MAX_UOHM (10,000), RCNODE_SHUNT_DEF_UOHM (200, the MATEK's)
 * by default.  The range choice (RANGE, node_store.h) is AUTO by default:
 * FINE runs ADCRANGE 1 on every shunt, COARSE ADCRANGE 0 from 82µΩ
 * (rcnode_adcrange_for()).  At AUTO the range follows the shunt
 * (rcnode_adcrange()): ADCRANGE 1
 * (±40.96mV, 78.125nV a step) while its full scale over the shunt reaches
 * RCNODE_FS_WANT_MA (500A), that is 50 to 81µΩ; ADCRANGE 0 (±163.84mV,
 * 312.5nV a step) for 82 to 10,000µΩ.  psens_max_ma() is the full scale at
 * AUTO's range, psens_full_ma() at the choice's, in mA:
 *
 * | Shunt    | ADCRANGE | Full scale | CURRENT step |
 * |----------|----------|------------|--------------|
 * | 50µΩ     | 1        | 819.2A     | 1.5625mA     |
 * | 81µΩ     | 1        | 505.6A     | 0.9645mA     |
 * | 82µΩ     | 0        | 1,998.0A   | 3.8110mA     |
 * | 125µΩ    | 0        | 1,310.7A   | 2.5mA        |
 * | 200µΩ    | 0        | 819.2A     | 1.5625mA     |
 * | 500µΩ    | 0        | 327.68A    | 0.625mA      |
 * | 10,000µΩ | 0        | 16.384A    | 0.03125mA    |
 *
 * SHUNT_CAL is 4096 for every shunt (ina228.h), so CURRENT is the shunt
 * voltage's code and the shunt and the range scale the conversion: 78.125nV
 * (ADCRANGE 1) or 312.5nV (ADCRANGE 0) over the shunt a step of CURRENT,
 * 3.2 times that times VBUS's step for POWER.  INFO names the range, so the
 * panel converts CHARGE and ENERGY with the same calibration.  A change
 * sets the part up again at its address: the set-up clears CHARGE and
 * ENERGY and the accumulators' epoch counts it.  node_store.h keeps the setting
 * through restarts; a stored value out of range reads as the default.
 *
 * The front end (ina228.h).  The board's voltage factor and current direction
 * are settings of the node too (RCNODE_OP_FRONT, node_store.h); the driver
 * applies them to every reading, and a change sets the part up again, since
 * CHARGE and ENERGY count in the board's direction and at its voltage from
 * there on.  Neither touches the calibration.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "ina228.h"
#include "rcnode.h"
#include "sense_bus.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The INA228, its search and its shunt.  Members are private but
 *         for the tests. */
typedef struct {
    sense_bus_t  *bus;        /**< the sensor bus */
    ina228_t      ina;        /**< the driver, set up at addr while bound */
    ina228_cal_t  cal;        /**< the shunt's calibration at its range */
    uint16_t      shunt_uohm; /**< the shunt in force, µΩ */
    ina228_front_t front;     /**< the board's voltage factor and direction */
    uint8_t       range;      /**< the range choice, RCNODE_RANGE_* */
    uint8_t       addr;       /**< the address of the last find, 0 none */
    uint8_t       next;       /**< the search's next address, 0 none runs */
    uint8_t       fixed;      /**< the only address asked, 0 AUTO */
    bool          bound;      /**< the driver is set up at addr */
    bool          searched;   /**< a search has ended or found */
    bool          other_ti;   /**< this search met 5449h with another die */
    bool          rearmed;    /**< a shunt, range or front end change asked for the next set-up */
    sense_state_t state;      /**< the state while not bound */
    uint32_t      search_at;  /**< when the next search starts */
} psens_t;

/**
 * @brief Whether a shunt is one the setting takes.
 * @param uohm The shunt, µΩ.
 * @return true for RCNODE_SHUNT_MIN_UOHM to RCNODE_SHUNT_MAX_UOHM.
 */
bool psens_shunt_ok(uint32_t uohm);

/**
 * @brief The full scale a shunt gives at the range rcnode_adcrange()
 *        picks, mA: that range's full scale over the shunt, rounded down,
 *        so ina228_calibrate() picks the same range.
 * @param uohm The shunt, µΩ; 0 gives 0.
 * @return The full scale, mA.
 */
uint32_t psens_max_ma(uint16_t uohm);

/**
 * @brief The full scale in force, mA: the shunt's at the range its range
 *        choice gives (rcnode_adcrange_for()).
 * @param s The sensor.
 * @return The full scale, mA.
 */
uint32_t psens_full_ma(const psens_t *s);

/**
 * @brief A new range choice: the calibration, and the bound part set up
 *        again at the next step when the ADCRANGE changes.
 * @param s      The sensor.
 * @param choice RCNODE_RANGE_*.
 * @return false for a choice rcnode_range_ok() refuses: nothing changes.
 */
bool psens_set_range(psens_t *s, uint8_t choice);

/**
 * @brief Set up: nothing bound, a search due at the first step.
 * @param s    The sensor.
 * @param bus  The bus, set up (sense_bus_init()).
 * @param uohm The shunt; one psens_shunt_ok() refuses is the default.
 */
void psens_init(psens_t *s, sense_bus_t *bus, uint16_t uohm);

/**
 * @brief Every tick: the bound part's probe when it is due, else one
 *        address of the search when one is due.
 * @param s      The sensor.
 * @param now_ms The node's ms clock.
 * @return true when the part is online.
 */
bool psens_step(psens_t *s, uint32_t now_ms);

/**
 * @brief A new shunt: the calibration, and the bound part set up again at
 *        the next step.
 * @param s    The sensor.
 * @param uohm The shunt, µΩ.
 * @return false for a value psens_shunt_ok() refuses: nothing changes.
 */
bool psens_set_shunt(psens_t *s, uint32_t uohm);

/**
 * @brief A new voltage factor and current direction: the bound part set up
 *        again at the next step when either changes.
 * @param s        The sensor.
 * @param factor   The factor, 0.001 steps.
 * @param reversed The board measures a discharge as a negative current.
 * @return false for a factor rcnode_factor_ok() refuses: nothing changes.
 */
bool psens_set_front(psens_t *s, uint16_t factor, bool reversed);

/**
 * @brief The timer wake's voltage at the board: a raw VBUS register times the
 *        factor kept through deep sleep.
 * @param raw24  The three bytes of VBUS as read.
 * @param factor The factor, 0.001 steps; 0 and one rcnode_factor_ok() refuses
 *               are 1.000.
 * @return The voltage, µV.
 */
int32_t psens_wake_uv(uint32_t raw24, uint16_t factor);

/**
 * @brief The address setting: AUTO searches 0x40 to 0x4F, a fixed address
 *        asks that one alone.  A change ends the binding; the search
 *        starts at the next step.
 * @param s       The sensor.
 * @param setting RCNODE_I228_AUTO or 0x40 to 0x4F; another value is AUTO.
 * @return true when the setting changed.
 */
bool psens_set_addr(psens_t *s, uint8_t setting);

/**
 * @brief Whether the last set-up was a setting's change, read once: such a
 *        set-up is no reset of the part.
 * @param s The sensor.
 * @return true once after each change of the shunt, the ADCRANGE or the front
 *         end that set a bound part up.
 */
bool psens_take_rearm(psens_t *s);

/**
 * @brief The address of the last find.
 * @param s The sensor.
 * @return 0x40 to 0x4F, 0 before a find or after a search that found none.
 */
uint8_t psens_addr(const psens_t *s);

/**
 * @brief The part's state for STATUS: the driver's while bound, else the
 *        last probe's or search's; SENSE_PART_UNPROBED before the first
 *        search ends.
 * @param s The sensor.
 * @return The state.
 */
sense_state_t psens_state(const psens_t *s);

/**
 * @brief One address asked at once, for the timer wake's check: whether it
 *        holds an INA228.
 * @param bus  The bus.
 * @param addr The address.
 * @param other_ti Set true when it answered 5449h with another die; may be
 *        NULL.
 * @return true for an INA228.
 */
bool psens_is_ina228(sense_bus_t *bus, uint8_t addr, bool *other_ti);

/**
 * @brief The part to its lowest current before sleep: ADC_CONFIG to
 *        shutdown, written only to an INA228.  The online part's address
 *        is taken as it is; another address, the one kept through deep
 *        sleep, is written only after psens_is_ina228() finds an INA228
 *        there, so a board unplugged or swapped for another part in 0x40
 *        to 0x4F (a PCA9685, an ADS1115) is not written.
 * @param bus         The bus.
 * @param online_addr The address of the part online now, 0 for none.
 * @param kept        The address kept from the last find, 0 for none.
 * @return The address written, 0 for none.
 */
uint8_t psens_shut_down(sense_bus_t *bus, uint8_t online_addr, uint8_t kept);

/* ------------------------------------------------ a setting not readable */

/** @brief Whether a window holds a sample from before the shunt, the address
 *         and the front end were known.  Zeroed: none does. */
typedef struct {
    bool doubt;   /**< the window being filled does */
    bool no_addr; /**< ...from before the address was */
    bool no_front; /**< ...from before the front end was */
    bool held;    /**< the last sample was taken without one of the three */
} psens_gate_t;

/**
 * @brief The gate of the windows, once a sample: a closed window with a sample
 *        whose shunt, address or front end was not known loses its values.  It is then
 *        the window of a part that does not answer: no RCNODE_WF_ONLINE,
 *        n 0, no current and no voltage, which every panel shows as no
 *        reading and refuses a switch to ARMED on.  RCNODE_WF_RUN stays;
 *        RCNODE_WF_NO_ADDR names the address as the reason and
 *        RCNODE_WF_NO_FRONT the front end, the shunt has CONFIG's 0.
 * @param g      The gate.
 * @param shunt  The shunt was known before this sample was taken.
 * @param addr   The address setting was.
 * @param front  The voltage factor and direction were.
 * @param w      The window that this sample closed; NULL for none.
 */
void psens_gate_win(psens_gate_t *g, bool shunt, bool addr, bool front,
                    rcnode_pwr_win_t *w);

/**
 * @brief The accumulators' packet of a part that works without a known shunt,
 *        address or front end: no flag, no charge and no energy.  The last sample
 *        decides, as the part has the settings it was taken with: one written
 *        since then is not in force yet.
 * @param g The gate, after the sample's psens_gate_win().
 * @param a The packet; it stays when all were known.
 */
void psens_gate_acc(const psens_gate_t *g, rcnode_pwr_acc_t *a);

/**
 * @brief The part's state in STATUS.
 * @param known The shunt, the address and the front end are known.
 * @param st    The driver's state.
 * @return The rcnode_sensor_t: RCNODE_SENSOR_UNPROBED while one is not known.
 */
uint8_t psens_status(bool known, sense_state_t st);

#ifdef __cplusplus
}
#endif
