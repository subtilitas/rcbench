/**
 * @file
 * @brief The servo node's side of protocols/rcnode (firmware/node/main/
 *         node_srv_frame.c): the panel's writes into the `srv` task's posts,
 *         and the view into RCNODE_T_SRV and RCNODE_T_SRV_PW, and the KEEPALIVE
 *         gap.
 *
 * The failures this is about: a KEEPALIVE with STOP posted as one without,
 * a STOP that goes the node task's queue, LANG taken as a servo write, a
 * board 3's rail read from board 4's registers or the other way, and a
 * page from before IDENTITY sent as the IOmcu's, a central's ON posted as
 * an OFF or the other way, SRV_POWER taken by a sink without the post, a
 * rail packet with board 4's STATE on board 3, and a KEEPALIVE gap that
 * reaches back over a link's end.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "link_pages_identity.h"
#include "link_pages_power.h"
#include "link_pages_status.h"
#include "link_pages_supply.h"
#include "link_pw_names.h"
#include "node_srv_frame.h"
#include "node_srv_poll.h"

#include <string.h>

/** What the recorder took. */
static struct {
    int      ka;       /**< KEEPALIVEs */
    int      ka_stop;  /**< of them with STOP */
    int      stop;     /**< STOPs */
    int      arm;      /**< ARMs */
    uint16_t roles;    /**< the last ARM's value */
    uint8_t  addr[6];  /**< the last ARM's central */
    int      safe;     /**< SAFEs */
    int      pwrep;    /**< SRV_PWREPs */
    int      pw_on;    /**< SRV_POWER ONs */
    int      pw_off;   /**< SRV_POWER OFFs */
    uint16_t pw_what;  /**< the last SRV_POWER's target */
    int      chan;     /**< channel operations and KATs */
    uint8_t  chan_op;  /**< the last one's op */
    int      ka_first; /**< KEEPALIVEs that came before the KAT's clock */
} s_rec;

static void rec_ka(bool stop)
{
    s_rec.ka_first += s_rec.chan == 0 ? 1 : 0;
    ++s_rec.ka;
    s_rec.ka_stop += stop ? 1 : 0;
}
static void rec_stop(void) { ++s_rec.stop; }
static void rec_arm(uint16_t roles, const uint8_t addr[6])
{
    ++s_rec.arm;
    s_rec.roles = roles;
    memcpy(s_rec.addr, addr, sizeof s_rec.addr);
}
static void rec_safe(void) { ++s_rec.safe; }
static void rec_pwrep(void) { ++s_rec.pwrep; }
static void rec_power(bool on, uint16_t what)
{
    s_rec.pw_on += on ? 1 : 0;
    s_rec.pw_off += on ? 0 : 1;
    s_rec.pw_what = what;
}

static void rec_chan(const rcnode_ctl_t *c)
{
    ++s_rec.chan;
    s_rec.chan_op = c->op;
}

/** A central's address. */
static const uint8_t k_addr[6] = { 1, 2, 3, 4, 5, 6 };

static const node_srv_sink_t k_rec = { rec_ka, rec_stop, rec_arm, rec_safe,
                                       rec_pwrep, rec_power, rec_chan, NULL, NULL,
                                       NULL, NULL, NULL, NULL, NULL };
/** A sink of the four panel posts only. */
static const node_srv_sink_t k_rec4 = { rec_ka, rec_stop, rec_arm, rec_safe,
                                        NULL, NULL, NULL, NULL, NULL,
                                        NULL, NULL, NULL, NULL, NULL };

/** A write of @p op with its value. */
static rcnode_ctl_t ctl(uint8_t op, uint8_t ka, uint16_t arm)
{
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = op;
    c.ka = ka;
    c.arm = arm;
    return c;
}

TEST_CASE(each_servo_write_goes_to_its_post)
{
    memset(&s_rec, 0, sizeof s_rec);
    rcnode_ctl_t c = ctl(RCNODE_OP_SRV_KA, 0u, 0u);
    CHECK(node_srv_frame_control(&c, k_addr, &k_rec));
    CHECK_EQ(s_rec.ka, 1);
    CHECK_EQ(s_rec.ka_stop, 0);
    c = ctl(RCNODE_OP_SRV_KA, RCNODE_KA_STOP, 0u);
    CHECK(node_srv_frame_control(&c, k_addr, &k_rec));
    CHECK_EQ(s_rec.ka, 2);
    CHECK_EQ(s_rec.ka_stop, 1);
    c = ctl(RCNODE_OP_SRV_STOP, 0u, 0u);
    CHECK(node_srv_frame_control(&c, k_addr, &k_rec));
    CHECK_EQ(s_rec.stop, 1);
    c = ctl(RCNODE_OP_SRV_ARM, 0u, 0xFFFFu);
    CHECK(node_srv_frame_control(&c, k_addr, &k_rec));
    CHECK_EQ(s_rec.arm, 1);
    CHECK_EQ(s_rec.roles, 0xFFFFu);
    CHECK_EQ(memcmp(s_rec.addr, k_addr, 6), 0);
    /* No address: zeros, never a stale one. */
    CHECK(node_srv_frame_control(&c, NULL, &k_rec));
    static const uint8_t zero[6];
    CHECK_EQ(memcmp(s_rec.addr, zero, 6), 0);
    c = ctl(RCNODE_OP_SRV_SAFE, 0u, 0u);
    CHECK(node_srv_frame_control(&c, k_addr, &k_rec));
    CHECK_EQ(s_rec.safe, 1);
}

TEST_CASE(lang_and_null_are_not_servo_writes)
{
    memset(&s_rec, 0, sizeof s_rec);
    rcnode_ctl_t c = ctl(RCNODE_OP_LANG, 0u, 0u);
    CHECK(!node_srv_frame_control(&c, k_addr, &k_rec));
    CHECK(!node_srv_frame_control(NULL, k_addr, &k_rec));
    c = ctl(RCNODE_OP_SRV_STOP, 0u, 0u);
    CHECK(!node_srv_frame_control(&c, k_addr, NULL));
    CHECK_EQ(s_rec.stop + s_rec.ka + s_rec.arm + s_rec.safe, 0);
}

