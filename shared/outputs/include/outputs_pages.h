/**
 * @file
 * @brief The link's three output pages (CHAN_CFG, OUTPUTS, CHANNELS), expressed
 *        as bank operations.
 *
 * The mapping validates a driver number this build knows, an endpoint a
 * servo can take and a channel range that fits.  It is host-tested, and the
 * IOmcu is wiring.
 *
 * Each page has three entry points:
 *   _defaults  puts the register array into the state an IOmcu holds
 *              before anybody has configured it.
 *   _write     validates a register window and stores it, refusing
 *              atomically: a rejected write leaves the page as it was.
 *   _apply     derives the bank from the whole stored page.
 *
 * The register array is also what a read returns, so the page and the bank
 * are two views kept from disagreeing.
 *
 * Two widths of array.  _defaults, _write,
 * outputs_chan_cfg_set_throttle_range() and the role functions take one
 * page: LINK_CC_COUNT, LINK_OS_COUNT or LINK_CH_COUNT registers, the first
 * half or the _HI half alike (protocol 4.41).  Every function that judges
 * or applies the bank takes both halves as one array, the page first and
 * its _HI page after it: LINK_CC_ALL, LINK_OS_ALL or LINK_CH_ALL
 * registers.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>

#include "outputs.h"

/**
 * @brief A bank driver as the wire numbers it.
 *
 * The wire's numbers are a contract and the bank's enum is not, so the two
 * are mapped rather than cast in both directions.  Returns LINK_DRIVER_NONE
 * for anything this build does not know.
 *
 * @param d The bank driver.
 * @return The LINK_DRIVER_* wire number of @p d, LINK_DRIVER_NONE for a driver
 *         this build does not know.
 */
uint16_t link_driver_of(out_driver_t d);

/**
 * @brief Whether a slot's RANGE register stays within the link's channels 1
 *        to 16 (LINK_OUT_CHANNELS_ALL, protocol 4.41).
 *
 * The bank's channels past them are the bench throttle's (16) and the
 * programming ports' (17 to 20): a slot that reaches one is refused when
 * written, freed when restored and never configured.
 *
 * @param range The RANGE register: first channel in bits 15..8, count in
 *        bits 7..0.
 * @return true when first channel plus count is at most 16.
 */
bool outputs_range_ok(uint16_t range);

/**
 * @brief The roles a CONTROL ARM value arms, as OUT_ROLE_BIT()s: OUT_ROLES_ALL
 *        for LINK_ARM_ALL, the named roles for a set of LINK_ARM_ROLES, and 0
 *        for 0 and for a value the page refuses (link_arm_value_ok()).
 *
 * @param arm The CONTROL ARM value.
 * @return The OUT_ROLE_BIT() set the value arms, 0 for a value refused.
 */
uint8_t outputs_arm_roles_of(uint16_t arm);

/**
 * @brief The CONTROL ARM value that arms @p roles, OUT_ROLE_BIT()s: a set of
 *        LINK_ARM_ROLES, or 0 for no role.
 *
 * An IOmcu older than LINK_MINOR_ARM_ROLE takes LINK_ARM_ALL and nothing
 * narrower.
 *
 * @param roles The roles to arm, OUT_ROLE_BIT() bits.
 * @return The CONTROL ARM value, LINK_ARM_ROLES bits; 0 for no role.
 */
uint16_t outputs_arm_value_of(uint8_t roles);

/**
 * @brief The ARM value the panel writes to arm @p roles, OUT_ROLE_BIT()s, at an
 *        IOmcu of protocol minor @p far_minor: LINK_ARM_ALL below
 *        LINK_MINOR_ARM_ROLE, else outputs_arm_value_of(@p roles), and
 *        LINK_ARM_ALL when no role of OUT_ROLES_ALL is named.
 *
 * Never 0.
 *
 * @param far_minor The IOmcu's protocol minor version.
 * @param roles The roles to arm, OUT_ROLE_BIT() bits.
 * @return The ARM value to write. Never 0.
 */
uint16_t outputs_arm_value_for(uint16_t far_minor, uint8_t roles);

/* --- SERVO: with the standard target, the frame rate of every PWM output
 *     rendering a surface; the page itself is servo_page.h */

