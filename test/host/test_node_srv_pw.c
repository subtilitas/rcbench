/**
 * @file
 * @brief The screen's switch of the rail and the ports
 *        (firmware/node/main/servo/node_srv_pw.c) against a fake IOmcu: board 3's
 *        RAIL ON through the PD mini, the OFFs, the refusals and the drops.
 *
 * The failures this is about: a RAIL 1 before the PD mini is at its
 * voltage, a PD mini left on after its RAIL ON failed, a PD mini the panel
 * switched on switched off by the screen's RAIL OFF, a PORT_WANT written
 * from a stale copy, an ON that outlives a STOP, a loss or an OFF, and an
 * OFF that holds the all-off writes back, and a refused OFF taken as done.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_power.h"
#include "link_pages_supply.h"
#include "node_srv.h"
#include "node_srv_policy.h"
#include "node_srv_pw.h"

/** @brief One write the fake took. */
typedef struct {
    uint8_t  page;
    uint8_t  off;
    uint8_t  n;
    uint16_t v0;
    bool     on;     /**< an ON's kind */
    bool     once;   /**< sent without the retry */
} wr_t;

/** @brief The fake IOmcu. */
typedef struct {
    uint16_t power[LINK_PW_COUNT_RSN9]; /**< its POWER */
    uint16_t supply[LINK_SP_COUNT];     /**< its SUPPLY */
    wr_t     w[16];                     /**< the writes, in order */
    unsigned nw;                        /**< their count */
    unsigned reads;                     /**< reads answered */
    uint8_t  nack_page;                 /**< a write to this page and register is refused */
    uint8_t  nack_off;
    uint8_t  nack;                      /**< with this; 0 none */
    bool     nack_set_only;             /**< only a write of a non-zero value is refused */
    bool     mute_zero;                 /**< a write of PORT_WANT 0 goes unanswered */
    uint8_t  mute_page;                 /**< a write to this page and register goes unanswered */
    uint8_t  mute_off;
    bool     mute;
    bool     mute_reads;                /**< every read unanswered */
    node_srv_pw_why_t gate;             /**< the gate */
    bool     yield;                     /**< the all-off writes owed */
    unsigned yield_n;                   /**< the next this many yields return true */
    bool     yield_after_read;          /**< yield turns true with the next read answered */
    uint16_t reason_on_nack;            /**< REASON the IOmcu sets with a NACK */
    node_srv_pol_t *pol;                /**< when set: each exchange asks node_srv_pol_keep() first, as the link's */
    node_srv_out_t out;                 /**< the last step for it */
    unsigned given_up;                  /**< exchanges keep() gave up */
} fake_t;

static fake_t F;

static nsp_t *off_into;   /**< a RAIL OFF posted here during the next write */

/**
 * @brief What the link does before it sends: node_srv_pol_keep() for the
 *        exchange's kind, when a policy is attached.
 * @param kind The kind.
 * @return true to send.
 */
static bool f_keep(node_srv_x_t kind)
{
    if (F.pol != NULL && !node_srv_pol_keep(F.pol, &F.out, kind, 0u, 0u)) {
        ++F.given_up;
        return false;
    }
    return true;
}

static bool f_write(void *ctx, uint8_t page, uint8_t off, uint8_t n, const uint16_t *regs,
                    node_srv_x_t kind, bool once, uint8_t *nack)
{
    (void)ctx;
    *nack = 0u;
    if (!f_keep(kind)) {
        return false;
    }
    const bool on = kind == NODE_SRV_X_POWER;
    if (off_into != NULL) {
        /* The pump inside the exchange takes a RAIL OFF. */
        nsp_post_off(off_into, NODE_SRV_PW_RAIL);
        off_into = NULL;
    }
    if (F.nw < 16u) {
        F.w[F.nw++] = (wr_t){ page, off, n, regs[0], on, once };
    }
    if (F.mute && page == F.mute_page && off == F.mute_off) {
        return false;
    }
    if (F.mute_zero && page == LINK_PAGE_POWER && off == LINK_PW_PORT_WANT && regs[0] == 0u) {
        return false;
    }
    if (F.nack != 0u && page == F.nack_page && off == F.nack_off
        && (!F.nack_set_only || regs[0] != 0u)) {
        *nack = F.nack;
        F.power[LINK_PW_REASON] = F.reason_on_nack;
        return true;
    }
    if (page == LINK_PAGE_POWER && off == LINK_PW_PORT_SET) {
        F.power[LINK_PW_PORT_WANT] |= regs[0];     /* the IOmcu adds them */
        return true;
    }
    if (page == LINK_PAGE_POWER && off == LINK_PW_PORT_CLR) {
        F.power[LINK_PW_PORT_WANT] &= (uint16_t)~regs[0];
        return true;
    }
    uint16_t *dst = page == LINK_PAGE_POWER ? F.power : F.supply;
    memcpy(&dst[off], regs, (size_t)n * sizeof regs[0]);
    if (page == LINK_PAGE_SUPPLY && off == LINK_SP_OUTPUT && regs[0] == 0u) {
        F.supply[LINK_SP_FLAGS] &= (uint16_t)~LINK_SP_ON;
    }
    return true;
}

static bool f_read(void *ctx, uint8_t page, uint8_t n, uint16_t *out, node_srv_x_t kind)
{
    (void)ctx;
    if (!f_keep(kind) || F.mute_reads) {
        return false;
    }
    ++F.reads;
    memcpy(out, page == LINK_PAGE_POWER ? F.power : F.supply, (size_t)n * sizeof out[0]);
    if (F.yield_after_read) {
        F.yield = true;     /* a STOP taken while the read was answered */
    }
    return true;
}

static node_srv_pw_why_t f_gate(void *ctx)
{
    (void)ctx;
    return F.gate;
}

static bool f_yield(void *ctx)
{
    (void)ctx;
    if (F.yield_n > 0u) {
        --F.yield_n;
        return true;
    }
    return F.yield;
}

static const nsp_ops_t k_ops = { NULL, f_write, f_read, f_gate, f_yield };

/** @brief Board 3 with its PD mini enabled, online and off, set to 6.00V
 *         and 2.00A. */
