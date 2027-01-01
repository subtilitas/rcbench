/**
 * @file
 * @brief The servo node's packets (protocols/rcnode): RCNODE_T_SRV and
 *         RCNODE_T_SRV_PW, the central's KEEPALIVE, STOP, ARM, SAFE, SRV_PWREP
 *         and SRV_POWER writes, and which role takes them.
 *
 * The failures this is about: a field written at the wrong offset, a
 * panel or arm state past its last value taken, a KEEPALIVE with a flag
 * the node does not know taken as one without STOP, an ARM of 0 taken, a
 * servo write that reaches a power, balance or angle node, and a write of
 * those roles that reaches the servo node, a SRV_POWER with two targets or
 * none taken, a rail packet's result, why or state past its last value
 * taken, a channel window with a mask bit past S9 or a source past BENCH
 * taken, and a channel write out of its range taken (a set point outside
 * 800 to 8400mV, a SOURCE of no channel, a command over 1000).  Expected bytes are written out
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

/* sup_off and unread ride in bits 14 and 15 of bytes 18 and 19 alone; the
 * other bits above port 8 go out as 0 and are dropped on the way in. */
TEST_CASE(the_off_and_unread_bits_ride_above_port_on)
{
    rcnode_srv_t f = frame();
    uint8_t clear[RCNODE_SRV_LEN];
    uint8_t set[RCNODE_SRV_LEN];
    rcnode_pkt_t p;
    f.board = 3u;
    CHECK_EQ(rcnode_enc_srv(&f, clear, sizeof clear), RCNODE_SRV_LEN);
    CHECK_EQ(rcnode_decode(clear, sizeof clear, &p), RCNODE_OK);
    CHECK(!p.u.srv.sup_off);            /* as an older node sends it */
    f.sup_off = true;
    CHECK_EQ(rcnode_enc_srv(&f, set, sizeof set), RCNODE_SRV_LEN);
    CHECK_EQ(set[19], 0x40u);
    CHECK_EQ(rcnode_decode(set, sizeof set, &p), RCNODE_OK);
    CHECK(p.u.srv.sup_off);
    CHECK_EQ(p.u.srv.port_on, 0x0005u);
    set[19] = clear[19];
    CHECK(same_bytes(set, clear, sizeof set));
    f.sup_off = false;
    f.port_on = 0xFFFFu;
    CHECK_EQ(rcnode_enc_srv(&f, set, sizeof set), RCNODE_SRV_LEN);
    CHECK_EQ(set[18], 0xFFu);
    CHECK_EQ(set[19], 0x01u);
    set[19] = 0xBFu;
    CHECK_EQ(rcnode_decode(set, sizeof set, &p), RCNODE_OK);
    CHECK_EQ(p.u.srv.port_on, RCNODE_SPT_PORTS);
    CHECK(!p.u.srv.sup_off);
    CHECK(p.u.srv.unread);
    f.port_on = 0x0005u;
    f.unread = true;
    CHECK_EQ(rcnode_enc_srv(&f, set, sizeof set), RCNODE_SRV_LEN);
    CHECK_EQ(set[19], 0x80u);
    set[19] = clear[19];                /* as an older node sends it */
    CHECK(same_bytes(set, clear, sizeof set));
    CHECK_EQ(rcnode_decode(set, sizeof set, &p), RCNODE_OK);
    CHECK(!p.u.srv.unread);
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

TEST_CASE(the_decoder_keeps_unknown_flags)
{
    const rcnode_srv_t f = frame();
    uint8_t b[RCNODE_SRV_LEN];
    CHECK_EQ(rcnode_enc_srv(&f, b, sizeof b), RCNODE_SRV_LEN);
    b[9] = 0x80u;
    rcnode_pkt_t p;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
    CHECK_EQ(p.u.srv.flags, (uint16_t)(f.flags | 0x8000u));
}

TEST_CASE(byte_25_is_the_arm_why_and_an_old_frame_has_none)
{
    /* The codes, as the table in rcnode.h lists them. */
    CHECK_EQ(RCNODE_ARMWHY_NONE, 0u);
    CHECK_EQ(RCNODE_ARMWHY_NO_PANEL, 1u);
    CHECK_EQ(RCNODE_ARMWHY_STOP, 2u);
    CHECK_EQ(RCNODE_ARMWHY_NO_IOMCU, 3u);
    CHECK_EQ(RCNODE_ARMWHY_ROLES, 4u);
    CHECK_EQ(RCNODE_ARMWHY_OFF_OWED, 5u);
    CHECK_EQ(RCNODE_ARMWHY_BUSY, 6u);
    CHECK_EQ(RCNODE_ARMWHY_WAIT, 7u);
    CHECK_EQ(RCNODE_ARMWHY_NACK, 8u);
    CHECK_EQ(RCNODE_ARMWHY_GRANT, 9u);
    CHECK_EQ(RCNODE_ARMWHY_MAX, 9u);
    uint8_t b[RCNODE_SRV_LEN];
    rcnode_pkt_t p;
    for (uint8_t w = 0u; w <= RCNODE_ARMWHY_MAX; ++w) {
        rcnode_srv_t f = frame();
        f.events = RCNODE_SEV_ARM_FAILED;
        f.arm_why = w;
        CHECK_EQ(rcnode_enc_srv(&f, b, sizeof b), RCNODE_SRV_LEN);
        CHECK_EQ(b[24], 0x10u);
        CHECK_EQ(b[25], w);
        CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
        CHECK_EQ(p.u.srv.arm_why, w);
        CHECK_EQ(p.u.srv.events, RCNODE_SEV_ARM_FAILED);
    }
    /* A frame of a node without the field: byte 25 is 0, no reason. */
    rcnode_srv_t f = frame();
    CHECK_EQ(rcnode_enc_srv(&f, b, sizeof b), RCNODE_SRV_LEN);
    b[24] = RCNODE_SEV_ARM_FAILED;
    b[25] = 0u;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
    CHECK_EQ(p.u.srv.arm_why, RCNODE_ARMWHY_NONE);
    CHECK_EQ(p.u.srv.events, RCNODE_SEV_ARM_FAILED);
    /* A code a newer node knows passes through; no other field moves. */
    b[25] = 0x7Fu;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
    CHECK_EQ(p.u.srv.arm_why, 0x7Fu);
    CHECK_EQ(p.u.srv.vin_mv, 14950u);
    CHECK_EQ(p.u.srv.arm, RCNODE_SRV_ARMED);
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
    r.why = RCNODE_SPY_GRANT + 1u;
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
    b[8] = 8u;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);   /* GRANT */
    b[8] = 9u;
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

/** A window packet with every field set. */
static rcnode_srv_win_t win(void)
{
    rcnode_srv_win_t w;
    memset(&w, 0, sizeof w);
    w.hdr.seq = 0x11u;
    w.hdr.t_node = 0x01020304u;
    w.num = 0xA0B0u;
    w.swin = 0x1234u;
    w.active = 0x0105u;
    w.state = RCNODE_SRV_ARMED;
    w.flags = RCNODE_SWF_SENSE | RCNODE_SWF_PASS | RCNODE_SWF_IOMCU;
    w.ka_ms = 0x4455u;
    w.ka_age_ms = 17u;
    w.lost = 0x0100u;
    w.glitch = 0x0004u;
    w.have_i = 0x01FFu;
    w.have_v = 0x0003u;
    w.src = (uint32_t)RCNODE_SSRC_PASS | ((uint32_t)RCNODE_SSRC_BENCH << 16);
    w.op_seq = 9u;
    w.op = RCNODE_OP_SRV_SOURCE;
    w.op_res = RCNODE_SOR_REFUSED;
    w.op_why = RCNODE_SOY_ARMED;
    w.ch[0].mean_ma = -12;
    w.ch[0].max_ma = 840;
    w.ch[0].mean_mv = 6012u;
    w.ch[0].out_us = 1500u;
    w.ch[0].in_us = 1499u;
    w.ch[8].mean_ma = 300;
    w.ch[8].in_us = 2000u;
    return w;
}

TEST_CASE(a_window_packet_has_its_bytes_and_comes_back)
{
    const rcnode_srv_win_t w = win();
    uint8_t b[RCNODE_SRV_WIN_LEN];
    CHECK_EQ(rcnode_enc_srv_win(&w, b, sizeof b), 124u);
    const uint8_t head[34] = {
        0x52, 0x11, 0x04, 0x03, 0x02, 0x01, 0xB0, 0xA0, 0x34, 0x12,
        0x05, 0x01, 0x03, 0x85, 0x55, 0x44, 0x11, 0x00, 0x00, 0x01,
        0x04, 0x00, 0xFF, 0x01, 0x03, 0x00, 0x01, 0x00, 0x02, 0x00,
        0x09, 0x1C, 0x01, 0x05,
    };
    CHECK(same_bytes(b, head, sizeof head));
    const uint8_t s1[10] = { 0xF4, 0xFF, 0x48, 0x03, 0x7C, 0x17, 0xDC, 0x05, 0xDB, 0x05 };
    CHECK(same_bytes(b + 34, s1, sizeof s1));
    const uint8_t s9[10] = { 0x2C, 0x01, 0, 0, 0, 0, 0, 0, 0xD0, 0x07 };
    CHECK(same_bytes(b + 114, s9, sizeof s9));
    rcnode_pkt_t p;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
    CHECK_EQ(p.hdr.type, RCNODE_T_SRV_WIN);
    CHECK_EQ(p.u.srv_win.num, 0xA0B0u);
    CHECK_EQ(p.u.srv_win.src, w.src);
    CHECK_EQ(p.u.srv_win.ch[0].mean_ma, -12);
    CHECK_EQ(p.u.srv_win.ch[8].in_us, 2000u);
    CHECK_EQ(p.u.srv_win.op_why, RCNODE_SOY_ARMED);
    CHECK_EQ(rcnode_srv_src(p.u.srv_win.src, 0u), RCNODE_SSRC_PASS);
    CHECK_EQ(rcnode_srv_src(p.u.srv_win.src, 8u), RCNODE_SSRC_BENCH);
    CHECK_EQ(rcnode_srv_src(p.u.srv_win.src, 4u), RCNODE_SSRC_OFF);
    CHECK_EQ(rcnode_srv_src(p.u.srv_win.src, 9u), RCNODE_SSRC_OFF);
}

TEST_CASE(the_window_packet_is_124_bytes_and_refuses_what_it_cannot_hold)
{
    CHECK_EQ(rcnode_len(RCNODE_T_SRV_WIN), 124u);
    CHECK(RCNODE_SRV_WIN_LEN <= RCNODE_PKT_LONG);
    CHECK(rcnode_fits_mtu(127u, RCNODE_SRV_WIN_LEN));
    CHECK(!rcnode_fits_mtu(126u, RCNODE_SRV_WIN_LEN));
    uint8_t b[RCNODE_SRV_WIN_LEN];
    rcnode_srv_win_t w = win();
    CHECK_EQ(rcnode_enc_srv_win(&w, b, sizeof b - 1u), 0u);
    w.state = RCNODE_SRV_ARM_ASK + 1u;
    CHECK_EQ(rcnode_enc_srv_win(&w, b, sizeof b), 0u);
    w = win();
    w.have_v = 0x0200u;        /* a channel past S9 */
    CHECK_EQ(rcnode_enc_srv_win(&w, b, sizeof b), 0u);
    w = win();
    w.src = 3u;                /* past BENCH */
    CHECK_EQ(rcnode_enc_srv_win(&w, b, sizeof b), 0u);
    w = win();
    w.src = 1u << 18;          /* a tenth channel */
    CHECK_EQ(rcnode_enc_srv_win(&w, b, sizeof b), 0u);
    w = win();
    w.op_res = RCNODE_SOR_NO_ANSWER + 1u;
    CHECK_EQ(rcnode_enc_srv_win(&w, b, sizeof b), 0u);
    /* The decoder holds the same line on bytes it is given. */
    w = win();
    CHECK_EQ(rcnode_enc_srv_win(&w, b, sizeof b), 124u);
    rcnode_pkt_t p;
    b[12] = 5u;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
    b[12] = 3u;
    b[26] = 0x03u;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
    b[26] = 0x01u;
    b[11] = 0x02u;             /* active bit 9 */
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
    b[11] = 0x01u;
    CHECK_EQ(rcnode_decode(b, sizeof b - 1u, &p), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
}

TEST_CASE(the_clip_mask_rides_above_the_sources_and_comes_back)
{
    uint8_t b[RCNODE_SRV_WIN_LEN];
    rcnode_srv_win_t w = win();
    w.clip = 0x0101u;          /* S1 and S9 */
    CHECK_EQ(rcnode_enc_srv_win(&w, b, sizeof b), 124u);
    /* Bits 18 and 26 of the src word: byte 28 bit 2, byte 29 bit 2. */
    CHECK_EQ(b[28] & 0x04u, 0x04u);
    CHECK_EQ(b[29] & 0x04u, 0x04u);
    rcnode_pkt_t p;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
    CHECK_EQ(p.u.srv_win.clip, 0x0101u);
    CHECK_EQ(p.u.srv_win.src, w.src);
    /* A clip bit past S9 is refused both ways. */
    w.clip = 0x0200u;
    CHECK_EQ(rcnode_enc_srv_win(&w, b, sizeof b), 0u);
    w = win();
    CHECK_EQ(rcnode_enc_srv_win(&w, b, sizeof b), 124u);
    b[29] |= 0x08u;            /* bit 27: a tenth channel's clip */
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
    /* A node built before the mask sends 0 there. */
    w = win();
    CHECK_EQ(rcnode_enc_srv_win(&w, b, sizeof b), 124u);
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
    CHECK_EQ(p.u.srv_win.clip, 0u);
}

TEST_CASE(a_pass_packet_has_its_bytes_and_comes_back)
{
    rcnode_srv_pass_t q;
    memset(&q, 0, sizeof q);
    q.hdr.seq = 3u;
    q.glitches = 0x0102u;
    q.in[0].period_us = 20000u;
    q.in[0].missed = 7u;
    q.in[0].frames = 0xFFFEu;
    q.in[8].period_us = 11000u;
    uint8_t b[RCNODE_SRV_PASS_LEN];
    CHECK_EQ(RCNODE_SRV_PASS_LEN, 62u);
    CHECK_EQ(rcnode_len(RCNODE_T_SRV_PASS), 62u);
    CHECK_EQ(rcnode_enc_srv_pass(&q, b, sizeof b - 1u), 0u);
    CHECK_EQ(rcnode_enc_srv_pass(&q, b, sizeof b), 62u);
    const uint8_t want[14] = { 0x53, 0x03, 0, 0, 0, 0, 0x02, 0x01,
                               0x20, 0x4E, 0x07, 0x00, 0xFE, 0xFF };
    CHECK(same_bytes(b, want, sizeof want));
    CHECK_EQ(b[56], 0xF8u);
    CHECK_EQ(b[57], 0x2Au);
    rcnode_pkt_t p;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
    CHECK_EQ(p.u.srv_pass.in[0].frames, 0xFFFEu);
    CHECK_EQ(p.u.srv_pass.in[8].period_us, 11000u);
    CHECK_EQ(p.u.srv_pass.glitches, 0x0102u);
}

/** Encode @p c and decode it back; the byte count in @p n. */
static rcnode_err_t round_ctl(const rcnode_ctl_t *c, size_t *n, rcnode_ctl_t *d)
{
    uint8_t b[RCNODE_CTL_MAX];
    *n = rcnode_enc_ctl(c, b, sizeof b);
    return *n == 0u ? RCNODE_ERR_RANGE : rcnode_dec_ctl(b, *n, d);
}

TEST_CASE(the_channel_writes_have_their_lengths_and_ranges)
{
    rcnode_ctl_t c;
    rcnode_ctl_t d;
    size_t n = 0u;
    memset(&c, 0, sizeof c);
    memset(&d, 0, sizeof d);
    c.op = RCNODE_OP_SRV_WINREP;
    c.win = 2u;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_OK);
    CHECK_EQ(n, 2u);
    CHECK_EQ(d.win, 2u);
    c.win = 3u;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_ERR_RANGE);

    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_KAT;
    c.ka = RCNODE_KA_STOP;
    c.ka_ms = 0xBEEFu;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_OK);
    CHECK_EQ(n, 4u);
    CHECK_EQ(d.ka, RCNODE_KA_STOP);
    CHECK_EQ(d.ka_ms, 0xBEEFu);
    c.ka = 0x02u;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_ERR_RANGE);

    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_SETMV;
    c.mv_flags = RCNODE_SMV_HOLD;
    c.mv = 8400u;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_OK);
    CHECK_EQ(n, 4u);
    CHECK_EQ(d.mv, 8400u);
    CHECK_EQ(d.mv_flags, RCNODE_SMV_HOLD);
    c.mv = 8401u;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_ERR_RANGE);
    c.mv = 799u;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_ERR_RANGE);
    c.mv = 800u;
    c.mv_flags = 0x02u;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_ERR_RANGE);

    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_SOURCE;
    c.src = RCNODE_SSRC_BENCH;
    c.src_mask = 0x01FFu;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_OK);
    CHECK_EQ(n, 4u);
    CHECK_EQ(d.src_mask, 0x01FFu);
    c.src_mask = 0u;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_ERR_RANGE);
    c.src_mask = 0x0200u;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_ERR_RANGE);
    c.src_mask = 1u;
    c.src = 3u;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_ERR_RANGE);

    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_PEAKS;
    c.peaks = RCNODE_SPK_ALL;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_OK);
    CHECK_EQ(n, 2u);
    c.peaks = 0u;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_ERR_RANGE);
    c.peaks = 0x04u;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_ERR_RANGE);

    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_CMD;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        c.cmd[k] = (uint16_t)(k * 100u);
    }
    c.cmd[4] = RCNODE_CMD_NONE;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_OK);
    CHECK_EQ(n, 19u);
    CHECK_EQ(n, (size_t)RCNODE_CTL_MAX);
    CHECK_EQ(d.cmd[8], 800u);
    CHECK_EQ(d.cmd[4], RCNODE_CMD_NONE);
    c.cmd[2] = 1001u;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_ERR_RANGE);
    /* A short write is refused by its length. */
    const uint8_t shrt[18] = { RCNODE_OP_SRV_CMD };
    CHECK_EQ(rcnode_dec_ctl(shrt, sizeof shrt, &d), RCNODE_ERR_LEN);
}

