/**
 * @file node_iomcu_rig.h
 * @brief The servo node's IOmcu behind the page tunnel, for the suites that
 *        set a node port up the way an operator does: OUTPUTS' binding
 *        through rio_bind_run() and the PROG page through the tunnel, both
 *        judged by the IOmcu's own rules.
 *
 * The bank (outputs.c), the programming ports (prog_port.c), the staged
 * pages and their commit (out_stage.c) and the board's catalogue
 * (board_fix.c) are the code the IOmcu links; this file wires them as
 * firmware/iomcu/src/iomcu_pages.c does, with every pin a function holds
 * reserved.  The tunnel runs each frame on link_dev.c in order to the first
 * NACK and refuses a WRITE outside the node's allowed list
 * (node_srv_tun.c).
 *
 * nio_owners() counts what may drive a node port's pin and nio_pulse_us()
 * reads the pulse on it: 0 while quiet.
 *
 * Only static inline helpers and the state they share.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "greatest.h"

#include "board_fix.h"
#include "link_can.h"
#include "link_dev.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_bind.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_pins.h"
#include "link_pages_prog.h"
#include "link_version.h"
#include "node_srv_tun.h"
#include "out_bind.h"
#include "out_stage.h"
#include "outputs.h"
#include "outputs_pages.h"
#include "outputs_screen.h"
#include "port_ref.h"
#include "prog_port.h"
#include "rio.h"
#include "rio_bind.h"
#include "rio_prog.h"

/** @brief The IOmcu. */
typedef struct {
    outputs_t   bank;                  /**< the bank */
    prog_port_t prog;                  /**< the programming ports */
    out_stage_t stage;                 /**< the prepared pages */
    uint16_t    cfg[LINK_CC_ALL];      /**< CHAN_CFG and CHAN_CFG_HI */
    uint16_t    slots[LINK_OS_ALL];    /**< OUTPUTS and OUTPUTS_HI */
    uint16_t    board;                 /**< IDENTITY HARDWARE */
    uint16_t    minor;                 /**< IDENTITY PROTOCOL_MINOR */
    uint8_t     wire;                  /**< ports a wire page holds */
    uint8_t     nack;                  /**< the last write's answer, 0 taken */
    unsigned    prog_writes;           /**< PROG writes taken */
    unsigned    kept;                  /**< PROG writes that reach the flash */
} nio_t;

static nio_t      nio;                 /**< the IOmcu */
static link_dev_t nio_dev;             /**< its link */
static rio_t      nio_rio;             /**< the panel's remote context */
static uint32_t   nio_now;             /**< both ends' clock */
static uint32_t   nio_cost;            /**< a tunnel job's time, ms */
static unsigned   nio_jobs;            /**< jobs run */
static int        nio_end;             /**< a status the next job ends with, -1 */
static uint8_t    nio_refuse;          /**< PROG writes are refused with it, 0 none */
static void     (*nio_ms)(void);       /**< one ms more of the far end */

/** @brief The far end for @p ms ms. */
static inline void nio_run(uint32_t ms)
{
    for (uint32_t i = 0u; i < ms; ++i) {
        ++nio_now;
        outputs_step(&nio.bank, nio_now);
        if (nio_ms != NULL) {
            nio_ms();
        }
    }
}

/** @brief A page's window out of @p regs. */
static inline void nio_win(const uint16_t *regs, uint8_t off, uint8_t n,
                           uint16_t *out)
{
    memcpy(out, &regs[off], (size_t)n * sizeof(out[0]));
}

static inline void nio_id_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    uint16_t id[LINK_ID_COUNT] = { 0 };
    id[LINK_ID_PROTOCOL_MAJOR] = LINK_PROTOCOL_MAJOR;
    id[LINK_ID_PROTOCOL_MINOR] = nio.minor;
    id[LINK_ID_HARDWARE] = nio.board;
    nio_win(id, off, n, out);
}