static void board3(nsp_t *s)
{
    memset(&F, 0, sizeof F);
    F.supply[LINK_SP_ENABLE] = 1u;
    F.supply[LINK_SP_FLAGS] = LINK_SP_ONLINE;
    F.supply[LINK_SP_SET_MV] = 6000u;
    F.supply[LINK_SP_SET_MA] = 2000u;
    nsp_init(s);
    nsp_board(s, 3u, 6u, 44u);
}

/** @brief The PD mini reads @p mv as a new sample, on. */
static void sample(uint16_t mv)
{
    F.supply[LINK_SP_FLAGS] |= LINK_SP_ON;
    F.supply[LINK_SP_V_MV] = mv;
    ++F.supply[LINK_SP_SAMPLES];
}

TEST_CASE(board_3_rail_on_switches_the_pd_mini_waits_then_rail_1)
{
    nsp_t s;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    uint16_t sp[LINK_SP_COUNT] = { 0 };
    board3(&s);
    nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_OK);
    CHECK(nsp_busy(&s));
    nsp_do_on(&s, &k_ops, pw, sp, 1000u);
    /* Step 1: OUTPUT 1 with the stored set points, in one frame, once. */
    CHECK_EQ(F.nw, 1u);
    CHECK_EQ(F.w[0].page, LINK_PAGE_SUPPLY);
    CHECK_EQ(F.w[0].off, LINK_SP_OUTPUT);
    CHECK_EQ(F.w[0].n, 3u);
    CHECK_EQ(F.w[0].v0, 1u);
    CHECK(F.w[0].on);
    CHECK_EQ(F.supply[LINK_SP_SET_MV], 6000u);
    CHECK(s.sup_mine);
    CHECK(s.waiting);
    /* Step 2: nothing before the PD mini is at 6.00V on 2 samples 100ms
     * apart. */
    memcpy(sp, F.supply, sizeof sp);
    CHECK(!nsp_wait_step(&s, &k_ops, pw, sp, 1050u));
    sample(5600u);                             /* under 5700mV */
    memcpy(sp, F.supply, sizeof sp);
    CHECK(!nsp_wait_step(&s, &k_ops, pw, sp, 1100u));
    sample(5990u);
    memcpy(sp, F.supply, sizeof sp);
    CHECK(!nsp_wait_step(&s, &k_ops, pw, sp, 1200u));
    sample(6010u);
    memcpy(sp, F.supply, sizeof sp);
    CHECK(!nsp_wait_step(&s, &k_ops, pw, sp, 1299u));   /* 99ms in band */
    CHECK_EQ(F.nw, 1u);
    sample(6000u);
    memcpy(sp, F.supply, sizeof sp);
    CHECK(nsp_wait_step(&s, &k_ops, pw, sp, 1300u));
    /* Step 3: RAIL 1, once. */
    CHECK_EQ(F.nw, 2u);
    CHECK_EQ(F.w[1].page, LINK_PAGE_POWER);
    CHECK_EQ(F.w[1].off, LINK_PW_RAIL);
    CHECK_EQ(F.w[1].v0, 1u);
    CHECK(F.w[1].on);
    CHECK_EQ(s.end.result, NODE_SRV_PWR_TAKEN);
    CHECK(!nsp_busy(&s));
    CHECK_EQ(s.off_what, 0u);
    /* RAIL OFF: RAIL 0, then OUTPUT 0, the node's own PD mini. */
    nsp_post_off(&s, NODE_SRV_PW_RAIL);
    CHECK(nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.nw, 4u);
    CHECK_EQ(F.w[2].off, LINK_PW_RAIL);
    CHECK_EQ(F.w[2].v0, 0u);
    CHECK(!F.w[2].on);
    CHECK_EQ(F.w[3].page, LINK_PAGE_SUPPLY);
    CHECK_EQ(F.w[3].off, LINK_SP_OUTPUT);
    CHECK_EQ(F.w[3].n, 1u);
    CHECK_EQ(F.w[3].v0, 0u);
    CHECK(!s.sup_mine);
}

TEST_CASE(a_pd_mini_the_panel_switched_on_stays_on_for_the_screens_off)
{
    nsp_t s;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    uint16_t sp[LINK_SP_COUNT] = { 0 };
    board3(&s);
    F.supply[LINK_SP_OUTPUT] = 1u;
    sample(6000u);
    nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_OK);
    nsp_do_on(&s, &k_ops, pw, sp, 0u);
    CHECK_EQ(F.nw, 0u);                        /* no SUPPLY write */
    CHECK(!s.sup_mine);
    CHECK(s.waiting);
    sample(6000u);
    memcpy(sp, F.supply, sizeof sp);
    CHECK(!nsp_wait_step(&s, &k_ops, pw, sp, 50u));
    sample(6000u);
    memcpy(sp, F.supply, sizeof sp);
    CHECK(nsp_wait_step(&s, &k_ops, pw, sp, 150u));
    CHECK_EQ(F.nw, 1u);
    nsp_post_off(&s, NODE_SRV_PW_RAIL);
    CHECK(nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.nw, 2u);                        /* RAIL 0 only */
    CHECK_EQ(F.w[1].page, LINK_PAGE_POWER);
    CHECK_EQ(F.supply[LINK_SP_OUTPUT], 1u);
}

TEST_CASE(the_pd_mini_refused_unset_or_absent_ends_the_on)
{
    nsp_t s;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    uint16_t sp[LINK_SP_COUNT] = { 0 };
    board3(&s);
    F.supply[LINK_SP_SET_MA] = 0u;
    nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_OK);
    nsp_do_on(&s, &k_ops, pw, sp, 0u);
    CHECK_EQ(F.nw, 0u);
    CHECK_EQ(s.end.result, NODE_SRV_PWR_REFUSED);
    CHECK_EQ(s.end.why, NODE_SRV_PW_SUPPLY_UNSET);
    CHECK_EQ(s.end.what, NODE_SRV_PW_RAIL | NODE_SRV_PW_SUPPLY);
    board3(&s);
    F.supply[LINK_SP_FLAGS] = 0u;              /* silent */
    nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_OK);
    nsp_do_on(&s, &k_ops, pw, sp, 0u);
    CHECK_EQ(s.end.why, NODE_SRV_PW_NO_SUPPLY);
    /* Unsaved in flash: the IOmcu's NOT_ARMED, nothing owed. */
    board3(&s);
    F.nack_page = LINK_PAGE_SUPPLY;
    F.nack_off = LINK_SP_OUTPUT;
    F.nack = LINK_NACK_NOT_ARMED;
    nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_OK);
    nsp_do_on(&s, &k_ops, pw, sp, 0u);
    CHECK_EQ(s.end.result, NODE_SRV_PWR_NACK);
    CHECK_EQ(s.end.nack, LINK_NACK_NOT_ARMED);
    CHECK(!s.sup_mine);
    CHECK(!s.waiting);
    CHECK_EQ(s.off_what, 0u);
    /* Unanswered: it may be on; OUTPUT 0 owed. */
    board3(&s);
    F.mute = true;
    F.mute_page = LINK_PAGE_SUPPLY;
    F.mute_off = LINK_SP_OUTPUT;
    nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_OK);
    nsp_do_on(&s, &k_ops, pw, sp, 0u);
    CHECK_EQ(s.end.result, NODE_SRV_PWR_NO_ANSWER);
    CHECK_EQ(s.off_what, NODE_SRV_PW_SUPPLY);
}

