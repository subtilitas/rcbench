/**
 * @file
 * @brief The rsn9 servo rail controller: the TPS55285 converter at 0x75
 *        on I2C1, the HUSB238 PD (USB Power Delivery) sink at 0x08 and
 *        the three INA3221 current monitors at 0x40 to 0x42 on I2C0, and
 *        the state machine that starts, tests, watches and stops the rail
 *        by the rules F1, F6 to F9, F11 and F13 of the rsn9 integration
 *        notes, section 10.1.  Pure C: every pin and bus goes through
 *        rsn9_hw_t, so the host suite runs it against a model of the
 *        board.
 *
 * The rail runs only while the hardware gate allows: RAIL_EN high AND the
 * heartbeat monostable in its pulse AND CRIT_N high.  Each time the gate
 * blocks, the converter shuts down and its registers reset; the
 * controller then writes them again from the acknowledge poll (F11).
 *
 * The cutoff of F1 under 0.5ms is the firmware's ADC interrupt, outside
 * this module.  The machine checks VIN_SENSE at each step as well and
 * stops at VIN under 8.0V.
 *
 * The firmware drops RAIL_EN on its own before a flash write and on a
 * latched F1 or F13 cut.  The machine sees that as a converter that
 * stops answering or reads back reset while RAIL_EN is commanded high.
 * With the rail still requested on, it switches every port off, holds
 * (state HOLD, reason GATE_BLOCK) and tries a new enable every 100ms; the
 * start runs F7 step 1 again before any port.  The hardware layer
 * answers each enable: a refused one is the failure EN_REFUSED at a first
 * start, and from HOLD the next attempt 100ms later.
 *
 * The BEC check: every RSN9_BEC_MS in OFF, RUN, HOLD and FAULT, each port
 * whose EN has been low for RSN9_BEC_SETTLE_MS is read on its switched
 * side (INA3221 bus voltage).  RSN9_BEC_MV or more sets its bit in bec, a
 * lower reading clears it, a silent part keeps it; a port on keeps its
 * last bit.  A port is switched on only with its bit clear and a reading
 * taken since its EN last went low (bec_read): an ESC's BEC or another
 * source on it would feed the rail and the other ports, and a reading
 * from before the port was last on says nothing of what is on it now.
 * Outside OFF, RUN, HOLD and FAULT (a start, its tests, the port check)
 * bec_read is cleared for every port, so RUN waits for one settled reading
 * (20ms to 70ms).  A failed read clears the port's bec_read.  In RUN each
 * INA3221 is read at least once a round (its first channel when no port
 * of it is due); one that fails RSN9_INA_LOST_N rounds in a row, counted
 * from the entry into RUN, fails the rail with INA_LOST.  A round makes
 * at most 9 bus-voltage reads (a part is read on its first channel only
 * when none of its ports is due): on board 4, through core 1's queue,
 * 9 x 2,500us = 22.5ms of core 0 at worst, 9 x 330us = 3ms commonly.
 *
 * A board without port switches (SW_FITTED high) never starts the rail:
 * every request is refused with NO_SWITCHES before any bus access or
 * gate test.
 *
 * The port-switch check (state PORTS) runs after F7 to F9 at 5.0V on the
 * first start after init.  The INA3221 bus voltage of each channel is the
 * switched side of its port.  With every PORT_EN low each port reads under
 * 0.5V, else the switch conducts with EN low (PORT_SHORT).  Then one port
 * at a time: EN high, 4ms later a reading over 80% of RAIL is a fitted
 * switch, under it a missing or open one; EN low, 4ms later under 0.5V
 * or still falling (under 90% of the on reading) is off, else
 * PORT_SHORT.  The ports found by the last check that ran to its end are
 * the only ones the controller switches
 * on, whatever SW_FITTED says; a difference from SW_FITTED is reported.
 * No switch found is NO_SWITCHES: the rail never starts until init.
 *
 * rsn9_rail_test() runs a chosen set of the start-up tests at 5.0V and
 * stops the rail after them: the bring-up console's checks.
 *
 * Every failure sets RAIL_EN low, every PORT_EN low and a reason code.
 * A failure of a start-up gate test (F7, F8, F9) holds until
 * rsn9_rail_init(); any other failure holds until the rail is requested
 * off.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RSN9_RAIL_H
#define RSN9_RAIL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The board's pins and buses, as the firmware's hardware layer
 *         provides them.  Every member is required. */
