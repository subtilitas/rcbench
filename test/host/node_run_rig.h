/**
 * @file
 * @brief A LIMIT RUN or RUDDER AUTO on a servo node port from the SERVO
 *        screen to the servo, for test_servo_node_start.c: the screen, the
 *        panel's `rio` task (rio_prog.c and rio_pulse.c in the order
 *        panel_rio_prog.c calls them), its Bluetooth side
 *        (node_ble_far.h), the node's IOmcu (node_iomcu_rig.h) with its KST
 *        page, and a KST servo on a surface with stops at 1150 and 1880us.
 *
 * The servo's current and the surface's angle come from the pulse on the
 * port's pin (nio_pulse_us()) and nowhere else.
 *
 * run.clash counts the ms in which the IOmcu's bank was ARMED while a wire
 * page held a port: a pulse and a programming frame at one time.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "hinge_sim.h"
#include "kst_sim.h"
#include "kst_fake_card.h"

#include "order_stamp.h"
#include "servo_node_runs_rig.h"
#include "node_ble_far.h"
#include "node_iomcu_rig.h"
#include "link_page_ids.h"
#include "link_pages_kst.h"
#include "link_pages_prog.h"

#include "card_state.h"
#include "kst_port.h"
#include "rio_pulse.h"
#include "../../shared/ui/node_link/rio_prog_test.h"
#include "../../shared/ui/prog_servo/kst_panel_test.h"

/** @brief Degrees of the surface per us of the horn. */
#define RUN_DEG_PER_US 0.08f

/** @brief The run's far ends and what they counted. */
static struct {
    sim_t          kst;         /**< the servo's registers */
    kst_port_t     page;        /**< the IOmcu's KST page */
    servo_sim_t    sv;          /**< the servo's motor on its surface */
    fake_card_t    card;        /**< the panel's card */
    kst_prog_gate_t gate;       /**< the KST model's start gate */
    rio_prog_t     rp;          /**< the programmers' node half */
    rio_pulse_t    ru;          /**< the run's pulse */
    rio_prog_pub_t pub;         /**< its publication */
    rio_pulse_ask_t ask;        /**< the session's ask */
    kst_prog_cmd_t cmd;         /**< a KST command on its way */
    bool           have_cmd;    /**< cmd holds one */
    bool           stopped;     /**< the panel's STOP */
    uint32_t       stops;       /**< counted */
    uint32_t       errors;      /**< the panel's errors, as last acted on */
    unsigned       offs;        /**< errors that switched everything off */
    float          sum;         /**< the window's current */
    float          top;         /**< its highest sample */
    unsigned       n;           /**< its samples */
    uint16_t       pulse;       /**< the last pulse on the pin */
    uint16_t       lo, hi;      /**< the extremes on the pin */
    uint16_t       jump;        /**< the largest change from one pulse to the
                                     next, a switch to ARMED between them
                                     included, us */
    unsigned       clash;       /**< ms ARMED while a wire page held */
    unsigned       other;       /**< ms with a pulse on another S port */
    unsigned       saves;       /**< backups on the card */
    float          at;          /**< the angle last read */
    uint32_t       still;       /**< since when it stands */
    uint32_t       refusals;    /**< refused ARMs told to the screen */
    bool           cut;         /**< the radio is gone */
    bool           blind;       /**< the angle source gives no reading */
    bool           turned;      /**< the angle node lies on its Y axis */
    bool           plain;       /**< the servo answers no programmer */
    bool           power;       /**< the port's switch, which the IOmcu's
                                     page cycles for a session */
} run;

static inline uint8_t run_hw_pin(void *ctx, uint8_t port)
{
    (void)ctx;
    return prog_port_pin(&nio.prog, port);
}

static inline bool run_hw_take(void *ctx, uint8_t port, uint8_t pin)
{
    (void)ctx;
    (void)port;
    (void)pin;
    return true;
}

static inline void run_hw_give(void *ctx) { (void)ctx; }

static inline void run_hw_supply(void *ctx, supply_port_view_t *out)
{
    (void)ctx;
    memset(out, 0, sizeof *out);
    /* The port's switch and the rail, which the panel's OFF takes too. */
    const bool on = run.power && (v.f.port_on & K_BIT) != 0u
                    && (v.f.flags & RCNODE_SF_RAIL) != 0u;
    out->online = true;
    out->asked_on = on;
    out->on = on;
    out->off = !on;
    out->set_mv = 5000u;
    out->set_ma = 3000u;
}