TEST_CASE(the_wait_runs_out_at_2500ms_and_the_pd_mini_goes_off)
{
    nsp_t s;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    uint16_t sp[LINK_SP_COUNT] = { 0 };
    board3(&s);
    nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_OK);
    nsp_do_on(&s, &k_ops, pw, sp, 0u);
    sample(5000u);
    memcpy(sp, F.supply, sizeof sp);
    CHECK(!nsp_wait_step(&s, &k_ops, pw, sp, 2499u));
    CHECK(s.waiting);
    CHECK(!nsp_wait_step(&s, &k_ops, pw, sp, 2500u));
    CHECK(!s.waiting);
    CHECK_EQ(s.end.result, NODE_SRV_PWR_TIMEOUT);
    CHECK_EQ(s.off_what, NODE_SRV_PW_SUPPLY);
    CHECK(nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.w[F.nw - 1u].page, LINK_PAGE_SUPPLY);
    CHECK_EQ(F.w[F.nw - 1u].v0, 0u);
    CHECK_EQ(F.nw, 2u);                        /* no RAIL 1 ever */
    /* Switched off by someone else while waiting: ends, nothing owed. */
    board3(&s);
    nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_OK);
    nsp_do_on(&s, &k_ops, pw, sp, 0u);
    memcpy(sp, F.supply, sizeof sp);
    sp[LINK_SP_OUTPUT] = 0u;
    sp[LINK_SP_FLAGS] = LINK_SP_ONLINE;
    CHECK(!nsp_wait_step(&s, &k_ops, pw, sp, 10u));
    CHECK_EQ(s.end.result, NODE_SRV_PWR_SUPPLY_OFF);
    CHECK_EQ(s.off_what, 0u);
}

TEST_CASE(a_refused_or_unanswered_rail_1_switches_the_pd_mini_off)
{
    nsp_t s;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    uint16_t sp[LINK_SP_COUNT] = { 0 };
    for (int mute = 0; mute <= 1; ++mute) {
        board3(&s);
        if (mute) {
            F.mute = true;
            F.mute_page = LINK_PAGE_POWER;
            F.mute_off = LINK_PW_RAIL;
        } else {
            F.nack = LINK_NACK_BUSY;
            F.nack_page = LINK_PAGE_POWER;
            F.nack_off = LINK_PW_RAIL;
        }
        nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_OK);
        nsp_do_on(&s, &k_ops, pw, sp, 0u);
        sample(6000u);
        memcpy(sp, F.supply, sizeof sp);
        (void)nsp_wait_step(&s, &k_ops, pw, sp, 0u);
        sample(6000u);
        memcpy(sp, F.supply, sizeof sp);
        CHECK(nsp_wait_step(&s, &k_ops, pw, sp, 100u));
        CHECK_EQ(s.end.result, mute ? NODE_SRV_PWR_NO_ANSWER : NODE_SRV_PWR_NACK);
        CHECK((s.off_what & NODE_SRV_PW_SUPPLY) != 0u);
        CHECK_EQ((s.off_what & NODE_SRV_PW_RAIL) != 0u, mute != 0);
        F.mute = false;
        F.nack = 0u;
        CHECK(nsp_do_off(&s, &k_ops, pw));
        CHECK_EQ(F.supply[LINK_SP_OUTPUT], 0u);
    }
}

TEST_CASE(a_stop_a_loss_or_an_off_drops_the_wait_and_owes_the_pd_mini_off)
{
    nsp_t s;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    uint16_t sp[LINK_SP_COUNT] = { 0 };
    static const node_srv_pw_why_t k_why[] = {
        NODE_SRV_PW_STOP, NODE_SRV_PW_NO_PANEL, NODE_SRV_PW_NO_IOMCU, NODE_SRV_PW_OFF_OWED,
    };
    for (size_t i = 0; i < sizeof k_why / sizeof k_why[0]; ++i) {
        board3(&s);
        nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_OK);
        nsp_do_on(&s, &k_ops, pw, sp, 0u);
        CHECK(nsp_drop(&s, k_why[i]));
        CHECK(!nsp_busy(&s));
        CHECK_EQ(s.end.result, NODE_SRV_PWR_REFUSED);
        CHECK_EQ(s.end.why, k_why[i]);
        CHECK_EQ(s.off_what, NODE_SRV_PW_SUPPLY);
        CHECK(!nsp_drop(&s, k_why[i]));
        /* The all-off writes switch it off and end the node's claim. */
        nsp_all_off_done(&s);
        CHECK_EQ(s.off_what, 0u);
        CHECK(!s.sup_mine);
    }
    /* The gate closing during the wait drops it at the next step. */
    board3(&s);
    nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_OK);
    nsp_do_on(&s, &k_ops, pw, sp, 0u);
    F.gate = NODE_SRV_PW_STOP;
    sample(6000u);
    memcpy(sp, F.supply, sizeof sp);
    CHECK(!nsp_wait_step(&s, &k_ops, pw, sp, 500u));
    CHECK_EQ(s.end.why, NODE_SRV_PW_STOP);
    CHECK_EQ(F.nw, 1u);
    /* RAIL OFF during the wait: RAIL 0 and the PD mini off. */
    board3(&s);
    nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_OK);
    nsp_do_on(&s, &k_ops, pw, sp, 0u);
    nsp_post_off(&s, NODE_SRV_PW_RAIL);
    CHECK(!s.waiting);
    CHECK_EQ(s.off_what, NODE_SRV_PW_RAIL | NODE_SRV_PW_SUPPLY);
    /* An ON waiting to go out and a gate closed: refused, nothing sent. */
    board3(&s);
    nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_OK);
    F.gate = NODE_SRV_PW_NO_IOMCU;
    nsp_do_on(&s, &k_ops, pw, sp, 0u);
    CHECK_EQ(F.nw, 0u);
    CHECK_EQ(s.end.why, NODE_SRV_PW_NO_IOMCU);
    nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_STOP);
    CHECK(!nsp_busy(&s));
    CHECK_EQ(s.end.why, NODE_SRV_PW_STOP);
}

