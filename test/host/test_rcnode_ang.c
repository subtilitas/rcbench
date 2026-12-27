/**
 * @file
 * @brief The angle node's packets (protocols/rcnode): RCNODE_T_ANG, the ZERO
 *         write, the ANGLE role's writes, its advertising and the 1.85 board.
 *
 * The failures this is about: an angle written at the wrong offset or
 * with the wrong sign, an angle at either end of -180.00° to 179.99° that
 * does not come back as written, a frame out of range taken, a quality
 * step that the panel reads at another scale than the node's maths
 * (shared/bench/hinge.h) wrote, a ZERO write that reaches a power or
 * balance node, and a role write for ANGLE refused.  Expected bytes are
 * written out by hand from the layout table in rcnode.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "hinge.h"
#include "rcnode.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

/** Whether @p n bytes of @p got equal @p want; prints the first difference. */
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

/** A frame inside every range: 12.34° about X, -5.67° about Y. */
static rcnode_ang_t frame(void)
{
    rcnode_ang_t a;
    memset(&a, 0, sizeof a);
    a.hdr.seq = 0x2Au;
    a.hdr.t_node = 0x11223344u;
    a.ang_x = 1234;
    a.ang_y = -567;
    a.qx = 9876u;
    a.qy = 10000u;
    a.flags = RCNODE_ANF_NO_YAW | RCNODE_ANF_ZEROED;
    a.n = 5u;
    a.temp = -12;
    return a;
}

TEST_CASE(an_angle_frame_has_its_bytes_and_comes_back)
{
    static const uint8_t want[RCNODE_ANG_LEN] = {
        0x40, 0x2A, 0x44, 0x33, 0x22, 0x11,  /* header */
        0xD2, 0x04,                          /* 1234 */
        0xC9, 0xFD,                          /* -567 */
        0x94, 0x26,                          /* 9876 */
        0x10, 0x27,                          /* 10000 */
        0x21, 0x00,                          /* NO_YAW | ZEROED */
        0x05,                                /* n */
        0xF4,                                /* -12°C */
        0x00, 0x00,
    };
    const rcnode_ang_t a = frame();
    uint8_t b[RCNODE_ANG_LEN + 4u];
    CHECK_EQ(rcnode_enc_ang(&a, b, sizeof b), (size_t)RCNODE_ANG_LEN);
    CHECK(same_bytes(b, want, RCNODE_ANG_LEN));
    rcnode_pkt_t p;
    CHECK_EQ(rcnode_decode(want, sizeof want, &p), RCNODE_OK);
    CHECK_EQ(p.hdr.type, RCNODE_T_ANG);
    CHECK_EQ(p.u.ang.hdr.seq, 0x2Au);
    CHECK_EQ(p.u.ang.hdr.t_node, 0x11223344u);
    CHECK_EQ(p.u.ang.ang_x, 1234);
    CHECK_EQ(p.u.ang.ang_y, -567);
    CHECK_EQ(p.u.ang.qx, 9876u);
    CHECK_EQ(p.u.ang.qy, 10000u);
    CHECK_EQ(p.u.ang.flags, RCNODE_ANF_NO_YAW | RCNODE_ANF_ZEROED);
    CHECK_EQ(p.u.ang.n, 5u);
    CHECK_EQ(p.u.ang.temp, -12);
}

TEST_CASE(the_frame_is_20_bytes_and_fits_the_default_mtu)
{
    CHECK_EQ(rcnode_len(RCNODE_T_ANG), (size_t)RCNODE_ANG_LEN);
    CHECK_EQ(RCNODE_ANG_LEN, 20u);
    CHECK(rcnode_fits_mtu(23u, RCNODE_ANG_LEN));
    CHECK(RCNODE_ANG_LEN <= RCNODE_PKT_MAX);
    CHECK_EQ(RCNODE_ANG_MS, 20u);
    uint8_t b[RCNODE_ANG_LEN + 1u];
    const rcnode_ang_t a = frame();
    CHECK_EQ(rcnode_enc_ang(&a, b, RCNODE_ANG_LEN - 1u), 0u);
    CHECK_EQ(rcnode_enc_ang(&a, b, sizeof b), (size_t)RCNODE_ANG_LEN);
    rcnode_pkt_t p;
    CHECK_EQ(rcnode_decode(b, RCNODE_ANG_LEN - 1u, &p), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_decode(b, RCNODE_ANG_LEN + 1u, &p), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_enc_ang(NULL, b, sizeof b), 0u);
    CHECK_EQ(rcnode_enc_ang(&a, NULL, sizeof b), 0u);
}

