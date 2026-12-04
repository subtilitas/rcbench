/**
 * @file rpbb_safe.h
 * @brief Safe start of the rpbb pins: the first code of the image after
 *        the boot ROM and the SDK's peripheral reset.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_SAFE_H
#define RPBB_SAFE_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Drive every output to its safe level and release every input.
 *
 * Order: output levels, then directions, then pads and function select,
 * so no pad drives the opposite level for any time.  Result: OE1A,
 * OE1B, OE2A, OE2B high (all four legs off); PWM1A to PWM2B low; DCON1,
 * DCON2 low (outputs disconnected); DISCH1, DISCH2 low (no discharge);
 * VBUS_EN low (USB-C VBUS off the input); HB low (no heartbeat: the
 * monostable holds HB_FAULT, which turns the legs off a second time and
 * keeps both disconnects open); LED off; trip, EN, CLAMP and DRDY lines
 * SIO inputs without pulls; NINT1, NINT2 released.
 *
 * Each output keeps the level its board pull resistor holds while the
 * RP2354B is in reset: OE 10kΩ to +3V3, DCON, DISCH and VBUS_EN 100kΩ
 * to GND.  The SDK runs it as a runtime init function at priority 00110:
 * after its peripheral reset (00100), before the clocks (00500) and
 * before main().  It writes the SIO registers directly, because the GPIO
 * coprocessor the SDK's gpio_put() uses is enabled after it.  main()
 * may call it again.
 */
void rpbb_safe_pins(void);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_SAFE_H */
