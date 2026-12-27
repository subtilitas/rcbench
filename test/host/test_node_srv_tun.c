/**
 * @file
 * @brief The servo node's page tunnel
 *         (firmware/node/main/servo_ble/node_srv_tun.c), with the dispatch of
 *         RCNODE_OP_SRV_TUN (node_srv_frame.c) and the policy's KEEPALIVE and
 *         STOP (node_srv_policy.c).
 *
 * The failures this is about: a write the node judges through its own
 * operations (ARM, THROTTLE, CLEAR, PASS SOURCE, POWER, SUPPLY, the
 * channels) or a page added later passing the tunnel; a write while the
 * gate is shut; a batch that runs on after a NACK, no answer, a STOP or
 * the link's end; an answer at 1000ms taken; a second batch run beside the
 * first; and a tunnel write that keeps the link up differently from an
 * SRV_KA or loses its STOP flag.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "link_can.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_control.h"
#include "link_pages_esc.h"
#include "link_pages_hitec.h"
#include "link_pages_kst.h"
#include "link_pages_pass.h"
#include "link_pages_power.h"
#include "link_pages_supply.h"
#include "link_pages_yge.h"
#include "node_srv_frame.h"
#include "node_srv_policy.h"
#include "node_srv_tun.h"
#include "rcnode_tun.h"

#include <string.h>

/** @brief What the fake IOmcu does with one exchange. */
typedef enum {
    DO_ANSWER = 0, /**< DATA or ACK */
    DO_NACK,       /**< NACK, BAD_VALUE */
    DO_SILENT,     /**< no answer */
    DO_GIVE_WAY,   /**< given up for CONTROL or the screen's OFF */
    DO_DROP,       /**< the pump drops the batch during the exchange */
    DO_DROP_LIVE,  /**< the pump drops it at the link's end, and the
                        exchange asks ntun_live() as node_srv_link_xchg()
                        does before it sends */
} fake_do_t;

/** @brief The fake node: the clock, the gates and a script per exchange. */
static struct {
    uint32_t   now;          /**< the clock, ms */
    bool       may_write;    /**< the gate */
    bool       off_here;     /**< an OFF pressed on the node stands */
    bool       may_read;     /**< an accepted link */
    fake_do_t  script[32];   /**< what exchange k does */
    uint32_t   took[32];     /**< how long exchange k takes, ms */
    unsigned   calls;        /**< exchanges run */
    link_msg_t req[32];      /**< the requests as the node sent them */
    ntun_t    *tun;          /**< for DO_DROP */
    rcnode_tans_t dropped;   /**< DO_DROP's answer */
    unsigned   applied;      /**< writes that reached the fake IOmcu */
    unsigned   drop_ends;    /**< answers the pump gave at DO_DROP_LIVE */
} s_f;

static ntun_x_t fake_xchg(void *ctx, const link_msg_t *req, link_msg_t *reply)
{
    (void)ctx;
    const unsigned k = s_f.calls++;
    const uint8_t gen = s_f.tun->gen;   /* as ops_xchg() keeps it */
    s_f.req[k] = *req;
    s_f.now += s_f.took[k];
    if (s_f.script[k] == DO_DROP_LIVE) {
        rcnode_tans_t ends[2];
        s_f.drop_ends += ntun_pump(s_f.tun, false, false, NULL, ends);
        s_f.dropped = ends[0];
    }
    if (!ntun_live(s_f.tun, gen)) {
        return NTUN_X_GAVE_WAY;          /* given up: nothing sent */
    }
    if (req->op == LINK_OP_WRITE) {
        ++s_f.applied;
    }
    switch (s_f.script[k]) {
    case DO_SILENT:
        return NTUN_X_NO_ANSWER;
    case DO_GIVE_WAY:
        return NTUN_X_GAVE_WAY;
    case DO_DROP:
        (void)ntun_drop(s_f.tun, &s_f.dropped);
        return NTUN_X_NO_ANSWER;
    case DO_NACK:
        memset(reply, 0, sizeof *reply);
        reply->op = LINK_OP_NACK;
        reply->page = req->page;
        reply->offset = req->offset;
        reply->count = 1u;
        reply->regs[0] = LINK_NACK_BAD_VALUE;
        return NTUN_X_ANSWERED;
    case DO_ANSWER:
    default:
        *reply = *req;
        reply->seq = 5u;   /* the node's own number: not the central's */
        reply->op = req->op == LINK_OP_READ ? LINK_OP_DATA : LINK_OP_ACK;
        for (unsigned r = 0; r < req->count && req->op == LINK_OP_READ; ++r) {
            reply->regs[r] = (uint16_t)(0x1000u + r);
        }
        return NTUN_X_ANSWERED;
    }
}

static uint32_t fake_now(void *ctx)
{
    (void)ctx;
    return s_f.now;
}

static bool fake_may_write(void *ctx)
{
    (void)ctx;
    return s_f.may_write;
}

static bool fake_may_read(void *ctx)
{
    (void)ctx;
    return s_f.may_read;
}

