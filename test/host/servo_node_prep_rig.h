/**
 * @file servo_node_prep_rig.h
 * @brief servo_node_prep.h against the node's IOmcu (node_iomcu_rig.h) and a
 *        node that takes each request @c far.lat ms after it was asked, for
 *        the suites test_servo_node_prep, test_servo_node_prep_back and
 *        test_servo_node_prep_cut.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "node_iomcu_rig.h"
#include "servo_node_prep.h"

#define ADDR  "A0:B1:C2:7F:3A:10 P"
#define ADDR2 "A0:B1:C2:7F:3A:11 P"
#define FRAME 20u

/** @brief The node and what the panel keeps. */
static struct {
    uint8_t    src[9];      /**< each channel's source */
    uint16_t   set_mv;      /**< the set point */
    bool       rail;        /**< on */
    uint16_t   ports;       /**< on */
    bool       up;          /**< the link */
    bool       accepted;    /**< its card was held on this link */
    bool       stopped;     /**< the panel's STOP */
    bool       halted;      /**< STOP, or an error, on the node */
    uint32_t   trips;       /**< counted */
    uint32_t   lat;         /**< ms from an ask to the node */
    bool       deaf_on;     /**< takes no ON */
    bool       deaf_mv;     /**< takes no set point */
    bool       deaf_src;    /**< takes no source */
    bool       deaf_port;   /**< takes a rail's ON and no port's */
    uint16_t   bare;        /**< ports without a switch of their own */
    bool       no_pass;     /**< an IOmcu without PASS: no source is read */
    bool       no_pw;       /**< the rail's page is not current */
    bool       no_win;      /**< the stream has stopped, the frames go on */
    bool       no_read;     /**< its pages are read no more */
    bool       no_write;    /**< the panel's writer takes no job */
    const char *addr;       /**< the bound node */
    srvn_req_t q[32];       /**< asked, on the way */
    uint32_t   at[32];      /**< when each arrives */
    unsigned   n;           /**< how many */
    uint8_t    flash[SNP_NOTE_MAX]; /**< the note */
    size_t     flash_n;     /**< its bytes */
    bool       full;        /**< the flash takes none */
    bool       no_erase;    /**< it does not erase */
    unsigned   keeps;       /**< writes and erases of it */
    bool       iomcu_gone;  /**< the node has lost its IOmcu */
    bool       armed;       /**< the node reads ARMED */
    bool       busy;        /**< a session or a run holds the tunnel */
    bool       on_way_off;  /**< the view says an OFF is still open */
    uint16_t   rail_is;     /**< the rail reads this, 0 the set point */
    uint8_t    answer;      /**< OUTPUTS_ of the next writes, 0 the IOmcu's */
    uint8_t    gate;        /**< their RIO_BIND_ */
    unsigned   asks;        /**< requests taken from the panel */
    unsigned   srcs;        /**< of them SOURCE */
    unsigned   mvs;         /**< of them set points */
    bool       job_due;     /**< a write posted */
    rio_bind_job_t job;     /**< it */
    unsigned   jobs;        /**< writes run */
    unsigned   ons;         /**< ONs taken */
    unsigned   bad;         /**< a rule broken */
} far;
static snp_t      pr;
static srv_view_t v;

static inline void far_ask(void *ctx, srvn_req_kind_t kind, uint8_t on, uint16_t a,
                    uint16_t b)
{
    (void)ctx;
    CHECK(far.n < 32u);
    ++far.asks;
    far.srcs += kind == SRVN_REQ_SOURCE ? 1u : 0u;
    far.mvs += kind == SRVN_REQ_SETMV ? 1u : 0u;
    if ((kind == SRVN_REQ_RAIL || kind == SRVN_REQ_PORT) && on != 0u
        && far.flash_n == 0u) {
        ++far.bad;                      /* an ON without its note */
    }
    if (far.up && far.n < 32u) {
        far.q[far.n] = (srvn_req_t){ .kind = (uint8_t)kind, .on = on,
                                      .a = a, .b = b };
        far.at[far.n++] = nio_now + far.lat;
    }
}

/* cppcheck-suppress constParameterCallback */
static inline bool far_write(void *ctx, rio_bind_job_t *job)
{
    (void)ctx;
    if (far.job_due || far.no_write) {
        return false;
    }
    far.job = *job;
    far.job_due = true;
    far.bad += far.flash_n == 0u ? 1u : 0u;     /* no note yet */
    return true;
}

