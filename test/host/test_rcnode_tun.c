/**
 * @file
 * @brief The servo node's page tunnel on the air
 *         (protocols/rcnode/rcnode_tun.c): RCNODE_OP_SRV_TUN and
 *         RCNODE_T_SRV_TANS.
 *
 * The failures this is about: a batch of 0 or 19 frames taken, a tag 0, a
 * DLC over 8 or an identifier over 29 bits that reaches the node, a tag
 * counter that hands out 0, and an answer that does not fit the MTU the
 * central picked its frame count for.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "rcnode.h"
#include "rcnode_tun.h"

#include <string.h>

/** @brief A batch of @p n frames, frame k with DLC k modulo 9. */
static rcnode_tun_t batch(uint8_t n)
{
    rcnode_tun_t t;
    memset(&t, 0, sizeof t);
    t.ka = RCNODE_KA_STOP;
    t.ka_ms = 0xBEEFu;
    t.tag = 7u;
    t.n = n;
    for (unsigned k = 0; k < n; ++k) {
        t.f[k].id = 0x1FFFFF00u + k;
        t.f[k].dlc = (uint8_t)(k % 9u);
        for (unsigned d = 0; d < t.f[k].dlc; ++d) {
            t.f[k].data[d] = (uint8_t)(k * 16u + d);
        }
    }
    return t;
}

TEST_CASE(a_batch_of_1_and_of_18_frames_round_trips)
{
    static const uint8_t ns[2] = { 1u, 18u };
    for (unsigned i = 0; i < 2u; ++i) {
        rcnode_tun_t t = batch(ns[i]);
        uint8_t b[RCNODE_TUN_MAX];
        const size_t n = rcnode_enc_tun(&t, b, sizeof b);
        CHECK_EQ(n, 6u + 13u * ns[i]);
        CHECK_EQ(b[0], RCNODE_OP_SRV_TUN);
        rcnode_tun_t d;
        CHECK_EQ(rcnode_dec_tun(b, n, &d), RCNODE_OK);
        CHECK_EQ(d.n, ns[i]);
        CHECK_EQ(d.tag, 7u);
        CHECK_EQ(d.ka, RCNODE_KA_STOP);
        CHECK_EQ(d.ka_ms, 0xBEEFu);
        CHECK_EQ(memcmp(d.f, t.f, sizeof d.f[0] * ns[i]), 0);
    }
    CHECK_EQ(RCNODE_TUN_MAX, 240u);
    CHECK_EQ(RCNODE_OP_SRV_TUN, 0x1Fu);
    CHECK_EQ(RCNODE_T_SRV_TANS, 0x54u);
    CHECK_EQ(RCNODE_OP_SRV_ACCEPT, 0x23u);
}

TEST_CASE(every_dlc_0_to_8_round_trips_and_9_is_refused)
{
    for (uint8_t dlc = 0u; dlc <= 8u; ++dlc) {
        rcnode_tun_t t = batch(1u);
        t.f[0].dlc = dlc;
        memset(t.f[0].data, 0, 8u);
        memset(t.f[0].data, 0xA5, dlc);
        uint8_t b[RCNODE_TUN_MAX];
        const size_t n = rcnode_enc_tun(&t, b, sizeof b);
        CHECK_EQ(n, 19u);
        rcnode_tun_t d;
        CHECK_EQ(rcnode_dec_tun(b, n, &d), RCNODE_OK);
        CHECK_EQ(d.f[0].dlc, dlc);
        CHECK_EQ(memcmp(d.f[0].data, t.f[0].data, 8u), 0);
    }
    rcnode_tun_t t = batch(1u);
    t.f[0].dlc = 9u;
    uint8_t b[RCNODE_TUN_MAX];
    CHECK_EQ(rcnode_enc_tun(&t, b, sizeof b), 0u);
    t.f[0].dlc = 8u;
    CHECK_EQ(rcnode_enc_tun(&t, b, sizeof b), 19u);
    b[6 + 4] = 9u;
    rcnode_tun_t d;
    CHECK_EQ(rcnode_dec_tun(b, 19u, &d), RCNODE_ERR_RANGE);
}

TEST_CASE(bytes_past_the_dlc_go_out_as_0)
{
    rcnode_tun_t t = batch(1u);
    t.f[0].dlc = 2u;
    memset(t.f[0].data, 0xFF, 8u);
    uint8_t b[RCNODE_TUN_MAX];
    CHECK_EQ(rcnode_enc_tun(&t, b, sizeof b), 19u);
    CHECK_EQ(b[11], 0xFFu);
    CHECK_EQ(b[12], 0xFFu);
    for (unsigned k = 13u; k < 19u; ++k) {
        CHECK_EQ(b[k], 0u);
    }
}

