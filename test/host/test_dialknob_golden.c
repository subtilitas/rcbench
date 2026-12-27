/**
 * @file
 * @brief The Dial's wire bytes, frozen (protocols/dialknob).
 *
 * The failure this is about: a move of the Dial's code into the node core
 * shared with the sensor nodes that changes a byte the panel reads or
 * writes.  Every packet kind in both directions, the INFO of each board,
 * the service's UUIDs (universally unique identifiers) and the advertising
 * the Dial sends are written out as main 8d5e0cf3f (2026-12-05) produced
 * them; the advertising goes through dk_adv_build() and dk_rsp_build(),
 * which the Dial's firmware sends.  Each packet encodes to its bytes and decodes back to them.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "dialknob.h"

#include <stdint.h>
#include <string.h>

/**
 * @brief Whether @p n bytes of @p got equal @p want; prints the first
 *        difference.
 * @param got the bytes produced
 * @param want the frozen bytes
 * @param n the count
 * @return 1 when equal
 */
static int same_bytes(const uint8_t *got, const uint8_t *want, size_t n)
{
    for (size_t i = 0; i < n; ++i) {
        if (got[i] != want[i]) {
            printf("      byte %zu: got 0x%02X, want 0x%02X\n", i, got[i],
                   want[i]);
            return 0;
        }
    }
    return 1;
}

