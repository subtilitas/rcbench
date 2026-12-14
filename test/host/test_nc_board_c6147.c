/*
 * The Waveshare ESP32-C6-Touch-LCD-1.47's pin table
 * (firmware/nodecore/include/nc_board_c6147.h), read through nc_board.h as
 * the node image reads it.
 *
 * The failures this is about: a pin that is not the schematic's; a pin
 * outside the GPIOs the ESP32-C6FH8 brings out, or on its USB or UART0
 * console pins; two functions on one pin where the board has no such
 * share; the BOOT key on GPIO8, as the vendor's documentation page names
 * it, where the schematic wires GPIO9; a battery pin without an ADC1
 * channel or a divider that puts a full cell over the ADC's range; a
 * display window past the JD9853's 240 columns; an I2C address that
 * clashes with the power role's INA228 or TMP1075 range; an IMU axis
 * map that is not the silkscreen's or not a proper rotation.  The expected
 * values are written out from the schematic's GPIO table
 * (ESP32-C6-Touch-LCD-1.47-Schematic-20261117.pdf, sheet 1) by hand.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <stddef.h>
#include <stdint.h>

#include "nc_board.h"

/** @brief One function's pin. */
typedef struct {
    const char *what; /**< the function */
    int         pin;  /**< its GPIO */
} pin_t;

/** @brief Every function the node drives or reads, one row each. */
static const pin_t k_pins[] = {
    { "BOOT", NC_PIN_BOOT },         { "SDA", NC_PIN_SDA },
    { "SCL", NC_PIN_SCL },           { "BAT", NC_PIN_BAT },
    { "LCD_SCLK", NC_PIN_LCD_SCLK }, { "LCD_MOSI", NC_PIN_LCD_MOSI },
    { "LCD_CS", NC_PIN_LCD_CS },     { "LCD_DC", NC_PIN_LCD_DC },
    { "LCD_RST", NC_PIN_LCD_RST },   { "LCD_BL", NC_PIN_LCD_BL },
    { "TP_RST", NC_PIN_TP_RST },     { "TP_INT", NC_PIN_TP_INT },
    { "IMU_INT1", NC_PIN_IMU_INT1 }, { "IMU_INT2", NC_PIN_IMU_INT2 },
    { "SD_MISO", NC_PIN_SD_MISO },   { "SD_CS", NC_PIN_SD_CS },
    { "STRIP", NC_PIN_STRIP },
};
/** @brief The rows of k_pins. */
#define N_PINS (sizeof k_pins / sizeof k_pins[0])

TEST_CASE(each_pin_is_the_schematics)
{
    CHECK_EQ(NC_PIN_BOOT, 9);       /* Key2 BOOT, GPIO9 */
    CHECK_EQ(NC_PIN_SDA, 18);       /* SDIO_CMD: ESP_SDA */
    CHECK_EQ(NC_PIN_SCL, 19);       /* SDIO_CLK: ESP_SCL */
    CHECK_EQ(NC_PIN_BAT, 0);        /* XTAL_32K_P: BAT_ADC */
    CHECK_EQ(NC_PIN_LCD_SCLK, 1);   /* LCD_SCL */
    CHECK_EQ(NC_PIN_LCD_MOSI, 2);   /* LCD_SDA */
    CHECK_EQ(NC_PIN_LCD_CS, 14);
    CHECK_EQ(NC_PIN_LCD_DC, 15);
    CHECK_EQ(NC_PIN_LCD_RST, 22);   /* SDIO_DATA2 */
    CHECK_EQ(NC_PIN_LCD_BL, 23);    /* SDIO_DATA3, through T1 */
    CHECK_EQ(NC_PIN_TP_RST, 20);    /* SDIO_DATA0 */
    CHECK_EQ(NC_PIN_TP_INT, 21);    /* SDIO_DATA1 */
    CHECK_EQ(NC_PIN_IMU_INT1, 5);   /* MTDI */
    CHECK_EQ(NC_PIN_IMU_INT2, 6);   /* MTCK */
    CHECK_EQ(NC_PIN_SD_MISO, 3);
    CHECK_EQ(NC_PIN_SD_CS, 4);      /* MTMS */
    CHECK_EQ(NC_PIN_STRIP, 7);      /* MTDO, header pin 22 */
    /* The touch is on the main bus, the latch's key is BOOT. */
    CHECK_EQ(NC_PIN_TP_SDA, NC_PIN_SDA);
    CHECK_EQ(NC_PIN_TP_SCL, NC_PIN_SCL);
    CHECK_EQ(NC_PIN_PWR_KEY, NC_PIN_BOOT);
    CHECK_EQ(NC_I2C_SHARED, 1);
}