typedef struct rsn9_hw {
    void *ctx; /**< handed to every call */
    /** @brief I2C write: 0 on success, negative on NACK or timeout; bus 0
     *         is I2C0, 1 is I2C1. */
    int  (*i2c_wr)(void *ctx, uint8_t bus, uint8_t addr, const uint8_t *buf, size_t n);
    /** @brief I2C register read: 0 on success, negative on NACK or
     *         timeout. */
    int  (*i2c_rd)(void *ctx, uint8_t bus, uint8_t addr, uint8_t reg, uint8_t *buf, size_t n);
    uint16_t (*vin_mv)(void *ctx);      /**< latest VIN from the ADC sampler, mV */
    uint16_t (*rail_mv)(void *ctx);     /**< latest RAIL, mV */
    /** @brief RAIL_EN (GPIO35).  Low is always taken; true when high was
     *         taken, false when the hardware layer refused it. */
    bool (*rail_en)(void *ctx, bool on);
    void (*port_en)(void *ctx, uint8_t k, bool on); /**< k 0..8, PORT_EN table */
    bool (*crit_n)(void *ctx);          /**< GPIO6, true = high = no critical alert */
    bool (*tps_int_n)(void *ctx);       /**< GPIO36, true = no converter fault */
    bool (*sw_fitted)(void *ctx);       /**< GPIO47 low = switches fitted: true */
    bool (*hb_running)(void *ctx);      /**< heartbeat edges seen on GPIO37 recently */
    void (*hb_pause_req)(void *ctx, uint16_t ms); /**< F8: ask the display to pause IO21 */
    uint32_t (*now_ms)(void *ctx);      /**< the clock, ms */
} rsn9_hw_t;

/** @name Buses and addresses (integration notes 12.5)
 *  @{ */
#define RSN9_BUS_I2C0    0u    /**< INA3221 x 3, HUSB238 */
#define RSN9_BUS_I2C1    1u    /**< TPS55285 only */
#define RSN9_ADDR_TPS    0x75u /**< TPS55285, MODE pin to AGND */
#define RSN9_ADDR_PD     0x08u /**< HUSB238 */
#define RSN9_ADDR_INA    0x40u /**< first INA3221; ports 1-3, then 0x41, 0x42 */
/** @} */

/** @name Counts
 *  @{ */
#define RSN9_PORTS       9u /**< servo ports, k 0..8 */
#define RSN9_INA_PARTS   3u /**< INA3221 parts, three ports each */
#define RSN9_TPS_REGS    7u /**< TPS55285 configuration registers 00h to 06h */
/** @} */

/** @name Voltages and currents
 *  @{ */
#define RSN9_VIN_MIN_MV      8000u /**< F1: RAIL_EN only at VIN 8.0V or more */
#define RSN9_PACK_MAX_MV    21000u /**< F6: highest pack VIN (5S full) */
#define RSN9_RAIL_MAX_MV     9000u /**< F13: RAIL above 9.0V stops the rail */
#define RSN9_SET_MAX_MV      8400u /**< highest set point (REF 063Fh) */
#define RSN9_SET_MIN_MV       800u /**< lowest set point (REF 0050h) */
#define RSN9_TEST_MV         5000u /**< set point of the gate tests */
#define RSN9_RAIL_OFF_MV     1000u /**< F7 to F9: "rail off" is under 1.0V */
#define RSN9_PORT_MIN_MV     2700u /**< ports switch only with RAIL at 2.7V or more */
#define RSN9_PORT_LOW_MV      500u /**< port check: a port under 0.5V is off */
#define RSN9_PORT_ON_PCT       80u /**< port check: a port over 80% of RAIL is on */
#define RSN9_BEC_MV           500u /**< BEC check: a port off at 0.5V or more
                                        has a source of its own */
