/**
 * @file failsafe_rig.h
 * @brief A panel's safety line, link and STOP against an IOmcu's gate and its
 *        two supplies, on a 1ms clock: the shared code of both ends, no
 *        stand-in for a rule.
 *
 * The IOmcu passes once a millisecond as firmware/iomcu/src/main.c does: a
 * request, safety_gate_step(), the output bank, then the SUPPLY and the
 * PROG_SUPPLY page with safety_gate_supply_ok().  The panel passes every 5ms:
 * touch, the heartbeat, the arming policy, STOP's reset, and a poll of STATUS
 * every 50ms while the link is up.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "arming.h"
#include "greatest.h"
#include "heartbeat.h"
#include "link_dev.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_control.h"
#include "link_pages_status.h"
#include "link_pages_supply.h"
#include "outputs.h"
#include "outputs_pages.h"
#include "pdmini.h"
#include "prog_supply.h"
#include "safety_gate.h"
#include "stop_latch.h"
#include "supply_page.h"

/** @brief The IOmcu. */
static struct {
    uint16_t        control[LINK_CT_COUNT]; /**< the CONTROL page          */
    link_dev_t      dev;                    /**< the link's end            */
    heartbeat_mon_t beat;                   /**< the line's monitor        */
    bool            level;                  /**< the line as last sampled  */
    outputs_t       bank;                   /**< the output bank           */
    supply_page_t   sup;                    /**< the PD mini's page        */
    pdmini_t        drv;                    /**< its driver                */
    prog_supply_t   psup;                   /**< the ports' 5V             */
    bool            psup_pin;               /**< what its pin drives       */
} io;

/** @brief The panel and the wires between the two. */
static struct {
    uint32_t        t;         /**< the clock, ms                          */
    bool            restart;   /**< the panel is down: no line, no request */
    bool            wire_open; /**< the stop button pressed or an open wire */
    heartbeat_gen_t gen;       /**< the line's generator                   */
    bool            line;      /**< the line's level at the panel          */
    arming_t        arm;       /**< the arming policy                      */
    stop_latch_t    latch;     /**< STOP's reset                           */
    uint32_t        press_ms;  /**< the latest STOP                        */
    bool            hold_req;  /**< a completed hold of STOP               */
    uint32_t        hold_ms;   /**< when it completed                      */
    unsigned        clears;    /**< CLEARs STOP's reset wrote              */
} pn;

static inline void io_control_read(void *ctx, uint8_t off, uint8_t n,
                                   uint16_t *out)
{
    (void)ctx;
    memcpy(out, &io.control[off], (size_t)n * sizeof(out[0]));
}

static inline uint8_t io_control_write(void *ctx, uint8_t off, uint8_t n,
                                       const uint16_t *in)
{
    (void)ctx;
    return safety_gate_control_write(io.control, off, n, in, &io.beat,
                                     &io.dev);
}

static inline void io_status_read(void *ctx, uint8_t off, uint8_t n,
                                  uint16_t *out)
{
    uint16_t st[LINK_ST_COUNT] = { 0 };

    (void)ctx;
    safety_gate_status(&io.beat, &io.dev, io.control, &st[LINK_ST_STATE],
                       &st[LINK_ST_FAULTS]);
    memcpy(out, &st[off], (size_t)n * sizeof(out[0]));
}

static inline void io_supply_read(void *ctx, uint8_t off, uint8_t n,
                                  uint16_t *out)
{
    (void)ctx;
    supply_page_read(&io.sup, off, n, out);
}

static inline uint8_t io_supply_write(void *ctx, uint8_t off, uint8_t n,
                                      const uint16_t *in)
{
    (void)ctx;
    return supply_page_write(&io.sup, off, n, in, &io.bank,
                             safety_gate_supply_ok(&io.beat, &io.dev));
}

static inline void io_psup_read(void *ctx, uint8_t off, uint8_t n,
                                uint16_t *out)
{
    (void)ctx;
    prog_supply_read(&io.psup, off, n, out);
}

static inline uint8_t io_psup_write(void *ctx, uint8_t off, uint8_t n,
                                    const uint16_t *in)
{
    (void)ctx;
    return prog_supply_write(&io.psup, off, n, in,
                             safety_gate_supply_ok(&io.beat, &io.dev));
}

