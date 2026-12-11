/*
 * The servo node's packets (protocols/rcnode): RCNODE_T_SRV and
 * RCNODE_T_SRV_PW, the central's KEEPALIVE, STOP, ARM, SAFE, SRV_PWREP and
 * SRV_POWER writes, and which role takes them.
 *
 * The failures this is about: a field written at the wrong offset, a
 * panel or arm state past its last value taken, a KEEPALIVE with a flag
 * the node does not know taken as one without STOP, an ARM of 0 taken, a
 * servo write that reaches a power, balance or angle node, and a write of
 * those roles that reaches the servo node, a SRV_POWER with two targets or
 * none taken, and a rail packet's result, why or state past its last value
 * taken.  Expected bytes are written out
 * by hand from the layout table in rcnode.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "rcnode.h"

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

/** A frame with every field set: a linked, armed node on board 4. */
static rcnode_srv_t frame(void)
{
    rcnode_srv_t f;
    memset(&f, 0, sizeof f);
    f.hdr.seq = 0x2Au;
    f.hdr.t_node = 0x11223344u;
    f.panel = RCNODE_SRV_LINKED;
    f.arm = RCNODE_SRV_ARMED;
    f.flags = RCNODE_SF_BEAT | RCNODE_SF_IOMCU | RCNODE_SF_RAIL;
    f.board = 4u;
    f.minor = 47u;
    f.faults = 0x0102u;
    f.tripped = 0x1000u;
    f.fitted = 0x01FFu;
    f.port_on = 0x0005u;
    f.rail_mv = 6012u;
    f.vin_mv = 14950u;
    f.events = RCNODE_SEV_ARMED;
    return f;
}

TEST_CASE(a_servo_frame_has_its_bytes_and_comes_back)
{
    static const uint8_t want[RCNODE_SRV_LEN] = {
        0x50, 0x2A, 0x44, 0x33, 0x22, 0x11,  /* header */
        0x01,                                /* LINKED */
        0x03,                                /* ARMED */
        0x23, 0x00,                          /* BEAT | IOMCU | RAIL */
        0x04,                                /* board 4 */
        0x2F,                                /* minor 47 */
        0x02, 0x01,                          /* faults */
        0x00, 0x10,                          /* tripped */
        0xFF, 0x01,                          /* fitted */
        0x05, 0x00,                          /* port_on */
        0x7C, 0x17,                          /* 6012mV */
        0x66, 0x3A,                          /* 14950mV */
        0x20,                                /* ARMED event */
        0x00,
    };
    const rcnode_srv_t f = frame();
    uint8_t b[RCNODE_SRV_LEN];
    CHECK_EQ(rcnode_enc_srv(&f, b, sizeof b), RCNODE_SRV_LEN);
    CHECK(same_bytes(b, want, sizeof b));
    rcnode_pkt_t p;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
    CHECK_EQ(p.hdr.type, RCNODE_T_SRV);
    CHECK_EQ(p.u.srv.hdr.seq, 0x2Au);
    CHECK_EQ(p.u.srv.hdr.t_node, 0x11223344u);
    CHECK_EQ(p.u.srv.panel, RCNODE_SRV_LINKED);
    CHECK_EQ(p.u.srv.arm, RCNODE_SRV_ARMED);
    CHECK_EQ(p.u.srv.flags, f.flags);
    CHECK_EQ(p.u.srv.board, 4u);
    CHECK_EQ(p.u.srv.minor, 47u);
    CHECK_EQ(p.u.srv.faults, 0x0102u);
    CHECK_EQ(p.u.srv.tripped, 0x1000u);
    CHECK_EQ(p.u.srv.fitted, 0x01FFu);
    CHECK_EQ(p.u.srv.port_on, 0x0005u);
    CHECK_EQ(p.u.srv.rail_mv, 6012u);
    CHECK_EQ(p.u.srv.vin_mv, 14950u);
    CHECK_EQ(p.u.srv.events, RCNODE_SEV_ARMED);
}