static inline void nio_cat_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    uint16_t all[LINK_CAT_COUNT];
    outbind_board_to_regs(outbind_board(nio.board), all);
    nio_win(all, off, n, out);
}

static inline void nio_out_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    nio_win(nio.slots, off, n, out);
}

static inline void nio_out_hi_read(void *ctx, uint8_t off, uint8_t n,
                                   uint16_t *out)
{
    (void)ctx;
    nio_win(&nio.slots[LINK_OS_COUNT], off, n, out);
}

static inline void nio_cfg_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    nio_win(nio.cfg, off, n, out);
}

static inline void nio_cfg_hi_read(void *ctx, uint8_t off, uint8_t n,
                                   uint16_t *out)
{
    (void)ctx;
    nio_win(&nio.cfg[LINK_CC_COUNT], off, n, out);
}

static inline void nio_prog_read(void *ctx, uint8_t off, uint8_t n,
                                 uint16_t *out)
{
    (void)ctx;
    prog_port_read(&nio.prog, off, n, out);
}

/** @brief The IOmcu's reserve_held() and ports_apply(): every pin a port
 *         names held by its function. */
static inline void nio_hold(void)
{
    outputs_reserve_pins(&nio.bank, outbind_reserved_mask(nio.board)
                                        | prog_port_pins(&nio.prog));
    uint8_t m = 0u;
    for (uint8_t p = 0u; p < prog_port_count(&nio.prog); ++p) {
        if (prog_port_pin(&nio.prog, p) != PROG_PORT_NO_PIN) {
            m |= (uint8_t)(1u << p);
        }
    }
    prog_port_bound(&nio.prog, m);
}

static inline uint8_t nio_prog_write(void *ctx, uint8_t off, uint8_t n,
                                     const uint16_t *in)
{
    (void)ctx;
    uint16_t was[PROG_PORT_KEPT_COUNT + 1u], is[PROG_PORT_KEPT_COUNT + 1u];
    nio.nack = nio_refuse != 0u ? nio_refuse : (uint8_t)LINK_NACK_BAD_VALUE;
    if (nio_refuse != 0u) {
        return nio.nack;
    }
    if (!board_fix_write_ok(outbind_roles(nio.board), LINK_PAGE_PROG, off, n,
                            in)) {
        return nio.nack;
    }
    prog_port_kept(&nio.prog, was);
    was[PROG_PORT_KEPT_COUNT] = prog_port_kept_func(&nio.prog);
    nio.nack = prog_port_write(&nio.prog, off, n, in, &nio.bank, 0u,
                               outputs_driving(&nio.bank) || nio.wire != 0u,
                               nio_now);
    if (nio.nack != 0u) {
        return nio.nack;
    }
    nio_hold();
    ++nio.prog_writes;
    prog_port_kept(&nio.prog, is);
    is[PROG_PORT_KEPT_COUNT] = prog_port_kept_func(&nio.prog);
    nio.kept += memcmp(was, is, sizeof was) != 0 ? 1u : 0u;
    return 0u;
}

/** @brief CHAN_CFG as chan_cfg_take() judges and takes it. */
static inline uint8_t nio_take_cfg(void *ctx, const uint16_t *next,
                                   const uint16_t *slots)
{
    (void)ctx;
    if (outputs_chan_cfg_armed_check(nio.cfg, next,
                                     outputs_driving(&nio.bank)) != 0u
        || outputs_chan_cfg_pulse_check(&nio.bank, next, slots, 0u) != 0u) {
        return LINK_NACK_BAD_VALUE;
    }
    memcpy(nio.cfg, next, sizeof nio.cfg);
    outputs_chan_cfg_apply(&nio.bank, nio.cfg);
    return 0u;
}