/**
 * @brief Whether the SERVO page may take the frame rate @p hz against the bank
 *        @p o as it is: 0, or LINK_NACK_BAD_VALUE for a rate that is neither 0
 *        nor in the PWM driver's range, or one that would leave a PWM slice
 *        asked for two rates -- a surface it moves sharing a slice with an
 *        output it does not.
 *
 * @param o The bank.
 * @param hz The frame rate in Hz, 0 for the slots' own rates.
 * @return 0 when the rate is taken. LINK_NACK_BAD_VALUE otherwise, and for NULL
 *         @p o.
 */
uint8_t outputs_servo_rate_check(const outputs_t *o, uint16_t hz);

/**
 * @brief The frame rate each slot of @p o is bound at, into @p rate
 *        (OUT_MAX_SLOTS entries): the slot's own, or @p servo_hz for a PWM slot
 *        whose first channel is a surface when @p servo_hz is not 0.
 *
 * A slot that is not PWM keeps its own rate, which for DShot is a bit rate.
 *
 * Nothing is done when @p o or @p rate is NULL.
 *
 * @param o The bank.
 * @param servo_hz The SERVO frame rate in Hz, 0 for none.
 * @param rate Receives OUT_MAX_SLOTS rates in Hz.
 */
void    outputs_slot_rates(const outputs_t *o, uint16_t servo_hz,
                           uint16_t *rate);

/**
 * @brief Whether the bank @p o, given the CHAN_CFG page @p chan_cfg or the
 *        OUTPUTS page @p slots, would leave the SERVO page's rate @p servo_hz
 *        splitting a PWM slice: 0, or LINK_NACK_BAD_VALUE.
 *
 * A role that stops being a surface, or a slot bound beside one, moves the rate
 * the slice is asked for; the silicon would refuse whichever bound second and
 * the page would read back a binding no pin has.  Always 0 while @p servo_hz is
 * 0.
 *
 * Works on a static copy of the bank, so it is not reentrant.
 *
 * @param o The bank.
 * @param chan_cfg The CHAN_CFG page to judge, LINK_CC_ALL registers.
 * @param servo_hz The SERVO frame rate in Hz.
 * @return 0 or LINK_NACK_BAD_VALUE. LINK_NACK_BAD_VALUE for NULL @p o or
 *         @p chan_cfg.
 */
uint8_t outputs_chan_cfg_rate_check(const outputs_t *o,
                                    const uint16_t *chan_cfg,
                                    uint16_t servo_hz);

/**
 * @brief The same as outputs_chan_cfg_rate_check(), for an OUTPUTS page.
 *
 * Works on a static copy of the bank, so it is not reentrant.
 *
 * @param o The bank.
 * @param slots The OUTPUTS page to judge, LINK_OS_ALL registers.
 * @param servo_hz The SERVO frame rate in Hz.
 * @return 0 or LINK_NACK_BAD_VALUE. LINK_NACK_BAD_VALUE for NULL @p o or
 *         @p slots.
 */
uint8_t outputs_slots_rate_check(const outputs_t *o, const uint16_t *slots,
                                 uint16_t servo_hz);

/**
 * @brief Whether every pulse the bank @p o can render fits the frame that
 *        carries it: 0, or LINK_NACK_BAD_VALUE (protocol 4.16).
 *
 * A pulse fits when it is no longer than out_pwm_pulse_max() of its frame
 * rate: one microsecond less than the period, 1784us at 560Hz and 2499us
 * at 400Hz.  A longer one leaves the pin high for the whole frame.  What
 * is judged is a channel's longer endpoint, the pulse at full travel.
 *
 * Each PWM slot is judged at the rate it runs at (outputs_slot_rates() with
 * @p servo_hz), and each channel in @p channels -- bit n is bank channel n,
 * the programming ports whose pulse is on -- at @p channels_hz.  PPM and
 * DShot slots are not judged: their frame is built by their driver.  An
 * S.BUS slot is judged by its roles: a channel of it with the throttle role
 * is refused.
 *
 * @param o The bank.
 * @param servo_hz The SERVO frame rate in Hz, 0 for the slots' own rates.
 * @param channels Bit n set for a bank channel whose pulse is judged.
 * @param channels_hz The frame rate in Hz the channels in @p channels run at.
 * @return 0 when every judged pulse fits. LINK_NACK_BAD_VALUE otherwise, and
 *         for NULL @p o.
 */
uint8_t outputs_pulse_check(const outputs_t *o, uint16_t servo_hz,
                            uint32_t channels, uint16_t channels_hz);