static bool fake_may_power(void *ctx)
{
    (void)ctx;
    return !s_f.off_here;
}

static const ntun_ops_t k_ops = { fake_xchg, fake_now, fake_may_write, fake_may_read,
                                  fake_may_power, NULL };

/** @brief A fresh fake: gates open, every exchange answered in 5ms. */
static void fake_reset(ntun_t *t)
{
    memset(&s_f, 0, sizeof s_f);
    s_f.now = 0xFFFFFF00u;   /* the clock wraps during the batches */
    s_f.may_write = true;
    s_f.may_read = true;
    for (unsigned k = 0; k < 32u; ++k) {
        s_f.took[k] = 5u;
    }
    s_f.tun = t;
    ntun_init(t);
}

/** @brief A frame: @p op on @p page from @p off, @p count registers. */
static rcnode_tun_frame_t frame(uint8_t op, uint8_t page, uint8_t off, uint8_t count,
                                uint8_t seq)
{
    link_msg_t m;
    memset(&m, 0, sizeof m);
    m.op = op;
    m.page = page;
    m.offset = off;
    m.count = count;
    m.seq = seq;
    for (unsigned r = 0; r < count; ++r) {
        m.regs[r] = (uint16_t)(r + 1u);
    }
    link_can_frame_t f[LINK_CAN_MAX_FRAMES];
    rcnode_tun_frame_t out;
    memset(&out, 0, sizeof out);
    if (link_can_encode(&m, f, LINK_CAN_MAX_FRAMES) == 1u) {
        out.id = f[0].id;
        out.dlc = f[0].dlc;
        memcpy(out.data, f[0].data, 8u);
    }
    return out;
}

/** @brief A batch of @p n reads of OUTPUTS register k, 1 register each. */
static rcnode_tun_t reads(uint8_t n)
{
    rcnode_tun_t b;
    memset(&b, 0, sizeof b);
    b.tag = 42u;
    b.n = n;
    for (unsigned k = 0; k < n; ++k) {
        b.f[k] = frame(LINK_OP_READ, LINK_PAGE_OUTPUTS, (uint8_t)k, 1u, (uint8_t)(1u + k % 7u));
    }
    return b;
}

/** @brief Run the batch to its end; at most 40 steps. */
static ntun_step_t run(ntun_t *t, rcnode_tans_t *end)
{
    for (unsigned k = 0; k < 40u; ++k) {
        const ntun_step_t r = ntun_work(t, &k_ops, end);
        if (r != NTUN_STEP) {
            return r;
        }
    }
    return NTUN_STEP;
}

/** @brief One write of @p count registers judged alone: its status. */
static uint8_t one_write(uint8_t page, uint8_t off, uint8_t count)
{
    ntun_t t;
    fake_reset(&t);
    rcnode_tun_t b = reads(1u);
    b.f[0] = frame(LINK_OP_WRITE, page, off, count, 1u);
    rcnode_tans_t end;
    CHECK(ntun_take(&t, &b, &end));
    CHECK_EQ(run(&t, &end), NTUN_END);
    return end.status;
}

TEST_CASE(every_allowed_range_is_open_at_both_ends_and_closed_beside)
{
    static const uint8_t pages[] = {
        LINK_PAGE_OUTPUTS, LINK_PAGE_OUTPUTS_HI, LINK_PAGE_CHAN_CFG, LINK_PAGE_CHAN_CFG_HI,
        LINK_PAGE_BIND_CFG, LINK_PAGE_BIND_OUT, LINK_PAGE_BIND, LINK_PAGE_BIND_CFG_HI,
        LINK_PAGE_BIND_OUT_HI, LINK_PAGE_KST, LINK_PAGE_PROG, LINK_PAGE_HITEC,
        LINK_PAGE_SENSE_LIMIT, LINK_PAGE_ESC_WIRE, LINK_PAGE_ESC_DATA, LINK_PAGE_YGE_PROG,
        LINK_PAGE_YGE_DATA,
    };
    for (size_t k = 0; k < sizeof pages; ++k) {
        CHECK(ntun_allowed(pages[k], 0u, 1u));
        CHECK(ntun_allowed(pages[k], 28u, 4u));
        CHECK(ntun_allowed(pages[k], 31u, 1u));
        CHECK(!ntun_allowed(pages[k], 31u, 2u));   /* past the page */
        CHECK_EQ(one_write(pages[k], 0u, 4u), RCNODE_TUN_DONE);
        CHECK_EQ(one_write(pages[k], 31u, 1u), RCNODE_TUN_DONE);
    }
    /* CONTROL: MOTOR_POLES alone; ARM and THROTTLE before it, CLEAR after. */
    CHECK(ntun_allowed(LINK_PAGE_CONTROL, LINK_CT_MOTOR_POLES, 1u));
    CHECK_EQ(one_write(LINK_PAGE_CONTROL, LINK_CT_MOTOR_POLES, 1u), RCNODE_TUN_DONE);
    CHECK_EQ(one_write(LINK_PAGE_CONTROL, LINK_CT_ARM, 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_CONTROL, LINK_CT_THROTTLE, 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_CONTROL, LINK_CT_CLEAR, 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_CONTROL, LINK_CT_THROTTLE, 2u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_CONTROL, LINK_CT_MOTOR_POLES, 2u), RCNODE_TUN_REFUSED);
    CHECK(!ntun_allowed(LINK_PAGE_CONTROL, LINK_CT_MOTOR_POLES, 0u));
}