TEST_CASE(angles_take_minus_180_00_to_179_99_and_refuse_past)
{
    rcnode_ang_t a = frame();
    uint8_t b[RCNODE_ANG_LEN];
    rcnode_pkt_t p;
    a.ang_x = RCNODE_ANG_CDEG_MIN;
    a.ang_y = RCNODE_ANG_CDEG_MAX;
    CHECK_EQ(rcnode_enc_ang(&a, b, sizeof b), (size_t)RCNODE_ANG_LEN);
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
    CHECK_EQ(p.u.ang.ang_x, -18000);
    CHECK_EQ(p.u.ang.ang_y, 17999);
    a.ang_x = -18001;
    CHECK_EQ(rcnode_enc_ang(&a, b, sizeof b), 0u);
    a.ang_x = 0;
    a.ang_y = 18000;
    CHECK_EQ(rcnode_enc_ang(&a, b, sizeof b), 0u);
    /* The same values arriving on the wire are refused. */
    a.ang_y = 0;
    CHECK_EQ(rcnode_enc_ang(&a, b, sizeof b), (size_t)RCNODE_ANG_LEN);
    b[8] = 0x50;                        /* 18000 = 0x4650 about Y */
    b[9] = 0x46;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
    b[8] = 0x00;
    b[9] = 0x00;
    b[6] = 0xAF;                        /* -18001 = 0xB9AF about X */
    b[7] = 0xB9;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
}

TEST_CASE(a_frame_holds_1_to_32_samples)
{
    rcnode_ang_t a = frame();
    uint8_t b[RCNODE_ANG_LEN];
    rcnode_pkt_t p;
    a.n = 1u;
    CHECK_EQ(rcnode_enc_ang(&a, b, sizeof b), (size_t)RCNODE_ANG_LEN);
    a.n = RCNODE_ANG_N_MAX;
    CHECK_EQ(rcnode_enc_ang(&a, b, sizeof b), (size_t)RCNODE_ANG_LEN);
    a.n = 0u;
    CHECK_EQ(rcnode_enc_ang(&a, b, sizeof b), 0u);
    a.n = RCNODE_ANG_N_MAX + 1u;
    CHECK_EQ(rcnode_enc_ang(&a, b, sizeof b), 0u);
    a.n = 5u;
    CHECK_EQ(rcnode_enc_ang(&a, b, sizeof b), (size_t)RCNODE_ANG_LEN);
    b[16] = 0u;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
    b[16] = (uint8_t)(RCNODE_ANG_N_MAX + 1u);
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
}

TEST_CASE(the_decoder_keeps_unknown_flags_and_ignores_byte_19)
{
    rcnode_ang_t a = frame();
    a.flags = 0xFFFFu;
    a.temp = 127;
    uint8_t b[RCNODE_ANG_LEN];
    CHECK_EQ(rcnode_enc_ang(&a, b, sizeof b), (size_t)RCNODE_ANG_LEN);
    b[18] = 0xA5u;   /* the rate: -9.1°C/min */
    b[19] = 0x5Au;
    rcnode_pkt_t p;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
    CHECK_EQ(p.u.ang.flags, 0xFFFFu);
    CHECK_EQ(p.u.ang.temp, 127);
    CHECK_EQ(p.u.ang.warm, -91);
    a.temp = -128;
    CHECK_EQ(rcnode_enc_ang(&a, b, sizeof b), (size_t)RCNODE_ANG_LEN);
    CHECK_EQ(b[17], 0x80u);
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
    CHECK_EQ(p.u.ang.temp, -128);
}