/** @brief OUTPUTS as slots_take() judges and takes it. */
static inline uint8_t nio_take_slots(void *ctx, const uint16_t *next)
{
    (void)ctx;
    if (!board_fix_slots_ok(outbind_roles(nio.board), next)
        || (outputs_driving(&nio.bank)
            && outputs_slots_armed_check(nio.slots, next, true) != 0u)
        || prog_port_slots_check(&nio.prog, next) != 0u
        || outputs_slots_pulse_check(&nio.bank, next, 0u) != 0u) {
        return LINK_NACK_BAD_VALUE;
    }
    memcpy(nio.slots, next, sizeof nio.slots);
    outputs_slots_apply(&nio.bank, nio.slots);
    nio_hold();
    return 0u;
}

/** @brief A window of OUTPUTS or its _HI half as slots_write() takes it. */
static inline uint8_t nio_slots_put(bool hi, uint8_t off, uint8_t n,
                                    const uint16_t *in)
{
    uint16_t next[LINK_OS_ALL];
    memcpy(next, nio.slots, sizeof next);
    nio.nack = nio_refuse != 0u ? nio_refuse
               : outputs_slots_write(&next[hi ? LINK_OS_COUNT : 0], off, n, in);
    nio.nack = nio.nack != 0u ? nio.nack : nio_take_slots(NULL, next);
    return nio.nack;
}

static inline uint8_t nio_out_write(void *ctx, uint8_t off, uint8_t n,
                                    const uint16_t *in)
{
    (void)ctx;
    return nio_slots_put(false, off, n, in);
}

static inline uint8_t nio_out_hi_write(void *ctx, uint8_t off, uint8_t n,
                                       const uint16_t *in)
{
    (void)ctx;
    return nio_slots_put(true, off, n, in);
}

/** @brief A window of CHAN_CFG or its _HI half as chan_cfg_write() takes
 *         it. */
static inline uint8_t nio_cfg_put(bool hi, uint8_t off, uint8_t n,
                                  const uint16_t *in)
{
    uint16_t next[LINK_CC_ALL];
    memcpy(next, nio.cfg, sizeof next);
    nio.nack = nio_refuse != 0u ? nio_refuse
               : outputs_chan_cfg_write(&next[hi ? LINK_CC_COUNT : 0], off, n,
                                        in);
    nio.nack = nio.nack != 0u ? nio.nack : nio_take_cfg(NULL, next, nio.slots);
    return nio.nack;
}

static inline uint8_t nio_cfg_write(void *ctx, uint8_t off, uint8_t n,
                                    const uint16_t *in)
{
    (void)ctx;
    return nio_cfg_put(false, off, n, in);
}

static inline uint8_t nio_cfg_hi_write(void *ctx, uint8_t off, uint8_t n,
                                       const uint16_t *in)
{
    (void)ctx;
    return nio_cfg_put(true, off, n, in);
}

static inline void nio_put_cfg(void *ctx, const uint16_t *prev)
{
    (void)ctx;
    memcpy(nio.cfg, prev, sizeof nio.cfg);
}

/** @brief One prepared page: its read and its write. */
#define NIO_STAGE(name, half, hi)                                           \
    static inline void nio_##name##_read(void *ctx, uint8_t off, uint8_t n, \
                                         uint16_t *out)                     \
    {                                                                       \
        (void)ctx;                                                          \
        out_stage_##half##_read(&nio.stage, hi, off, n, out);               \
    }                                                                       \
    static inline uint8_t nio_##name##_write(void *ctx, uint8_t off,        \
                                             uint8_t n, const uint16_t *in) \
    {                                                                       \
        (void)ctx;                                                          \
        return out_stage_##half##_write(&nio.stage, hi, off, n, in);        \
    }
NIO_STAGE(bcfg, cfg, false)
NIO_STAGE(bout, slots, false)
NIO_STAGE(bcfg_hi, cfg, true)
NIO_STAGE(bout_hi, slots, true)

