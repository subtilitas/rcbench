/**
 * @file
 * @brief The servo node(9x)'s status line: one line of key=value pairs that
 *        a program reads, from the rail controller's report and the POWER
 *        page.  Pure C, under the host suite (test_rsn9_kv).
 *
 * The line, version 1, keys in this order, one space between pairs:
 *
 *     rsn9 kv v=1 state=RUN reason=0 kept=0 latch=0 ask=1 set_mv=5000
 *     vin_mv=12000 rail_mv=4990 en=1 cut=0 on=1 want=1 fit=1FF bec=0
 *     trip=0 hb=1 crit=1 tint=1 swf=1 chk=1 rst=0
 *
 * (one line; wrapped here).  Values are decimal, except `cut`, `on`,
 * `want`, `fit`, `bec` and `trip`, which are hexadecimal without a prefix.
 *
 * | Key | Meaning |
 * | --- | --- |
 * | state | the controller's state: OFF, ACK, RAMP, F7, F8, F9A, F9B, PORTS, RUN, HOLD, FAULT |
 * | reason | its last failure, REASON's number (link_pw_reason_name()) |
 * | kept | the failure POWER's REASON keeps until the next RAIL 1 is taken |
 * | latch | 1: a start-up test failed, held until the IOmcu restarts |
 * | ask | 1: the POWER page asks for the rail |
 * | set_mv | the set point, mV |
 * | vin_mv | VIN, mV |
 * | rail_mv | RAIL as measured, mV |
 * | en | RAIL_EN's level, 1 high |
 * | cut | the ADC interrupt's cuts (iomcu_rsn9_hw.h rsn9_cut()) |
 * | on | POWER PORT_ON: bit k, port k+1 driven on |
 * | want | POWER PORT_WANT |
 * | fit | POWER FITTED |
 * | bec | POWER BEC |
 * | trip | POWER TRIPPED |
 * | hb | 1: the display's heartbeat runs |
 * | crit | CRIT_N's level, 1 high (no critical alert) |
 * | tint | TPS_INT_N's level, 1 high (no converter fault) |
 * | swf | 1: SW_FITTED reads the port switches fitted |
 * | chk | 1: the port check has run to its end |
 * | rst | starts from HOLD since the IOmcu started |
 *
 * The longest line is 196 characters: 197 bytes with the console's LF
 * (line feed), so it fits the bench console's line of 200 bytes
 * (PAGE_CONSOLE_OUT_LINE) whole, and 198 bytes with the CR LF of the USB
 * port.  rsn9_kv_parse() reads up to the first CR, LF or 0 with no length
 * limit and ignores pairs after `rst`; a later version that changes a key's
 * meaning or order carries another `v`.  A line cut anywhere before the
 * first digit of `rst` is refused; a cut inside `rst`'s digits is not
 * seen, so a reader takes whole lines only (ended by LF).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RSN9_KV_H
#define RSN9_KV_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "rsn9_rail.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The line's version, `v`. */
#define RSN9_KV_VERSION   1u
/** @brief The longest line with its LF, bytes. */
#define RSN9_KV_LINE_MAX  200u
/** @brief The buffer rsn9_kv_format() needs: the line without its LF and
 *         the terminating 0. */
#define RSN9_KV_BUF       RSN9_KV_LINE_MAX
/** @brief The registers of the POWER page rsn9_kv_fill() reads, 0 to 12
 *         (LINK_PW_COUNT_RSN9). */
#define RSN9_KV_POWER_REGS 13u
/** @brief The release image's line: one every this many ms while a USB
 *         host has the port open. */
#define RSN9_KV_PERIOD_MS 500u

