/**
 * @file test_bleota.c
 * @brief protocols/bleota's codec at its limits: every control write and
 *        notification round-trips, every wrong length and unknown kind is
 *        refused, a CREDIT whose limit lies before its next offset and a
 *        FAIL code past the last are refused, and a chunk's length and the
 *        MTU's chunk size hold at both ends; the image head is checked
 *        field by field; random writes decode only
 *        to their own bytes, and the device side takes them without a read
 *        or write outside its buffers.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <string.h>

#include "greatest.h"
#include "bleota.h"
#include "bleota_head.h"

TEST_CASE(the_uuids_share_the_base_and_differ_in_their_first_byte)
{
    CHECK_EQ(bleota_uuid_svc[0], 0x00);
    CHECK_EQ(bleota_uuid_ctrl[0], 0x01);
    CHECK_EQ(bleota_uuid_data[0], 0x02);
    CHECK_EQ(bleota_uuid_svc[15], 0x70);
    CHECK(memcmp(bleota_uuid_svc + 1, bleota_uuid_data + 1, 15) == 0);
}

TEST_CASE(begin_round_trips_at_the_largest_values)
{
    uint8_t b[BLEOTA_LEN_BEGIN];
    const uint16_t ver[3] = { 65535u, 0u, 65535u };
    CHECK_EQ(bleota_begin_encode(BLEOTA_KIND_NODE_BAL, 0xFFFFFFFFu, ver,
                                 BLEOTA_F_REINSTALL, b), BLEOTA_LEN_BEGIN);
    bleota_ctrl_t c;
    CHECK(bleota_ctrl_decode(b, sizeof b, &c));
    CHECK_EQ(c.op, BLEOTA_OP_BEGIN);
    CHECK_EQ(c.proto, BLEOTA_PROTO);
    CHECK_EQ(c.kind, BLEOTA_KIND_NODE_BAL);
    CHECK_EQ(c.flags, BLEOTA_F_REINSTALL);
    CHECK_EQ(c.size, 0xFFFFFFFFu);
    CHECK_EQ(c.ver[0], 65535);
    CHECK_EQ(c.ver[1], 0);
    CHECK_EQ(c.ver[2], 65535);
    CHECK(!bleota_ctrl_decode(b, sizeof b - 1u, &c));
    uint8_t longer[BLEOTA_LEN_BEGIN + 1u];
    memcpy(longer, b, sizeof b);
    longer[BLEOTA_LEN_BEGIN] = 0u;
    CHECK(!bleota_ctrl_decode(longer, sizeof longer, &c));
    CHECK_EQ(bleota_begin_encode(1u, 1u, NULL, 0u, b), 0u);
    CHECK_EQ(bleota_begin_encode(1u, 1u, ver, 0u, NULL), 0u);
}

TEST_CASE(hash_carries_each_half_and_refuses_a_third_part)
{
    uint8_t sha[32];
    for (unsigned i = 0; i < 32u; ++i) {
        sha[i] = (uint8_t)(0xA0u + i);
    }
    uint8_t b[BLEOTA_LEN_HASH];
    bleota_ctrl_t c;
    for (uint8_t part = 0; part < 2u; ++part) {
        CHECK_EQ(bleota_hash_encode(sha, part, b), BLEOTA_LEN_HASH);
        CHECK(bleota_ctrl_decode(b, sizeof b, &c));
        CHECK_EQ(c.op, BLEOTA_OP_HASH);
        CHECK_EQ(c.part, part);
        CHECK(memcmp(c.half, sha + 16u * part, 16u) == 0);
    }
    CHECK_EQ(bleota_hash_encode(sha, 2u, b), 0u);
    b[1] = 2u;
    CHECK(!bleota_ctrl_decode(b, sizeof b, &c));
    b[1] = 1u;
    CHECK(!bleota_ctrl_decode(b, sizeof b - 1u, &c));
}

TEST_CASE(the_one_byte_ops_take_one_byte_and_nothing_else)
{
    uint8_t b[2] = { 0, 0 };
    bleota_ctrl_t c;
    const uint8_t ops[3] = { BLEOTA_OP_END, BLEOTA_OP_ABORT, BLEOTA_OP_POLL };
    for (unsigned i = 0; i < 3u; ++i) {
        CHECK_EQ(bleota_op_encode(ops[i], b), 1u);
        CHECK(bleota_ctrl_decode(b, 1u, &c));
        CHECK_EQ(c.op, ops[i]);
        CHECK(!bleota_ctrl_decode(b, 2u, &c));
    }
    CHECK_EQ(bleota_op_encode(BLEOTA_OP_BEGIN, b), 0u);
    CHECK_EQ(bleota_op_encode(0x06u, b), 0u);
    b[0] = 0x00u;
    CHECK(!bleota_ctrl_decode(b, 1u, &c));
    b[0] = 0x06u;
    CHECK(!bleota_ctrl_decode(b, 1u, &c));
    CHECK(!bleota_ctrl_decode(b, 0u, &c));
    CHECK(!bleota_ctrl_decode(NULL, 1u, &c));
}

TEST_CASE(a_notification_round_trips_and_its_limits_hold)
{
    bleota_status_t s = { .ev = BLEOTA_EV_CREDIT, .code = 0u,
                          .next = 0xFFFFFFF0u, .limit = 0xFFFFFFFFu,
                          .secs = 65535u };
    uint8_t b[BLEOTA_LEN_STATUS];
    CHECK_EQ(bleota_status_encode(&s, b), BLEOTA_LEN_STATUS);
    bleota_status_t r;
    CHECK(bleota_status_decode(b, sizeof b, &r));
    CHECK_EQ(r.ev, BLEOTA_EV_CREDIT);
    CHECK_EQ(r.next, 0xFFFFFFF0u);
    CHECK_EQ(r.limit, 0xFFFFFFFFu);
    CHECK_EQ(r.secs, 65535);
    CHECK(!bleota_status_decode(b, sizeof b - 1u, &r));
    /* A limit before the next offset is no credit; equal is. */
    s.limit = s.next - 1u;
    (void)bleota_status_encode(&s, b);
    CHECK(!bleota_status_decode(b, sizeof b, &r));
    s.limit = s.next;
    (void)bleota_status_encode(&s, b);
    CHECK(bleota_status_decode(b, sizeof b, &r));
    CHECK_EQ(r.code, BLEOTA_CREDIT_ROUTINE);
    /* CREDIT's code: routine or the gap mark, nothing past it. */
    s.code = BLEOTA_CREDIT_GAP;
    (void)bleota_status_encode(&s, b);
    CHECK(bleota_status_decode(b, sizeof b, &r));
    CHECK_EQ(r.code, BLEOTA_CREDIT_GAP);
    s.code = BLEOTA_CREDIT_GAP + 1u;
    (void)bleota_status_encode(&s, b);
    CHECK(!bleota_status_decode(b, sizeof b, &r));
    /* FAIL's code up to the last defined one. */
    s.ev = BLEOTA_EV_FAIL;
    s.code = BLEOTA_E_MAX;
    (void)bleota_status_encode(&s, b);
    CHECK(bleota_status_decode(b, sizeof b, &r));
    CHECK_EQ(r.code, BLEOTA_E_MAX);
    s.code = BLEOTA_E_MAX + 1u;
    (void)bleota_status_encode(&s, b);
    CHECK(!bleota_status_decode(b, sizeof b, &r));
    /* Events outside WAIT to FAIL. */
    s.ev = BLEOTA_EV_WAIT - 1u;
    CHECK_EQ(bleota_status_encode(&s, b), 0u);
    b[0] = BLEOTA_EV_FAIL + 1u;
    CHECK(!bleota_status_decode(b, sizeof b, &r));
    b[0] = BLEOTA_EV_WAIT - 1u;
    CHECK(!bleota_status_decode(b, sizeof b, &r));
    CHECK(!bleota_status_decode(NULL, sizeof b, &r));
}

