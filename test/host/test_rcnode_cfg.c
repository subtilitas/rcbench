/**
 * @file
 * @brief The node's own settings in the sensor nodes' protocol
 *         (protocols/rcnode/rcnode_cfg.c, the CONFIG packet and the NAME, I228
 *         and CONFIG writes in rcnode.c, the named scan response in
 *         rcnode_adv.c).
 *
 * The failures this is about: a name the panel cannot type or the node
 * cannot show taken on the air, a name byte after its end that is not
 * padding, a fixed address outside 0x40 to 0x4F taken, a CONFIG field at
 * the wrong offset, a write an older node or panel would read as another
 * operation, a shunt sync that lets the older change win, and an INA228
 * range that misses 500A on a shunt that could reach it, or leaves a
 * shunt at the range whose full scale stays under 500A.  Expected
 * bytes are written out by hand from the layout table in rcnode.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "rcnode.h"

#include <stdint.h>
#include <string.h>

TEST_CASE(a_name_is_16_characters_of_the_name_keyboard_trimmed)
{
    CHECK(rcnode_uname_ok(""));
    CHECK(rcnode_uname_ok("XT90 MAIN"));
    CHECK(rcnode_uname_ok("A-B_C.D 0123456"));
    CHECK(rcnode_uname_ok("0123456789ABCDEF"));      /* 16 */
    CHECK(!rcnode_uname_ok("0123456789ABCDEFG"));    /* 17 */
    CHECK(!rcnode_uname_ok(" LEFT"));
    CHECK(!rcnode_uname_ok("RIGHT "));
    CHECK(!rcnode_uname_ok("lower"));
    CHECK(!rcnode_uname_ok("A/B"));
    CHECK(!rcnode_uname_ok("A\tB"));
    CHECK(!rcnode_uname_ok("\xC3\x84"));             /* an Ä */
    CHECK(!rcnode_uname_ok(NULL));
}

TEST_CASE(a_name_without_its_nul_is_encoded_by_neither_packet)
{
    /* All 17 bytes set: 16 characters and no NUL behind them. */
    uint8_t b[64];
    rcnode_config_t c;
    memset(&c, 0, sizeof c);
    c.i228_set = RCNODE_I228_AUTO;
    memset(c.name, 'A', sizeof c.name);
    CHECK_EQ(sizeof c.name, 17u);
    CHECK_EQ(rcnode_enc_config(&c, b, sizeof b), 0u);
    c.name[16] = '\0';
    CHECK_EQ(rcnode_enc_config(&c, b, sizeof b), RCNODE_CONFIG_LEN);
    rcnode_ctl_t w;
    memset(&w, 0, sizeof w);
    w.op = RCNODE_OP_NAME;
    memset(w.name, 'A', sizeof w.name);
    CHECK_EQ(sizeof w.name, 17u);
    CHECK_EQ(rcnode_enc_ctl(&w, b, sizeof b), 0u);
    w.name[16] = '\0';
    CHECK(rcnode_enc_ctl(&w, b, sizeof b) > 0u);
}

TEST_CASE(an_address_setting_is_auto_or_0x40_to_0x4f)
{
    CHECK(rcnode_i228_ok(RCNODE_I228_AUTO));
    CHECK(rcnode_i228_ok(0x40u));
    CHECK(rcnode_i228_ok(0x45u));
    CHECK(rcnode_i228_ok(0x4Fu));
    CHECK(!rcnode_i228_ok(0x3Fu));
    CHECK(!rcnode_i228_ok(0x50u));
    CHECK(!rcnode_i228_ok(0x38u));
    CHECK(!rcnode_i228_ok(0xFFu));
}

