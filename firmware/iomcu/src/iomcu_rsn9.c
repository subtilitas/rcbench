/**
 * @file
 * @brief The rsn9 carrier's POWER page and rail controller
 *        (IOMCU_BOARD=rsn9): the rsn_* functions of iomcu.h for board 4,
 *        and iomcu_rsn9.h.
 *
 * The page keeps board 3's rules for registers 0 to 5 (power_page.h): RAIL
 * and PORT_WANT as the panel writes them, the throttle hold of rail_bind.h
 * (without an ESC wire or YGE target a session holds),
 * and power_off() for a lost heartbeat, the link failsafe and a STOP.  What
 * the page decides drives the rail controller (shared/rsn9/rsn9_rail.h) in
 * place of the pins: RAIL as rsn9_rail_request() at RAIL_MV, each port of
 * PORT_ON with a switch as rsn9_rail_port_enable().  Registers 6 to 12 and
 * the trips are rsn9_power.h's.
 *
 * The controller steps once a millisecond from rsn_pass(), on core 0, with
 * every I2C transaction its own (iomcu_rsn9_hw.c).  A failure while the
 * page asks for the rail trips the page (LINK_PW_TRIP_RAIL): the bench goes
 * SAFE with every output off, and REASON keeps the cause until the next
 * RAIL 1 is taken.
 *
 * F8 pauses the heartbeat on purpose.  While the controller is in F8 a
 * lost heartbeat does not switch the page off: the controller judges the
 * rail's fall itself and fails NO_HEARTBEAT when the heartbeat does not
 * return.  When F8 ends with the heartbeat or the link still lost, the
 * page goes off then.  The bank's own outputs go off on the loss as on
 * every board: an armed bench goes SAFE at the first rail start after a
 * restart.
 *
 * Programming on the rail (rsn9_prog.h): a KST, Hitec, ESC wire or YGE
 * session's supply is the converter through its output's switch.  Its
 * voltage becomes RAIL_MV, its ON from RAIL 0 starts the rail, and port k
 * follows once the controller's RAIL readings show the voltage.  The
 * session's output is found as on board 3 (iomcu_rsn.c): the pin its
 * programming port holds, the ESC wire line's pin, or the pin the page
 * last asked for.  A refusal by the controller is kept for REASON as a
 * refused RAIL 1 is.  During F8 a pending ON is judged with the
 * heartbeat taken as live, as the page is; when F8 ends without it, the
 * session's ON stands refused with the page's OFF.  In the F8 of a start
 * the holding session's own ON began, its port step takes the heartbeat
 * as live too (rsn9_ctl_session_pause()); STOP and the link failsafe are
 * judged as they are.  An ESC wire or YGE target the session holds is no
 * throttle to the session's rules or the per-pass hold.  A panel's RAIL 0
 * during a session's write reaches the controller when the write hold
 * ends.
 *
 * SPDX-License-Identifier: MIT
 */
#include "iomcu.h"

#if defined(IOMCU_BOARD_RSN9) && IOMCU_BOARD_RSN9

#include <string.h>

#include "pico/stdlib.h"

#include "board_fix.h"
#include "iomcu_rsn9.h"
#include "iomcu_rsn9_hw.h"
#include "power_page.h"
#include "prog_rail.h"
#include "rail_bind.h"
#include "rsn9_power.h"
#include "rsn9_prog.h"
#include "rsn9_rail.h"

/** @brief The POWER page's registers 0 to 5. */
static power_page_t s_power;
/** @brief The rail controller. */
static rsn9_rail_t s_rail9;
/** @brief The controller's last step, ms. */
static uint32_t s_step_ms;
/** @brief RAIL_MV. */
static uint16_t s_set_mv = LINK_PW_MV_DEFAULT;
/** @brief The rail as last asked of the controller. */
static bool s_req_on;
/** @brief The set point as last asked of it, mV. */
static uint16_t s_req_mv;
/** @brief The ports as last asked of it. */
static uint16_t s_req_ports;
/** @brief REASON's failure, kept until a RAIL 1 is taken. */
static rsn9_reason_t s_kept;
/** @brief A lost heartbeat or link during F8, judged when F8 ends. */
static bool s_off_owed;
/** @brief The programming session on the rail. */
static prog_rail_t s_prog_rail;
/** @brief The output of the pin a programming page last asked for. */
static int s_asked_k = PROG_RAIL_NO_PORT;
/** @brief The controller's steps, each with a RAIL reading: the session's
 *         fresh samples. */