static inline void nio_bind_read(void *ctx, uint8_t off, uint8_t n,
                                 uint16_t *out)
{
    (void)ctx;
    uint16_t r[LINK_BD_COUNT] = { 0 };
    r[LINK_BD_COMMIT] = out_stage_held_crc(&nio.stage);
    r[LINK_BD_WHY] = nio.nack != 0u ? LINK_BW_PORT : LINK_BW_NONE;
    r[LINK_BD_COMMIT_ALL] = out_stage_held_crc_all(&nio.stage);
    nio_win(r, off, n, out);
}

static inline uint8_t nio_bind_write(void *ctx, uint8_t off, uint8_t n,
                                     const uint16_t *in)
{
    (void)ctx;
    (void)n;
    const out_stage_ops_t ops = { nio_take_cfg, nio_take_slots, nio_put_cfg,
                                  NULL, &nio.bank };
    nio.nack = off == LINK_BD_COMMIT_ALL
                   ? out_stage_commit_all(&nio.stage, in[0], nio.cfg,
                                          nio.slots, &ops, NULL)
                   : LINK_NACK_BAD_RANGE;
    return nio.nack;
}

/** @brief The pages served; the last is a suite's wire page. */
static link_page_t nio_pages[] = {
    { LINK_PAGE_IDENTITY, LINK_ID_COUNT, nio_id_read, NULL },
    { LINK_PAGE_CATALOGUE, LINK_CAT_COUNT, nio_cat_read, NULL },
    { LINK_PAGE_OUTPUTS, LINK_OS_COUNT, nio_out_read, nio_out_write },
    { LINK_PAGE_CHAN_CFG, LINK_CC_COUNT, nio_cfg_read, nio_cfg_write },
    { LINK_PAGE_OUTPUTS_HI, LINK_OS_COUNT, nio_out_hi_read,
      nio_out_hi_write },
    { LINK_PAGE_CHAN_CFG_HI, LINK_CC_COUNT, nio_cfg_hi_read,
      nio_cfg_hi_write },
    { LINK_PAGE_PROG, LINK_PG_REGS, nio_prog_read, nio_prog_write },
    { LINK_PAGE_BIND_CFG, LINK_CC_COUNT, nio_bcfg_read, nio_bcfg_write },
    { LINK_PAGE_BIND_OUT, LINK_OS_COUNT, nio_bout_read, nio_bout_write },
    { LINK_PAGE_BIND_CFG_HI, LINK_CC_COUNT, nio_bcfg_hi_read,
      nio_bcfg_hi_write },
    { LINK_PAGE_BIND_OUT_HI, LINK_OS_COUNT, nio_bout_hi_read,
      nio_bout_hi_write },
    { LINK_PAGE_BIND, LINK_BD_COUNT, nio_bind_read, nio_bind_write },
    { 0u, 0u, NULL, NULL },
};

/** @brief How many pages nio_pages holds. */
#define NIO_PAGES ((uint8_t)(sizeof nio_pages / sizeof nio_pages[0]))

/** @brief The node: each frame on the IOmcu in order, to the first NACK. */
static inline uint8_t nio_tun(void *ctx, const rcnode_tun_frame_t *f,
                              uint16_t n, rcnode_tun_frame_t *ans,
                              uint16_t *got)
{
    (void)ctx;
    *got = 0u;
    ++nio_jobs;
    nio_run(nio_cost);
    if (nio_end >= 0) {
        const uint8_t st = (uint8_t)nio_end;
        nio_end = -1;
        return st;
    }
    for (uint16_t i = 0u; i < n; ++i) {
        link_can_frame_t cf;
        link_msg_t req, a;
        link_can_frame_t out;
        memset(&cf, 0, sizeof cf);
        cf.id = f[i].id;
        cf.dlc = f[i].dlc;
        memcpy(cf.data, f[i].data, sizeof cf.data);
        if (!link_can_decode(&cf, &req)
            || (req.op == LINK_OP_WRITE
                && !ntun_allowed(req.page, req.offset, req.count))) {
            return SRV_TUN_REFUSED;
        }
        if (!link_dev_dispatch(&nio_dev, &req, &a, nio_now)
            || link_can_encode(&a, &out, 1u) != 1u) {
            return SRV_TUN_NO_ANSWER;
        }
        memset(&ans[i], 0, sizeof ans[i]);
        ans[i].id = out.id;
        ans[i].dlc = out.dlc;
        memcpy(ans[i].data, out.data, sizeof ans[i].data);
        ++*got;
        if (a.op == LINK_OP_NACK) {
            break;
        }
    }
    return SRV_TUN_DONE;
}