static inline bool far_keep(void *ctx, const uint8_t *note, size_t n)
{
    (void)ctx;
    ++far.keeps;
    if ((far.full && n != 0u) || (far.no_erase && n == 0u)) {
        return false;
    }
    memcpy(far.flash, note != NULL ? note : far.flash, n);
    far.flash_n = n;
    return true;
}

static const snp_io_t k_io = { far_ask, far_write, far_keep, NULL };

/** @brief The node takes what has arrived. */
static inline void far_take(void)
{
    unsigned left = 0u;
    for (unsigned i = 0u; i < far.n; ++i) {
        const srvn_req_t *q = &far.q[i];
        if ((int32_t)(nio_now - far.at[i]) < 0) {
            far.q[left] = *q;
            far.at[left++] = far.at[i];
            continue;
        }
        switch ((srvn_req_kind_t)q->kind) {
        case SRVN_REQ_RAIL:
            if (q->on == 0u || (!far.deaf_on && far.accepted)) {
                far.rail = q->on != 0u;
                far.ons += q->on;
            }
            break;
        case SRVN_REQ_PORT:
            if (q->on == 0u) {
                far.ports &= (uint16_t)~q->a;
            } else if (far.rail && !far.deaf_on && !far.deaf_port) {
                far.ports |= q->a;
                ++far.ons;
            }
            break;
        case SRVN_REQ_SETMV:
            far.set_mv = far.deaf_mv ? far.set_mv : q->a;
            break;
        case SRVN_REQ_SOURCE:
            for (unsigned c = 0u; c < 9u && !far.deaf_src; ++c) {
                /* OFF and PASS-THROUGH take the pin: a bound one is BUSY. */
                if ((q->a & (1u << c)) != 0u
                    && (q->on == RCNODE_SSRC_BENCH
                        || nio_owners(c + 1u) == 0u)) {
                    far.src[c] = q->on;
                }
            }
            break;
        default:
            break;
        }
    }
    far.n = left;
}

/** @brief The node's own rule: with no panel, or after a STOP, every BENCH
 *         port whose pin is free goes to PASS-THROUGH. */
static inline void far_rule(void)
{
    for (unsigned c = 0u; c < 9u && (!far.up || far.stopped); ++c) {
        if (far.src[c] == RCNODE_SSRC_BENCH && nio_owners(c + 1u) == 0u) {
            far.src[c] = RCNODE_SSRC_PASS;
        }
    }
}

/** @brief Whether S@p k's source is as before, that rule aside. */
static inline bool src_back(unsigned k, uint8_t was)
{
    return far.src[k - 1u] == was
           || (was == RCNODE_SSRC_BENCH && nio_owners(k) == 0u
               && far.src[k - 1u] == RCNODE_SSRC_PASS);
}

static inline void see(void)
{
    memset(&v, 0, sizeof(v));
    v.fresh = far.up;
    v.win_fresh = far.up && !far.no_win;
    v.pw_fresh = far.up && !far.no_pw;
    v.trips = far.trips;
    if (!far.up) {
        return;
    }
    v.f.flags = (uint16_t)((far.rail ? RCNODE_SF_RAIL : 0u)
                           | (far.accepted ? RCNODE_SF_ACCEPTED : 0u)
                           | (far.iomcu_gone ? 0u : RCNODE_SF_IOMCU));
    v.f.port_on = far.ports;
    v.f.fitted = (uint16_t)(0x1FFu & ~far.bare);
    v.f.rail_mv = !far.rail            ? 0u
                  : far.rail_is != 0u ? far.rail_is : far.set_mv;
    v.pw.set_mv = far.set_mv;
    v.f.arm = far.armed ? RCNODE_SRV_ARMED : RCNODE_SRV_SAFE;
    v.off_open = far.on_way_off;
    if (far.iomcu_gone || far.no_pass) {
        return;                         /* no PASS, every source reads 0 */
    }
    v.w.win.flags = RCNODE_SWF_PASS;
    for (unsigned c = 0u; c < 9u; ++c) {
        v.w.win.src |= (uint32_t)far.src[c] << (2u * c);
    }
    for (unsigned i = 0u; i < far.n; ++i) {
        v.off_open = v.off_open || srvn_req_is_off(&far.q[i]);
    }
}

static inline snp_in_t in_now(void)
{
    see();
    const snp_in_t in = { &v, far.up ? &nio_rio.snap : NULL, far.addr,
                          far.stopped, far.halted, far.busy, nio_now };
    return in;
}