TEST_CASE(the_hinge_maths_steps_come_back_at_the_panels_scale)
{
    /* The node fills the fields with hinge_cdeg() and hinge_q_steps(); the
     * panel reads them with rcnode_ang_deg() and rcnode_ang_g().  Half a
     * step is the most the two may differ. */
    static const float k_deg[] = { -180.0f, -179.995f, -45.0f, -12.34f,
                                   -0.004f, 0.0f, 0.006f, 30.0f, 179.99f };
    for (size_t k = 0; k < sizeof k_deg / sizeof k_deg[0]; ++k) {
        rcnode_ang_t a = frame();
        a.ang_x = hinge_cdeg(k_deg[k]);
        a.ang_y = hinge_cdeg(-k_deg[k]);
        uint8_t b[RCNODE_ANG_LEN];
        rcnode_pkt_t p;
        CHECK_EQ(rcnode_enc_ang(&a, b, sizeof b), (size_t)RCNODE_ANG_LEN);
        CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
        const float back = rcnode_ang_deg(p.u.ang.ang_x);
        CHECK(fabsf(hinge_rel_deg(back, k_deg[k])) <= 0.0051f);
    }
    /* 180° wraps to -180.00°, which the frame takes. */
    CHECK_EQ(hinge_cdeg(180.0f), RCNODE_ANG_CDEG_MIN);
    static const float k_g[] = { 0.0f, 0.4999f, 0.5f, 0.87f, 1.0f, 2.0f,
                                 6.5535f };
    for (size_t k = 0; k < sizeof k_g / sizeof k_g[0]; ++k) {
        const uint16_t q = hinge_q_steps(k_g[k]);
        CHECK(fabsf(rcnode_ang_g(q) - k_g[k]) <= 0.00005f);
    }
    CHECK_EQ(hinge_q_steps(1.0f), 10000u);
    CHECK(fabsf(rcnode_ang_deg(-18000) + 180.0f) < 1e-4f);
    CHECK(fabsf(rcnode_ang_g(65535u) - 6.5535f) < 1e-4f);
}

TEST_CASE(zero_is_one_byte_and_reaches_the_angle_role_only)
{
    uint8_t b[RCNODE_CTL_MAX];
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_ZERO;
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 1u);
    CHECK_EQ(b[0], 0x0Du);
    rcnode_ctl_t d;
    CHECK_EQ(rcnode_dec_ctl(b, 1u, &d), RCNODE_OK);
    CHECK_EQ(d.op, RCNODE_OP_ZERO);
    const uint8_t two[2] = { RCNODE_OP_ZERO, 0u };
    CHECK_EQ(rcnode_dec_ctl(two, sizeof two, &d), RCNODE_ERR_LEN);
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, RCNODE_OP_ZERO));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_POWER, RCNODE_OP_ZERO));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_BALANCE, RCNODE_OP_ZERO));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_SERVO, RCNODE_OP_ZERO));
    /* A node built before ZERO knows operations up to ROLE: it refuses
     * ZERO by its operation (ATT error 0x13). */
    CHECK(RCNODE_OP_ZERO > RCNODE_OP_ROLE);
}

TEST_CASE(the_angle_role_takes_its_writes_and_not_the_others)
{
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, RCNODE_OP_RUN));
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, RCNODE_OP_OFF));
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, RCNODE_OP_CONFIG));
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, RCNODE_OP_NAME));
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, RCNODE_OP_ROLE));
    /* No deep sleep: the latch is the angle node's off state. */
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, RCNODE_OP_SLEEP));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, RCNODE_OP_BLADES));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, RCNODE_OP_RPM));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, RCNODE_OP_LANG));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, RCNODE_OP_SHUNT));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, RCNODE_OP_I228));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, RCNODE_OP_RANGE));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, 0x7Fu));
}

