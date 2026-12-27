/**
 * @file
 * @brief The CHANNELS, CHAN_CFG and OUTPUTS pages (0x13, 0x23, 0x22) and their
 *        _HI halves (0x3C to 0x3E): what each output is asked for, what a
 *        channel is and which driver renders it on which pin.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LINK_PAGES_OUTPUTS_H
#define RCBENCH_LINK_PAGES_OUTPUTS_H

#include <stdint.h>

/**
 * @brief The first minor that refuses a pulse longer than its frame with
 * LINK_NACK_BAD_VALUE: an endpoint above out_pwm_pulse_max() of the rate the
 * PWM output runs at, on CHAN_CFG, OUTPUTS, BIND, SERVO and PROG, and a stored
 * slot with one starts unbound.
 *
 * Minor 15 takes the write and clamps the pulse to the frame's last count,
 * while the page reads back the endpoint written.
 */
#define LINK_MINOR_PULSE_FRAME 16u

/**
 * @brief The first minor with 16 slots and 16 channels: CHANNELS_HI,
 *        CHAN_CFG_HI, OUTPUTS_HI, BIND_CFG_HI, BIND_OUT_HI and
 *        LINK_BD_COMMIT_ALL, and WATCH values for outputs 9 to 16.
 *
 * An older IOmcu refuses the five pages with LINK_NACK_BAD_PAGE and
 * LINK_BD_COMMIT_ALL with LINK_NACK_BAD_RANGE; its bank has 8 slots, and
 * a slot's RANGE that names a channel past 8 is taken and drives nothing.
 * An older panel never writes the new pages and commits with
 * LINK_BD_COMMIT: slots 9 to 16 and channels 9 to 16 stay as they are.
 */
#define LINK_MINOR_OUT16 41u

/*
 * The three output pages.  Every output protocol has a proportion of travel
 * and a driver that renders it, so that is what the wire carries:
 *
 *   CHANNELS  what each output is asked for, and nothing else.  Hot: written
 *             many times a second, and the only page in the group that is.
 *   CHAN_CFG  what a channel is (throttle or surface), how fast it may move,
 *             and the pulse widths its ends correspond to.
 *   OUTPUTS   which driver renders which channels, on which pin, how often.
 *
 * Eight of each a page.  At four registers per slot, eight slots fit a page
 * of LINK_MAX_REGS registers; eight is also the number of servo outputs the
 * bench has and the number of channels PPM (pulse-position modulation)
 * carries.  From protocol 4.41 each page has a second half, the _HI page,
 * for slots 9 to 16 and channels 9 to 16, laid out as the first: register
 * r of OUTPUTS_HI is register r of OUTPUTS for slot r / 4 + 8, and
 * register c of CHANNELS_HI is channel c + 8.  A slot in either half may
 * render any of the 16 channels.
 */

#define LINK_OUT_SLOTS     8u  /**< slots of one OUTPUTS page */
#define LINK_OUT_CHANNELS  8u  /**< channels of one CHANNELS page */
/** @brief Slots over OUTPUTS and OUTPUTS_HI (4.41): the bank's slots. */
#define LINK_OUT_SLOTS_ALL     (2u * LINK_OUT_SLOTS)
/** @brief Channels over CHANNELS and CHANNELS_HI (4.41): the channels a slot
 *         may render. */
#define LINK_OUT_CHANNELS_ALL  (2u * LINK_OUT_CHANNELS)

/** @brief A command runs 0..LINK_CH_SPAN across the channel's own travel. */
#define LINK_CH_SPAN    1000u

/* --- what each output is asked for */
#define LINK_CH_COUNT   LINK_OUT_CHANNELS  /**< registers of the CHANNELS page: one a channel */
/** @brief CHANNELS and CHANNELS_HI as one array: channel c at register c. */
#define LINK_CH_ALL     LINK_OUT_CHANNELS_ALL

/* --- what a channel is.  Four registers each, and a channel must be written
 *     whole: min and max are a pair, and a range half-applied is a range
 *     nothing is clamped against. */
enum {
    LINK_CC_ROLE    = 0, /**< 0 throttle, 1 surface                     */
    LINK_CC_SLEW    = 1, /**< span a second, 0 to LINK_CC_SLEW_MAX; 0 means at once */
    LINK_CC_MIN_US  = 2, /**< the pulse a command of 0 renders as       */
    LINK_CC_MAX_US  = 3, /**< and of LINK_CH_SPAN                       */
    LINK_CC_STRIDE  = 4, /**< registers a channel */
};
#define LINK_CC_COUNT  (LINK_OUT_CHANNELS * LINK_CC_STRIDE)  /**< registers of the CHAN_CFG page: LINK_CC_STRIDE a channel */
/** @brief CHAN_CFG and CHAN_CFG_HI as one array, CHAN_CFG first. */
#define LINK_CC_ALL    (LINK_OUT_CHANNELS_ALL * LINK_CC_STRIDE)

/**
 * @brief The fastest slew a write may name, in thousandths of the span a
 * second: 3000, 300%/s, the panel's own maximum.
 *
 * A higher value is refused with BAD_VALUE.
 */
#define LINK_CC_SLEW_MAX 3000u

