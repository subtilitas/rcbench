/**
 * @file
 * @brief The Waveshare ESP32-S3-Touch-LCD-1.69's pin table
 *         (firmware/nodecore/include/nc_board_ws169.h), read through nc_board.h
 *         as the node image reads it.
 *
 * The failures this is about: a pin that is not the schematic's, SYS_EN
 * above all, which lets the board go dark when the key is let go; the pins
 * of the boards before V2; a pin the chip's flash, PSRAM or USB takes; two
 * functions on one pin where the board has no such share; a full cell over
 * the ADC's range at its attenuation; a display window past the
 * controller's 320 rows; a touch point turned another way than the
 * picture; an I2C address that clashes with the power role's INA228 or
 * TMP1075 range; an IMU axis map that is not the silkscreen's, which reads a
 * deflection on the other axis or with the other sign.  The
 * expected values are written out from the GPIO table of Waveshare's
 * schematic V2.1 by hand.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "bleota.h"
#include "hinge.h"
#include "nc_board.h"
#include "node_ang_policy.h"
#include "rcnode.h"
#include "touch_map.h"

/** @brief One function's pin. */
typedef struct {
    const char *what; /**< the function */
    int         pin;  /**< its GPIO */
    int         want; /**< the schematic's */
} pin_t;

/** @brief Every function of the board, one row each. */
static const pin_t k_pins[] = {
    { "BOOT", NC_PIN_BOOT, 0 },          { "BAT_ADC", NC_PIN_BAT, 1 },
    { "LCD_DC", NC_PIN_LCD_DC, 4 },      { "LCD_CS", NC_PIN_LCD_CS, 5 },
    { "LCD_SCL", NC_PIN_LCD_SCLK, 6 },   { "LCD_SDA", NC_PIN_LCD_MOSI, 7 },
    { "LCD_RST", NC_PIN_LCD_RST, 8 },    { "SCL", NC_PIN_SCL, 10 },
    { "SDA", NC_PIN_SDA, 11 },           { "TP_RST", NC_PIN_TP_RST, 13 },
    { "TP_INT", NC_PIN_TP_INT, 14 },     { "LCD_BL", NC_PIN_LCD_BL, 15 },
    { "IMU_INT1", NC_PIN_IMU_INT1, 38 }, { "RTC_INT", NC_PIN_RTC_INT, 39 },
    { "SYS_OUT", NC_PIN_PWR_KEY, 40 },   { "SYS_EN", NC_PIN_HOLD, 41 },
    { "BUZZER", NC_PIN_BUZZER, 42 },     { "RX pad", NC_PIN_STRIP, 44 },
};
/** @brief The rows of k_pins. */
#define N_PINS (sizeof k_pins / sizeof k_pins[0])

TEST_CASE(each_pin_is_the_schematics_and_has_one_function)
{
    for (size_t i = 0u; i < N_PINS; ++i) {
        if (k_pins[i].pin != k_pins[i].want) {
            T_FAIL("%s is on IO%d, the schematic has IO%d", k_pins[i].what,
                   k_pins[i].pin, k_pins[i].want);
        }
        const int p = k_pins[i].pin;
        /* IO26 to IO37: the flash and the octal PSRAM; IO19, IO20: USB. */
        CHECK(p >= 0 && p <= 48 && !(p >= 26 && p <= 37));
        CHECK(p != 19 && p != 20);
        for (size_t k = i + 1u; k < N_PINS; ++k) {
            CHECK(p != k_pins[k].pin);
        }
    }
    /* The touch is on the board's one bus. */
    CHECK_EQ(NC_PIN_TP_SDA, NC_PIN_SDA);
    CHECK_EQ(NC_PIN_TP_SCL, NC_PIN_SCL);
    CHECK_EQ(NC_I2C_SHARED, 1);
    CHECK_EQ(NC_BOARD_LATCH, 1);
}

TEST_CASE(the_board_byte_and_the_update_kind_are_the_boards_own)
{
    CHECK_EQ(NC_BOARD_RCNODE, 5);      /* INFO's board byte */
    CHECK_EQ(NC_BOARD_KIND_POWER, 8);  /* 7 is the discontinued C6-1.47's */
}

/** @brief The attenuations the header names, as ESP-IDF's enum has them. */
enum { ADC_ATTEN_DB_0, ADC_ATTEN_DB_2_5, ADC_ATTEN_DB_6, ADC_ATTEN_DB_12 };

TEST_CASE(a_full_cell_lies_in_the_adcs_range)
{
    /* ADC1 channels 0 to 9 are IO1 to IO10 on the ESP32-S3. */
    CHECK(NC_PIN_BAT >= 1 && NC_PIN_BAT <= 10);
    CHECK_EQ(NC_BAT_DIVIDER, 3);
    CHECK_EQ(NC_BAT_ATTEN, ADC_ATTEN_DB_6);
    CHECK(4300 / NC_BAT_DIVIDER <= 1600);
    /* R25 sets the charger to 2A: no screen asks to charge over USB-C. */
    CHECK_EQ(NC_USB_ANY_CELL, 0);
}

/** @brief Where the frame's pixel lies on the portrait glass by the
 *         ST7789V2's address rules: MV exchanges, MX and MY reverse.
 *  @param x the frame's column @param y its row @param c receives the
 *  glass's column @param r its row */