TEST_CASE(n_0_and_n_19_are_refused)
{
    rcnode_tun_t t = batch(1u);
    t.n = 0u;
    uint8_t b[256];
    CHECK_EQ(rcnode_enc_tun(&t, b, sizeof b), 0u);
    t = batch(18u);
    t.n = 19u;
    CHECK_EQ(rcnode_enc_tun(&t, b, sizeof b), 0u);
    /* n 0 in a 6-byte write: its length is right, its n is not. */
    const uint8_t zero[6] = { RCNODE_OP_SRV_TUN, 0u, 0u, 0u, 1u, 0u };
    rcnode_tun_t d;
    CHECK_EQ(rcnode_dec_tun(zero, sizeof zero, &d), RCNODE_ERR_RANGE);
    /* n 19 in its full 253 bytes: longer than any write taken. */
    memset(b, 0, sizeof b);
    b[0] = RCNODE_OP_SRV_TUN;
    b[4] = 1u;
    b[5] = 19u;
    CHECK_EQ(rcnode_dec_tun(b, 6u + 13u * 19u, &d), RCNODE_ERR_LEN);
    /* n 19 in 240 bytes. */
    CHECK_EQ(rcnode_dec_tun(b, 240u, &d), RCNODE_ERR_RANGE);
    /* A length that is not 6 + 13n for its n, one byte short and long. */
    t = batch(2u);
    CHECK_EQ(rcnode_enc_tun(&t, b, sizeof b), 32u);
    CHECK_EQ(rcnode_dec_tun(b, 31u, &d), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_dec_tun(b, 33u, &d), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_dec_tun(b, 5u, &d), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_dec_tun(b, 0u, &d), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_dec_tun(NULL, 32u, &d), RCNODE_ERR_ARG);
    b[0] = RCNODE_OP_SRV_CMD;
    CHECK_EQ(rcnode_dec_tun(b, 32u, &d), RCNODE_ERR_TYPE);
}

TEST_CASE(tag_0_a_bad_flag_and_a_30_bit_identifier_are_refused)
{
    rcnode_tun_t t = batch(1u);
    uint8_t b[RCNODE_TUN_MAX];
    t.tag = 0u;
    CHECK_EQ(rcnode_enc_tun(&t, b, sizeof b), 0u);
    t.tag = 255u;
    t.ka = 0x02u;
    CHECK_EQ(rcnode_enc_tun(&t, b, sizeof b), 0u);
    t.ka = 0u;
    t.f[0].id = RCNODE_TUN_ID_MAX + 1u;
    CHECK_EQ(rcnode_enc_tun(&t, b, sizeof b), 0u);
    t.f[0].id = RCNODE_TUN_ID_MAX;
    CHECK_EQ(rcnode_enc_tun(&t, b, sizeof b), 19u);
    rcnode_tun_t d;
    b[4] = 0u;
    CHECK_EQ(rcnode_dec_tun(b, 19u, &d), RCNODE_ERR_RANGE);
    b[4] = 1u;
    b[1] = 0x80u;
    CHECK_EQ(rcnode_dec_tun(b, 19u, &d), RCNODE_ERR_RANGE);
    b[1] = 0u;
    b[9] = 0x20u;   /* identifier bit 29 */
    CHECK_EQ(rcnode_dec_tun(b, 19u, &d), RCNODE_ERR_RANGE);
    /* A buffer one byte short. */
    CHECK_EQ(rcnode_enc_tun(&t, b, 18u), 0u);
}

TEST_CASE(the_tag_wraps_from_255_to_1_and_never_gives_0)
{
    CHECK_EQ(rcnode_tun_tag_next(0u), 1u);
    CHECK_EQ(rcnode_tun_tag_next(1u), 2u);
    CHECK_EQ(rcnode_tun_tag_next(254u), 255u);
    CHECK_EQ(rcnode_tun_tag_next(255u), 1u);
    uint8_t tag = 0u;
    for (unsigned k = 0; k < 600u; ++k) {
        tag = rcnode_tun_tag_next(tag);
        CHECK(tag != 0u);
    }
}

TEST_CASE(a_243_byte_answer_fits_an_mtu_of_246_not_245)
{
    rcnode_tans_t a;
    memset(&a, 0, sizeof a);
    a.hdr.seq = 3u;
    a.hdr.t_node = 0x01020304u;
    a.tag = 9u;
    a.n = 18u;
    a.status = RCNODE_TUN_DONE;
    for (unsigned k = 0; k < 18u; ++k) {
        a.f[k].id = 0x100u + k;
        a.f[k].dlc = 8u;
        memset(a.f[k].data, (int)k, 8u);
    }
    uint8_t b[RCNODE_TANS_MAX];
    const size_t n = rcnode_enc_tans(&a, b, sizeof b);
    CHECK_EQ(n, 243u);
    CHECK_EQ(RCNODE_PKT_LONG, RCNODE_TANS_MAX);
    CHECK(rcnode_fits_mtu(246u, n));
    CHECK(!rcnode_fits_mtu(245u, n));
    CHECK_EQ(rcnode_tun_n_for_mtu(246u), 18u);
    CHECK_EQ(rcnode_tun_n_for_mtu(245u), 17u);
    CHECK(rcnode_fits_mtu(245u, rcnode_tans_len(17u)));
    CHECK_EQ(rcnode_tun_n_for_mtu(247u), 18u);
    CHECK_EQ(rcnode_tun_n_for_mtu(25u), 1u);
    CHECK_EQ(rcnode_tun_n_for_mtu(24u), 0u);
    CHECK_EQ(rcnode_tun_n_for_mtu(23u), 0u);
    rcnode_tans_t d;
    CHECK_EQ(rcnode_dec_tans(b, n, &d), RCNODE_OK);
    CHECK_EQ(d.hdr.seq, 3u);
    CHECK_EQ(d.hdr.t_node, 0x01020304u);
    CHECK_EQ(d.tag, 9u);
    CHECK_EQ(d.n, 18u);
    CHECK_EQ(memcmp(d.f, a.f, sizeof a.f), 0);
    CHECK_EQ(rcnode_enc_tans(&a, b, 242u), 0u);
}

