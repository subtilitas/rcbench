/**
 * @file
 * @brief The fixture of the RX_CTL page's host suites (test_rx_port.c and
 *         test_rx_port_prop.c): the hooks of rx_port_hw_t on a model that keeps
 *         the events the line received, the clock and the page's registers.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <string.h>

#include "greatest.h"

#include "link_pages_rx.h"
#include "rx_port.h"
#include "safety_gate.h"

/** A helper not every suite of the rig calls. */
#define RIG_MAY_GO_UNUSED __attribute__((unused))

#define PORTS 4u
#define MS 1u

static rx_port_t g_p;

/* The hooks' side. */
static struct {
    uint8_t  pin[PORTS];       /* each port's pin, RX_PORT_NO_PIN none */
    bool     take_ok;
    bool     give_refused;
    int      takes, gives, reforms;
    bool     reform_fails;       /* the reformat hook finds no line */
    uint8_t  last_port, last_pin, last_bus;
    bool     listen;
    int      listens, parks;
    rxu_ev_t ev[8192];
    unsigned n_ev, rd;
    bool     lost_next;
    uint32_t now_us;
    uint32_t ppm;
    bool     quiesce_fails;    /* the quiesce hook says an entry did not arrive */
    int      quiesces;
    char     ops[256];         /* Q quiesce, P pull, L park, since fresh() */
    unsigned n_ops;
} h;

static RIG_MAY_GO_UNUSED void op_log(char c)
{
    if (h.n_ops + 1u < sizeof(h.ops)) {
        h.ops[h.n_ops++] = c;
        h.ops[h.n_ops] = '\0';
    }
}

static uint32_t now_ms;
static uint16_t seq;

static RIG_MAY_GO_UNUSED uint8_t hk_pin(void *ctx, uint8_t port)
{
    (void)ctx;
    return port < PORTS ? h.pin[port] : RX_PORT_NO_PIN;
}

static RIG_MAY_GO_UNUSED bool hk_take(void *ctx, uint8_t port, uint8_t pin, uint8_t bus)
{
    (void)ctx;
    ++h.takes;
    h.last_port = port;
    h.last_pin = pin;
    h.last_bus = bus;
    return h.take_ok;
}

static RIG_MAY_GO_UNUSED bool hk_give(void *ctx)
{
    (void)ctx;
    ++h.gives;
    return !h.give_refused;
}

static RIG_MAY_GO_UNUSED bool hk_reformat(void *ctx, uint8_t bus)
{
    (void)ctx;
    ++h.reforms;
    h.last_bus = bus;
    return !h.reform_fails;
}

static RIG_MAY_GO_UNUSED void hk_listen(void *ctx, bool on)
{
    (void)ctx;
    h.listen = on;
    if (on) {
        ++h.listens;
    } else {
        ++h.parks;
        op_log('L');
    }
}

static RIG_MAY_GO_UNUSED bool hk_quiesce(void *ctx)
{
    (void)ctx;
    ++h.quiesces;
    op_log('Q');
    return !h.quiesce_fails;
}

static RIG_MAY_GO_UNUSED size_t hk_pull(void *ctx, rxu_ev_t *out, size_t max, bool *lost)
{
    size_t n = 0;

    (void)ctx;
    op_log('P');
    *lost = h.lost_next;
    h.lost_next = false;
    while (n < max && h.rd < h.n_ev) {
        out[n++] = h.ev[h.rd++];
    }
    return n;
}

static RIG_MAY_GO_UNUSED uint32_t hk_now_us(void *ctx)
{
    (void)ctx;
    return h.now_us;
}

static RIG_MAY_GO_UNUSED uint32_t hk_ppm(void *ctx)
{
    (void)ctx;
    return h.ppm;
}

static RIG_MAY_GO_UNUSED rx_port_hw_t hw(void)
{
    rx_port_hw_t x;

    memset(&x, 0, sizeof(x));
    x.ports = PORTS;
    x.pin = hk_pin;
    x.take = hk_take;
    x.give = hk_give;
    x.reformat = hk_reformat;
    x.listen = hk_listen;
    x.quiesce = hk_quiesce;
    x.pull = hk_pull;
    x.now_us = hk_now_us;
    x.err_ppm = hk_ppm;
    return x;
}

static RIG_MAY_GO_UNUSED void fresh(void)
{
    const rx_port_hw_t x = hw();

    memset(&h, 0, sizeof(h));
    h.pin[0] = 0u;
    h.pin[1] = 13u;
    h.pin[2] = 14u;
    h.pin[3] = 15u;
    h.take_ok = true;
    h.ppm = 16u;
    now_ms = 1000u;
    seq = 0u;
    CHECK(rx_port_init(&g_p, &x));
    rx_port_step(&g_p, true, false, now_ms);
}

static RIG_MAY_GO_UNUSED uint16_t reg(unsigned r)
{
    uint16_t v = 0u;

    rx_port_read(&g_p, (uint8_t)r, 1u, &v);
    return v;
}

static RIG_MAY_GO_UNUSED unsigned refusal(void)
{
    return reg(LINK_RC_RESULT) >> 8;
}

static RIG_MAY_GO_UNUSED unsigned result(void)
{
    return reg(LINK_RC_RESULT) & 0xFFu;
}

static RIG_MAY_GO_UNUSED uint8_t cmd(link_rx_op_t op, unsigned port, unsigned bus)
{
    const uint16_t f[4] = { (uint16_t)op, (uint16_t)(seq + 1u),
                            (uint16_t)port, (uint16_t)bus };
    const uint8_t nack = rx_port_write(&g_p, 0u, 4u, f, now_ms);

    if (nack == 0u) {
        seq = (uint16_t)(seq + 1u);
    }
    return nack;
}

/* One pass of the main loop, @p ms later. */
static RIG_MAY_GO_UNUSED void pass(unsigned ms, bool safe, bool stop)
{
    for (unsigned i = 0; i < ms; ++i) {
        ++now_ms;
        h.now_us += 1000u;
        rx_port_step(&g_p, safe, stop, now_ms);
    }
}

static RIG_MAY_GO_UNUSED void run(unsigned ms)
{
    pass(ms, true, false);
}

static RIG_MAY_GO_UNUSED void ev_add(uint32_t stamp, uint8_t b, uint8_t flags)
{
    CHECK(h.n_ev < sizeof(h.ev) / sizeof(h.ev[0]));
    h.ev[h.n_ev].stamp_us = stamp;
    h.ev[h.n_ev].byte = b;
    h.ev[h.n_ev].flags = flags;
    ++h.n_ev;
}

static RIG_MAY_GO_UNUSED void open_sbus(unsigned port)
{
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, port, RXU_BUS_SBUS), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
}

/* The block RX_DATA shows. */
static RIG_MAY_GO_UNUSED uint16_t data(uint16_t *regs)
{
    rx_port_data_read(&g_p, 0u, LINK_RD_COUNT, regs);
    return regs[0];
}

/* Byte @p i of the block the registers carry. */
static RIG_MAY_GO_UNUSED unsigned blk(const uint16_t *regs, unsigned i)
{
    return (regs[1u + i / 2u] >> ((i % 2u) * 8u)) & 0xFFu;
}