TEST_CASE(config_has_its_bytes_and_comes_back_as_written)
{
    rcnode_config_t c;
    memset(&c, 0, sizeof c);
    c.hdr.seq = 7u;
    c.hdr.t_node = 0x11223344u;
    c.flags = RCNODE_CF_SHUNT;
    c.i228_set = 0x45u;
    c.shunt_uohm = 500u;
    c.shunt_agreed = 200u;
    c.shunt_age_s = 0x1234u;
    strcpy(c.name, "XT90 MAIN");
    uint8_t b[RCNODE_CONFIG_LEN + 2];
    CHECK_EQ(rcnode_enc_config(&c, b, sizeof b), RCNODE_CONFIG_LEN);
    const uint8_t want[RCNODE_CONFIG_LEN] = {
        0x32, 7, 0x44, 0x33, 0x22, 0x11, 0x01, 0x45, 0xF4, 0x01, 0xC8, 0x00,
        0x34, 0x12, 'X', 'T', '9', '0', ' ', 'M', 'A', 'I', 'N', 0, 0, 0, 0,
        0, 0, 0,
    };
    CHECK(memcmp(b, want, sizeof want) == 0);
    CHECK_EQ(rcnode_len(RCNODE_T_CONFIG), RCNODE_CONFIG_LEN);
    rcnode_pkt_t p;
    CHECK_EQ(rcnode_decode(b, RCNODE_CONFIG_LEN, &p), RCNODE_OK);
    CHECK_EQ(p.hdr.type, RCNODE_T_CONFIG);
    CHECK_EQ(p.u.config.i228_set, 0x45u);
    CHECK_EQ(p.u.config.shunt_uohm, 500u);
    CHECK_EQ(p.u.config.shunt_agreed, 200u);
    CHECK_EQ(p.u.config.shunt_age_s, 0x1234u);
    CHECK_STR_EQ(p.u.config.name, "XT90 MAIN");
    /* All 16 bytes may be characters. */
    strcpy(c.name, "0123456789ABCDEF");
    CHECK_EQ(rcnode_enc_config(&c, b, sizeof b), RCNODE_CONFIG_LEN);
    CHECK_EQ(rcnode_decode(b, RCNODE_CONFIG_LEN, &p), RCNODE_OK);
    CHECK_STR_EQ(p.u.config.name, "0123456789ABCDEF");
    CHECK_EQ(rcnode_decode(b, RCNODE_CONFIG_LEN - 1u, &p), RCNODE_ERR_LEN);
}

TEST_CASE(config_refuses_a_bad_name_padding_or_address)
{
    rcnode_config_t c;
    memset(&c, 0, sizeof c);
    strcpy(c.name, "lower");
    uint8_t b[RCNODE_CONFIG_LEN];
    CHECK_EQ(rcnode_enc_config(&c, b, sizeof b), 0u);
    strcpy(c.name, "OK");
    c.i228_set = 0x50u;
    CHECK_EQ(rcnode_enc_config(&c, b, sizeof b), 0u);
    c.i228_set = 0u;
    CHECK_EQ(rcnode_enc_config(&c, b, sizeof b - 1u), 0u);
    CHECK_EQ(rcnode_enc_config(&c, b, sizeof b), RCNODE_CONFIG_LEN);
    rcnode_pkt_t p;
    memset(&p, 0, sizeof p);
    b[20] = 'X';    /* a byte after the name's NUL */
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
    b[20] = 0u;
    b[7] = 0x3Fu;
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
    b[7] = 0u;
    b[14] = 'a';
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_ERR_RANGE);
}