TEST_CASE(the_role_write_takes_angle_and_still_refuses_servo)
{
    uint8_t b[RCNODE_CTL_MAX];
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_ROLE;
    c.role = RCNODE_ROLE_ANGLE;
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 2u);
    CHECK_EQ(b[1], 4u);
    rcnode_ctl_t d;
    CHECK_EQ(rcnode_dec_ctl(b, 2u, &d), RCNODE_OK);
    CHECK_EQ(d.role, RCNODE_ROLE_ANGLE);
    const uint8_t srv[2] = { RCNODE_OP_ROLE, RCNODE_ROLE_SERVO };
    const uint8_t five[2] = { RCNODE_OP_ROLE, 5u };
    CHECK_EQ(rcnode_dec_ctl(srv, sizeof srv, &d), RCNODE_ERR_RANGE);
    CHECK_EQ(rcnode_dec_ctl(five, sizeof five, &d), RCNODE_ERR_RANGE);
}

TEST_CASE(the_angle_node_advertises_role_4_as_rcbench_ang)
{
    static const uint8_t addr[6] = { 0x10, 0x3A, 0x5C, 0x7E, 0x90, 0xC4 };
    char name[RCNODE_NAME_MAX];
    CHECK(rcnode_name(RCNODE_ROLE_ANGLE, addr, name));
    CHECK_STR_EQ(name, "rcbench-ang-3A10");
    uint8_t ad[RCNODE_ADV_LEN];
    CHECK_EQ(rcnode_adv_build(RCNODE_ROLE_ANGLE, addr, ad, sizeof ad),
             (size_t)RCNODE_ADV_LEN);
    CHECK_EQ(ad[28], RCNODE_ROLE_ANGLE);
    uint8_t rsp[RCNODE_RSP_LEN];
    CHECK_EQ(rcnode_rsp_build(RCNODE_ROLE_ANGLE, addr, rsp, sizeof rsp),
             (size_t)RCNODE_RSP_LEN);
    CHECK(memcmp(rsp + 2, "rcbench-ang-3A10", 16) == 0);
}

/* The panel's scan for angle nodes lists them by the manufacturer data,
 * and a node's own name keyboard knows "rcbench-ang-" as no own name. */
TEST_CASE(the_panels_scan_reads_role_4_from_the_advertising)
{
    static const uint8_t addr[6] = { 0x10, 0x3A, 0x5C, 0x7E, 0x90, 0xC4 };
    uint8_t ad[RCNODE_ADV_LEN];
    CHECK_EQ(rcnode_adv_build(RCNODE_ROLE_ANGLE, addr, ad, sizeof ad),
             (size_t)RCNODE_ADV_LEN);
    uint8_t role = 0u;
    CHECK(rcnode_adv_match(ad, sizeof ad, &role));
    CHECK_EQ(role, RCNODE_ROLE_ANGLE);
    CHECK_EQ(rcnode_adv_maker_role(ad, sizeof ad), RCNODE_ROLE_ANGLE);
    uint8_t rsp[RCNODE_RSP_LEN];
    CHECK_EQ(rcnode_rsp_build(RCNODE_ROLE_ANGLE, addr, rsp, sizeof rsp),
             (size_t)RCNODE_RSP_LEN);
    role = 0u;
    CHECK(rcnode_adv_match(rsp, sizeof rsp, &role));
    CHECK_EQ(role, RCNODE_ROLE_ANGLE);
    CHECK_EQ(rcnode_adv_maker_role(rsp, sizeof rsp), 0u);
    CHECK_EQ(rcnode_name_role("rcbench-ang-3A10"), RCNODE_ROLE_ANGLE);
    CHECK_EQ(rcnode_name_role("rcbench-an"), 0u);
}

TEST_CASE(the_185_board_is_board_3_in_info)
{
    rcnode_info_t i;
    memset(&i, 0, sizeof i);
    i.proto = RCNODE_PROTO;
    i.role = RCNODE_ROLE_ANGLE;
    i.board = RCNODE_BOARD_WS185;
    uint8_t b[RCNODE_INFO_LEN];
    CHECK_EQ(rcnode_enc_info(&i, b, sizeof b), (size_t)RCNODE_INFO_LEN);
    CHECK_EQ(b[7], 4u);
    CHECK_EQ(b[8], 3u);
    rcnode_pkt_t p;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
    CHECK_EQ(p.u.info.board, RCNODE_BOARD_WS185);
    CHECK_EQ(p.u.info.role, RCNODE_ROLE_ANGLE);
}

