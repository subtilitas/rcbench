/**
 * @file
 * @brief The IOmcu's receiver pages as its main loop serves them: the receiver
 *         line (rx_port.c on the hooks of rx_port_rig.h), the line's decoder,
 *         the pass-through and the two pages of the newest frame, behind
 *         link_dev_dispatch(), so a window past a page or past 32 registers is
 *         refused as on the wire.
 *
 * test_rx_frames_page.c uses it.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "rx_port_rig.h"

#include "crsf.h"
#include "link_dev.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_rx.h"
#include "outputs.h"
#include "rx_frame_page.h"
#include "rx_pass.h"
#include "sumd.h"

static outputs_t       g_bank;
static rx_pass_t       g_pass;
static rx_frame_page_t g_fp;
static link_dev_t      g_dev;

static void dv_ctl_read(void *c, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)c;
    rx_port_read(&g_p, off, n, out);
}

static uint8_t dv_ctl_write(void *c, uint8_t off, uint8_t n, const uint16_t *in)
{
    const uint8_t nack = rx_pass_rx_ctl_write(&g_pass, &g_p, off, n, in, now_ms);

    (void)c;
    rx_pass_step(&g_pass, rx_port_state(&g_p) == LINK_RX_RUN, now_ms);
    rx_frame_page_line(&g_fp, &g_p, now_ms);
    return nack;
}

static void dv_data_read(void *c, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)c;
    rx_port_data_read(&g_p, off, n, out);
}

static void dv_pass_read(void *c, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)c;
    rx_pass_read(&g_pass, off, n, out, now_ms);
}

static uint8_t dv_pass_write(void *c, uint8_t off, uint8_t n, const uint16_t *in)
{
    const rx_pass_ctx_t x = {
        .armed = false, .line_run = rx_port_state(&g_p) == LINK_RX_RUN,
        .bus = g_p.bus
    };

    (void)c;
    return rx_pass_write(&g_pass, off, n, in, &x, now_ms);
}

static void dv_frame_read(void *c, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)c;
    rx_frame_page_read(&g_fp, off, n, out, now_ms);
}

static void dv_fraw_read(void *c, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)c;
    rx_frame_page_raw_read(&g_fp, off, n, out);
}

static const link_page_t k_dev_pages[] = {
    { LINK_PAGE_RX_CTL,   LINK_RC_COUNT,  dv_ctl_read,   dv_ctl_write },
    { LINK_PAGE_RX_DATA,  LINK_RD_COUNT,  dv_data_read,  NULL },
    { LINK_PAGE_RX_PASS,  LINK_RP_COUNT,  dv_pass_read,  dv_pass_write },
    { LINK_PAGE_RX_FRAME, LINK_RF_COUNT,  dv_frame_read, NULL },
    { LINK_PAGE_RX_FRAW,  LINK_RFW_COUNT, dv_fraw_read,  NULL },
};

/* An image that decodes frames, or with @p frames false one that serves the
 * other pages only (SENSE_TRACE). */
static void dev_fresh(bool frames)
{
    rx_port_hw_t x = hw();

    fresh();
    x.frames = frames;
    CHECK(rx_port_init(&g_p, &x));
    outputs_init(&g_bank, now_ms);
    rx_pass_init(&g_pass, &g_bank);
    rx_frame_page_init(&g_fp, &g_pass.mem);
    rx_port_tap(&g_p, rx_frames_tap, rx_frames_tap_lost, &g_pass.mem);
    link_dev_init(&g_dev, k_dev_pages,
                  (uint8_t)(sizeof(k_dev_pages) / sizeof(k_dev_pages[0])),
                  NULL, now_ms);
    link_dev_clear_failsafe(&g_dev, now_ms);
    rx_port_step(&g_p, true, false, now_ms);
    rx_frame_page_line(&g_fp, &g_p, now_ms);
}

