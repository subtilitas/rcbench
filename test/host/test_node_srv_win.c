/**
 * @file
 * @brief The servo node's channel stream and the central's channel operations
 *         (firmware/node/main/servo_ble/node_srv_win.c): RCNODE_T_SRV_WIN and
 *         RCNODE_T_SRV_PASS from the node's view, and the rules that take or
 *         refuse SETMV, SOURCE, PEAKS and CMD.
 *
 * The failures this is about: a raise of a running rail taken without the
 * central's hold; a lower set point or a SOURCE OFF refused for a link
 * reason (an OFF must never wait on the link); a set point written to an
 * IOmcu without RAIL_MV (board 3, board 4 before 4.44); a SOURCE other than
 * OFF sent while ARMED; a command written to a throttle, to a channel on
 * PASS-THROUGH, after 150ms (at any of its requests), or before CHAN_CFG
 * names the slot's role; a SOURCE built on the view after an earlier one
 * stood in part; a SOURCE write that changes channels it was not asked
 * for; IOmcu figures sent before IDENTITY or while lost; and
 * a repeated sense window not flagged.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_pass.h"
#include "link_pages_power.h"
#include "link_pages_sense_map.h"
#include "link_pages_status.h"
#include "node_srv_bind.h"
#include "node_srv_poll.h"
#include "node_srv_win.h"

#include <string.h>

/** Board 4 at 4.47, SAFE, linked and accepted, every row read, the rail
 *  off at 5000mV, every channel BENCH. */
static void view(node_srv_view_t *v)
{
    memset(v, 0, sizeof *v);
    v->pol.panel = NODE_SRV_LINKED;
    v->pol.arm = NODE_SRV_SAFE;
    v->linked = true;
    v->board = NODE_SRV_IOMCU_BOARD_RSN9;
    v->identity[LINK_ID_PROTOCOL_MINOR] = 47u;
    v->read_rows = 0xFFFFFFFFu;
    v->power[LINK_PW_RAIL_MV] = 5000u;
    for (unsigned k = 0; k < LINK_PA_CHANNELS; ++k) {
        v->pass[LINK_PA_SOURCE(k)] = LINK_PA_SRC_BENCH;
    }
}

/** Bind OUTPUTS slot @p s to channel @p k's pin with @p driver and first
 *  channel @p ch. */
static void bind(node_srv_view_t *v, unsigned s, unsigned k, uint16_t driver,
                 unsigned ch)
{
    uint16_t *o = &v->outputs[s * LINK_OS_STRIDE];
    o[LINK_OS_DRIVER] = driver;
    o[LINK_OS_PIN] = nsb_pin(v->board, k);
    o[LINK_OS_RANGE] = LINK_OS_RANGE_OF(ch, 1u);
    o[LINK_OS_RATE_HZ] = 50u;
    /* CHAN_CFG is read: ROLE 0 would be a throttle. */
    v->chan_cfg[ch * LINK_CC_STRIDE + LINK_CC_ROLE] =
        driver == LINK_DRIVER_PWM ? LINK_CC_ROLE_SURFACE : LINK_CC_ROLE_THROTTLE;
}

TEST_CASE(a_lower_set_point_is_taken_without_the_link_and_a_raise_needs_it)
{
    node_srv_view_t v;
    view(&v);
    /* Lower or the same: taken whatever the link says. */
    CHECK_EQ(nsw_judge_setmv(&v, NODE_SRV_PW_NO_PANEL, 4800u, false), RCNODE_SOY_OK);
    CHECK_EQ(nsw_judge_setmv(&v, NODE_SRV_PW_STOP, 5000u, false), RCNODE_SOY_OK);
    /* Higher: the gate. */
    CHECK_EQ(nsw_judge_setmv(&v, NODE_SRV_PW_NO_PANEL, 6000u, true), RCNODE_SOY_NO_PANEL);
    CHECK_EQ(nsw_judge_setmv(&v, NODE_SRV_PW_STOP, 6000u, true), RCNODE_SOY_STOP);
    CHECK_EQ(nsw_judge_setmv(&v, NODE_SRV_PW_OK, 6000u, false), RCNODE_SOY_OK);
    /* Higher while the rail is on or starting: the central's hold too. */
    v.power[LINK_PW_RAIL] = 1u;
    CHECK_EQ(nsw_judge_setmv(&v, NODE_SRV_PW_OK, 6000u, false), RCNODE_SOY_HOLD);
    CHECK_EQ(nsw_judge_setmv(&v, NODE_SRV_PW_OK, 6000u, true), RCNODE_SOY_OK);
    CHECK_EQ(nsw_judge_setmv(&v, NODE_SRV_PW_OK, 4000u, false), RCNODE_SOY_OK);
    v.power[LINK_PW_RAIL] = 0u;
    v.pw_rail_busy = true;
    CHECK_EQ(nsw_judge_setmv(&v, NODE_SRV_PW_OK, 6000u, false), RCNODE_SOY_HOLD);
    /* RAIL_MV unread: every value is a raise. */
    v.pw_rail_busy = false;
    v.power[LINK_PW_RAIL_MV] = 0u;
    CHECK_EQ(nsw_judge_setmv(&v, NODE_SRV_PW_NO_PANEL, 900u, false), RCNODE_SOY_NO_PANEL);
}

/* The panel's grant: every set point by the node's own limits and its gate,
 * the lower ones too, or none of it. */
TEST_CASE(a_grant_is_taken_with_every_set_point_or_not_at_all)
{
    node_srv_view_t v;
    view(&v);                                   /* RAIL_MV 5000 */
    nsg_go_t go = { .run = 1u, .roles = 2u, .mv = { 4800u, 6000u, 8400u },
                    .port = 1u };
    CHECK(nsw_can_go(&v));
    CHECK(nsw_go_mv_ok(&v, NODE_SRV_PW_OK, &go));
    v.power[LINK_PW_RAIL] = 1u;
    CHECK(nsw_go_mv_ok(&v, NODE_SRV_PW_OK, &go));
    go.mv[1] = 8401u;
    CHECK(!nsw_go_mv_ok(&v, NODE_SRV_PW_OK, &go));
    go.mv[1] = 799u;
    CHECK(!nsw_go_mv_ok(&v, NODE_SRV_PW_OK, &go));
    go.mv[1] = 0u;                              /* only 4.80V, a lower one */
    CHECK(nsw_go_mv_ok(&v, NODE_SRV_PW_OK, &go));
    CHECK(!nsw_go_mv_ok(&v, NODE_SRV_PW_NO_PANEL, &go));
    CHECK(!nsw_go_mv_ok(&v, NODE_SRV_PW_STOP, &go));
    go.mv[0] = 0u;
    CHECK(!nsw_go_mv_ok(&v, NODE_SRV_PW_OK, &go));
    /* No set point to bind, or no IOmcu: the node takes no grant. */
    v.identity[LINK_ID_PROTOCOL_MINOR] = 43u;
    go.mv[0] = 4800u;
    CHECK(!nsw_can_go(&v));
    CHECK(!nsw_go_mv_ok(&v, NODE_SRV_PW_OK, &go));
    view(&v);
    v.board = NODE_SRV_IOMCU_BOARD;
    CHECK(!nsw_can_go(&v));
    view(&v);
    v.pol.iomcu_lost = true;
    CHECK(!nsw_can_go(&v));
    CHECK(!nsw_go_mv_ok(&v, NODE_SRV_PW_OK, &go));
}

