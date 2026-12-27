/**
 * @file
 * @brief The RX_CTL page beside the YGE_PROG page, each told what the other
 *         holds as firmware/iomcu/src/iomcu.h's ports_exclusive() tells them: a
 *         held receiver line refuses every port of YGE_PROG, a YGE_PROG session
 *         refuses every port of RX_CTL, in each direction OPEN is refused with
 *         HELD and nothing is taken, and after the CLOSE of the one the other
 *         opens.
 *
 * Neither page holds ARM for the other, and the receiver's port is not a quiet
 * port.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_pages_rx.h"
#include "link_pages_yge.h"
#include "yge_port_rig.h"

#include "rx_port.h"

static rx_port_t g_rx;
static struct {
    int takes, gives;
    bool listen;
} rxh;

static uint8_t rx_pin(void *ctx, uint8_t port)
{
    (void)ctx;
    return port < 4u ? (uint8_t)(10u + port) : RX_PORT_NO_PIN;
}

static bool rx_take(void *ctx, uint8_t port, uint8_t pin, uint8_t bus)
{
    (void)ctx;
    (void)port;
    (void)pin;
    (void)bus;
    ++rxh.takes;
    return true;
}

static bool rx_give(void *ctx)
{
    (void)ctx;
    ++rxh.gives;
    return true;
}

static bool rx_reformat(void *ctx, uint8_t bus)
{
    (void)ctx;
    (void)bus;
    return true;
}

static void rx_listen(void *ctx, bool on)
{
    (void)ctx;
    rxh.listen = on;
}

static size_t rx_pull(void *ctx, rxu_ev_t *out, size_t max, bool *lost)
{
    (void)ctx;
    (void)out;
    (void)max;
    *lost = false;
    return 0u;
}

static uint32_t rx_now(void *ctx)
{
    (void)ctx;
    return sim.us;
}

static uint32_t rx_ppm(void *ctx)
{
    (void)ctx;
    return 0u;
}

/* ports_exclusive() for these two pages and an update. */
static void exclusive(bool update)
{
    const uint8_t yge = yge_port_supply_hold(&g_p) ? 0xFFu : 0u;
    const uint8_t rx = rx_port_hold(&g_rx) ? 0xFFu : 0u;

    yge_port_other(&g_p, yge_port_others((uint8_t)rx, false, false, update, 0u));
    rx_port_other(&g_rx, rx_port_others(0u, false, yge != 0u, update, 0u));
}

static uint16_t rx_seq;

static uint8_t rx_cmd(link_rx_op_t op, unsigned port)
{
    uint16_t seq = rx_seq;
    const uint16_t f[4] = { (uint16_t)op, (uint16_t)(seq + 1u),
                            (uint16_t)port, (uint16_t)RXU_BUS_SBUS };
    const uint8_t nack = rx_port_write(&g_rx, 0u, 4u, f, now_ms());

    if (nack == 0u) {
        rx_seq = (uint16_t)(rx_seq + 1u);
    }
    exclusive(false);
    return nack;
}

static unsigned rx_refusal(void)
{
    uint16_t v = 0u;

    rx_port_read(&g_rx, (uint8_t)LINK_RC_RESULT, 1u, &v);
    return v >> 8;
}

static void both_fresh(void)
{
    const rx_port_hw_t hw = {
        .ports = 4u, .pin = rx_pin, .take = rx_take, .give = rx_give,
        .reformat = rx_reformat, .listen = rx_listen, .pull = rx_pull, .now_us = rx_now,
        .err_ppm = rx_ppm,
    };

    rig_up();
    pass();
    rx_seq = 0u;
    memset(&rxh, 0, sizeof(rxh));
    CHECK(rx_port_init(&g_rx, &hw));
    rx_port_step(&g_rx, true, false, now_ms());
    exclusive(false);
}

TEST_CASE(a_held_receiver_line_refuses_every_port_of_the_yge_page)
{
    both_fresh();
    CHECK_EQ(rx_cmd(LINK_RX_OP_OPEN, 1u), 0u);
    CHECK_EQ(rx_port_state(&g_rx), LINK_RX_RUN);
    for (uint16_t port = 0u; port < 4u; ++port) {
        stage_defaults(port);
        (void)stage();
        CHECK_EQ(cmd(LINK_YGE_OP_OPEN), 0u);
        CHECK_EQ(refusal(), LINK_YGE_REF_HELD);
        CHECK_EQ(yge_port_state(&g_p), LINK_YGE_FREE);
    }
    CHECK_EQ(g.takes, 0);
    /* The receiver's CLOSE: the YGE page opens. */
    CHECK_EQ(rx_cmd(LINK_RX_OP_CLOSE, 0u), 0u);
    CHECK_EQ(rx_port_state(&g_rx), LINK_RX_FREE);
    stage_defaults(0u);
    (void)stage();
    CHECK_EQ(cmd(LINK_YGE_OP_OPEN), 0u);
    CHECK_EQ(refusal(), LINK_YGE_REF_NONE);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_STOPPING);
}

TEST_CASE(a_held_yge_session_refuses_every_port_of_the_receiver_page)
{
    both_fresh();
    stage_defaults(2u);
    (void)stage();
    CHECK_EQ(cmd(LINK_YGE_OP_OPEN), 0u);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_STOPPING);
    exclusive(false);
    for (unsigned port = 0u; port < 4u; ++port) {
        CHECK_EQ(rx_cmd(LINK_RX_OP_OPEN, port), 0u);
        CHECK_EQ(rx_refusal(), LINK_RX_REF_HELD);
        CHECK_EQ(rx_port_state(&g_rx), LINK_RX_FREE);
    }
    CHECK_EQ(rxh.takes, 0);
    /* Held by the YGE page in each state it holds a port in. */
    run_ms(100u);
    exclusive(false);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_OPEN);
    CHECK_EQ(rx_cmd(LINK_RX_OP_OPEN, 0u), 0u);
    CHECK_EQ(rx_refusal(), LINK_RX_REF_HELD);
    CHECK_EQ(cmd(LINK_YGE_OP_CLOSE), 0u);
    exclusive(false);
    CHECK_EQ(rx_cmd(LINK_RX_OP_OPEN, 0u), 0u);
    CHECK_EQ(rx_refusal(), LINK_RX_REF_NONE);
    CHECK_EQ(rx_port_state(&g_rx), LINK_RX_RUN);
}

TEST_CASE(neither_page_holds_arm_or_a_quiet_port_for_the_other)
{
    both_fresh();
    CHECK_EQ(rx_cmd(LINK_RX_OP_OPEN, 3u), 0u);
    /* The YGE page's quiet mask, which holds ARM, is empty: the receiver is
     * not a session of it. */
    CHECK_EQ(yge_port_quiet_mask(&g_p), 0u);
    CHECK_EQ(rx_port_pin_mask(&g_rx), 1u << 3);
    CHECK_EQ(yge_port_pin_mask(&g_p), 0u);
    /* An update has the bench: the receiver page is refused as well. */
    CHECK_EQ(rx_cmd(LINK_RX_OP_CLOSE, 0u), 0u);
    exclusive(true);
    CHECK_EQ(rx_cmd(LINK_RX_OP_OPEN, 3u), 0u);
    CHECK_EQ(rx_refusal(), LINK_RX_REF_HELD);
}

int main(void)
{
    RUN(a_held_receiver_line_refuses_every_port_of_the_yge_page);
    RUN(a_held_yge_session_refuses_every_port_of_the_receiver_page);
    RUN(neither_page_holds_arm_or_a_quiet_port_for_the_other);
    return test_summary("rx_port_yge");
}
