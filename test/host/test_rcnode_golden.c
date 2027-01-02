/**
 * @file
 * @brief The sensor nodes' wire bytes, frozen (protocols/rcnode).
 *
 * The failure this is about: a move of node code into a shared core that
 * changes a byte a node in the field or a panel of an earlier release
 * reads.  Every packet type, the INFO of each role and board, the CONFIG
 * of each role, every control write, the advertising and the scan
 * response of each role are written out as the module produced them on
 * main 8d5e0cf3f (2026-12-05).  Each case encodes its value and compares
 * every byte; each packet also decodes and encodes back to the same bytes.
 * A change here is a change of the protocol: it raises RCNODE_PROTO or
 * stays additive (protocols/rcnode/README.md), and the frozen bytes of
 * the existing cases stay as they are.  The ROLE write (RCNODE_OP_ROLE)
 * is the first such addition; the angle node's frame, its ZERO write, its
 * INFO on the 1.85 board and its advertising follow.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "rcnode.h"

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

/**
 * @brief Encode a decoded packet again by its type.
 * @param p the packet
 * @param out receives the bytes
 * @param cap its size
 * @return the bytes written, 0 for a type without an encoder here
 */
static size_t encode_any(const rcnode_pkt_t *p, uint8_t *out, size_t cap)
{
    switch (p->hdr.type) {
    case RCNODE_T_PWR_WIN:    return rcnode_enc_pwr_win(&p->u.win, out, cap);
    case RCNODE_T_PWR_ACC:    return rcnode_enc_pwr_acc(&p->u.acc, out, cap);
    case RCNODE_T_PWR_RUN:    return rcnode_enc_pwr_run(&p->u.run, out, cap);
    case RCNODE_T_PWR_FRONT:  return rcnode_enc_pwr_front(&p->u.front, out, cap);
    case RCNODE_T_BAL_REPORT: return rcnode_enc_bal_report(&p->u.bal, out, cap);
    case RCNODE_T_STATUS:     return rcnode_enc_status(&p->u.status, out, cap);
    case RCNODE_T_INFO:       return rcnode_enc_info(&p->u.info, out, cap);
    case RCNODE_T_CONFIG:     return rcnode_enc_config(&p->u.config, out, cap);
    case RCNODE_T_ANG:        return rcnode_enc_ang(&p->u.ang, out, cap);
    case RCNODE_T_ANG_SET:    return rcnode_enc_ang_set(&p->u.ang_set, out, cap);
    default:                  return 0u;
    }
}

/**
 * @brief Whether frozen packet bytes decode and encode back unchanged.
 * @param want the frozen bytes
 * @param n their count
 * @return 1 when they do
 */
static int decodes_back(const uint8_t *want, size_t n)
{
    rcnode_pkt_t p;
    uint8_t again[RCNODE_PKT_MAX + 8u];
    memset(&p, 0, sizeof p);
    if (rcnode_decode(want, n, &p) != RCNODE_OK) {
        printf("      the frozen bytes do not decode\n");
        return 0;
    }
    if (encode_any(&p, again, sizeof again) != n) {
        printf("      the decoded packet encodes to another length\n");
        return 0;
    }
    return same_bytes(again, want, n);
}

/**
 * @brief Whether a control write encodes to its frozen bytes and decodes
 *        back to the same write.
 * @param v the write
 * @param want the frozen bytes
 * @param n their count
 * @return 1 when it does
 */
static int ctl_golden(const rcnode_ctl_t *v, const uint8_t *want, size_t n)
{
    uint8_t got[RCNODE_CTL_MAX + 4u];
    rcnode_ctl_t back;
    if (rcnode_enc_ctl(v, got, sizeof got) != n || !same_bytes(got, want, n)) {
        printf("      the write does not encode to its frozen bytes\n");
        return 0;
    }
    memset(&back, 0, sizeof back);
    if (rcnode_dec_ctl(want, n, &back) != RCNODE_OK) {
        printf("      the frozen bytes do not decode\n");
        return 0;
    }
    if (rcnode_enc_ctl(&back, got, sizeof got) != n) {
        return 0;
    }
    return same_bytes(got, want, n);
}

/** @brief The address every advertising case is built for, LSB first. */
static const uint8_t k_addr[6] = { 0x10, 0x3A, 0x5C, 0x7E, 0x90, 0xC4 };

/**
 * @brief Whether a role's advertising data has its frozen bytes.
 * @param role RCNODE_ROLE_*
 * @param want the frozen bytes
 * @param n their count
 * @return 1 when it does
 */
static int adv_golden(uint8_t role, const uint8_t *want, size_t n)
{
    uint8_t got[RCNODE_ADV_LEN + 4u];
    uint8_t named = 0u;
    if (rcnode_adv_build(role, k_addr, got, sizeof got) != n) {
        printf("      another length\n");
        return 0;
    }
    if (!rcnode_adv_match(want, n, &named)) {
        printf("      the frozen advertising is not a node's\n");
        return 0;
    }
    return same_bytes(got, want, n);
}

/**
 * @brief Whether a role's scan response has its frozen bytes.
 * @param role RCNODE_ROLE_*
 * @param uname the node's own name, NULL for none
 * @param want the frozen bytes
 * @param n their count
 * @return 1 when it does
 */