TEST_CASE(each_pin_is_a_free_gpio_of_the_c6fh8)
{
    for (size_t i = 0u; i < N_PINS; ++i) {
        const int p = k_pins[i].pin;
        /* GPIO0 to GPIO23 leave the package; 24 to 30 are its flash. */
        CHECK(p >= 0 && p <= 23);
        /* GPIO12, GPIO13: USB D- and D+, the console's USB Serial/JTAG. */
        CHECK(p != 12 && p != 13);
        /* GPIO16, GPIO17: UART0 TX and RX on header pins 5 and 7. */
        CHECK(p != 16 && p != 17);
        /* GPIO8 is a strapping pin on header pin 20, no function here. */
        CHECK(p != 8);
    }
}

TEST_CASE(no_two_functions_share_a_pin)
{
    for (size_t i = 0u; i < N_PINS; ++i) {
        for (size_t k = i + 1u; k < N_PINS; ++k) {
            if (k_pins[i].pin == k_pins[k].pin) {
                printf("    %s and %s on GPIO%d\n", k_pins[i].what,
                       k_pins[k].what, k_pins[i].pin);
            }
            CHECK(k_pins[i].pin != k_pins[k].pin);
        }
    }
}

TEST_CASE(the_cell_reaches_an_adc1_pin_inside_its_range)
{
    /* ADC1 channels 0 to 6 are GPIO0 to GPIO6 on the ESP32-C6. */
    CHECK(NC_PIN_BAT >= 0 && NC_PIN_BAT <= 6);
    CHECK_EQ(NC_BAT_DIVIDER, 3);
    /* A full cell, 4.20V, is 1.40V at the pin: under 12dB's 3.10V. */
    CHECK(4200 / NC_BAT_DIVIDER <= 3100);
    CHECK_EQ(NC_BOARD_LATCH, 0);
}

TEST_CASE(the_display_window_lies_in_the_controllers_columns)
{
    CHECK_EQ(NC_BOARD_LCD, NC_LCD_JD9853);
    CHECK_EQ(NC_LCD_W, 172);
    CHECK_EQ(NC_LCD_H, 320);
    CHECK_EQ(NC_LCD_COL0, 34);
    CHECK(NC_LCD_COL0 + NC_LCD_W <= 240);
    CHECK_EQ(NC_TP_MIRROR_X, 1);
}

TEST_CASE(each_turn_sets_its_exchange_and_mirrors)
{
    /* MY 0x80, MX 0x40, MV 0x20; RGB order and the rest stay 0. */
    CHECK_EQ(NC_LCD_TURNS, 1);
    CHECK_EQ(NC_LCD_MADCTL_NONE, 0x00u);
    CHECK_EQ(NC_LCD_MADCTL_LEFT, 0x20u | 0x40u);
    CHECK_EQ(NC_LCD_MADCTL_RIGHT, 0x20u | 0x80u);
    CHECK_EQ(NC_LCD_MADCTL_LEFT & 0x1Fu, 0u);
    CHECK_EQ(NC_LCD_MADCTL_RIGHT & 0x1Fu, 0u);
    /* The two landscape turns are each other turned by 180°: both
     * mirrors differ. */
    CHECK_EQ(NC_LCD_MADCTL_LEFT ^ NC_LCD_MADCTL_RIGHT, 0xC0u);
    /* USB-C at the bottom: both mirrors, no exchange: the portrait
     * picture turned by 180°. */
    CHECK_EQ(NC_LCD_MADCTL_BOTTOM, 0x40u | 0x80u);
    CHECK_EQ(NC_LCD_MADCTL_BOTTOM & 0x3Fu, 0u);
    CHECK_EQ(NC_LCD_MADCTL_NONE ^ NC_LCD_MADCTL_BOTTOM, 0xC0u);
    /* The 172 visible columns lie NC_LCD_COL0 from either end of the
     * controller's 240: one offset serves both mirrors. */
    CHECK_EQ(240 - NC_LCD_W - NC_LCD_COL0, NC_LCD_COL0);
}

