/**
 * @file rpbb_ads_hw.c
 * @brief ADS131M08 on SPI1: start sequence and DRDY-paced reads
 *        (rpbb_ads_hw.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_ads_hw.h"

#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/spi.h"
#include "pico/time.h"

#include "rpbb_pins.h"

/** @brief SPI clock asked; the block takes the next lower clk_peri / 2n. */
#define SPI_HZ 10000000u
/** @brief clk_gpout2 divider: pll_usb 48MHz / 6 = 8.000MHz. */
#define CLKIN_DIV 6u
/** @brief Wait after CLKIN starts before the first frame, us. */
#define CLKIN_SETTLE_US 1000u
/** @brief Wait after the RESET frame, us (tREGACQ 5us). */
#define RESET_WAIT_US 10u

/** @brief Frame sent on every read: NULL, zero words. */
static uint8_t s_tx[RPBB_ADS_FRAME_BYTES];
/** @brief Frame received. */
static uint8_t s_rx[RPBB_ADS_FRAME_BYTES];
/** @brief TX DMA channel. */
static int s_dtx;
/** @brief RX DMA channel. */
static int s_drx;
/** @brief A frame is under way. */
static bool s_busy;

_Static_assert(RPBB_GPIO_ADC_CLK == 24, "CLKIN on GPOUT2 (GPIO24)");

/** @brief Start one frame of s_tx; the reply lands in s_rx. */
static void frame_start(void)
{
    dma_channel_set_read_addr((uint)s_dtx, s_tx, false);
    dma_channel_set_trans_count((uint)s_dtx, RPBB_ADS_FRAME_BYTES, false);
    dma_channel_set_write_addr((uint)s_drx, s_rx, false);
    dma_channel_set_trans_count((uint)s_drx, RPBB_ADS_FRAME_BYTES, false);
    dma_start_channel_mask((1u << s_dtx) | (1u << s_drx));
    s_busy = true;
}

/**
 * @brief Send one frame and wait for it.
 * @param tx frame to send
 * @return the response word of the frame received
 */
static uint16_t frame_blocking(const uint8_t *tx)
{
    for (unsigned i = 0; i < RPBB_ADS_FRAME_BYTES; ++i) {
        s_tx[i] = tx[i];
    }
    frame_start();
    while (dma_channel_is_busy((uint)s_drx)) {
    }
    s_busy = false;
    return (uint16_t)(((uint16_t)s_rx[0] << 8) | s_rx[1]);
}

rpbb_ads_start_t rpbb_ads_hw_init(void)
{
    clock_gpio_init_int_frac16(RPBB_GPIO_ADC_CLK,
                               CLOCKS_CLK_GPOUT2_CTRL_AUXSRC_VALUE_CLKSRC_PLL_USB,
                               CLKIN_DIV, 0);
    spi_init(spi1, SPI_HZ);
    spi_set_format(spi1, 8, SPI_CPOL_0, SPI_CPHA_1, SPI_MSB_FIRST);
    gpio_set_function(RPBB_GPIO_ADC_DOUT, GPIO_FUNC_SPI);
    gpio_set_function(RPBB_GPIO_ADC_CS_N, GPIO_FUNC_SPI);
    gpio_set_function(RPBB_GPIO_ADC_SCLK, GPIO_FUNC_SPI);
    gpio_set_function(RPBB_GPIO_ADC_DIN, GPIO_FUNC_SPI);

    s_dtx = dma_claim_unused_channel(true);
    dma_channel_config t = dma_channel_get_default_config((uint)s_dtx);
    channel_config_set_transfer_data_size(&t, DMA_SIZE_8);
    channel_config_set_read_increment(&t, true);
    channel_config_set_write_increment(&t, false);
    channel_config_set_dreq(&t, spi_get_dreq(spi1, true));
    dma_channel_configure((uint)s_dtx, &t, &spi_get_hw(spi1)->dr, s_tx,
                          RPBB_ADS_FRAME_BYTES, false);
    s_drx = dma_claim_unused_channel(true);
    dma_channel_config r = dma_channel_get_default_config((uint)s_drx);
    channel_config_set_transfer_data_size(&r, DMA_SIZE_8);
    channel_config_set_read_increment(&r, false);
    channel_config_set_write_increment(&r, true);
    channel_config_set_dreq(&r, spi_get_dreq(spi1, false));
    dma_channel_configure((uint)s_drx, &r, s_rx, &spi_get_hw(spi1)->dr,
                          RPBB_ADS_FRAME_BYTES, false);

    busy_wait_us_32(CLKIN_SETTLE_US);
    uint8_t f[RPBB_ADS_FRAME_BYTES];
    rpbb_ads_start_t st = {false, false, 0, false};
    rpbb_ads_frame_cmd(f, RPBB_ADS_CMD_RESET);
    (void)frame_blocking(f);
    busy_wait_us_32(RESET_WAIT_US);
    rpbb_ads_frame_wreg1(f, RPBB_ADS_REG_CLOCK, RPBB_ADS_CLOCK_RPBB);
    st.reset_ack = frame_blocking(f) == RPBB_ADS_RESET_ACK;
    rpbb_ads_frame_cmd(f, rpbb_ads_rreg(RPBB_ADS_REG_ID, 1));
    st.clock_ack = frame_blocking(f) == rpbb_ads_wreg_ack(RPBB_ADS_REG_CLOCK);
    rpbb_ads_frame_cmd(f, RPBB_ADS_CMD_NULL);
    st.id = frame_blocking(f);
    st.id_ok = (st.id & RPBB_ADS_ID_MASK) == RPBB_ADS_ID_M08;
    /* from here on every frame is a NULL frame */
    rpbb_ads_frame_cmd(s_tx, RPBB_ADS_CMD_NULL);
    return st;
}

bool rpbb_ads_hw_poll(rpbb_ads_frame_t *f)
{
    if (s_busy) {
        if (dma_channel_is_busy((uint)s_drx)) {
            return false;
        }
        s_busy = false;
        (void)rpbb_ads_parse(s_rx, f);
        return true;
    }
    if (!gpio_get(RPBB_GPIO_ADC_DRDY_N)) {
        frame_start();
    }
    return false;
}
