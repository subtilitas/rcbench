/**
 * @file
 * @brief The panel's joiner of a long STREAM notification
 *         (shared/ui/node_link/srv_win.c) on RCNODE_T_SRV_PAGE (rcnode_sub.h),
 *         14 + 2n bytes: its length taken from the register count in byte 10,
 *         at n = 0, at the most one slice holds (13, 40 bytes), one past it
 *         (14, 42 bytes), at the most (32, 78 bytes), and with a corrupt count:
 *         over 32, or a count that names fewer bytes than the notification
 *         carries.
 *
 * The failure this is about: a page sized by its type alone (no fixed
 * length) passes as its first 40 bytes and never decodes from 14
 * registers on, or a corrupt count joins bytes that are not one packet.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "rcnode_sub.h"
#include "rcnode_tun.h"
#include "srv_win.h"
#include "../../shared/ui/node_link/srv_win_test.h"

#include <stdint.h>
#include <string.h>

/** The notifications cut, numbered. */
static uint16_t s_note;

/** A DATA page of slot 1 with @p n registers 0x1000 + k; its length. */
static size_t page_bytes(uint8_t n, uint8_t *b, size_t cap)
{
    rcnode_page_t p;
    memset(&p, 0, sizeof p);
    p.slot = 1u;
    p.status = n == 0u ? RCNODE_SUB_ENDED : RCNODE_SUB_DATA;
    p.page = 0x21u;
    p.off = 0u;
    p.n = n;
    p.age_ms = 25u;
    for (unsigned k = 0; k < n; ++k) {
        p.regs[k] = (uint16_t)(0x1000u + k);
    }
    return rcnode_enc_page(&p, b, cap);
}

/**
 * Feed @p len bytes as the panel's host cuts them; the packets handed out
 * that decode as a page, the last in @p last.
 */
static int feed_cut(srv_asm_t *a, const uint8_t *b, size_t len,
                    rcnode_page_t *last)
{
    int got = 0;
    ++s_note;
    for (size_t at = 0; at < len; at += SRV_WIN_SLICE) {
        const size_t n = len - at < SRV_WIN_SLICE ? len - at : SRV_WIN_SLICE;
        const uint8_t *out = NULL;
        size_t on = 0u;
        if (srv_asm_feed(a, b + at, n, (uint16_t)at, s_note, &out, &on)
            && rcnode_dec_page(out, on, last) == RCNODE_OK) {
            ++got;
        }
    }
    return got;
}

TEST_CASE(a_page_s_length_comes_from_its_register_count)
{
    uint8_t b[RCNODE_PAGE_MAX];
    const struct { uint8_t n; size_t len; } k[] = {
        { 0u, 14u }, { 1u, 16u }, { 13u, 40u }, { 14u, 42u }, { 32u, 78u },
    };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        CHECK_EQ(page_bytes(k[i].n, b, sizeof b), k[i].len);
        CHECK_EQ(srv_asm_len(b, k[i].len < SRV_WIN_SLICE ? k[i].len
                                                         : SRV_WIN_SLICE),
                 k[i].len);
    }
    /* The count not in the slice, a count over 32: no length. */
    CHECK_EQ(srv_asm_len(b, 10u), 0u);
    b[10] = 33u;
    CHECK_EQ(srv_asm_len(b, SRV_WIN_SLICE), 0u);
    b[10] = 0xFFu;
    CHECK_EQ(srv_asm_len(b, SRV_WIN_SLICE), 0u);
    CHECK_EQ(srv_asm_len(NULL, 40u), 0u);
    CHECK_EQ(srv_asm_len(b, 0u), 0u);
    /* The other types as before: a fixed length, SRV_TANS by byte 7. */
    b[0] = RCNODE_T_SRV_WIN;
    CHECK_EQ(srv_asm_len(b, 1u), RCNODE_SRV_WIN_LEN);
    b[0] = RCNODE_T_SRV_TANS;
    b[7] = 2u;
    CHECK_EQ(srv_asm_len(b, 8u), rcnode_tans_len(2u));
    CHECK_EQ(srv_asm_len(b, 7u), 0u);
    b[0] = 0x7Fu;
    CHECK_EQ(srv_asm_len(b, SRV_WIN_SLICE), 0u);
}

TEST_CASE(pages_of_0_13_14_and_32_registers_come_through_whole)
{
    const uint8_t ns[] = { 0u, 13u, 14u, 32u };
    for (size_t i = 0; i < sizeof ns; ++i) {
        srv_asm_t a;
        srv_asm_init(&a);
        uint8_t b[RCNODE_PAGE_MAX];
        const size_t len = page_bytes(ns[i], b, sizeof b);
        rcnode_page_t p;
        memset(&p, 0, sizeof p);
        CHECK_EQ(feed_cut(&a, b, len, &p), 1);
        CHECK_EQ(p.n, ns[i]);
        CHECK_EQ(p.slot, 1u);
        CHECK_EQ(p.page, 0x21u);
        CHECK_EQ(p.age_ms, 25u);
        if (ns[i] != 0u) {
            CHECK_EQ(p.regs[0], 0x1000u);
            CHECK_EQ(p.regs[ns[i] - 1u], (uint16_t)(0x1000u + ns[i] - 1u));
        }
        /* Joined only past one slice. */
        CHECK_EQ(a.joined, len > SRV_WIN_SLICE ? 1u : 0u);
        CHECK_EQ(a.broken, 0u);
    }
}

TEST_CASE(a_corrupt_count_joins_nothing_and_the_next_page_comes_through)
{
    uint8_t good[RCNODE_PAGE_MAX];
    const size_t glen = page_bytes(32u, good, sizeof good);
    /* A count over 32: the first slice goes to the decoder as it is and is
     * refused; the second, past offset 0, starts nothing. */
    srv_asm_t a;
    srv_asm_init(&a);
    uint8_t b[RCNODE_PAGE_MAX];
    memcpy(b, good, glen);
    b[10] = 33u;
    rcnode_page_t p;
    CHECK_EQ(feed_cut(&a, b, glen, &p), 0);
    CHECK_EQ(a.joined, 0u);
    CHECK_EQ(a.have, 0u);
    /* A count of 20 (54 bytes) in a notification of 78: the second slice
     * is 38 bytes where 14 are left, so the part goes. */
    memcpy(b, good, glen);
    b[10] = 20u;
    CHECK_EQ(feed_cut(&a, b, glen, &p), 0);
    CHECK_EQ(a.joined, 0u);
    CHECK_EQ(a.broken, 1u);
    /* A count of 31 (76 bytes), 2 short of the notification: the same. */
    memcpy(b, good, glen);
    b[10] = 31u;
    CHECK_EQ(feed_cut(&a, b, glen, &p), 0);
    CHECK_EQ(a.broken, 2u);
    /* A count of 32 (78 bytes) in a notification of 42: 2 bytes come
     * where 38 are left. */
    const size_t slen = page_bytes(14u, b, sizeof b);
    b[10] = 32u;
    CHECK_EQ(feed_cut(&a, b, slen, &p), 0);
    CHECK_EQ(a.broken, 3u);
    /* The next whole page still comes through. */
    memset(&p, 0, sizeof p);
    CHECK_EQ(feed_cut(&a, good, glen, &p), 1);
    CHECK_EQ(p.n, 32u);
}

int main(void)
{
    RUN(a_page_s_length_comes_from_its_register_count);
    RUN(pages_of_0_13_14_and_32_registers_come_through_whole);
    RUN(a_corrupt_count_joins_nothing_and_the_next_page_comes_through);
    return test_summary("srv_win_page");
}