TEST_CASE(a_chunk_holds_one_to_240_image_bytes)
{
    uint8_t b[BLEOTA_CHUNK_HDR + BLEOTA_CHUNK_MAX + 1u];
    memset(b, 0x5A, sizeof b);
    bleota_chunk_header(0x01020304u, b);
    uint32_t off = 0;
    const uint8_t *p = NULL;
    uint16_t len = 0;
    CHECK(!bleota_chunk_decode(b, BLEOTA_CHUNK_HDR, &off, &p, &len));
    CHECK(bleota_chunk_decode(b, BLEOTA_CHUNK_HDR + 1u, &off, &p, &len));
    CHECK_EQ(off, 0x01020304u);
    CHECK_EQ(len, 1);
    CHECK(p == b + BLEOTA_CHUNK_HDR);
    CHECK(bleota_chunk_decode(b, BLEOTA_CHUNK_HDR + BLEOTA_CHUNK_MAX, &off,
                              &p, &len));
    CHECK_EQ(len, BLEOTA_CHUNK_MAX);
    CHECK(!bleota_chunk_decode(b, sizeof b, &off, &p, &len));
    CHECK(!bleota_chunk_decode(NULL, 8u, &off, &p, &len));
}

TEST_CASE(the_chunk_fills_the_mtu_up_to_240_bytes)
{
    CHECK_EQ(bleota_chunk_bytes(0u), 16);
    CHECK_EQ(bleota_chunk_bytes(22u), 16);
    CHECK_EQ(bleota_chunk_bytes(BLEOTA_MTU_MIN), 16);
    CHECK_EQ(bleota_chunk_bytes(100u), 93);
    CHECK_EQ(bleota_chunk_bytes(BLEOTA_MTU - 1u), BLEOTA_CHUNK_MAX - 1u);
    CHECK_EQ(bleota_chunk_bytes(BLEOTA_MTU), BLEOTA_CHUNK_MAX);
    CHECK_EQ(bleota_chunk_bytes(517u), BLEOTA_CHUNK_MAX);
    CHECK_EQ(BLEOTA_CHUNK_HDR + BLEOTA_CHUNK_MAX + 3u, BLEOTA_MTU);
}

