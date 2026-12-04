/**
 * @file rpbb_ads_hw.h
 * @brief The ADS131M08 on SPI1 of the rpbb board: CLKIN, reset,
 *        configuration and DRDY-paced frame reads by DMA (direct memory
 *        access).
 *
 * Pins (rpbb_pins.h): SPI1 RX GPIO12 (DOUT), CSn GPIO13, SCK GPIO14, TX
 * GPIO15 (DIN), DRDY GPIO25 (active low), CLKIN from CLOCK GPOUT2 on
 * GPIO24: pll_usb 48MHz / 6 = 8.000MHz, an integer divider.  SPI mode 1
 * at clk_peri / 16 (9.375MHz at 150MHz); a 30-byte frame takes 25.6us.
 * The SPI block drives CSn and holds it low across the frame while the
 * DMA keeps its FIFO fed (Motorola format, SPH 1).
 *
 * Start (blocking, before the control tick runs): CLKIN on, 1ms, RESET
 * frame, 10us (tREGACQ 5us), WREG CLOCK = FF8Eh (crystal oscillator off),
 * RREG ID, NULL.  Each frame's response belongs to the frame before:
 * FF28h for the RESET, 4180h for the WREG, the ID (28xxh) for the RREG.
 *
 * Reads (from the control tick, every 9.973us): when DRDY is low and no
 * frame is under way, a NULL frame starts; when its DMA is done the frame
 * is parsed and handed out once.  At 3.906kSPS a new frame is ready every
 * 256us.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_ADS_HW_H
#define RPBB_ADS_HW_H

#include <stdbool.h>
#include <stdint.h>

#include "rpbb_ads.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Result of the start sequence. */
typedef struct {
    bool reset_ack; /**< FF28h came back after the RESET frame */
    bool clock_ack; /**< 4180h came back after the WREG CLOCK frame */
    uint16_t id;    /**< ID register */
    bool id_ok;     /**< ID bits 15:8 are 28h */
} rpbb_ads_start_t;

/**
 * @brief Start CLKIN and SPI1, reset and configure the ADS131M08.
 * @return what the device answered
 */
rpbb_ads_start_t rpbb_ads_hw_init(void);

/**
 * @brief Run the read sequence one step (control tick).
 * @param f the parsed frame when one completed in this step
 * @return true when @p f holds a new frame (its crc_ok says whether the
 *         CRC matched)
 */
bool rpbb_ads_hw_poll(rpbb_ads_frame_t *f);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_ADS_HW_H */