TEST_CASE(port_want_is_read_before_each_write)
{
    nsp_t s;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    uint16_t sp[LINK_SP_COUNT] = { 0 };
    board3(&s);
    nsp_board(&s, 4u, 13u, 44u);
    pw[LINK_PW_PORT_WANT] = 0x0007u;           /* the screen's copy: stale */
    F.power[LINK_PW_PORT_WANT] = 0x0001u;      /* the IOmcu cleared S2, S3 */
    nsp_post_on(&s, 1u << 4, NODE_SRV_PW_OK);
    nsp_do_on(&s, &k_ops, pw, sp, 0u);
    CHECK_EQ(F.power[LINK_PW_PORT_WANT], 0x0011u);
    CHECK(F.w[0].on);
    CHECK_EQ(pw[LINK_PW_PORT_WANT], 0x0011u);
    /* OFF of S1 from the IOmcu's PORT_WANT. */
    pw[LINK_PW_PORT_WANT] = 0x01FFu;
    nsp_post_off(&s, 1u << 0);
    CHECK(nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.power[LINK_PW_PORT_WANT], 0x0010u);
    CHECK(!F.w[1].on);
    /* Unread: nothing written, the OFF stays owed and goes at the next
     * pass. */
    F.mute_reads = true;
    nsp_post_off(&s, 1u << 4);
    const unsigned before = F.nw;
    CHECK(!nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.nw, before);
    CHECK_EQ(s.off_what, 1u << 4);
    F.mute_reads = false;
    CHECK(nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.power[LINK_PW_PORT_WANT], 0u);
    F.mute_reads = true;
    /* An ON whose read goes unanswered sends nothing. */
    const unsigned nw = F.nw;
    nsp_post_on(&s, 1u << 2, NODE_SRV_PW_OK);
    nsp_do_on(&s, &k_ops, pw, sp, 0u);
    CHECK_EQ(F.nw, nw);
    CHECK_EQ(s.end.result, NODE_SRV_PWR_NO_ANSWER);
}

TEST_CASE(a_refused_write_reads_power_again_for_the_reason)
{
    nsp_t s;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    uint16_t sp[LINK_SP_COUNT] = { 0 };
    board3(&s);
    nsp_board(&s, 4u, 13u, 44u);
    F.nack = LINK_NACK_BAD_VALUE;
    F.nack_page = LINK_PAGE_POWER;
    F.nack_off = LINK_PW_RAIL;
    F.reason_on_nack = 25u;                    /* PORT STILL LIVE */
    nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_OK);
    nsp_do_on(&s, &k_ops, pw, sp, 0u);
    CHECK_EQ(F.nw, 1u);                        /* board 4: RAIL 1 alone */
    CHECK_EQ(s.end.result, NODE_SRV_PWR_NACK);
    CHECK_EQ(pw[LINK_PW_REASON], 25u);
    CHECK_EQ(s.off_what, 0u);
}

TEST_CASE(the_screens_off_gives_way_between_its_writes)
{
    nsp_t s;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    board3(&s);
    s.sup_mine = true;
    nsp_post_off(&s, (uint16_t)(NODE_SRV_PW_RAIL | 0x0003u));
    F.yield = true;                            /* a STOP's all-off writes owed */
    CHECK(!nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.nw, 1u);                        /* RAIL 0, then nothing */
    CHECK_EQ(s.off_what, (uint16_t)(NODE_SRV_PW_SUPPLY | 0x0003u));
    F.yield = false;
    CHECK(nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.nw, 3u);
    /* An unanswered OFF stays owed. */
    F.mute = true;
    F.mute_page = LINK_PAGE_POWER;
    F.mute_off = LINK_PW_RAIL;
    nsp_post_off(&s, NODE_SRV_PW_RAIL);
    CHECK(!nsp_do_off(&s, &k_ops, pw));
    CHECK(!nsp_do_off(&s, &k_ops, pw));
    F.mute = false;
    CHECK(nsp_do_off(&s, &k_ops, pw));
}

TEST_CASE(a_rail_off_during_the_pd_minis_write_ends_the_on)
{
    nsp_t s;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    uint16_t sp[LINK_SP_COUNT] = { 0 };
    board3(&s);
    nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_OK);
    off_into = &s;
    nsp_do_on(&s, &k_ops, pw, sp, 0u);
    CHECK(!s.waiting);
    CHECK_EQ(s.off_what, NODE_SRV_PW_RAIL | NODE_SRV_PW_SUPPLY);
    CHECK(nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.supply[LINK_SP_OUTPUT], 0u);
    CHECK_EQ(F.power[LINK_PW_RAIL], 0u);
}

/**
 * @brief A policy with a panel linked and accepted, the IOmcu of board 3 taken and the
 *        all-off writes answered, attached to the fake as the link's.
 * @param p Receives it.
 */
static void with_policy(node_srv_pol_t *p)
{
    node_srv_pol_init(p, 0u);
    node_srv_pol_ble(p, 0u, true);
    node_srv_pol_accept(p);
    node_srv_pol_keepalive(p, 0u, false);
    node_srv_pol_answer(p, 0u);
    CHECK(node_srv_pol_identity(p, 4u, 41u, 3u));
    node_srv_pol_off_done(p, p->off_gen);
    node_srv_pol_step(p, 0u, &F.out);
    F.pol = p;
}