TEST_CASE(a_set_point_needs_board_4_at_4_44_and_the_iomcu)
{
    node_srv_view_t v;
    view(&v);
    v.identity[LINK_ID_PROTOCOL_MINOR] = 43u;
    CHECK_EQ(nsw_judge_setmv(&v, NODE_SRV_PW_OK, 4000u, false), RCNODE_SOY_NO_RAIL);
    view(&v);
    v.board = NODE_SRV_IOMCU_BOARD;
    CHECK_EQ(nsw_judge_setmv(&v, NODE_SRV_PW_OK, 4000u, false), RCNODE_SOY_NO_RAIL);
    view(&v);
    v.read_rows &= ~(1u << NODE_SRV_ROW_POWER);
    CHECK_EQ(nsw_judge_setmv(&v, NODE_SRV_PW_OK, 4000u, false), RCNODE_SOY_NO_RAIL);
    view(&v);
    v.pol.iomcu_lost = true;
    CHECK_EQ(nsw_judge_setmv(&v, NODE_SRV_PW_OK, 4000u, false), RCNODE_SOY_NO_IOMCU);
    view(&v);
    v.linked = false;
    CHECK_EQ(nsw_judge_setmv(&v, NODE_SRV_PW_OK, 4000u, false), RCNODE_SOY_NO_IOMCU);
}

TEST_CASE(source_off_is_never_refused_for_the_link_and_the_rest_wants_safe)
{
    node_srv_view_t v;
    view(&v);
    CHECK_EQ(nsw_judge_source(&v, NODE_SRV_PW_STOP, RCNODE_SSRC_OFF), RCNODE_SOY_OK);
    CHECK_EQ(nsw_judge_source(&v, NODE_SRV_PW_NO_PANEL, RCNODE_SSRC_PASS),
             RCNODE_SOY_NO_PANEL);
    CHECK_EQ(nsw_judge_source(&v, NODE_SRV_PW_OK, RCNODE_SSRC_PASS), RCNODE_SOY_OK);
    v.pol.arm = NODE_SRV_ARMED;
    CHECK_EQ(nsw_judge_source(&v, NODE_SRV_PW_OK, RCNODE_SSRC_BENCH), RCNODE_SOY_ARMED);
    CHECK_EQ(nsw_judge_source(&v, NODE_SRV_PW_OK, RCNODE_SSRC_OFF), RCNODE_SOY_OK);
    v.pol.arm = NODE_SRV_SAFE;
    v.status[LINK_ST_STATE] = LINK_STATE_ARMED;   /* the IOmcu's own word */
    CHECK_EQ(nsw_judge_source(&v, NODE_SRV_PW_OK, RCNODE_SSRC_PASS), RCNODE_SOY_ARMED);
    /* No PASS: board 4 before 4.46, or PASS not read yet. */
    view(&v);
    v.identity[LINK_ID_PROTOCOL_MINOR] = 45u;
    CHECK_EQ(nsw_judge_source(&v, NODE_SRV_PW_OK, RCNODE_SSRC_OFF), RCNODE_SOY_NO_PASS);
    view(&v);
    v.read_rows &= ~(1u << NODE_SRV_ROW_PASS);
    CHECK_EQ(nsw_judge_source(&v, NODE_SRV_PW_OK, RCNODE_SSRC_OFF), RCNODE_SOY_NO_PASS);
    view(&v);
    v.pol.iomcu_lost = true;
    CHECK_EQ(nsw_judge_source(&v, NODE_SRV_PW_OK, RCNODE_SSRC_OFF), RCNODE_SOY_NO_IOMCU);
}

TEST_CASE(a_source_write_changes_only_its_channels)
{
    node_srv_view_t v;
    view(&v);
    v.pass[LINK_PA_SOURCE(4)] = LINK_PA_SRC_PASS;
    uint16_t r[RCNODE_SRV_CH];
    nsw_source_regs(&v, RCNODE_SSRC_OFF, 0x0101u, r);
    CHECK_EQ(r[0], LINK_PA_SRC_OFF);
    CHECK_EQ(r[8], LINK_PA_SRC_OFF);
    CHECK_EQ(r[4], LINK_PA_SRC_PASS);
    CHECK_EQ(r[1], LINK_PA_SRC_BENCH);
}

TEST_CASE(counts_want_the_gate_and_pass)
{
    node_srv_view_t v;
    view(&v);
    CHECK_EQ(nsw_judge_counts(&v, NODE_SRV_PW_OK), RCNODE_SOY_OK);
    CHECK_EQ(nsw_judge_counts(&v, NODE_SRV_PW_OFF_OWED), RCNODE_SOY_OFF_OWED);
    v.board = NODE_SRV_IOMCU_BOARD_RSN9;
    v.identity[LINK_ID_PROTOCOL_MINOR] = 45u;
    CHECK_EQ(nsw_judge_counts(&v, NODE_SRV_PW_OK), RCNODE_SOY_NO_PASS);
}