TEST_CASE(length_is_three_bytes_0_or_10_to_500mm_for_the_angle_role_only)
{
    uint8_t b[RCNODE_CTL_MAX];
    rcnode_ctl_t c;
    rcnode_ctl_t d;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_LENGTH;
    c.len_mm = 260u;
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 3u);
    CHECK_EQ(b[0], 0x0Eu);
    CHECK_EQ(b[1], 0x04u);   /* 260 = 0x0104, little-endian */
    CHECK_EQ(b[2], 0x01u);
    CHECK_EQ(rcnode_dec_ctl(b, 3u, &d), RCNODE_OK);
    CHECK_EQ(d.op, RCNODE_OP_LENGTH);
    CHECK_EQ(d.len_mm, 260u);
    /* 0 is no LENGTH; 10 to 500mm are taken, 1 to 9 and above 500 not. */
    static const uint16_t k_ok[] = { 0u, 10u, 60u, 500u };
    static const uint16_t k_bad[] = { 1u, 9u, 501u, 0xFFFFu };
    for (size_t k = 0; k < sizeof k_ok / sizeof k_ok[0]; ++k) {
        c.len_mm = k_ok[k];
        CHECK(rcnode_len_ok(k_ok[k]));
        CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 3u);
        CHECK_EQ(rcnode_dec_ctl(b, 3u, &d), RCNODE_OK);
        CHECK_EQ(d.len_mm, k_ok[k]);
    }
    for (size_t k = 0; k < sizeof k_bad / sizeof k_bad[0]; ++k) {
        c.len_mm = k_bad[k];
        CHECK(!rcnode_len_ok(k_bad[k]));
        CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
        b[0] = RCNODE_OP_LENGTH;
        b[1] = (uint8_t)(k_bad[k] & 0xFFu);
        b[2] = (uint8_t)(k_bad[k] >> 8);
        CHECK_EQ(rcnode_dec_ctl(b, 3u, &d), RCNODE_ERR_RANGE);
    }
    CHECK_EQ(rcnode_dec_ctl(b, 2u, &d), RCNODE_ERR_LEN);
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, RCNODE_OP_LENGTH));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_POWER, RCNODE_OP_LENGTH));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_BALANCE, RCNODE_OP_LENGTH));
    /* A node built before LENGTH knows operations up to ZERO: it refuses
     * LENGTH by its operation (ATT error 0x13). */
    CHECK(RCNODE_OP_LENGTH > RCNODE_OP_ZERO);
}

/** An angle node's CONFIG: no shunt, the angle image's kind, a name. */
static void angle_config(rcnode_config_t *c)
{
    memset(c, 0, sizeof *c);
    c->hdr.seq = 3u;
    c->hdr.t_node = 0x01020304u;
    c->flags = (uint8_t)(6u << RCNODE_CF_KIND_SHIFT);
    c->shunt_age_s = RCNODE_AGE_NONE;
    strcpy(c->name, "AIL L");
}