TEST_CASE(the_channel_writes_are_the_servo_roles_alone)
{
    for (uint8_t op = RCNODE_OP_SRV_WINREP; op <= RCNODE_OP_SRV_CMD; ++op) {
        CHECK(rcnode_ctl_for_role(RCNODE_ROLE_SERVO, op));
        CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_POWER, op));
        CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_BALANCE, op));
        CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, op));
    }
    /* 0x1F is the tunnel, 0x20 THR, 0x21 SUB, 0x22 STALL, 0x23 ACCEPT and
     * 0x24 RUN. */
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_SERVO, RCNODE_OP_SRV_TUN));
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_SERVO, RCNODE_OP_SRV_THR));
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_SERVO, RCNODE_OP_SRV_SUB));
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_SERVO, RCNODE_OP_SRV_ACCEPT));
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_SERVO, RCNODE_OP_SRV_STALL));
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_SERVO, RCNODE_OP_SRV_RUN));
    CHECK_EQ(RCNODE_OP_SRV_RUN, 0x24u);
    CHECK_EQ(RCNODE_OP_SRV_TRIP, 0x25u);
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_SERVO, RCNODE_OP_SRV_TRIP));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_POWER, RCNODE_OP_SRV_TRIP));
    CHECK_EQ(RCNODE_OP_SRV_GRANT, 0x26u);
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_SERVO, 0x28u));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, RCNODE_OP_SRV_RUN));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_POWER, RCNODE_OP_SRV_TUN));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, RCNODE_OP_SRV_ACCEPT));
    /* The window report and the command keep their codes: 0x17 and 0x18 stay its own. */
    CHECK_EQ(RCNODE_OP_SRV_WINREP, 0x19u);
    CHECK_EQ(RCNODE_OP_SRV_CMD, 0x1Eu);
    CHECK_EQ(RCNODE_T_SRV_WIN, 0x52u);
    CHECK_EQ(RCNODE_T_SRV_PASS, 0x53u);
}