/**
 * @brief xorshift32: the fuzz's numbers, the same on every run.
 * @param s the state
 * @return the next number
 */
static uint32_t rnd(uint32_t *s)
{
    uint32_t x = *s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x;
}

/**
 * @brief Re-encode a decoded control write.
 * @param c   the write
 * @param out BLEOTA_CTRL_MAX bytes
 * @return its length, 0 when the encoders do not give this form
 */
static size_t ctrl_encode(const bleota_ctrl_t *c, uint8_t *out)
{
    if (c->op == BLEOTA_OP_BEGIN) {
        return c->proto == BLEOTA_PROTO
            ? bleota_begin_encode(c->kind, c->size, c->ver, c->flags, out)
            : 0u;
    }
    if (c->op == BLEOTA_OP_HASH) {
        uint8_t sha[32];
        memset(sha, 0, sizeof sha);
        memcpy(sha + (size_t)16u * c->part, c->half, 16u);
        const size_t n = bleota_hash_encode(sha, c->part, out);
        return n;
    }
    return bleota_op_encode(c->op, out);
}

TEST_CASE(random_writes_decode_only_to_their_own_bytes)
{
    /* Each write is a heap block of exactly its length, so a read past it
     * is a fault under AddressSanitizer.  The same bytes go to a device as
     * CTRL and as DATA, with its key toggled at random. */
    static uint8_t ring[BLEOTA_WINDOW];
    const bleota_dev_cfg_t cfg = { BLEOTA_KIND_DIAL, BLEOTA_CONFIRM_HOLD,
                                   4096u, { 0u, 23u, 12u }, 9u };
    bleota_dev_t d;
    CHECK(bleota_dev_init(&d, &cfg, ring, sizeof ring));
    uint32_t seed = 0x6D2B79F5u;
    uint32_t now = 0u;
    unsigned bad = 0;
    unsigned ctrl = 0;
    for (unsigned i = 0; i < 200000u; ++i) {
        /* A quarter of the writes get a control write's length. */
        static const size_t lens[3] = { BLEOTA_LEN_OP, BLEOTA_LEN_BEGIN,
                                        BLEOTA_LEN_HASH };
        const size_t len = (rnd(&seed) & 3u) == 0u
            ? lens[rnd(&seed) % 3u]
            : rnd(&seed) % (BLEOTA_CHUNK_HDR + BLEOTA_CHUNK_MAX + 3u);
        uint8_t *b = malloc(len == 0u ? 1u : len);
        REQUIRE_ALLOC(b);
        for (size_t k = 0; k < len; ++k) {
            b[k] = (uint8_t)rnd(&seed);
        }
        if (len > 0u && (rnd(&seed) & 3u) != 0u) {
            b[0] = (uint8_t)(1u + rnd(&seed) % 5u);
        }
        if (len == BLEOTA_LEN_BEGIN && (rnd(&seed) & 1u) != 0u) {
            b[1] = BLEOTA_PROTO;
            b[2] = (uint8_t)(rnd(&seed) % 4u);
            b[3] &= 1u;
            b[6] = b[7] = 0u;
        }
        bleota_ctrl_t c;
        uint8_t again[BLEOTA_LEN_STATUS + BLEOTA_CTRL_MAX];
        if (bleota_ctrl_decode(b, len, &c)) {
            ++ctrl;
            const size_t n = ctrl_encode(&c, again);
            if ((n != 0u || c.op != BLEOTA_OP_BEGIN)
                && (n != len || memcmp(again, b, len) != 0)) {
                ++bad;
            }
        }
        bleota_status_t s;
        if (bleota_status_decode(b, len, &s)
            && (bleota_status_encode(&s, again) != len
                || memcmp(again, b, len) != 0)) {
            ++bad;
        }
        uint32_t off = 0;
        const uint8_t *p = NULL;
        uint16_t got = 0;
        if (bleota_chunk_decode(b, len, &off, &p, &got)
            && (p != b + BLEOTA_CHUNK_HDR
                || got != len - BLEOTA_CHUNK_HDR)) {
            ++bad;
        }
        now += rnd(&seed) % 700u;
        bleota_dev_key(&d, (rnd(&seed) & 7u) == 0u, now);
        if ((rnd(&seed) & 1u) != 0u) {
            bleota_dev_ctrl(&d, b, len, now);
        } else {
            bleota_dev_data(&d, b, len, now);
        }
        free(b);
        uint8_t out[BLEOTA_LEN_STATUS];
        while (bleota_dev_status(&d, out)) {
            bleota_status_t st;
            if (!bleota_status_decode(out, sizeof out, &st)) {
                ++bad;
            }
        }
        uint8_t w[BLEOTA_WINDOW];
        uint8_t digest[32];
        switch (bleota_dev_poll(&d, now)) {
        case BLEOTA_DO_OPEN:
            bleota_dev_opened(&d, (rnd(&seed) & 7u) != 0u, now);
            break;
        case BLEOTA_DO_WRITE:
            (void)bleota_dev_take(&d, w, sizeof w);
            bleota_dev_written(&d, true, now);
            break;
        case BLEOTA_DO_VERIFY:
            memset(digest, 0, sizeof digest);
            (void)bleota_dev_verify(&d, digest, now);
            break;
        case BLEOTA_DO_INSTALL:
            bleota_dev_installed(&d, false, BLEOTA_E_IMAGE, now);
            break;
        case BLEOTA_DO_CLOSE:
            bleota_dev_closed(&d);
            break;
        default:
            break;
        }
        if (d.wr > d.rx || d.rx > d.size || d.rx - d.wr > sizeof ring) {
            ++bad;
        }
    }
    CHECK_EQ(bad, 0u);
    CHECK(ctrl > 10000u);
}