static inline uint32_t nio_clock(void *ctx)
{
    (void)ctx;
    return nio_now;
}

/** @brief Steps of the context until a whole pass that starts now ended. */
static inline void nio_read_all(void)
{
    const uint32_t from = nio_now;
    for (int i = 0; i < 400; ++i) {
        if (nio_rio.snap.complete
            && (int32_t)(nio_rio.snap.from_ms - from) >= 0) {
            return;
        }
        (void)rio_step(&nio_rio, nio_now);
        nio_run(10u);
    }
    T_FAIL("no snapshot of the node");
}

/** @brief A node IOmcu of board @p board as it starts with nothing stored,
 *         linked and read; the clock at @p t0. */
static inline void nio_fresh(uint16_t board, uint32_t t0)
{
    memset(&nio, 0, sizeof nio);
    nio_now = t0;
    nio_cost = 40u;
    nio_jobs = 0u;
    nio_end = -1;
    nio_refuse = 0u;
    nio.board = board;
    nio.minor = LINK_PROTOCOL_MINOR;
    outputs_init(&nio.bank, t0);
    outputs_chan_cfg_defaults(nio.cfg);
    outputs_chan_cfg_defaults(&nio.cfg[LINK_CC_COUNT]);
    outputs_slots_defaults(nio.slots);
    outputs_slots_defaults(&nio.slots[LINK_OS_COUNT]);
    outputs_chan_cfg_apply(&nio.bank, nio.cfg);
    out_stage_init(&nio.stage, nio.cfg, nio.slots);
    prog_port_init(&nio.prog, LINK_PG_PORTS_MAX);
    uint16_t kept[PROG_PORT_KEPT_COUNT];
    prog_port_defaults(kept, LINK_PG_PIN_NONE);
    prog_port_restore(&nio.prog, kept, &nio.bank, 0u);
    nio_hold();
    link_dev_init(&nio_dev, nio_pages, NIO_PAGES, NULL, nio_now);
    const rio_tunnel_t t = { nio_tun, nio_clock, NULL };
    rio_init(&nio_rio, &t);
    rio_link(&nio_rio, true, 1u);
    nio_read_all();
}

/** @brief S@p k's GPIO. */
static inline uint8_t nio_gpio(unsigned k)
{
    return port_ref_node_gpio((uint8_t)nio.board, k);
}

/** @brief A PROG write through the tunnel.  @return 0, the NACK's reason,
 *         or KST_LINK_NO_ANSWER's value. */
static inline int nio_prog_put(unsigned off, uint8_t n, const uint16_t *regs)
{
    return rio_prog_xchg(&nio_rio, true, LINK_PAGE_PROG, (uint8_t)off, n, regs,
                         NULL);
}

/** @brief Port @p port's PIN on S@p k, 0 none.  @return nio_prog_put()'s. */
static inline int nio_prog_pin(uint8_t port, unsigned k)
{
    const uint16_t pin = k == 0u ? (uint16_t)LINK_PG_PIN_NONE : nio_gpio(k);
    return nio_prog_put(LINK_PG_REG(port, LINK_PG_PIN), 1u, &pin);
}

/** @brief OUTPUTS' SERVO PWM on the ports of @p ks, bit k - 1 for S<k>,
 *         as a tap on their cells writes it.  @return the result. */