TEST_CASE(config_with_length_is_32_bytes_and_comes_back)
{
    rcnode_config_t c;
    angle_config(&c);
    c.has_len = true;
    c.len_mm = 75u;
    uint8_t b[RCNODE_CONFIG_LEN2 + 2u];
    CHECK_EQ(rcnode_enc_config(&c, b, sizeof b), RCNODE_CONFIG_LEN2);
    CHECK_EQ(RCNODE_CONFIG_LEN2, 32u);
    CHECK(RCNODE_PKT_MAX >= RCNODE_CONFIG_LEN2);
    const uint8_t want[RCNODE_CONFIG_LEN2] = {
        0x32, 3, 0x04, 0x03, 0x02, 0x01, 0x60, 0x00, 0x00, 0x00, 0x00, 0x00,
        0xFF, 0xFF, 'A', 'I', 'L', ' ', 'L', 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 75, 0,
    };
    CHECK(same_bytes(b, want, sizeof want));
    rcnode_pkt_t p;
    CHECK_EQ(rcnode_decode(b, RCNODE_CONFIG_LEN2, &p), RCNODE_OK);
    CHECK(p.u.config.has_len);
    CHECK_EQ(p.u.config.len_mm, 75u);
    CHECK_STR_EQ(p.u.config.name, "AIL L");
    /* 0 is a LENGTH too: none set on the node. */
    c.len_mm = 0u;
    CHECK_EQ(rcnode_enc_config(&c, b, sizeof b), RCNODE_CONFIG_LEN2);
    CHECK_EQ(rcnode_decode(b, RCNODE_CONFIG_LEN2, &p), RCNODE_OK);
    CHECK(p.u.config.has_len);
    CHECK_EQ(p.u.config.len_mm, 0u);
    /* Out of the rule: not encoded, not decoded. */
    c.len_mm = 9u;
    CHECK_EQ(rcnode_enc_config(&c, b, sizeof b), 0u);
    c.len_mm = 75u;
    CHECK_EQ(rcnode_enc_config(&c, b, RCNODE_CONFIG_LEN2 - 1u), 0u);
    CHECK_EQ(rcnode_enc_config(&c, b, sizeof b), RCNODE_CONFIG_LEN2);
    b[30] = 0xF5u;  /* 501mm */
    b[31] = 0x01u;
    CHECK_EQ(rcnode_decode(b, RCNODE_CONFIG_LEN2, &p), RCNODE_ERR_RANGE);
    CHECK_EQ(rcnode_decode(b, RCNODE_CONFIG_LEN2 - 1u, &p), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_decode(b, RCNODE_CONFIG_LEN2 + 1u, &p), RCNODE_ERR_LEN);
}

TEST_CASE(an_old_peer_sees_the_30_byte_config_it_knows)
{
    /* Without LENGTH the CONFIG keeps its 30 bytes: a panel built before
     * LENGTH, which never writes it, gets the packet it decodes. */
    rcnode_config_t c;
    angle_config(&c);
    uint8_t a[RCNODE_CONFIG_LEN2];
    uint8_t b[RCNODE_CONFIG_LEN2];
    CHECK_EQ(rcnode_enc_config(&c, a, sizeof a), RCNODE_CONFIG_LEN);
    c.has_len = true;
    c.len_mm = 120u;
    CHECK_EQ(rcnode_enc_config(&c, b, sizeof b), RCNODE_CONFIG_LEN2);
    CHECK(same_bytes(a, b, RCNODE_CONFIG_LEN));
    /* A node built before LENGTH sends 30 bytes: no LENGTH known. */
    rcnode_pkt_t p;
    memset(&p, 0xA5, sizeof p);
    CHECK_EQ(rcnode_decode(a, RCNODE_CONFIG_LEN, &p), RCNODE_OK);
    CHECK(!p.u.config.has_len);
    CHECK_EQ(p.u.config.len_mm, 0u);
    CHECK_EQ(rcnode_len(RCNODE_T_CONFIG), RCNODE_CONFIG_LEN);
}

TEST_CASE(the_unbind_flag_is_a_status_bit_of_its_own)
{
    static const uint16_t k_others[] = {
        RCNODE_ST_BAT_LOW, RCNODE_ST_BAT_NONE, RCNODE_ST_SENSOR,
        RCNODE_ST_PACK, RCNODE_ST_STAY, RCNODE_ST_SUBSCRIBED,
        RCNODE_ST_BAT_ERR,
    };
    for (size_t k = 0; k < sizeof k_others / sizeof k_others[0]; ++k) {
        CHECK_EQ(k_others[k] & RCNODE_ST_UNBIND, 0u);
    }
    CHECK_EQ(RCNODE_ST_UNBIND, 0x0080u);
    rcnode_status_t s;
    memset(&s, 0, sizeof s);
    s.flags = RCNODE_ST_UNBIND;
    uint8_t b[RCNODE_STATUS_LEN];
    CHECK_EQ(rcnode_enc_status(&s, b, sizeof b), RCNODE_STATUS_LEN);
    rcnode_pkt_t p;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
    CHECK_EQ(p.u.status.flags, RCNODE_ST_UNBIND);
}

