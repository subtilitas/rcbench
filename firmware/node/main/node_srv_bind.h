/**
 * @file node_srv_bind.h
 * @brief The servo node's reading of the bank's bindings: which slot
 *        drives each of the 9 servo outputs S1 to S9, with which driver,
 *        and whether it is a throttle.  Pure C, under the host suite
 *        (test_node_srv_view).
 *
 * Board 3 (the Core2350B, IOMCU_BOARD=rsn) drives S1 to S9 from GPIO 16,
 * 18, ... 32 (rsn_pins.h); board 4 (the rsn9 carrier's RP2354B) from GPIO
 * 20, 16, 18, 24, 22, 26, 28, 30, 32 (rsn9_pins.h).  A slot of OUTPUTS or
 * OUTPUTS_HI whose PIN is output k's GPIO drives output k.  A slot is a
 * throttle when its driver is DShot or bidirectional DShot, or, once
 * CHAN_CFG and CHAN_CFG_HI have been read, when any channel of its RANGE
 * (from its first, count of them; at least the first) has the throttle's
 * ROLE: a PPM slot renders every channel of its range, and the IOmcu
 * writes CONTROL THROTTLE to every channel with that ROLE (CHAN_CFG reads
 * 0, the throttle's ROLE, before it is read).  A programming port of PROG whose PIN is output k's GPIO and
 * whose FUNC is not NONE drives output k too: the IOmcu's own rule for an
 * active port (active_ports() of iomcu_rsn.c, rsn9_glue_active()).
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

/** @brief The servo outputs, S1 to S9. */
#define NSB_OUTS 9u

/** @brief One output's slot as OUTPUTS names it. */
typedef struct {
    uint8_t  driver;   /**< LINK_DRIVER_*; LINK_DRIVER_NONE without a slot */
    uint8_t  channel;  /**< the slot's first channel, 0 to 15 */
    uint16_t rate;     /**< RATE_HZ: frames a second, kbit/s for DShot */
    bool     throttle; /**< a throttle (see the file's text) */
} nsb_out_t;

/**
 * @brief Output @p k's GPIO on a board.
 * @param board IDENTITY's board: 3 or 4.
 * @param k     Output 0 to 8 (S1 to S9).
 * @return The GPIO; 0xFF for another board or past S9.
 */
uint8_t nsb_pin(uint16_t board, unsigned k);

/**
 * @brief Whether CHAN_CFG and CHAN_CFG_HI have been read.
 * @param read_rows node_srv_view_t's read_rows.
 * @return true when both were.
 */
bool nsb_cfg_read(uint32_t read_rows);

/**
 * @brief Each output's slot.  The first slot, in slot order, whose PIN is
 *        the output's GPIO and whose driver is not NONE takes it.
 * @param board    IDENTITY's board.
 * @param outputs  OUTPUTS then OUTPUTS_HI, LINK_OS_ALL registers.
 * @param chan_cfg CHAN_CFG then CHAN_CFG_HI, LINK_CC_ALL registers.
 * @param cfg_read CHAN_CFG has been read: a ROLE counts.
 * @param out      Receives NSB_OUTS entries.
 */
void nsb_outputs(uint16_t board, const uint16_t *outputs,
                 const uint16_t *chan_cfg, bool cfg_read, nsb_out_t *out);

/**
 * @brief The outputs a programming port drives: its PIN an output's GPIO,
 *        its FUNC not NONE (a programming session or the port's pulse),
 *        and its FLAGS bit LINK_PG_F_REFUSED clear (a refused port holds
 *        no pin).
 * @param board IDENTITY's board.
 * @param prog  PROG, LINK_PG_REGS registers.
 * @return Bit k for output k.
 */
uint16_t nsb_prog_outputs(uint16_t board, const uint16_t *prog);

/**
 * @brief The outputs a DShot programming port drives: the IOmcu gives a
 *        DShot port's channel the throttle role, so CONTROL THROTTLE
 *        reaches it (prog_port.c).
 * @param board IDENTITY's board.
 * @param prog  The PROG page as read.
 * @return Bit k for output k.
 */
uint16_t nsb_prog_throttles(uint16_t board, const uint16_t *prog);

/**
 * @brief The throttles among the outputs.
 * @param out NSB_OUTS entries.
 * @return Bit k for output k.
 */
uint16_t nsb_throttles(const nsb_out_t *out);

/**
 * @brief A throttle's protocol as a tile writes it: "D150", "D300",
 *        "D600", "D1200" for DShot, "BD300", "BD1200" and the like for
 *        bidirectional DShot (RATE_HZ as written, 0 to 65535),
 *        "PPM", "PWM".
 * @param o   The output.
 * @param buf Receives the text.
 * @param n   Its size, 8 or more.
 * @return The length; 0 without a driver or for a small buffer.
 */
size_t nsb_proto(const nsb_out_t *o, char *buf, size_t n);

/**
 * @brief The pulse an output's PWM slot is commanded to, from CHANNELS and
 *        CHAN_CFG: MIN_US plus the command's share of MAX_US - MIN_US,
 *        rounded down.  Board 4 has no capture of its outputs; this is
 *        what it renders while ARMED.
 * @param o        The output.
 * @param channels CHANNELS then CHANNELS_HI, LINK_CH_ALL registers.
 * @param chan_cfg CHAN_CFG then CHAN_CFG_HI, LINK_CC_ALL registers.
 * @return The pulse, µs; 0 without a PWM slot.
 */
uint16_t nsb_pulse_us(const nsb_out_t *o, const uint16_t *channels,
                      const uint16_t *chan_cfg);

#ifdef __cplusplus
}
#endif