/** A view of a linked, beating node whose IOmcu is board @p board. */
static void view(node_srv_view_t *v, uint16_t board)
{
    memset(v, 0, sizeof *v);
    v->pol.panel = NODE_SRV_LINKED;
    v->pol.arm = NODE_SRV_ARMED;
    v->beat = true;
    v->linked = true;
    v->board = board;
    v->identity[LINK_ID_PROTOCOL_MINOR] = 47u;
    v->status[LINK_ST_FAULTS] = 0x0004u;
    v->power[LINK_PW_RAIL] = 1u;
    v->power[LINK_PW_FITTED] = 0x01FFu;
    v->power[LINK_PW_PORT_ON] = 0x0003u;
    v->power[LINK_PW_TRIPPED] = 0u;
    v->power[LINK_PW_RAIL_V_MV] = 6000u;
    v->power[LINK_PW_VIN_MV] = 15000u;
    v->supply[LINK_SP_V_MV] = 7400u;
    v->supply[LINK_SP_VIN_MV] = 20000u;
}

TEST_CASE(board_4_reads_its_rail_from_power_and_board_3_from_supply)
{
    node_srv_view_t v;
    rcnode_srv_t f;
    memset(&f, 0, sizeof f);
    f.hdr.seq = 9u;
    view(&v, 4u);
    node_srv_frame_fill(&v, NODE_SRV_EV_ARMED, &f);
    CHECK_EQ(f.hdr.seq, 9u);    /* the caller's header stays */
    CHECK_EQ(f.panel, RCNODE_SRV_LINKED);
    CHECK_EQ(f.arm, RCNODE_SRV_ARMED);
    CHECK_EQ(f.flags, RCNODE_SF_BEAT | RCNODE_SF_IOMCU | RCNODE_SF_RAIL);
    CHECK_EQ(f.board, 4u);
    CHECK_EQ(f.minor, 47u);
    CHECK_EQ(f.faults, 0x0004u);
    CHECK_EQ(f.fitted, 0x01FFu);
    CHECK_EQ(f.port_on, 0x0003u);
    CHECK_EQ(f.rail_mv, 6000u);
    CHECK_EQ(f.vin_mv, 15000u);
    CHECK_EQ(f.events, RCNODE_SEV_ARMED);

    view(&v, 3u);
    node_srv_frame_fill(&v, 0u, &f);
    CHECK_EQ(f.board, 3u);
    CHECK_EQ(f.rail_mv, 7400u);
    CHECK_EQ(f.vin_mv, 20000u);
}

/* The PD mini's state on the wire: set only for board 3 with its SUPPLY page
 * read and the module answering that it is off.  Every page but that reads 0
 * for a module that never answered. */
TEST_CASE(board_3_says_its_pd_mini_is_off_only_as_read)
{
    enum { ROW = 1u << NODE_SRV_ROW_SUPPLY };
    static const struct {
        uint16_t board, en, out, flags; uint32_t read, absent; bool lost, want;
    } k[] = {
        { 3u, 1u, 0u, LINK_SP_ONLINE, ROW, 0u, false, true },  /* answered off */
        { 3u, 0u, 0u, 0u, ROW, 0u, false, true },              /* none enabled */
        { 3u, 1u, 0u, 0u, ROW, 0u, false, false },             /* never answered */
        { 3u, 1u, 1u, LINK_SP_ONLINE | LINK_SP_ON | LINK_SP_LIVE, ROW, 0u, false, false },
        { 3u, 1u, 1u, LINK_SP_ONLINE, ROW, 0u, false, false }, /* asked on */
        { 3u, 1u, 0u, LINK_SP_ONLINE | LINK_SP_LIVE, ROW, 0u, false, false },
        { 3u, 0u, 0u, LINK_SP_LIVE, ROW, 0u, false, false },
        { 3u, 1u, 0u, LINK_SP_ONLINE | LINK_SP_PORT, ROW, 0u, false, false },
        { 3u, 0u, 0u, LINK_SP_WIRE_WAIT, ROW, 0u, false, false },
        { 3u, 0u, 0u, 0u, 0u, 0u, false, false },              /* not read */
        { 3u, 0u, 0u, 0u, ROW, ROW, false, false },            /* no such page */
        { 3u, 1u, 0u, LINK_SP_ONLINE, ROW, 0u, true, false },  /* IOmcu lost: old */
        { 4u, 1u, 0u, LINK_SP_ONLINE, ROW, 0u, false, false }, /* no PD mini */
    };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        node_srv_view_t v;
        rcnode_srv_t f;
        rcnode_pkt_t p;
        uint8_t b[RCNODE_SRV_LEN];
        view(&v, k[i].board);
        v.read_rows = k[i].read;
        v.absent_rows = k[i].absent;
        v.pol.iomcu_lost = k[i].lost;
        v.supply[LINK_SP_ENABLE] = k[i].en;
        v.supply[LINK_SP_OUTPUT] = k[i].out;
        v.supply[LINK_SP_FLAGS] = k[i].flags;
        memset(&f, 0, sizeof f);
        node_srv_frame_fill(&v, 0u, &f);
        CHECK_EQ(f.sup_off, k[i].want);
        CHECK_EQ(rcnode_enc_srv(&f, b, sizeof b), RCNODE_SRV_LEN);
        CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
        CHECK_EQ(p.u.srv.sup_off, k[i].want);
        CHECK_EQ(p.u.srv.port_on, 0x0003u);
        v.linked = false;                       /* its IDENTITY not taken */
        node_srv_frame_fill(&v, 0u, &f);
        CHECK(!f.sup_off);
    }
    CHECK(!node_srv_sup_off(NULL));
}

/* Both boards, in order of time: no page read, one of the two, both, the
 * IOmcu lost, back with its IDENTITY alone, and both read again. */
