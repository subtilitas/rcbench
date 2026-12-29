/**
 * @file
 * @brief The FT5x06 touch decoder (shared/touch/ft5x06.c), the map of the
 *         ES3C28P's FT6336G and the M5Stack Dial's FT3267.
 *
 * The failures this is about: a coordinate read from the wrong byte or
 * with the flag bits of its high byte left in, and a report the part
 * gives without a finger taken as a touch.  The register bytes are written
 * out by hand from the part's register map: from 0x02 TD_STATUS,
 * P1_XH, P1_XL, P1_YH, P1_YL.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "ft5x06.h"

#include <stddef.h>
#include <stdint.h>

TEST_CASE(an_ft5x06_point_gives_its_twelve_bit_coordinates)
{
    /* One point; the high nibbles carry the event flag (0x80, contact)
     * and the touch ID (0x10), which are not part of the coordinate. */
    const uint8_t d[FT5X06_READ_LEN] = { 0x01u, 0x81u, 0x2Cu, 0x10u, 0xF0u };
    uint16_t x = 0u;
    uint16_t y = 0u;
    CHECK(ft5x06_decode(d, &x, &y));
    CHECK_EQ(x, 0x12Cu);
    CHECK_EQ(y, 0x0F0u);
    CHECK_EQ(FT5X06_REG_STATUS, 0x02u);
}

TEST_CASE(an_ft5x06_count_of_zero_or_above_two_is_no_touch)
{
    uint8_t d[FT5X06_READ_LEN] = { 0x00u, 0x00u, 0x10u, 0x00u, 0x10u };
    uint16_t x = 7u;
    uint16_t y = 7u;
    CHECK(!ft5x06_decode(d, &x, &y));
    CHECK_EQ(x, 7u);                      /* left as it was */
    d[0] = 0x03u;
    CHECK(!ft5x06_decode(d, &x, &y));
    d[0] = 0x0Fu;
    CHECK(!ft5x06_decode(d, &x, &y));
    d[0] = 0x02u;                         /* two points: the first counts */
    CHECK(ft5x06_decode(d, &x, &y));
    CHECK_EQ(x, 0x10u);
    d[0] = 0xF1u;                         /* the high nibble is no count */
    CHECK(ft5x06_decode(d, &x, &y));
}

TEST_CASE(a_null_argument_is_no_touch)
{
    const uint8_t d[FT5X06_READ_LEN] = { 0x01u, 0x00u, 0x01u, 0x00u, 0x01u };
    uint16_t v = 0u;
    CHECK(!ft5x06_decode(NULL, &v, &v));
    CHECK(!ft5x06_decode(d, NULL, &v));
    CHECK(!ft5x06_decode(d, &v, NULL));
}

int main(void)
{
    RUN(an_ft5x06_point_gives_its_twelve_bit_coordinates);
    RUN(an_ft5x06_count_of_zero_or_above_two_is_no_touch);
    RUN(a_null_argument_is_no_touch);
    return test_summary("ft5x06");
}