TEST_CASE(the_c6_and_s3_power_images_do_not_cross)
{
    uint8_t c6[BLEOTA_HEAD_LEN];
    uint8_t s3[BLEOTA_HEAD_LEN];
    test_head_write(c6, TEST_CHIP_C6, BLEOTA_KIND_NODE_POWER);
    test_head_write(s3, TEST_CHIP_S3, BLEOTA_KIND_NODE_POWER_S3);
    CHECK_EQ(bleota_head_check(c6, sizeof c6, TEST_CHIP_C6,
                               BLEOTA_KIND_NODE_POWER), BLEOTA_OK);
    CHECK_EQ(bleota_head_check(s3, sizeof s3, TEST_CHIP_S3,
                               BLEOTA_KIND_NODE_POWER_S3), BLEOTA_OK);
    /* The display node takes no C6 image, the C6 node no display one. */
    CHECK_EQ(bleota_head_check(c6, sizeof c6, TEST_CHIP_S3,
                               BLEOTA_KIND_NODE_POWER_S3), BLEOTA_E_KIND);
    CHECK_EQ(bleota_head_check(s3, sizeof s3, TEST_CHIP_C6,
                               BLEOTA_KIND_NODE_POWER), BLEOTA_E_KIND);
    /* The chip alone or the role alone refuses as well. */
    test_head_write(c6, TEST_CHIP_C6, BLEOTA_KIND_NODE_POWER_S3);
    CHECK_EQ(bleota_head_check(c6, sizeof c6, TEST_CHIP_C6,
                               BLEOTA_KIND_NODE_POWER), BLEOTA_E_KIND);
    test_head_write(s3, TEST_CHIP_S3, BLEOTA_KIND_NODE_POWER);
    CHECK_EQ(bleota_head_check(s3, sizeof s3, TEST_CHIP_S3,
                               BLEOTA_KIND_NODE_POWER_S3), BLEOTA_E_KIND);
}