/**
 * @brief Whether the S.BUS slots of an OUTPUTS page are ones the bank takes:
 *        0, or LINK_NACK_BAD_VALUE (protocol 4.52).
 *
 * At most one slot has LINK_DRIVER_SBUS, and its rate is 71 or 143 (a frame
 * every 14ms or 7ms): the bank clears a slot with any other rate, and the
 * page would read back a slot that drives nothing.  outputs_slots_pulse_check()
 * and outputs_chan_cfg_pulse_check() call it.  The throttle role on an
 * S.BUS channel is refused by outputs_pulse_check().  Not defined where
 * OUT_SBUS is 0.
 *
 * @param slots The OUTPUTS and OUTPUTS_HI pages, LINK_OS_ALL registers.
 * @return 0 when the page is acceptable. LINK_NACK_BAD_VALUE otherwise, and
 *         for NULL @p slots.
 */
uint8_t outputs_slots_sbus_check(const uint16_t *slots);

/**
 * @brief outputs_pulse_check() of the bank a write would leave, judged on a
 *        copy:
 * @p chan_cfg applied, and @p slots too when it is not NULL -- a BIND
 * commit puts both pages in force at once, so its CHAN_CFG page is judged
 * with its own OUTPUTS page.  0, or LINK_NACK_BAD_VALUE.
 *
 * Works on a static copy of the bank, so it is not reentrant.
 *
 * @param o The bank.
 * @param chan_cfg The CHAN_CFG page to apply, LINK_CC_ALL registers.
 * @param slots The OUTPUTS page to apply, LINK_OS_ALL registers, or NULL to
 *        leave the slots as they are.
 * @param servo_hz The SERVO frame rate in Hz.
 * @return 0 or LINK_NACK_BAD_VALUE. LINK_NACK_BAD_VALUE for NULL @p o or
 *         @p chan_cfg.
 */
uint8_t outputs_chan_cfg_pulse_check(const outputs_t *o,
                                     const uint16_t *chan_cfg,
                                     const uint16_t *slots,
                                     uint16_t servo_hz);

/**
 * @brief outputs_pulse_check() of the bank an OUTPUTS write would leave, judged
 *        on a copy.
 *
 * Works on a static copy of the bank, so it is not reentrant.
 *
 * @param o The bank.
 * @param slots The OUTPUTS page to apply, LINK_OS_ALL registers.
 * @param servo_hz The SERVO frame rate in Hz.
 * @return 0 or LINK_NACK_BAD_VALUE. LINK_NACK_BAD_VALUE for NULL @p o or
 *         @p slots.
 */
uint8_t outputs_slots_pulse_check(const outputs_t *o, const uint16_t *slots,
                                  uint16_t servo_hz);

/**
 * @brief A stored OUTPUTS page made safe to restore under the channels of @p o:
 *        every PWM slot whose channel's longer endpoint does not fit the frame
 *        of the slot's own rate gets driver 0 in @p slots, and the count is
 *        returned.
 *
 * The SERVO page starts at 0, so a restart runs each slot at its own rate, and
 * a slot stored by a build that took the combination -- or taken under a SERVO
 * rate that no longer holds -- starts unbound rather than pinned high.  The
 * page reads back driver 0 for it.
 *
 * @param o The bank, whose channels are judged.
 * @param slots The OUTPUTS page, LINK_OS_ALL registers. Changed in place.
 * @return The number of slots whose driver was set to 0. 0 for NULL.
 */
unsigned outputs_slots_free_long(const outputs_t *o, uint16_t *slots);

/**
 * @brief A stored OUTPUTS page held to outputs_slots_write()'s value rules:
 *        every slot with a driver number the page does not know, a pin
 *        above OUT_MAX_PIN (63), or a RANGE past channel 16
 *        (outputs_range_ok()), gets driver 0 in @p slots.
 *
 * A record that passes its CRC is not a page a write would have taken.
 * outputs_slots_apply() narrows the pin register to 8 bits, so pin 258
 * would bind GPIO 2.  The slot starts unbound and the page reads back
 * driver 0 for it.
 *
 * @param slots The OUTPUTS page, LINK_OS_ALL registers. Changed in place.
 * @return The number of slots whose driver was set to 0. 0 for NULL.
 */
unsigned outputs_slots_free_unwritable(uint16_t *slots);

/**
 * @brief The slots, one bit each, whose four OUTPUTS registers differ between
 * @p prev and @p next.
 *
 * @param prev The OUTPUTS page before the write, LINK_OS_ALL registers.
 * @param next The OUTPUTS page after the write, LINK_OS_ALL registers.
 * @return Bit n set for slot n when its registers differ. 0xFFFF when either
 *         pointer is NULL.
 */