TEST_CASE(a_port_off_through_the_policy_clears_only_its_own_bit)
{
    nsp_t s;
    node_srv_pol_t p;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    board3(&s);
    nsp_board(&s, 4u, 13u, 44u);
    with_policy(&p);
    F.power[LINK_PW_PORT_WANT] = 0x0013u;      /* S1, S2, S5 on */
    nsp_post_off(&s, 1u << 1);
    nsp_pump(&s, &p, 0u);                      /* as the link's pump */
    CHECK(p.pw_off);                           /* every poll read gives way */
    CHECK(nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.given_up, 0u);
    CHECK_EQ(F.power[LINK_PW_PORT_WANT], 0x0011u);
    nsp_pump(&s, &p, 0u);
    CHECK(!p.pw_off);
    /* A STOP's all-off writes owed: the OFF's read and write give way. */
    nsp_post_off(&s, 1u << 0);
    node_srv_pol_stop(&p, 1u);
    node_srv_pol_step(&p, 1u, &F.out);
    nsp_pump(&s, &p, 1u);
    CHECK(!nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.power[LINK_PW_PORT_WANT], 0x0011u);
}

TEST_CASE(a_refused_port_off_switches_every_port_off_at_once)
{
    nsp_t s;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    board3(&s);
    nsp_board(&s, 4u, 13u, 44u);
    /* The IOmcu refuses any PORT_WANT with a bit set: a bit written back
     * is judged as new (an older IOmcu's read-then-write). */
    F.power[LINK_PW_PORT_WANT] = 0x0013u;
    pw[LINK_PW_PORT_WANT] = 0x0013u;
    F.nack = LINK_NACK_BAD_VALUE;
    F.nack_page = LINK_PAGE_POWER;
    F.nack_off = LINK_PW_PORT_WANT;
    F.nack_set_only = true;
    nsp_post_off(&s, 1u << 1);
    CHECK(nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.nw, 2u);
    CHECK_EQ(F.w[0].v0, 0x0011u);              /* refused */
    CHECK_EQ(F.w[1].off, LINK_PW_PORT_WANT);
    CHECK_EQ(F.w[1].v0, 0u);                   /* every port off, at once */
    CHECK(!F.w[1].once);                       /* 0 again is harmless: repeated */
    CHECK_EQ(F.power[LINK_PW_PORT_WANT], 0u);
    CHECK_EQ(pw[LINK_PW_PORT_WANT], 0u);
    CHECK_EQ(s.off_what, 0u);
    CHECK_EQ(s.end.result, NODE_SRV_PWR_PORTS_OFF);
    CHECK_EQ(s.end.nack, LINK_NACK_BAD_VALUE);
    CHECK_EQ(s.end.what, 1u << 1);
    /* PORT_WANT 0 unanswered: owed, and written again alone, nothing read. */
    F.power[LINK_PW_PORT_WANT] = 0x0013u;
    F.mute_zero = true;
    nsp_post_off(&s, 1u << 0);
    CHECK(!nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(s.off_what, 1u << 0);
    CHECK_EQ(F.power[LINK_PW_PORT_WANT], 0x0013u);
    F.mute_zero = false;
    const unsigned reads = F.reads;
    const unsigned nw = F.nw;
    CHECK(nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.reads, reads);
    CHECK_EQ(F.nw, nw + 1u);
    CHECK_EQ(F.power[LINK_PW_PORT_WANT], 0u);
}

TEST_CASE(a_refused_off_without_a_safer_write_owes_the_all_off_writes)
{
    static const struct { uint8_t page, off; uint16_t what; } k_c[] = {
        { LINK_PAGE_POWER, LINK_PW_PORT_WANT, 1u << 2 },  /* PORT_WANT 0 refused too */
        { LINK_PAGE_POWER, LINK_PW_RAIL, NODE_SRV_PW_RAIL },
        { LINK_PAGE_SUPPLY, LINK_SP_OUTPUT, NODE_SRV_PW_RAIL },
    };
    for (size_t i = 0; i < sizeof k_c / sizeof k_c[0]; ++i) {
        nsp_t s;
        node_srv_pol_t p;
        uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
        board3(&s);
        with_policy(&p);
        p.arm = NODE_SRV_ARMED;                /* armed: the refusal ends it */
        s.sup_mine = true;
        F.power[LINK_PW_RAIL] = 1u;
        F.power[LINK_PW_PORT_WANT] = 0x0004u;
        pw[LINK_PW_RAIL] = 1u;
        F.nack = LINK_NACK_BUSY;
        F.nack_page = k_c[i].page;
        F.nack_off = k_c[i].off;
        nsp_post_off(&s, k_c[i].what);
        nsp_pump(&s, &p, 0u);
        CHECK(!nsp_do_off(&s, &k_ops, pw));
        CHECK(s.off_what != 0u);               /* not taken as done */
        CHECK_EQ(s.end.result, NODE_SRV_PWR_ALL_OFF);
        CHECK_EQ(s.end.nack, LINK_NACK_BUSY);
        if (k_c[i].off == LINK_PW_RAIL) {
            CHECK_EQ(pw[LINK_PW_RAIL], 1u);    /* the copy shows what the IOmcu holds */
        }
        /* The pump hands it to the policy once: SAFE, the all-off writes. */
        CHECK(!p.off_owed);
        const uint8_t gen = p.off_gen;
        nsp_pump(&s, &p, 0u);
        CHECK(p.off_owed);
        CHECK_EQ(p.arm, NODE_SRV_SAFE);
        nsp_pump(&s, &p, 0u);
        CHECK_EQ(p.off_gen, (uint8_t)(gen + 1u));
        /* Until they are out, the OFF writes nothing more. */
        F.pol = NULL;
        const unsigned nw = F.nw;
        CHECK(!nsp_do_off(&s, &k_ops, pw));
        CHECK_EQ(F.nw, nw);
        nsp_all_off_done(&s);
        CHECK_EQ(s.off_what, 0u);
        CHECK(!s.all_off);
        CHECK(!s.zero_owed);
    }
}

TEST_CASE(an_off_that_yields_after_its_read_writes_nothing)
{
    nsp_t s;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    board3(&s);
    F.power[LINK_PW_PORT_WANT] = 0x0003u;
    nsp_post_off(&s, 1u << 0);
    F.yield_after_read = true;
    CHECK(!nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.reads, 1u);                     /* read, then the all-off writes first */
    CHECK_EQ(F.nw, 0u);
    CHECK_EQ(F.power[LINK_PW_PORT_WANT], 0x0003u);
    CHECK_EQ(s.off_what, 1u << 0);
}

TEST_CASE(a_bad_range_to_port_clr_switches_every_port_off_and_asks_identity)
{
    /* An IOmcu restarted into an image older than 4.45 inside the 1000ms
     * the node calls a loss: no PORT_CLR there. */
    nsp_t s;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    uint16_t sp[LINK_SP_COUNT] = { 0 };
    board3(&s);
    nsp_board(&s, 4u, 13u, LINK_MINOR_PORT_BITS);
    F.power[LINK_PW_PORT_WANT] = 0x0006u;
    F.nack = LINK_NACK_BAD_RANGE;
    F.nack_page = LINK_PAGE_POWER;
    F.nack_off = LINK_PW_PORT_CLR;
    nsp_post_off(&s, 1u << 2);
    CHECK(nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.nw, 2u);
    CHECK_EQ(F.w[0].off, LINK_PW_PORT_CLR);
    CHECK_EQ(F.w[1].off, LINK_PW_PORT_WANT);   /* the safe way, at once */
    CHECK_EQ(F.w[1].v0, 0u);
    CHECK_EQ(F.power[LINK_PW_PORT_WANT], 0u);
    CHECK_EQ(s.end.result, NODE_SRV_PWR_PORTS_OFF);
    CHECK(!s.port_bits);
    CHECK(!s.known);
    /* Nothing more is written until the next IDENTITY. */
    nsp_post_on(&s, 1u << 3, NODE_SRV_PW_OK);
    nsp_post_off(&s, 1u << 4);
    nsp_do_on(&s, &k_ops, pw, sp, 0u);
    CHECK(!nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.nw, 2u);
    CHECK_EQ(F.reads, 0u);
    CHECK_EQ(s.on_what, 1u << 3);              /* waits for it */
    /* IDENTITY reads 4.44: PORT_WANT read, then written. */
    nsp_board(&s, 4u, 13u, 44u);
    CHECK(nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.reads, 1u);
    CHECK_EQ(F.w[2].off, LINK_PW_PORT_WANT);
    nsp_do_on(&s, &k_ops, pw, sp, 0u);
    CHECK_EQ(F.w[3].off, LINK_PW_PORT_WANT);
    CHECK_EQ(F.power[LINK_PW_PORT_WANT], 1u << 3);
}

TEST_CASE(a_bad_range_to_port_set_asks_identity_before_the_next_write)
{
    nsp_t s;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    uint16_t sp[LINK_SP_COUNT] = { 0 };
    board3(&s);
    nsp_board(&s, 4u, 13u, LINK_MINOR_PORT_BITS);
    F.nack = LINK_NACK_BAD_RANGE;
    F.nack_page = LINK_PAGE_POWER;
    F.nack_off = LINK_PW_PORT_SET;
    nsp_post_on(&s, 1u << 0, NODE_SRV_PW_OK);
    nsp_do_on(&s, &k_ops, pw, sp, 0u);
    CHECK_EQ(s.end.result, NODE_SRV_PWR_NACK);
    CHECK_EQ(s.end.nack, LINK_NACK_BAD_RANGE);
    CHECK_EQ(F.reads, 0u);                     /* no POWER read by a stale minor */
    CHECK(!s.port_bits);
    CHECK(!s.known);
    nsp_post_off(&s, NODE_SRV_PW_RAIL);
    CHECK(!nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.nw, 1u);
    nsp_board(&s, 4u, 13u, 44u);
    CHECK(nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.w[1].off, LINK_PW_RAIL);
}

TEST_CASE(no_power_write_after_a_loss_until_the_next_identity)
{
    nsp_t s;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    board3(&s);
    nsp_board(&s, 4u, 13u, LINK_MINOR_PORT_BITS);
    F.power[LINK_PW_PORT_WANT] = 0x0003u;
    nsp_forget(&s);                            /* the IOmcu lost */
    nsp_post_off(&s, 1u << 0);
    CHECK(!nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.nw, 0u);
    CHECK_EQ(F.reads, 0u);
    /* It returns with 4.44: by its rules, not 4.45's. */
    nsp_board(&s, 4u, 13u, 44u);
    CHECK(nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.reads, 1u);
    CHECK_EQ(F.w[0].off, LINK_PW_PORT_WANT);
    CHECK_EQ(F.power[LINK_PW_PORT_WANT], 0x0002u);
}

TEST_CASE(a_port_off_that_yields_once_sends_nothing_of_the_older_way)
{
    nsp_t s;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    board3(&s);
    nsp_board(&s, 4u, 13u, LINK_MINOR_PORT_BITS);
    F.power[LINK_PW_PORT_WANT] = 0x0003u;
    nsp_post_off(&s, 1u << 0);
    F.yield_n = 1u;
    CHECK(!nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.nw, 0u);
    CHECK_EQ(F.reads, 0u);
    CHECK(nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.nw, 1u);
    CHECK_EQ(F.w[0].off, LINK_PW_PORT_CLR);
}

TEST_CASE(a_bad_range_during_the_pd_minis_wait_keeps_it_owned_and_owed_off)
{
    /* Board 3, 4.45: RAIL ON waits for the PD mini the node switched on,
     * then a port's PORT_CLR meets BAD_RANGE (an unseen restart). */
    nsp_t s;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    uint16_t sp[LINK_SP_COUNT] = { 0 };
    board3(&s);
    nsp_board(&s, 3u, 6u, LINK_MINOR_PORT_BITS);
    nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_OK);
    nsp_do_on(&s, &k_ops, pw, sp, 1000u);
    CHECK(s.waiting);
    CHECK(s.sup_mine);
    F.nack = LINK_NACK_BAD_RANGE;
    F.nack_page = LINK_PAGE_POWER;
    F.nack_off = LINK_PW_PORT_CLR;
    nsp_post_off(&s, 1u << 1);
    (void)nsp_do_off(&s, &k_ops, pw);
    CHECK(!s.waiting);                         /* the ON dropped, as at a loss */
    CHECK(!nsp_busy(&s));
    CHECK(s.sup_mine);                         /* still the node's */
    CHECK((s.off_what & NODE_SRV_PW_SUPPLY) != 0u);
    /* The new IDENTITY zeroes the view's SUPPLY: no wait judges it. */
    memset(sp, 0, sizeof sp);
    CHECK(!nsp_wait_step(&s, &k_ops, pw, sp, 1100u));
    CHECK(s.sup_mine);
    /* IDENTITY 4.44: OUTPUT 0 goes out, and only its ACK ends the
     * ownership. */
    F.nack = 0u;
    nsp_board(&s, 3u, 6u, 44u);
    F.mute = true;
    F.mute_page = LINK_PAGE_SUPPLY;
    F.mute_off = LINK_SP_OUTPUT;
    CHECK(!nsp_do_off(&s, &k_ops, pw));
    CHECK(s.sup_mine);
    F.mute = false;
    CHECK(nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.supply[LINK_SP_OUTPUT], 0u);
    CHECK(!s.sup_mine);
}