TEST_CASE(an_event_keeps_its_bytes)
{
    static const uint8_t want[12] = {
        0x01, 0xC8, 0x2E, 0xFB, 0x03, 0x03, 0x78, 0xEF, 0xEF, 0xBE,
        0x34, 0x12,
    };
    const dk_evt_t v = {
        200u, -1234, DK_BTN_SCREEN | DK_BTN_TOUCH, DK_G_TAP, 120u, 239u,
        0xBEEFu, 0x1234u,
    };
    uint8_t got[DK_PKT_MAX + 4u];
    dk_evt_t back;
    CHECK_EQ(dk_evt_encode(&v, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    memset(&back, 0, sizeof back);
    CHECK(dk_evt_decode(want, sizeof want, &back));
    CHECK_EQ(dk_evt_encode(&back, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
}

TEST_CASE(a_hold_event_keeps_its_bytes)
{
    static const uint8_t want[12] = {
        0x01, 0x01, 0xFF, 0x7F, 0x00, 0x02, 0x00, 0x00, 0x01, 0x00,
        0x00, 0x00,
    };
    const dk_evt_t v = {1u, 32767, 0u, DK_G_HOLD, 0u, 0u, 1u, 0u};
    uint8_t got[DK_PKT_MAX + 4u];
    dk_evt_t back;
    CHECK_EQ(dk_evt_encode(&v, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    memset(&back, 0, sizeof back);
    CHECK(dk_evt_decode(want, sizeof want, &back));
    CHECK_EQ(dk_evt_encode(&back, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
}

TEST_CASE(a_status_keeps_its_bytes)
{
    static const uint8_t want[12] = {
        0x02, 0x07, 0xAC, 0x0F, 0x03, 0x00, 0x18, 0x01, 0xFF, 0xFF,
        0xBD, 0x03,
    };
    const dk_status_t v = {
        7u, 4012u, DK_ST_USB | DK_ST_CHARGING, {0u, 24u, 1u}, 65535u, -67, 3u,
    };
    uint8_t got[DK_PKT_MAX + 4u];
    dk_status_t back;
    CHECK_EQ(dk_status_encode(&v, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    memset(&back, 0, sizeof back);
    CHECK(dk_status_decode(want, sizeof want, &back));
    CHECK_EQ(dk_status_encode(&back, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
}

TEST_CASE(a_status_without_a_battery_keeps_its_bytes)
{
    static const uint8_t want[12] = {
        0x02, 0x08, 0x00, 0x00, 0x0C, 0x01, 0x02, 0x03, 0x00, 0x00,
        0x7F, 0xFF,
    };
    const dk_status_t v = {
        8u, 0u, DK_ST_BATT_UNKNOWN | DK_ST_PANEL_LOST, {1u, 2u, 3u}, 0u,
        DK_RSSI_NONE, 255u,
    };
    uint8_t got[DK_PKT_MAX + 4u];
    dk_status_t back;
    CHECK_EQ(dk_status_encode(&v, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    memset(&back, 0, sizeof back);
    CHECK(dk_status_decode(want, sizeof want, &back));
    CHECK_EQ(dk_status_encode(&back, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
}

TEST_CASE(the_m5_dial_info_keeps_its_bytes)
{
    static const uint8_t want[20] = {
        0x03, 0x01, 0x00, 0x18, 0x01, 0x01, 0x01, 0x00, 0x44, 0x49,
        0x41, 0x4C, 0x2D, 0x33, 0x41, 0x31, 0x30, 0x00, 0x00, 0x00,
    };
    const dk_info_t v = {
        DK_PROTOCOL, {0u, 24u, 1u}, DK_INFO_BOUND, DK_HW_DIAL11, "DIAL-3A10",
    };
    uint8_t got[DK_PKT_MAX + 4u];
    dk_info_t back;
    CHECK_EQ(dk_info_encode(&v, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    memset(&back, 0, sizeof back);
    CHECK(dk_info_decode(want, sizeof want, &back));
    CHECK_EQ(dk_info_encode(&back, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
}

TEST_CASE(the_k518_hooks_info_keeps_its_bytes)
{
    static const uint8_t want[20] = {
        0x03, 0x01, 0x00, 0x18, 0x01, 0x02, 0x02, 0x00, 0x44, 0x49,
        0x41, 0x4C, 0x2D, 0x46, 0x46, 0x45, 0x45, 0x00, 0x00, 0x00,
    };
    const dk_info_t v = {
        DK_PROTOCOL, {0u, 24u, 1u}, DK_INFO_HOOKS, DK_HW_K518, "DIAL-FFEE",
    };
    uint8_t got[DK_PKT_MAX + 4u];
    dk_info_t back;
    CHECK_EQ(dk_info_encode(&v, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    memset(&back, 0, sizeof back);
    CHECK(dk_info_decode(want, sizeof want, &back));
    CHECK_EQ(dk_info_encode(&back, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
}

TEST_CASE(a_screen_keeps_its_bytes)
{
    static const uint8_t want[20] = {
        0x10, 0x09, 0x04, 0x01, 0x03, 0x4D, 0x4F, 0x54, 0x4F, 0x52,
        0x20, 0x26, 0x20, 0x45, 0x53, 0x43, 0x00, 0x00, 0x00, 0x00,
    };
    const dk_screen_t v = {
        9u, DK_FACE_MOTOR, DK_LANG_DE, DK_SCR_NAVIGATES | DK_SCR_SOUND,
        "MOTOR & ESC",
    };
    uint8_t got[DK_PKT_MAX + 4u];
    dk_screen_t back;
    CHECK_EQ(dk_screen_encode(&v, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    memset(&back, 0, sizeof back);
    CHECK(dk_screen_decode(want, sizeof want, &back));
    CHECK_EQ(dk_screen_encode(&back, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
}

TEST_CASE(a_nav_row_keeps_its_bytes)
{
    static const uint8_t want[20] = {
        0x11, 0x0A, 0x03, 0x0C, 0x01, 0x50, 0x55, 0x4C, 0x53, 0x45,
        0x20, 0x52, 0x41, 0x54, 0x45, 0x00, 0x00, 0x00, 0x00, 0x00,
    };
    const dk_nav_t v = {10u, 3u, 12u, DK_SLOT_FOCUS, "PULSE RATE"};
    uint8_t got[DK_PKT_MAX + 4u];
    dk_nav_t back;
    CHECK_EQ(dk_nav_encode(&v, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    memset(&back, 0, sizeof back);
    CHECK(dk_nav_decode(want, sizeof want, &back));
    CHECK_EQ(dk_nav_encode(&back, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
}

TEST_CASE(a_value_meta_keeps_its_bytes)
{
    static const uint8_t want[20] = {
        0x12, 0x0B, 0x6D, 0x73, 0x00, 0x00, 0x02, 0x00, 0x0C, 0xFE,
        0xFF, 0xFF, 0x90, 0xD0, 0x03, 0x00, 0x05, 0x00, 0x00, 0x00,
    };
    const dk_value_meta_t v = {11u, "ms", 2u, -500, 250000, 5};
    uint8_t got[DK_PKT_MAX + 4u];
    dk_value_meta_t back;
    CHECK_EQ(dk_value_meta_encode(&v, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    memset(&back, 0, sizeof back);
    CHECK(dk_value_meta_decode(want, sizeof want, &back));
    CHECK_EQ(dk_value_meta_encode(&back, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
}

TEST_CASE(a_value_keeps_its_bytes)
{
    static const uint8_t want[11] = {
        0x13, 0x0C, 0xC0, 0x1D, 0xFE, 0xFF, 0xD2, 0x1E, 0x00, 0x00,
        0x03,
    };
    const dk_value_t v = {12u, -123456, 7890, DK_VAL_SET | DK_VAL_LIMIT};
    uint8_t got[DK_PKT_MAX + 4u];
    dk_value_t back;
    CHECK_EQ(dk_value_encode(&v, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    memset(&back, 0, sizeof back);
    CHECK(dk_value_decode(want, sizeof want, &back));
    CHECK_EQ(dk_value_encode(&back, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
}

TEST_CASE(a_live_motor_keeps_its_bytes)
{
    static const uint8_t want[18] = {
        0x14, 0x0D, 0x03, 0x3F, 0x10, 0x27, 0xB8, 0x88, 0x70, 0x62,
        0x2E, 0xFB, 0x18, 0x79, 0xD8, 0x7D, 0x10, 0x0E,
    };
    const dk_live_motor_t v = {
        13u, DK_LIVE_ARMED | DK_LIVE_DRIVING,
        DK_MV_RPM | DK_MV_VOLT | DK_MV_CURR | DK_MV_POWER | DK_MV_ESC_T | DK_MV_MOT_T,
        10000u, 35000u, 25200u, -1234, 31000u, -40, 125, 3600u,
    };
    uint8_t got[DK_PKT_MAX + 4u];
    dk_live_motor_t back;
    CHECK_EQ(dk_live_motor_encode(&v, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    memset(&back, 0, sizeof back);
    CHECK(dk_live_motor_decode(want, sizeof want, &back));
    CHECK_EQ(dk_live_motor_encode(&back, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
}

TEST_CASE(a_live_servo_keeps_its_bytes)
{
    static const uint8_t want[19] = {
        0x15, 0x0E, 0x1D, 0xC4, 0x09, 0xF8, 0xF8, 0x50, 0x46, 0xD0,
        0x20, 0xFA, 0x00, 0x34, 0x08, 0x90, 0x01, 0xF4, 0xFF,
    };
    const dk_live_servo_t v = {
        14u, DK_LIVE_ARMED | DK_LIVE_MEAS | DK_LIVE_FB | DK_LIVE_RAIL, 2500u,
        -1800, 18000, 8400u, 250, 2100u, 400u, -12,
    };
    uint8_t got[DK_PKT_MAX + 4u];
    dk_live_servo_t back;
    CHECK_EQ(dk_live_servo_encode(&v, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    memset(&back, 0, sizeof back);
    CHECK(dk_live_servo_decode(want, sizeof want, &back));
    CHECK_EQ(dk_live_servo_encode(&back, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
}

TEST_CASE(a_state_keeps_its_bytes)
{
    static const uint8_t want[9] = {
        0x16, 0x0F, 0xEF, 0xCD, 0xAB, 0x89, 0x01, 0x64, 0x03,
    };
    const dk_state_t v = {
        15u, 0x89ABCDEFu, 1u, 100u, DK_STA_ARMED | DK_STA_DEGRADED,
    };
    uint8_t got[DK_PKT_MAX + 4u];
    dk_state_t back;
    CHECK_EQ(dk_state_encode(&v, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    memset(&back, 0, sizeof back);
    CHECK(dk_state_decode(want, sizeof want, &back));
    CHECK_EQ(dk_state_encode(&back, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
}

TEST_CASE(a_scale_keeps_its_bytes)
{
    static const uint8_t want[18] = {
        0x17, 0x10, 0x40, 0x9C, 0x70, 0x62, 0xE0, 0x2E, 0x08, 0x07,
        0x84, 0x03, 0x34, 0x08, 0xD0, 0x20, 0xF4, 0x01,
    };
    const dk_scale_t v = {
        16u, 40000u, 25200u, 12000u, 1800u, 900u, 2100u, 8400u, 500u,
    };
    uint8_t got[DK_PKT_MAX + 4u];
    dk_scale_t back;
    CHECK_EQ(dk_scale_encode(&v, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    memset(&back, 0, sizeof back);
    CHECK(dk_scale_decode(want, sizeof want, &back));
    CHECK_EQ(dk_scale_encode(&back, got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
}

TEST_CASE(the_uuids_keep_their_bytes)
{
    static const uint8_t want[5][16] = {
        {0x00, 0x00, 0x4E, 0x42, 0x43, 0x52, 0x1A, 0x9B,
         0x6E, 0x4D, 0x7B, 0x2A, 0x10, 0x9D, 0x3C, 0x8F},
        {0x01, 0x00, 0x4E, 0x42, 0x43, 0x52, 0x1A, 0x9B,
         0x6E, 0x4D, 0x7B, 0x2A, 0x10, 0x9D, 0x3C, 0x8F},
        {0x02, 0x00, 0x4E, 0x42, 0x43, 0x52, 0x1A, 0x9B,
         0x6E, 0x4D, 0x7B, 0x2A, 0x10, 0x9D, 0x3C, 0x8F},
        {0x03, 0x00, 0x4E, 0x42, 0x43, 0x52, 0x1A, 0x9B,
         0x6E, 0x4D, 0x7B, 0x2A, 0x10, 0x9D, 0x3C, 0x8F},
        {0x04, 0x00, 0x4E, 0x42, 0x43, 0x52, 0x1A, 0x9B,
         0x6E, 0x4D, 0x7B, 0x2A, 0x10, 0x9D, 0x3C, 0x8F},
    };
    static const uint8_t got[5][16] = {
        { DK_UUID_LE(DK_UUID_SVC) },    { DK_UUID_LE(DK_UUID_EVENT) },
        { DK_UUID_LE(DK_UUID_STATUS) }, { DK_UUID_LE(DK_UUID_SCREEN) },
        { DK_UUID_LE(DK_UUID_INFO) },
    };
    for (size_t k = 0u; k < 5u; ++k) {
        CHECK(same_bytes(got[k], want[k], 16u));
    }
}

/*
 * The advertising data and the scan response the Dial sends
 * (firmware/dial/main/dial_ble.c, adv_start(), through dk_adv_build() and
 * dk_rsp_build()): flags 0x06 (LE general discoverable, no BR/EDR), the
 * service's UUID as the complete 128-bit list, and the complete name
 * "DIAL-" with the address's two low bytes in hex, high byte first.  The
 * bytes are those NimBLE built from the same fields on main 8d5e0cf3f
 * (ble_hs_adv_set_fields(): flags first, then the 128-bit list).
 */
TEST_CASE(the_advertising_keeps_its_bytes)
{
    static const uint8_t adv[21] = {
        0x02, 0x01, 0x06, 0x11, 0x07, 0x00, 0x00, 0x4E, 0x42, 0x43,
        0x52, 0x1A, 0x9B, 0x6E, 0x4D, 0x7B, 0x2A, 0x10, 0x9D, 0x3C,
        0x8F,
    };
    static const uint8_t rsp[11] = {
        0x0A, 0x09, 0x44, 0x49, 0x41, 0x4C, 0x2D, 0x33, 0x41, 0x31,
        0x30,
    };
    uint8_t got[32];
    CHECK_EQ(dk_adv_build(got, sizeof got), sizeof adv);
    CHECK(same_bytes(got, adv, sizeof adv));
    CHECK(dk_adv_has_service(got, sizeof adv));
    CHECK_EQ(dk_rsp_build("DIAL-3A10", got, sizeof got), sizeof rsp);
    CHECK(same_bytes(got, rsp, sizeof rsp));
    CHECK(!dk_adv_has_service(got, sizeof rsp));
}

TEST_CASE(the_advertising_builders_refuse_what_does_not_fit)
{
    uint8_t got[32];
    CHECK_EQ(dk_adv_build(got, DK_ADV_LEN - 1u), 0u);
    CHECK_EQ(dk_adv_build(NULL, sizeof got), 0u);
    CHECK_EQ(dk_rsp_build("DIAL-3A10", got, 10u), 0u);
    CHECK_EQ(dk_rsp_build("DIAL-3A10", got, 11u), 11u);
    CHECK_EQ(dk_rsp_build("", got, sizeof got), 0u);
    CHECK_EQ(dk_rsp_build("ABCDEFGHIJKLM", got, sizeof got), 0u);
    CHECK_EQ(dk_rsp_build("ABCDEFGHIJKL", got, sizeof got), 14u);
    CHECK_EQ(dk_rsp_build(NULL, got, sizeof got), 0u);
    CHECK_EQ(dk_rsp_build("DIAL", NULL, sizeof got), 0u);
}

int main(void)
{
    RUN(the_advertising_keeps_its_bytes);
    RUN(the_advertising_builders_refuse_what_does_not_fit);
    RUN(an_event_keeps_its_bytes);
    RUN(a_hold_event_keeps_its_bytes);
    RUN(a_status_keeps_its_bytes);
    RUN(a_status_without_a_battery_keeps_its_bytes);
    RUN(the_m5_dial_info_keeps_its_bytes);
    RUN(the_k518_hooks_info_keeps_its_bytes);
    RUN(a_screen_keeps_its_bytes);
    RUN(a_nav_row_keeps_its_bytes);
    RUN(a_value_meta_keeps_its_bytes);
    RUN(a_value_keeps_its_bytes);
    RUN(a_live_motor_keeps_its_bytes);
    RUN(a_live_servo_keeps_its_bytes);
    RUN(a_state_keeps_its_bytes);
    RUN(a_scale_keeps_its_bytes);
    RUN(the_uuids_keep_their_bytes);
    return test_summary("dialknob_golden");
}