uint16_t outputs_slots_changed(const uint16_t *prev, const uint16_t *next);

/**
 * @brief Whether an OUTPUTS write the bank has taken must be refused because
 *        the silicon did not bind it: LINK_NACK_BAD_VALUE when a slot of @p o
 *        with a driver is not set in @p bound_after and is set in @p watch,
 *        else 0.
 * @p watch is the slots the write changed plus the slots that were bound
 * before it, so a slot an earlier write or a restart left unbound does not
 * refuse a write that never touched it.  A @p watch of 0xFFFF covers every
 * slot.
 *
 * @param o The bank.
 * @param watch Bit n set for each slot to check.
 * @param bound_after Bit n set for each slot the silicon bound.
 * @return 0 or LINK_NACK_BAD_VALUE. LINK_NACK_BAD_VALUE for NULL @p o.
 */
uint8_t outputs_bind_check(const outputs_t *o, uint16_t watch,
                           uint16_t bound_after);

/**
 * @brief Whether a CHAN_CFG or OUTPUTS write is refused because the bench is
 *        armed: 0, or LINK_NACK_BAD_VALUE, the reason the SENSE page gives for
 *        the same rule.
 *
 * @p regs is the page in force and @p next the page as the write would leave
 * it.  Always 0 while @p armed is false.
 *
 * OUTPUTS: any change.  A slot rebound under a driving bank takes a pin
 * away from an output, or hands one a pin, in the middle of a run.
 *
 * CHAN_CFG: a change of any channel's role, and any change to a channel
 * whose role is throttle -- endpoints that move under a running motor move
 * its throttle.  A surface's slew and endpoints are taken armed: the SERVO
 * screen states the range with every position it commands, and its SPEED is
 * the slew.
 *
 * A write of the page in force is taken on both.
 *
 * @param regs The CHAN_CFG page in force, LINK_CC_ALL registers.
 * @param next The page as the write would leave it, LINK_CC_ALL registers.
 * @param armed Whether the bench is armed.
 * @return 0 when the write is taken. LINK_NACK_BAD_VALUE when refused, and 0
 *         while @p armed is false or a pointer is NULL.
 */
uint8_t outputs_chan_cfg_armed_check(const uint16_t *regs,
                                     const uint16_t *next, bool armed);

/**
 * @brief The OUTPUTS write counterpart of outputs_chan_cfg_armed_check().
 *
 * @param regs The OUTPUTS page in force, LINK_OS_ALL registers.
 * @param next The OUTPUTS page as the write would leave it.
 * @param armed Whether the bench is armed.
 * @return LINK_NACK_BAD_VALUE for any change while @p armed, 0 otherwise or
 *         for NULL pointers.
 */
uint8_t outputs_slots_armed_check(const uint16_t *regs, const uint16_t *next,
                                  bool armed);

/* --- CHAN_CFG: what each channel is -- role, slew, and its pulse endpoints */

/**
 * @brief Sets the CHAN_CFG page to its defaults: every channel a surface, slew
 *        0, and the default endpoints.
 *
 * Nothing is done when @p regs is NULL.
 *
 * @param regs The CHAN_CFG page, LINK_CC_COUNT registers, overwritten for each
 *        of the LINK_OUT_CHANNELS channels.
 */
void    outputs_chan_cfg_defaults(uint16_t *regs);

/**
 * @brief Stores a window of the CHAN_CFG page, refusing the whole window on a
 *        bad value.
 *
 * @param regs The CHAN_CFG page, LINK_CC_COUNT registers. Written only when the
 *        whole window is accepted.
 * @param off First register of the window.
 * @param n Number of registers in the window.
 * @param in The @p n register values.
 * @return 0 when stored. LINK_NACK_BAD_RANGE for NULL pointers or a window past
 *         LINK_CC_COUNT. LINK_NACK_BAD_VALUE for a role above the surface
 *         value, a slew above LINK_CC_SLEW_MAX, or an endpoint outside
 *         LINK_CC_FLOOR_US to LINK_CC_CEILING_US.
 */
uint8_t outputs_chan_cfg_write(uint16_t *regs, uint8_t off, uint8_t n,
                               const uint16_t *in);

/**
 * @brief Puts a CHAN_CFG page into the bank: role, slew and endpoints of each
 *        channel.
 *
 * The endpoints are straightened and refused outside the floor and ceiling by
 * the bank (outputs_set_endpoints()).
 *
 * @param o The bank. Nothing is done when NULL.
 * @param regs The CHAN_CFG page, LINK_CC_ALL registers.
 */