static uint16_t s_samples;
/** @brief The session's ON started the rail, and that start runs. */
static bool s_started;

static int session_port(void);

/**
 * @brief The controller's report.
 *
 * @param st  Receives it.
 */
static void status(rsn9_status_t *st)
{
    rsn9_rail_status(&s_rail9, st);
}

/**
 * @brief The ports whose output is a throttle (power_throttle()).
 *
 * @return Bit k for port k.
 */
static uint16_t throttles(void)
{
    /* An ESC wire or YGE target the session holds is not judged a
     * throttle: the session holds its generator. */
    return rsn9_prog_throttle(power_throttle(&s_outputs, &s_prog,
                                             outbind_roles(IOMCU_BOARD_ID)),
                              session_port(),
                              esc_port_supply_hold(&s_esc)
                                  || yge_port_supply_hold(&s_yge));
}

/**
 * @brief What the page decides, to the controller: RAIL at RAIL_MV, each
 *        port of PORT_ON.  Only a change is passed on, so a console test
 *        run is not cut by a RAIL 0 that stands.
 */
static void drive(void)
{
    const bool on = !rsn9_chip_refused() && power_rail_driven(&s_power);
    if (on != s_req_on || (on && s_set_mv != s_req_mv)) {
        if (on && !s_req_on) {
            s_kept = RSN9_R_NONE;   /* a taken RAIL 1 */
        }
        rsn9_rail_request(&s_rail9, on, s_set_mv);
        s_req_on = on;
        s_req_mv = s_set_mv;
    }
    const uint16_t ports = on ? power_port_on(&s_power) : 0u;
    for (uint8_t k = 0u; k < LINK_PW_PORTS; ++k) {
        const uint16_t bit = (uint16_t)(1u << k);
        if (((ports ^ s_req_ports) & bit) != 0u) {
            rsn9_rail_port_enable(&s_rail9, k, (ports & bit) != 0u);
        }
    }
    s_req_ports = ports;
}

/**
 * @brief What a POWER write is judged against.
 *
 * @return The heartbeat, the limits and the throttle ports.
 */
static power_ctx_t page_ctx(void)
{
    const power_ctx_t c = {
        .beat_alive  = safety_gate_supply_ok(&s_beat, &s_dev),
        .limits_held = true,   /* the controller writes them at each start */
        .throttle    = throttles(),
    };
    return c;
}

/**
 * @brief An explicit OFF reaches the controller whatever the page holds:
 *        an OFF from the page (a write starting with RAIL 0), a lost
 *        heartbeat, the link failsafe or a STOP.  It ends a console test
 *        run with the rail off and clears a failure that does not hold,
 *        also when RAIL already read 0 (drive() passes on changes only).
 */
static void ctl_off(void)
{
    rsn9_rail_request(&s_rail9, false, s_set_mv);
}

void rsn_pins_off(void) {}

void rsn_boot(iomcu_state_t *s)
{
    (void)s;
    rsn9_rail_init(&s_rail9, rsn9_hw());
    rsn9_status_t st;
    status(&st);
    power_init(&s_power, st.sw_fitted, !rsn9_chip_refused());
    prog_rail_init(&s_prog_rail);
}

bool rsn_chip_refused(void)
{
    return rsn9_chip_refused();
}

void rsn_link(link_dev_t *d)
{
    (void)d;    /* rsn9_link() refuses the drive on a refused chip */
}

uint16_t rsn_faults(void)
{
    return power_faults(&s_power);
}

void rsn_off(void)
{
    if (rsn9_power_own_pause(s_rail9.state)) {
        s_off_owed = true;      /* F8's own pause: judged when F8 ends */
        return;
    }
    power_off(&s_power);
    prog_rail_off(&s_prog_rail);
    ctl_off();
    drive();
    rsn9_off();
}