/** @brief The line's values. */
typedef struct {
    uint8_t  state;     /**< rsn9_state_t                                */
    uint8_t  reason;    /**< rsn9_reason_t, REASON's number              */
    uint8_t  kept;      /**< the failure POWER's REASON keeps            */
    bool     latched;   /**< a start-up test failed: held until restart  */
    bool     asked;     /**< the POWER page asks for the rail            */
    uint16_t set_mv;    /**< set point, mV                               */
    uint16_t vin_mv;    /**< VIN, mV                                     */
    uint16_t rail_mv;   /**< RAIL, mV                                    */
    bool     rail_en;   /**< RAIL_EN high                                */
    uint8_t  cut;       /**< the ADC interrupt's cuts                    */
    uint16_t ports_on;  /**< PORT_ON                                     */
    uint16_t port_want; /**< PORT_WANT                                   */
    uint16_t fitted;    /**< FITTED                                      */
    uint16_t bec;       /**< BEC                                         */
    uint16_t tripped;   /**< TRIPPED                                     */
    bool     hb;        /**< the heartbeat runs                          */
    bool     crit_n;    /**< CRIT_N high                                 */
    bool     tps_int_n; /**< TPS_INT_N high                              */
    bool     sw_fitted; /**< SW_FITTED reads the switches fitted         */
    bool     checked;   /**< the port check has run to its end           */
    uint16_t restarts;  /**< starts from HOLD                            */
} rsn9_kv_t;

/** @brief What the line takes from outside the controller's report. */
typedef struct {
    rsn9_reason_t kept;      /**< rsn9_ctl_kept()                        */
    bool          asked;     /**< rsn9_ctl_requested()                   */
    bool          rail_en;   /**< rsn9_rail_en_level()                   */
    uint8_t       cut;       /**< rsn9_cut()                             */
    bool          hb;        /**< rsn9_hw_t hb_running()                 */
    bool          crit_n;    /**< rsn9_hw_t crit_n()                     */
    bool          tps_int_n; /**< rsn9_hw_t tps_int_n()                  */
} rsn9_kv_hw_t;

/** @brief The release image's pace: rsn9_kv_tick(). */
typedef struct {
    uint32_t next_ms; /**< the next line is due                          */
    bool     open;    /**< a host had the port open at the last call     */
} rsn9_kv_tick_t;

/**
 * @brief A state's name.
 * @param state rsn9_state_t.
 * @return "OFF" to "FAULT"; "?" for a value past RSN9_ST_FAULT.
 */
const char *rsn9_kv_state_name(unsigned state);

/**
 * @brief The line's values from the controller's report, POWER registers
 *        0 to 12 as power_page_rd() reads them, and the pins.
 * @param st  The report.
 * @param pw  RSN9_KV_POWER_REGS registers.
 * @param hw  The rest.
 * @param out Receives the values.
 */
void rsn9_kv_fill(const rsn9_status_t *st, const uint16_t *pw,
                  const rsn9_kv_hw_t *hw, rsn9_kv_t *out);

/**
 * @brief The line, without its LF.
 * @param kv  The values.
 * @param buf Receives the line; RSN9_KV_BUF bytes hold every line.
 * @param cap Its size.
 * @return The length; 0, with buf "" when cap allows, for a line that
 *         does not fit.
 */
size_t rsn9_kv_format(const rsn9_kv_t *kv, char *buf, size_t cap);

/**
 * @brief Read a line.
 * @param line The line; a CR (carriage return) or LF at its end is taken.
 * @param out  Receives the values; untouched on a refusal.
 * @return true for a version 1 line with every key in order and every
 *         value in range; false otherwise (another version, a missing or
 *         misplaced key, a cut line, a bad number).
 */
bool rsn9_kv_parse(const char *line, rsn9_kv_t *out);

/**
 * @brief Whether a line is due: at once when a host opens the port, then
 *        every RSN9_KV_PERIOD_MS while it stays open.  A pass that comes
 *        late takes one line, not the ones it missed.
 * @param t    The pace; zero at start.
 * @param now  The pass's clock, ms.
 * @param host A USB host has the port open.
 * @return true when the line is due this pass.
 */
bool rsn9_kv_tick(rsn9_kv_tick_t *t, uint32_t now, bool host);

#ifdef __cplusplus
}
#endif

#endif /* RSN9_KV_H */