/** @brief SRV_TRIP: 4 bytes, a port 0 to 8 with 0 or 100 to 4000mA, or
 *  the report-only port with 0; the rest refused by range or length. */
TEST_CASE(the_trip_write_has_its_length_and_range)
{
    rcnode_ctl_t c;
    rcnode_ctl_t d;
    size_t n = 0u;
    memset(&c, 0, sizeof c);
    memset(&d, 0, sizeof d);
    c.op = RCNODE_OP_SRV_TRIP;
    c.trip_ch = 8u;
    c.trip_ma = RCNODE_TRIP_MA_MAX;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_OK);
    CHECK_EQ(n, 4u);
    CHECK_EQ(d.trip_ch, 8u);
    CHECK_EQ(d.trip_ma, 4000u);
    c.trip_ch = 0u;
    c.trip_ma = 0u;   /* the default */
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_OK);
    c.trip_ma = RCNODE_TRIP_MA_MIN;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_OK);
    CHECK_EQ(d.trip_ma, 100u);
    c.trip_ma = RCNODE_TRIP_MA_MIN - 1u;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_ERR_RANGE);
    c.trip_ma = 1u;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_ERR_RANGE);
    c.trip_ma = RCNODE_TRIP_MA_MAX + 1u;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_ERR_RANGE);
    c.trip_ch = 9u;
    c.trip_ma = 1000u;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_ERR_RANGE);
    c.trip_ch = RCNODE_TRIP_REPORT;
    c.trip_ma = 0u;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_OK);
    CHECK_EQ(d.trip_ch, RCNODE_TRIP_REPORT);
    c.trip_ma = 1000u;
    CHECK_EQ(round_ctl(&c, &n, &d), RCNODE_ERR_RANGE);
    const uint8_t shrt[3] = { RCNODE_OP_SRV_TRIP, 0u, 0u };
    CHECK_EQ(rcnode_dec_ctl(shrt, sizeof shrt, &d), RCNODE_ERR_LEN);
    CHECK(rcnode_trip_ma_ok(0u));
    CHECK(!rcnode_trip_ma_ok(99u));
    CHECK(rcnode_trip_ma_ok(4000u));
    CHECK(!rcnode_trip_ma_ok(4001u));
}

