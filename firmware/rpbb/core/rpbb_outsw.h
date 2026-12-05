/**
 * @file rpbb_outsw.h
 * @brief Output disconnect (DCON) and leg enable (OE) sequence of one
 *        rpbb converter, and the heartbeat line of the external
 *        monostable.
 *
 * Board facts (schematic, "Output disconnect" and "Leg disable,
 * heartbeat and discharge"):
 * - DCONk high connects output k through two back-to-back MOSFETs driven
 *   by a VOM1271 photovoltaic driver.  The switch also needs HB_OK.  It
 *   closes in about 4ms typical, 18ms worst case (6uA minimum short-circuit
 *   current into about 110nC of gate charge).  Its opening time with this
 *   gate load is not specified (24us at 200pF).
 * - OEkA, OEkB high = that leg's buffer off.  FLTk = TRIP_Ik OR TRIP_Vk
 *   OR HB_FAULT also turns both legs off.
 * - HB_OK stays high while HB rises at least every 10ms (74LVC1G123,
 *   100kOhm x 100nF, typical; the K-factor spread is not read).
 *
 * Sequence per converter, evaluated every control tick:
 *
 * | State   | DCON | Legs may switch | Leaves to |
 * |---------|------|-----------------|-----------|
 * | OPEN    | low  | no  | CLOSING when connect is asked, no fault, HB_OK |
 * | CLOSING | high | no  | CLOSED 18ms after DCON went high |
 * | CLOSED  | high | when run is asked | |
 * | CLAMPED | low  | no  | OPEN when CLAMPk is low and VOUT < trip level |
 *
 * Any fault, a lost heartbeat or connect no longer asked returns to OPEN
 * at once, from every state: legs off and DCON low in the same tick (the
 * hardware layer writes OE high before DCON low).  A stop that is not a
 * fault (run no longer asked, a braking overvoltage stop) keeps the
 * output connected, so the discharge through the clamp also reaches the
 * terminal side and a restart needs no new 18ms wait.
 *
 * Clamp current: CLAMPk goes high 10us after the output's over-voltage
 * clamp carries more than 0.08A (0.036A to 0.124A with the comparator
 * offset), i.e. something drives the output above
 * its trip level (an external source, energy from the load).  That
 * output goes to CLAMPED from every state in the same tick: legs off,
 * DCON low, which separates an external source from the clamp.  It stays
 * there while CLAMPk is high or VOUT is at or above the trip level, then
 * goes to OPEN and needs the 18ms wait again.  The other output runs on.
 *
 * Heartbeat line: the HB GPIO toggles every 2ms (a rising edge every 4ms)
 * while the control loop runs, and stays low from the first check that
 * finds it stopped.
 *
 * Plain C11, no SDK header.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_OUTSW_H
#define RPBB_OUTSW_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Worst-case closing time of the output disconnect, us. */
#define RPBB_DCON_CLOSE_US 18000u
/** @brief Heartbeat line half period, us: a rising edge every 4ms. */
#define RPBB_HB_HALF_US 2000u
/** @brief Monostable time: HB must rise at least this often, us. */
#define RPBB_HB_MONO_US 10000u

/** @brief Disconnect state of one output. */
typedef enum {
    RPBB_SW_OPEN = 0, /**< disconnected */
    RPBB_SW_CLOSING,  /**< DCON high, waiting for the switch */
    RPBB_SW_CLOSED,   /**< connected */
    RPBB_SW_CLAMPED,  /**< opened by clamp current, held off */
} rpbb_sw_state_t;

/** @brief Sequence state of one converter. */
typedef struct {
    rpbb_sw_state_t st; /**< state */
    uint32_t since_us;  /**< time DCON went high */
} rpbb_outsw_t;

/** @brief Inputs of one tick. */
typedef struct {
    bool connect; /**< output connection asked */
    bool run;     /**< switching asked */
    bool fault;   /**< fault latched */
    bool hb_ok;   /**< heartbeat line running */
    bool clamp;   /**< CLAMPk high: clamp current above 0.08A, outside a discharge */
    int32_t vout_mv;  /**< output voltage (VOUT_PRE), mV */
    int32_t vtrip_mv; /**< over-voltage trip level of the output, mV */
} rpbb_outsw_in_t;

/** @brief Outputs of one tick. */
typedef struct {
    bool dcon;    /**< DCON level */
    bool legs_on; /**< OE lines may go low */
    bool clamped; /**< held off by a clamp event */
} rpbb_outsw_out_t;

/** @brief Heartbeat line state. */
typedef struct {
    bool level;       /**< HB level */
    bool stopped;     /**< the loop was found stopped; HB stays low */
    uint32_t last_us; /**< time of the last toggle */
} rpbb_hbout_t;

/**
 * @brief Start in OPEN.
 * @param s sequence
 */
void rpbb_outsw_init(rpbb_outsw_t *s);

/**
 * @brief Run one tick.
 * @param s      sequence
 * @param in     inputs
 * @param now_us time, us (wraps at 2^32)
 * @return DCON level and leg permission
 */
rpbb_outsw_out_t rpbb_outsw_step(rpbb_outsw_t *s, const rpbb_outsw_in_t *in,
                                 uint32_t now_us);

/**
 * @brief Start the heartbeat line low at @p now_us.
 * @param h      line state
 * @param now_us time, us
 */
void rpbb_hbout_init(rpbb_hbout_t *h, uint32_t now_us);

/**
 * @brief Level of the HB line.
 * @param h       line state
 * @param loop_ok control loop running (rpbb_hb_check())
 * @param now_us  time, us (wraps at 2^32)
 * @return the HB level: toggled when 2ms have passed since the last
 *         toggle time (the toggle times keep a 2ms grid while the calls
 *         come at least every 2ms); low for good once @p loop_ok was
 *         false
 */
bool rpbb_hbout_step(rpbb_hbout_t *h, bool loop_ok, uint32_t now_us);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_OUTSW_H */