TEST_CASE(the_wait_judges_no_supply_unread_since_a_forget)
{
    nsp_t s;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    uint16_t sp[LINK_SP_COUNT] = { 0 };
    board3(&s);
    nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_OK);
    nsp_do_on(&s, &k_ops, pw, sp, 1000u);
    CHECK(s.waiting);
    nsp_forget(&s);
    memset(sp, 0, sizeof sp);                  /* OUTPUT 0 in the copy: unread */
    CHECK(!nsp_wait_step(&s, &k_ops, pw, sp, 3499u));
    CHECK(s.waiting);
    CHECK(s.sup_mine);
    /* Read again: judged. */
    nsp_supply_taken(&s);
    memcpy(sp, F.supply, sizeof sp);
    CHECK(!nsp_wait_step(&s, &k_ops, pw, sp, 3499u));
    CHECK(s.waiting);
    /* Unread to the end: the time-out, the PD mini owed off and kept. */
    nsp_forget(&s);
    memset(sp, 0, sizeof sp);
    CHECK(!nsp_wait_step(&s, &k_ops, pw, sp, 3500u));
    CHECK(!s.waiting);
    CHECK_EQ(s.end.result, NODE_SRV_PWR_TIMEOUT);
    CHECK(s.sup_mine);
    CHECK((s.off_what & NODE_SRV_PW_SUPPLY) != 0u);
}

