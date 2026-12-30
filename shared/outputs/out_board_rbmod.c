/**
 * @file
 * @brief The rbmod carrier: a Waveshare RP2350-CAN module soldered or
 *        socketed onto a board that wires every lead to a fixed GPIO.
 *
 * The catalogue is the module's 26 header pins with the module's pad
 * numbers, because the module is what sits on the carrier.  A pin that no
 * role uses is reserved and names why, so no output and no interface can
 * take it.  A pin a role uses is free in the catalogue; which role may use
 * it is the role table's to say (board_fix.h).
 *
 * The map.  A position is counted from the left, as the closed case shows
 * its bottom wall with the display towards the operator.  PROGP0n is the
 * link's programming port n and PWM0n its output cell n: an order of its own,
 * which the IOmcu's flash, the panel's settings and the plane files keep.
 * Only the names, the drawings and the lists of the screens go by position:
 *
 *   J1 positions 1 to 4  GP15, GP14, GP13, GP0   (V2)
 *                        GP14, GP13, GP0, GP15   (V1)
 *   J2 positions 1 to 4  GP1, GP2, GP4, GP5
 *   PROGP01 to PROGP04   GP0, GP13, GP14, GP15   (J1 positions 4 to 1, V2)
 *                        GP15, GP0, GP13, GP14   (the same, V1)
 *   PWM01 to PWM04       GP5, GP4, GP2, GP1      (J2 positions 4 to 1)
 *   SDA01 / SCL01        GP16 / GP17 (I2C0, the sensor bus)
 *   SDA02 / SCL02        GP18 / GP19 (I2C1, not driven yet)
 *   PDMINI TX / RX       GP7 / GP6
 *   TAP                  GP22
 *   PROGP_5V_EN          GP21, the enable of the programming ports' 5V
 *   INA3221 M5           0x40 on the sensor bus: CH1 VCC_PDMINI to
 *                        VCC_SERVOPORT_B (PWM01, PWM02), CH2 VCC_PDMINI to
 *                        VCC_SERVOPORT_A (PWM03, PWM04), CH3
 *                        VCC_PROGPORT_DCDC to VCC_PROGPORT (J1)
 *   HEARTBEAT            GP3
 *   CAN                  GP8 to GP12
 *   unused               GP20, GP26, GP27, GP28
 *
 * The schematic's net labels name the pins otherwise: GP0 PROGP04, GP13
 * to GP15 PROGP01 to PROGP03, GP2 PWM01 and GP5 PWM03.  Pad 1 of either
 * header, the square one, is position 4.
 *
 * The board exists as V1 (rev 1) and V2 (rev 2).  They differ in J1's order
 * and in the rows of J1 and J2: V2 has the signal on top and GND at the
 * bottom, V1 the other way round.  V1 routes J1 position 4 to GP26, an ADC
 * (analog-to-digital converter) pin that is not 5V tolerant, through R1; its
 * rework takes the lead to GP15.  GP26 is reserved as unused on both.
 * outbind_rbmod_rev_set() says which board it is.
 *
 * SPDX-License-Identifier: MIT
 */

#include "out_board_rbmod.h"

#include <stdatomic.h>
#include <stddef.h>

#include "link_pages_sense_map.h"

const outbind_pin_t outbind_rbmod_pins[OUTBIND_RBMOD_PIN_COUNT] = {
    {  0,  1, false, OUTBIND_HOLD_NONE, NULL },  /* PROGP01, V1 02 */
    {  1,  2, false, OUTBIND_HOLD_NONE, NULL },  /* PWM04 */
    {  2,  4, false, OUTBIND_HOLD_NONE, NULL },  /* PWM03 */
    {  3,  5, true,  OUTBIND_HOLD_HEARTBEAT, "heartbeat" },
    {  4,  6, false, OUTBIND_HOLD_NONE, NULL },  /* PWM02 */
    {  5,  7, false, OUTBIND_HOLD_NONE, NULL },  /* PWM01 */
    {  6,  9, false, OUTBIND_HOLD_NONE, NULL },  /* PDMINI RX */
    {  7, 10, false, OUTBIND_HOLD_NONE, NULL },  /* PDMINI TX */
    {  8, 11, true,  OUTBIND_HOLD_CAN, "CAN INT" },
    {  9, 12, true,  OUTBIND_HOLD_CAN, "CAN CS" },
    { 10, 14, true,  OUTBIND_HOLD_CAN, "CAN SCK" },
    { 11, 15, true,  OUTBIND_HOLD_CAN, "CAN MOSI" },
    { 12, 16, true,  OUTBIND_HOLD_CAN, "CAN MISO" },
    { 13, 17, false, OUTBIND_HOLD_NONE, NULL },  /* PROGP02, V1 03 */
    { 14, 19, false, OUTBIND_HOLD_NONE, NULL },  /* PROGP03, V1 04 */
    { 15, 20, false, OUTBIND_HOLD_NONE, NULL },  /* PROGP04, V1 01 */
    { 16, 21, false, OUTBIND_HOLD_NONE, NULL },  /* SDA01 */
    { 17, 22, false, OUTBIND_HOLD_NONE, NULL },  /* SCL01 */
    { 18, 24, true,  OUTBIND_HOLD_NAMED, "I2C 2 SDA" },
    { 19, 25, true,  OUTBIND_HOLD_NAMED, "I2C 2 SCL" },
    { 20, 26, true,  OUTBIND_HOLD_NAMED, "unused" },
    { 21, 27, true,  OUTBIND_HOLD_NAMED, "PROG 5V EN" },
    { 22, 29, false, OUTBIND_HOLD_NONE, NULL },  /* TAP */
    { 26, 31, true,  OUTBIND_HOLD_NAMED, "unused" },
    { 27, 32, true,  OUTBIND_HOLD_NAMED, "unused" },
    { 28, 34, true,  OUTBIND_HOLD_NAMED, "unused" },
};