/* @p ms passes of the main loop; @p stop parks the line. */
static void dev_run(unsigned ms, bool stop)
{
    for (unsigned i = 0u; i < ms; ++i) {
        ++now_ms;
        h.now_us += 1000u;
        rx_port_step(&g_p, true, stop, now_ms);
        rx_pass_step(&g_pass, rx_port_state(&g_p) == LINK_RX_RUN, now_ms);
        rx_frame_page_line(&g_fp, &g_p, now_ms);
        if (h.rd == h.n_ev) {
            h.rd = h.n_ev = 0u;
        }
    }
}

static link_msg_t dev_ask(uint8_t op, uint8_t page, uint8_t off, uint8_t n,
                          const uint16_t *in, uint8_t number)
{
    link_msg_t q, a;

    memset(&q, 0, sizeof(q));
    memset(&a, 0, sizeof(a));
    q.op = op;
    q.page = page;
    q.offset = off;
    q.count = n;
    q.seq = number;
    if (in != NULL) {
        memcpy(q.regs, in, (size_t)n * sizeof(in[0]));
    }
    CHECK(link_dev_dispatch(&g_dev, &q, &a, now_ms));
    return a;
}

/* A read as the panel makes it: 16 registers, then the held rest. */
static void dev_read(uint8_t page, uint8_t off, uint8_t n, uint16_t *out)
{
    const uint8_t first = n < LINK_READ_REGS_MAX ? n : (uint8_t)LINK_READ_REGS_MAX;
    link_msg_t a = dev_ask(LINK_OP_READ, page, off, first, NULL, 0u);

    CHECK_EQ(a.op, LINK_OP_DATA);
    memcpy(out, a.regs, (size_t)first * sizeof(out[0]));
    if (n > first) {
        a = dev_ask(LINK_OP_READ_HELD, page, (uint8_t)(off + first),
                    (uint8_t)(n - first), NULL, 0u);
        CHECK_EQ(a.op, LINK_OP_DATA);
        memcpy(out + first, a.regs, (size_t)(n - first) * sizeof(out[0]));
    }
}

/* A command of RX_CTL; returns the refusal. */
static unsigned dev_cmd(link_rx_op_t op, uint16_t bus)
{
    const uint16_t f[4] = { (uint16_t)op, (uint16_t)(g_p.seq + 1u), 1u, bus };
    const link_msg_t a = dev_ask(LINK_OP_WRITE, LINK_PAGE_RX_CTL, 0u, 4u, f, 0u);

    CHECK_EQ(a.op, LINK_OP_ACK);
    return refusal();
}

/* Bytes on the line, taken in the next pass. */
static void dev_say(const uint8_t *b, size_t n, uint8_t flags_of_first)
{
    for (size_t i = 0u; i < n; ++i) {
        ev_add(h.now_us + 1u + (uint32_t)i * 24u, b[i],
               i == 0u ? flags_of_first : 0u);
    }
}

/* A CRSF channels frame whose channel k is count @p base + k: 26 bytes. */
static size_t crsf_rc(uint16_t base, uint8_t *out)
{
    uint16_t t[CRSF_CHANNELS];
    uint8_t p[22];

    for (unsigned k = 0u; k < CRSF_CHANNELS; ++k) {
        t[k] = (uint16_t)(base + k);
    }
    crsf_pack_channels(t, p);
    return crsf_encode(CRSF_TYPE_RC, p, sizeof(p), out, CRSF_FRAME_MAX);
}

/* A SUMD frame of @p n channels, channel k at @p us + k. */
static size_t sumd_ch(uint16_t us, unsigned n, bool failsafe, uint8_t *out)
{
    sumd_frame_t f;

    memset(&f, 0, sizeof(f));
    f.n = (uint8_t)n;
    f.failsafe = failsafe;
    for (unsigned k = 0u; k < n; ++k) {
        f.value[k] = sumd_from_us((uint16_t)(us + k));
    }
    return sumd_encode(&f, out, SUMD_FRAME_MAX);
}