TEST_CASE(the_frame_is_26_bytes_and_needs_an_mtu_of_29)
{
    CHECK_EQ(rcnode_len(RCNODE_T_SRV), 26u);
    CHECK(RCNODE_SRV_LEN <= RCNODE_PKT_MAX);
    CHECK(!rcnode_fits_mtu(28u, RCNODE_SRV_LEN));
    CHECK(rcnode_fits_mtu(29u, RCNODE_SRV_LEN));
    const rcnode_srv_t f = frame();
    uint8_t b[RCNODE_SRV_LEN];
    CHECK_EQ(rcnode_enc_srv(&f, b, sizeof b - 1u), 0u);
    CHECK_EQ(rcnode_enc_srv(NULL, b, sizeof b), 0u);
    CHECK_EQ(rcnode_enc_srv(&f, NULL, sizeof b), 0u);
    CHECK_EQ(rcnode_enc_srv(&f, b, sizeof b), RCNODE_SRV_LEN);
    rcnode_pkt_t p;
    CHECK_EQ(rcnode_decode(b, sizeof b - 1u, &p), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_decode(b, RCNODE_ANG_LEN, &p), RCNODE_ERR_LEN);
}

TEST_CASE(a_panel_or_arm_state_past_the_last_is_refused)
{
    rcnode_srv_t f = frame();
    uint8_t b[RCNODE_SRV_LEN];
    f.panel = RCNODE_SRV_STOPPED;
    f.arm = RCNODE_SRV_SAFE;
    CHECK_EQ(rcnode_enc_srv(&f, b, sizeof b), RCNODE_SRV_LEN);
    f.panel = RCNODE_SRV_STOPPED + 1u;
    CHECK_EQ(rcnode_enc_srv(&f, b, sizeof b), 0u);
    f.panel = RCNODE_SRV_LINKED;
    f.arm = RCNODE_SRV_ARM_ASK;
    CHECK_EQ(rcnode_enc_srv(&f, b, sizeof b), RCNODE_SRV_LEN);
    f.arm = RCNODE_SRV_ARM_ASK + 1u;
    CHECK_EQ(rcnode_enc_srv(&f, b, sizeof b), 0u);

    f = frame();
    CHECK_EQ(rcnode_enc_srv(&f, b, sizeof b), RCNODE_SRV_LEN);
    rcnode_pkt_t p;
    memset(&p, 0xA5, sizeof p);
    b[6] = 4u;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
    CHECK_EQ(p.hdr.type, 0xA5u);        /* left as it was */
    b[6] = 1u;
    b[7] = 4u;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);   /* ARM_ASK */
    b[7] = 5u;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
}

TEST_CASE(the_decoder_keeps_unknown_flags_and_ignores_byte_25)
{
    const rcnode_srv_t f = frame();
    uint8_t b[RCNODE_SRV_LEN];
    CHECK_EQ(rcnode_enc_srv(&f, b, sizeof b), RCNODE_SRV_LEN);
    b[9] = 0x80u;
    b[25] = 0xFFu;
    rcnode_pkt_t p;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
    CHECK_EQ(p.u.srv.flags, (uint16_t)(f.flags | 0x8000u));
}

TEST_CASE(keepalive_is_two_bytes_with_the_stop_flag_alone)
{
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_KA;
    uint8_t b[RCNODE_CTL_MAX];
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 2u);
    CHECK_EQ(b[0], 0x13u);
    CHECK_EQ(b[1], 0x00u);
    c.ka = RCNODE_KA_STOP;
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 2u);
    CHECK_EQ(b[1], 0x01u);
    rcnode_ctl_t d;
    CHECK_EQ(rcnode_dec_ctl(b, 2u, &d), RCNODE_OK);
    CHECK_EQ(d.op, RCNODE_OP_SRV_KA);
    CHECK_EQ(d.ka, RCNODE_KA_STOP);
    /* A flag the node does not know is no KEEPALIVE at all: neither one
     * with STOP nor one without. */
    c.ka = 0x02u;
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
    const uint8_t odd[2] = { RCNODE_OP_SRV_KA, 0x81u };
    CHECK_EQ(rcnode_dec_ctl(odd, sizeof odd, &d), RCNODE_ERR_RANGE);
    const uint8_t shrt[1] = { RCNODE_OP_SRV_KA };
    CHECK_EQ(rcnode_dec_ctl(shrt, sizeof shrt, &d), RCNODE_ERR_LEN);
}