static inline bool run_hw_supply_set(void *ctx, bool on, uint16_t mv,
                                     uint16_t ma)
{
    (void)ctx;
    (void)mv;
    (void)ma;
    run.power = on;
    return true;
}

static inline void run_page_read(void *ctx, uint8_t off, uint8_t n,
                                 uint16_t *out)
{
    (void)ctx;
    kst_port_read(&run.page, off, n, out);
}

static inline uint8_t run_page_write(void *ctx, uint8_t off, uint8_t n,
                                     const uint16_t *in)
{
    (void)ctx;
    return kst_port_write(&run.page, off, n, in, nio_now);
}

/** @brief What the other tasks say to the programmers' half. */
static inline rio_prog_in_t run_in(bool ext)
{
    rio_prog_in_t in;
    memset(&in, 0, sizeof in);
    in.k = (uint8_t)node_k;
    in.board = (uint8_t)nio.board;
    in.node_armed = v.f.arm != RCNODE_SRV_SAFE;
    in.port_on = (v.f.port_on & K_BIT) != 0u;
    in.stopped = run.stopped;
    in.stops = run.stops;
    in.offs = v.node_offs;
    in.ext_held = ext;
    in.now = nio_now;
    return in;
}

/** @brief And to the run's pulse. */
static inline rio_pulse_in_t run_pin(void)
{
    rio_pulse_in_t in;
    memset(&in, 0, sizeof in);
    in.ask = run.ask;
    in.board = (uint8_t)nio.board;
    in.node_safe = v.f.arm == RCNODE_SRV_SAFE;
    in.stopped = run.stopped;
    in.now = nio_now;
    return in;
}

/** @brief The panel's STOP, or lifted. */
static inline void run_stop(bool on)
{
    run.stopped = on;
    run.stops += on ? 1u : 0u;
    ble_stop(on);
    if (on) {
        servo_screen_cancel_arm();
    }
}

/** @brief The radio gone, or a new link. */
static inline void run_link(bool up)
{
    static uint32_t gen = 1u;
    run.cut = !up;
    if (up) {
        ble_fresh(nio_now, 2100u);
    } else {
        ++gen;
        ble_cut();
    }
    rio_link(&nio_rio, up, gen);
}

/** @brief The bond gone while the link stands: the tunnel ends
 *         (panel_srv.c's s_tun_up), the frames and the stream go on. */
static inline void run_bond_lost(void)
{
    ble_bond(false);
    rio_link(&nio_rio, false, nio_rio.gen + 1u);
}

/** @brief The panel's errors now. */
static inline uint32_t run_errors(void)
{
    return rio_errors(&nio_rio) + rio_prog_errors(&run.rp)
           + rio_pulse_errors(&run.ru) + servo_node_runs_errors();
}

/** @brief A suite whose node judges and takes the requests itself
 *         (servo_run_prep_rig.h); NULL: OFFs and ONs act at once. */
static bool (*run_req)(const srvn_req_t *q);
/** @brief And what it does each frame before the screen's tick, and in each
 *         turn of the `rio` task. */
static void (*run_see)(void);
static void (*run_job)(void); /**< see run_see */

/** @brief One turn of the `rio` task (panel_rio_prog.c service()). */
static inline void run_rio(void)
{
    if (run_job != NULL) {
        run_job();
    }
    rio_pulse_in_t pin = run_pin();
    const bool drives = rio_pulse_driving(&run.ru, &pin);
    rio_prog_in_t in = run_in(drives);
    if (run.have_cmd) {
        run.have_cmd = false;
        rio_prog_kst_cmd(&run.rp, &nio_rio, &in, &run.cmd);
    }
    in.k = drives ? 0u : in.k;
    rio_prog_pass(&run.rp, &nio_rio, &in);
    pin = run_pin();
    rio_pulse_pass(&run.ru, &nio_rio, &pin);
    (void)rio_step(&nio_rio, nio_now);
    pin = run_pin();
    in = run_in(rio_pulse_driving(&run.ru, &pin));
    rio_prog_publish(&run.rp, &nio_rio, &in, &run.pub);
}