static const link_page_t k_io_pages[] = {
    { LINK_PAGE_STATUS,      LINK_ST_COUNT, io_status_read,  NULL },
    { LINK_PAGE_CONTROL,     LINK_CT_COUNT, io_control_read, io_control_write },
    { LINK_PAGE_SUPPLY,      LINK_SP_COUNT, io_supply_read,  io_supply_write },
    { LINK_PAGE_PROG_SUPPLY, LINK_PS_COUNT, io_psup_read,    io_psup_write },
};

/** @brief One pass of the IOmcu at the clock. */
static inline void io_pass(void)
{
    const bool level = !pn.wire_open && pn.line;
    const bool edge  = level != io.level;

    io.level = level;
    const safety_gate_t g = safety_gate_step(&io.beat, edge, &io.dev,
                                             io.control, pn.t);
    outputs_arm(&io.bank, g.arm, pn.t);
    const bool ok = safety_gate_supply_ok(&io.beat, &io.dev);
    supply_page_port_frame(&io.sup, false, pn.t);
    supply_page_step(&io.sup, ok, &io.drv);
    io.drv.st.output = io.drv.want_output;
    prog_supply_port_frame(&io.psup, false, pn.t);
    io.psup_pin = prog_supply_step(&io.psup, ok);
    outputs_step(&io.bank, pn.t);
}

/** @brief One exchange of the panel's.  @return true when it was answered */
static inline bool xchg(uint8_t op, uint8_t page, uint8_t off, uint8_t n,
                        const uint16_t *in, link_msg_t *reply)
{
    link_msg_t req;

    memset(&req, 0, sizeof(req));
    memset(reply, 0, sizeof(*reply));
    req.op = op;
    req.page = page;
    req.offset = off;
    req.count = n;
    if (in != NULL) {
        memcpy(req.regs, in, (size_t)n * sizeof(in[0]));
    }
    return link_dev_dispatch(&io.dev, &req, reply, pn.t);
}

/** @brief One register of the IOmcu, read over the link. */
static inline uint16_t rd(uint8_t page, uint8_t reg)
{
    link_msg_t r;

    CHECK(xchg(LINK_OP_READ, page, reg, 1u, NULL, &r));
    CHECK_EQ(r.op, LINK_OP_DATA);
    return r.regs[0];
}

/** @brief STATUS's fault bitmap. */
static inline uint16_t faults(void)
{
    return rd(LINK_PAGE_STATUS, LINK_ST_FAULTS);
}

/** @brief The PD mini's ON at 5.00V and 1.000A.  @return 0, or the refusal */
static inline uint16_t pd_ask_on(void)
{
    static const uint16_t k_on[3] = { 1u, 5000u, 1000u };
    link_msg_t r;

    CHECK(xchg(LINK_OP_WRITE, LINK_PAGE_SUPPLY, LINK_SP_OUTPUT, 3u, k_on, &r));
    return r.op == LINK_OP_ACK ? 0u : r.regs[0];
}

/** @brief The ports' 5V ON.  @return 0, or the refusal */
static inline uint16_t p5_ask_on(void)
{
    static const uint16_t k_on[1] = { 1u };
    link_msg_t r;

    CHECK(xchg(LINK_OP_WRITE, LINK_PAGE_PROG_SUPPLY, LINK_PS_OUTPUT, 1u, k_on,
               &r));
    return r.op == LINK_OP_ACK ? 0u : r.regs[0];
}

static inline void pn_read_in(void *ctx, stop_latch_in_t *in)
{
    (void)ctx;
    in->now_ms      = pn.t;
    in->pressed     = arming_pressed_count(&pn.arm);
    in->press_ms    = pn.press_ms;
    in->held        = arming_held(&pn.arm);
    in->link_up     = true;
    in->supply_page = true;
    in->prog_page   = true;
}

static inline bool pn_read(void *ctx, uint8_t page, uint8_t reg, uint16_t *out)
{
    (void)ctx;
    *out = rd(page, reg);
    return true;
}

static inline void pn_resume(void *ctx)
{
    (void)ctx;
    arming_stop_release(&pn.arm);
}