TEST_CASE(a_cmd_drives_bench_channels_with_a_servo_slot_only)
{
    node_srv_view_t v;
    view(&v);
    bind(&v, 0u, 0u, LINK_DRIVER_PWM, 0u);    /* S1 -> channel 1 */
    bind(&v, 1u, 1u, LINK_DRIVER_DSHOT, 1u);  /* S2: a throttle */
    bind(&v, 2u, 2u, LINK_DRIVER_PWM, 9u);    /* S3 -> channel 10 (HI) */
    bind(&v, 3u, 3u, LINK_DRIVER_PWM, 3u);    /* S4, on PASS-THROUGH */
    v.pass[LINK_PA_SOURCE(3)] = LINK_PA_SRC_PASS;
    nsw_cmd_at_t at[RCNODE_SRV_CH];
    CHECK_EQ(nsw_cmd_channels(&v, at), 0x0005u);
    CHECK_EQ(at[0].page, LINK_PAGE_CHANNELS);
    CHECK_EQ(at[0].reg, 0u);
    CHECK_EQ(at[2].page, LINK_PAGE_CHANNELS_HI);
    CHECK_EQ(at[2].reg, 1u);
    uint16_t cmd[RCNODE_SRV_CH];
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        cmd[k] = 500u;
    }
    uint16_t m = 0xFFFFu;
    CHECK_EQ(nsw_judge_cmd(&v, NODE_SRV_PW_OK, cmd, 150u, &m), RCNODE_SOY_OK);
    CHECK_EQ(m, 0x0005u);
    cmd[0] = RCNODE_CMD_NONE;
    CHECK_EQ(nsw_judge_cmd(&v, NODE_SRV_PW_OK, cmd, 0u, &m), RCNODE_SOY_OK);
    CHECK_EQ(m, 0x0004u);
    CHECK_EQ(nsw_judge_cmd(&v, NODE_SRV_PW_OK, cmd, 151u, &m), RCNODE_SOY_STALE);
    CHECK_EQ(m, 0u);
    CHECK_EQ(nsw_judge_cmd(&v, NODE_SRV_PW_NO_PANEL, cmd, 0u, &m), RCNODE_SOY_NO_PANEL);
    cmd[2] = RCNODE_CMD_NONE;
    CHECK_EQ(nsw_judge_cmd(&v, NODE_SRV_PW_OK, cmd, 0u, &m), RCNODE_SOY_NO_BENCH);
    /* Board 4 before 4.46: no SOURCE, a bound servo slot is BENCH. */
    v.identity[LINK_ID_PROTOCOL_MINOR] = 45u;
    CHECK_EQ(nsw_cmd_channels(&v, NULL), 0x000Du);
}

/** A scripted IOmcu for nsw_cmd_send(): each request takes @c took ms. */
typedef struct {
    uint32_t now;       /* the clock */
    uint32_t took;      /* one request's time */
    unsigned n;         /* requests sent */
    uint8_t  page[8];   /* their pages */
    uint8_t  off[8];    /* their first registers */
    uint8_t  cnt[8];    /* their counts */
    uint32_t age[8];    /* the CMD's age at each */
    uint32_t at;        /* the CMD's arrival */
} cmd_rig_t;

// cppcheck-suppress constParameterCallback
static uint32_t cmd_rig_now(void *ctx)
{
    return ((const cmd_rig_t *)ctx)->now;
}

static uint8_t cmd_rig_write(void *ctx, uint8_t page, uint8_t off, uint8_t n,
                             const uint16_t *regs, uint8_t *why)
{
    (void)regs;
    (void)why;
    cmd_rig_t *r = ctx;
    if (r->n < 8u) {
        r->page[r->n] = page;
        r->off[r->n] = off;
        r->cnt[r->n] = n;
        r->age[r->n] = r->now - r->at;
        ++r->n;
    }
    r->now += r->took;
    return RCNODE_SOR_TAKEN;
}

/* Channels 1 to 6 on CHANNELS 0 to 5, channel 7 on CHANNELS_HI 0: three
 * requests (4, 2 and 1 registers), the first at age 140ms, each taking
 * @p took ms. */
static uint8_t send_late(cmd_rig_t *r, uint32_t took, uint8_t *why)
{
    nsw_cmd_at_t to[RCNODE_SRV_CH];
    memset(to, 0, sizeof to);
    for (unsigned k = 0; k < 6u; ++k) {
        to[k].page = LINK_PAGE_CHANNELS;
        to[k].reg = (uint8_t)k;
    }
    to[6].page = LINK_PAGE_CHANNELS_HI;
    to[6].reg = 0u;
    uint16_t cmd[RCNODE_SRV_CH];
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        cmd[k] = 500u;
    }
    memset(r, 0, sizeof *r);
    r->at = 0xFFFFFF00u;          /* across the clock's wrap */
    r->now = r->at + 140u;
    r->took = took;
    *why = RCNODE_SOY_OK;
    return nsw_cmd_send(to, 0x007Fu, cmd, r->at, cmd_rig_write, cmd_rig_now, r, why);
}

TEST_CASE(a_cmd_past_150ms_sends_no_further_request)
{
    /* The deadline held at the first request only. */
    cmd_rig_t r;
    uint8_t why;
    CHECK_EQ(send_late(&r, 5u, &why), RCNODE_SOR_TAKEN);
    CHECK_EQ(r.n, 3u);
    CHECK_EQ(r.cnt[0], 4u);
    CHECK_EQ(r.cnt[1], 2u);
    CHECK_EQ(r.off[1], 4u);
    CHECK_EQ(r.page[2], LINK_PAGE_CHANNELS_HI);
    CHECK_EQ(r.cnt[2], 1u);
    /* 140, 150: the second goes at 150ms, the third at 160 does not. */
    CHECK_EQ(send_late(&r, 10u, &why), RCNODE_SOR_REFUSED);
    CHECK_EQ(why, RCNODE_SOY_STALE);
    CHECK_EQ(r.n, 2u);
    CHECK_EQ(r.age[1], 150u);
    /* 140, 151: the second does not go. */
    CHECK_EQ(send_late(&r, 11u, &why), RCNODE_SOR_REFUSED);
    CHECK_EQ(why, RCNODE_SOY_STALE);
    CHECK_EQ(r.n, 1u);
    CHECK_EQ(r.age[0], 140u);
}