/** @brief The rig's node_feed: the snapshot and the programmers' half. */
static inline void run_feed(uint32_t t)
{
    servo_node_drive_set_snap(&nio_rio.snap, t);
    prog_node_set(run.pub.why, run.pub.held);
}

/** @brief The screen's commands and requests as the panel takes them. */
static inline void run_commands(void)
{
    servo_cmd_t c;
    while (servo_screen_take(&c)) {
        order_unmoved(&c);
        snl_range_t range = { false, 0u, 0u, 0u };
        snd_chan_t ch;
        if (servo_node_runs_chan(node_k, &ch) == SND_OK) {
            range = (snl_range_t){ true, ch.min_us, ch.max_us, ch.pport };
        }
        ble_post(&c, node_k, &range);
    }
    if (ble_session()->refusals != run.refusals) {
        run.refusals = ble_session()->refusals;
        servo_screen_arm_refused(ble_session()->refused);
    }
    servo_screen_set_armed(ble_session()->st == (uint8_t)SNL_ARMED);
    srvn_req_t q;
    while (srvn_screen_take(&q)) {
        if (run_req != NULL) {
            (void)run_req(&q);
        } else if (q.kind == SRVN_REQ_SAFE) {
            ble_safe();
        } else if (q.kind == SRVN_REQ_PORT) {
            v.f.port_on = q.on != 0u ? (uint16_t)(v.f.port_on | q.a)
                                     : (uint16_t)(v.f.port_on & ~q.a);
        } else if (q.kind == SRVN_REQ_RAIL) {
            v.f.flags = q.on != 0u ? (uint16_t)(v.f.flags | RCNODE_SF_RAIL)
                                   : (uint16_t)(v.f.flags & ~RCNODE_SF_RAIL);
        }
    }
}

/** @brief The KST model's feed, its next command and its card. */
static inline void run_kst(void)
{
    kst_prog_feed_t f;
    memset(&f, 0, sizeof f);
    f.now_ms = nio_now;
    f.card = true;
    f.card_state = (uint8_t)CARD_STATE_MOUNTED;
    f.stopped = run.stopped;
    f.offs = v.node_offs;
    f.armed = ble_session()->st == (uint8_t)SNL_ARMED;
    rio_prog_kst_feed(&run.pub, &f);
    kst_panel_feed(&f);
    if (!run.have_cmd && kst_panel_take(&run.cmd)) {
        run.have_cmd = run.cmd.kind != KST_PROG_CMD_START
                       || kst_prog_gate_claim(&run.gate, run.cmd.id);
    }
    static char text[KST_PROG_FILE_MAX];
    if (kst_panel_file_take(text, sizeof text) != 0u) {
        kst_panel_file_done(true);
    }
    kst_prog_card_req_t req;
    kst_prog_card_done_t done;
    if (kst_panel_card_take(&req) && fake_card_run(&run.card, &req, &done)) {
        kst_panel_card_done(&done);
    }
}

/** @brief The surface's angle, as the angle source hands it on. */
static inline void run_angle(void)
{
    if (run.blind) {
        const servo_test_enc_t none = { .valid = false, .taken_ms = nio_now };
        servo_screen_encoder(&none);
        return;
    }
    const float deg = (run.sv.position_us - 1500.0f) * RUN_DEG_PER_US;
    if (fabsf(deg - run.at) > 0.15f) {
        run.at = deg;
        run.still = nio_now;
    }
    /* The node lies along the hinge on its X axis, or turned on its Y axis. */
    float axes[2];
    (void)hinge_sim(0.0f, -deg, run.turned ? 90.0f : 0.0f, axes);
    const bool y = settings_get_int(SET_NOD_AXIS) == 1;
    const float read = settings_get_int(SET_NOD_SIGN) == 1 ? -axes[y]
                                                           : axes[y];
    servo_angle_in_t in = { .valid = true, .deg = read,
                                  .still_ms = (uint16_t)(nio_now - run.still
                                                         > 60000u
                                                     ? 60000u
                                                     : nio_now - run.still),
                                  .taken_ms = nio_now };
    in.grav.n = 1u;
    in.grav.state = hinge_gravity(axes[0], axes[1], in.grav.g)
                        ? SERVO_GRAV_OK : SERVO_GRAV_UPRIGHT;
    servo_test_enc_t e;
    (void)servo_angle_enc(&in, &e);
    servo_screen_encoder(&e);
}