TEST_CASE(the_pages_the_node_judges_itself_and_an_unknown_page_are_closed)
{
    /* Each closed register beside an open neighbour where it has one. */
    CHECK_EQ(one_write(LINK_PAGE_PASS, LINK_PA_SOURCE0, 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_PASS, LINK_PA_SOURCE(8u), 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_PASS, LINK_PA_IN_US0, 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_POWER, LINK_PW_RAIL, 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_POWER, LINK_PW_PORT_WANT, 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_POWER, LINK_PW_RAIL_MV, 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_POWER, LINK_PW_PORT_SET, 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_POWER, LINK_PW_PORT_CLR, 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_SUPPLY, LINK_SP_OUTPUT, 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_SUPPLY, LINK_SP_SET_MV, 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_UPDATE_CTL, 0u, 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_UPDATE_DATA, 0u, 4u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_CHANNELS, 0u, 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_CHANNELS_HI, 0u, 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_SERVO, 0u, 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_FAILSAFE, 0u, 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_LIMITS, 0u, 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_PROG_SUPPLY, 0u, 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(LINK_PAGE_LA_CTL, 0u, 1u), RCNODE_TUN_REFUSED);
    CHECK_EQ(one_write(0x48u, 0u, 1u), RCNODE_TUN_REFUSED);   /* a page added later */
    CHECK_EQ(one_write(0x21u, 0u, 1u), RCNODE_TUN_REFUSED);   /* reserved */
    /* Reads are never refused by the list. */
    ntun_t t;
    fake_reset(&t);
    rcnode_tun_t b = reads(3u);
    b.f[0] = frame(LINK_OP_READ, LINK_PAGE_CONTROL, LINK_CT_ARM, 4u, 1u);
    b.f[1] = frame(LINK_OP_READ, LINK_PAGE_POWER, LINK_PW_RAIL, 4u, 2u);
    b.f[2] = frame(LINK_OP_READ, 0x48u, 0u, 1u, 3u);
    rcnode_tans_t end;
    CHECK(ntun_take(&t, &b, &end));
    CHECK_EQ(run(&t, &end), NTUN_END);
    CHECK_EQ(end.status, RCNODE_TUN_DONE);
    CHECK_EQ(end.n, 3u);
}

TEST_CASE(only_a_one_frame_read_or_write_runs)
{
    ntun_t t;
    rcnode_tans_t end;
    /* A read of 5 registers would answer in 2 frames. */
    fake_reset(&t);
    rcnode_tun_t b = reads(2u);
    b.f[1] = frame(LINK_OP_READ, LINK_PAGE_OUTPUTS, 0u, 5u, 1u);
    CHECK(ntun_take(&t, &b, &end));
    CHECK_EQ(run(&t, &end), NTUN_END);
    CHECK_EQ(end.status, RCNODE_TUN_REFUSED);
    CHECK_EQ(end.n, 1u);   /* the index of the refused frame */
    CHECK_EQ(s_f.calls, 1u);
    /* A read of 4: one frame. */
    fake_reset(&t);
    b = reads(1u);
    b.f[0] = frame(LINK_OP_READ, LINK_PAGE_OUTPUTS, 0u, 4u, 1u);
    CHECK(ntun_take(&t, &b, &end));
    CHECK_EQ(run(&t, &end), NTUN_END);
    CHECK_EQ(end.status, RCNODE_TUN_DONE);
    CHECK_EQ(end.f[0].dlc, 8u);
    /* READ_HELD, an answer op, a read of 0, a broken DLC. */
    static const uint8_t ops[3] = { LINK_OP_READ_HELD, LINK_OP_ACK, LINK_OP_DATA };
    for (unsigned k = 0; k < 3u; ++k) {
        fake_reset(&t);
        b = reads(1u);
        b.f[0] = frame(ops[k], LINK_PAGE_OUTPUTS, 0u, ops[k] == LINK_OP_READ_HELD ? 1u : 2u, 1u);
        CHECK(ntun_take(&t, &b, &end));
        CHECK_EQ(run(&t, &end), NTUN_END);
        CHECK_EQ(end.status, RCNODE_TUN_REFUSED);
        CHECK_EQ(s_f.calls, 0u);
    }
    fake_reset(&t);
    b = reads(1u);
    b.f[0] = frame(LINK_OP_READ, LINK_PAGE_OUTPUTS, 0u, 0u, 1u);
    CHECK(ntun_take(&t, &b, &end));
    CHECK_EQ(run(&t, &end), NTUN_END);
    CHECK_EQ(end.status, RCNODE_TUN_REFUSED);
    fake_reset(&t);
    b = reads(1u);
    b.f[0] = frame(LINK_OP_WRITE, LINK_PAGE_OUTPUTS, 0u, 2u, 1u);
    b.f[0].dlc = 3u;
    CHECK(ntun_take(&t, &b, &end));
    CHECK_EQ(run(&t, &end), NTUN_END);
    CHECK_EQ(end.status, RCNODE_TUN_REFUSED);
}

TEST_CASE(a_write_needs_the_gate_and_a_read_an_accepted_link)
{
    ntun_t t;
    rcnode_tans_t end;
    fake_reset(&t);
    s_f.may_write = false;
    rcnode_tun_t b = reads(3u);
    b.f[2] = frame(LINK_OP_WRITE, LINK_PAGE_KST, 0u, 4u, 3u);
    CHECK(ntun_take(&t, &b, &end));
    CHECK_EQ(run(&t, &end), NTUN_END);
    CHECK_EQ(end.status, RCNODE_TUN_CLOSED);
    CHECK_EQ(end.n, 2u);
    CHECK_EQ(s_f.calls, 2u);
    /* A closed page is REFUSED before the gate is asked. */
    fake_reset(&t);
    s_f.may_write = false;
    b = reads(1u);
    b.f[0] = frame(LINK_OP_WRITE, LINK_PAGE_CONTROL, LINK_CT_ARM, 1u, 1u);
    CHECK(ntun_take(&t, &b, &end));
    CHECK_EQ(run(&t, &end), NTUN_END);
    CHECK_EQ(end.status, RCNODE_TUN_REFUSED);
    /* A read without an accepted link. */
    fake_reset(&t);
    s_f.may_read = false;
    b = reads(2u);
    CHECK(ntun_take(&t, &b, &end));
    CHECK_EQ(run(&t, &end), NTUN_END);
    CHECK_EQ(end.status, RCNODE_TUN_CLOSED);
    CHECK_EQ(end.n, 0u);
    CHECK_EQ(s_f.calls, 0u);
}

TEST_CASE(a_batch_of_18_runs_in_order_and_echoes_the_centrals_numbers)
{
    ntun_t t;
    rcnode_tans_t end;
    fake_reset(&t);
    rcnode_tun_t b = reads(18u);
    CHECK(ntun_take(&t, &b, &end));
    /* One frame per call: the task's other work goes between two. */
    CHECK_EQ(ntun_work(&t, &k_ops, &end), NTUN_STEP);
    CHECK_EQ(s_f.calls, 1u);
    CHECK_EQ(ntun_work(&t, &k_ops, &end), NTUN_STEP);
    CHECK_EQ(s_f.calls, 2u);
    CHECK_EQ(run(&t, &end), NTUN_END);
    CHECK_EQ(s_f.calls, 18u);
    CHECK_EQ(end.status, RCNODE_TUN_DONE);
    CHECK_EQ(end.n, 18u);
    CHECK_EQ(end.tag, 42u);
    for (unsigned k = 0; k < 18u; ++k) {
        CHECK_EQ(s_f.req[k].offset, k);
        link_can_frame_t f;
        memset(&f, 0, sizeof f);
        f.id = end.f[k].id;
        f.dlc = end.f[k].dlc;
        memcpy(f.data, end.f[k].data, 8u);
        link_msg_t m;
        CHECK(link_can_decode(&f, &m));
        CHECK_EQ(m.op, LINK_OP_DATA);
        CHECK_EQ(m.offset, k);
        CHECK_EQ(m.seq, 1u + k % 7u);
        CHECK_EQ(m.regs[0], 0x1000u);
    }
    CHECK_EQ(ntun_work(&t, &k_ops, &end), NTUN_IDLE);
    uint8_t buf[RCNODE_TANS_MAX];
    CHECK_EQ(rcnode_enc_tans(&end, buf, sizeof buf), 243u);
}

TEST_CASE(a_nack_at_frame_1_9_or_18_ends_the_batch)
{
    static const unsigned at[3] = { 1u, 9u, 18u };
    for (unsigned i = 0; i < 3u; ++i) {
        ntun_t t;
        rcnode_tans_t end;
        fake_reset(&t);
        s_f.script[at[i] - 1u] = DO_NACK;
        rcnode_tun_t b = reads(18u);
        CHECK(ntun_take(&t, &b, &end));
        CHECK_EQ(run(&t, &end), NTUN_END);
        CHECK_EQ(end.status, RCNODE_TUN_DONE);
        CHECK_EQ(end.n, at[i]);
        CHECK_EQ(s_f.calls, at[i]);
        link_can_frame_t f;
        memset(&f, 0, sizeof f);
        f.id = end.f[at[i] - 1u].id;
        f.dlc = end.f[at[i] - 1u].dlc;
        memcpy(f.data, end.f[at[i] - 1u].data, 8u);
        link_msg_t m;
        CHECK(link_can_decode(&f, &m));
        CHECK_EQ(m.op, LINK_OP_NACK);
        CHECK_EQ(m.regs[0], LINK_NACK_BAD_VALUE);
    }
}

TEST_CASE(an_answer_at_999ms_is_taken_and_at_1000ms_is_not)
{
    ntun_t t;
    rcnode_tans_t end;
    fake_reset(&t);
    s_f.took[1] = RCNODE_TUN_ANSWER_MS - 1u;
    rcnode_tun_t b = reads(3u);
    CHECK(ntun_take(&t, &b, &end));
    CHECK_EQ(run(&t, &end), NTUN_END);
    CHECK_EQ(end.status, RCNODE_TUN_DONE);
    CHECK_EQ(end.n, 3u);
    fake_reset(&t);
    s_f.took[1] = RCNODE_TUN_ANSWER_MS;
    CHECK(ntun_take(&t, &b, &end));
    CHECK_EQ(run(&t, &end), NTUN_END);
    CHECK_EQ(end.status, RCNODE_TUN_NO_ANSWER);
    CHECK_EQ(end.n, 1u);
    CHECK_EQ(s_f.calls, 2u);
    /* Unanswered at the link host's own timeout. */
    fake_reset(&t);
    s_f.script[0] = DO_SILENT;
    CHECK(ntun_take(&t, &b, &end));
    CHECK_EQ(run(&t, &end), NTUN_END);
    CHECK_EQ(end.status, RCNODE_TUN_NO_ANSWER);
    CHECK_EQ(end.n, 0u);
}

TEST_CASE(a_stop_the_all_off_writes_or_the_links_end_drop_the_batch)
{
    ntun_t t;
    rcnode_tans_t end;
    /* Between two frames. */
    fake_reset(&t);
    rcnode_tun_t b = reads(18u);
    CHECK(ntun_take(&t, &b, &end));
    for (unsigned k = 0; k < 5u; ++k) {
        CHECK_EQ(ntun_work(&t, &k_ops, &end), NTUN_STEP);
    }
    CHECK(ntun_drop(&t, &end));
    CHECK_EQ(end.status, RCNODE_TUN_DROPPED);
    CHECK_EQ(end.n, 5u);
    CHECK_EQ(ntun_work(&t, &k_ops, &end), NTUN_IDLE);
    CHECK_EQ(s_f.calls, 5u);
    CHECK(!ntun_drop(&t, &end));
    /* During an exchange: the drop's answer stands, the step adds none. */
    fake_reset(&t);
    s_f.script[3] = DO_DROP;
    CHECK(ntun_take(&t, &b, &end));
    CHECK_EQ(run(&t, &end), NTUN_IDLE);
    CHECK_EQ(s_f.dropped.status, RCNODE_TUN_DROPPED);
    CHECK_EQ(s_f.dropped.n, 3u);
    CHECK_EQ(s_f.calls, 4u);
    CHECK_EQ(t.ends[RCNODE_TUN_DROPPED], 1u);
    CHECK_EQ(t.ends[RCNODE_TUN_NO_ANSWER], 0u);
    /* An exchange that gave way to CONTROL or the screen's OFF. */
    fake_reset(&t);
    s_f.script[6] = DO_GIVE_WAY;
    CHECK(ntun_take(&t, &b, &end));
    CHECK_EQ(run(&t, &end), NTUN_END);
    CHECK_EQ(end.status, RCNODE_TUN_DROPPED);
    CHECK_EQ(end.n, 6u);
    /* A new batch after a drop runs. */
    CHECK(ntun_take(&t, &b, &end));
    CHECK_EQ(run(&t, &end), NTUN_END);
    CHECK_EQ(end.status, RCNODE_TUN_DONE);
}

TEST_CASE(a_second_batch_while_one_runs_is_busy)
{
    ntun_t t;
    rcnode_tans_t end;
    fake_reset(&t);
    rcnode_tun_t b = reads(4u);
    CHECK(ntun_take(&t, &b, &end));
    CHECK_EQ(ntun_work(&t, &k_ops, &end), NTUN_STEP);
    rcnode_tun_t c = reads(1u);
    c.tag = 43u;
    rcnode_tans_t busy;
    CHECK(!ntun_take(&t, &c, &busy));
    CHECK_EQ(busy.status, RCNODE_TUN_BUSY);
    CHECK_EQ(busy.tag, 43u);
    CHECK_EQ(busy.n, 0u);
    /* The first runs on, untouched. */
    CHECK_EQ(run(&t, &end), NTUN_END);
    CHECK_EQ(end.tag, 42u);
    CHECK_EQ(end.n, 4u);
    CHECK_EQ(t.batches, 1u);
    CHECK_EQ(t.ends[RCNODE_TUN_BUSY], 1u);
}

/* A batch of writes dropped at the link's end during its third exchange:
 * that exchange is given up before it sends, so no write lands after the
 * DROPPED; the answer goes once, and nothing of it runs again. */
static rcnode_tun_t writes(uint8_t n)
{
    rcnode_tun_t b;
    memset(&b, 0, sizeof b);
    b.tag = 43u;
    b.n = n;
    for (unsigned k = 0; k < n; ++k) {
        b.f[k] = frame(LINK_OP_WRITE, LINK_PAGE_OUTPUTS, (uint8_t)(4u * k), 4u, 0u);
    }
    return b;
}

TEST_CASE(a_dropped_batch_writes_nothing_after_its_drop)
{
    ntun_t t;
    rcnode_tans_t end;
    fake_reset(&t);
    CHECK(!ntun_live(NULL, 0u));
    CHECK(!ntun_live(&t, t.gen));          /* idle */
    rcnode_tun_t b = writes(6u);
    s_f.script[2] = DO_DROP_LIVE;
    CHECK(ntun_take(&t, &b, &end));
    const uint8_t gen = t.gen;
    CHECK(ntun_live(&t, gen));
    CHECK(!ntun_live(&t, (uint8_t)(gen + 1u)));
    CHECK_EQ(run(&t, &end), NTUN_IDLE);
    CHECK_EQ(s_f.applied, 2u);             /* frames 0 and 1, not 2 */
    CHECK_EQ(s_f.calls, 3u);
    CHECK_EQ(s_f.drop_ends, 1u);
    CHECK_EQ(s_f.dropped.status, RCNODE_TUN_DROPPED);
    CHECK_EQ(s_f.dropped.n, 2u);
    CHECK(!ntun_live(&t, gen));
    CHECK_EQ(t.ends[RCNODE_TUN_DROPPED], 1u);
    CHECK_EQ(t.ends[RCNODE_TUN_NO_ANSWER], 0u);
    CHECK_EQ(ntun_work(&t, &k_ops, &end), NTUN_IDLE);
    /* At the first frame: nothing written at all. */
    fake_reset(&t);
    s_f.script[0] = DO_DROP_LIVE;
    CHECK(ntun_take(&t, &b, &end));
    CHECK_EQ(run(&t, &end), NTUN_IDLE);
    CHECK_EQ(s_f.applied, 0u);
    CHECK_EQ(s_f.dropped.n, 0u);
    /* gen wraps: the exchange of the batch before the wrap still ends. */
    fake_reset(&t);
    t.gen = 0xFEu;
    s_f.script[1] = DO_DROP_LIVE;
    CHECK(ntun_take(&t, &b, &end));
    CHECK_EQ(t.gen, 0xFFu);
    CHECK_EQ(run(&t, &end), NTUN_IDLE);
    CHECK_EQ(t.gen, 0x00u);
    CHECK_EQ(s_f.applied, 1u);
    /* A new batch after the drop runs whole. */
    fake_reset(&t);
    CHECK(ntun_take(&t, &b, &end));
    CHECK_EQ(run(&t, &end), NTUN_END);
    CHECK_EQ(end.status, RCNODE_TUN_DONE);
    CHECK_EQ(s_f.applied, 6u);
}

TEST_CASE(a_second_stop_on_a_stopped_link_drops_the_batch)
{
    ntun_t t;
    rcnode_tans_t ends[2];
    fake_reset(&t);
    /* STOPPED, the all-off writes done: the link is live, reads run. */
    rcnode_tun_t b = reads(6u);
    CHECK_EQ(ntun_pump(&t, true, false, &b, ends), 0u);
    CHECK(t.busy);
    CHECK_EQ(ntun_work(&t, &k_ops, &ends[0]), NTUN_STEP);
    CHECK_EQ(ntun_work(&t, &k_ops, &ends[0]), NTUN_STEP);
    /* Another STOP: no new all-off write is owed, the batch ends. */
    CHECK_EQ(ntun_pump(&t, true, true, NULL, ends), 1u);
    CHECK_EQ(ends[0].status, RCNODE_TUN_DROPPED);
    CHECK_EQ(ends[0].n, 2u);
    CHECK(!t.busy);
    /* A STOP with a batch posted in the same pump: both answered. */
    CHECK_EQ(ntun_pump(&t, true, false, &b, ends), 0u);
    rcnode_tun_t c = reads(1u);
    c.tag = 44u;
    CHECK_EQ(ntun_pump(&t, true, true, &c, ends), 2u);
    CHECK_EQ(ends[0].tag, 42u);
    CHECK_EQ(ends[0].status, RCNODE_TUN_DROPPED);
    CHECK_EQ(ends[1].tag, 44u);
    CHECK_EQ(ends[1].status, RCNODE_TUN_DROPPED);
    CHECK_EQ(ends[1].n, 0u);
    /* After the STOP, an ordinary read batch runs again. */
    CHECK_EQ(ntun_pump(&t, true, false, &b, ends), 0u);
    CHECK_EQ(run(&t, &ends[0]), NTUN_END);
    CHECK_EQ(ends[0].status, RCNODE_TUN_DONE);
}

TEST_CASE(a_batch_with_the_stop_flag_never_runs)
{
    ntun_t t;
    rcnode_tans_t ends[2];
    fake_reset(&t);
    rcnode_tun_t b = reads(3u);
    b.ka = RCNODE_KA_STOP;
    /* Even when its STOP reached the pump before the batch did. */
    CHECK_EQ(ntun_pump(&t, true, false, &b, ends), 1u);
    CHECK_EQ(ends[0].status, RCNODE_TUN_DROPPED);
    CHECK_EQ(ends[0].n, 0u);
    CHECK(!t.busy);
    CHECK_EQ(run(&t, &ends[0]), NTUN_IDLE);
    CHECK_EQ(s_f.calls, 0u);
}

TEST_CASE(the_pump_drops_at_the_links_end_and_answers_busy)
{
    ntun_t t;
    rcnode_tans_t ends[2];
    fake_reset(&t);
    rcnode_tun_t b = reads(4u);
    CHECK_EQ(ntun_pump(&t, true, false, &b, ends), 0u);
    rcnode_tun_t c = reads(1u);
    c.tag = 45u;
    CHECK_EQ(ntun_pump(&t, true, false, &c, ends), 1u);
    CHECK_EQ(ends[0].status, RCNODE_TUN_BUSY);
    CHECK_EQ(ends[0].tag, 45u);
    CHECK(t.busy);
    CHECK_EQ(ntun_pump(&t, true, false, NULL, ends), 0u);
    /* The link's end, or the all-off writes owed: not live. */
    CHECK_EQ(ntun_pump(&t, false, false, &c, ends), 2u);
    CHECK_EQ(ends[0].tag, 42u);
    CHECK_EQ(ends[0].status, RCNODE_TUN_DROPPED);
    CHECK_EQ(ends[1].tag, 45u);
    CHECK_EQ(ends[1].status, RCNODE_TUN_DROPPED);
    CHECK_EQ(ntun_pump(&t, false, false, NULL, ends), 0u);
}

/** @brief The recorder's policy: the sink feeds it. */
static node_srv_pol_t s_pol;
static uint32_t       s_now;
static int            s_tuns;
static int            s_kat;
static uint16_t       s_kat_ms;
static bool           s_stop_before_tun;

static void sink_ka(bool stop)
{
    node_srv_pol_keepalive(&s_pol, s_now, stop);
}
static void sink_stop(void) { node_srv_pol_stop(&s_pol, s_now); }
static void sink_arm(uint16_t roles, const uint8_t addr[6]) { (void)roles; (void)addr; }
static void sink_safe(void) { node_srv_pol_safe(&s_pol); }
static void sink_chan(const rcnode_ctl_t *c)
{
    if (c->op == RCNODE_OP_SRV_KAT) {
        ++s_kat;
        s_kat_ms = c->ka_ms;
    }
}
static void sink_tun(const rcnode_tun_t *t)
{
    (void)t;
    ++s_tuns;
    s_stop_before_tun = s_pol.panel == NODE_SRV_STOPPED;
}

static const node_srv_sink_t k_sink = { sink_ka, sink_stop, sink_arm, sink_safe, NULL, NULL,
                                        sink_chan, NULL, sink_tun, NULL, NULL, NULL,
                                        NULL, NULL };

/** @brief A node linked at @p t0, the all-off writes done. */
static void linked(uint32_t t0)
{
    node_srv_out_t o;
    s_now = t0;
    s_tuns = 0;
    s_kat = 0;
    node_srv_pol_init(&s_pol, t0);
    node_srv_pol_answer(&s_pol, t0);
    CHECK(node_srv_pol_identity(&s_pol, 4u, 47u, 4u));
    node_srv_pol_step(&s_pol, t0, &o);
    node_srv_pol_off_done(&s_pol, o.off_gen);
    node_srv_pol_ble(&s_pol, t0, true);
    node_srv_pol_keepalive(&s_pol, t0, false);
}

/** @brief The panel state at @p t after a KEEPALIVE source's last post at 0. */
static node_srv_panel_t panel_at(uint32_t t)
{
    node_srv_out_t o;
    node_srv_pol_answer(&s_pol, t);
    node_srv_pol_step(&s_pol, t, &o);
    return s_pol.panel;
}

TEST_CASE(a_tunnel_write_keeps_the_link_as_srv_ka_does_at_299_and_300ms)
{
    rcnode_tun_t b = reads(1u);
    b.ka_ms = 0x1234u;
    /* SRV_KA at 1000, then silence. */
    linked(0u);
    s_now = 1000u;
    rcnode_ctl_t ka;
    memset(&ka, 0, sizeof ka);
    ka.op = RCNODE_OP_SRV_KA;
    CHECK(node_srv_frame_control(&ka, NULL, &k_sink));
    CHECK_EQ(panel_at(1299u), NODE_SRV_LINKED);
    CHECK_EQ(panel_at(1300u), NODE_SRV_PANEL_LOST);
    /* SRV_TUN at 1000, then silence: the same. */
    linked(0u);
    s_now = 1000u;
    CHECK(node_srv_frame_tunnel(&b, &k_sink));
    CHECK_EQ(s_tuns, 1);
    CHECK_EQ(s_kat, 1);
    CHECK_EQ(s_kat_ms, 0x1234u);
    CHECK_EQ(panel_at(1299u), NODE_SRV_LINKED);
    CHECK_EQ(panel_at(1300u), NODE_SRV_PANEL_LOST);
    /* Without a tun sink nothing is posted. */
    node_srv_sink_t none = k_sink;
    none.tun = NULL;
    CHECK(!node_srv_frame_tunnel(&b, &none));
    CHECK(!node_srv_frame_tunnel(NULL, &k_sink));
}

TEST_CASE(the_stop_flag_in_a_tunnel_write_latches_stop_before_the_batch)
{
    linked(0u);
    s_now = 100u;
    rcnode_tun_t b = reads(2u);
    b.ka = RCNODE_KA_STOP;
    CHECK(node_srv_frame_tunnel(&b, &k_sink));
    CHECK(s_stop_before_tun);
    CHECK_EQ(s_pol.panel, NODE_SRV_STOPPED);
    CHECK(s_pol.off_owed);
}

/** @brief One write of a page's first register: its status. */
static uint8_t one_cmd(uint8_t page, uint16_t cmd, bool off_here)
{
    ntun_t t;
    fake_reset(&t);
    s_f.off_here = off_here;
    link_msg_t m;
    memset(&m, 0, sizeof m);
    m.op = LINK_OP_WRITE;
    m.page = page;
    m.count = 4u;
    m.seq = 1u;
    m.regs[0] = cmd;
    link_can_frame_t f[LINK_CAN_MAX_FRAMES];
    CHECK_EQ(link_can_encode(&m, f, LINK_CAN_MAX_FRAMES), 1u);
    rcnode_tun_t b = reads(1u);
    b.f[0].id = f[0].id;
    b.f[0].dlc = f[0].dlc;
    memcpy(b.f[0].data, f[0].data, 8u);
    rcnode_tans_t end;
    CHECK(ntun_take(&t, &b, &end));
    CHECK_EQ(run(&t, &end), NTUN_END);
    return end.status;
}

/* After an OFF pressed on the node a session's command that switches its
 * supply on does not reach the IOmcu; every other one does, LEAVE and CLOSE
 * among them, which give the port back. */
TEST_CASE(a_connect_on_its_way_ends_at_an_off_pressed_here)
{
    static const struct { uint8_t page; uint16_t ops; uint16_t on; } k[] = {
        { LINK_PAGE_KST, 11u, (1u << LINK_KST_OP_ENTER) | (1u << LINK_KST_OP_REBOOT) },
        { LINK_PAGE_HITEC, 9u, 1u << LINK_HITEC_OP_POWER },
        { LINK_PAGE_ESC_WIRE, LINK_ESC_OP_COUNT, 1u << LINK_ESC_OP_ENTER },
        { LINK_PAGE_YGE_PROG, LINK_YGE_OP_COUNT, 1u << LINK_YGE_OP_ENTER },
        { LINK_PAGE_PROG, 8u, 0u },
    };
    for (unsigned i = 0u; i < sizeof k / sizeof k[0]; ++i) {
        for (uint16_t op = 0u; op < k[i].ops; ++op) {
            const uint16_t cmd = i == 0u ? LINK_KS_W_CMD_OF(op, 2u)
                                 : i == 1u ? LINK_HT_W_CMD_OF(op, 2u) : op;
            CHECK_EQ(one_cmd(k[i].page, cmd, false), RCNODE_TUN_DONE);
            CHECK_EQ(one_cmd(k[i].page, cmd, true),
                     (k[i].on & (1u << op)) != 0u ? RCNODE_TUN_CLOSED
                                                  : RCNODE_TUN_DONE);
        }
    }
}

int main(void)
{
    RUN(a_connect_on_its_way_ends_at_an_off_pressed_here);
    RUN(every_allowed_range_is_open_at_both_ends_and_closed_beside);
    RUN(the_pages_the_node_judges_itself_and_an_unknown_page_are_closed);
    RUN(only_a_one_frame_read_or_write_runs);
    RUN(a_write_needs_the_gate_and_a_read_an_accepted_link);
    RUN(a_batch_of_18_runs_in_order_and_echoes_the_centrals_numbers);
    RUN(a_nack_at_frame_1_9_or_18_ends_the_batch);
    RUN(an_answer_at_999ms_is_taken_and_at_1000ms_is_not);
    RUN(a_stop_the_all_off_writes_or_the_links_end_drop_the_batch);
    RUN(a_second_batch_while_one_runs_is_busy);
    RUN(a_dropped_batch_writes_nothing_after_its_drop);
    RUN(a_second_stop_on_a_stopped_link_drops_the_batch);
    RUN(a_batch_with_the_stop_flag_never_runs);
    RUN(the_pump_drops_at_the_links_end_and_answers_busy);
    RUN(a_tunnel_write_keeps_the_link_as_srv_ka_does_at_299_and_300ms);
    RUN(the_stop_flag_in_a_tunnel_write_latches_stop_before_the_batch);
    return test_summary("node_srv_tun");
}