TEST_CASE(a_cmd_waits_for_both_chan_cfg_pages)
{
    /* A PWM slot whose ROLE is the throttle, CHAN_CFG_HI not
     * read: without the role every PWM slot would pass as a servo. */
    node_srv_view_t v;
    view(&v);
    bind(&v, 0u, 0u, LINK_DRIVER_PWM, 0u);
    v.chan_cfg[LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
    uint16_t cmd[RCNODE_SRV_CH];
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        cmd[k] = 500u;
    }
    uint16_t m = 0u;
    v.read_rows &= ~(1u << NODE_SRV_ROW_CHAN_CFG_HI);
    CHECK_EQ(nsw_cmd_channels(&v, NULL), 0u);
    CHECK_EQ(nsw_judge_cmd(&v, NODE_SRV_PW_OK, cmd, 0u, &m), RCNODE_SOY_NO_BENCH);
    v.read_rows |= 1u << NODE_SRV_ROW_CHAN_CFG_HI;
    v.read_rows &= ~(1u << NODE_SRV_ROW_CHAN_CFG);
    CHECK_EQ(nsw_cmd_channels(&v, NULL), 0u);
    v.read_rows |= 1u << NODE_SRV_ROW_CHAN_CFG;
    CHECK_EQ(nsw_cmd_channels(&v, NULL), 0u);          /* a throttle */
    v.chan_cfg[LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    CHECK_EQ(nsw_cmd_channels(&v, NULL), 0x0001u);
}

TEST_CASE(a_source_after_an_untaken_one_waits_for_pass)
{
    /* An untaken SOURCE may stand in part on the IOmcu; the
     * next one must not build its other channels from the stale view. */
    node_srv_view_t v;
    view(&v);
    v.pass_gen = 7u;
    nsw_t w;
    nsw_init(&w);
    CHECK(nsw_push(&w, RCNODE_OP_SRV_SOURCE, RCNODE_SSRC_OFF, 0x0100u));
    CHECK(!nsw_waits(&w, &v));
    nsw_source_failed(&w, v.pass_gen);
    CHECK(nsw_waits(&w, &v));
    CHECK(nsw_waits(&w, &v));                 /* no read yet */
    ++v.pass_gen;                             /* PASS read */
    CHECK(!nsw_waits(&w, &v));
    CHECK(!w.src_wait);
    /* Another kind of operation never waits; nor without an IOmcu. */
    nsw_source_failed(&w, v.pass_gen);
    nsw_op_t o;
    CHECK(nsw_pop(&w, NODE_SRV_PW_OK, &o));
    CHECK(nsw_push(&w, RCNODE_OP_SRV_PEAKS, RCNODE_SPK_PEAKS, 0u));
    CHECK(!nsw_waits(&w, &v));
    CHECK(nsw_push(&w, RCNODE_OP_SRV_SOURCE, RCNODE_SSRC_PASS, 1u));
    CHECK(nsw_pop(&w, NODE_SRV_PW_OK, &o));                   /* the PEAKS */
    CHECK(nsw_waits(&w, &v));
    v.pol.iomcu_lost = true;
    CHECK(!nsw_waits(&w, &v));
    CHECK(!nsw_waits(NULL, &v));
}

TEST_CASE(the_window_packet_holds_the_view)
{
    node_srv_view_t v;
    view(&v);
    v.pol.arm = NODE_SRV_ARMED;
    bind(&v, 0u, 0u, LINK_DRIVER_PWM, 0u);
    v.pass[LINK_PA_SOURCE(1)] = LINK_PA_SRC_PASS;
    v.pass[LINK_PA_IN_US(1)] = 1501u;
    v.pass[LINK_PA_OUT_US(1)] = 1502u;
    v.pass[LINK_PA_LOST] = 0x0300u;    /* bit 9 is past S9 */
    v.pass[LINK_PA_FLAGS] = LINK_PA_F_SESSION;
    v.win_a[LINK_SX_FLAGS] = LINK_SX_HAVE;
    v.win_a[LINK_SX_WINDOW] = 77u;
    v.win_a[LINK_SX_E(1, LINK_SX_E_FLAGS)] = LINK_SX_E_CURRENT | LINK_SX_E_VOLTAGE;
    v.win_a[LINK_SX_E(1, LINK_SX_E_MEAN_MA)] = (uint16_t)-20;
    v.win_a[LINK_SX_E(1, LINK_SX_E_MAX_MA)] = 1234u;
    v.win_a[LINK_SX_E(1, LINK_SX_E_MEAN_MV)] = 6010u;
    /* S1 clipped high among samples that are not, S9 clipped low alone. */
    v.win_a[LINK_SX_E(0, LINK_SX_E_FLAGS)] = LINK_SX_E_CURRENT | LINK_SX_E_CLIP_HI;
    v.win_b[LINK_SX_E(2, LINK_SX_E_FLAGS)] = LINK_SX_E_VOLTAGE | LINK_SX_E_CLIP_LO;    /* S9 */
    v.win_b[LINK_SX_E(2, LINK_SX_E_MEAN_MV)] = 5990u;
    v.win_b[LINK_SX_E(2, LINK_SX_E_MAX_MA)] = 999u;               /* no current */
    nsw_t w;
    nsw_init(&w);
    nsw_winrep(&w, 1u);
    nsw_kat(&w, 0x2222u, 1000u);
    nsw_end(&w, RCNODE_OP_SRV_SETMV, RCNODE_SOR_REFUSED, RCNODE_SOY_HOLD);
    rcnode_srv_win_t p;
    memset(&p, 0, sizeof p);
    nsw_fill_win(&v, &w, 1030u, &p);
    CHECK_EQ(p.num, 0u);
    CHECK_EQ(p.state, RCNODE_SRV_ARMED);
    CHECK_EQ(p.flags, RCNODE_SWF_IOMCU | RCNODE_SWF_SENSE | RCNODE_SWF_PASS
                      | RCNODE_SWF_SESSION);
    CHECK_EQ(p.swin, 77u);
    CHECK_EQ(p.active, 0x0003u);
    CHECK_EQ(p.lost, 0x0100u);
    CHECK_EQ(p.have_i, 0x0003u);
    CHECK_EQ(p.have_v, 0x0102u);
    CHECK_EQ(p.clip, 0x0101u);
    CHECK_EQ(p.ch[1].mean_ma, -20);
    CHECK_EQ(p.ch[1].max_ma, 1234);
    CHECK_EQ(p.ch[1].in_us, 1501u);
    CHECK_EQ(p.ch[8].max_ma, 0);
    CHECK_EQ(p.ch[8].mean_mv, 5990u);
    CHECK_EQ(rcnode_srv_src(p.src, 1u), RCNODE_SSRC_PASS);
    CHECK_EQ(rcnode_srv_src(p.src, 0u), RCNODE_SSRC_BENCH);
    CHECK_EQ(p.ka_ms, 0x2222u);
    CHECK_EQ(p.ka_age_ms, 30u);
    /* A KAT stamped 1ms after the pump's clock is new, not 65,535ms old. */
    rcnode_srv_win_t early;
    memset(&early, 0, sizeof early);
    nsw_fill_win(&v, &w, 999u, &early);
    CHECK_EQ(early.ka_ms, 0x2222u);
    CHECK_EQ(early.ka_age_ms, 0u);
    CHECK_EQ(p.op_seq, 1u);
    CHECK_EQ(p.op_why, RCNODE_SOY_HOLD);
    uint8_t b[RCNODE_SRV_WIN_LEN];
    CHECK_EQ(rcnode_enc_srv_win(&p, b, sizeof b), RCNODE_SRV_WIN_LEN);
    /* Sent: the next is number 1, and the same window again is a repeat. */
    nsw_sent(&w, &p);
    nsw_fill_win(&v, &w, 1080u, &p);
    CHECK_EQ(p.num, 1u);
    CHECK((p.flags & RCNODE_SWF_REPEAT) != 0u);
    nsw_sent(&w, &p);
    v.win_a[LINK_SX_WINDOW] = 78u;
    nsw_fill_win(&v, &w, 1130u, &p);
    CHECK((p.flags & RCNODE_SWF_REPEAT) == 0u);
}

/** One packet filled and sent; what it names. */
static rcnode_srv_win_t packet(nsw_t *w)
{
    node_srv_view_t v;
    rcnode_srv_win_t p;
    view(&v);
    memset(&p, 0, sizeof p);
    nsw_fill_win(&v, w, 1000u, &p);
    nsw_sent(w, &p);
    return p;
}

/* A refused THROTTLE is the panel's only word that its motor stands at 0:
 * an operation that ends in the same pass does not cover it. */
TEST_CASE(a_refused_throttle_stays_named_for_three_packets)
{
    nsw_t w;
    nsw_init(&w);
    nsw_end(&w, RCNODE_OP_SRV_THR, RCNODE_SOR_REFUSED, RCNODE_SOY_THR_FIRST);
    nsw_end(&w, RCNODE_OP_SRV_SOURCE, RCNODE_SOR_TAKEN, 0u);
    nsw_end(&w, RCNODE_OP_SRV_SETMV, RCNODE_SOR_REFUSED, RCNODE_SOY_HOLD);
    const uint8_t seq = w.op_seq;
    for (unsigned i = 0u; i < NSW_THR_KEEP; ++i) {
        const rcnode_srv_win_t p = packet(&w);
        CHECK_EQ(p.op, RCNODE_OP_SRV_THR);
        CHECK_EQ(p.op_res, RCNODE_SOR_REFUSED);
        CHECK_EQ(p.op_why, RCNODE_SOY_THR_FIRST);
        CHECK_EQ(p.op_seq, seq);
    }
    /* The last of those that waited, under a number of its own. */
    rcnode_srv_win_t p = packet(&w);
    CHECK_EQ(p.op, RCNODE_OP_SRV_SETMV);
    CHECK_EQ(p.op_why, RCNODE_SOY_HOLD);
    CHECK_EQ(p.op_seq, (uint8_t)(seq + 1u));
    p = packet(&w);
    CHECK_EQ(p.op_seq, (uint8_t)(seq + 1u));
}

TEST_CASE(a_newer_verdict_on_the_throttle_is_named_at_once)
{
    nsw_t w;
    nsw_init(&w);
    nsw_end(&w, RCNODE_OP_SRV_THR, RCNODE_SOR_REFUSED, RCNODE_SOY_THR_FIRST);
    (void)packet(&w);
    nsw_end(&w, RCNODE_OP_SRV_THR, RCNODE_SOR_TAKEN, 0u);
    CHECK_EQ(packet(&w).op_res, RCNODE_SOR_TAKEN);
    /* A throttle taken is owed nothing: the next operation at once. */
    nsw_end(&w, RCNODE_OP_SRV_SOURCE, RCNODE_SOR_TAKEN, 0u);
    CHECK_EQ(packet(&w).op, RCNODE_OP_SRV_SOURCE);
    /* And without a refused throttle nothing waits. */
    nsw_init(&w);
    nsw_end(&w, RCNODE_OP_SRV_SETMV, RCNODE_SOR_REFUSED, RCNODE_SOY_HOLD);
    nsw_end(&w, RCNODE_OP_SRV_SOURCE, RCNODE_SOR_TAKEN, 0u);
    CHECK_EQ(packet(&w).op, RCNODE_OP_SRV_SOURCE);
}

TEST_CASE(a_refused_throttle_ends_with_its_link)
{
    nsw_t w;
    nsw_init(&w);
    nsw_end(&w, RCNODE_OP_SRV_THR, RCNODE_SOR_REFUSED, RCNODE_SOY_THR_FIRST);
    nsw_end(&w, RCNODE_OP_SRV_SOURCE, RCNODE_SOR_TAKEN, 0u);
    nsw_link_end(&w);
    CHECK_EQ(packet(&w).op, RCNODE_OP_SRV_SOURCE);
    nsw_end(&w, RCNODE_OP_SRV_SETMV, RCNODE_SOR_TAKEN, 0u);
    CHECK_EQ(packet(&w).op, RCNODE_OP_SRV_SETMV);
}

TEST_CASE(nothing_of_the_iomcu_before_identity_or_while_lost)
{
    node_srv_view_t v;
    view(&v);
    v.win_a[LINK_SX_FLAGS] = LINK_SX_HAVE;
    v.pass[LINK_PA_IN_US(0)] = 1500u;
    v.pass_stat[LINK_PT_FRAMES(0)] = 9u;
    v.pol.iomcu_lost = true;
    nsw_t w;
    nsw_init(&w);
    rcnode_srv_win_t p;
    memset(&p, 0, sizeof p);
    nsw_fill_win(&v, &w, 0u, &p);
    CHECK_EQ(p.flags, 0u);
    CHECK_EQ(p.ch[0].in_us, 0u);
    CHECK_EQ(p.src, 0u);
    CHECK_EQ(p.ka_ms, 0u);
    rcnode_srv_pass_t q;
    CHECK(!nsw_fill_pass(&v, &q));
    v.pol.iomcu_lost = false;
    CHECK(nsw_fill_pass(&v, &q));
    CHECK_EQ(q.in[0].frames, 9u);
    v.read_rows &= ~(1u << NODE_SRV_ROW_PASS_STAT);
    CHECK(!nsw_fill_pass(&v, &q));
    v.linked = false;
    CHECK_EQ(nsw_active(&v), 0u);
    nsw_fill_win(NULL, NULL, 0u, &p);
    CHECK_EQ(p.state, 0u);
}

TEST_CASE(board_4_before_4_46_sends_the_commanded_pulse_while_armed)
{
    node_srv_view_t v;
    view(&v);
    v.identity[LINK_ID_PROTOCOL_MINOR] = 45u;
    bind(&v, 0u, 0u, LINK_DRIVER_PWM, 0u);
    v.chan_cfg[LINK_CC_MIN_US] = 1000u;
    v.chan_cfg[LINK_CC_MAX_US] = 2000u;
    v.channels[0] = 500u;
    nsw_t w;
    nsw_init(&w);
    rcnode_srv_win_t p;
    memset(&p, 0, sizeof p);
    nsw_fill_win(&v, &w, 0u, &p);
    CHECK_EQ(p.ch[0].out_us, 0u);          /* SAFE: nothing */
    CHECK((p.flags & RCNODE_SWF_PASS) == 0u);
    v.pol.arm = NODE_SRV_ARMED;
    nsw_fill_win(&v, &w, 0u, &p);
    CHECK_EQ(p.ch[0].out_us, 1500u);
}

TEST_CASE(the_queue_holds_eight_and_ends_the_ninth)
{
    nsw_t w;
    nsw_init(&w);
    for (unsigned i = 0; i < NSW_FIFO; ++i) {
        CHECK(nsw_push(&w, RCNODE_OP_SRV_SOURCE, (uint8_t)i, (uint16_t)(1u << i)));
    }
    CHECK(!nsw_push(&w, RCNODE_OP_SRV_PEAKS, 1u, 0u));
    CHECK_EQ(w.op_seq, 1u);
    CHECK_EQ(w.op_res, RCNODE_SOR_NO_ANSWER);
    nsw_op_t o;
    CHECK(nsw_pop(&w, NODE_SRV_PW_OK, &o));
    CHECK_EQ(o.a, 0u);
    CHECK(nsw_pop(&w, NODE_SRV_PW_OK, &o));
    CHECK_EQ(o.b, 2u);
    nsw_link_end(&w);
    CHECK(!nsw_pop(&w, NODE_SRV_PW_OK, &o));
    CHECK_EQ(w.steps, 0u);
    CHECK_EQ(w.op_seq, 1u);               /* the count stays */
    nsw_winrep(&w, 5u);
    CHECK_EQ(w.steps, 2u);
    nsw_init(NULL);
    nsw_link_end(NULL);
    nsw_winrep(NULL, 1u);
    nsw_kat(NULL, 1u, 0u);
    nsw_end(NULL, 0u, 0u, 0u);
    CHECK(!nsw_push(NULL, 0u, 0u, 0u));
    CHECK(!nsw_pop(NULL, NODE_SRV_PW_OK, &o));
    nsw_sent(NULL, NULL);
}

/** @brief Board 4's channels owed back to PASS-THROUGH while no central
 *  is linked: the BENCH ones, only once the IOmcu is taken, PASS read and
 *  the node SAFE; none without the capture; board 3 keeps BENCH. */
TEST_CASE(board_4_puts_bench_channels_back_to_pass_through)
{
    node_srv_view_t v;
    bool ready = false;
    view(&v);
    v.pass[LINK_PA_SOURCE(2)] = LINK_PA_SRC_PASS;
    v.pass[LINK_PA_SOURCE(5)] = LINK_PA_SRC_OFF;
    CHECK_EQ(nsw_pass_back(&v, &ready), 0x01DBu);
    CHECK(ready);
    /* Not yet: ARMED (the node's or the IOmcu's word), PASS unread, no
     * IOmcu. */
    v.pol.arm = NODE_SRV_ARMED;
    CHECK_EQ(nsw_pass_back(&v, &ready), 0u);
    CHECK(!ready);
    view(&v);
    v.status[LINK_ST_STATE] = LINK_STATE_ARMED;
    CHECK_EQ(nsw_pass_back(&v, &ready), 0u);
    CHECK(!ready);
    view(&v);
    v.read_rows &= ~(1u << NODE_SRV_ROW_PASS);
    CHECK_EQ(nsw_pass_back(&v, &ready), 0u);
    CHECK(!ready);
    view(&v);
    v.identity[LINK_ID_PROTOCOL_MINOR] = 45u;   /* no PASS before 4.46 */
    CHECK_EQ(nsw_pass_back(&v, &ready), 0u);
    CHECK(!ready);
    view(&v);
    v.pol.iomcu_lost = true;
    CHECK_EQ(nsw_pass_back(&v, &ready), 0u);
    CHECK(!ready);
    /* Final and empty: no capture, or board 3. */
    view(&v);
    v.pass[LINK_PA_FLAGS] = LINK_PA_F_NO_CAPTURE;
    CHECK_EQ(nsw_pass_back(&v, &ready), 0u);
    CHECK(ready);
    view(&v);
    v.board = NODE_SRV_IOMCU_BOARD;
    CHECK_EQ(nsw_pass_back(&v, &ready), 0u);
    CHECK(ready);
    CHECK_EQ(nsw_pass_back(NULL, &ready), 0u);
    CHECK(!ready);
}

/** @brief A TRIP's write of a port's critical limit: lower or equal
 *  taken while the gate is shut, any other change (higher, 0 the default,
 *  unknown) only through the gate; no CRIT_MA (board 3, before 4.49, POWER
 *  unread) and no IOmcu refuse. */
TEST_CASE(a_trip_limit_lowers_always_and_raises_through_the_gate)
{
    node_srv_view_t v;
    view(&v);
    v.identity[LINK_ID_PROTOCOL_MINOR] = 49u;
    CHECK(nsw_has_crit(&v));
    CHECK_EQ(nsw_judge_trip(&v, NODE_SRV_PW_STOP, true, 2000u, 1500u), RCNODE_SOY_OK);
    CHECK_EQ(nsw_judge_trip(&v, NODE_SRV_PW_STOP, true, 2000u, 2000u), RCNODE_SOY_OK);
    CHECK_EQ(nsw_judge_trip(&v, NODE_SRV_PW_STOP, true, 2000u, 2001u), RCNODE_SOY_STOP);
    CHECK_EQ(nsw_judge_trip(&v, NODE_SRV_PW_NO_PANEL, true, 2000u, 0u),
             RCNODE_SOY_NO_PANEL);
    CHECK_EQ(nsw_judge_trip(&v, NODE_SRV_PW_NO_PANEL, false, 2000u, 500u),
             RCNODE_SOY_NO_PANEL);
    CHECK_EQ(nsw_judge_trip(&v, NODE_SRV_PW_OK, true, 2000u, 4000u), RCNODE_SOY_OK);
    CHECK_EQ(nsw_judge_trip(&v, NODE_SRV_PW_OK, false, 0u, 0u), RCNODE_SOY_OK);
    v.identity[LINK_ID_PROTOCOL_MINOR] = 48u;
    CHECK(!nsw_has_crit(&v));
    CHECK_EQ(nsw_judge_trip(&v, NODE_SRV_PW_OK, true, 2000u, 100u), RCNODE_SOY_NO_CRIT);
    view(&v);
    v.identity[LINK_ID_PROTOCOL_MINOR] = 49u;
    v.board = NODE_SRV_IOMCU_BOARD;
    CHECK_EQ(nsw_judge_trip(&v, NODE_SRV_PW_OK, true, 2000u, 100u), RCNODE_SOY_NO_CRIT);
    view(&v);
    v.identity[LINK_ID_PROTOCOL_MINOR] = 49u;
    v.read_rows &= ~(1u << NODE_SRV_ROW_POWER);
    CHECK_EQ(nsw_judge_trip(&v, NODE_SRV_PW_OK, true, 2000u, 100u), RCNODE_SOY_NO_CRIT);
    view(&v);
    v.identity[LINK_ID_PROTOCOL_MINOR] = 49u;
    v.pol.iomcu_lost = true;
    CHECK_EQ(nsw_judge_trip(&v, NODE_SRV_PW_OK, true, 2000u, 100u), RCNODE_SOY_NO_IOMCU);
    CHECK_EQ(nsw_judge_trip(NULL, NODE_SRV_PW_OK, true, 2000u, 100u), RCNODE_SOY_NO_IOMCU);
    CHECK(!nsw_has_crit(NULL));
}

/** @brief The copy of CRIT_MA: only a confirmed entry lets a write past
 *  the gate.  4000 read, 500 written, the read-back failed: a later 3000
 *  is not a reduction and meets the STOP gate; an unknown write result,
 *  a new IDENTITY and an IOmcu without CRIT_MA drop entries too. */
TEST_CASE(only_a_confirmed_limit_lets_a_trip_past_the_gate)
{
    node_srv_view_t v;
    view(&v);
    v.identity[LINK_ID_PROTOCOL_MINOR] = 49u;
    nsw_lim_t c;
    memset(&c, 0, sizeof c);
    nsw_lim_clear(&c);
    uint16_t regs[RCNODE_SRV_CH];
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        regs[k] = 4000u;
    }
    nsw_lim_read(&c, &v, true, regs);
    uint16_t cur = 0u;
    CHECK(nsw_lim_get(&c, 2u, &cur));
    CHECK_EQ(cur, 4000u);
    nsw_lim_wrote(&c, 2u, 500u, RCNODE_SOR_TAKEN);
    CHECK(nsw_lim_get(&c, 2u, &cur));
    CHECK_EQ(cur, 500u);
    nsw_lim_read(&c, &v, false, regs);   /* the read-back failed */
    bool have = nsw_lim_get(&c, 2u, &cur);
    CHECK(!have);
    CHECK_EQ(cur, 0u);
    CHECK_EQ(nsw_judge_trip(&v, NODE_SRV_PW_STOP, have, cur, 3000u), RCNODE_SOY_STOP);
    /* A write without TAKEN drops its entry alone. */
    nsw_lim_read(&c, &v, true, regs);
    nsw_lim_wrote(&c, 4u, 500u, RCNODE_SOR_NO_ANSWER);
    CHECK(!nsw_lim_get(&c, 4u, &cur));
    CHECK(nsw_lim_get(&c, 3u, &cur));
    nsw_lim_wrote(&c, 3u, 500u, RCNODE_SOR_NACK);
    CHECK(!nsw_lim_get(&c, 3u, &cur));
    /* 0 written and taken is 4000mA. */
    nsw_lim_wrote(&c, 3u, 0u, RCNODE_SOR_TAKEN);
    CHECK(nsw_lim_get(&c, 3u, &cur));
    CHECK_EQ(cur, 4000u);
    /* A value out of range in a read: nothing confirmed. */
    regs[5] = 99u;
    nsw_lim_read(&c, &v, true, regs);
    CHECK_EQ(c.valid, 0u);
    regs[5] = 4000u;
    /* A new IDENTITY (the IOmcu restarted at 4000mA): every entry goes. */
    nsw_lim_read(&c, &v, true, regs);
    nsw_lim_wrote(&c, 1u, 300u, RCNODE_SOR_TAKEN);
    v.id_gen++;
    nsw_lim_follow(&c, &v);
    CHECK(!nsw_lim_get(&c, 1u, &cur));
    CHECK_EQ(c.valid, 0u);
    /* An IOmcu without CRIT_MA keeps none, read or written. */
    nsw_lim_read(&c, &v, true, regs);
    CHECK_EQ(c.valid, 0x01FFu);
    v.identity[LINK_ID_PROTOCOL_MINOR] = 48u;
    nsw_lim_follow(&c, &v);
    CHECK_EQ(c.valid, 0u);
    nsw_lim_read(&c, &v, true, regs);
    CHECK_EQ(c.valid, 0u);
    /* Past port 8: nothing. */
    nsw_lim_wrote(&c, 9u, 500u, RCNODE_SOR_TAKEN);
    CHECK(!nsw_lim_get(&c, 9u, &cur));
}