TEST_CASE(the_name_write_is_17_bytes_padded_and_checked)
{
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_NAME;
    strcpy(c.name, "BAL 1");
    uint8_t b[RCNODE_CTL_MAX];
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 17u);
    const uint8_t want[17] = { 0x09, 'B', 'A', 'L', ' ', '1', 0, 0, 0, 0, 0,
                               0, 0, 0, 0, 0, 0 };
    CHECK(memcmp(b, want, sizeof want) == 0);
    rcnode_ctl_t d;
    CHECK_EQ(rcnode_dec_ctl(b, 17u, &d), RCNODE_OK);
    CHECK_EQ(d.op, RCNODE_OP_NAME);
    CHECK_STR_EQ(d.name, "BAL 1");
    CHECK_EQ(rcnode_dec_ctl(b, 16u, &d), RCNODE_ERR_LEN);
    b[10] = 'Q';                       /* past the NUL */
    CHECK_EQ(rcnode_dec_ctl(b, 17u, &d), RCNODE_ERR_RANGE);
    memset(b + 1, 0, 16);              /* "": the name cleared */
    CHECK_EQ(rcnode_dec_ctl(b, 17u, &d), RCNODE_OK);
    CHECK_STR_EQ(d.name, "");
    strcpy(c.name, " X");
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
    CHECK_EQ(rcnode_enc_ctl(&c, b, 16u), 0u);
}

TEST_CASE(the_address_and_config_writes_and_their_roles)
{
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_I228;
    c.i228 = 0x4Au;
    uint8_t b[RCNODE_CTL_MAX];
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 2u);
    CHECK_EQ(b[0], 0x0Au);
    CHECK_EQ(b[1], 0x4Au);
    rcnode_ctl_t d;
    CHECK_EQ(rcnode_dec_ctl(b, 2u, &d), RCNODE_OK);
    CHECK_EQ(d.i228, 0x4Au);
    b[1] = 0x38u;
    CHECK_EQ(rcnode_dec_ctl(b, 2u, &d), RCNODE_ERR_RANGE);
    b[1] = 0u;
    CHECK_EQ(rcnode_dec_ctl(b, 2u, &d), RCNODE_OK);
    CHECK_EQ(d.i228, RCNODE_I228_AUTO);
    const uint8_t cfg = RCNODE_OP_CONFIG;
    CHECK_EQ(rcnode_dec_ctl(&cfg, 1u, &d), RCNODE_OK);
    CHECK_EQ(d.op, RCNODE_OP_CONFIG);
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_POWER, RCNODE_OP_CONFIG));
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_BALANCE, RCNODE_OP_CONFIG));
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_POWER, RCNODE_OP_NAME));
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_BALANCE, RCNODE_OP_NAME));
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_POWER, RCNODE_OP_I228));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_BALANCE, RCNODE_OP_I228));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_SERVO, RCNODE_OP_NAME));
}

TEST_CASE(an_older_node_refuses_each_new_write_by_its_length_or_op)
{
    /* A node built before these writes knows operations 0x01 to 0x07 and
     * takes 3 bytes at most: NAME's 17 bytes fail its length check (ATT
     * 0x0D), CONFIG and I228 its operation check (ATT 0x13).  None of the
     * new codes is one of the old operations. */
    CHECK(RCNODE_OP_CONFIG > RCNODE_OP_SHUNT);
    CHECK(RCNODE_OP_NAME > RCNODE_OP_SHUNT);
    CHECK(RCNODE_OP_I228 > RCNODE_OP_SHUNT);
    CHECK(RCNODE_OP_RANGE > RCNODE_OP_I228);
    CHECK(1u + RCNODE_UNAME_MAX > 3u);
    /* The servo role's CMD (19 bytes) is the longest write since. */
    CHECK_EQ(RCNODE_CTL_MAX, 19u);
}