static inline outputs_result_t nio_bind_servo(uint16_t ks)
{
    rio_bind_job_t j;
    rio_bind_res_t res;
    memset(&j, 0, sizeof j);
    j.seq = 1u;
    outbind_init(&j.bind);
    outbind_set_board(&j.bind, nio.board);
    outbind_set_proto(&j.bind, 1u);
    for (unsigned k = 1u; k <= PORT_REF_NODE_PORTS; ++k) {
        if ((ks & (1u << (k - 1u))) != 0u) {
            (void)outbind_toggle(&j.bind,
                                 outbind_cell_index(nio.board, (uint8_t)(k - 1u)));
        }
    }
    rio_bind_run(&nio_rio, &j, 1000u, 2000u, nio_now, &res);
    return (outputs_result_t)res.result;
}

/** @brief The bank ARMED for its surfaces, or SAFE. */
static inline void nio_arm(bool on)
{
    outputs_arm_roles(&nio.bank,
                      on ? (uint8_t)OUT_ROLE_BIT(OUT_ROLE_SURFACE) : 0u,
                      nio_now);
}

/** @brief What may drive S@p k's pin: its slots and the ports that hold it. */
static inline unsigned nio_owners(unsigned k)
{
    unsigned n = 0u;
    for (unsigned s = 0u; s < OUT_MAX_SLOTS; ++s) {
        n += nio.bank.slot[s].driver != OUT_DRIVER_NONE
                     && nio.bank.slot[s].pin == nio_gpio(k)
                 ? 1u : 0u;
    }
    for (uint8_t p = 0u; p < prog_port_count(&nio.prog); ++p) {
        n += prog_port_pin(&nio.prog, p) == nio_gpio(k) ? 1u : 0u;
    }
    return n;
}

/** @brief The servo pulse on S@p k's pin, us; 0 while it is quiet. */
static inline uint16_t nio_pulse_us(unsigned k)
{
    const uint8_t pin = nio_gpio(k);
    for (unsigned s = 0u; s < OUT_MAX_SLOTS; ++s) {
        const out_slot_t *sl = &nio.bank.slot[s];
        if (sl->driver == OUT_DRIVER_PWM && sl->pin == pin
            && outputs_slot_driving(&nio.bank, (uint8_t)s)) {
            return outputs_pulse_us(&nio.bank, sl->first_channel);
        }
    }
    const uint8_t on = (uint8_t)(prog_port_pwm(&nio.prog)
                                 & prog_port_pwm_ports(&nio.prog)
                                 & ~nio.wire);
    for (uint8_t p = 0u; (on >> p) != 0u && p < prog_port_count(&nio.prog);
         ++p) {
        if ((on & (1u << p)) != 0u && prog_port_pin(&nio.prog, p) == pin
            && outputs_channel_driving(&nio.bank, prog_port_channel(p))) {
            return outputs_pulse_us(&nio.bank, prog_port_channel(p));
        }
    }
    return 0u;
}

/** @brief How many S ports beside S@p k carry a pulse.  Every port is asked
 *         only when a source drives a pin that is not S@p k's: without one
 *         none has a pulse. */
static inline unsigned nio_pulses_beside(unsigned k)
{
    const uint8_t own = nio_gpio(k);
    bool other = false;
    for (unsigned s = 0u; s < OUT_MAX_SLOTS; ++s) {
        const out_slot_t *sl = &nio.bank.slot[s];
        other = other || (sl->driver == OUT_DRIVER_PWM && sl->pin != own
                          && outputs_slot_driving(&nio.bank, (uint8_t)s));
    }
    for (uint8_t p = 0u; p < prog_port_count(&nio.prog); ++p) {
        other = other || (prog_port_pin(&nio.prog, p) != own
                          && outputs_channel_driving(&nio.bank,
                                                     prog_port_channel(p)));
    }
    unsigned n = 0u;
    for (unsigned at = 1u; other && at <= PORT_REF_NODE_PORTS; ++at) {
        n += at != k && nio_pulse_us(at) != 0u ? 1u : 0u;
    }
    return n;
}