TEST_CASE(stop_and_safe_are_one_byte_and_arm_three)
{
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    uint8_t b[RCNODE_CTL_MAX];
    c.op = RCNODE_OP_SRV_STOP;
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 1u);
    CHECK_EQ(b[0], 0x14u);
    c.op = RCNODE_OP_SRV_SAFE;
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 1u);
    CHECK_EQ(b[0], 0x16u);
    c.op = RCNODE_OP_SRV_ARM;
    c.arm = 0xFFFFu;
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 3u);
    CHECK_EQ(b[0], 0x15u);
    CHECK_EQ(b[1], 0xFFu);
    CHECK_EQ(b[2], 0xFFu);
    rcnode_ctl_t d;
    CHECK_EQ(rcnode_dec_ctl(b, 3u, &d), RCNODE_OK);
    CHECK_EQ(d.arm, 0xFFFFu);
    c.arm = 0u;
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
    const uint8_t zero[3] = { RCNODE_OP_SRV_ARM, 0u, 0u };
    CHECK_EQ(rcnode_dec_ctl(zero, sizeof zero, &d), RCNODE_ERR_RANGE);
    const uint8_t stop2[2] = { RCNODE_OP_SRV_STOP, 0u };
    CHECK_EQ(rcnode_dec_ctl(stop2, sizeof stop2, &d), RCNODE_ERR_LEN);
}

TEST_CASE(the_servo_role_takes_its_writes_and_lang_alone)
{
    static const uint8_t k_srv[] = {
        RCNODE_OP_SRV_KA, RCNODE_OP_SRV_STOP, RCNODE_OP_SRV_ARM,
        RCNODE_OP_SRV_SAFE, RCNODE_OP_SRV_PWREP, RCNODE_OP_SRV_POWER,
    };
    static const uint8_t k_roles[] = {
        RCNODE_ROLE_POWER, RCNODE_ROLE_BALANCE, RCNODE_ROLE_ANGLE,
    };
    for (size_t k = 0; k < sizeof k_srv; ++k) {
        CHECK(rcnode_ctl_for_role(RCNODE_ROLE_SERVO, k_srv[k]));
        for (size_t r = 0; r < sizeof k_roles; ++r) {
            CHECK(!rcnode_ctl_for_role(k_roles[r], k_srv[k]));
        }
    }
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_SERVO, RCNODE_OP_LANG));
    static const uint8_t k_not[] = {
        RCNODE_OP_RUN, RCNODE_OP_SLEEP, RCNODE_OP_OFF, RCNODE_OP_BLADES,
        RCNODE_OP_RPM, RCNODE_OP_SHUNT, RCNODE_OP_CONFIG, RCNODE_OP_NAME,
        RCNODE_OP_I228, RCNODE_OP_RANGE, RCNODE_OP_ROLE, RCNODE_OP_ZERO,
        RCNODE_OP_LENGTH,
    };
    for (size_t k = 0; k < sizeof k_not; ++k) {
        CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_SERVO, k_not[k]));
    }
    /* Role 3 stays out of ROLE's values: no image runs it beside another. */
    const uint8_t role3[2] = { RCNODE_OP_ROLE, RCNODE_ROLE_SERVO };
    rcnode_ctl_t d;
    CHECK_EQ(rcnode_dec_ctl(role3, sizeof role3, &d), RCNODE_ERR_RANGE);
}

/** A rail packet with every field set. */
static rcnode_srv_pw_t rail(void)
{
    rcnode_srv_pw_t r;
    memset(&r, 0, sizeof r);
    r.hdr.seq = 0x2Bu;
    r.hdr.t_node = 0x55667788u;
    r.seq_end = 9u;
    r.result = RCNODE_SPW_REFUSED;
    r.why = RCNODE_SPY_NO_PANEL;
    r.nack = 0u;
    r.what = RCNODE_SPT_RAIL;
    r.want = 0x0105u;
    r.bec = 0x0002u;
    r.set_mv = 5000u;
    r.state = 8u;
    r.reason = 24u;
    r.check = 0x0BFFu;
    r.ka_gap_ms = 63u;
    return r;
}

