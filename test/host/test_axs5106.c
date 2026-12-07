/*
 * The AXS5106L touch decoder (shared/touch/axs5106.c), the controller of
 * the Waveshare ESP32-C6-Touch-LCD-1.47, and its point on the 172 x 320
 * frame.
 *
 * The failures this is about: a coordinate read from the wrong byte or
 * with the high nibble's other bits left in; a report without a point
 * taken as a touch; the x axis not mirrored where the board mirrors it;
 * a point past the frame's edge handed on.  The register bytes are
 * written out by hand from the vendor's driver
 * (esp_lcd_touch_axs5106.c of Waveshare's factory example): from 0x01,
 * the gesture, the point count in the low nibble of 0x02, then the
 * first point's XH, XL, YH, YL with the coordinate's bits 11 to 8 in the
 * high bytes' low nibbles.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "axs5106.h"

#include <stddef.h>
#include <stdint.h>

TEST_CASE(a_point_gives_its_coordinates)
{
    const uint8_t d[AXS5106_READ_LEN] = { 0x00u, 0x01u, 0x40u, 0xABu,
                                          0x81u, 0x3Fu };
    uint16_t x = 0u;
    uint16_t y = 0u;
    CHECK(axs5106_decode(d, &x, &y));
    CHECK_EQ(x, 0x0ABu);                  /* 171: the high nibble's 4 drops */
    CHECK_EQ(y, 0x13Fu);                  /* 319: the 8 drops */
    CHECK_EQ(AXS5106_ADDR, 0x63u);
    CHECK_EQ(AXS5106_REG_FIRST, 0x01u);
    CHECK_EQ(AXS5106_READ_LEN, 6u);
}

TEST_CASE(a_report_without_a_point_is_no_touch)
{
    uint8_t d[AXS5106_READ_LEN] = { 0x00u, 0x00u, 0x00u, 0x10u, 0x00u,
                                    0x10u };
    uint16_t x = 9u;
    uint16_t y = 9u;
    CHECK(!axs5106_decode(d, &x, &y));
    CHECK_EQ(x, 9u);
    CHECK_EQ(y, 9u);
    d[1] = 0xF0u;                         /* the count is the low nibble */
    CHECK(!axs5106_decode(d, &x, &y));
    d[1] = 0x02u;                         /* two points: the first counts */
    CHECK(axs5106_decode(d, &x, &y));
    CHECK_EQ(x, 0x10u);
}

TEST_CASE(a_null_argument_is_no_touch)
{
    const uint8_t d[AXS5106_READ_LEN] = { 0x00u, 0x01u, 0x00u, 0x01u, 0x00u,
                                          0x01u };
    uint16_t v = 0u;
    CHECK(!axs5106_decode(NULL, &v, &v));
    CHECK(!axs5106_decode(d, NULL, &v));
    CHECK(!axs5106_decode(d, &v, NULL));
}

TEST_CASE(the_point_lands_on_the_frame_mirrored_and_clipped)
{
    int sx = -1;
    int sy = -1;
    axs5106_map(0u, 0u, 172, 320, true, &sx, &sy);
    CHECK_EQ(sx, 171);                    /* the controller's x 0: the right */
    CHECK_EQ(sy, 0);
    axs5106_map(171u, 319u, 172, 320, true, &sx, &sy);
    CHECK_EQ(sx, 0);
    CHECK_EQ(sy, 319);
    axs5106_map(40u, 100u, 172, 320, false, &sx, &sy);
    CHECK_EQ(sx, 40);
    CHECK_EQ(sy, 100);
    /* Past the edge: the last column and row, never outside. */
    axs5106_map(4095u, 4095u, 172, 320, true, &sx, &sy);
    CHECK_EQ(sx, 0);
    CHECK_EQ(sy, 319);
    axs5106_map(4095u, 4095u, 172, 320, false, &sx, &sy);
    CHECK_EQ(sx, 171);
    CHECK_EQ(sy, 319);
}

int main(void)
{
    RUN(a_point_gives_its_coordinates);
    RUN(a_report_without_a_point_is_no_touch);
    RUN(a_null_argument_is_no_touch);
    RUN(the_point_lands_on_the_frame_mirrored_and_clipped);
    return test_summary("axs5106");
}