#define RSN9_CRIT_MA         4000u /**< default INA3221 critical limit per port, and the highest */
/** @brief The lowest critical limit a port takes, mA: 50 steps of the
 *         INA3221's 40µV over the 20mΩ shunt (2mA a step), so a step is 2%
 *         of the limit at most. */
#define RSN9_CRIT_MIN_MA      100u
#define RSN9_SHUNT_UOHM     20000u /**< port shunt, 20mΩ */
#define RSN9_ILIM_PACK_MA    6350u /**< IOUT_LIMIT from a pack */
#define RSN9_LOGIC_MW        3900u /**< F11: board logic load taken off the contract */
#define RSN9_EFF_PERMILLE     900u /**< converter efficiency used for IOUT_LIMIT */
#define RSN9_USB_MA          3000u /**< F11: assumed USB current without a contract */
#ifdef RSN9_F9B_NEGATIVE
/** @brief F9b: a Critical limit under a 0A reading; relies on a signed compare,
 *  which SBOS576C does not state (build option, default off). */
#define RSN9_F9B_LIMIT_MA     (-16)
#else
/** @brief F9b: the lowest positive Critical limit, 0008h (2mA); an alert needs
 *  a reading over it, so a port without a load skips the test. */
#define RSN9_F9B_LIMIT_MA       2
#endif
/** @} */

/** @name Times, ms
 *  @{ */
#define RSN9_ACK_MS          10u /**< F11: acknowledge poll of 0x75 */
#define RSN9_RAMP_MS         50u /**< rail up to 90% of the set point */
#define RSN9_GATE_TEST_MS    20u /**< F7, F9b: rail under 1V this long after the block */
#define RSN9_HB_PAUSE_MS    300u /**< F8: pause asked of the display */
#define RSN9_F8_FALL_MS     251u /**< F8: 211ms monostable + 20ms fall + 20ms link */
#define RSN9_HB_RESUME_MS   500u /**< F8: heartbeat back after the pause ends */
#define RSN9_F9A_MS          50u /**< F9a: hold time with OE = 0, DISCHG = 0 */
#define RSN9_CRIT_CLEAR_MS   10u /**< F9b: CRIT_N high again after the limit returns */
#define RSN9_CHECK_MS       100u /**< F13: register read-back period */
#define RSN9_PD_POLL_MS     500u /**< F6: HUSB238 poll period while running */
#define RSN9_RETRY_MS       100u /**< HOLD: period of a new enable attempt */
#define RSN9_BEC_MS          50u /**< BEC check: period of the reads */
/** @brief BEC check: a port is read this long after its EN went low or a
 *  start-up test touched it, past its switch's output discharge. */
#define RSN9_BEC_SETTLE_MS   20u
/** @brief BEC check: an INA3221 that fails this many reads in a row, one
 *         each RSN9_BEC_MS (500ms), stops a running rail (INA_LOST). */
#define RSN9_INA_LOST_N      10u
/** @brief Port check: a PORT_EN change to the reading.  TPS22810 rise up
 *  to 1.54ms at 9V, then one INA3221 cycle of 6 x 140µs. */
#define RSN9_PORT_SETTLE_MS   4u
/** @} */

/** @name Start-up tests, rsn9_rail_test() and rsn9_status_t.tests_run
 *  @{ */
#define RSN9_TEST_F7    0x01u /**< F7 step 1 */
#define RSN9_TEST_F8    0x02u /**< F8 */
#define RSN9_TEST_F9A   0x04u /**< F9a */
#define RSN9_TEST_F9B   0x08u /**< F9b */
#define RSN9_TEST_PORTS 0x10u /**< the port-switch check */
#define RSN9_TEST_ALL   0x1Fu /**< every test: the first start after init */
/** @} */

/** @name Driver results
 *  @{ */
