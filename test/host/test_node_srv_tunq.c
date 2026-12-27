/**
 * @file test_node_srv_tunq.c
 * @brief The page tunnel's glue on the servo node's `srv` task
 *        (firmware/node/main/servo_ble/node_srv_tunq.c) over the real tunnel, bindings
 *        and grant: a session's ON opens the node's RUN page before its frame
 *        goes, one kept off by an OFF on the node opens nothing and goes
 *        nowhere, any other frame opens nothing, and a batch that finds the
 *        mailbox full is answered BUSY.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_esc.h"
#include "link_pages_hitec.h"
#include "link_pages_kst.h"
#include "link_pages_power.h"
#include "link_pages_yge.h"
#include "node.h"
#include "node_srv.h"
#include "node_srv_chan.h"
#include "node_srv_grant.h"
#include "node_srv_tunq.h"

#include <string.h>

static nsg_t           s_grant;     /**< the real grant                       */
static node_srv_view_t s_view;      /**< the node's own view                  */
static bool            s_off_here;  /**< an OFF on the node keeps every output */
static uint16_t        s_asked;     /**< the outputs the tunnel asked about   */
static unsigned        s_xchg;      /**< frames that went to the IOmcu        */
static bool            s_open;      /**< the RUN page was open at the last    */
static rcnode_tans_t   s_ans;       /**< the last answer on STREAM            */
static unsigned        s_answers;   /**< how many                             */

/* ------------------------------------------- what node_srv_link.c lends */

uint64_t node_us(void) { return 5000000u; }

uint8_t node_ble_stream_seq(void) { return 1u; }

void node_ble_stream(const uint8_t *b, size_t n)
{
    CHECK_EQ(rcnode_dec_tans(b, n, &s_ans), RCNODE_OK);
    ++s_answers;
}

const node_srv_view_t *node_srv_link_own(void) { return &s_view; }

void node_srv_link_poll_now(node_srv_row_t row) { (void)row; }

node_srv_pw_why_t node_srv_link_gate(uint32_t now)
{
    (void)now;
    return NODE_SRV_PW_OK;
}

bool node_srv_link_off_keeps(uint16_t what)
{
    s_asked = what;
    return s_off_here;
}

void node_srv_link_powers(void) { nsg_began(&s_grant); }

ntun_x_t node_srv_link_xchg(const link_msg_t *req, link_msg_t *reply,
                            bool (*live)(void))
{
    CHECK(live());
    ++s_xchg;
    s_open = s_grant.began;
    *reply = *req;
    reply->op = LINK_OP_ACK;
    return NTUN_X_ANSWERED;
}

/* ----------------------------------------------------------- the batches */

/** @brief A batch of one WRITE of register 0.
 *  @param page the page  @param cmd the command  @return the batch */
static rcnode_tun_t one_write(uint8_t page, uint16_t cmd)
{
    link_msg_t m;
    memset(&m, 0, sizeof m);
    m.op = LINK_OP_WRITE;
    m.page = page;
    m.count = 1u;
    m.seq = 1u;
    m.regs[0] = cmd;
    link_can_frame_t f[LINK_CAN_MAX_FRAMES];
    rcnode_tun_t b;
    memset(&b, 0, sizeof b);
    b.tag = 42u;
    b.n = 1u;
    CHECK_EQ(link_can_encode(&m, f, LINK_CAN_MAX_FRAMES), 1u);
    b.f[0].id = f[0].id;
    b.f[0].dlc = f[0].dlc;
    memcpy(b.f[0].data, f[0].data, 8u);
    return b;
}

/** @brief A fresh node, then the batch from the GATT callback to its answer.
 *  @param page the page  @param cmd the command */
static void run(uint8_t page, uint16_t cmd)
{
    const rcnode_tun_t b = one_write(page, cmd);
    memset(&s_grant, 0, sizeof s_grant);
    memset(&s_ans, 0, sizeof s_ans);
    s_xchg = 0u;
    s_answers = 0u;
    s_open = false;
    s_asked = 0u;
    node_srv_post_tun(&b);
    node_srv_tunq_pump(true, false, false);
    for (int i = 0; i < 4 && s_answers == 0u; ++i) {
        (void)node_srv_tunq_work();
    }
    CHECK_EQ(s_answers, 1u);
    CHECK_EQ(s_ans.tag, 42u);
}

/** @brief The commands that switch a session's supply on. */
static const struct {
    uint8_t  page;  /**< the family's page */
    uint16_t cmd;   /**< its command       */
} k_on[] = {
    { LINK_PAGE_KST, LINK_KST_OP_ENTER },
    { LINK_PAGE_KST, LINK_KST_OP_REBOOT },
    { LINK_PAGE_HITEC, LINK_HITEC_OP_POWER },
    { LINK_PAGE_ESC_WIRE, LINK_ESC_OP_ENTER },
    { LINK_PAGE_YGE_PROG, LINK_YGE_OP_ENTER },
};

/* The node's RUN page comes with the ON of a session, not with the ARM after
 * it or NSG_SHOW_MS later. */
TEST_CASE(a_sessions_on_opens_the_run_page_before_it_goes)
{
    s_off_here = false;
    for (size_t i = 0u; i < sizeof k_on / sizeof k_on[0]; ++i) {
        run(k_on[i].page, k_on[i].cmd);
        CHECK_EQ(s_ans.status, RCNODE_TUN_DONE);
        CHECK_EQ(s_xchg, 1u);
        CHECK(s_open);
        CHECK(s_grant.began);
        CHECK_EQ(s_asked, LINK_PW_PORT_ALL);    /* PROG is not read */
    }
}

TEST_CASE(an_off_on_the_node_keeps_the_session_off_and_the_page_shut)
{
    s_off_here = true;
    for (size_t i = 0u; i < sizeof k_on / sizeof k_on[0]; ++i) {
        run(k_on[i].page, k_on[i].cmd);
        CHECK_EQ(s_ans.status, RCNODE_TUN_CLOSED);
        CHECK_EQ(s_xchg, 0u);
        CHECK(!s_grant.began);
    }
    s_off_here = false;
}

TEST_CASE(a_command_that_switches_nothing_on_opens_no_page)
{
    s_off_here = false;
    run(LINK_PAGE_KST, LINK_KST_OP_LEAVE);
    CHECK_EQ(s_ans.status, RCNODE_TUN_DONE);
    CHECK_EQ(s_xchg, 1u);
    CHECK(!s_open);
    CHECK(!s_grant.began);
}

TEST_CASE(a_batch_that_finds_the_mailbox_full_is_busy)
{
    const rcnode_tun_t b = one_write(LINK_PAGE_KST, LINK_KST_OP_ENTER);
    s_answers = 0u;
    s_xchg = 0u;
    node_srv_post_tun(&b);
    CHECK_EQ(s_answers, 0u);
    node_srv_post_tun(&b);
    CHECK_EQ(s_answers, 1u);
    CHECK_EQ(s_ans.status, RCNODE_TUN_BUSY);
    /* The link gone: the one that waits is dropped, nothing goes. */
    node_srv_tunq_pump(false, false, false);
    CHECK(!node_srv_tunq_work());
    CHECK_EQ(s_xchg, 0u);
}

int main(void)
{
    RUN(a_sessions_on_opens_the_run_page_before_it_goes);
    RUN(an_off_on_the_node_keeps_the_session_off_and_the_page_shut);
    RUN(a_command_that_switches_nothing_on_opens_no_page);
    RUN(a_batch_that_finds_the_mailbox_full_is_busy);
    return test_summary("node_srv_tunq");
}