TEST_CASE(a_rail_packet_has_its_bytes_and_comes_back)
{
    static const uint8_t want[RCNODE_SRV_PW_LEN] = {
        0x51, 0x2B, 0x88, 0x77, 0x66, 0x55,  /* header */
        0x09,                                /* seq_end */
        0x01,                                /* REFUSED */
        0x01,                                /* NO_PANEL */
        0x00,                                /* nack */
        0x00, 0x80,                          /* the rail */
        0x05, 0x01,                          /* want */
        0x02, 0x00,                          /* bec */
        0x88, 0x13,                          /* 5000mV */
        0x08,                                /* RUN */
        0x18,                                /* PORT NOT FOUND */
        0xFF, 0x0B,                          /* check */
        0x3F, 0x00,                          /* 63ms */
    };
    const rcnode_srv_pw_t r = rail();
    uint8_t b[RCNODE_SRV_PW_LEN];
    CHECK_EQ(rcnode_enc_srv_pw(&r, b, sizeof b), RCNODE_SRV_PW_LEN);
    CHECK(same_bytes(b, want, sizeof b));
    rcnode_pkt_t p;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
    CHECK_EQ(p.hdr.type, RCNODE_T_SRV_PW);
    CHECK_EQ(p.u.srv_pw.hdr.seq, 0x2Bu);
    CHECK_EQ(p.u.srv_pw.hdr.t_node, 0x55667788u);
    CHECK_EQ(p.u.srv_pw.seq_end, 9u);
    CHECK_EQ(p.u.srv_pw.result, RCNODE_SPW_REFUSED);
    CHECK_EQ(p.u.srv_pw.why, RCNODE_SPY_NO_PANEL);
    CHECK_EQ(p.u.srv_pw.what, RCNODE_SPT_RAIL);
    CHECK_EQ(p.u.srv_pw.want, 0x0105u);
    CHECK_EQ(p.u.srv_pw.bec, 0x0002u);
    CHECK_EQ(p.u.srv_pw.set_mv, 5000u);
    CHECK_EQ(p.u.srv_pw.state, 8u);
    CHECK_EQ(p.u.srv_pw.reason, 24u);
    CHECK_EQ(p.u.srv_pw.check, 0x0BFFu);
    CHECK_EQ(p.u.srv_pw.ka_gap_ms, 63u);
}

TEST_CASE(the_rail_packet_is_24_bytes_and_refuses_states_past_fault)
{
    CHECK_EQ(rcnode_len(RCNODE_T_SRV_PW), 24u);
    CHECK(RCNODE_SRV_PW_LEN <= RCNODE_PKT_MAX);
    CHECK(!rcnode_fits_mtu(26u, RCNODE_SRV_PW_LEN));
    CHECK(rcnode_fits_mtu(27u, RCNODE_SRV_PW_LEN));
    rcnode_srv_pw_t r = rail();
    uint8_t b[RCNODE_SRV_PW_LEN];
    CHECK_EQ(rcnode_enc_srv_pw(&r, b, sizeof b - 1u), 0u);
    CHECK_EQ(rcnode_enc_srv_pw(NULL, b, sizeof b), 0u);
    CHECK_EQ(rcnode_enc_srv_pw(&r, NULL, sizeof b), 0u);
    r.state = RCNODE_SPS_NONE;
    CHECK_EQ(rcnode_enc_srv_pw(&r, b, sizeof b), RCNODE_SRV_PW_LEN);
    r.state = RCNODE_SPS_MAX + 1u;
    CHECK_EQ(rcnode_enc_srv_pw(&r, b, sizeof b), 0u);
    r = rail();
    r.result = RCNODE_SPW_ALL_OFF + 1u;
    CHECK_EQ(rcnode_enc_srv_pw(&r, b, sizeof b), 0u);
    r = rail();
    r.why = RCNODE_SPY_ON_BUSY;
    CHECK_EQ(rcnode_enc_srv_pw(&r, b, sizeof b), RCNODE_SRV_PW_LEN);
    r.why = RCNODE_SPY_ON_BUSY + 1u;
    CHECK_EQ(rcnode_enc_srv_pw(&r, b, sizeof b), 0u);
    r = rail();
    CHECK_EQ(rcnode_enc_srv_pw(&r, b, sizeof b), RCNODE_SRV_PW_LEN);
    rcnode_pkt_t p;
    memset(&p, 0xA5, sizeof p);
    b[18] = 11u;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
    CHECK_EQ(p.hdr.type, 0xA5u);        /* left as it was */
    b[18] = 0xFFu;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
    b[7] = 8u;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
    b[7] = 7u;
    b[8] = 7u;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);   /* ON_BUSY */
    b[8] = 8u;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
    CHECK_EQ(rcnode_decode(b, sizeof b - 1u, &p), RCNODE_ERR_LEN);
}