TEST_CASE(the_scan_response_carries_the_own_name_or_the_default)
{
    const uint8_t a[6] = { 0x56, 0x34, 0x12, 0xA1, 0xDF, 0x7C };
    uint8_t b[RCNODE_RSP_LEN];
    CHECK_EQ(rcnode_rsp_build_named(RCNODE_ROLE_POWER, a, "XT90 MAIN", b,
                                    sizeof b), 11u);
    CHECK_EQ(b[0], 10u);
    CHECK_EQ(b[1], 0x09u);
    CHECK(memcmp(b + 2, "XT90 MAIN", 9) == 0);
    CHECK_EQ(rcnode_rsp_build_named(RCNODE_ROLE_POWER, a, "", b, sizeof b),
             RCNODE_RSP_LEN);
    CHECK(memcmp(b + 2, "rcbench-pwr-3456", 16) == 0);
    CHECK_EQ(rcnode_rsp_build_named(RCNODE_ROLE_POWER, a, "bad", b, sizeof b),
             RCNODE_RSP_LEN);
    CHECK(memcmp(b + 2, "rcbench-pwr-3456", 16) == 0);
    CHECK_EQ(rcnode_rsp_build_named(RCNODE_ROLE_BALANCE, a,
                                    "0123456789ABCDEF", b, sizeof b),
             RCNODE_RSP_LEN);
    CHECK(memcmp(b + 2, "0123456789ABCDEF", 16) == 0);
    CHECK_EQ(rcnode_rsp_build_named(RCNODE_ROLE_POWER, a, "X", b, 17u), 0u);
    /* The role still comes from the manufacturer data, not the name. */
    uint8_t ad[RCNODE_ADV_LEN];
    CHECK_EQ(rcnode_adv_build(RCNODE_ROLE_POWER, a, ad, sizeof ad),
             RCNODE_ADV_LEN);
    CHECK_EQ(rcnode_adv_maker_role(ad, sizeof ad), RCNODE_ROLE_POWER);
}

TEST_CASE(sync_one_side_changed_goes_its_way)
{
    /* Nothing changed. */
    CHECK_EQ(rcnode_shunt_sync(200u, 200u, 200u, RCNODE_AGE_NONE, 0u),
             RCNODE_SYNC_KEEP);
    /* The panel changed it while apart. */
    CHECK_EQ(rcnode_shunt_sync(500u, 200u, 200u, RCNODE_AGE_NONE, 0u),
             RCNODE_SYNC_WRITE);
    /* The node's SETUP changed it while apart. */
    CHECK_EQ(rcnode_shunt_sync(200u, 500u, 200u, 3u, UINT32_MAX),
             RCNODE_SYNC_ADOPT);
    /* The panel took the node's value: the write marks it agreed. */
    CHECK_EQ(rcnode_shunt_sync(500u, 500u, 200u, 3u, 10u), RCNODE_SYNC_ACK);
}

TEST_CASE(sync_both_changed_the_last_change_wins)
{
    /* The node changed 5s ago, the panel 60s ago: the node's. */
    CHECK_EQ(rcnode_shunt_sync(300u, 500u, 200u, 5u, 60000u),
             RCNODE_SYNC_ADOPT);
    /* The node changed 90s ago, the panel 2s ago: the panel's. */
    CHECK_EQ(rcnode_shunt_sync(300u, 500u, 200u, 90u, 2000u),
             RCNODE_SYNC_WRITE);
    /* The panel's change is from before its start: the node's known one
     * is younger. */
    CHECK_EQ(rcnode_shunt_sync(300u, 500u, 200u, 600u, UINT32_MAX),
             RCNODE_SYNC_ADOPT);
    /* The node's change is from before its start: the panel's known one. */
    CHECK_EQ(rcnode_shunt_sync(300u, 500u, 200u, RCNODE_AGE_NONE, 999999u),
             RCNODE_SYNC_WRITE);
    /* Neither known, or the same age: the node's. */
    CHECK_EQ(rcnode_shunt_sync(300u, 500u, 200u, RCNODE_AGE_NONE,
                               UINT32_MAX), RCNODE_SYNC_ADOPT);
    CHECK_EQ(rcnode_shunt_sync(300u, 500u, 200u, 4u, 4000u),
             RCNODE_SYNC_ADOPT);
    CHECK_EQ(rcnode_shunt_sync(300u, 500u, 200u, 4u, 4001u),
             RCNODE_SYNC_ADOPT);
    CHECK_EQ(rcnode_shunt_sync(300u, 500u, 200u, 4u, 3999u),
             RCNODE_SYNC_WRITE);
    /* The longest age the field carries still compares in ms. */
    CHECK_EQ(rcnode_shunt_sync(300u, 500u, 200u, 0xFFFEu, UINT32_MAX - 1u),
             RCNODE_SYNC_ADOPT);
}