/** @brief The restore keeps an unanswered channel owed and tries it
 *  again after 500ms, never sooner; TAKEN and the IOmcu's refusal settle
 *  a channel; a channel read as PASS or OFF leaves the debt; nothing
 *  while ARMED; a central's link stops it. */
TEST_CASE(an_unanswered_restore_is_tried_again_until_settled)
{
    node_srv_view_t v;
    view(&v);   /* board 4, SAFE, PASS read, every channel BENCH */
    nsw_back_t b;
    memset(&b, 0, sizeof b);
    nsw_back_arm(&b);
    CHECK_EQ(nsw_back_due(&b, &v, 1000u), 0x01FFu);
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        nsw_back_result(&b, k, k == 3u ? RCNODE_SOR_NO_ANSWER
                               : k == 8u ? RCNODE_SOR_NACK : RCNODE_SOR_TAKEN);
        if (k != 3u) {
            v.pass[LINK_PA_SOURCE(k)] = k == 8u ? LINK_PA_SRC_BENCH : LINK_PA_SRC_PASS;
        }
    }
    CHECK_EQ(b.owed, 0x0008u);   /* S4 timed out: still owed */
    CHECK_EQ(nsw_back_due(&b, &v, 1000u + NSW_BACK_RETRY_MS - 1u), 0u);
    CHECK_EQ(nsw_back_due(&b, &v, 1000u + NSW_BACK_RETRY_MS), 0x0008u);
    nsw_back_result(&b, 3u, RCNODE_SOR_NO_ANSWER);
    /* ARMED meanwhile: nothing, still owed. */
    v.pol.arm = NODE_SRV_ARMED;
    CHECK_EQ(nsw_back_due(&b, &v, 3000u), 0u);
    CHECK_EQ(b.owed, 0x0008u);
    v.pol.arm = NODE_SRV_SAFE;
    /* The unanswered write did land: PASS read settles it. */
    v.pass[LINK_PA_SOURCE(3)] = LINK_PA_SRC_PASS;
    CHECK_EQ(nsw_back_due(&b, &v, 3000u), 0u);
    CHECK_EQ(b.owed, 0u);
    /* A central links: nothing owed; its end owes every channel again. */
    nsw_back_arm(&b);
    nsw_back_stop(&b);
    CHECK_EQ(nsw_back_due(&b, &v, 9000u), 0u);
    v.pass[LINK_PA_SOURCE(5)] = LINK_PA_SRC_BENCH;
    nsw_back_arm(&b);
    CHECK_EQ(nsw_back_due(&b, &v, 9000u), 0x0120u);   /* S6 and S9 read BENCH */
    /* Board 3 settles everything at once. */
    nsw_back_arm(&b);
    v.board = NODE_SRV_IOMCU_BOARD;
    CHECK_EQ(nsw_back_due(&b, &v, 20000u), 0u);
    CHECK_EQ(b.owed, 0u);
}