uint16_t rsn_pass(uint32_t now)
{
    uint16_t trip = 0u;
    if (now != s_step_ms) {
        s_step_ms = now;
        const rsn9_state_t was = s_rail9.state;
        rsn9_rail_step(&s_rail9, now);
        ++s_samples;
        rsn9_status_t st;
        status(&st);
        s_power.bec = st.bec;   /* the controller's BEC check */
        trip = rsn9_power_trip(was, &st, s_req_on);
        if (st.state == RSN9_ST_FAULT && was != RSN9_ST_FAULT) {
            s_kept = st.reason;
        }
    }
    if (s_off_owed && !rsn9_power_own_pause(s_rail9.state)) {
        s_off_owed = false;
        if (!safety_gate_supply_ok(&s_beat, &s_dev)) {
            power_off(&s_power);
            prog_rail_off(&s_prog_rail);
            ctl_off();
        }
    }
    if (trip != 0u) {
        power_trip(&s_power, trip);
        prog_rail_off(&s_prog_rail);    /* no session switches a trip on */
    }
    (void)power_hold(&s_power, throttles());
    drive();
    return trip;
}

void rsn_throttle_hold(void)
{
    (void)power_hold(&s_power, throttles());
    drive();
}

/**
 * @brief The output a pin is, 0 to 8.
 *
 * @param pin The GPIO.
 * @return    The output, or PROG_RAIL_NO_PORT.
 */
static int out_of(unsigned pin)
{
    const int k = board_fix_out_index(outbind_roles(IOMCU_BOARD_ID), pin);
    return (k >= 0 && k < (int)LINK_PW_PORTS) ? k : PROG_RAIL_NO_PORT;
}

/**
 * @brief The ports whose channel is active: an OUTPUTS slot, or a
 *        programming port with a function, bound to the port's pin, or a
 *        channel on PASS-THROUGH.
 *
 * @return Bit k for port k.
 */
static uint16_t active_ports(void)
{
    uint16_t m = thru_active();
    for (unsigned i = 0; i < OUT_MAX_SLOTS; ++i) {
        const int k = (s_outputs.slot[i].driver != OUT_DRIVER_NONE)
                          ? out_of(s_outputs.slot[i].pin) : PROG_RAIL_NO_PORT;
        m |= (k >= 0) ? (uint16_t)(1u << (unsigned)k) : 0u;
    }
    for (uint8_t q = 0u; q < prog_port_count(&s_prog); ++q) {
        const uint8_t pin = prog_port_pin(&s_prog, q);
        const int k = (pin != PROG_PORT_NO_PIN
                       && prog_port_func(&s_prog, q) != LINK_PG_FN_NONE)
                          ? out_of(pin) : PROG_RAIL_NO_PORT;
        m |= (k >= 0) ? (uint16_t)(1u << (unsigned)k) : 0u;
    }
    return m;
}

/**
 * @brief What the session's rules are judged against now: the page's
 *        heartbeat, limits and throttle ports, and the active ports.
 *
 * @param c     Takes it.
 * @param pause true to take the heartbeat as live while the controller is
 *              in F8, its own pause: for a pending ON's judgement only.
 */
static void rail_ctx(prog_rail_ctx_t *c, bool pause)
{
    c->power  = page_ctx();
    c->active = active_ports();
    if (pause && rsn9_power_own_pause(s_rail9.state)) {
        c->power.beat_alive = true;
    }
}

/**
 * @brief Board 4's side of a session, read now.
 *
 * @param io Takes it.
 */
static void prog_io(rsn9_prog_io_t *io)
{
    io->pg      = &s_power;
    io->sp      = &s_supply;
    io->set_mv  = &s_set_mv;
    status(&io->st);
    io->samples = s_samples;
}

/**
 * @brief The session's output: its programming port's pin while KST,
 *        HITEC or YGE_PROG holds one, the ESC wire line's pin while it has
 *        one, else the pin last asked for.
 *
 * @return The output, or PROG_RAIL_NO_PORT.
 */
static int session_port(void)
{
    const uint8_t q = (uint8_t)((kst_port_quiet_mask(&s_kst)
                                 | hitec_port_quiet_mask(&s_hitec)
                                 | yge_port_quiet_mask(&s_yge))
                                & ((1u << IOMCU_PROG_PORTS) - 1u));
    for (uint8_t i = 0u; i < IOMCU_PROG_PORTS; ++i) {
        if ((q & (1u << i)) != 0u) {
            const uint8_t pin = prog_port_pin(&s_prog, i);
            return (pin != PROG_PORT_NO_PIN) ? out_of(pin)
                                             : PROG_RAIL_NO_PORT;
        }
    }
    const uint64_t esc = esc_port_pins(&s_esc);
    for (unsigned pin = 0u; pin < 64u; ++pin) {
        if ((esc & ((uint64_t)1u << pin)) != 0u) {
            return out_of(pin);
        }
    }
    return s_asked_k;
}