TEST_CASE(the_angle_settings_writes_refuse_values_out_of_range)
{
    uint8_t b[4];
    rcnode_ctl_t c;
    rcnode_ctl_t v;
    memset(&v, 0, sizeof v);
    v.op = RCNODE_OP_AXIS;
    v.axis = 2u;
    CHECK_EQ(rcnode_enc_ctl(&v, b, sizeof b), 0u);
    const uint8_t axis2[2] = { RCNODE_OP_AXIS, 2u };
    CHECK_EQ(rcnode_dec_ctl(axis2, 2u, &c), RCNODE_ERR_RANGE);
    static const uint8_t k_arc[] = { 10u, 20u, 30u, 45u, 60u, 90u };
    for (unsigned d = 0u; d < 256u; ++d) {
        bool want = false;
        for (size_t i = 0u; i < sizeof k_arc; ++i) {
            want = want || k_arc[i] == d;
        }
        CHECK_EQ(rcnode_arc_ok((uint8_t)d), want);
        const uint8_t w[2] = { RCNODE_OP_ARC, (uint8_t)d };
        CHECK_EQ(rcnode_dec_ctl(w, 2u, &c),
                 want ? RCNODE_OK : RCNODE_ERR_RANGE);
    }
    const uint8_t len9[3] = { RCNODE_OP_OWNLEN, 9u, 0u };
    const uint8_t len501[3] = { RCNODE_OP_OWNLEN, 0xF5u, 0x01u };
    const uint8_t len0[3] = { RCNODE_OP_OWNLEN, 0u, 0u };
    const uint8_t len500[3] = { RCNODE_OP_OWNLEN, 0xF4u, 0x01u };
    CHECK_EQ(rcnode_dec_ctl(len9, 3u, &c), RCNODE_ERR_RANGE);
    CHECK_EQ(rcnode_dec_ctl(len501, 3u, &c), RCNODE_ERR_RANGE);
    CHECK_EQ(rcnode_dec_ctl(len0, 3u, &c), RCNODE_OK);
    CHECK_EQ(rcnode_dec_ctl(len500, 3u, &c), RCNODE_OK);
    CHECK_EQ(c.len_mm, 500u);
    /* CAL: a command past CANCEL, a face past 5, an argument without FACE,
     * and a wrong length. */
    const uint8_t cal5[3] = { RCNODE_OP_CAL, 5u, 0u };
    const uint8_t face6[3] = { RCNODE_OP_CAL, RCNODE_CAL_FACE, 6u };
    const uint8_t arg1[3] = { RCNODE_OP_CAL, RCNODE_CAL_START, 1u };
    const uint8_t short2[2] = { RCNODE_OP_CAL, RCNODE_CAL_START };
    CHECK_EQ(rcnode_dec_ctl(cal5, 3u, &c), RCNODE_ERR_RANGE);
    CHECK_EQ(rcnode_dec_ctl(face6, 3u, &c), RCNODE_ERR_RANGE);
    CHECK_EQ(rcnode_dec_ctl(arg1, 3u, &c), RCNODE_ERR_RANGE);
    CHECK_EQ(rcnode_dec_ctl(short2, 2u, &c), RCNODE_ERR_LEN);
    const uint8_t face5[3] = { RCNODE_OP_CAL, RCNODE_CAL_FACE, 5u };
    CHECK_EQ(rcnode_dec_ctl(face5, 3u, &c), RCNODE_OK);
    CHECK_EQ(c.cal_cmd, RCNODE_CAL_FACE);
    CHECK_EQ(c.cal_face, 5u);
}