/** @brief J2, the same on V1 and V2: the servo outputs PWM04 to PWM01 on
 *         the PD mini's two rails. */
#define RBMOD_J2                                                           \
    { "J2", (uint8_t)OUTBIND_CONN_OUT, 4u, { 1u, 2u, 4u, 5u },              \
      { "VCC_SERVOPORT_A", "VCC_SERVOPORT_A", "VCC_SERVOPORT_B",           \
        "VCC_SERVOPORT_B" } }

/** @brief J1 with position 1 to 4 on the GPIOs given: the programming ports
 *         PROGP04 to PROGP01 on the 5V of M7. */
#define RBMOD_J1(...)                                                      \
    { "J1", (uint8_t)OUTBIND_CONN_PROG, 4u, { __VA_ARGS__ },               \
      { "VCC_PROGPORT", "VCC_PROGPORT", "VCC_PROGPORT", "VCC_PROGPORT" } }

/** @brief J1 and J2, position 1 the leftmost from the front, V2. */
static const outbind_conn_t k_conns[] = {
    RBMOD_J1(15u, 14u, 13u, 0u), RBMOD_J2,
};

/** @brief The same on V1, its rework done. */
static const outbind_conn_t k_conns_v1[] = {
    RBMOD_J1(14u, 13u, 0u, 15u), RBMOD_J2,
};

/** @brief The other connectors, and GPIO 21, which is on none. */
static const outbind_other_t k_others[] = {
    { "J3", "HEARTBEAT",  { 3u,  OUTBIND_NO_GPIO } },
    { "J5", "SENSOR I2C", { 16u, 17u } },
    { "J4", "I2C 2",      { 18u, 19u } },
    { "J6", "PD MINI",    { 7u,  6u } },
    { "J9", "TAP",        { 22u, OUTBIND_NO_GPIO } },
    { "",   "PROG 5V EN", { 21u, OUTBIND_NO_GPIO } },
};

/** @brief The roles V1 and V2 have in common. */
#define RBMOD_ROLES \
    .out        = { 5u, 4u, 2u, 1u, OUTBIND_NO_GPIO, OUTBIND_NO_GPIO,          \
                    OUTBIND_NO_GPIO, OUTBIND_NO_GPIO, OUTBIND_NO_GPIO },       \
    .sda        = 16u,                                                         \
    .scl        = 17u,                                                         \
    .sda2       = 18u,                                                         \
    .scl2       = 19u,                                                         \
    .pd_tx      = 7u,                                                          \
    .pd_rx      = 6u,                                                          \
    .tap        = 22u,                                                         \
    .prog_5v_en = 21u,                                                         \
    .heartbeat  = 3u,                                                          \
    .ina        = {                                                            \
        .on    = true,                                                         \
        .part  = 0u,                                                           \
        .parts = 1u,                                                           \
        .watch = { (uint8_t)LINK_SM_WATCH_RAIL_B, (uint8_t)LINK_SM_WATCH_RAIL_A, \
                   (uint8_t)LINK_SM_WATCH_PROG_5V },                           \
        .feeds = { (1u << 5) | (1u << 4), (1u << 2) | (1u << 1),               \
                   (1u << 0) | (1u << 13) | (1u << 14) | (1u << 15) },         \
    },                                                                         \
    .conn_count  = (uint8_t)(sizeof(k_conns) / sizeof(k_conns[0])),            \
    .others      = k_others,                                                   \
    .other_count = (uint8_t)(sizeof(k_others) / sizeof(k_others[0]))

const outbind_roles_t outbind_rbmod_roles = {
    RBMOD_ROLES,
    .prog    = { 0u, 13u, 14u, 15u },
    .conns   = k_conns,
    .gnd_top = false,
};

/** @brief The roles on V1. */
static const outbind_roles_t k_roles_v1 = {
    RBMOD_ROLES,
    .prog    = { 15u, 0u, 13u, 14u },
    .conns   = k_conns_v1,
    .gnd_top = true,
};

_Static_assert(sizeof(k_conns) == sizeof(k_conns_v1),
               "V1 and V2 have the same connectors");

/**
 * @brief The board's version in force, OUTBIND_RBMOD_V1 or OUTBIND_RBMOD_V2.
 *
 * On the IOmcu core 0 writes and reads it.  On the panel the UI task writes
 * it and every task may read it.
 */
static atomic_uint_least8_t s_rev = OUTBIND_RBMOD_V2;

void outbind_rbmod_rev_set(uint8_t rev)
{
    if (rev == OUTBIND_RBMOD_V1 || rev == OUTBIND_RBMOD_V2) {
        atomic_store(&s_rev, rev);
    }
}

uint8_t outbind_rbmod_rev(void)
{
    return (uint8_t)atomic_load(&s_rev);
}

const outbind_roles_t *outbind_rbmod_roles_of(uint8_t rev)
{
    return (rev == OUTBIND_RBMOD_V1) ? &k_roles_v1 : &outbind_rbmod_roles;
}