static int rsp_golden(uint8_t role, const char *uname, const uint8_t *want,
                      size_t n)
{
    uint8_t got[RCNODE_RSP_LEN + 4u];
    if (rcnode_rsp_build_named(role, k_addr, uname, got, sizeof got) != n) {
        printf("      another length\n");
        return 0;
    }
    return same_bytes(got, want, n);
}

TEST_CASE(the_uuids_keep_their_bytes)
{
    static const uint8_t want[5][16] = {
        {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
         0x00, 0x68, 0x63, 0x6E, 0x65, 0x62, 0x63, 0x72},
        {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01,
         0x00, 0x68, 0x63, 0x6E, 0x65, 0x62, 0x63, 0x72},
        {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x01,
         0x00, 0x68, 0x63, 0x6E, 0x65, 0x62, 0x63, 0x72},
        {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x01,
         0x00, 0x68, 0x63, 0x6E, 0x65, 0x62, 0x63, 0x72},
        {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x01,
         0x00, 0x68, 0x63, 0x6E, 0x65, 0x62, 0x63, 0x72},
    };
    static const uint16_t ids[5] = {
        RCNODE_ID_SERVICE, RCNODE_ID_STREAM, RCNODE_ID_STATUS,
        RCNODE_ID_CONTROL, RCNODE_ID_INFO,
    };
    for (size_t k = 0u; k < 5u; ++k) {
        uint8_t u[16];
        rcnode_uuid(ids[k], u);
        CHECK(same_bytes(u, want[k], 16u));
    }
}