TEST_CASE(the_frame_says_when_status_or_power_is_unread)
{
    enum { ST = 1u << NODE_SRV_ROW_STATUS, PW = 1u << NODE_SRV_ROW_POWER };
    static const struct {
        uint32_t read, absent; bool linked, lost, want;
    } k[] = {
        { 0u, 0u, true, false, true },
        { ST, 0u, true, false, true },
        { PW, 0u, true, false, true },
        { ST | PW, 0u, true, false, false },
        { ST | PW, 0u, true, true, true },
        { ST | PW, 0u, false, true, true },
        { 0u, 0u, true, false, true },
        { ST | PW, 0u, true, false, false },
        { ST | PW, PW, true, false, true },     /* refused: BAD_PAGE */
        { ST | PW, ST, true, false, true },
    };
    for (uint16_t board = 3u; board <= 4u; ++board) {
        for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
            node_srv_view_t v;
            rcnode_srv_t f;
            rcnode_pkt_t p;
            uint8_t b[RCNODE_SRV_LEN];
            view(&v, board);
            v.read_rows = k[i].read;
            v.absent_rows = k[i].absent;
            v.linked = k[i].linked;
            v.pol.iomcu_lost = k[i].lost;
            memset(&f, 0, sizeof f);
            node_srv_frame_fill(&v, 0u, &f);
            CHECK_EQ(rcnode_enc_srv(&f, b, sizeof b), RCNODE_SRV_LEN);
            CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
            CHECK_EQ(p.u.srv.unread, k[i].want);
            CHECK_EQ(p.u.srv.port_on, k[i].linked ? 0x0003u : 0u);
        }
    }
    CHECK(node_srv_unread(NULL));
}

TEST_CASE(the_frame_carries_the_policys_arm_why)
{
    node_srv_view_t v;
    rcnode_srv_t f;
    uint8_t b[RCNODE_SRV_LEN];
    view(&v, 4u);
    for (uint8_t w = 0u; w <= RCNODE_ARMWHY_MAX; ++w) {
        v.pol.arm_why = w;
        memset(&f, 0, sizeof f);
        node_srv_frame_fill(&v, NODE_SRV_EV_ARM_FAILED, &f);
        CHECK_EQ(f.arm_why, w);
        CHECK_EQ(rcnode_enc_srv(&f, b, sizeof b), RCNODE_SRV_LEN);
        CHECK_EQ(b[25], w);
    }
    node_srv_frame_fill(NULL, 0u, &f);
    CHECK_EQ(f.arm_why, 0u);
}

TEST_CASE(the_offs_pressed_here_ride_in_bits_14_and_15)
{
    node_srv_view_t v;
    rcnode_srv_t f;
    uint8_t b[RCNODE_SRV_LEN];
    rcnode_pkt_t p;
    view(&v, 4u);
    memset(&f, 0, sizeof f);
    node_srv_frame_fill(&v, 0u, &f);
    const uint16_t rest = f.flags;
    CHECK_EQ(rest & RCNODE_SF_OFFS_MASK, 0u);
    for (unsigned n = 0u; n <= 0xFFu; ++n) {
        v.offs_here = (uint8_t)n;
        node_srv_frame_fill(&v, 0u, &f);
        CHECK_EQ(f.flags, rest | ((n & 3u) << 14));
        node_srv_frame_bond(&f, true, true, true);    /* leaves the count */
        CHECK_EQ(rcnode_enc_srv(&f, b, sizeof b), RCNODE_SRV_LEN);
        CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
        CHECK_EQ(p.u.srv.flags >> 14, n & 3u);
    }
    /* The count says nothing of the IOmcu: it goes without its IDENTITY. */
    v.linked = false;
    node_srv_frame_fill(&v, 0u, &f);
    CHECK_EQ(f.flags & RCNODE_SF_OFFS_MASK, RCNODE_SF_OFFS_MASK);
}

TEST_CASE(nothing_of_the_iomcu_before_its_identity)
{
    node_srv_view_t v;
    view(&v, 4u);
    v.linked = false;
    v.pol.iomcu_lost = true;
    v.pol.ka_stop = true;
    v.pol.panel = NODE_SRV_STOPPED;
    v.pol.arm = NODE_SRV_SAFE;
    v.beat = false;
    v.pw_rail_busy = true;
    rcnode_srv_t f;
    memset(&f, 0, sizeof f);
    node_srv_frame_fill(&v, NODE_SRV_EV_STOP | NODE_SRV_EV_IOMCU_LOST, &f);
    CHECK_EQ(f.panel, RCNODE_SRV_STOPPED);
    CHECK_EQ(f.arm, RCNODE_SRV_SAFE);
    CHECK_EQ(f.flags, RCNODE_SF_IOMCU_LOST | RCNODE_SF_KA_STOP
                      | RCNODE_SF_RAIL_BUSY);
    CHECK_EQ(f.board, 0u);
    CHECK_EQ(f.minor, 0u);
    CHECK_EQ(f.faults, 0u);
    CHECK_EQ(f.fitted, 0u);
    CHECK_EQ(f.port_on, 0u);
    CHECK_EQ(f.rail_mv, 0u);
    CHECK_EQ(f.vin_mv, 0u);
    CHECK_EQ(f.events, RCNODE_SEV_STOP | RCNODE_SEV_IOMCU_LOST);
    uint8_t b[RCNODE_SRV_LEN];
    CHECK_EQ(rcnode_enc_srv(&f, b, sizeof b), RCNODE_SRV_LEN);
}

TEST_CASE(every_policy_state_encodes)
{
    node_srv_view_t v;
    rcnode_srv_t f;
    uint8_t b[RCNODE_SRV_LEN];
    for (int p = NODE_SRV_STANDALONE; p <= NODE_SRV_STOPPED; ++p) {
        for (int a = NODE_SRV_SAFE; a <= NODE_SRV_ARMED; ++a) {
            view(&v, 3u);
            v.pol.panel = (node_srv_panel_t)p;
            v.pol.arm = (node_srv_arm_t)a;
            memset(&f, 0, sizeof f);
            node_srv_frame_fill(&v, 0u, &f);
            CHECK_EQ(rcnode_enc_srv(&f, b, sizeof b), RCNODE_SRV_LEN);
            CHECK_EQ(f.panel, (uint8_t)p);
            CHECK_EQ(f.arm, (uint8_t)a);
        }
    }
    node_srv_frame_fill(NULL, 0x3Fu, &f);
    CHECK_EQ(f.panel, 0u);
    CHECK_EQ(f.events, 0u);
    node_srv_frame_fill(&v, 0u, NULL);
}