/** @brief RCNODE_T_SRV_LIM: 30 bytes, round trip; a flag, byte 7, a trip
 *  bit or a limit out of range refused. */
TEST_CASE(the_limit_packet_round_trips_and_refuses_out_of_range)
{
    rcnode_srv_lim_t q;
    memset(&q, 0, sizeof q);
    q.hdr.seq = 7u;
    q.hdr.t_node = 123456u;
    q.flags = RCNODE_SLM_ALL;
    q.rail_ma = 6350u;
    q.trip = 0x0210u;   /* port 4's flag and CRIT_N */
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        q.limit_ma[k] = (uint16_t)(100u + k * 100u);
    }
    q.limit_ma[8] = RCNODE_TRIP_MA_MAX;
    uint8_t b[RCNODE_SRV_LIM_LEN];
    CHECK_EQ(RCNODE_SRV_LIM_LEN, 30u);
    CHECK_EQ(rcnode_len(RCNODE_T_SRV_LIM), 30u);
    CHECK_EQ(rcnode_enc_srv_lim(&q, b, sizeof b - 1u), 0u);
    CHECK_EQ(rcnode_enc_srv_lim(&q, b, sizeof b), 30u);
    CHECK_EQ(b[0], RCNODE_T_SRV_LIM);
    CHECK_EQ(b[10], 0x10u);
    CHECK_EQ(b[11], 0x02u);
    CHECK_EQ(b[12], 100u);
    rcnode_pkt_t p;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
    CHECK_EQ(p.u.srv_lim.flags, RCNODE_SLM_ALL);
    CHECK_EQ(p.u.srv_lim.rail_ma, 6350u);
    CHECK_EQ(p.u.srv_lim.trip, 0x0210u);
    CHECK_EQ(p.u.srv_lim.limit_ma[3], 400u);
    CHECK_EQ(p.u.srv_lim.limit_ma[8], 4000u);
    CHECK_EQ(p.u.srv_lim.hdr.seq, 7u);
    CHECK_EQ(rcnode_decode(b, sizeof b - 1u, &p), RCNODE_ERR_LEN);
    b[7] = 1u;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
    b[7] = 0u;
    b[6] = 0x08u;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
    b[6] = 0u;
    b[11] = 0x04u;   /* trip bit 10 */
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
    b[11] = 0u;
    b[12] = 99u;     /* port 0 at 99mA */
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
    b[12] = 0u;      /* 0: not read */
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
    q.limit_ma[0] = RCNODE_TRIP_MA_MAX + 1u;
    CHECK_EQ(rcnode_enc_srv_lim(&q, b, sizeof b), 0u);
}