TEST_CASE(the_ws185_and_the_display_node_images_do_not_cross)
{
    uint8_t ws[BLEOTA_HEAD_LEN];
    uint8_t s3[BLEOTA_HEAD_LEN];
    test_head_write(ws, TEST_CHIP_S3, BLEOTA_KIND_NODE_WS185);
    test_head_write(s3, TEST_CHIP_S3, BLEOTA_KIND_NODE_POWER_S3);
    CHECK_EQ(BLEOTA_KIND_NODE_WS185, 6u);
    CHECK_EQ(bleota_head_check(ws, sizeof ws, TEST_CHIP_S3,
                               BLEOTA_KIND_NODE_WS185), BLEOTA_OK);
    /* Both are ESP32-S3 node images: the kind alone keeps them apart. */
    CHECK_EQ(bleota_head_check(ws, sizeof ws, TEST_CHIP_S3,
                               BLEOTA_KIND_NODE_POWER_S3), BLEOTA_E_KIND);
    CHECK_EQ(bleota_head_check(s3, sizeof s3, TEST_CHIP_S3,
                               BLEOTA_KIND_NODE_WS185), BLEOTA_E_KIND);
    CHECK_EQ(bleota_head_check(ws, sizeof ws, TEST_CHIP_S3,
                               BLEOTA_KIND_DIAL_K518), BLEOTA_E_KIND);
}

TEST_CASE(kind_7_stays_the_discontinued_c6147s)
{
    uint8_t c6147[BLEOTA_HEAD_LEN];
    uint8_t c6[BLEOTA_HEAD_LEN];
    test_head_write(c6147, TEST_CHIP_C6, BLEOTA_KIND_NODE_C6147);
    test_head_write(c6, TEST_CHIP_C6, BLEOTA_KIND_NODE_POWER);
    /* The number is reserved: a node in use takes this kind and no other,
     * and no other board's image has it. */
    CHECK_EQ(BLEOTA_KIND_NODE_C6147, 7u);
    CHECK_EQ(bleota_head_check(c6147, sizeof c6147, TEST_CHIP_C6,
                               BLEOTA_KIND_NODE_C6147), BLEOTA_OK);
    /* The C6-Zero's power node and the C6-1.47 are both ESP32-C6 node
     * images: the kind alone keeps them apart. */
    CHECK_EQ(bleota_head_check(c6147, sizeof c6147, TEST_CHIP_C6,
                               BLEOTA_KIND_NODE_POWER), BLEOTA_E_KIND);
    CHECK_EQ(bleota_head_check(c6, sizeof c6, TEST_CHIP_C6,
                               BLEOTA_KIND_NODE_C6147), BLEOTA_E_KIND);
    CHECK_EQ(bleota_head_check(c6147, sizeof c6147, TEST_CHIP_C6,
                               BLEOTA_KIND_NODE_BAL), BLEOTA_E_KIND);
    /* Not for the 1.85, whose chip is the ESP32-S3. */
    CHECK(bleota_head_check(c6147, sizeof c6147, TEST_CHIP_S3,
                            BLEOTA_KIND_NODE_WS185) != BLEOTA_OK);
}

TEST_CASE(the_ws169_image_is_kind_8_and_crosses_with_no_other_s3_image)
{
    static const uint8_t k_other[] = { BLEOTA_KIND_DIAL,
                                       BLEOTA_KIND_NODE_POWER_S3,
                                       BLEOTA_KIND_DIAL_K518,
                                       BLEOTA_KIND_NODE_WS185,
                                       BLEOTA_KIND_NODE_C6147 };
    uint8_t ws[BLEOTA_HEAD_LEN];
    uint8_t h[BLEOTA_HEAD_LEN];
    test_head_write(ws, TEST_CHIP_S3, BLEOTA_KIND_NODE_WS169);
    CHECK_EQ(BLEOTA_KIND_NODE_WS169, 8u);
    CHECK_EQ(BLEOTA_KIND_MAX, BLEOTA_KIND_NODE_WS169);
    CHECK_EQ(bleota_head_check(ws, sizeof ws, TEST_CHIP_S3,
                               BLEOTA_KIND_NODE_WS169), BLEOTA_OK);
    for (size_t i = 0u; i < sizeof k_other; ++i) {
        CHECK_EQ(bleota_head_check(ws, sizeof ws, TEST_CHIP_S3, k_other[i]),
                 BLEOTA_E_KIND);
        test_head_write(h, TEST_CHIP_S3, k_other[i]);
        CHECK_EQ(bleota_head_check(h, sizeof h, TEST_CHIP_S3,
                                   BLEOTA_KIND_NODE_WS169), BLEOTA_E_KIND);
    }
}