TEST_CASE(an_open_card_reads_arm_ask_and_acceptance_is_a_flag)
{
    node_srv_view_t v;
    view(&v, 4u);
    v.pol.arm = NODE_SRV_SAFE;
    v.pol.accepted = false;
    v.ask.open = true;
    rcnode_srv_t f;
    memset(&f, 0, sizeof f);
    node_srv_frame_fill(&v, RCNODE_SEV_ASK_END, &f);
    CHECK_EQ(f.arm, RCNODE_SRV_ARM_ASK);
    CHECK_EQ(f.flags & RCNODE_SF_ACCEPTED, 0u);
    CHECK_EQ(f.events, RCNODE_SEV_ASK_END);
    /* A switch to ARMED under way reads as itself, the card aside. */
    v.pol.arm = NODE_SRV_ARM_WAIT;
    v.pol.accepted = true;
    node_srv_frame_fill(&v, 0u, &f);
    CHECK_EQ(f.arm, RCNODE_SRV_ARM_WAIT);
    CHECK(f.flags & RCNODE_SF_ACCEPTED);
}

/** The ACCEPT posts. */
static int     s_acc;
static uint8_t s_acc_addr[6];
static void rec_accept(const uint8_t addr[6])
{
    ++s_acc;
    memcpy(s_acc_addr, addr, sizeof s_acc_addr);
}

TEST_CASE(accept_posts_its_card_and_the_open_card_reads_safe_with_a_flag)
{
    node_srv_sink_t k = k_rec;
    k.accept = rec_accept;
    rcnode_ctl_t c = ctl(RCNODE_OP_SRV_ACCEPT, 0u, 0u);
    s_acc = 0;
    CHECK(node_srv_frame_control(&c, k_addr, &k));
    CHECK_EQ(s_acc, 1);
    CHECK_EQ(memcmp(s_acc_addr, k_addr, 6), 0);
    memset(&s_rec, 0, sizeof s_rec);
    CHECK(node_srv_frame_control(&c, NULL, &k));
    CHECK_EQ(s_acc, 2);
    CHECK_EQ(s_rec.arm, 0);
    /* A sink without it takes no ACCEPT. */
    CHECK(!node_srv_frame_control(&c, k_addr, &k_rec));
    node_srv_view_t v;
    view(&v, 4u);
    v.pol.arm = NODE_SRV_SAFE;
    v.ask.open = true;
    v.ask.accept = true;
    rcnode_srv_t f;
    memset(&f, 0, sizeof f);
    node_srv_frame_fill(&v, 0u, &f);
    CHECK_EQ(f.arm, RCNODE_SRV_SAFE);
    CHECK(f.flags & RCNODE_SF_ACCEPT_ASK);
    v.ask.accept = false;
    node_srv_frame_fill(&v, 0u, &f);
    CHECK_EQ(f.arm, RCNODE_SRV_ARM_ASK);
    CHECK_EQ(f.flags & RCNODE_SF_ACCEPT_ASK, 0u);
}

/* RUN: begin with its roles and the central, end with 0; a sink without
 * it takes none, and a RUN card reads ARM ASK as the ARM card does. */
static int s_run_begin, s_run_end;
static uint16_t s_run_roles;
static uint8_t s_run_addr[6];
static int s_run_go;
static void rec_run(const rcnode_ctl_t *c, const uint8_t addr[6])
{
    s_run_go += c->op == RCNODE_OP_SRV_GRANT ? 1 : 0;
    s_run_begin += c->run_on != 0u ? 1 : 0;
    s_run_end += c->op == RCNODE_OP_SRV_RUN && c->run_on == 0u ? 1 : 0;
    s_run_roles = c->arm;
    memcpy(s_run_addr, addr, sizeof s_run_addr);
}

TEST_CASE(run_posts_its_begin_and_end_with_the_central)
{
    node_srv_sink_t k = k_rec;
    k.run = rec_run;
    rcnode_ctl_t c = ctl(RCNODE_OP_SRV_RUN, 0u, 0x0002u);
    c.run_on = 1u;
    memset(&s_rec, 0, sizeof s_rec);
    CHECK(node_srv_frame_control(&c, k_addr, &k));
    CHECK_EQ(s_run_begin, 1);
    CHECK_EQ(s_run_roles, 0x0002u);
    CHECK_EQ(memcmp(s_run_addr, k_addr, 6), 0);
    CHECK_EQ(s_rec.arm, 0);
    c.run_on = 0u;
    c.arm = 0u;
    CHECK(node_srv_frame_control(&c, NULL, &k));
    CHECK_EQ(s_run_end, 1);
    const rcnode_ctl_t go = ctl(RCNODE_OP_SRV_GRANT, 0u, 0x0002u);
    CHECK(node_srv_frame_control(&go, k_addr, &k));
    CHECK_EQ(s_run_go, 1);
    CHECK_EQ(memcmp(s_run_addr, k_addr, 6), 0);
    CHECK(!node_srv_frame_control(&go, k_addr, &k_rec));
    CHECK(!node_srv_frame_control(&c, k_addr, &k_rec));
    node_srv_view_t v;
    view(&v, 4u);
    v.pol.arm = NODE_SRV_SAFE;
    v.ask.open = true;
    v.ask.run = true;
    rcnode_srv_t f;
    memset(&f, 0, sizeof f);
    node_srv_frame_fill(&v, 0u, &f);
    CHECK_EQ(f.arm, RCNODE_SRV_ARM_ASK);
}

static char s_who[RCNODE_UNAME_MAX + 1u];
static void rec_who(const char *name)
{
    (void)snprintf(s_who, sizeof s_who, "%s", name);
}

/* The bond is asked for each write whose post depends on it: a grant, a run or
 * an ACCEPT taken as one without a bond opens the card. */
