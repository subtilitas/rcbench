/**
 * @file
 * @brief A bus receiver's channels on the PWM outputs, decoded on the IOmcu:
 *        the RX_PASS page's rules (docs/LinkRx.md).
 *
 * The listener of rx_port.h: each byte the receiver line takes is fed to the
 * decoder of the bus (shared/rxbus: S.BUS, SUMD or, since 4.58, PPM), and a
 * complete frame commands the bank's channels in the pass that took its last
 * byte.  The receiver's 1000us to 2000us is the command 0 to 1000, so the bank's
 * endpoints, slew and role act on it as on any command: with the default
 * endpoints the pulse equals the receiver's pulse to 1us.  MAP names, for each
 * of the bank's channels 1 to 16, the receiver channel that feeds it and
 * whether it is reversed (command 1000 minus the value).
 *
 * | State | Trigger | Mapped outputs |
 * |---|---|---|
 * | OFF | not enabled | the bench's |
 * | WAIT | enabled, fewer than 3 good frames in a row | no pulse |
 * | LIVE | good frames | follow the frame |
 * | HOLD | frame-lost flag, a frame dropped for a CRC, footer, parity or framing error | the last value |
 * | FAILSAFE | the frame carries the failsafe flag | no pulse at once |
 * | SILENT | no good frame for the bus's timeout (rxbus_silent_ms()) | no pulse |
 *
 * Back to LIVE after 3 good frames in a row without the failsafe flag, from
 * WAIT, FAILSAFE and SILENT, with no new ARM; from HOLD after one.  Silence
 * below the timeout leaves the state and the value as they are.  A channel
 * the frame lacks (SUMD with 6 channels, MAP says 8) carries no pulse and sets
 * RX_PASS's MISSING flag.  A bus's failsafe is a state, not a bench error.
 *
 * PPM (the sum signal, bus 7, since 4.58) has no failsafe flag, so FAILSAFE is
 * never entered: the outputs follow what the receiver sends, including a
 * failsafe position it keeps sending.  The line's bytes are the pin's edges,
 * 2 bytes each; a record the line lost, a glitch, a missed edge, a slot out
 * of range and a channel count the lock does not hold drop the frame in
 * progress (HOLD, counted in BAD) and no value of it reaches an output.  The
 * decoder shows a frame only after 2 frames with the same channel count, then
 * 3 good frames end WAIT: 5 frames before the first pulse.  Silence is
 * 100ms (rxbus_silent_ms()).  The slot's width in us is the value, so 1000us
 * to 2000us is the command 0 to OUT_SPAN as for SUMD.
 *
 * The S.BUS scale (since 4.56) is part of ENABLE: bits 1 to 2 name the
 * sbus_scale_t that turns the receiver's count into a pulse, FUTABA (0) when
 * they are clear.  ENABLE reads back as written while the pass-through runs,
 * so the panel compares what it asked with what runs.  A write of ENABLE 1
 * with another scale than the one that runs restarts the decoder like an ON:
 * WAIT, no pulse before 3 good frames in the new scale, the bank SAFE
 * (LINK_NACK_BUSY otherwise).  No frame decoded in one scale feeds a pulse
 * after the scale changed.
 *
 * The line stopping (STOP, ABORT, CLOSE, a lost heartbeat or link, an error's
 * stop edge) clears ENABLE: the mapped outputs go to rest and stay with the
 * bench until a write of ENABLE 1 (rx_pass_step()).  ENABLE 1 and a MAP change
 * are taken only while the bank is SAFE (LINK_NACK_BUSY otherwise); ENABLE 0 is
 * taken at any time and acts in the same pass.  A channel whose role is
 * throttle, or that a DShot, bidirectional DShot or PPM slot renders, cannot
 * be mapped (LINK_NACK_BAD_VALUE), and one that becomes such goes back to the
 * bench in the next pass with LINK_RP_F_DROPPED set.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RX_PASS_H
#define RCBENCH_RX_PASS_H

#include <stdbool.h>
#include <stdint.h>

#include "link_pages.h"
#include "outputs.h"
#include "rx_port.h"
#include "rxbus_ppm.h"
#include "rxbus_sbus.h"
#include "rxbus_sumd.h"
#include "rxu_ring.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Good frames in a row that end WAIT, FAILSAFE and SILENT. */
#define RX_PASS_RESUME_FRAMES 3u
/** @brief The value of a receiver pulse that is the command 0, us. */
#define RX_PASS_US_MIN 1000u
/** @brief The value of a receiver pulse that is the command OUT_SPAN, us. */
#define RX_PASS_US_MAX 2000u