TEST_CASE(the_head_check_takes_only_this_chip_and_this_role)
{
    uint8_t h[BLEOTA_HEAD_LEN + 1u];
    test_head_write(h, TEST_CHIP_C6, BLEOTA_KIND_NODE_BAL);
    CHECK_EQ(bleota_head_check(h, BLEOTA_HEAD_LEN, TEST_CHIP_C6,
                               BLEOTA_KIND_NODE_BAL), BLEOTA_OK);
    CHECK_EQ(bleota_head_check(h, BLEOTA_HEAD_LEN + 1u, TEST_CHIP_C6,
                               BLEOTA_KIND_NODE_BAL), BLEOTA_OK);
    CHECK_EQ(bleota_head_check(h, BLEOTA_HEAD_LEN - 1u, TEST_CHIP_C6,
                               BLEOTA_KIND_NODE_BAL), BLEOTA_E_IMAGE);
    CHECK_EQ(bleota_head_check(h, BLEOTA_HEAD_LEN, TEST_CHIP_C6,
                               BLEOTA_KIND_NODE_POWER), BLEOTA_E_KIND);
    CHECK_EQ(bleota_head_check(h, BLEOTA_HEAD_LEN, TEST_CHIP_S3,
                               BLEOTA_KIND_NODE_BAL), BLEOTA_E_KIND);
    CHECK_EQ(bleota_head_check(NULL, BLEOTA_HEAD_LEN, TEST_CHIP_C6,
                               BLEOTA_KIND_NODE_BAL), BLEOTA_E_IMAGE);
    /* Each field broken alone. */
    static const struct {
        size_t  at;
        uint8_t code;
    } k_bytes[] = {
        { 0u, BLEOTA_E_IMAGE },                       /* image magic */
        { 1u, BLEOTA_E_IMAGE },                       /* segment count 0 */
        { BLEOTA_HEAD_CHIP + 1u, BLEOTA_E_KIND },     /* chip's high byte */
        { BLEOTA_HEAD_DESC + 3u, BLEOTA_E_IMAGE },    /* app desc magic */
        { BLEOTA_HEAD_ROLE, BLEOTA_E_IMAGE },         /* role magic */
        { BLEOTA_HEAD_ROLE + 3u, BLEOTA_E_IMAGE },
        { BLEOTA_HEAD_ROLE + 5u, BLEOTA_E_IMAGE },    /* role's protocol */
    };
    for (size_t k = 0; k < sizeof k_bytes / sizeof k_bytes[0]; ++k) {
        test_head_write(h, TEST_CHIP_C6, BLEOTA_KIND_NODE_BAL);
        h[k_bytes[k].at] = k_bytes[k].at == 1u
                               ? 0u : (uint8_t)(h[k_bytes[k].at] ^ 0x01u);
        CHECK_EQ(bleota_head_check(h, BLEOTA_HEAD_LEN, TEST_CHIP_C6,
                                   BLEOTA_KIND_NODE_BAL), k_bytes[k].code);
    }
    /* The role's reserved bytes are not read. */
    test_head_write(h, TEST_CHIP_S3, BLEOTA_KIND_DIAL);
    h[BLEOTA_HEAD_ROLE + 6u] = 0xFFu;
    CHECK_EQ(bleota_head_check(h, BLEOTA_HEAD_LEN, TEST_CHIP_S3,
                               BLEOTA_KIND_DIAL), BLEOTA_OK);
}

int main(void)
{
    RUN(the_uuids_share_the_base_and_differ_in_their_first_byte);
    RUN(begin_round_trips_at_the_largest_values);
    RUN(hash_carries_each_half_and_refuses_a_third_part);
    RUN(the_one_byte_ops_take_one_byte_and_nothing_else);
    RUN(a_notification_round_trips_and_its_limits_hold);
    RUN(a_chunk_holds_one_to_240_image_bytes);
    RUN(the_chunk_fills_the_mtu_up_to_240_bytes);
    RUN(random_writes_decode_only_to_their_own_bytes);
    RUN(the_ws185_and_the_display_node_images_do_not_cross);
    RUN(kind_7_stays_the_discontinued_c6147s);
    RUN(the_ws169_image_is_kind_8_and_crosses_with_no_other_s3_image);
    RUN(the_head_check_takes_only_this_chip_and_this_role);
    RUN(the_c6_and_s3_power_images_do_not_cross);
    return test_summary("bleota");
}
