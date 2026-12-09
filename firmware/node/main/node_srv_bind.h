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
 * throttle when its driver is DShot or bidirectional DShot, or when its
 * first channel's ROLE on CHAN_CFG is the throttle.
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
 * @brief Each output's slot.  The first slot, in slot order, whose PIN is
 *        the output's GPIO and whose driver is not NONE takes it.
 * @param board    IDENTITY's board.
 * @param outputs  OUTPUTS then OUTPUTS_HI, LINK_OS_ALL registers.
 * @param chan_cfg CHAN_CFG then CHAN_CFG_HI, LINK_CC_ALL registers.
 * @param out      Receives NSB_OUTS entries.
 */
void nsb_outputs(uint16_t board, const uint16_t *outputs,
                 const uint16_t *chan_cfg, nsb_out_t *out);

/**
 * @brief The throttles among the outputs.
 * @param out NSB_OUTS entries.
 * @return Bit k for output k.
 */
uint16_t nsb_throttles(const nsb_out_t *out);

/**
 * @brief A throttle's protocol as a tile writes it: "D150", "D300",
 *        "D600" for DShot, "BD300" and the like for bidirectional DShot,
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