/** @brief What a write of RX_PASS is judged against. */
typedef struct {
    bool  armed;    /**< the bank is ARMED for any role                     */
    bool  line_run; /**< RX_CTL holds the line and it listens               */
    uint8_t bus;    /**< the bus RX_CTL opened, an rxu_bus_t                */
} rx_pass_ctx_t;

/** @brief The pass-through.  Not to be moved after rx_pass_init(). */
typedef struct {
    outputs_t   *o;                      /**< the bank                      */
    union {
        rxbus_sbus_t sbus;               /**< the S.BUS decoder             */
        rxbus_sumd_t sumd;               /**< the SUMD decoder              */
        rxbus_ppm_t  ppm;                /**< the PPM decoder               */
    } mem;                               /**< the decoder in use: one at a
                                              time, so the IOmcu keeps the
                                              size of the larger            */
    rxbus_t     *dec;                    /**< the one in use, or NULL       */
    uint16_t     map[LINK_RP_CHANNELS];  /**< MAP as written                */
    uint16_t     us[LINK_RP_CHANNELS];   /**< the newest good frame, us     */
    rxbus_stats_t seen;                  /**< the decoder's counters at the
                                              last byte                     */
    uint32_t     frames;                 /**< good frames since ENABLE      */
    uint32_t     bad;                    /**< frames dropped since ENABLE   */
    uint32_t     last_good_ms;           /**< the last good frame, or ENABLE */
    uint32_t     last_frame_ms;          /**< the last frame of any kind    */
    uint32_t     silent_ms;              /**< the bus's timeout, ms         */
    uint16_t     missing;                /**< bit k: mapped, not in the frame */
    uint16_t     stale;                  /**< bit k: mapped, no frame since
                                              the entry changed: no pulse   */
    uint16_t     flags;                  /**< LINK_RP_F_DROPPED and _CUT    */
    uint8_t      state;                  /**< a link_rxp_state_t            */
    uint8_t      bus;                    /**< the bus decoded; 0xFF none    */
    uint8_t      scale;                  /**< the S.BUS scale decoded with, an
                                              sbus_scale_t; 0 off or SUMD   */
    uint8_t      nch;                    /**< channels in the newest frame  */
    uint8_t      good_run;               /**< good frames in a row          */
    bool         enabled;                /**< the pass-through runs         */
    bool         have_good;              /**< a good frame since ENABLE     */
} rx_pass_t;

/**
 * @brief The pass-through at a start: off, nothing mapped.
 *
 * @param p The pass-through.
 * @param o The bank it commands.
 */
void rx_pass_init(rx_pass_t *p, outputs_t *o);

/**
 * @brief A write of RX_PASS.
 *
 * Registers 9 to 25 (ENABLE and MAP) take a write, alone or together, whole
 * or not at all: LINK_NACK_BAD_RANGE past the page, LINK_NACK_READ_ONLY for a
 * window that touches another register, LINK_NACK_BAD_VALUE for an ENABLE
 * above LINK_RP_EN_ON | LINK_RP_EN_SCALE, a scale of 3, a scale without ON,
 * a scale other than 0 with a bus other than S.BUS, a MAP register with a bit
 * outside LINK_RP_MAP_CH and LINK_RP_MAP_REVERSE, a receiver channel above 16, REVERSE without a channel,
 * a channel that cannot be mapped, or ENABLE 1 with the line not open on a
 * bus the IOmcu decodes (S.BUS, SUMD, PPM), and LINK_NACK_BUSY for ENABLE 1
 * or a changed MAP while the bank is ARMED.  The same registers written as
 * they stand are taken.
 *
 * @param p   The pass-through.
 * @param off First register.
 * @param n   Registers.
 * @param in  The values.
 * @param c   What the bench says now.
 * @param now_ms The clock, ms.
 * @return 0, or the LINK_NACK_* code, with nothing changed.
 */