#define RSN9_OK          0  /**< done */
#define RSN9_E_NACK     (-1) /**< no acknowledge, or a bus timeout */
#define RSN9_E_READBACK (-2) /**< a register read back other than written */
#define RSN9_E_REF      (-3) /**< F13: REF (00h, 01h) read back other than written */
#define RSN9_E_RESET    (-4) /**< MODE read back with OE 0: the registers reset */
/** @} */

/** @brief Controller state. */
typedef enum {
    RSN9_ST_OFF = 0,  /**< RAIL_EN low, no request */
    RSN9_ST_ACK,      /**< RAIL_EN high, polling 0x75 */
    RSN9_ST_RAMP,     /**< converter set, rail rising */
    RSN9_ST_F7,       /**< F7 step 1: RAIL_EN low, waiting 20ms */
    RSN9_ST_F8,       /**< F8: heartbeat paused */
    RSN9_ST_F9A,      /**< F9a: OE = 0, DISCHG = 0, waiting 50ms */
    RSN9_ST_F9B,      /**< F9b: a Critical limit under its reading */
    RSN9_ST_PORTS,    /**< the port-switch check, one port at a time */
    RSN9_ST_RUN,      /**< rail at its set point, ports by request */
    RSN9_ST_HOLD,     /**< RAIL_EN dropped outside the machine: ports off, retrying */
    RSN9_ST_FAULT,    /**< RAIL_EN low, reason held */
} rsn9_state_t;

/** @brief Why the rail stopped or did not start. */
typedef enum {
    RSN9_R_NONE = 0,      /**< no failure */
    RSN9_R_VIN_LOW,       /**< F1: VIN under 8.0V */
    RSN9_R_INA_SETUP,     /**< F11: an INA3221 did not take or hold its limits */
    RSN9_R_F7_STEP0,      /**< F7 step 0: 0x75 answers with RAIL_EN low */
    RSN9_R_NO_HEARTBEAT,  /**< the heartbeat is not running */
    RSN9_R_CRIT,          /**< CRIT_N low: an INA3221 critical alert */
    RSN9_R_NO_ACK,        /**< F11: 0x75 silent 10ms after RAIL_EN high */
    RSN9_R_CONV_WRITE,    /**< a converter register read back other than written */
    RSN9_R_REF_MISMATCH,  /**< F13: REF read back other than written */
    RSN9_R_RAIL_HIGH,     /**< F13: RAIL above 9.0V */
    RSN9_R_RAIL_NOT_UP,   /**< the rail did not reach 90% of its set point in 50ms */
    RSN9_R_F7_GATE,       /**< F7 step 1: rail and 0x75 still up after RAIL_EN low */
    RSN9_R_F7_DISCHARGE,  /**< F7 step 1: 0x75 silent, rail falls too slowly */
    RSN9_R_F8_HEARTBEAT,  /**< F8: rail still up with the heartbeat paused */
    RSN9_R_F9A_LOAD,      /**< F9a: rail fell with OE = 0, DISCHG = 0 */
    RSN9_R_F9B_GATE,      /**< F9b: rail and 0x75 still up after CRIT_N low */
    RSN9_R_F9B_DISCHARGE, /**< F9b: 0x75 silent, rail falls too slowly */
    RSN9_R_INA_CLEAR,     /**< F9b: CRIT_N stays low after the limit returns */
    RSN9_R_CONV_FAULT,    /**< TPS55285 STATUS: short circuit, overvoltage or thermal */
    RSN9_R_GATE_BLOCK,    /**< converter reset or silent while RAIL_EN was
                               commanded high: the machine holds and retries */
    RSN9_R_NO_SWITCHES,   /**< SW_FITTED reads no port switches, or the port
                               check found none: the rail never starts */
    RSN9_R_EN_REFUSED,    /**< the hardware layer refused RAIL_EN high */
    RSN9_R_PORT_SHORT,    /**< port check: a port powered with its EN low */
    RSN9_R_TEST_RUNNING,  /**< RAIL 1 refused: a rsn9_rail_test() run is under way */
    RSN9_R_PORT_MISSING,  /**< a port the port check found no switch on was
                               asked on (POWER write or a session) */
    RSN9_R_PORT_LIVE,     /**< a session's ON refused: its port read no
                               settled RSN9_BEC_MV or less within
                               3000ms of the session's own OFF */
    RSN9_R_INA_LOST,      /**< the BEC check: an INA3221 failed
                               RSN9_INA_LOST_N reads in a row while the
                               rail ran */
    RSN9_R_COUNT          /**< number of reasons */
} rsn9_reason_t;