TEST_CASE(the_answer_refuses_what_its_encoder_refuses)
{
    rcnode_tans_t a;
    memset(&a, 0, sizeof a);
    a.tag = 1u;
    a.status = RCNODE_TUN_BUSY;
    uint8_t b[RCNODE_TANS_MAX];
    CHECK_EQ(rcnode_enc_tans(&a, b, sizeof b), 9u);
    rcnode_tans_t d;
    CHECK_EQ(rcnode_dec_tans(b, 9u, &d), RCNODE_OK);
    CHECK_EQ(d.status, RCNODE_TUN_BUSY);
    CHECK_EQ(d.n, 0u);
    a.status = RCNODE_TUN_STATUS_MAX + 1u;
    CHECK_EQ(rcnode_enc_tans(&a, b, sizeof b), 0u);
    a.status = RCNODE_TUN_CLOSED;
    a.tag = 0u;
    CHECK_EQ(rcnode_enc_tans(&a, b, sizeof b), 0u);
    a.tag = 1u;
    a.n = 19u;
    CHECK_EQ(rcnode_enc_tans(&a, b, sizeof b), 0u);
    CHECK_EQ(rcnode_tans_len(19u), 0u);
    a.n = 1u;
    a.f[0].dlc = 9u;
    CHECK_EQ(rcnode_enc_tans(&a, b, sizeof b), 0u);
    a.f[0].dlc = 0u;
    CHECK_EQ(rcnode_enc_tans(&a, b, sizeof b), 22u);
    CHECK_EQ(rcnode_dec_tans(b, 21u, &d), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_dec_tans(b, 8u, &d), RCNODE_ERR_LEN);
    b[8] = 6u;
    CHECK_EQ(rcnode_dec_tans(b, 22u, &d), RCNODE_ERR_RANGE);
    b[8] = 0u;
    b[7] = 19u;
    CHECK_EQ(rcnode_dec_tans(b, 22u, &d), RCNODE_ERR_RANGE);
    b[0] = RCNODE_T_SRV_WIN;
    CHECK_EQ(rcnode_dec_tans(b, 22u, &d), RCNODE_ERR_TYPE);
    CHECK_EQ(rcnode_dec_tans(NULL, 22u, &d), RCNODE_ERR_ARG);
}

TEST_CASE(the_tunnel_is_not_an_ordinary_control_write)
{
    rcnode_tun_t t = batch(1u);
    uint8_t b[RCNODE_TUN_MAX];
    const size_t n = rcnode_enc_tun(&t, b, sizeof b);
    rcnode_ctl_t c;
    CHECK_EQ(rcnode_dec_ctl(b, n, &c), RCNODE_ERR_TYPE);
    /* ACCEPT is: one byte. */
    const uint8_t acc[1] = { RCNODE_OP_SRV_ACCEPT };
    CHECK_EQ(rcnode_dec_ctl(acc, 1u, &c), RCNODE_OK);
    CHECK_EQ(c.op, RCNODE_OP_SRV_ACCEPT);
    const uint8_t acc2[2] = { RCNODE_OP_SRV_ACCEPT, 0u };
    CHECK_EQ(rcnode_dec_ctl(acc2, 2u, &c), RCNODE_ERR_LEN);
    rcnode_ctl_t e;
    memset(&e, 0, sizeof e);
    e.op = RCNODE_OP_SRV_ACCEPT;
    uint8_t o[RCNODE_CTL_MAX];
    CHECK_EQ(rcnode_enc_ctl(&e, o, sizeof o), 1u);
    /* The generic decoder has no length for the variable answer. */
    CHECK_EQ(rcnode_len(RCNODE_T_SRV_TANS), 0u);
}

int main(void)
{
    RUN(a_batch_of_1_and_of_18_frames_round_trips);
    RUN(every_dlc_0_to_8_round_trips_and_9_is_refused);
    RUN(bytes_past_the_dlc_go_out_as_0);
    RUN(n_0_and_n_19_are_refused);
    RUN(tag_0_a_bad_flag_and_a_30_bit_identifier_are_refused);
    RUN(the_tag_wraps_from_255_to_1_and_never_gives_0);
    RUN(a_243_byte_answer_fits_an_mtu_of_246_not_245);
    RUN(the_answer_refuses_what_its_encoder_refuses);
    RUN(the_tunnel_is_not_an_ordinary_control_write);
    return test_summary("rcnode_tun");
}