/** @brief Every 50ms: the node's packet, the screen, the panel's glue. */
static inline void run_frame(void)
{
    const int16_t ma = (int16_t)(run.sum / (float)run.n * 1000.0f + 0.5f);
    pkt_max = (int16_t)(run.top * 1000.0f + 0.5f);
    pkt_max = pkt_max == 0 ? 1 : pkt_max;
    run.sum = 0.0f;
    run.top = 0.0f;
    run.n = 0u;
    v.f.arm = ble_arm();
    srv_view_t ctl;                 /* the node's controller counts */
    ble_view(&ctl);
    v.safe_asks = ctl.safe_asks;
    if (run_see != NULL) {
        run_see();
    }
    run_kst();
    run_angle();
    if (run.cut) {                  /* no packet: the stream ages */
        now = nio_now;
        v.win_age_ms += 50u;
        v.fresh = v.win_age_ms < SRV_WIN_STALE_MS;
        push();
        run_feed(now);
        servo_screen_clock(now);
        scr->tick(0.05f);
        drain();
    } else {
        v.fresh = true;
        packet_at(nio_now, ma);
    }
    servo_screen_service();
    run_commands();
    ble_scope(servo_node_runs_scope());
    servo_node_runs_sessions(rio_errors(&nio_rio)
                             + rio_pulse_errors(&run.ru));
    const uint32_t e = run_errors();
    if (e != run.errors) {          /* each new one: STOP, everything off */
        run.errors = e;
        ++run.offs;
        run_stop(true);
    }
}

/** @brief One ms of everything but the `rio` task, which the tunnel may
 *         hold (nio_ms). */
static inline void run_ms(void)
{
    for (unsigned i = 0u; i < 10u; ++i) {
        kst_port_step(&run.page, !outputs_driving(&nio.bank), false, nio_now);
        run.kst.now_us += 100u;
    }
    nio.wire = kst_port_pin_mask(&run.page);
    run.clash += nio.wire != 0u && outputs_driving(&nio.bank) ? 1u : 0u;
    sim_power(&run.kst, !run.plain && run.power && (v.f.port_on & K_BIT) != 0u
                            && (v.f.flags & RCNODE_SF_RAIL) != 0u);
    const uint16_t us = nio_pulse_us(node_k);
    run.other += nio_pulses_beside(node_k);
    if (us != 0u) {
        const uint16_t d = us > run.pulse ? (uint16_t)(us - run.pulse)
                                          : (uint16_t)(run.pulse - us);
        run.jump = d > run.jump ? d : run.jump;
        run.pulse = us;
        run.lo = run.lo == 0u || us < run.lo ? us : run.lo;
        run.hi = us > run.hi ? us : run.hi;
    }
    const float a = servo_sim_step(
        &run.sv, sim_horn_cmd(run.kst.acting, run.pulse, 4.0f, false), nio_now);
    run.sum += a;
    run.top = a > run.top ? a : run.top;
    ++run.n;
    ble_ms(run.ask.seq, rio_pulse_state(&run.ru, run.ask.seq), &run.ask);
    if ((ble_arm() == RCNODE_SRV_ARMED) != outputs_driving(&nio.bank)) {
        nio_arm(ble_arm() == RCNODE_SRV_ARMED);
    }
    if (nio_now % 50u == 0u) {
        run_frame();
    }
}

/** @brief @p ms of the bench. */
static inline void run_for(uint32_t ms)
{
    const uint32_t end = nio_now + ms;
    while ((int32_t)(end - nio_now) > 0) {
        run_rio();
        nio_run(10u);
    }
}

/** @brief A field of the servo's registers set to @p dus, 0.1us. */
static inline void run_servo_us(kst_field_id_t id, int32_t dus)
{
    kst_image_t img;
    uint16_t raw = 0u;
    memcpy(img.r, run.kst.reg, sizeof img.r);
    CHECK(kst_field_raw_from_display(id, dus, &raw));
    (void)kst_field_set(&img, id, raw);
    memcpy(run.kst.reg, img.r, sizeof img.r);
}