/** @brief @p ms of it all. */
static inline void run_for(uint32_t ms)
{
    for (uint32_t t = 0u; t < ms; t += FRAME) {
        nio_run(FRAME);
        far_take();
        far_rule();
        if (far.job_due) {
            rio_bind_res_t res;
            far.job_due = false;
            ++far.jobs;
            if (far.rail || far.ports != 0u || far.armed) {
                ++far.bad;              /* the binding changed with power on */
            }
            nio_cost = 2u * far.lat;
            if (far.answer != 0u) {
                memset(&res, 0, sizeof(res));
                res.result = far.answer;
                res.gate = far.gate;
                res.end_ms = nio_now;
            } else {
                rio_bind_run(&nio_rio, &far.job, 1000u, 2000u, nio_now, &res);
            }
            snp_written(&pr, &res);
            far_take();
        } else if (far.up && !far.no_read) {
            (void)rio_step(&nio_rio, nio_now);
        }
        const snp_in_t in = in_now();
        snp_step(&pr, &in);
    }
}

/** @brief The binding as remember() found it. */
static uint16_t s_slots[LINK_OS_ALL], s_cfg[LINK_CC_ALL];
static uint16_t s_prog[LINK_PG_REGS];

static inline void remember(void)
{
    memcpy(s_slots, nio.slots, sizeof(s_slots));
    memcpy(s_cfg, nio.cfg, sizeof(s_cfg));
    prog_port_read(&nio.prog, 0u, LINK_PG_REGS, s_prog);
}

/** @brief A node as somebody left it: @p port_k on a programming port,
 *         @p slot_ks on OUTPUTS; its writes @p lat ms on the way. */
static inline void up(unsigned port_k, uint16_t slot_ks, uint32_t lat)
{
    memset(&far, 0, sizeof(far));
    far.lat = lat;
    far.up = far.accepted = true;
    far.addr = ADDR;
    far.set_mv = 7400u;
    memset(far.src, RCNODE_SSRC_BENCH, sizeof(far.src));
    nio_fresh((uint16_t)OUTBIND_BOARD_RSN9, 0xFFFFF000u);  /* over the wrap */
    if (slot_ks != 0u) {
        CHECK_EQ(nio_bind_servo(slot_ks), OUTPUTS_OK);
    }
    if (port_k != 0u) {
        CHECK_EQ(nio_prog_pin(0u, port_k), 0);
    }
    nio_read_all();
    remember();
    snp_init(&pr, &k_io, NULL, 0u);
}

/** @brief Whether the binding stands as remember() found it. */
static inline bool as_before(void)
{
    uint16_t now[LINK_PG_REGS];
    prog_port_read(&nio.prog, 0u, LINK_PG_REGS, now);
    now[LINK_PG_FLAGS] = s_prog[LINK_PG_FLAGS];
    return memcmp(s_slots, nio.slots, sizeof(s_slots)) == 0
           && memcmp(s_cfg, nio.cfg, sizeof(s_cfg)) == 0
           && memcmp(s_prog, now, sizeof(now)) == 0;
}

static inline snp_why_t begin(unsigned k, snp_for_t what, uint16_t mv)
{
    const snp_in_t in = in_now();
    return snp_begin(&pr, &in, k, what, mv);
}

static inline void end(snp_why_t why)
{
    const snp_in_t in = in_now();
    snp_end(&pr, &in, why);
}

static inline bool off(void)
{
    return !far.rail && far.ports == 0u;
}

/** @brief To READY, 30s at most. */
static inline bool to_ready(void)
{
    for (int i = 0; i < 300 && snp_preparing(&pr); ++i) {
        run_for(100u);
    }
    return pr.st == SNP_READY;
}

/** @brief The way back to its end, 40s at most. */
static inline bool to_idle(void)
{
    for (int i = 0; i < 400 && snp_working(&pr); ++i) {
        run_for(100u);
    }
    return !snp_working(&pr);
}

/** @brief A run on S@p k, READY, its link lost: the node goes off. */
static inline void lost_at_ready(unsigned k, snp_for_t what)
{
    CHECK_EQ(begin(k, what, 5000u), SNP_OK);
    CHECK(to_ready());
    far.up = far.rail = false;
    far.ports = 0u;
    far.n = 0u;
    end(SNP_LINK);
    run_for(200u);
    CHECK(snp_owed(&pr));
}