void    outputs_chan_cfg_apply(outputs_t *o, const uint16_t *regs);

/**
 * @brief The CHAN_CFG page @p saved, kept in flash, into @p regs at start.
 *
 * A slew above LINK_CC_SLEW_MAX, which no write takes, becomes
 * LINK_CC_SLEW_MAX; every other register is copied as kept.  Nothing without
 * both.
 *
 * @param regs Receives LINK_CC_ALL registers.
 * @param saved The kept page, LINK_CC_ALL registers.
 */
void    outputs_chan_cfg_restore(uint16_t *regs, const uint16_t *saved);

/**
 * @brief Give every channel @p regs marks as a throttle the endpoints @p min_us
 *        and @p max_us, and leave every other channel as it is.
 *
 * The bench's two pulse settings are a throttle's: an ESC (electronic speed
 * controller) calibrated on a transmitter takes that transmitter's shortest
 * pulse as zero.  A surface keeps its own range -- the schema's default, or
 * the one the SERVO screen named for the servo on it -- because a surface
 * that took an ESC's range would rest at that range's midpoint, off center
 * whenever the range is not symmetric about 1500us.
 *
 * Returns false and changes nothing for endpoints the page would refuse:
 * below LINK_CC_FLOOR_US, above LINK_CC_CEILING_US, or not @p min_us below
 * @p max_us.  A refused write would take the roles down with it.
 *
 * @param regs The CHAN_CFG page, LINK_CC_COUNT registers.
 * @param min_us Endpoint for command 0 of a throttle, in microseconds.
 * @param max_us Endpoint for OUT_SPAN of a throttle, in microseconds.
 * @return true when the throttle endpoints are set, false for NULL @p regs or
 *         endpoints refused as above.
 */
bool    outputs_chan_cfg_set_throttle_range(uint16_t *regs, uint16_t min_us,
                                            uint16_t max_us);

/* --- OUTPUTS: which driver renders which channels, on which pin, how often */

/**
 * @brief Sets the OUTPUTS page to its defaults: every field zero, so no slot is
 *        configured.
 *
 * Nothing is done when @p regs is NULL.
 *
 * @param regs The OUTPUTS page, LINK_OS_COUNT registers, overwritten.
 */
void    outputs_slots_defaults(uint16_t *regs);

/**
 * @brief Stores a window of the OUTPUTS page, refusing the whole window on an
 *        unknown driver, a pin or a channel range out of range.
 *
 * A pin conflict or a rate a driver cannot make is judged by
 * outputs_configure() when the page is applied, not here.
 *
 * @param regs The OUTPUTS page, LINK_OS_COUNT registers. Written only when the
 *        whole window is accepted.
 * @param off First register of the window.
 * @param n Number of registers in the window.
 * @param in The @p n register values.
 * @return 0 when stored. LINK_NACK_BAD_RANGE for NULL pointers or a window past
 *         LINK_OS_COUNT. LINK_NACK_BAD_VALUE for a driver number this build
 *         does not know, a pin above OUT_MAX_PIN, or a RANGE whose first
 *         channel and count reach past LINK_OUT_CHANNELS_ALL (4.41).
 */
uint8_t outputs_slots_write(uint16_t *regs, uint8_t off, uint8_t n,
                            const uint16_t *in);

/**
 * @brief Puts an OUTPUTS page into the bank: each configured slot is configured
 *        in turn, and a refused slot is left cleared.
 *
 * A slot with a pin above OUT_MAX_PIN or a RANGE past channel 16
 * (outputs_range_ok()) is left cleared without asking the bank: the bank's
 * channels 16 to 20 are the bench throttle's and the programming ports'.
 *
 * @param o The bank. Nothing is done when NULL.
 * @param regs The OUTPUTS page, LINK_OS_ALL registers.
 */
void    outputs_slots_apply(outputs_t *o, const uint16_t *regs);