/** @brief An operation written before a STOP does not go through the gate
 *         an ARM opens after it; what needs no gate goes. */
TEST_CASE(a_stop_closes_the_gate_for_what_waits)
{
    nsw_t w;
    nsw_op_t o;
    nsw_init(&w);
    nsw_stop(NULL, 1u);
    CHECK(nsw_push(&w, RCNODE_OP_SRV_SETMV, 0u, 8400u));
    CHECK(nsw_push(&w, RCNODE_OP_SRV_SOURCE, RCNODE_SSRC_BENCH, 1u));
    nsw_stop(&w, 0u);
    CHECK(nsw_push(&w, RCNODE_OP_SRV_SETMV, 0u, 8400u));
    CHECK(nsw_pop(&w, NODE_SRV_PW_OK, &o));
    CHECK_EQ(o.gate, NODE_SRV_PW_STOP);
    CHECK(nsw_pop(&w, NODE_SRV_PW_NO_IOMCU, &o));
    CHECK_EQ(o.gate, NODE_SRV_PW_STOP);
    /* Written after it: the gate as it stands. */
    CHECK(nsw_pop(&w, NODE_SRV_PW_NO_PANEL, &o));
    CHECK_EQ(o.gate, NODE_SRV_PW_NO_PANEL);
}

/** @brief A place in the queue a STOP marked is a new operation's again. */
TEST_CASE(a_stop_marks_no_operation_written_after_it)
{
    nsw_t w;
    nsw_op_t o;
    nsw_init(&w);
    CHECK(nsw_push(&w, RCNODE_OP_SRV_SETMV, 0u, 8400u));
    nsw_stop(&w, 0u);
    CHECK(nsw_pop(&w, NODE_SRV_PW_OK, &o));
    CHECK_EQ(o.gate, NODE_SRV_PW_STOP);
    CHECK(nsw_push(&w, RCNODE_OP_SRV_SETMV, 0u, 8400u));
    CHECK(nsw_pop(&w, NODE_SRV_PW_OK, &o));
    CHECK_EQ(o.gate, NODE_SRV_PW_OK);
}