TEST_CASE(only_the_angle_role_takes_the_settings_and_calibrate)
{
    static const uint8_t k_ops[] = { RCNODE_OP_AXIS, RCNODE_OP_ARC,
                                     RCNODE_OP_OWNLEN, RCNODE_OP_CAL };
    for (size_t i = 0u; i < sizeof k_ops; ++i) {
        CHECK(rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, k_ops[i]));
        CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_POWER, k_ops[i]));
        CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_BALANCE, k_ops[i]));
    }
}

TEST_CASE(the_settings_packet_refuses_what_the_node_never_sends)
{
    rcnode_ang_set_t a;
    memset(&a, 0, sizeof a);
    a.arc_deg = 45u;
    a.face = 0xFFu;
    a.bad = 0xFFu;
    uint8_t b[RCNODE_ANG_SET_LEN];
    CHECK_EQ(rcnode_enc_ang_set(&a, b, sizeof b), (size_t)RCNODE_ANG_SET_LEN);
    CHECK_EQ(rcnode_len(RCNODE_T_ANG_SET), (size_t)RCNODE_ANG_SET_LEN);
    CHECK_EQ(rcnode_enc_ang_set(&a, b, sizeof b - 1u), 0u);
    rcnode_pkt_t p;
    CHECK_EQ(rcnode_decode(b, sizeof b - 1u, &p), RCNODE_ERR_LEN);
    b[23] = 0x5Au;   /* ignored */
    b[31] = 0xA5u;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
    rcnode_ang_set_t bad = a;
    bad.axis = 2u;
    CHECK_EQ(rcnode_enc_ang_set(&bad, b, sizeof b), 0u);
    bad = a;
    bad.arc_deg = 40u;
    CHECK_EQ(rcnode_enc_ang_set(&bad, b, sizeof b), 0u);
    bad = a;
    bad.state = RCNODE_ACS_REFUSED + 1u;
    CHECK_EQ(rcnode_enc_ang_set(&bad, b, sizeof b), 0u);
    bad = a;
    bad.face = 6u;
    CHECK_EQ(rcnode_enc_ang_set(&bad, b, sizeof b), 0u);
    bad = a;
    bad.held_ms = 2001u;
    CHECK_EQ(rcnode_enc_ang_set(&bad, b, sizeof b), 0u);
    bad = a;
    bad.len_mm = 9u;
    CHECK_EQ(rcnode_enc_ang_set(&bad, b, sizeof b), 0u);
    CHECK_EQ(rcnode_enc_ang_set(NULL, b, sizeof b), 0u);
    /* Bytes the encoder refuses do not decode. */
    CHECK_EQ(rcnode_enc_ang_set(&a, b, sizeof b), (size_t)RCNODE_ANG_SET_LEN);
    b[11] = 6u;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
}

int main(void)
{
    RUN(an_angle_frame_has_its_bytes_and_comes_back);
    RUN(the_frame_is_20_bytes_and_fits_the_default_mtu);
    RUN(angles_take_minus_180_00_to_179_99_and_refuse_past);
    RUN(a_frame_holds_1_to_32_samples);
    RUN(the_decoder_keeps_unknown_flags_and_ignores_byte_19);
    RUN(the_angle_settings_writes_refuse_values_out_of_range);
    RUN(only_the_angle_role_takes_the_settings_and_calibrate);
    RUN(the_settings_packet_refuses_what_the_node_never_sends);
    RUN(the_hinge_maths_steps_come_back_at_the_panels_scale);
    RUN(zero_is_one_byte_and_reaches_the_angle_role_only);
    RUN(the_angle_role_takes_its_writes_and_not_the_others);
    RUN(the_role_write_takes_angle_and_still_refuses_servo);
    RUN(the_angle_node_advertises_role_4_as_rcbench_ang);
    RUN(the_panels_scan_reads_role_4_from_the_advertising);
    RUN(the_185_board_is_board_3_in_info);
    RUN(length_is_three_bytes_0_or_10_to_500mm_for_the_angle_role_only);
    RUN(config_with_length_is_32_bytes_and_comes_back);
    RUN(an_old_peer_sees_the_30_byte_config_it_knows);
    RUN(the_unbind_flag_is_a_status_bit_of_its_own);
    return test_summary("rcnode_ang");
}