TEST_CASE(every_write_with_a_card_carries_its_bond)
{
    CHECK(node_srv_frame_wants_bond(RCNODE_OP_SRV_ARM));
    CHECK(node_srv_frame_wants_bond(RCNODE_OP_SRV_ACCEPT));
    CHECK(node_srv_frame_wants_bond(RCNODE_OP_SRV_RUN));
    CHECK(node_srv_frame_wants_bond(RCNODE_OP_SRV_GRANT));
    CHECK(!node_srv_frame_wants_bond(RCNODE_OP_SRV_STOP));
}

TEST_CASE(the_panels_name_is_posted)
{
    node_srv_sink_t k = k_rec;
    rcnode_ctl_t c = ctl(RCNODE_OP_SRV_WHO, 0u, 0u);
    memcpy(c.name, "rcbench-1A2B", 13u);
    CHECK(!node_srv_frame_control(&c, k_addr, &k));
    k.who = rec_who;
    CHECK(node_srv_frame_control(&c, k_addr, &k));
    CHECK_STR_EQ(s_who, "rcbench-1A2B");
}

TEST_CASE(arm_and_accept_carry_the_centrals_address_and_nothing_else_does)
{
    CHECK(node_srv_frame_wants_addr(RCNODE_OP_SRV_ARM));
    CHECK(node_srv_frame_wants_addr(RCNODE_OP_SRV_ACCEPT));
    CHECK(node_srv_frame_wants_addr(RCNODE_OP_SRV_RUN));
    CHECK(node_srv_frame_wants_addr(RCNODE_OP_SRV_GRANT));
    for (unsigned op = 0u; op < 256u; ++op) {
        if (op != RCNODE_OP_SRV_ARM && op != RCNODE_OP_SRV_ACCEPT
            && op != RCNODE_OP_SRV_RUN && op != RCNODE_OP_SRV_GRANT) {
            CHECK(!node_srv_frame_wants_addr((uint8_t)op));
        }
    }
}

TEST_CASE(srv_power_posts_on_and_off_with_its_target_and_pwrep_its_flag)
{
    memset(&s_rec, 0, sizeof s_rec);
    rcnode_ctl_t c = ctl(RCNODE_OP_SRV_POWER, 0u, 0u);
    c.pw_on = 1u;
    c.pw_what = RCNODE_SPT_RAIL;
    CHECK(node_srv_frame_control(&c, k_addr, &k_rec));
    CHECK_EQ(s_rec.pw_on, 1);
    CHECK_EQ(s_rec.pw_off, 0);
    CHECK_EQ(s_rec.pw_what, NODE_SRV_PW_RAIL);
    c.pw_on = 0u;
    c.pw_what = 0x0100u;            /* S9 */
    CHECK(node_srv_frame_control(&c, k_addr, &k_rec));
    CHECK_EQ(s_rec.pw_on, 1);
    CHECK_EQ(s_rec.pw_off, 1);
    CHECK_EQ(s_rec.pw_what, 0x0100u);
    c = ctl(RCNODE_OP_SRV_PWREP, 0u, 0u);
    CHECK(node_srv_frame_control(&c, k_addr, &k_rec));
    CHECK_EQ(s_rec.pwrep, 1);
    CHECK_EQ(s_rec.ka + s_rec.stop + s_rec.arm + s_rec.safe, 0);
}

TEST_CASE(a_sink_without_the_rail_posts_takes_neither_rail_write)
{
    memset(&s_rec, 0, sizeof s_rec);
    rcnode_ctl_t c = ctl(RCNODE_OP_SRV_POWER, 0u, 0u);
    c.pw_on = 1u;
    c.pw_what = RCNODE_SPT_RAIL;
    CHECK(!node_srv_frame_control(&c, k_addr, &k_rec4));
    c = ctl(RCNODE_OP_SRV_PWREP, 0u, 0u);
    CHECK(!node_srv_frame_control(&c, k_addr, &k_rec4));
    CHECK_EQ(s_rec.pw_on + s_rec.pw_off + s_rec.pwrep, 0);
}

TEST_CASE(the_rail_packet_reads_board_4s_controller_and_board_3s_supply)
{
    node_srv_view_t v;
    rcnode_srv_pw_t r;
    memset(&r, 0, sizeof r);
    r.hdr.seq = 7u;
    view(&v, 4u);
    v.power[LINK_PW_PORT_WANT] = 0x0007u;
    v.power[LINK_PW_BEC] = 0x0010u;
    v.power[LINK_PW_RAIL_MV] = 6000u;
    v.power[LINK_PW_STATE] = LINK_PW_STATE_RUN;
    v.power[LINK_PW_REASON] = LINK_PW_REASON_PORT_MISSING;
    v.power[LINK_PW_CHECK] = 0x0BFFu;
    v.supply[LINK_SP_SET_MV] = 7400u;
    v.identity[LINK_ID_PROTOCOL_MINOR] = LINK_MINOR_RSN9_RAIL;
    v.pw_seq = 3u;
    v.pw_result = NODE_SRV_PWR_NACK;
    v.pw_why = NODE_SRV_PW_OK;
    v.pw_nack = 5u;
    v.pw_what = NODE_SRV_PW_RAIL;
    node_srv_frame_fill_pw(&v, 61u, &r);
    CHECK_EQ(r.hdr.seq, 7u);    /* the caller's header stays */
    CHECK_EQ(r.seq_end, 3u);
    CHECK_EQ(r.result, RCNODE_SPW_NACK);
    CHECK_EQ(r.nack, 5u);
    CHECK_EQ(r.what, RCNODE_SPT_RAIL);
    CHECK_EQ(r.want, 0x0007u);
    CHECK_EQ(r.bec, 0x0010u);
    CHECK_EQ(r.set_mv, 6000u);
    CHECK_EQ(r.state, LINK_PW_STATE_RUN);
    CHECK_EQ(r.reason, LINK_PW_REASON_PORT_MISSING);
    CHECK_EQ(r.check, 0x0BFFu);
    CHECK_EQ(r.ka_gap_ms, 61u);
    /* Board 3: SUPPLY's set point, no controller. */
    view(&v, 3u);
    v.power[LINK_PW_STATE] = LINK_PW_STATE_RUN;
    v.supply[LINK_SP_SET_MV] = 7400u;
    node_srv_frame_fill_pw(&v, 0u, &r);
    CHECK_EQ(r.set_mv, 7400u);
    CHECK_EQ(r.state, RCNODE_SPS_NONE);
    CHECK_EQ(r.reason, 0u);
    CHECK_EQ(r.check, 0u);
    /* A NACK code goes only with a NACK. */
    v.pw_result = NODE_SRV_PWR_REFUSED;
    v.pw_why = NODE_SRV_PW_NO_PANEL;
    v.pw_nack = 5u;
    node_srv_frame_fill_pw(&v, 0u, &r);
    CHECK_EQ(r.nack, 0u);
    CHECK_EQ(r.why, RCNODE_SPY_NO_PANEL);
    uint8_t b[RCNODE_SRV_PW_LEN];
    CHECK_EQ(rcnode_enc_srv_pw(&r, b, sizeof b), RCNODE_SRV_PW_LEN);
}