TEST_CASE(a_power_window_keeps_its_bytes)
{
    static const uint8_t want[20] = {
        0x01, 0x07, 0x15, 0xCD, 0x5B, 0x07, 0x1C, 0x12, 0x4E, 0x61,
        0xBC, 0x00, 0x15, 0xEC, 0x65, 0x01, 0xD0, 0x20, 0xA4, 0x1F,
    };
    const rcnode_pwr_win_t v = {
        {RCNODE_T_PWR_WIN, 7u, 123456789u},
        RCNODE_WF_ONLINE | RCNODE_WF_PACK | RCNODE_WF_RUN, 18u, 12345678,
        23456789, 8400u, 8100u,
    };
    uint8_t got[RCNODE_PKT_MAX + 8u];
    CHECK_EQ(rcnode_enc_pwr_win(&v, got, sizeof got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    CHECK(decodes_back(want, sizeof want));
}

TEST_CASE(an_empty_power_window_keeps_its_bytes)
{
    static const uint8_t want[20] = {
        0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x23, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0xFF, 0xFF,
    };
    const rcnode_pwr_win_t v = {
        {RCNODE_T_PWR_WIN, 255u, 0xFFFFFFFFu},
        RCNODE_WF_READ_FAIL | RCNODE_WF_CLIP_HIGH | RCNODE_WF_CLIP_LOW, 0u, 0,
        RCNODE_I_NONE, 0u, RCNODE_V_NONE,
    };
    uint8_t got[RCNODE_PKT_MAX + 8u];
    CHECK_EQ(rcnode_enc_pwr_win(&v, got, sizeof got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    CHECK(decodes_back(want, sizeof want));
}

TEST_CASE(the_accumulators_keep_their_bytes)
{
    static const uint8_t want[20] = {
        0x02, 0x03, 0x20, 0xA1, 0x07, 0x00, 0x27, 0x02, 0x00, 0xF0,
        0xFF, 0xFF, 0xFF, 0x9A, 0x78, 0x56, 0x34, 0x12, 0x2E, 0xFB,
    };
    const rcnode_pwr_acc_t v = {
        {RCNODE_T_PWR_ACC, 3u, 500000u},
        RCNODE_AF_CHARGE_OK | RCNODE_AF_ENERGY_OK | RCNODE_AF_TEMP_OK | RCNODE_AF_ONLINE,
        2u, 0xFFFFFFF000ull, 0x123456789Aull, -1234,
    };
    uint8_t got[RCNODE_PKT_MAX + 8u];
    CHECK_EQ(rcnode_enc_pwr_acc(&v, got, sizeof got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    CHECK(decodes_back(want, sizeof want));
}

TEST_CASE(the_run_extremes_keep_their_bytes)
{
    static const uint8_t want[18] = {
        0x03, 0x09, 0x40, 0x42, 0x0F, 0x00, 0x2A, 0x05, 0x78, 0x0A,
        0xE3, 0x05, 0x58, 0x1B, 0x00, 0x10, 0x00, 0x00,
    };
    const rcnode_pwr_run_t v = {
        {RCNODE_T_PWR_RUN, 9u, 1000000u}, 42u,
        RCNODE_RF_CLIP | RCNODE_RF_EMPTY, 98765432, 7000u, 4096u,
    };
    uint8_t got[RCNODE_PKT_MAX + 8u];
    CHECK_EQ(rcnode_enc_pwr_run(&v, got, sizeof got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    CHECK(decodes_back(want, sizeof want));
}

TEST_CASE(a_balance_report_keeps_its_bytes)
{
    static const uint8_t want[24] = {
        0x20, 0x0B, 0xA0, 0x25, 0x26, 0x00, 0x05, 0x81, 0x61, 0x28,
        0xE0, 0x2E, 0x0F, 0x00, 0x41, 0x01, 0x08, 0x07, 0x2D, 0x00,
        0x43, 0x00, 0x59, 0x00,
    };
    const rcnode_bal_report_t v = {
        {RCNODE_T_BAL_REPORT, 11u, 2500000u},
        RCNODE_BF_VALID | RCNODE_BF_INDEX_STEADY | RCNODE_BF_QUALITY | RCNODE_BF_COUNTS,
        97u, 40u, 12000u, 15u, 321u, 1800u, 45u, 67u, 89u,
    };
    uint8_t got[RCNODE_PKT_MAX + 8u];
    CHECK_EQ(rcnode_enc_bal_report(&v, got, sizeof got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    CHECK(decodes_back(want, sizeof want));
}

TEST_CASE(a_c6_power_status_keeps_its_bytes)
{
    static const uint8_t want[20] = {
        0x30, 0x01, 0xE8, 0x03, 0x00, 0x00, 0x2C, 0x00, 0x93, 0x0F,
        0x00, 0x18, 0x01, 0x05, 0x02, 0x00, 0x01, 0x00, 0x00, 0x00,
    };
    const rcnode_status_t v = {
        {RCNODE_T_STATUS, 1u, 1000u},
        RCNODE_ST_SENSOR | RCNODE_ST_PACK | RCNODE_ST_SUBSCRIBED, 3987u,
        {0u, 24u, 1u}, RCNODE_SENSOR_ONLINE, 2u, 1u, 0u, 0u,
    };
    uint8_t got[RCNODE_PKT_MAX + 8u];
    CHECK_EQ(rcnode_enc_status(&v, got, sizeof got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    CHECK(decodes_back(want, sizeof want));
}

TEST_CASE(a_status_without_a_battery_keeps_its_bytes)
{
    static const uint8_t want[20] = {
        0x30, 0xC8, 0x4D, 0x00, 0x00, 0x00, 0x53, 0x00, 0x00, 0x00,
        0x01, 0x02, 0x03, 0x06, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    };
    const rcnode_status_t v = {
        {RCNODE_T_STATUS, 200u, 77u},
        RCNODE_ST_BAT_NONE | RCNODE_ST_STAY | RCNODE_ST_BAT_LOW | RCNODE_ST_BAT_ERR,
        0u, {1u, 2u, 3u}, RCNODE_SENSOR_OFFLINE, 65535u, 65535u, 65535u,
        0u,
    };
    uint8_t got[RCNODE_PKT_MAX + 8u];
    CHECK_EQ(rcnode_enc_status(&v, got, sizeof got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    CHECK(decodes_back(want, sizeof want));
}

TEST_CASE(the_c6_power_info_keeps_its_bytes)
{
    static const uint8_t want[20] = {
        0x31, 0x00, 0x05, 0x00, 0x00, 0x00, 0x01, 0x01, 0x01, 0x01,
        0x10, 0x3A, 0x5C, 0x7E, 0x90, 0xC4, 0x45, 0x01, 0xC8, 0x00,
    };
    const rcnode_info_t v = {
        {RCNODE_T_INFO, 0u, 5u}, RCNODE_PROTO, RCNODE_ROLE_POWER,
        RCNODE_BOARD_C6_ZERO, 1u, {0x10, 0x3A, 0x5C, 0x7E, 0x90, 0xC4}, 0x45u,
        1u, 200u,
    };
    uint8_t got[RCNODE_PKT_MAX + 8u];
    CHECK_EQ(rcnode_enc_info(&v, got, sizeof got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    CHECK(decodes_back(want, sizeof want));
}

TEST_CASE(the_c6_balance_info_keeps_its_bytes)
{
    static const uint8_t want[20] = {
        0x31, 0x01, 0x06, 0x00, 0x00, 0x00, 0x01, 0x02, 0x01, 0x01,
        0x10, 0x3A, 0x5C, 0x7E, 0x90, 0xC4, 0x00, 0x00, 0x00, 0x00,
    };
    const rcnode_info_t v = {
        {RCNODE_T_INFO, 1u, 6u}, RCNODE_PROTO, RCNODE_ROLE_BALANCE,
        RCNODE_BOARD_C6_ZERO, 1u, {0x10, 0x3A, 0x5C, 0x7E, 0x90, 0xC4}, 0u,
        0u, 0u,
    };
    uint8_t got[RCNODE_PKT_MAX + 8u];
    CHECK_EQ(rcnode_enc_info(&v, got, sizeof got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    CHECK(decodes_back(want, sizeof want));
}

TEST_CASE(the_display_node_info_keeps_its_bytes)
{
    static const uint8_t want[20] = {
        0x31, 0x02, 0x07, 0x00, 0x00, 0x00, 0x01, 0x01, 0x02, 0x00,
        0x10, 0x3A, 0x5C, 0x7E, 0x90, 0xC4, 0x40, 0x00, 0xE8, 0x03,
    };
    const rcnode_info_t v = {
        {RCNODE_T_INFO, 2u, 7u}, RCNODE_PROTO, RCNODE_ROLE_POWER,
        RCNODE_BOARD_ES3C28P, 0u, {0x10, 0x3A, 0x5C, 0x7E, 0x90, 0xC4}, 0x40u,
        0u, 1000u,
    };
    uint8_t got[RCNODE_PKT_MAX + 8u];
    CHECK_EQ(rcnode_enc_info(&v, got, sizeof got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    CHECK(decodes_back(want, sizeof want));
}

TEST_CASE(the_servo_node_info_keeps_its_bytes)
{
    static const uint8_t want[20] = {
        0x31, 0x03, 0x08, 0x00, 0x00, 0x00, 0x01, 0x03, 0x02, 0x01,
        0x10, 0x3A, 0x5C, 0x7E, 0x90, 0xC4, 0x00, 0x00, 0x00, 0x00,
    };
    const rcnode_info_t v = {
        {RCNODE_T_INFO, 3u, 8u}, RCNODE_PROTO, RCNODE_ROLE_SERVO,
        RCNODE_BOARD_ES3C28P, 1u, {0x10, 0x3A, 0x5C, 0x7E, 0x90, 0xC4}, 0u,
        0u, 0u,
    };
    uint8_t got[RCNODE_PKT_MAX + 8u];
    CHECK_EQ(rcnode_enc_info(&v, got, sizeof got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    CHECK(decodes_back(want, sizeof want));
}

TEST_CASE(a_power_config_keeps_its_bytes)
{
    static const uint8_t want[30] = {
        0x32, 0x04, 0x09, 0x00, 0x00, 0x00, 0x0B, 0x4F, 0x96, 0x00,
        0xC8, 0x00, 0x25, 0x00, 0x4D, 0x4F, 0x54, 0x4F, 0x52, 0x20,
        0x42, 0x45, 0x4E, 0x43, 0x48, 0x20, 0x31, 0x00, 0x00, 0x00,
    };
    const rcnode_config_t v = {
        {RCNODE_T_CONFIG, 4u, 9u},
        RCNODE_CF_SHUNT | RCNODE_CF_RANGE | (RCNODE_RANGE_COARSE << RCNODE_CF_RANGE_SHIFT),
        0x4Fu, 150u, 200u, 37u, "MOTOR BENCH 1", false, 0u,
    };
    uint8_t got[RCNODE_PKT_MAX + 8u];
    CHECK_EQ(rcnode_enc_config(&v, got, sizeof got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    CHECK(decodes_back(want, sizeof want));
}

TEST_CASE(a_balance_config_keeps_its_bytes)
{
    static const uint8_t want[30] = {
        0x32, 0x05, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0xFF, 0xFF, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46,
        0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x50,
    };
    const rcnode_config_t v = {
        {RCNODE_T_CONFIG, 5u, 10u}, 0u, 0u, 0u, 0u, RCNODE_AGE_NONE,
        "ABCDEFGHIJKLMNOP", false, 0u,
    };
    uint8_t got[RCNODE_PKT_MAX + 8u];
    CHECK_EQ(rcnode_enc_config(&v, got, sizeof got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    CHECK(decodes_back(want, sizeof want));
}

TEST_CASE(the_run_write_keeps_its_bytes)
{
    static const uint8_t want[2] = {
        0x01, 0xC8,
    };
    const rcnode_ctl_t v = {.op = RCNODE_OP_RUN, .tag = 200u};
    CHECK(ctl_golden(&v, want, sizeof want));
}

TEST_CASE(the_sleep_write_keeps_its_bytes)
{
    static const uint8_t want[1] = {
        0x02,
    };
    const rcnode_ctl_t v = {.op = RCNODE_OP_SLEEP};
    CHECK(ctl_golden(&v, want, sizeof want));
}

TEST_CASE(the_off_write_keeps_its_bytes)
{
    static const uint8_t want[1] = {
        0x03,
    };
    const rcnode_ctl_t v = {.op = RCNODE_OP_OFF};
    CHECK(ctl_golden(&v, want, sizeof want));
}

TEST_CASE(the_blades_write_keeps_its_bytes)
{
    static const uint8_t want[2] = {
        0x04, 0x0C,
    };
    const rcnode_ctl_t v = {.op = RCNODE_OP_BLADES, .blades = 12u};
    CHECK(ctl_golden(&v, want, sizeof want));
}

TEST_CASE(the_rpm_write_keeps_its_bytes)
{
    static const uint8_t want[3] = {
        0x05, 0x31, 0xD4,
    };
    const rcnode_ctl_t v = {.op = RCNODE_OP_RPM, .rpm = 54321u};
    CHECK(ctl_golden(&v, want, sizeof want));
}

TEST_CASE(the_language_write_keeps_its_bytes)
{
    static const uint8_t want[2] = {
        0x06, 0x01,
    };
    const rcnode_ctl_t v = {.op = RCNODE_OP_LANG, .lang = RCNODE_LANG_DE};
    CHECK(ctl_golden(&v, want, sizeof want));
}

TEST_CASE(the_shunt_write_keeps_its_bytes)
{
    static const uint8_t want[3] = {
        0x07, 0x0F, 0x27,
    };
    const rcnode_ctl_t v = {.op = RCNODE_OP_SHUNT, .shunt_uohm = 9999u};
    CHECK(ctl_golden(&v, want, sizeof want));
}

TEST_CASE(the_config_write_keeps_its_bytes)
{
    static const uint8_t want[1] = {
        0x08,
    };
    const rcnode_ctl_t v = {.op = RCNODE_OP_CONFIG};
    CHECK(ctl_golden(&v, want, sizeof want));
}

TEST_CASE(the_name_write_keeps_its_bytes)
{
    static const uint8_t want[17] = {
        0x09, 0x52, 0x49, 0x47, 0x20, 0x32, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    };
    const rcnode_ctl_t v = {.op = RCNODE_OP_NAME, .name = "RIG 2"};
    CHECK(ctl_golden(&v, want, sizeof want));
}

TEST_CASE(the_ina228_write_keeps_its_bytes)
{
    static const uint8_t want[2] = {
        0x0A, 0x4A,
    };
    const rcnode_ctl_t v = {.op = RCNODE_OP_I228, .i228 = 0x4Au};
    CHECK(ctl_golden(&v, want, sizeof want));
}

TEST_CASE(the_range_write_keeps_its_bytes)
{
    static const uint8_t want[2] = {
        0x0B, 0x01,
    };
    const rcnode_ctl_t v = {.op = RCNODE_OP_RANGE, .range = RCNODE_RANGE_FINE};
    CHECK(ctl_golden(&v, want, sizeof want));
}

TEST_CASE(the_front_write_and_its_packet_keep_their_bytes)
{
    static const uint8_t want[4] = {
        0x28, 0x01, 0xBE, 0x0F,
    };
    const rcnode_ctl_t v = {.op = RCNODE_OP_FRONT,
                            .front_flags = RCNODE_FF_REVERSED,
                            .factor = 4030u};
    CHECK(ctl_golden(&v, want, sizeof want));
    static const uint8_t pkt[RCNODE_PWR_FRONT_LEN] = {
        0x04, 0x09, 0x44, 0x33, 0x22, 0x11, 0x01, 0x00, 0xBE, 0x0F,
    };
    const rcnode_pwr_front_t f = {
        {RCNODE_T_PWR_FRONT, 9u, 0x11223344u}, RCNODE_FF_REVERSED, 4030u};
    uint8_t got[RCNODE_PKT_MAX];
    CHECK_EQ(rcnode_enc_pwr_front(&f, got, sizeof got), sizeof pkt);
    CHECK(same_bytes(got, pkt, sizeof pkt));
    CHECK(decodes_back(pkt, sizeof pkt));
}

TEST_CASE(the_role_write_keeps_its_bytes)
{
    static const uint8_t want[2] = {
        0x0C, 0x02,
    };
    const rcnode_ctl_t v = {.op = RCNODE_OP_ROLE, .role = RCNODE_ROLE_BALANCE};
    CHECK(ctl_golden(&v, want, sizeof want));
}

TEST_CASE(the_power_advertising_keeps_its_bytes)
{
    static const uint8_t want[29] = {
        0x02, 0x01, 0x06, 0x11, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x01, 0x00, 0x68, 0x63, 0x6E, 0x65, 0x62, 0x63,
        0x72, 0x07, 0xFF, 0xFF, 0xFF, 0x72, 0x63, 0x01, 0x01,
    };
    CHECK(adv_golden(RCNODE_ROLE_POWER, want, sizeof want));
}

TEST_CASE(the_balance_advertising_keeps_its_bytes)
{
    static const uint8_t want[29] = {
        0x02, 0x01, 0x06, 0x11, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x01, 0x00, 0x68, 0x63, 0x6E, 0x65, 0x62, 0x63,
        0x72, 0x07, 0xFF, 0xFF, 0xFF, 0x72, 0x63, 0x01, 0x02,
    };
    CHECK(adv_golden(RCNODE_ROLE_BALANCE, want, sizeof want));
}

TEST_CASE(the_servo_advertising_keeps_its_bytes)
{
    static const uint8_t want[29] = {
        0x02, 0x01, 0x06, 0x11, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x01, 0x00, 0x68, 0x63, 0x6E, 0x65, 0x62, 0x63,
        0x72, 0x07, 0xFF, 0xFF, 0xFF, 0x72, 0x63, 0x01, 0x03,
    };
    CHECK(adv_golden(RCNODE_ROLE_SERVO, want, sizeof want));
}

TEST_CASE(the_power_scan_response_keeps_its_bytes)
{
    static const uint8_t want[18] = {
        0x11, 0x09, 0x72, 0x63, 0x62, 0x65, 0x6E, 0x63, 0x68, 0x2D,
        0x70, 0x77, 0x72, 0x2D, 0x33, 0x41, 0x31, 0x30,
    };
    CHECK(rsp_golden(RCNODE_ROLE_POWER, NULL, want, sizeof want));
}

TEST_CASE(the_balance_scan_response_keeps_its_bytes)
{
    static const uint8_t want[18] = {
        0x11, 0x09, 0x72, 0x63, 0x62, 0x65, 0x6E, 0x63, 0x68, 0x2D,
        0x62, 0x61, 0x6C, 0x2D, 0x33, 0x41, 0x31, 0x30,
    };
    CHECK(rsp_golden(RCNODE_ROLE_BALANCE, NULL, want, sizeof want));
}

TEST_CASE(the_servo_scan_response_keeps_its_bytes)
{
    static const uint8_t want[18] = {
        0x11, 0x09, 0x72, 0x63, 0x62, 0x65, 0x6E, 0x63, 0x68, 0x2D,
        0x73, 0x72, 0x76, 0x2D, 0x33, 0x41, 0x31, 0x30,
    };
    CHECK(rsp_golden(RCNODE_ROLE_SERVO, NULL, want, sizeof want));
}

TEST_CASE(a_named_scan_response_keeps_its_bytes)
{
    static const uint8_t want[7] = {
        0x06, 0x09, 0x52, 0x49, 0x47, 0x20, 0x32,
    };
    CHECK(rsp_golden(RCNODE_ROLE_POWER, "RIG 2", want, sizeof want));
}

TEST_CASE(an_angle_frame_keeps_its_bytes)
{
    static const uint8_t want[20] = {
        0x40, 0x0B, 0x0C, 0x00, 0x00, 0x00, 0x2E, 0xFB, 0x94, 0x11,
        0xD4, 0x21, 0xEA, 0x26, 0x0B, 0x00, 0x05, 0x1F, 0x00, 0x00,
    };
    const rcnode_ang_t v = {
        {RCNODE_T_ANG, 11u, 12u}, -1234, 4500, 8660u, 9962u,
        RCNODE_ANF_NO_YAW | RCNODE_ANF_UNCAL | RCNODE_ANF_STEEP_Y, 5u, 31, 0,
    };
    uint8_t got[RCNODE_PKT_MAX + 8u];
    CHECK_EQ(rcnode_enc_ang(&v, got, sizeof got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    CHECK(decodes_back(want, sizeof want));
}

/* The warm-up's addition: RCNODE_ANF_WARMING (0x0040) in the flags and
 * the rate in byte 18, -0.4°C/min here; a panel of an earlier release
 * ignores both. */
TEST_CASE(a_warming_angle_frame_keeps_its_bytes)
{
    static const uint8_t want[20] = {
        0x40, 0x0B, 0x0C, 0x00, 0x00, 0x00, 0x2E, 0xFB, 0x94, 0x11,
        0xD4, 0x21, 0xEA, 0x26, 0x41, 0x00, 0x05, 0x1F, 0xFC, 0x00,
    };
    const rcnode_ang_t v = {
        {RCNODE_T_ANG, 11u, 12u}, -1234, 4500, 8660u, 9962u,
        RCNODE_ANF_NO_YAW | RCNODE_ANF_WARMING, 5u, 31, -4,
    };
    uint8_t got[RCNODE_PKT_MAX + 8u];
    CHECK_EQ(rcnode_enc_ang(&v, got, sizeof got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    CHECK(decodes_back(want, sizeof want));
    rcnode_pkt_t p;
    CHECK_EQ(rcnode_decode(want, sizeof want, &p), RCNODE_OK);
    CHECK_EQ(p.u.ang.warm, -4);
    CHECK((p.u.ang.flags & RCNODE_ANF_WARMING) != 0u);
}

/* The remote settings and CALIBRATE of the angle node: additive
 * operations 0x0F to 0x12 and the packet RCNODE_T_ANG_SET (0x41). */
TEST_CASE(the_angle_settings_writes_keep_their_bytes)
{
    static const uint8_t axis[2] = { 0x0F, 0x01 };
    static const uint8_t arc[2] = { 0x10, 0x2D };
    static const uint8_t len[3] = { 0x11, 0x78, 0x00 };
    const rcnode_ctl_t a = {.op = RCNODE_OP_AXIS, .axis = RCNODE_AXIS_Y};
    const rcnode_ctl_t r = {.op = RCNODE_OP_ARC, .arc_deg = 45u};
    const rcnode_ctl_t l = {.op = RCNODE_OP_OWNLEN, .len_mm = 120u};
    CHECK(ctl_golden(&a, axis, sizeof axis));
    CHECK(ctl_golden(&r, arc, sizeof arc));
    CHECK(ctl_golden(&l, len, sizeof len));
}

TEST_CASE(the_calibrate_writes_keep_their_bytes)
{
    static const uint8_t st[3] = { 0x12, 0x00, 0x00 };
    static const uint8_t go[3] = { 0x12, 0x01, 0x00 };
    static const uint8_t face[3] = { 0x12, 0x02, 0x05 };
    static const uint8_t solve[3] = { 0x12, 0x03, 0x00 };
    static const uint8_t cancel[3] = { 0x12, 0x04, 0x00 };
    rcnode_ctl_t v = {.op = RCNODE_OP_CAL, .cal_cmd = RCNODE_CAL_STATUS};
    CHECK(ctl_golden(&v, st, sizeof st));
    v.cal_cmd = RCNODE_CAL_START;
    CHECK(ctl_golden(&v, go, sizeof go));
    v.cal_cmd = RCNODE_CAL_FACE;
    v.cal_face = RCNODE_FACE_ZN;
    CHECK(ctl_golden(&v, face, sizeof face));
    v.cal_face = 0u;
    v.cal_cmd = RCNODE_CAL_SOLVE;
    CHECK(ctl_golden(&v, solve, sizeof solve));
    v.cal_cmd = RCNODE_CAL_CANCEL;
    CHECK(ctl_golden(&v, cancel, sizeof cancel));
}

TEST_CASE(an_angle_settings_packet_keeps_its_bytes)
{
    static const uint8_t want[32] = {
        0x41, 0x07, 0x40, 0x42, 0x0F, 0x00, 0x01, 0x2D, 0x78, 0x00,
        0x02, 0x03, 0x07, 0x01, 0xE8, 0x03, 0x04, 0x00, 0x0B, 0x00,
        0x00, 0xFF, 0x0E, 0x00, 0x14, 0xEC, 0x02, 0x80, 0x80, 0x80,
        0x00, 0x00,
    };
    const rcnode_ang_set_t v = {
        {RCNODE_T_ANG_SET, 7u, 1000000u}, RCNODE_AXIS_Y, 45u, 120u,
        RCNODE_ACS_GATHER, RCNODE_FACE_YN, 0x07u, RCNODE_ACW_MOVED,
        1000u, 4u, 11u, 0u, 0xFFu,
        RCNODE_ASF_CAL | RCNODE_ASF_SESSION | RCNODE_ASF_WARMING,
        { 20, -20, 2, RCNODE_DG_NONE, RCNODE_DG_NONE, RCNODE_DG_NONE },
    };
    uint8_t got[RCNODE_PKT_MAX + 8u];
    CHECK_EQ(rcnode_enc_ang_set(&v, got, sizeof got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    CHECK(decodes_back(want, sizeof want));
}

TEST_CASE(the_ws185_angle_info_keeps_its_bytes)
{
    static const uint8_t want[20] = {
        0x31, 0x04, 0x0D, 0x00, 0x00, 0x00, 0x01, 0x04, 0x03, 0x00,
        0x10, 0x3A, 0x5C, 0x7E, 0x90, 0xC4, 0x00, 0x00, 0x00, 0x00,
    };
    const rcnode_info_t v = {
        {RCNODE_T_INFO, 4u, 13u}, RCNODE_PROTO, RCNODE_ROLE_ANGLE,
        RCNODE_BOARD_WS185, 0u, {0x10, 0x3A, 0x5C, 0x7E, 0x90, 0xC4}, 0u,
        0u, 0u,
    };
    uint8_t got[RCNODE_PKT_MAX + 8u];
    CHECK_EQ(rcnode_enc_info(&v, got, sizeof got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    CHECK(decodes_back(want, sizeof want));
}

TEST_CASE(the_c6147_angle_info_keeps_its_bytes)
{
    static const uint8_t want[20] = {
        0x31, 0x05, 0x0E, 0x00, 0x00, 0x00, 0x01, 0x04, 0x04, 0x00,
        0x10, 0x3A, 0x5C, 0x7E, 0x90, 0xC4, 0x00, 0x00, 0x00, 0x00,
    };
    const rcnode_info_t v = {
        {RCNODE_T_INFO, 5u, 14u}, RCNODE_PROTO, RCNODE_ROLE_ANGLE,
        RCNODE_BOARD_C6147, 0u, {0x10, 0x3A, 0x5C, 0x7E, 0x90, 0xC4}, 0u,
        0u, 0u,
    };
    uint8_t got[RCNODE_PKT_MAX + 8u];
    CHECK_EQ(rcnode_enc_info(&v, got, sizeof got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    CHECK(decodes_back(want, sizeof want));
}

TEST_CASE(the_ws169_angle_info_keeps_its_bytes)
{
    static const uint8_t want[20] = {
        0x31, 0x06, 0x0F, 0x00, 0x00, 0x00, 0x01, 0x04, 0x05, 0x00,
        0x10, 0x3A, 0x5C, 0x7E, 0x90, 0xC4, 0x00, 0x00, 0x00, 0x00,
    };
    const rcnode_info_t v = {
        {RCNODE_T_INFO, 6u, 15u}, RCNODE_PROTO, RCNODE_ROLE_ANGLE,
        RCNODE_BOARD_WS169, 0u, {0x10, 0x3A, 0x5C, 0x7E, 0x90, 0xC4}, 0u,
        0u, 0u,
    };
    uint8_t got[RCNODE_PKT_MAX + 8u];
    CHECK_EQ(rcnode_enc_info(&v, got, sizeof got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    CHECK(decodes_back(want, sizeof want));
}

TEST_CASE(the_zero_write_keeps_its_bytes)
{
    static const uint8_t want[1] = {
        0x0D,
    };
    const rcnode_ctl_t v = {.op = RCNODE_OP_ZERO};
    CHECK(ctl_golden(&v, want, sizeof want));
}

TEST_CASE(the_angle_role_write_keeps_its_bytes)
{
    static const uint8_t want[2] = {
        0x0C, 0x04,
    };
    const rcnode_ctl_t v = {.op = RCNODE_OP_ROLE, .role = RCNODE_ROLE_ANGLE};
    CHECK(ctl_golden(&v, want, sizeof want));
}

TEST_CASE(the_angle_advertising_keeps_its_bytes)
{
    static const uint8_t want[29] = {
        0x02, 0x01, 0x06, 0x11, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x01, 0x00, 0x68, 0x63, 0x6E, 0x65, 0x62, 0x63,
        0x72, 0x07, 0xFF, 0xFF, 0xFF, 0x72, 0x63, 0x01, 0x04,
    };
    CHECK(adv_golden(RCNODE_ROLE_ANGLE, want, sizeof want));
}

TEST_CASE(the_angle_scan_response_keeps_its_bytes)
{
    static const uint8_t want[18] = {
        0x11, 0x09, 0x72, 0x63, 0x62, 0x65, 0x6E, 0x63, 0x68, 0x2D,
        0x61, 0x6E, 0x67, 0x2D, 0x33, 0x41, 0x31, 0x30,
    };
    CHECK(rsp_golden(RCNODE_ROLE_ANGLE, NULL, want, sizeof want));
}

TEST_CASE(the_length_write_keeps_its_bytes)
{
    static const uint8_t want[3] = {
        0x0E, 0x3C, 0x00,
    };
    const rcnode_ctl_t v = {.op = RCNODE_OP_LENGTH, .len_mm = 60u};
    CHECK(ctl_golden(&v, want, sizeof want));
}

TEST_CASE(an_angle_config_with_length_keeps_its_bytes)
{
    static const uint8_t want[32] = {
        0x32, 0x06, 0x0B, 0x00, 0x00, 0x00, 0x60, 0x00, 0x00, 0x00,
        0x00, 0x00, 0xFF, 0xFF, 0x52, 0x55, 0x44, 0x44, 0x45, 0x52,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0xF4, 0x01,
    };
    const rcnode_config_t v = {
        {RCNODE_T_CONFIG, 6u, 11u}, 0x60u, 0u, 0u, 0u, RCNODE_AGE_NONE,
        "RUDDER", true, 500u,
    };
    uint8_t got[RCNODE_PKT_MAX + 8u];
    CHECK_EQ(rcnode_enc_config(&v, got, sizeof got), sizeof want);
    CHECK(same_bytes(got, want, sizeof want));
    CHECK(decodes_back(want, sizeof want));
}

int main(void)
{
    RUN(the_uuids_keep_their_bytes);
    RUN(a_power_window_keeps_its_bytes);
    RUN(an_empty_power_window_keeps_its_bytes);
    RUN(the_accumulators_keep_their_bytes);
    RUN(the_run_extremes_keep_their_bytes);
    RUN(a_balance_report_keeps_its_bytes);
    RUN(a_c6_power_status_keeps_its_bytes);
    RUN(a_status_without_a_battery_keeps_its_bytes);
    RUN(the_c6_power_info_keeps_its_bytes);
    RUN(the_c6_balance_info_keeps_its_bytes);
    RUN(the_display_node_info_keeps_its_bytes);
    RUN(the_servo_node_info_keeps_its_bytes);
    RUN(a_power_config_keeps_its_bytes);
    RUN(a_balance_config_keeps_its_bytes);
    RUN(the_run_write_keeps_its_bytes);
    RUN(the_sleep_write_keeps_its_bytes);
    RUN(the_off_write_keeps_its_bytes);
    RUN(the_blades_write_keeps_its_bytes);
    RUN(the_rpm_write_keeps_its_bytes);
    RUN(the_language_write_keeps_its_bytes);
    RUN(the_shunt_write_keeps_its_bytes);
    RUN(the_config_write_keeps_its_bytes);
    RUN(the_name_write_keeps_its_bytes);
    RUN(the_ina228_write_keeps_its_bytes);
    RUN(the_range_write_keeps_its_bytes);
    RUN(the_front_write_and_its_packet_keep_their_bytes);
    RUN(the_role_write_keeps_its_bytes);
    RUN(the_power_advertising_keeps_its_bytes);
    RUN(the_balance_advertising_keeps_its_bytes);
    RUN(the_servo_advertising_keeps_its_bytes);
    RUN(the_power_scan_response_keeps_its_bytes);
    RUN(an_angle_frame_keeps_its_bytes);
    RUN(a_warming_angle_frame_keeps_its_bytes);
    RUN(the_angle_settings_writes_keep_their_bytes);
    RUN(the_calibrate_writes_keep_their_bytes);
    RUN(an_angle_settings_packet_keeps_its_bytes);
    RUN(the_ws185_angle_info_keeps_its_bytes);
    RUN(the_c6147_angle_info_keeps_its_bytes);
    RUN(the_ws169_angle_info_keeps_its_bytes);
    RUN(the_zero_write_keeps_its_bytes);
    RUN(the_angle_role_write_keeps_its_bytes);
    RUN(the_angle_advertising_keeps_its_bytes);
    RUN(the_angle_scan_response_keeps_its_bytes);
    RUN(the_balance_scan_response_keeps_its_bytes);
    RUN(the_servo_scan_response_keeps_its_bytes);
    RUN(a_named_scan_response_keeps_its_bytes);
    RUN(the_length_write_keeps_its_bytes);
    RUN(an_angle_config_with_length_keeps_its_bytes);
    return test_summary("rcnode_golden");
}