/** @brief The PD contract as the HUSB238 reports it. */
typedef struct {
    bool     read_ok;  /**< the HUSB238 answered */
    bool     attached; /**< PD_STATUS1 ATTACH: a USB-C source is attached */
    uint16_t mv;       /**< contract voltage, 0 without a contract */
    uint16_t ma;       /**< contract current, 0 without a contract */
} rsn9_contract_t;

/** @brief What the controller reports. */
typedef struct {
    rsn9_state_t    state;     /**< current state */
    rsn9_reason_t   reason;    /**< last failure, RSN9_R_NONE without one */
    rsn9_contract_t contract;  /**< last HUSB238 reading */
    uint16_t        vin_mv;    /**< VIN at the last step */
    uint16_t        rail_mv;   /**< RAIL at the last step */
    uint16_t        set_mv;    /**< requested set point, clamped */
    uint16_t        run_mv;    /**< set point the converter holds: REF as
                                    written and read back; 0 before the
                                    first configure after init or a test */
    uint16_t        ilim_ma;   /**< IOUT_LIMIT written */
    uint16_t        crit_ma[RSN9_PORTS]; /**< each port's critical limit in force, mA */
    uint16_t        ports;     /**< PORT_EN bits driven high, bit k = port k */
    bool            fpwm;      /**< F6: MODE written with FPWM */
    bool            tested;    /**< F7 step 1, F8, F9a and F9b passed or skipped since init */
    bool            f9b_skipped; /**< F9b found no reading over 2mA: skipped, needs a load */
    uint16_t        ack_ms;    /**< last time from RAIL_EN set high to the first 0x75 ACK */
    uint8_t         conv_status; /**< last TPS55285 STATUS (07h) */
    uint8_t         crit_port; /**< port of the last critical alert, 0xFF for none */
    bool            sw_fitted; /**< SW_FITTED: the port switches are fitted */
    uint16_t        restarts;  /**< starts from HOLD since init; saturates */
    bool            ports_checked; /**< the port check has run to its end */
    uint16_t        ports_found; /**< bit k: port k's switch passed the check */
    bool            sw_mismatch; /**< ports_found differs from what SW_FITTED says */
    uint8_t         port_fault;  /**< port of a PORT_SHORT, 0xFF for none */
    uint16_t        port_on_mv[RSN9_PORTS];  /**< port check: reading with EN high */
    uint16_t        port_off_mv[RSN9_PORTS]; /**< port check: reading after EN low */
    uint8_t         tests_run;   /**< RSN9_TEST_* passed in the last start or test run */
    bool            test_only;   /**< a rsn9_rail_test() run is under way */
    uint16_t        f7_fall_ms;  /**< F7 step 1: RAIL_EN low to RAIL under 1.0V; 0 not seen */
    uint16_t        f8_fall_ms;  /**< F8: pause request to RAIL under 1.0V; 0 not seen */
    uint16_t        f9b_fall_ms; /**< F9b: Critical limit set to RAIL under 1.0V; 0 not seen */
    uint16_t        f9a_mv;      /**< F9a: RAIL at the end of the 50ms hold */
    bool            latched;     /**< a start-up test failed: held until init */
    uint16_t        bec;         /**< BEC check: bit k, port k read
                                      RSN9_BEC_MV or more on its switched
                                      side while off */
    uint16_t        bec_read;    /**< BEC check: bit k, port k read since
                                      its EN last went low */
} rsn9_status_t;