static void glass_of(int x, int y, int *c, int *r)
{
    int col = x + NC_LCD_COL0;   /* the column address */
    int row = y;                 /* the row address */
    if ((NC_LCD_MADCTL & 0x20u) != 0u) {
        const int t = col;
        col = row;
        row = t;
    }
    if ((NC_LCD_MADCTL & 0x40u) != 0u) {
        col = 239 - col;
    }
    if ((NC_LCD_MADCTL & 0x80u) != 0u) {
        row = 319 - row;
    }
    *c = col;
    *r = row - 20;   /* the glass's first row is the controller's 20 */
}

TEST_CASE(the_picture_and_the_touch_turn_together)
{
    CHECK_EQ(NC_BOARD_LCD, NC_LCD_ST7789);
    CHECK_EQ(NC_LCD_W, 280);
    CHECK_EQ(NC_LCD_H, 240);
    CHECK_EQ(NC_LCD_MADCTL & 0x1Fu, 0u);   /* RGB order */
    const touch_map_t m = { .src_w = NC_LCD_H, .src_h = NC_LCD_W,
                            .rotation = NC_TP_ROTATION };
    int bad = 0;
    for (int y = 0; y < NC_LCD_H; ++y) {
        for (int x = 0; x < NC_LCD_W; ++x) {
            int c = -1;
            int r = -1;
            glass_of(x, y, &c, &r);
            int16_t tx = -1;
            int16_t ty = -1;
            touch_map_apply(&m, (int16_t)c, (int16_t)r, &tx, &ty);
            bad += c < 0 || c > 239 || r < 0 || r > 279 || tx != x || ty != y;
        }
    }
    CHECK_EQ(bad, 0);
    /* USB-C is at the portrait glass's left edge: the frame's bottom row
     * lies there. */
    int c = -1;
    int r = -1;
    glass_of(100, NC_LCD_H - 1, &c, &r);
    CHECK_EQ(c, 0);
}

TEST_CASE(the_i2c_addresses_are_the_parts_and_clear_of_the_power_roles)
{
    CHECK_EQ(NC_BOARD_TOUCH, NC_TOUCH_CST816);
    CHECK_EQ(NC_TP_ADDR, 0x15u);
    CHECK_EQ(NC_IMU_ADDR, 0x6Bu);
    CHECK_EQ(NC_RTC_ADDR, 0x51u);
    /* The INA228 and the TMP1075s answer at 0x40 to 0x4F. */
    CHECK(NC_TP_ADDR < 0x40u && NC_RTC_ADDR > 0x4Fu && NC_IMU_ADDR > 0x4Fu);
}

TEST_CASE(the_imu_axes_turn_into_the_1_85s_frame)
{
    /* The back seen with USB-C at the bottom: chip X right, chip Y away
     * from USB-C, chip Z out of the back.  Node X away from USB-C = chip Y,
     * node Z = chip Z, node Y = Z x X = chip -X. */
    CHECK_EQ(NC_IMU_AXIS_X, 2);
    CHECK_EQ(NC_IMU_AXIS_Y, -1);
    CHECK_EQ(NC_IMU_AXIS_Z, 3);
    CHECK_EQ(NC_ANG_SIGN, 1);
}

/** @brief The hinge angles the node reads, by the board's map and sign.
 *  @param g the up vector in the node frame, g @param h receives them */
static void read_g(const float g[3], hinge_t *h)
{
    static const int k_map[3] = { NC_IMU_AXIS_X, NC_IMU_AXIS_Y,
                                  NC_IMU_AXIS_Z };
    /* The chip's reading by the silkscreen: chip X to the right in the back
     * view is node -Y, chip Y away from USB-C node X, chip Z node Z. */
    const float chip[3] = { -g[1], g[0], g[2] };
    float a[3];
    CHECK(nang_axes_proper(k_map));
    nang_axes_apply(k_map, chip, a);
    hinge_from_g(a, h);
    nang_ang_sign(h, NC_ANG_SIGN);
}

TEST_CASE(the_right_edge_and_the_usb_c_end_down_read_positive)
{
    static const float k_level[3] = { 0.0f, 0.0f, -1.0f };   /* screen up */
    for (int d = 5; d <= 40; d += 5) {
        const float r = (float)d * 3.14159265f / 180.0f;
        /* Up leans away from the side that goes down. */
        const float right[3] = { 0.0f, -sinf(r), -cosf(r) };
        const float usb[3] = { sinf(r), 0.0f, -cosf(r) };
        hinge_t z;
        hinge_t h;
        read_g(k_level, &z);
        read_g(right, &h);
        CHECK_NEAR(hinge_rel_deg(hinge_angle(&h, HINGE_AXIS_X),
                                 hinge_angle(&z, HINGE_AXIS_X)),
                   (float)d, 0.01f);
        read_g(usb, &h);
        CHECK_NEAR(hinge_rel_deg(hinge_angle(&h, HINGE_AXIS_Y),
                                 hinge_angle(&z, HINGE_AXIS_Y)),
                   (float)d, 0.01f);
    }
}

int main(void)
{
    RUN(each_pin_is_the_schematics_and_has_one_function);
    RUN(the_board_byte_and_the_update_kind_are_the_boards_own);
    RUN(a_full_cell_lies_in_the_adcs_range);
    RUN(the_picture_and_the_touch_turn_together);
    RUN(the_i2c_addresses_are_the_parts_and_clear_of_the_power_roles);
    RUN(the_imu_axes_turn_into_the_1_85s_frame);
    RUN(the_right_edge_and_the_usb_c_end_down_read_positive);
    return test_summary("nc_board_ws169");
}