TEST_CASE(the_rail_packet_holds_nothing_of_the_iomcu_before_its_identity)
{
    node_srv_view_t v;
    view(&v, 4u);
    v.linked = false;
    v.power[LINK_PW_PORT_WANT] = 0x0007u;
    v.power[LINK_PW_STATE] = LINK_PW_STATE_RUN;
    v.pw_seq = 1u;
    v.pw_result = NODE_SRV_PWR_REFUSED;
    v.pw_why = NODE_SRV_PW_NO_IOMCU;
    rcnode_srv_pw_t r;
    memset(&r, 0, sizeof r);
    node_srv_frame_fill_pw(&v, 0u, &r);
    CHECK_EQ(r.want, 0u);
    CHECK_EQ(r.state, RCNODE_SPS_NONE);
    CHECK_EQ(r.set_mv, 0u);
    CHECK_EQ(r.why, RCNODE_SPY_NO_IOMCU);   /* the node's own end stays */
    /* A STATE past FAULT is no state. */
    v.linked = true;
    v.power[LINK_PW_STATE] = 11u;
    node_srv_frame_fill_pw(&v, 0u, &r);
    CHECK_EQ(r.state, RCNODE_SPS_NONE);
    node_srv_frame_fill_pw(NULL, 9u, &r);
    CHECK_EQ(r.state, RCNODE_SPS_NONE);
    CHECK_EQ(r.ka_gap_ms, 0u);
    node_srv_frame_fill_pw(&v, 0u, NULL);
}

TEST_CASE(the_ka_gap_is_the_longest_of_the_last_full_second)
{
    node_srv_ka_gap_t g;
    memset(&g, 0, sizeof g);
    node_srv_ka_gap_step(&g, 1000u);
    node_srv_ka_gap_take(&g, 1000u);
    node_srv_ka_gap_take(&g, 1050u);
    node_srv_ka_gap_take(&g, 1170u);   /* 120ms */
    node_srv_ka_gap_take(&g, 1220u);
    node_srv_ka_gap_step(&g, 1999u);
    CHECK_EQ(g.shown, 0u);            /* the second is not full */
    node_srv_ka_gap_step(&g, 2000u);
    CHECK_EQ(g.shown, 120u);
    node_srv_ka_gap_take(&g, 2050u);   /* 830ms after 1220 */
    node_srv_ka_gap_step(&g, 3000u);
    CHECK_EQ(g.shown, 830u);
    /* A link's end: the next KEEPALIVE starts afresh. */
    node_srv_ka_gap_reset(&g);
    CHECK_EQ(g.shown, 0u);
    node_srv_ka_gap_take(&g, 9000u);
    node_srv_ka_gap_take(&g, 9050u);
    node_srv_ka_gap_step(&g, 9100u);
    CHECK_EQ(g.shown, 50u);
    /* Saturated at 65535ms. */
    node_srv_ka_gap_take(&g, 9100u + 70000u);
    node_srv_ka_gap_step(&g, 9100u + 70000u);
    CHECK_EQ(g.shown, 65535u);
    node_srv_ka_gap_take(NULL, 0u);
    node_srv_ka_gap_step(NULL, 0u);
    node_srv_ka_gap_reset(NULL);
}

TEST_CASE(board_4_before_4_44_has_no_controller_registers)
{
    node_srv_view_t v;
    rcnode_srv_pw_t r;
    memset(&r, 0, sizeof r);
    view(&v, 4u);
    /* 4.43: POWER read as 6 registers; whatever 6 to 12 hold is no
     * reading, and STATE 0 must not read as OFF. */
    v.identity[LINK_ID_PROTOCOL_MINOR] = LINK_MINOR_RSN9_RAIL - 1u;
    v.power[LINK_PW_PORT_WANT] = 0x0003u;
    v.power[LINK_PW_RAIL_MV] = 6000u;
    v.power[LINK_PW_STATE] = LINK_PW_STATE_OFF;
    v.power[LINK_PW_REASON] = 4u;
    v.power[LINK_PW_CHECK] = 0x0BFFu;
    node_srv_frame_fill_pw(&v, 0u, &r);
    CHECK_EQ(r.state, RCNODE_SPS_NONE);
    CHECK_EQ(r.set_mv, 0u);
    CHECK_EQ(r.reason, 0u);
    CHECK_EQ(r.check, 0u);
    CHECK_EQ(r.want, 0x0003u);   /* registers 0 to 5 stand */
    /* 4.44: the controller's own values. */
    v.identity[LINK_ID_PROTOCOL_MINOR] = LINK_MINOR_RSN9_RAIL;
    node_srv_frame_fill_pw(&v, 0u, &r);
    CHECK_EQ(r.state, LINK_PW_STATE_OFF);
    CHECK_EQ(r.set_mv, 6000u);
    CHECK_EQ(r.reason, 4u);
    CHECK_EQ(r.check, 0x0BFFu);
}