void rsn_prog_pin(uint8_t pin)
{
    s_asked_k = out_of(pin);
}

bool rsn_prog_view(supply_port_view_t *out)
{
    rsn9_prog_io_t io;
    prog_io(&io);
    prog_rail_port(&s_prog_rail, session_port());
    rsn9_prog_view(&s_prog_rail, &io, out);
    return true;
}

int rsn_prog_set(bool on, uint16_t mv, uint16_t ma)
{
    (void)ma;   /* IOUT_LIMIT and the port's critical limit stand */
    prog_rail_ctx_t c;
    rail_ctx(&c, false);
    prog_rail_port(&s_prog_rail, session_port());
    rsn9_prog_io_t io;
    prog_io(&io);
    const uint16_t was = s_prog_rail.dropped;
    const bool driven = power_rail_driven(&s_power);
    rsn9_reason_t why = RSN9_R_NONE;
    const bool taken = rsn9_prog_set(&s_prog_rail, &io, on, mv, &c, s_now_ms,
                                     &why);
    if (rsn9_prog_started(driven, taken, on, &s_power)) {
        s_started = true;
    }
    if (why != RSN9_R_NONE) {
        s_kept = why;           /* REASON, as for a refused RAIL 1 */
    }
    /* The ports the session switched off: their PASS SOURCE goes to OFF. */
    thru_drop((uint16_t)(s_prog_rail.dropped & ~was));
    drive();
    return taken ? 1 : 0;
}

void rsn_prog_tell(void)
{
    const bool held = ports_hold_supply() || esc_port_supply_hold(&s_esc)
                      || yge_port_supply_hold(&s_yge);
    const bool writing = ports_writing() || esc_port_writing(&s_esc);
    prog_rail_port(&s_prog_rail, session_port());
    prog_rail_ctx_t c;
    rail_ctx(&c, true);
    rsn9_prog_io_t io;
    prog_io(&io);
    rsn9_prog_tell(&s_prog_rail, &io, held, writing, &c, s_now_ms);
    drive();
    s_started = rsn9_prog_start_runs(s_started, held,
                                     power_rail_driven(&s_power),
                                     s_rail9.state);
}

bool rsn9_ctl_session_pause(void)
{
    return rsn9_prog_own_pause(s_started, s_prog_rail.held, s_rail9.state);
}

/**
 * @brief The programming sessions open now: each programming port a KST,
 *        HITEC or YGE_PROG session holds out of PWM, every port while the
 *        ESC_WIRE page holds its line.
 *
 * @return Bit q for programming port q; 0 with no session.
 */
static uint8_t open_sessions(void)
{
    return (uint8_t)(kst_port_quiet_mask(&s_kst)
                     | hitec_port_quiet_mask(&s_hitec)
                     | yge_port_quiet_mask(&s_yge)
                     | (esc_port_supply_hold(&s_esc) ? 0xFFu : 0u));
}

uint8_t rsn_prog_refused(void)
{
    /* CONNECT's rules read the BEC check and the active ports only. */
    prog_rail_ctx_t c;
    memset(&c, 0, sizeof(c));
    c.active = active_ports();
    int k_of[IOMCU_PROG_PORTS];
    for (uint8_t q = 0u; q < IOMCU_PROG_PORTS; ++q) {
        const uint8_t pin = prog_port_pin(&s_prog, q);
        k_of[q] = (pin != PROG_PORT_NO_PIN) ? out_of(pin) : PROG_RAIL_NO_PORT;
    }
    /* One programming session at a time on the board. */
    return prog_rail_connect_mask(&s_power, k_of, IOMCU_PROG_PORTS,
                                  open_sessions(), &c);
}

uint16_t rsn_lock(void)
{
    return rail_bind_lock(&s_power, open_sessions() != 0u, session_port());
}

bool rsn_esc_refused(void)
{
    return s_power.bec != 0u;
}

bool rsn_esc_open_ok(uint8_t pin)
{
    prog_rail_ctx_t c;
    memset(&c, 0, sizeof(c));
    c.active = active_ports();
    const uint8_t held = (uint8_t)(kst_port_quiet_mask(&s_kst)
                                   | hitec_port_quiet_mask(&s_hitec));
    return prog_rail_open_ok(&s_power, out_of(pin), held, &c);
}