TEST_CASE(srv_power_is_four_bytes_with_one_target)
{
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_POWER;
    c.pw_on = 1u;
    c.pw_what = RCNODE_SPT_RAIL;
    uint8_t b[RCNODE_CTL_MAX];
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 4u);
    static const uint8_t want[4] = { 0x18, 0x01, 0x00, 0x80 };
    CHECK(same_bytes(b, want, 4u));
    rcnode_ctl_t d;
    CHECK_EQ(rcnode_dec_ctl(b, 4u, &d), RCNODE_OK);
    CHECK_EQ(d.op, RCNODE_OP_SRV_POWER);
    CHECK_EQ(d.pw_on, 1u);
    CHECK_EQ(d.pw_what, RCNODE_SPT_RAIL);
    for (unsigned k = 0; k < 9u; ++k) {
        c.pw_on = 0u;
        c.pw_what = (uint16_t)(1u << k);
        CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 4u);
        CHECK_EQ(rcnode_dec_ctl(b, 4u, &d), RCNODE_OK);
        CHECK_EQ(d.pw_what, (uint16_t)(1u << k));
    }
    /* Two targets, none, a bit outside the 9 ports, the rail with a port,
     * an ON byte of 2: refused at both ends. */
    static const uint16_t k_bad[] = { 0x0003u, 0x0000u, 0x0200u, 0x4000u,
                                      0x8001u, 0xFFFFu };
    for (size_t k = 0; k < sizeof k_bad / sizeof k_bad[0]; ++k) {
        c.pw_what = k_bad[k];
        CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
        const uint8_t raw[4] = { RCNODE_OP_SRV_POWER, 1u,
                                 (uint8_t)(k_bad[k] & 0xFFu), (uint8_t)(k_bad[k] >> 8) };
        CHECK_EQ(rcnode_dec_ctl(raw, sizeof raw, &d), RCNODE_ERR_RANGE);
    }
    c.pw_what = RCNODE_SPT_RAIL;
    c.pw_on = 2u;
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
    const uint8_t on2[4] = { RCNODE_OP_SRV_POWER, 2u, 0x00u, 0x80u };
    CHECK_EQ(rcnode_dec_ctl(on2, sizeof on2, &d), RCNODE_ERR_RANGE);
    const uint8_t shrt[3] = { RCNODE_OP_SRV_POWER, 1u, 0x00u };
    CHECK_EQ(rcnode_dec_ctl(shrt, sizeof shrt, &d), RCNODE_ERR_LEN);
    c.op = RCNODE_OP_SRV_PWREP;
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 1u);
    CHECK_EQ(b[0], 0x17u);
    const uint8_t rep2[2] = { RCNODE_OP_SRV_PWREP, 0u };
    CHECK_EQ(rcnode_dec_ctl(rep2, sizeof rep2, &d), RCNODE_ERR_LEN);
}

int main(void)
{
    RUN(a_rail_packet_has_its_bytes_and_comes_back);
    RUN(the_rail_packet_is_24_bytes_and_refuses_states_past_fault);
    RUN(srv_power_is_four_bytes_with_one_target);
    RUN(a_servo_frame_has_its_bytes_and_comes_back);
    RUN(the_frame_is_26_bytes_and_needs_an_mtu_of_29);
    RUN(a_panel_or_arm_state_past_the_last_is_refused);
    RUN(the_decoder_keeps_unknown_flags_and_ignores_byte_25);
    RUN(keepalive_is_two_bytes_with_the_stop_flag_alone);
    RUN(stop_and_safe_are_one_byte_and_arm_three);
    RUN(the_servo_role_takes_its_writes_and_lang_alone);
    return test_summary("rcnode_srv");
}