TEST_CASE(deep_sleep_holds_the_backlight_dark_and_the_touch_in_reset)
{
    /* The board keeps 3V3 in deep sleep: the backlight's transistor and the
     * AXS5106L's reset are held low, the display goes to SLPIN, nothing
     * else is held. */
    CHECK_EQ(NC_SLEEP_HOLD_LOW,
             (1ull << NC_PIN_LCD_BL) | (1ull << NC_PIN_TP_RST));
    CHECK_EQ(NC_SLEEP_HOLD_LOW & (1ull << NC_PIN_BOOT), 0u);
    CHECK_EQ(NC_SLEEP_HOLD_LOW & (1ull << NC_PIN_BAT), 0u);
    CHECK_EQ(NC_SLEEP_HOLD_LOW & (1ull << NC_PIN_LCD_RST), 0u);
    /* DISPOFF, then SLPIN and its wait before the clock may stop. */
    CHECK_EQ(NC_LCD_CMD_DISPOFF, 0x28);
    CHECK_EQ(NC_LCD_CMD_SLPIN, 0x10);
    CHECK(NC_LCD_SLPIN_MS >= 5);
    CHECK(NC_LCD_SLPIN_MS <= 120);
}

TEST_CASE(the_i2c_addresses_are_the_parts_and_clear_of_the_power_roles)
{
    CHECK_EQ(NC_BOARD_TOUCH, NC_TOUCH_AXS5106);
    CHECK_EQ(NC_TP_ADDR, 0x63u);
    CHECK_EQ(NC_IMU_ADDR, 0x6Bu);
    CHECK(NC_TP_ADDR != NC_IMU_ADDR);
    /* The INA228 and the TMP1075s answer at 0x40 to 0x4F. */
    CHECK(NC_TP_ADDR < 0x40u || NC_TP_ADDR > 0x4Fu);
    CHECK(NC_IMU_ADDR < 0x40u || NC_IMU_ADDR > 0x4Fu);
    CHECK(NC_TP_ADDR <= 0x77u && NC_IMU_ADDR <= 0x77u);
}

TEST_CASE(the_imu_axes_turn_into_the_1_85s_frame)
{
    /* Sheet 2, J4 at the top, the back seen: chip X right, chip Y toward
     * J4, chip Z out of the back.  Node X away from USB-C = chip -Y, node
     * Y = Z x X = chip X, node Z = chip Z. */
    CHECK_EQ(NC_IMU_AXIS_X, -2);
    CHECK_EQ(NC_IMU_AXIS_Y, 1);
    CHECK_EQ(NC_IMU_AXIS_Z, 3);
    /* Seen from the screen with USB-C (the clip) at the bottom, node +Y
     * (chip X) is the right edge, as on the 1.85: CALIBRATE names the
     * edges in that one frame on both boards (node_aface.c), so the
     * +Y-down step reads LEFT EDGE UP and no header swaps them. */
#ifdef NC_CAL_EDGE_SWAP
#error "CALIBRATE's edge names take no board switch"
#endif
    /* In its clip the USB-C end points to the leading edge: the angles'
     * sign is -1 so the trailing edge down reads positive. */
    CHECK_EQ(NC_ANG_SIGN, -1);
}

int main(void)
{
    RUN(each_pin_is_the_schematics);
    RUN(each_pin_is_a_free_gpio_of_the_c6fh8);
    RUN(no_two_functions_share_a_pin);
    RUN(the_cell_reaches_an_adc1_pin_inside_its_range);
    RUN(the_display_window_lies_in_the_controllers_columns);
    RUN(each_turn_sets_its_exchange_and_mirrors);
    RUN(deep_sleep_holds_the_backlight_dark_and_the_touch_in_reset);
    RUN(the_i2c_addresses_are_the_parts_and_clear_of_the_power_roles);
    RUN(the_imu_axes_turn_into_the_1_85s_frame);
    return test_summary("nc_board_c6147");
}