/** @brief A new node of board 4 at 40000ms with a KST servo of 1000.0 to
 *         2000.0us on S@p k, nothing bound. */
static inline void run_fresh(unsigned k)
{
    memset(&run, 0, sizeof run);
    node_k = k;
    node_feed = NULL;
    nio_ms = NULL;
    nio_pages[NIO_PAGES - 1u] = (link_page_t){ LINK_PAGE_KST, LINK_KS_COUNT,
                                               run_page_read, run_page_write };
    sim_init(&run.kst);
    run.kst.needs_power_up = true;
    run_servo_us(KST_F_PULSE_LOWER, 10000);
    run_servo_us(KST_F_PULSE_UPPER, 20000);
    servo_sim_cfg_t sc;
    servo_sim_defaults(&sc);
    servo_sim_init(&run.sv, &sc);
    run.sv.position_us = 1500.0f;
    run.pulse = 1500u;
    run.power = true;
    fake_card_init(&run.card);
    kst_prog_gate_init(&run.gate);
    kst_port_hw_t hw;
    memset(&hw, 0, sizeof hw);
    hw.ports = LINK_PG_PORTS_MAX;
    hw.pin = run_hw_pin;
    hw.take = run_hw_take;
    hw.give = run_hw_give;
    hw.supply = run_hw_supply;
    hw.supply_set = run_hw_supply_set;
    hw.driver = sim_driver(&run.kst);
    CHECK(kst_port_init(&run.page, &hw));
    nio_fresh((uint16_t)OUTBIND_BOARD_RSN9, 40000u);
    rio_prog_init(&run.rp);
    rio_pulse_init(&run.ru);
}

/** @brief The bench up at 50000ms: the screen on @p fn, everything linked,
 *         the card of the node taken after 2100ms. */
static inline void run_up(servo_fn_t fn)
{
    nio_now = 50000u;
    nio_rio.snap.at_ms = nio_now;
    nio_rio.snap.from_ms = nio_now;
    node_feed = run_feed;
    ble_fresh(nio_now, 2100u);
    if (fn == SERVO_FN_RAUTO) {
        rauto_ready_up();
        angle_feed = false;
    } else {
        screen_on(fn, 5000u);
    }
    kst_panel_gate(&run.gate);
    settings_set(SET_LOG_USER, 1.0f);
    run.errors = run_errors();
    report_len = 0u;
    report[0] = '\0';
    nio_ms = run_ms;
    run_for(1500u);
}

/** @brief The programming port the suite gives S@p k: each of the four, the
 *         first with FUNC SERVO PWM from the start, the others with NONE. */
static inline uint8_t run_port(unsigned k)
{
    return (uint8_t)((k - 1u) % LINK_PG_PORTS_MAX);
}

/** @brief The port of S@p k set up on OUTPUTS: PROG PORT ticked there. */
static inline outputs_result_t run_bind_port(unsigned k)
{
    rio_bind_job_t j;
    rio_bind_res_t res;
    memset(&j, 0, sizeof j);
    j.seq = 1u;
    outbind_init(&j.bind);
    outbind_set_board(&j.bind, nio.board);
    j.kind = (uint8_t)RIO_BIND_PORT_ON;
    j.port = run_port(k);
    j.gpio = nio_gpio(k);
    rio_bind_run(&nio_rio, &j, 1000u, 2000u, nio_now, &res);
    nio_read_all();
    return (outputs_result_t)res.result;
}

/** @brief The port of S@p k freed: PROG PORT unticked. */
static inline outputs_result_t run_free_port(unsigned k)
{
    rio_bind_job_t j;
    rio_bind_res_t res;
    memset(&j, 0, sizeof j);
    j.seq = 2u;
    outbind_init(&j.bind);
    outbind_set_board(&j.bind, nio.board);
    j.kind = (uint8_t)RIO_BIND_PORT_OFF;
    j.port = run_port(k);
    rio_bind_run(&nio_rio, &j, 1000u, 2000u, nio_now, &res);
    nio_read_all();
    return (outputs_result_t)res.result;
}