TEST_CASE(kat_posts_its_clock_before_its_keepalive_and_channel_ops_post_once)
{
    memset(&s_rec, 0, sizeof s_rec);
    rcnode_ctl_t c = ctl(RCNODE_OP_SRV_KAT, RCNODE_KA_STOP, 0u);
    c.ka_ms = 0x1234u;
    CHECK(node_srv_frame_control(&c, k_addr, &k_rec));
    CHECK_EQ(s_rec.chan, 1);
    CHECK_EQ(s_rec.ka, 1);
    CHECK_EQ(s_rec.ka_stop, 1);
    CHECK_EQ(s_rec.ka_first, 0);   /* the echo is in place before the KEEPALIVE */
    static const uint8_t k_ops[5] = { RCNODE_OP_SRV_WINREP, RCNODE_OP_SRV_SETMV,
                                      RCNODE_OP_SRV_SOURCE, RCNODE_OP_SRV_PEAKS,
                                      RCNODE_OP_SRV_CMD };
    for (unsigned i = 0; i < 5u; ++i) {
        const rcnode_ctl_t o = ctl(k_ops[i], 0u, 0u);
        CHECK(node_srv_frame_control(&o, k_addr, &k_rec));
        CHECK_EQ(s_rec.chan_op, k_ops[i]);
    }
    CHECK_EQ(s_rec.chan, 6);
    CHECK_EQ(s_rec.ka, 1);
    /* A sink without them takes none: the node task's way, refused there. */
    CHECK(!node_srv_frame_control(&c, k_addr, &k_rec4));
    for (unsigned i = 0; i < 5u; ++i) {
        const rcnode_ctl_t o = ctl(k_ops[i], 0u, 0u);
        CHECK(!node_srv_frame_control(&o, k_addr, &k_rec4));
    }
    CHECK_EQ(s_rec.ka, 1);
}

TEST_CASE(a_central_s_on_needs_the_card)
{
    CHECK_EQ(node_srv_ble_on_why(NODE_SRV_PW_OK, false), NODE_SRV_PW_NO_PANEL);
    CHECK_EQ(node_srv_ble_on_why(NODE_SRV_PW_OK, true), NODE_SRV_PW_OK);
    CHECK_EQ(node_srv_ble_on_why(NODE_SRV_PW_STOP, true), NODE_SRV_PW_STOP);
    CHECK_EQ(node_srv_ble_on_why(NODE_SRV_PW_OFF_OWED, false), NODE_SRV_PW_OFF_OWED);
}

/* The bond flags name the link the frame goes on: each of the four
 * states encodes and decodes; the other flags stay as filled. */
TEST_CASE(the_frame_names_the_links_bond_and_app_mode)
{
    static node_srv_view_t v;
    memset(&v, 0, sizeof v);
    v.beat = true;
    v.pol.thr_aged = true;
    for (int b = 0; b < 2; ++b) {
        for (int a = 0; a < 2; ++a) {
            rcnode_srv_t f;
            memset(&f, 0, sizeof f);
            node_srv_frame_fill(&v, 0u, &f);
            node_srv_frame_bond(&f, b != 0, a != 0, true);
            uint8_t buf[RCNODE_SRV_LEN];
            f.hdr.type = RCNODE_T_SRV;
            CHECK_EQ(rcnode_enc_srv(&f, buf, sizeof buf), (size_t)RCNODE_SRV_LEN);
            rcnode_pkt_t p;
            CHECK_EQ(rcnode_decode(buf, sizeof buf, &p), RCNODE_OK);
            const rcnode_srv_t d = p.u.srv;
            CHECK_EQ((d.flags & RCNODE_SF_BONDED) != 0u, b != 0);
            CHECK_EQ((d.flags & RCNODE_SF_APP_MODE) != 0u, a != 0);
            CHECK_EQ((d.flags & RCNODE_SF_RUN_FREE) != 0u, a != 0 && b != 0);
            node_srv_frame_bond(&f, true, true, false);
            CHECK_EQ(f.flags & RCNODE_SF_RUN_FREE, 0u);
            CHECK_EQ(d.flags & (RCNODE_SF_BEAT | RCNODE_SF_THR_AGED),
                     RCNODE_SF_BEAT | RCNODE_SF_THR_AGED);
            /* Cleared again on a link that is not bonded. */
            node_srv_frame_bond(&f, false, false, true);
            CHECK_EQ(f.flags & (RCNODE_SF_BONDED | RCNODE_SF_APP_MODE
                                | RCNODE_SF_RUN_FREE), 0u);
        }
    }
    /* The bits are free of every other flag. */
    CHECK_EQ((RCNODE_SF_BONDED | RCNODE_SF_APP_MODE) & 0x01FFu, 0u);
    node_srv_frame_bond(NULL, true, true, true);
}

/** @brief A view whose IOmcu is taken and whose STATUS is read. */
static void hb_view(node_srv_view_t *v)
{
    memset(v, 0, sizeof *v);
    v->linked = true;
    v->board = NODE_SRV_IOMCU_BOARD_RSN9;
    v->read_rows = 1u << NODE_SRV_ROW_STATUS;
}

/** @brief The view's frame, through the wire and back. */
static rcnode_srv_t hb_wire(const node_srv_view_t *v)
{
    rcnode_srv_t f;
    memset(&f, 0, sizeof f);
    node_srv_frame_fill(v, 0u, &f);
    uint8_t buf[RCNODE_SRV_LEN];
    f.hdr.type = RCNODE_T_SRV;
    CHECK_EQ(rcnode_enc_srv(&f, buf, sizeof buf), (size_t)RCNODE_SRV_LEN);
    rcnode_pkt_t p;
    CHECK_EQ(rcnode_decode(buf, sizeof buf, &p), RCNODE_OK);
    return p.u.srv;
}

/* STATUS unread: unknown, both flags clear; read with the heartbeat fault
 * clear: SEEN, both set; the fault set: NOT SEEN, KNOWN alone; the IOmcu
 * lost, no IDENTITY, or the row absent: unknown again. */