/** @brief The controller.  Fields are private; read rsn9_rail_status(). */
typedef struct {
    const rsn9_hw_t *hw;       /**< the board */
    rsn9_state_t  state;       /**< current state */
    rsn9_reason_t reason;      /**< last failure */
    bool          latched;     /**< a gate test failed: held until init */
    bool          want_on;     /**< rail requested on */
    bool          tested;      /**< the full gate test passed since init */
    uint8_t       tests;       /**< RSN9_T_* still to run in this start */
    uint8_t       phase;       /**< step inside a test state */
    uint16_t      set_mv;      /**< requested set point */
    uint16_t      run_mv;      /**< set point the converter holds */
    uint16_t      port_req;    /**< requested ports */
    uint16_t      port_on;     /**< ports driven high */
    uint16_t      crit_ma[RSN9_PORTS]; /**< INA3221 Critical limit per port */
    uint16_t      crit_due;    /**< bit k: port k's limit changed, not yet written in RUN */
    uint16_t      ilim_ma;     /**< IOUT_LIMIT written */
    uint32_t      t0;          /**< start of the current wait */
    uint32_t      next_check;  /**< F13 read-back due */
    uint32_t      next_pd;     /**< F6 HUSB238 poll due */
    uint8_t       img[RSN9_TPS_REGS]; /**< converter registers as written */
    rsn9_contract_t contract;  /**< last HUSB238 reading */
    uint16_t      vin_mv;      /**< VIN at the last step */
    uint16_t      rail_mv;     /**< RAIL at the last step */
    uint8_t       conv_status; /**< last STATUS */
    uint8_t       crit_port;   /**< port of the last critical alert */
    bool          recovering;  /**< this start comes from HOLD */
    bool          crit_seen;   /**< F9b: CRIT_N fell after the low limit */
    bool          f9b_skipped; /**< F9b skipped without a load */
    uint16_t      ack_ms;      /**< last enable-to-ACK time */
    bool          ack_timed;   /**< ACK state entered by RAIL_EN set high */
    uint16_t      restarts;    /**< starts from HOLD since init */
    uint8_t       port_k;      /**< port check: the port under test */
    bool          ports_checked; /**< the port check has run to its end */
    uint16_t      found;       /**< switches found by the last finished port check */
    uint16_t      probe;       /**< switches found so far by the check under way */
    uint8_t       port_fault;  /**< port of a PORT_SHORT */
    uint16_t      port_on_mv[RSN9_PORTS];  /**< port check readings, EN high */
    uint16_t      port_off_mv[RSN9_PORTS]; /**< port check readings, EN low */
    uint8_t       tests_run;   /**< tests passed in this start */
    bool          test_only;   /**< rsn9_rail_test(): stop after the tests */
    uint16_t      f7_fall_ms;  /**< F7 fall time */
    uint16_t      f8_fall_ms;  /**< F8 fall time */
    uint16_t      f9b_fall_ms; /**< F9b fall time */
    uint16_t      f9a_mv;      /**< F9a reading */
    bool          full;        /**< this start runs every test (T_ALL) */
    uint16_t      bec;         /**< BEC check: ports read RSN9_BEC_MV or more */
    uint16_t      bec_read;    /**< BEC check: ports read since EN low */
    uint16_t      opened;      /**< ports switched off since the last
                                    rsn9_rail_take_opened() */
    uint8_t       ina_miss[RSN9_INA_PARTS]; /**< BEC check: failed read
                                    rounds in a row in RUN, per INA3221 */
    uint16_t      bec_seen_on; /**< ports driven high at the last step */
    uint32_t      next_bec;    /**< BEC check due */
    uint32_t      off_since[RSN9_PORTS]; /**< when each port was last off
                                              settled from, ms */
} rsn9_rail_t;

/* ------------------------------------------------------------- drivers */

/**
 * @brief REF code for a set point, clamped to 0050h (0.80V) .. 063Fh
 *        (8.40V) with INTFB = 01 (F13).
 * @param mv set point, mV
 * @return the REF code
 */
uint16_t rsn9_tps_ref_code(uint16_t mv);

/**
 * @brief Write one TPS55285 register and read it back.
 * @param hw  board
 * @param reg register 00h to 06h
 * @param v   value
 * @return RSN9_OK, RSN9_E_NACK or RSN9_E_READBACK
 */