static inline void pn_clear(void *ctx)
{
    static const uint16_t k_magic[1] = { LINK_CLEAR_MAGIC };
    link_msg_t r;

    (void)ctx;
    ++pn.clears;
    CHECK(xchg(LINK_OP_WRITE, LINK_PAGE_CONTROL, LINK_CT_CLEAR, 1u, k_magic,
               &r));
    CHECK_EQ(r.op, LINK_OP_ACK);
}

/** @brief The panel's part of a start: nothing latched, nothing armed. */
static inline void pn_boot(void)
{
    stop_latch_in_t in;

    pn.restart = false;
    heartbeat_gen_init(&pn.gen);
    arming_init(&pn.arm, pn.t, HEARTBEAT_SETTLE_MS);
    arming_touch_seen(&pn.arm, pn.t);
    memset(&in, 0, sizeof(in));
    pn_read_in(NULL, &in);
    stop_latch_init(&pn.latch, &in);
}

/** @brief One pass of the panel at the clock. */
static inline void pn_pass(void)
{
    static const stop_latch_io_t k_io = { NULL, pn_read, pn_resume, pn_clear,
                                          pn_read_in };
    stop_latch_in_t in;

    arming_touch_seen(&pn.arm, pn.t);
    (void)arming_step(&pn.arm, pn.t);
    memset(&in, 0, sizeof(in));
    pn_read_in(NULL, &in);
    in.hold_done = pn.hold_req;
    in.hold_ms   = pn.hold_ms;
    pn.hold_req  = false;
    CHECK(stop_latch_run(&pn.latch, &in, &k_io) != STOP_LATCH_GIVE_UP);
    if (pn.t % 50u == 0u) {
        (void)faults();
    }
}

/** @brief Both ends run for @p ms. */
static inline void run_ms(uint32_t ms)
{
    while (ms-- > 0u) {
        ++pn.t;
        if (!pn.restart) {
            pn.line = heartbeat_gen_step(&pn.gen, pn.t,
                                         arming_heartbeat(&pn.arm, pn.t));
            if (pn.t % 5u == 0u) {
                pn_pass();
            }
        }
        io_pass();
    }
}

/** @brief The panel restarts: silent for 300ms, then up for 1000ms. */
static inline void panel_restart(void)
{
    pn.restart = true;
    run_ms(300u);
    pn_boot();
    run_ms(1000u);
}

/** @brief A bench both of whose ends are up, everything off: the PD mini
 *         wired, the ports' 5V fitted. */
static inline void bench_up(void)
{
    static const uint16_t k_wiring[4] = { 1u, 8u, 9u, 1u };

    memset(&io, 0, sizeof(io));
    memset(&pn, 0, sizeof(pn));
    pn.t = 1000u;
    outputs_init(&io.bank, pn.t);
    link_dev_init(&io.dev, k_io_pages,
                  (uint8_t)(sizeof(k_io_pages) / sizeof(k_io_pages[0])), NULL,
                  pn.t);
    heartbeat_mon_init(&io.beat);
    supply_page_init(&io.sup);
    pdmini_init(&io.drv, NULL, 0u);
    io.drv.answered = true;
    io.drv.state_known = true;
    io.drv.st.online = true;
    CHECK_EQ(supply_page_write(&io.sup, LINK_SP_ENABLE, 4u, k_wiring, &io.bank,
                               true), 0u);
    prog_supply_init(&io.psup, 21u, PROG_SUPPLY_CARRIER_MV);
    pn_boot();
    run_ms(1000u);
    CHECK_EQ(faults(), 0u);
}

/** @brief A tap on STOP, then STOP held 2s, and the 1000ms after it. */
static inline void stop_then_hold_2s(void)
{
    arming_stop_pressed(&pn.arm);
    pn.press_ms = pn.t;
    run_ms(300u);
    CHECK(arming_held(&pn.arm));
    /* The hold's own press is a STOP as well. */
    arming_stop_pressed(&pn.arm);
    pn.press_ms = pn.t;
    run_ms(2000u);
    pn.hold_req = true;
    pn.hold_ms  = pn.t;
    run_ms(1000u);
}