TEST_CASE(the_frame_says_whether_the_iomcu_sees_the_heartbeat)
{
    static node_srv_view_t v;
    hb_view(&v);
    v.read_rows = 0u;
    CHECK_EQ(node_srv_hb_seen(&v), NODE_SRV_HB_UNKNOWN);
    CHECK_EQ(hb_wire(&v).flags & (RCNODE_SF_HB_KNOWN | RCNODE_SF_HB_SEEN), 0u);

    hb_view(&v);
    CHECK_EQ(node_srv_hb_seen(&v), NODE_SRV_HB_SEEN);
    CHECK_EQ(hb_wire(&v).flags & (RCNODE_SF_HB_KNOWN | RCNODE_SF_HB_SEEN),
             RCNODE_SF_HB_KNOWN | RCNODE_SF_HB_SEEN);

    v.status[LINK_ST_FAULTS] = (uint16_t)LINK_FAULT_HEARTBEAT;
    CHECK_EQ(node_srv_hb_seen(&v), NODE_SRV_HB_NOT_SEEN);
    const rcnode_srv_t f = hb_wire(&v);
    CHECK_EQ(f.flags & (RCNODE_SF_HB_KNOWN | RCNODE_SF_HB_SEEN), RCNODE_SF_HB_KNOWN);
    CHECK_EQ(f.faults & (uint16_t)LINK_FAULT_HEARTBEAT, (uint16_t)LINK_FAULT_HEARTBEAT);

    /* Other faults leave the answer SEEN. */
    v.status[LINK_ST_FAULTS] = (uint16_t)(LINK_FAULT_OVERCURRENT | LINK_FAULT_STALL);
    CHECK_EQ(node_srv_hb_seen(&v), NODE_SRV_HB_SEEN);

    v.status[LINK_ST_FAULTS] = (uint16_t)LINK_FAULT_HEARTBEAT;
    v.pol.iomcu_lost = true;
    CHECK_EQ(node_srv_hb_seen(&v), NODE_SRV_HB_UNKNOWN);
    CHECK_EQ(hb_wire(&v).flags & (RCNODE_SF_HB_KNOWN | RCNODE_SF_HB_SEEN), 0u);
    v.pol.iomcu_lost = false;
    v.linked = false;
    CHECK_EQ(node_srv_hb_seen(&v), NODE_SRV_HB_UNKNOWN);
    v.linked = true;
    v.absent_rows = 1u << NODE_SRV_ROW_STATUS;
    CHECK_EQ(node_srv_hb_seen(&v), NODE_SRV_HB_UNKNOWN);
    CHECK_EQ(node_srv_hb_seen(NULL), NODE_SRV_HB_UNKNOWN);

    /* The bits are free of every other flag, and the bond bits keep them. */
    CHECK_EQ((RCNODE_SF_HB_KNOWN | RCNODE_SF_HB_SEEN)
             & (0x07FFu), 0u);
    hb_view(&v);
    rcnode_srv_t g;
    memset(&g, 0, sizeof g);
    node_srv_frame_fill(&v, 0u, &g);
    node_srv_frame_bond(&g, true, true, false);
    CHECK_EQ(g.flags & (RCNODE_SF_HB_KNOWN | RCNODE_SF_HB_SEEN),
             RCNODE_SF_HB_KNOWN | RCNODE_SF_HB_SEEN);
}

/* An older node's frame, both bits 0, decodes and reads unknown. */
TEST_CASE(an_older_frame_without_the_bits_decodes)
{
    rcnode_srv_t f;
    memset(&f, 0, sizeof f);
    f.hdr.type = RCNODE_T_SRV;
    f.flags = RCNODE_SF_BEAT | RCNODE_SF_IOMCU | RCNODE_SF_BONDED;
    uint8_t buf[RCNODE_SRV_LEN];
    CHECK_EQ(rcnode_enc_srv(&f, buf, sizeof buf), (size_t)RCNODE_SRV_LEN);
    rcnode_pkt_t p;
    CHECK_EQ(rcnode_decode(buf, sizeof buf, &p), RCNODE_OK);
    CHECK_EQ(p.u.srv.flags, f.flags);
    CHECK_EQ(p.u.srv.flags & (RCNODE_SF_HB_KNOWN | RCNODE_SF_HB_SEEN), 0u);
    /* Both bits set round-trip as they are. */
    f.flags |= RCNODE_SF_HB_KNOWN | RCNODE_SF_HB_SEEN;
    CHECK_EQ(rcnode_enc_srv(&f, buf, sizeof buf), (size_t)RCNODE_SRV_LEN);
    CHECK_EQ(rcnode_decode(buf, sizeof buf, &p), RCNODE_OK);
    CHECK_EQ(p.u.srv.flags, f.flags);
}

int main(void)
{
    RUN(the_frame_says_whether_the_iomcu_sees_the_heartbeat);
    RUN(an_older_frame_without_the_bits_decodes);
    RUN(kat_posts_its_clock_before_its_keepalive_and_channel_ops_post_once);
    RUN(a_central_s_on_needs_the_card);
    RUN(board_4_before_4_44_has_no_controller_registers);
    RUN(srv_power_posts_on_and_off_with_its_target_and_pwrep_its_flag);
    RUN(a_sink_without_the_rail_posts_takes_neither_rail_write);
    RUN(the_rail_packet_reads_board_4s_controller_and_board_3s_supply);
    RUN(the_rail_packet_holds_nothing_of_the_iomcu_before_its_identity);
    RUN(the_ka_gap_is_the_longest_of_the_last_full_second);
    RUN(each_servo_write_goes_to_its_post);
    RUN(lang_and_null_are_not_servo_writes);
    RUN(an_open_card_reads_arm_ask_and_acceptance_is_a_flag);
    RUN(accept_posts_its_card_and_the_open_card_reads_safe_with_a_flag);
    RUN(run_posts_its_begin_and_end_with_the_central);
    RUN(every_write_with_a_card_carries_its_bond);
    RUN(the_panels_name_is_posted);
    RUN(arm_and_accept_carry_the_centrals_address_and_nothing_else_does);
    RUN(board_4_reads_its_rail_from_power_and_board_3_from_supply);
    RUN(board_3_says_its_pd_mini_is_off_only_as_read);
    RUN(the_frame_says_when_status_or_power_is_unread);
    RUN(the_frame_carries_the_policys_arm_why);
    RUN(the_offs_pressed_here_ride_in_bits_14_and_15);
    RUN(nothing_of_the_iomcu_before_its_identity);
    RUN(every_policy_state_encodes);
    RUN(the_frame_names_the_links_bond_and_app_mode);
    return test_summary("node_srv_frame");
}