TEST_CASE(sync_ages_past_the_node_cap_compare_as_equal)
{
    /* The node's age stops at 65,534s; the panel's saturates there too,
     * so neither side's cap makes it the younger: equal goes to the node. */
    const uint32_t cap_ms = 65534000u;
    CHECK_EQ(rcnode_shunt_sync(300u, 500u, 200u, 65534u, cap_ms),
             RCNODE_SYNC_ADOPT);
    CHECK_EQ(rcnode_shunt_sync(300u, 500u, 200u, 65534u, cap_ms + 1000u),
             RCNODE_SYNC_ADOPT);
    CHECK_EQ(rcnode_shunt_sync(300u, 500u, 200u, 65534u, 4000000000u),
             RCNODE_SYNC_ADOPT);
    /* Under the cap, the younger still wins either way. */
    CHECK_EQ(rcnode_shunt_sync(300u, 500u, 200u, 65534u, cap_ms - 1000u),
             RCNODE_SYNC_WRITE);
    CHECK_EQ(rcnode_shunt_sync(300u, 500u, 200u, 65533u, cap_ms),
             RCNODE_SYNC_ADOPT);
}

/* The range rule's edge: 40.96mV / 500A is 81.92µΩ. */
TEST_CASE(the_range_is_1_up_to_81_uohm_and_0_from_82_uohm)
{
    CHECK_EQ(rcnode_adcrange(RCNODE_SHUNT_MIN_UOHM), 1u);
    CHECK_EQ(rcnode_adcrange(81u), 1u);
    CHECK_EQ(rcnode_adcrange(82u), 0u);
    CHECK_EQ(rcnode_adcrange(125u), 0u);
    CHECK_EQ(rcnode_adcrange(RCNODE_SHUNT_DEF_UOHM), 0u);
    CHECK_EQ(rcnode_adcrange(RCNODE_SHUNT_MAX_UOHM), 0u);
    CHECK_EQ(rcnode_adcrange(0u), 1u);
    /* Every shunt the setting takes reaches 500A at its range, or runs at
     * the wider range when the narrow one cannot. */
    for (uint32_t r = RCNODE_SHUNT_MIN_UOHM; r <= RCNODE_SHUNT_MAX_UOHM; ++r) {
        const uint8_t a = rcnode_adcrange(r);
        const uint32_t narrow = rcnode_fs_ma(1u, r);
        CHECK_EQ(a, narrow >= RCNODE_FS_WANT_MA ? 1u : 0u);
        CHECK(rcnode_fs_ma(a, r) >= narrow);
        CHECK(rcnode_fs_ma(a, r) <= 2000000u);  /* INA228_FS_MA_LIMIT */
    }
}

/* The full scales of the table in node_pwr_sens.h and docs/Nodes.md. */
TEST_CASE(the_full_scale_is_the_range_over_the_shunt_in_ma)
{
    CHECK_EQ(rcnode_fs_ma(1u, 50u), 819200u);
    CHECK_EQ(rcnode_fs_ma(1u, 81u), 505679u);
    CHECK_EQ(rcnode_fs_ma(0u, 82u), 1998048u);
    CHECK_EQ(rcnode_fs_ma(0u, 125u), 1310720u);
    CHECK_EQ(rcnode_fs_ma(1u, 125u), 327680u);
    CHECK_EQ(rcnode_fs_ma(0u, 200u), 819200u);
    CHECK_EQ(rcnode_fs_ma(1u, 200u), 204800u);
    CHECK_EQ(rcnode_fs_ma(0u, 500u), 327680u);
    CHECK_EQ(rcnode_fs_ma(0u, 10000u), 16384u);
    CHECK_EQ(rcnode_fs_ma(2u, 125u), 0u);
    CHECK_EQ(rcnode_fs_ma(0u, 0u), 0u);
}

