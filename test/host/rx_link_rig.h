/**
 * @file
 * @brief The rig of the receiver bus tests: the IOmcu's page (rx_port.c) behind
 *         a fake line, the panel's link module (rx_link.c), a pass of the page
 *         every millisecond and a pass of the panel every g_panel_ms (5ms
 *         unless a case sets it).
 *
 * The page decodes frames too (rx_frame_page.c); the panel asks for them only
 * after rig_frames_cap().  Included by the test_rx_link*.c suites.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RX_LINK_RIG_H
#define RX_LINK_RIG_H

#include <string.h>

#include "greatest.h"

#include "link_window.h"
#include "analyser_screen.h"
#include "link_pages_rx.h"
#include "rx_frame_page.h"
#include "rx_link.h"
#include "rx_port.h"
#include "rxbus_set.h"
#include "rxu_block.h"
#include "safety_gate.h"
#include "settings.h"
#include "ui_text.h"
#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_version.h"

#define PORTS 4u

/* The wire's record flags are the module's. */
_Static_assert(RX_LINK_F_PARITY == RXU_F_PARITY, "parity");
_Static_assert(RX_LINK_F_FRAMING == RXU_F_FRAMING, "framing");
_Static_assert(RX_LINK_F_LOST == RXU_F_LOST, "lost");
_Static_assert(RX_LINK_F_CONT == RXU_F_CONT, "cont");
_Static_assert(RX_LINK_F_DROP == RXU_F_DROP, "drop");

static rx_port_t g_p;
static rx_link_t g_l;
static rx_frames_t g_dec;
static rx_frame_page_t g_fpage;
static unsigned g_can;    /* CAN frames of the exchanges, requests and answers */
static rxbus_set_t g_set;
static rxbus_t *g_bus;

static struct {
    uint8_t  pin[PORTS];
    bool     take_ok;
    int      takes;
    uint8_t  last_port, last_bus;
    uint8_t  take_log[64];   /* the bus of every OPEN taken, in order */
    unsigned n_take;
    unsigned reforms, gives;   /* REFORMATs taken, pins given back */
    unsigned pwm_windows;      /* pins given back with the port's PWM armed: a pulse can follow */
    unsigned pwm_pulses;       /* passes the page was FREE after a first open, the port's PWM armed */
    bool     pwm_armed, opened;
    bool     reform_ok;
    rxu_ev_t ev[4096];
    unsigned n_ev, rd;
    bool     lost_next;
    uint32_t now_us;
} h;

static uint32_t now_ms;
static bool g_deaf;       /* the IOmcu answers nothing */
static bool g_safe, g_stop;
static int g_no_ack;      /* ACK writes to swallow */
static bool g_bad_page;   /* a board that refuses both pages */
static unsigned g_drop;   /* exchanges to leave unanswered, from the next */
static unsigned g_exch;   /* exchanges made */
static unsigned g_data;   /* of them, reads of RX_DATA and acknowledgements */
static unsigned g_panel_ms = 5u; /* the panel's pass, ms */

static uint8_t hk_pin(void *c, uint8_t port)
{
    (void)c;
    return port < PORTS ? h.pin[port] : RX_PORT_NO_PIN;
}

static bool hk_take(void *c, uint8_t port, uint8_t pin, uint8_t bus)
{
    (void)c;
    (void)pin;
    ++h.takes;
    h.last_port = port;
    h.last_bus = bus;
    if (h.n_take < sizeof(h.take_log)) {
        h.take_log[h.n_take++] = bus;
    }
    return h.take_ok;
}

static bool hk_reformat(void *c, uint8_t bus)
{
    (void)c;
    ++h.reforms;
    h.last_bus = bus;
    if (h.n_take < sizeof(h.take_log)) {
        h.take_log[h.n_take++] = bus;
    }
    return h.reform_ok;
}

static bool hk_give(void *c)
{
    (void)c;
    ++h.gives;
    if (h.pwm_armed) {
        ++h.pwm_windows;
    }
    return true;
}

static void hk_listen(void *c, bool on)
{
    (void)c;
    (void)on;
}

static size_t hk_pull(void *c, rxu_ev_t *out, size_t max, bool *lost)
{
    size_t n = 0;

    (void)c;
    *lost = h.lost_next;
    h.lost_next = false;
    while (n < max && h.rd < h.n_ev && h.ev[h.rd].stamp_us <= h.now_us) {
        out[n++] = h.ev[h.rd++];
    }
    return n;
}

static uint32_t hk_now_us(void *c)
{
    (void)c;
    return h.now_us;
}

static uint32_t hk_ppm(void *c)
{
    (void)c;
    return 0u;
}

static unsigned g_drop_cmd;    /* REFORMATs to lose before the page sees them */
static unsigned g_lose_reply;  /* exchanges the IOmcu executes and whose answer is lost */

/* The CAN frames an exchange costs: 4 registers a frame; a read past 16
 * registers is two exchanges (link_read_split()). */
static unsigned can_frames(const rx_link_xfer_t *x)
{
    const unsigned n = x->n;

    if (x->write || n <= 16u) {
        return 1u + (n + 3u) / 4u;
    }
    return 1u + 4u + 1u + (n - 16u + 3u) / 4u;
}

