/**
 * @file
 * @brief The LA's pin tables of rcbench's four IOmcu boards.
 *
 * Each table holds one la_pin_class_t per GPIO.  The sources are the
 * boards' pin maps: firmware/iomcu/include/iomcu_pins.h (CAN controller and
 * heartbeat), shared/outputs/out_board_rbmod.c (the carrier's connectors)
 * and shared/outputs/out_board_rsn.c with rsn_pins.h (the servo
 * node).  The heartbeat on GPIO 3 is an input the bench holds; the LA may
 * watch it, on the module's header and on the carrier's J3.  The carrier's
 * table is held to the connectors of outbind_rbmod_roles in test_la_cfg.
 *
 * See la_cfg.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "la_cfg.h"

#define F  ((uint8_t)LA_PIN_FREE)    /**< selectable */
#define AB ((uint8_t)LA_PIN_ABSENT)  /**< not brought out */
#define AD ((uint8_t)LA_PIN_ADC)     /**< an ADC pin */
#define NC ((uint8_t)LA_PIN_NO_CONN) /**< no connector */
#define CN ((uint8_t)LA_PIN_CAN)     /**< the CAN SPI and INT */
#define SB ((uint8_t)LA_PIN_SENSOR)  /**< the sensor bus */
#define NR ((uint8_t)LA_PIN_NO_RING) /**< outside the pass-through capture */

/** @brief The capture buffer of boards 1 and 2: the LA image's. */
#define BUF_MODULE LA_BUF_MODULE
/** @brief The servo node's copy of the pass-through ring: 32KiB. */
#define BUF_RSN 32768u
/** @brief The RP2350's system clock. */
#define SYS_HZ 150000000u
/** @brief Edge stamps from TIMER0: 1us. */
#define STAMP_HZ 1000000u

/**
 * @brief The RP2350-CAN module: the header's GPIO 0 to 22 and 26 to 28;
 *        GPIO 8 to 12 the XL2515's SPI and INT.
 */
static const uint8_t k_module[30] = {
    F,  F,  F,  F,  F,  F,  F,  F,   /*  0 to  7 */
    CN, CN, CN, CN, CN, F,  F,  F,   /*  8 to 15 */
    F,  F,  F,  F,  F,  F,  F,  AB,  /* 16 to 23 */
    AB, AB, AD, AD, AD, AD,          /* 24 to 29 */
};

/**
 * @brief The rbmod carrier: J1 PROGP01 to PROGP04, its positions 4 to
 *        1, on 0, 13, 14, 15; J2 PWM01 to PWM04, positions 4 to 1, on
 *        5, 4, 2, 1;
 *        J6 PD MINI on 7, 6; J5 sensor bus on 16, 17; J4 I2C 2 on 18, 19;
 *        J9 TAP on 22; J3 HEARTBEAT on 3.  No connector: 20, 21 (PROG 5V
 *        EN).
 */
static const uint8_t k_rbmod[30] = {
    F,  F,  F,  F,  F,  F,  F,  F,   /*  0 to  7 */
    CN, CN, CN, CN, CN, F,  F,  F,   /*  8 to 15 */
    SB, SB, F,  F,  NC, NC, F,  AB,  /* 16 to 23 */
    AB, AB, AD, AD, AD, AD,          /* 24 to 29 */
};

/**
 * @brief The servo node, an RP2350B: the pass-through capture holds
 *        GPIO 16 to 33 (S1 to S9 out on the even pins, IN1 to IN9 on the
 *        odd); 4 and 5 the sensor bus; 40 to 47 ADC.
 */
static const uint8_t k_rsn[48] = {
    NR, NR, NR, NR, SB, SB, NR, NR,  /*  0 to  7 */
    NR, NR, NR, NR, NR, NR, NR, NR,  /*  8 to 15 */
    F,  F,  F,  F,  F,  F,  F,  F,   /* 16 to 23 */
    F,  F,  F,  F,  F,  F,  F,  F,   /* 24 to 31 */
    F,  F,  NR, NR, NR, NR, NR, NR,  /* 32 to 39 */
    AD, AD, AD, AD, AD, AD, AD, AD,  /* 40 to 47 */
};

const la_board_t la_board_module = {
    .name        = "RP2350-CAN module",
    .cls         = k_module,
    .gpio_count  = (uint8_t)sizeof(k_module),
    .ring_base   = 0u,
    .ring_width  = 0u,
    .event_bytes = (uint8_t)LA_EVENT_BYTES,
    .buf_bytes   = BUF_MODULE,
    .sys_hz      = SYS_HZ,
    .stamp_hz    = STAMP_HZ,
};

const la_board_t la_board_rbmod = {
    .name        = "rbmod carrier",
    .cls         = k_rbmod,
    .gpio_count  = (uint8_t)sizeof(k_rbmod),
    .ring_base   = 0u,
    .ring_width  = 0u,
    .event_bytes = (uint8_t)LA_EVENT_BYTES,
    .buf_bytes   = BUF_MODULE,
    .sys_hz      = SYS_HZ,
    .stamp_hz    = STAMP_HZ,
};

const la_board_t la_board_rsn = {
    .name        = "servo node",
    .cls         = k_rsn,
    .gpio_count  = (uint8_t)sizeof(k_rsn),
    .ring_base   = 16u,
    .ring_width  = 18u,
    .event_bytes = (uint8_t)LA_EVENT_BYTES_WIDE,
    .buf_bytes   = BUF_RSN,
    .sys_hz      = SYS_HZ,
    .stamp_hz    = STAMP_HZ,
};