/* Each choice at rpn2's 125µΩ and the MATEK's 200µΩ, and COARSE's floor. */
TEST_CASE(each_range_choice_at_125_and_200_uohm_and_coarse_below_82_uohm)
{
    CHECK_EQ(rcnode_adcrange_for(RCNODE_RANGE_AUTO, 125u), 0u);
    CHECK_EQ(rcnode_adcrange_for(RCNODE_RANGE_FINE, 125u), 1u);
    CHECK_EQ(rcnode_adcrange_for(RCNODE_RANGE_COARSE, 125u), 0u);
    CHECK_EQ(rcnode_adcrange_for(RCNODE_RANGE_AUTO, 200u), 0u);
    CHECK_EQ(rcnode_adcrange_for(RCNODE_RANGE_FINE, 200u), 1u);
    CHECK_EQ(rcnode_adcrange_for(RCNODE_RANGE_COARSE, 200u), 0u);
    /* FINE keeps the MATEK at 204.8A; 125µΩ at FINE clips at 327.68A. */
    CHECK_EQ(rcnode_fs_ma(rcnode_adcrange_for(RCNODE_RANGE_FINE, 200u), 200u),
             204800u);
    CHECK_EQ(rcnode_fs_ma(rcnode_adcrange_for(RCNODE_RANGE_FINE, 125u), 125u),
             327680u);
    /* AUTO's edge holds under the choice too. */
    CHECK_EQ(rcnode_adcrange_for(RCNODE_RANGE_AUTO, 81u), 1u);
    CHECK_EQ(rcnode_adcrange_for(RCNODE_RANGE_AUTO, 82u), 0u);
    /* COARSE where ADCRANGE 0 passes 2000A, below 82µΩ, runs at 1. */
    CHECK_EQ(rcnode_adcrange_for(RCNODE_RANGE_COARSE, 50u), 1u);
    CHECK_EQ(rcnode_adcrange_for(RCNODE_RANGE_COARSE, 81u), 1u);
    CHECK_EQ(rcnode_adcrange_for(RCNODE_RANGE_COARSE, 82u), 0u);
    /* An unknown choice reads as AUTO. */
    CHECK(!rcnode_range_ok(3u));
    CHECK_EQ(rcnode_adcrange_for(3u, 200u), rcnode_adcrange(200u));
    CHECK_EQ(rcnode_adcrange_for(0xFFu, 50u), 1u);
    for (uint32_t r = RCNODE_SHUNT_MIN_UOHM; r <= RCNODE_SHUNT_MAX_UOHM; ++r) {
        for (uint8_t ch = 0u; ch <= RCNODE_RANGE_COARSE; ++ch) {
            CHECK(rcnode_fs_ma(rcnode_adcrange_for(ch, r), r)
                  <= RCNODE_FS_MAX_MA);
        }
    }
}

/* RANGE: 2 bytes, AUTO to COARSE, the power role alone; CONFIG carries
 * the choice in flag bits 2-3 behind RCNODE_CF_RANGE. */