/**
 * @brief The channels these two pages render and mark with @p role, as a mask.
 *
 * Bit n is channel n.  Read per channel from the pages themselves, because a
 * binding cannot answer this: outbind_from_slots() reads a slot's role from
 * its first channel and lets the rest differ, so a multi-channel slot whose
 * CHAN_CFG roles disagree collapses to one of them.  A screen that commands a
 * role has to reach exactly the channels that carry it on the wire, and a
 * servo horn reaching a channel bound as a throttle is a motor commanded to
 * where a surface rests.
 *
 * A channel no slot renders is never in the mask, so a command sent to what
 * this returns always reaches a pin.  Either page NULL returns zero, which is
 * a caller that knows nothing rather than one that assumes.
 *
 * One bit per channel over LINK_OUT_CHANNELS channels, which is 8.
 *
 * @param slots The OUTPUTS page, LINK_OS_COUNT registers.
 * @param chan_cfg The CHAN_CFG page, LINK_CC_COUNT registers.
 * @param role The role to select.
 * @return Bit n set for channel n when a slot renders it and its CHAN_CFG role
 *         is @p role. 0 when either page is NULL.
 */
uint8_t outputs_role_channels(const uint16_t *slots, const uint16_t *chan_cfg,
                              out_role_t role);

/**
 * @brief The GPIOs of the slots that render a channel marked with @p role, as a
 *        mask: bit n is GPIO n.
 *
 * The channels are those of outputs_role_channels(), so the pins named are the
 * pins the SERVO screen's commands reach.  A slot is one pin whatever its
 * channel count.  Either page NULL, or a pin of 64 or more, adds nothing.
 *
 * @param slots The OUTPUTS page, LINK_OS_COUNT registers.
 * @param chan_cfg The CHAN_CFG page, LINK_CC_COUNT registers.
 * @param role The role to select.
 * @return Bit n set for GPIO n of each slot that renders a channel of @p role.
 *         0 when either page is NULL.
 */
uint64_t outputs_role_pins(const uint16_t *slots, const uint16_t *chan_cfg,
                           out_role_t role);

/* --- CHANNELS: what each output is asked for.
 *
 * Clamped, not refused, because a command arrives many times a second from a
 * host that may be mid-drag. */

/**
 * @brief Sets the CHANNELS page to zero: every output asked for 0.
 *
 * Nothing is done when @p regs is NULL.
 *
 * @param regs The CHANNELS page, LINK_CH_ALL registers, overwritten.
 */
void    outputs_channels_defaults(uint16_t *regs);

/**
 * @brief The page as a mirror of the bank, for the two moments the bank is the
 *        authority and the page is not: at boot, and after a failsafe.
 *
 * Zero is not the answer at either -- zero is a throttle's rest and a surface's
 * low endpoint, so a zero-filled page applied as commands asks every surface
 * for its endpoint.  Filling the page from the bank leaves a channel nobody has
 * commanded reading back at its role's rest, which is where it sits.
 *
 * @param o The bank. Nothing is done when NULL.
 * @param regs Receives LINK_CH_ALL commands, each outputs_command().
 */
void    outputs_channels_from_bank(const outputs_t *o, uint16_t *regs);

/**
 * @brief The page after a CHAN_CFG page went in force: each channel whose
 *        role differs between @p was and @p now reads the bank's command.
 *
 * A role change on a bank that is not armed puts the channel's command at
 * its new role's rest (outputs_set_role()), so the register written before
 * it names a command the bank no longer holds.  The other channels keep
 * their registers.
 *
 * @param o    The bank, with @p now applied. Nothing is done when NULL.
 * @param was  The CHAN_CFG page before, LINK_CC_ALL registers.
 * @param now  The CHAN_CFG page in force, LINK_CC_ALL registers.
 * @param regs The CHANNELS page, LINK_CH_ALL registers.
 */
void    outputs_channels_follow_roles(const outputs_t *o, const uint16_t *was,
                                      const uint16_t *now, uint16_t *regs);

/**
 * @brief Stores a window of the CHANNELS page, clamping each command to
 *        LINK_CH_SPAN.
 *
 * @param regs The CHANNELS page, LINK_CH_COUNT registers.
 * @param off First register of the window.
 * @param n Number of registers in the window.
 * @param in The @p n command values.
 * @return 0 when stored. LINK_NACK_BAD_RANGE for NULL pointers or a window past
 *         LINK_CH_COUNT.
 */
uint8_t outputs_channels_write(uint16_t *regs, uint8_t off, uint8_t n,
                               const uint16_t *in);

/**
 * @brief Commands every channel of CHANNELS and CHANNELS_HI into the bank.
 *
 * @param o The bank. Nothing is done when NULL.
 * @param regs The CHANNELS page, LINK_CH_ALL registers.
 * @param now_ms Current time in milliseconds, stamped on each channel.
 */
void    outputs_channels_apply(outputs_t *o, const uint16_t *regs,
                               uint32_t now_ms);