TEST_CASE(a_stop_closes_the_gate_for_the_cmd_before_it)
{
    nsw_t w;
    nsw_init(&w);
    CHECK_EQ(nsw_cmd_gate(&w, 1u, NODE_SRV_PW_OK), NODE_SRV_PW_OK);
    nsw_stop(&w, 7u);
    CHECK_EQ(nsw_cmd_gate(&w, 7u, NODE_SRV_PW_OK), NODE_SRV_PW_STOP);
    CHECK_EQ(nsw_cmd_gate(&w, 8u, NODE_SRV_PW_OK), NODE_SRV_PW_OK);
    CHECK_EQ(nsw_cmd_gate(&w, 8u, NODE_SRV_PW_NO_PANEL), NODE_SRV_PW_NO_PANEL);
}

/* THR refused, another operation refused behind it, THR taken, the other one
 * taken: the last word is TAKEN, not the refusal that waited before it. */
TEST_CASE(an_operation_named_directly_ends_the_one_that_waited)
{
    static const uint8_t k_op[] = { RCNODE_OP_SRV_SOURCE, RCNODE_OP_SRV_SETMV };
    for (unsigned i = 0u; i < 2u; ++i) {
        nsw_t w;
        nsw_init(&w);
        nsw_end(&w, RCNODE_OP_SRV_THR, RCNODE_SOR_REFUSED, RCNODE_SOY_THR_FIRST);
        nsw_end(&w, k_op[i], RCNODE_SOR_REFUSED, RCNODE_SOY_HOLD);
        nsw_end(&w, RCNODE_OP_SRV_THR, RCNODE_SOR_TAKEN, 0u);
        nsw_end(&w, k_op[i], RCNODE_SOR_TAKEN, 0u);
        const uint8_t seq = w.op_seq;
        for (unsigned n = 0u; n < 5u; ++n) {
            const rcnode_srv_win_t p = packet(&w);
            CHECK_EQ(p.op, k_op[i]);
            CHECK_EQ(p.op_res, RCNODE_SOR_TAKEN);
            CHECK_EQ(p.op_seq, seq);
        }
        /* With none after it, the one that waited is still named. */
        nsw_end(&w, RCNODE_OP_SRV_THR, RCNODE_SOR_REFUSED, RCNODE_SOY_THR_FIRST);
        nsw_end(&w, k_op[i], RCNODE_SOR_REFUSED, RCNODE_SOY_HOLD);
        nsw_end(&w, RCNODE_OP_SRV_THR, RCNODE_SOR_TAKEN, 0u);
        CHECK_EQ(packet(&w).op, RCNODE_OP_SRV_THR);
        CHECK_EQ(packet(&w).op_res, RCNODE_SOR_REFUSED);
    }
}