TEST_CASE(range_is_two_bytes_and_config_carries_the_choice_in_its_flags)
{
    rcnode_ctl_t w;
    memset(&w, 0, sizeof w);
    w.op = RCNODE_OP_RANGE;
    w.range = RCNODE_RANGE_COARSE;
    uint8_t b[RCNODE_CTL_MAX];
    CHECK_EQ(rcnode_enc_ctl(&w, b, sizeof b), 2u);
    CHECK_EQ(b[0], 0x0Bu);
    CHECK_EQ(b[1], 2u);
    rcnode_ctl_t d;
    CHECK_EQ(rcnode_dec_ctl(b, 2u, &d), RCNODE_OK);
    CHECK_EQ(d.range, RCNODE_RANGE_COARSE);
    b[1] = 3u;
    CHECK_EQ(rcnode_dec_ctl(b, 2u, &d), RCNODE_ERR_RANGE);
    CHECK_EQ(rcnode_dec_ctl(b, 3u, &d), RCNODE_ERR_LEN);
    w.range = 3u;
    CHECK_EQ(rcnode_enc_ctl(&w, b, sizeof b), 0u);
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_POWER, RCNODE_OP_RANGE));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_BALANCE, RCNODE_OP_RANGE));

    rcnode_config_t c;
    memset(&c, 0, sizeof c);
    c.flags = RCNODE_CF_SHUNT;               /* a node built before RANGE */
    CHECK_EQ(rcnode_cfg_range(&c), RCNODE_RANGE_AUTO);
    c.flags = RCNODE_CF_SHUNT | RCNODE_CF_RANGE
              | (RCNODE_RANGE_FINE << RCNODE_CF_RANGE_SHIFT);
    CHECK_EQ(c.flags, 0x07u);
    CHECK_EQ(rcnode_cfg_range(&c), RCNODE_RANGE_FINE);
    uint8_t p[RCNODE_CONFIG_LEN];
    CHECK_EQ(rcnode_enc_config(&c, p, sizeof p), RCNODE_CONFIG_LEN);
    CHECK_EQ(p[6], 0x07u);
    rcnode_pkt_t k;
    CHECK_EQ(rcnode_decode(p, sizeof p, &k), RCNODE_OK);
    CHECK_EQ(rcnode_cfg_range(&k.u.config), RCNODE_RANGE_FINE);
    /* The value 3 in the bits reads as AUTO. */
    k.u.config.flags |= RCNODE_CF_RANGE_MASK;
    CHECK_EQ(rcnode_cfg_range(&k.u.config), RCNODE_RANGE_AUTO);
    CHECK_EQ(rcnode_cfg_range(NULL), RCNODE_RANGE_AUTO);
}

/* FRONT: 4 bytes, the factor 1.000 to 10.000 with a direction, or factor 0
 * alone for a read; the power role's.  The packet answers it. */
