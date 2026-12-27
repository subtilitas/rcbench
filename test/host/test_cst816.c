/**
 * @file
 * @brief The CST816 touch decoder (shared/touch/cst816.c), the controller of
 *         the Guition JC3636K518C and the Waveshare ESP32-S3-Touch-LCD-1.85.
 *
 * The failures this is about: a coordinate read from the wrong byte or
 * with the flag bits of its high byte left in, and a report the part
 * gives without a finger taken as a touch.  The register bytes are written
 * out by hand from the part's register map: from 0x02 FingerNum,
 * XposH, XposL, YposH, YposL.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "cst816.h"

#include <stddef.h>
#include <stdint.h>

TEST_CASE(a_cst816_finger_gives_its_coordinates)
{
    const uint8_t d[CST816_READ_LEN] = { 0x01u, 0x41u, 0x67u, 0x00u, 0xB4u };
    uint16_t x = 0u;
    uint16_t y = 0u;
    CHECK(cst816_decode(d, &x, &y));
    CHECK_EQ(x, 0x167u);                  /* 359 */
    CHECK_EQ(y, 0x0B4u);                  /* 180 */
    CHECK_EQ(CST816_REG_FINGERS, 0x02u);
    CHECK_EQ(CST816_ADDR, 0x15u);
}

TEST_CASE(a_cst816_report_without_one_finger_is_no_touch)
{
    uint8_t d[CST816_READ_LEN] = { 0x00u, 0x40u, 0x10u, 0x00u, 0x10u };
    uint16_t x = 9u;
    uint16_t y = 9u;
    CHECK(!cst816_decode(d, &x, &y));     /* lifted: last place in the bytes */
    CHECK_EQ(x, 9u);
    CHECK(cst816_lifted(d));
    d[0] = 0x02u;                         /* the part reports one finger */
    CHECK(!cst816_decode(d, &x, &y));
    CHECK(!cst816_lifted(d));             /* a damaged read, no lift */
    d[0] = 0xFFu;
    CHECK(!cst816_decode(d, &x, &y));
    CHECK(!cst816_lifted(d));
}

TEST_CASE(a_null_argument_is_no_touch)
{
    const uint8_t d[CST816_READ_LEN] = { 0x01u, 0x00u, 0x01u, 0x00u, 0x01u };
    uint16_t v = 0u;
    CHECK(!cst816_decode(NULL, &v, &v));
    CHECK(!cst816_decode(d, NULL, &v));
    CHECK(!cst816_decode(d, &v, NULL));
    CHECK(!cst816_lifted(NULL));
}

int main(void)
{
    RUN(a_cst816_finger_gives_its_coordinates);
    RUN(a_cst816_report_without_one_finger_is_no_touch);
    RUN(a_null_argument_is_no_touch);
    return test_summary("cst816");
}