TEST_CASE(an_on_through_the_policy_goes_once_and_an_off_ends_it)
{
    nsp_t s;
    node_srv_pol_t p;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    uint16_t sp[LINK_SP_COUNT] = { 0 };
    board3(&s);
    nsp_board(&s, 4u, 13u, 44u);
    with_policy(&p);
    F.gate = NODE_SRV_PW_OK;
    F.power[LINK_PW_PORT_WANT] = 0x0001u;
    nsp_post_on(&s, 1u << 3, NODE_SRV_PW_OK);
    nsp_pump(&s, &p, 0u);
    nsp_do_on(&s, &k_ops, pw, sp, 0u);
    CHECK_EQ(F.power[LINK_PW_PORT_WANT], 0x0009u);
    CHECK(F.w[0].once);
    /* Every PORT_WANT write goes once; RAIL 0 and OUTPUT 0 may repeat. */
    nsp_post_off(&s, (uint16_t)(NODE_SRV_PW_RAIL | (1u << 3)));
    nsp_pump(&s, &p, 0u);
    CHECK(nsp_do_off(&s, &k_ops, pw));
    CHECK_EQ(F.w[1].off, LINK_PW_RAIL);
    CHECK(!F.w[1].once);
    CHECK_EQ(F.w[2].off, LINK_PW_PORT_WANT);
    CHECK(F.w[2].once);
    /* An OFF owed: the ON's read is given up before it goes. */
    nsp_post_on(&s, 1u << 5, NODE_SRV_PW_OK);
    node_srv_pol_pw_off(&p);
    const unsigned nw = F.nw;
    nsp_do_on(&s, &k_ops, pw, sp, 0u);
    CHECK_EQ(F.nw, nw);
    CHECK(F.given_up > 0u);
}

TEST_CASE(the_pump_drops_an_on_when_the_gate_closes)
{
    nsp_t s;
    node_srv_pol_t p;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    uint16_t sp[LINK_SP_COUNT] = { 0 };
    board3(&s);
    with_policy(&p);
    nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_OK);
    nsp_do_on(&s, &k_ops, pw, sp, 0u);         /* the PD mini on, waiting */
    CHECK(nsp_rail_busy(&s));
    nsp_pump(&s, &p, 10u);
    CHECK(nsp_rail_busy(&s));
    node_srv_pol_stop(&p, 20u);
    node_srv_pol_step(&p, 20u, &F.out);
    nsp_pump(&s, &p, 20u);
    CHECK(!nsp_rail_busy(&s));
    CHECK_EQ(s.end.why, NODE_SRV_PW_STOP);
    CHECK(p.pw_off);                           /* OUTPUT 0 owed */
}

TEST_CASE(rail_cleared_by_the_iomcu_switches_the_nodes_pd_mini_off)
{
    nsp_t s;
    board3(&s);
    CHECK(!nsp_watch(&s, false));              /* not the node's */
    s.sup_mine = true;
    CHECK(!nsp_watch(&s, true));               /* RAIL reads 1 */
    s.waiting = true;
    CHECK(!nsp_watch(&s, false));              /* the ON under way */
    s.waiting = false;
    CHECK(nsp_watch(&s, false));               /* a trip cleared RAIL */
    CHECK_EQ(s.off_what, NODE_SRV_PW_SUPPLY);
    CHECK(!nsp_watch(&s, false));              /* once */
}