int rsn9_tps_write(const rsn9_hw_t *hw, uint8_t reg, uint8_t v);

/**
 * @brief Write REF in one I2C write, 00h then 01h by auto-increment, the
 *        code clamped to 063Fh, and read both back (F13).  The converter
 *        takes VREF with 01h, so no intermediate value is ever in force.
 * @param hw   board
 * @param code REF code; above 063Fh writes 063Fh
 * @return RSN9_OK, RSN9_E_NACK or RSN9_E_REF
 */
int rsn9_tps_write_ref(const rsn9_hw_t *hw, uint16_t code);

/**
 * @brief Read 00h to 06h and compare them with @p img (F13).
 * @param hw  board
 * @param img registers as written
 * @return RSN9_OK; RSN9_E_NACK; RSN9_E_RESET when MODE reads OE 0 and
 *         @p img has OE 1; RSN9_E_REF for a REF mismatch;
 *         RSN9_E_READBACK for another register
 */
int rsn9_tps_check(const rsn9_hw_t *hw, const uint8_t img[RSN9_TPS_REGS]);

/**
 * @brief Whether 0x75 acknowledges a read of MODE (06h).
 * @param hw board
 * @return true on an acknowledge
 */
bool rsn9_tps_answers(const rsn9_hw_t *hw);

/**
 * @brief Decode HUSB238 PD_STATUS0 and PD_STATUS1.
 * @param s0 PD_STATUS0 (00h)
 * @param s1 PD_STATUS1 (01h)
 * @param c  out; read_ok set true
 */
void rsn9_pd_decode(uint8_t s0, uint8_t s1, rsn9_contract_t *c);

/**
 * @brief Read the contract from the HUSB238 at 0x08 on I2C0.
 * @param hw board
 * @param c  out; read_ok false and the rest 0 when the part is silent
 * @return c->read_ok
 */
bool rsn9_pd_read(const rsn9_hw_t *hw, rsn9_contract_t *c);

/**
 * @brief IOUT_LIMIT for a source (F11), at the highest set point 8.40V:
 *        a pack (HUSB238 read, nothing attached) 6.35A; a contract
 *        (mV x mA − 3.9W) x 0.90 / 8.40V; no readable contract
 *        (3A x VIN − 3.9W) x 0.90 / 8.40V.  Clamped to 0.5A .. 6.35A.
 * @param c      contract
 * @param vin_mv VIN, mV
 * @return the limit, mA
 */
uint16_t rsn9_ilim_ma(const rsn9_contract_t *c, uint16_t vin_mv);

/**
 * @brief F6: FPWM only with the HUSB238 read, no USB-C source attached,
 *        and VIN in the pack range 8.0V .. 21.0V.
 * @param c      contract
 * @param vin_mv VIN, mV
 * @return true when FPWM is allowed
 */
bool rsn9_fpwm_allowed(const rsn9_contract_t *c, uint16_t vin_mv);

/**
 * @brief INA3221 Critical limit register for a signed current over the
 *        20mΩ shunt: 40µV a step in bits 15-3, clamped to the 13-bit
 *        range.
 * @param ma limit, mA; negative gives a limit under a 0A reading
 * @return the register value
 */
uint16_t rsn9_ina_crit_reg(int32_t ma);

/**
 * @brief Set one INA3221 up (F11): Configuration 7007h, the three
 *        Critical limits, Mask/Enable 0400h (latched Critical); read the
 *        limits and the Configuration back; read Mask/Enable to clear a
 *        latched alert.
 * @param hw   board
 * @param part 0..2 (address 0x40 + part)
 * @param ma   Critical limit of its three channels, mA
 * @return RSN9_OK, RSN9_E_NACK or RSN9_E_READBACK
 */
int rsn9_ina_setup(const rsn9_hw_t *hw, uint8_t part, const uint16_t ma[3]);

/**
 * @brief Write one Critical limit and read it back.
 * @param hw   board
 * @param port 0..8
 * @param ma   limit, mA, signed
 * @return RSN9_OK, RSN9_E_NACK or RSN9_E_READBACK
 */