static int xchg_exec(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    (void)ctx;
    ++g_exch;
    g_can += can_frames(x);
    if (!link_window_ok(x->off, x->n)) {
        return RX_LINK_NO_ANSWER;
    }
    if (x->page == LINK_PAGE_RX_DATA
        || (x->write && x->page == LINK_PAGE_RX_CTL
            && x->off == LINK_RC_W_ACK)) {
        ++g_data;
    }
    if (g_drop > 0u) {
        --g_drop;
        return RX_LINK_NO_ANSWER;
    }
    if (g_deaf) {
        return RX_LINK_NO_ANSWER;
    }
    if (g_bad_page) {
        return (int)LINK_NACK_BAD_PAGE;
    }
    if (x->write) {
        if (x->page == LINK_PAGE_RX_CTL && x->off == LINK_RC_W_CMD
            && x->regs[0] == (uint16_t)LINK_RX_OP_REFORMAT && g_drop_cmd > 0u) {
            --g_drop_cmd;
            return RX_LINK_NO_ANSWER;
        }
        if (x->page == LINK_PAGE_RX_CTL && x->off == LINK_RC_W_ACK
            && g_no_ack > 0) {
            --g_no_ack;
            return RX_LINK_NO_ANSWER;
        }
        {
            const int nack = (int)rx_port_write(&g_p, x->off, x->n, x->regs,
                                                now_ms);

            rx_frame_page_line(&g_fpage, &g_p, now_ms);
            return nack;
        }
    }
    if (x->page == LINK_PAGE_RX_FRAME) {
        rx_frame_page_read(&g_fpage, x->off, x->n, regs, now_ms);
        return RX_LINK_ACK;
    }
    if (x->page == LINK_PAGE_RX_FRAW) {
        rx_frame_page_raw_read(&g_fpage, x->off, x->n, regs);
        return RX_LINK_ACK;
    }
    if (x->page == LINK_PAGE_RX_DATA) {
        rx_port_data_read(&g_p, x->off, x->n, regs);
    } else {
        rx_port_read(&g_p, x->off, x->n, regs);
    }
    return RX_LINK_ACK;
}

static int xchg(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    const int r = xchg_exec(ctx, x, regs);

    if (g_lose_reply > 0u && r == RX_LINK_ACK) {
        --g_lose_reply;
        return RX_LINK_NO_ANSWER;
    }
    return r;
}

/* The port's PWM against the page: once the page has held the pin, a pass
 * with the page FREE and the port's PWM armed puts pulses on the receiver's
 * signal line.  A held page (RUN, STOPPED, NOT_BACK) puts none. */
static void rig_pwm_tick(void)
{
    if (rx_port_state(&g_p) != LINK_RX_FREE) {
        h.opened = true;
    } else if (h.opened && h.pwm_armed) {
        ++h.pwm_pulses;
    }
}

static void rig_fresh(rxbus_id_t id)
{
    const rx_port_hw_t x = {
        .ports = PORTS, .pin = hk_pin, .take = hk_take, .give = hk_give, .reformat = hk_reformat,
        .listen = hk_listen, .pull = hk_pull, .now_us = hk_now_us,
        .err_ppm = hk_ppm, .frames = true,
    };

    memset(&h, 0, sizeof(h));
    h.pin[0] = 0u;
    h.pin[1] = 13u;
    h.pin[2] = 14u;
    h.pin[3] = 15u;
    h.take_ok = true;
    h.reform_ok = true;
    now_ms = 1000u;
    g_deaf = false;
    g_safe = true;
    g_stop = false;
    g_no_ack = 0;
    g_bad_page = false;
    g_drop = 0u;
    g_lose_reply = 0u;
    g_drop_cmd = 0u;
    g_exch = 0u;
    g_data = 0u;
    g_panel_ms = 5u;
    g_can = 0u;
    CHECK(rx_port_init(&g_p, &x));
    rx_frames_init(&g_dec);
    rx_frame_page_init(&g_fpage, &g_dec);
    rx_port_tap(&g_p, rx_frames_tap, rx_frames_tap_lost, &g_dec);
    rxbus_set_init(&g_set);
    g_bus = rxbus_set_get(&g_set, id);
    rx_link_init(&g_l, g_bus);
    rx_link_came_up(&g_l, LINK_PROTOCOL_MINOR, LINK_CAP_RECEIVER);
    rx_port_step(&g_p, true, false, now_ms);
}

/* The IOmcu reports that it decodes SUMD and CRSF itself. */
__attribute__((unused)) static void rig_frames_cap(void)
{
    rx_link_came_up(&g_l, LINK_PROTOCOL_MINOR,
                    LINK_CAP_RECEIVER | LINK_CAP_RX_FRAMES);
}

/* One ms of both ends: the IOmcu's pass, and every g_panel_ms-th the
 * panel's. */
static void ms(unsigned n)
{
    for (unsigned i = 0; i < n; ++i) {
        ++now_ms;
        h.now_us += 1000u;
        rx_port_step(&g_p, g_safe, g_stop, now_ms);
        rx_frame_page_line(&g_fpage, &g_p, now_ms);
        rig_pwm_tick();
        if (now_ms % g_panel_ms == 0u) {
            (void)rx_link_service(&g_l, now_ms, xchg, NULL);
        }
    }
}

__attribute__((unused)) static rx_link_feed_t feed(void)
{
    rx_link_feed_t f;

    rx_link_feed(&g_l, now_ms, &f);
    return f;
}

/* test_rx_link_auto.c opens the line through the control task's pass. */
__attribute__((unused)) static void open_line(unsigned port)
{
    rx_link_want(&g_l, true, (uint8_t)port, g_bus);
    ms(40u);
}


#endif /* RX_LINK_RIG_H */