#define LINK_CC_ROLE_THROTTLE 0u  /**< ROLE 0 */
#define LINK_CC_ROLE_SURFACE  1u  /**< ROLE 1 */

/**
 * @brief A channel's range before anything is written, and the widest range the
 * IOmcu accepts for the limits themselves.
 *
 * The floor is a 760us tail servo's: its travel ends at 410us, and a standard
 * servo asked for that buzzes rather than moves.
 *
 * The limits are enforced at the IOmcu, the end holding the wire, so a
 * restarted, reflashed or wrong host cannot drive a servo into its stops.
 *
 * A PWM output's endpoints also fit its frame (since 4.16): neither longer
 * than out_pwm_pulse_max() of the rate the output runs at, one microsecond
 * under the period -- 1784us at 560Hz, 2499us at 400Hz.  Below 400Hz
 * the ceiling is the shorter of the two.  A write that would leave a
 * longer one is refused with BAD_VALUE (outputs_pulse_check()).
 */
#define LINK_CC_DEFAULT_MIN 1000u
#define LINK_CC_DEFAULT_MAX 2000u  /**< the MAX_US of a channel before anything is written, us */
#define LINK_CC_FLOOR_US     400u  /**< the lowest pulse a write may name, us */
#define LINK_CC_CEILING_US  2500u  /**< the highest pulse a write may name, us */

/**
 * @brief The least distance, in microseconds, between a throttle's Idle pulse
 * (CHAN_CFG MIN_US) and its Full pulse (MAX_US).  The panel's keypad for
 * either pulse, the panel's payment of the pair to the IOmcu
 * (outputs_chan_cfg_set_throttle_range()) and the order check ARM waits on
 * hold a pair to it.  The IOmcu's own write check holds each pulse to the
 * floor and ceiling above and straightens an inverted pair
 * (outputs_set_endpoints()); it does not read this gap.
 */
#define LINK_CC_THROTTLE_GAP_US 100u

/* --- which driver drives what.  Four registers a slot, written whole for the
 *     same reason: a driver claimed on a pin the rest of the write has not
 *     arrived to name yet is a driver on the wrong pin. */
enum {
    LINK_OS_DRIVER  = 0, /**< link_out_driver_t                          */
    LINK_OS_PIN     = 1, /**< which pin it drives                        */
    /*
     * First channel and count in one register: the run of channels this slot
     * renders.  PPM is eight channels on one pin, so a slot cannot be assumed
     * to be one channel.
     */
    LINK_OS_RANGE   = 2, /**< (first << 8) | count                       */
    LINK_OS_RATE_HZ = 3, /**< frames a second, or kbit/s for DShot       */
    LINK_OS_STRIDE  = 4, /**< registers a slot */
};
#define LINK_OS_COUNT  (LINK_OUT_SLOTS * LINK_OS_STRIDE)  /**< registers of the OUTPUTS page: LINK_OS_STRIDE a slot */
/** @brief OUTPUTS and OUTPUTS_HI as one array, OUTPUTS first. */
#define LINK_OS_ALL    (LINK_OUT_SLOTS_ALL * LINK_OS_STRIDE)

/** @brief The RANGE register of a slot: @p first channel in bits 15..8, @p count in bits 7..0. */
#define LINK_OS_RANGE_OF(first, count) \
    ((uint16_t)((((unsigned)(first) & 0xFFu) << 8) | ((unsigned)(count) & 0xFFu)))
#define LINK_OS_FIRST(range) ((uint8_t)((range) >> 8))  /**< the first channel of a RANGE register: bits 15..8 */
#define LINK_OS_CHANNELS(range) ((uint8_t)((range) & 0xFFu))  /**< the channel count of a RANGE register: bits 7..0 */

/**
 * @brief The drivers, numbered on the wire.
 *
 * A contract like a page number: nothing is renumbered, and a new protocol
 * appends.
 */
typedef enum {
    LINK_DRIVER_NONE        = 0, /**< the slot drives nothing */
    LINK_DRIVER_PWM         = 1, /**< one channel, a pulse a frame */
    LINK_DRIVER_PPM         = 2, /**< several channels on one pin */
    LINK_DRIVER_DSHOT       = 3, /**< DShot, the ESC silent on the line */
    /*
     * Bidirectional DShot is its own driver rather than a flag on the one
     * above.  It inverts the line and the checksum, so an ESC (electronic
     * speed controller) set up for one protocol ignores the other entirely;
     * a slot that could be switched between them by a flag would look like
     * one output with a setting instead of two incompatible wires.
     */
    LINK_DRIVER_DSHOT_BIDIR = 4, /**< DShot, inverted, answered with eRPM */
    /**
     * @brief S.BUS out (4.52): up to 16 channels in a frame of 25 bytes on
     *        one pin.  The rate register is the frame rate in Hz and takes
     *        71 (a frame every 14ms) or 143 (every 7ms); any other value is
     *        refused with LINK_NACK_BAD_VALUE.  One slot at a time.
     */
    LINK_DRIVER_SBUS        = 5,
} link_out_driver_t;

#endif /* RCBENCH_LINK_PAGES_OUTPUTS_H */