int rsn9_ina_set_crit(const rsn9_hw_t *hw, uint8_t port, int32_t ma);

/**
 * @brief Read the bus voltage of a port's INA3221 channel: the switched
 *        side of the port (8mV a step, bits 15-3).
 * @param hw   board
 * @param port 0..8
 * @param mv   out, mV
 * @return RSN9_OK or RSN9_E_NACK
 */
int rsn9_ina_bus_mv(const rsn9_hw_t *hw, uint8_t port, uint16_t *mv);

/**
 * @brief Read Mask/Enable of every part, which clears a latched alert,
 *        and name the first port whose Critical flag was set.
 * @param hw board
 * @return port 0..8; 0xFF when no flag was set or no part answered
 */
uint8_t rsn9_ina_take_alert(const rsn9_hw_t *hw);

/* ------------------------------------------------------------ machine */

/**
 * @brief Start the controller: RAIL_EN low, every port off, state OFF.
 * @param r  controller
 * @param hw board; kept by pointer
 */
void rsn9_rail_init(rsn9_rail_t *r, const rsn9_hw_t *hw);

/**
 * @brief Run the machine once; call every 1ms to 10ms.
 * @param r   controller
 * @param now hw->now_ms() at the call
 */
void rsn9_rail_step(rsn9_rail_t *r, uint32_t now);

/**
 * @brief Request the rail on at a set point, or off.  Off stops the rail
 *        at once, ends a rsn9_rail_test() run, and clears a failure that
 *        is not a gate-test failure.  On is ignored while a
 *        rsn9_rail_test() run is under way: the run ends with the rail
 *        off, and the next start runs its own tests.
 * @param r  controller
 * @param on true for on
 * @param mv set point, mV; clamped to 0.80V .. 8.40V
 */
void rsn9_rail_request(rsn9_rail_t *r, bool on, uint16_t mv);

/**
 * @brief Run the start-up tests of @p tests at 5.0V, then stop the rail:
 *        RAIL_EN low, every port off, state OFF, tests_run set.  A failure
 *        stops as in a start.  The bring-up console's checks.
 * @param r     controller
 * @param tests RSN9_TEST_* bits; 0 runs the start (F11) without a test
 * @return false, nothing started, unless the state is OFF
 */
bool rsn9_rail_test(rsn9_rail_t *r, uint8_t tests);

/**
 * @brief Request port k on or off.  A port is driven only in RUN with
 *        RAIL at 2.7V or more; off acts at once.
 * @param r  controller
 * @param k  0..8; others are ignored
 * @param on true for on
 */
void rsn9_rail_port_enable(rsn9_rail_t *r, uint8_t k, bool on);

/**
 * @brief The ports the controller switched off since the last call, by
 *        any path, and none from here.
 * @param r controller
 * @return  bit k for port k
 */
uint16_t rsn9_rail_take_opened(rsn9_rail_t *r);

/**
 * @brief Set the Critical limit of one port.  In RUN the controller writes
 *        it to the INA3221 within its next steps, one port a step; in any
 *        other state at the next start with every port's.  A port's limit
 *        is not kept: rsn9_rail_init() sets RSN9_CRIT_MA.
 * @param r  controller
 * @param k  0..8; others are ignored
 * @param ma limit, mA; 0 is the default RSN9_CRIT_MA; clamped to
 *           RSN9_CRIT_MIN_MA to RSN9_CRIT_MA
 */
void rsn9_rail_set_crit(rsn9_rail_t *r, uint8_t k, uint16_t ma);

/**
 * @brief The controller's report.
 * @param r  controller
 * @param st out
 */
void rsn9_rail_status(const rsn9_rail_t *r, rsn9_status_t *st);

/**
 * @brief A short upper-case name of a reason, for the console.
 * @param why reason
 * @return a constant string; "?" outside the enum
 */
const char *rsn9_reason_name(rsn9_reason_t why);

#ifdef __cplusplus
}
#endif

#endif /* RSN9_RAIL_H */