int main(void)
{
    RUN(a_lower_set_point_is_taken_without_the_link_and_a_raise_needs_it);
    RUN(a_grant_is_taken_with_every_set_point_or_not_at_all);
    RUN(a_set_point_needs_board_4_at_4_44_and_the_iomcu);
    RUN(source_off_is_never_refused_for_the_link_and_the_rest_wants_safe);
    RUN(a_source_write_changes_only_its_channels);
    RUN(counts_want_the_gate_and_pass);
    RUN(a_cmd_drives_bench_channels_with_a_servo_slot_only);
    RUN(a_cmd_waits_for_both_chan_cfg_pages);
    RUN(a_source_after_an_untaken_one_waits_for_pass);
    RUN(the_window_packet_holds_the_view);
    RUN(a_refused_throttle_stays_named_for_three_packets);
    RUN(a_newer_verdict_on_the_throttle_is_named_at_once);
    RUN(a_refused_throttle_ends_with_its_link);
    RUN(nothing_of_the_iomcu_before_identity_or_while_lost);
    RUN(board_4_before_4_46_sends_the_commanded_pulse_while_armed);
    RUN(the_queue_holds_eight_and_ends_the_ninth);
    RUN(a_cmd_past_150ms_sends_no_further_request);
    RUN(board_4_puts_bench_channels_back_to_pass_through);
    RUN(a_trip_limit_lowers_always_and_raises_through_the_gate);
    RUN(only_a_confirmed_limit_lets_a_trip_past_the_gate);
    RUN(an_unanswered_restore_is_tried_again_until_settled);
    RUN(a_stop_closes_the_gate_for_what_waits);
    RUN(a_stop_marks_no_operation_written_after_it);
    RUN(a_stop_closes_the_gate_for_the_cmd_before_it);
    RUN(an_operation_named_directly_ends_the_one_that_waited);
    return test_summary("node_srv_win");
}