TEST_CASE(front_carries_the_factor_and_the_direction_both_ways)
{
    rcnode_ctl_t w;
    memset(&w, 0, sizeof w);
    w.op = RCNODE_OP_FRONT;
    w.front_flags = RCNODE_FF_REVERSED;
    w.factor = 4030u;
    uint8_t b[RCNODE_CTL_MAX];
    CHECK_EQ(rcnode_enc_ctl(&w, b, 3u), 0u);
    CHECK_EQ(rcnode_enc_ctl(&w, b, sizeof b), 4u);
    rcnode_ctl_t d;
    CHECK_EQ(rcnode_dec_ctl(b, 4u, &d), RCNODE_OK);
    CHECK_EQ(d.factor, 4030u);
    CHECK_EQ(d.front_flags, RCNODE_FF_REVERSED);
    CHECK_EQ(rcnode_dec_ctl(b, 3u, &d), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_dec_ctl(b, 5u, &d), RCNODE_ERR_LEN);
    /* Both ends of the range, one past each, and the read. */
    static const struct { uint16_t f; uint8_t fl; bool ok; } k[] = {
        { 999u, 0u, false }, { 1000u, 0u, true }, { 1000u, 1u, true },
        { 10000u, 1u, true }, { 10001u, 0u, false }, { 65535u, 0u, false },
        { 0u, 0u, true }, { 0u, 1u, false }, { 4030u, 2u, false },
        { 4030u, 0x80u, false },
    };
    for (size_t i = 0u; i < sizeof k / sizeof k[0]; ++i) {
        w.factor = k[i].f;
        w.front_flags = k[i].fl;
        CHECK_EQ(rcnode_enc_ctl(&w, b, sizeof b), k[i].ok ? 4u : 0u);
        b[0] = RCNODE_OP_FRONT;
        b[1] = k[i].fl;
        b[2] = (uint8_t)(k[i].f & 0xFFu);
        b[3] = (uint8_t)(k[i].f >> 8);
        CHECK_EQ(rcnode_dec_ctl(b, 4u, &d), k[i].ok ? RCNODE_OK
                                                    : RCNODE_ERR_RANGE);
    }
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_POWER, RCNODE_OP_FRONT));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_BALANCE, RCNODE_OP_FRONT));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, RCNODE_OP_FRONT));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_SERVO, RCNODE_OP_FRONT));

    rcnode_pwr_front_t p;
    memset(&p, 0, sizeof p);
    p.hdr.seq = 7u;
    p.flags = RCNODE_FF_REVERSED;
    p.factor = 4030u;
    uint8_t o[RCNODE_PKT_MAX];
    CHECK_EQ(rcnode_enc_pwr_front(NULL, o, sizeof o), 0u);
    CHECK_EQ(rcnode_enc_pwr_front(&p, NULL, sizeof o), 0u);
    CHECK_EQ(rcnode_enc_pwr_front(&p, o, RCNODE_PWR_FRONT_LEN - 1u), 0u);
    CHECK_EQ(rcnode_enc_pwr_front(&p, o, sizeof o), RCNODE_PWR_FRONT_LEN);
    rcnode_pkt_t q;
    CHECK_EQ(rcnode_decode(o, RCNODE_PWR_FRONT_LEN, &q), RCNODE_OK);
    CHECK_EQ(q.hdr.type, RCNODE_T_PWR_FRONT);
    CHECK_EQ(q.u.front.hdr.seq, 7u);
    CHECK_EQ(q.u.front.factor, 4030u);
    CHECK_EQ(q.u.front.flags, RCNODE_FF_REVERSED);
    CHECK_EQ(rcnode_decode(o, RCNODE_PWR_FRONT_LEN + 1u, &q), RCNODE_ERR_LEN);
    p.factor = RCNODE_FACTOR_NONE;           /* not readable on the node */
    CHECK_EQ(rcnode_enc_pwr_front(&p, o, sizeof o), RCNODE_PWR_FRONT_LEN);
    CHECK_EQ(rcnode_decode(o, RCNODE_PWR_FRONT_LEN, &q), RCNODE_OK);
    p.factor = 999u;
    CHECK_EQ(rcnode_enc_pwr_front(&p, o, sizeof o), 0u);
    o[8] = 0x11u;
    o[9] = 0x27u;                            /* 10,001 */
    CHECK_EQ(rcnode_decode(o, RCNODE_PWR_FRONT_LEN, &q), RCNODE_ERR_RANGE);
}

int main(void)
{
    RUN(a_name_is_16_characters_of_the_name_keyboard_trimmed);
    RUN(a_name_without_its_nul_is_encoded_by_neither_packet);
    RUN(an_address_setting_is_auto_or_0x40_to_0x4f);
    RUN(config_has_its_bytes_and_comes_back_as_written);
    RUN(config_refuses_a_bad_name_padding_or_address);
    RUN(the_name_write_is_17_bytes_padded_and_checked);
    RUN(the_address_and_config_writes_and_their_roles);
    RUN(an_older_node_refuses_each_new_write_by_its_length_or_op);
    RUN(the_scan_response_carries_the_own_name_or_the_default);
    RUN(sync_one_side_changed_goes_its_way);
    RUN(sync_both_changed_the_last_change_wins);
    RUN(sync_ages_past_the_node_cap_compare_as_equal);
    RUN(the_range_is_1_up_to_81_uohm_and_0_from_82_uohm);
    RUN(the_full_scale_is_the_range_over_the_shunt_in_ma);
    RUN(each_range_choice_at_125_and_200_uohm_and_coarse_below_82_uohm);
    RUN(range_is_two_bytes_and_config_carries_the_choice_in_its_flags);
    RUN(front_carries_the_factor_and_the_direction_both_ways);
    return test_summary("rcnode_cfg");
}