TEST_CASE(an_iomcu_of_4_45_switches_a_port_by_port_set_and_port_clr)
{
    nsp_t s;
    node_srv_pol_t p;
    uint16_t pw[LINK_PW_COUNT_RSN9] = { 0 };
    uint16_t sp[LINK_SP_COUNT] = { 0 };
    for (uint16_t board = 3u; board <= 4u; ++board) {
        board3(&s);
        nsp_board(&s, board, board == 3u ? 6u : 13u, LINK_MINOR_PORT_BITS);
        with_policy(&p);
        F.power[LINK_PW_PORT_WANT] = 0x0013u;
        pw[LINK_PW_PORT_WANT] = 0x01FFu;       /* a stale copy: never written */
        nsp_post_on(&s, 1u << 3, NODE_SRV_PW_OK);
        nsp_pump(&s, &p, 0u);
        nsp_do_on(&s, &k_ops, pw, sp, 0u);
        CHECK_EQ(F.reads, 0u);                 /* nothing read first */
        CHECK_EQ(F.nw, 1u);
        CHECK_EQ(F.w[0].off, LINK_PW_PORT_SET);
        CHECK_EQ(F.w[0].v0, 1u << 3);
        CHECK(F.w[0].on);
        CHECK(F.w[0].once);
        CHECK_EQ(F.power[LINK_PW_PORT_WANT], 0x001Bu);
        CHECK_EQ(s.end.result, NODE_SRV_PWR_TAKEN);
        /* The OFF through the policy: PORT_CLR alone. */
        nsp_post_off(&s, 1u << 1);
        nsp_pump(&s, &p, 0u);
        CHECK(nsp_do_off(&s, &k_ops, pw));
        CHECK_EQ(F.reads, 0u);
        CHECK_EQ(F.w[1].off, LINK_PW_PORT_CLR);
        CHECK_EQ(F.w[1].v0, 1u << 1);
        CHECK(!F.w[1].on);
        CHECK_EQ(F.power[LINK_PW_PORT_WANT], 0x0019u);
        CHECK_EQ(F.given_up, 0u);
        /* A refused set: POWER read again for the screen. */
        F.nack = LINK_NACK_BAD_VALUE;
        F.nack_page = LINK_PAGE_POWER;
        F.nack_off = LINK_PW_PORT_SET;
        nsp_pump(&s, &p, 0u);                  /* the OFF done: pw_off clear */
        CHECK(!p.pw_off);
        nsp_post_on(&s, 1u << 6, NODE_SRV_PW_OK);
        nsp_do_on(&s, &k_ops, pw, sp, 0u);
        CHECK_EQ(s.end.result, NODE_SRV_PWR_NACK);
        CHECK(F.reads > 0u);
        F.nack = 0u;
        F.pol = NULL;
    }
}

TEST_CASE(one_on_at_a_time_and_none_against_its_own_off)
{
    nsp_t s;
    board3(&s);
    nsp_post_on(&s, 1u << 1, NODE_SRV_PW_OK);
    const uint8_t seq = s.end.seq;
    nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_OK);
    CHECK_EQ(s.on_what, 1u << 1);
    /* The second ends refused at once; the first goes on. */
    CHECK_EQ(s.end.seq, (uint8_t)(seq + 1u));
    CHECK_EQ(s.end.why, NODE_SRV_PW_ON_BUSY);
    nsp_post_off(&s, 1u << 1);
    CHECK_EQ(s.on_what, 0u);
    nsp_post_on(&s, 1u << 1, NODE_SRV_PW_OK);
    CHECK_EQ(s.on_what, 0u);
    CHECK_EQ(s.end.why, NODE_SRV_PW_OFF_OWED);
    nsp_post_on(&s, 0u, NODE_SRV_PW_OK);
    nsp_post_off(&s, 0u);
}

TEST_CASE(a_second_on_while_one_is_on_its_way_ends_refused_on_busy)
{
    nsp_t s;
    board3(&s);
    nsp_post_on(&s, NODE_SRV_PW_RAIL, NODE_SRV_PW_OK);
    CHECK(nsp_busy(&s));
    const uint8_t seq = s.end.seq;
    /* A central's port ON while the RAIL ON waits: not sent, not lost. */
    nsp_post_on(&s, 1u << 2, NODE_SRV_PW_OK);
    CHECK_EQ(s.end.seq, (uint8_t)(seq + 1u));
    CHECK_EQ(s.end.result, NODE_SRV_PWR_REFUSED);
    CHECK_EQ(s.end.why, NODE_SRV_PW_ON_BUSY);
    CHECK_EQ(s.end.what, 1u << 2);
    CHECK_EQ(s.on_what, NODE_SRV_PW_RAIL);  /* the first ON goes on */
    CHECK(nsp_busy(&s));
}

int main(void)
{
    RUN(a_second_on_while_one_is_on_its_way_ends_refused_on_busy);
    RUN(board_3_rail_on_switches_the_pd_mini_waits_then_rail_1);
    RUN(a_pd_mini_the_panel_switched_on_stays_on_for_the_screens_off);
    RUN(the_pd_mini_refused_unset_or_absent_ends_the_on);
    RUN(the_wait_runs_out_at_2500ms_and_the_pd_mini_goes_off);
    RUN(a_refused_or_unanswered_rail_1_switches_the_pd_mini_off);
    RUN(a_stop_a_loss_or_an_off_drops_the_wait_and_owes_the_pd_mini_off);
    RUN(port_want_is_read_before_each_write);
    RUN(a_refused_write_reads_power_again_for_the_reason);
    RUN(the_screens_off_gives_way_between_its_writes);
    RUN(a_rail_off_during_the_pd_minis_write_ends_the_on);
    RUN(a_port_off_through_the_policy_clears_only_its_own_bit);
    RUN(an_on_through_the_policy_goes_once_and_an_off_ends_it);
    RUN(the_pump_drops_an_on_when_the_gate_closes);
    RUN(rail_cleared_by_the_iomcu_switches_the_nodes_pd_mini_off);
    RUN(an_iomcu_of_4_45_switches_a_port_by_port_set_and_port_clr);
    RUN(one_on_at_a_time_and_none_against_its_own_off);
    RUN(a_refused_port_off_switches_every_port_off_at_once);
    RUN(a_refused_off_without_a_safer_write_owes_the_all_off_writes);
    RUN(an_off_that_yields_after_its_read_writes_nothing);
    RUN(a_bad_range_to_port_clr_switches_every_port_off_and_asks_identity);
    RUN(a_bad_range_to_port_set_asks_identity_before_the_next_write);
    RUN(no_power_write_after_a_loss_until_the_next_identity);
    RUN(a_port_off_that_yields_once_sends_nothing_of_the_older_way);
    RUN(a_bad_range_during_the_pd_minis_wait_keeps_it_owned_and_owed_off);
    RUN(the_wait_judges_no_supply_unread_since_a_forget);
    return test_summary("node_srv_pw");
}