int main(void)
{
    RUN(a_window_packet_has_its_bytes_and_comes_back);
    RUN(the_window_packet_is_124_bytes_and_refuses_what_it_cannot_hold);
    RUN(the_clip_mask_rides_above_the_sources_and_comes_back);
    RUN(a_pass_packet_has_its_bytes_and_comes_back);
    RUN(the_channel_writes_have_their_lengths_and_ranges);
    RUN(the_channel_writes_are_the_servo_roles_alone);
    RUN(a_rail_packet_has_its_bytes_and_comes_back);
    RUN(the_rail_packet_is_24_bytes_and_refuses_states_past_fault);
    RUN(srv_power_is_four_bytes_with_one_target);
    RUN(a_servo_frame_has_its_bytes_and_comes_back);
    RUN(the_off_and_unread_bits_ride_above_port_on);
    RUN(the_frame_is_26_bytes_and_needs_an_mtu_of_29);
    RUN(a_panel_or_arm_state_past_the_last_is_refused);
    RUN(the_decoder_keeps_unknown_flags);
    RUN(byte_25_is_the_arm_why_and_an_old_frame_has_none);
    RUN(the_trip_write_has_its_length_and_range);
    RUN(the_limit_packet_round_trips_and_refuses_out_of_range);
    RUN(keepalive_is_two_bytes_with_the_stop_flag_alone);
    RUN(stop_and_safe_are_one_byte_and_arm_three);
    RUN(the_servo_role_takes_its_writes_and_lang_alone);
    return test_summary("rcnode_srv");
}