void power_page_rd(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    rsn9_status_t st;
    status(&st);
    uint16_t regs[LINK_PW_COUNT_RSN9];
    power_read(&s_power, 0u, LINK_PW_COUNT, regs);
    regs[LINK_PW_FITTED]  = rsn9_power_fitted(&st);
    regs[LINK_PW_PORT_ON] = st.ports;
    /* The session's output reads wanted, so the panel's write keeps it. */
    if (s_power.fitted != 0u) {
        regs[LINK_PW_PORT_WANT] |= prog_rail_claim(&s_prog_rail);
    }
    rsn9_power_regs(&st, s_set_mv, s_kept, rsn9_pause_reg(),
                    &regs[LINK_PW_RAIL_MV]);
    for (unsigned i = 0; i < n; ++i) {
        const unsigned r = (unsigned)off + i;
        out[i] = (r < LINK_PW_COUNT_RSN9) ? regs[r] : 0u;
    }
}

uint8_t power_page_wr(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    (void)ctx;
    rsn9_status_t st;
    status(&st);
    rsn9_power_plan_t plan;
    rsn9_power_plan(off, n, in, &st, power_rail(&s_power), &plan);
    prog_rail_ctx_t c;
    rail_ctx(&c, false);
    if (plan.off_first) {
        /* RAIL 0 first, whatever the rest of the write is answered; it
         * stands for a session that holds its port. */
        static const uint16_t k_off = 0u;
        (void)prog_rail_write(&s_prog_rail, &s_power, LINK_PW_RAIL, 1u,
                              &k_off, &c, s_now_ms);
        /* Not while a session's write holds the rail: the OFF reaches the
         * controller when the hold ends (drive()). */
        if (rsn9_prog_off_now(&s_power)) {
            ctl_off();
        }
    }
    uint8_t nack = plan.nack;
    if (nack == (uint8_t)LINK_NACK_BAD_VALUE && off == LINK_PW_RAIL && in[0] == 1u
        && !power_rail(&s_power) && rsn9_power_refusal(&st) != RSN9_R_NONE) {
        s_kept = rsn9_power_refusal(&st);
    }
    /* The session's voltage stands while it holds its port's supply. */
    if (nack == 0u && plan.set_mv && plan.mv != s_set_mv && s_prog_rail.held
        && s_prog_rail.port != PROG_RAIL_NO_PORT) {
        nack = (uint8_t)LINK_NACK_BUSY;
    }
    /* No port with a source of its own (BEC) is switched on. */
    if (nack == 0u && plan.page_n != 0u
        && rsn9_prog_bec_refuses(&s_power, off, plan.page_n, in)) {
        nack = (uint8_t)LINK_NACK_BAD_VALUE;
    }
    if (nack == 0u && plan.page_n != 0u) {
        nack = prog_rail_write(&s_prog_rail, &s_power, off, plan.page_n, in,
                               &c, s_now_ms);
    }
    if (nack == 0u && plan.set_mv) {
        s_set_mv = plan.mv;
    }
    drive();
    return nack;
}

void rsn9_ctl_status(rsn9_status_t *st)
{
    status(st);
}

rsn9_reason_t rsn9_ctl_kept(void)
{
    return s_kept;
}

bool rsn9_ctl_requested(void)
{
    return s_req_on;
}

uint8_t rsn9_ctl_test(uint8_t tests)
{
    rsn9_status_t st;
    status(&st);
    if (rsn9_chip_refused() || !safety_gate_supply_ok(&s_beat, &s_dev)) {
        return (uint8_t)LINK_NACK_NOT_ARMED;
    }
    if (s_outputs.armed || s_req_on || power_rail(&s_power)) {
        return (uint8_t)LINK_NACK_BUSY;
    }
    if (st.state == RSN9_ST_FAULT && !st.latched) {
        /* A failure that does not hold clears as RAIL 0 clears it. */
        ctl_off();
        status(&st);
    }
    if (rsn9_power_refusal(&st) != RSN9_R_NONE) {
        return (uint8_t)LINK_NACK_BAD_VALUE;
    }
    return rsn9_rail_test(&s_rail9, tests) ? 0u : (uint8_t)LINK_NACK_BUSY;
}

bool rsn9_ctl_busy(void)
{
    return rsn9_power_busy(s_rail9.state);
}

#endif /* IOMCU_BOARD_RSN9 */