uint8_t rx_pass_write(rx_pass_t *p, uint8_t off, uint8_t n,
                      const uint16_t *in, const rx_pass_ctx_t *c,
                      uint32_t now_ms);

/**
 * @brief A read of RX_PASS.
 *
 * @param p      The pass-through.
 * @param off    First register.
 * @param n      Registers.
 * @param out    Receives them.
 * @param now_ms The clock, ms, for AGE_MS.
 */
void rx_pass_read(const rx_pass_t *p, uint8_t off, uint8_t n, uint16_t *out,
                  uint32_t now_ms);

/**
 * @brief The listener of rx_port_tap(): one byte of the line.
 *
 * A byte with a parity or framing error drops the frame it is in and counts
 * it.  Nothing is done while the pass-through is off.
 *
 * @param ctx    The rx_pass_t.
 * @param ev     The byte.
 * @param now_ms The clock of this pass, ms.
 */
void rx_pass_tap(void *ctx, const rxu_ev_t *ev, uint32_t now_ms);

/**
 * @brief The listener of a loss on the line: the frame in progress is
 *        dropped and counted.
 *
 * @param ctx The rx_pass_t.
 */
void rx_pass_tap_lost(void *ctx);

/**
 * @brief One pass of the main loop, before the bank's step: ENABLE cleared when
 *        the line does not listen, a mapped channel that became a throttle or
 *        a DShot or PPM output sent back to the bench, the silence timeout,
 *        the held value kept alive, and the bank told which channels are fed
 *        and which carry no pulse.
 *
 * @param p        The pass-through.
 * @param line_run RX_CTL holds the line and it listens.
 * @param now_ms   The clock, ms.
 */
void rx_pass_step(rx_pass_t *p, bool line_run, uint32_t now_ms);

/**
 * @brief A write of RX_CTL, and what it does to the pass-through: when the
 *        page took and performed an OPEN, CLOSE or REFORMAT
 *        (SEQ moved, no refusal), the line's source changed, so an enabled pass-through stops
 *        at once (ENABLE 0, no pulse, flag LINK_RP_F_BUS) and its decoder is
 *        dropped; ON asks again for the bus the line then carries.  A refused
 *        operation, a frame sent again and any other write change nothing.
 *
 * @param p      The pass-through.
 * @param port   The RX_CTL page.
 * @param off    First register of the write.
 * @param n      Registers written.
 * @param in     The registers.
 * @param now_ms The clock, ms.
 * @return rx_port_write()'s answer: 0 or a NACK reason.
 */
uint8_t rx_pass_rx_ctl_write(rx_pass_t *p, rx_port_t *port, uint8_t off,
                             uint8_t n, const uint16_t *in, uint32_t now_ms);

/**
 * @brief The state a screen shows.
 *
 * @param p The pass-through, may be NULL.
 * @return a link_rxp_state_t; LINK_RXP_OFF for NULL.
 */
link_rxp_state_t rx_pass_state(const rx_pass_t *p);

/**
 * @brief The bank channels the pass-through feeds: ENABLE 1 and MAP not 0.
 *
 * @param p The pass-through, may be NULL.
 * @return Bit k for channel k; 0 while off.
 */
uint16_t rx_pass_fed(const rx_pass_t *p);

/**
 * @brief The bank channels that carry the receiver's value now.
 *
 * @param p The pass-through, may be NULL.
 * @return Bit k for channel k; 0 outside LIVE and HOLD.
 */
uint16_t rx_pass_pulsing(const rx_pass_t *p);

/**
 * @brief The command a receiver pulse is: its width over 1000us to 2000us as
 *        0 to OUT_SPAN, clamped, and reversed when asked.
 *
 * @param us      The receiver's pulse, us.
 * @param reverse OUT_SPAN minus the command.
 * @return The command, 0 to OUT_SPAN.
 */
uint16_t rx_pass_command(uint16_t us, bool reverse);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_RX_PASS_H */
