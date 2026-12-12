/**
 * @file
 * @brief The rsn9 carrier's POWER page and rail controller
 *        (IOMCU_BOARD=rsn9): the rsn_* functions of iomcu.h for board 4,
 *        and iomcu_rsn9.h.
 *
 * Every decision is shared/rsn9/rsn9_glue.c's, which the host suite runs
 * against the board model; this file reads the pages, the sessions and
 * the heartbeat into it (rsn9_glue_in_t) and passes on what it decides.
 * The page keeps board 3's rules for registers 0 to 5 (power_page.h): RAIL
 * and PORT_WANT as the panel writes them, the throttle hold of rail_bind.h
 * (without an ESC wire or YGE target a session holds),
 * and power_off() for a lost heartbeat, the link failsafe and a STOP.  What
 * the page decides drives the rail controller (shared/rsn9/rsn9_rail.h) in
 * place of the pins: RAIL as rsn9_rail_request() at RAIL_MV, each port of
 * PORT_ON with a switch as rsn9_rail_port_enable().  Registers 6 to 12 and
 * the trips are rsn9_power.h's.
 *
 * The controller steps once a millisecond from rsn_pass(), on core 0.  Its
 * transactions on I2C1 (the TPS55285) are core 0's own; the ones on I2C0
 * (the INA3221s, the HUSB238) go through core 1's sensor queue ahead of
 * SENSE's, waited for at most 2,500us (iomcu_rsn9_hw.c, sense_i2c.h).  A failure while the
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
 * as live too (rsn9_ctl_port_gate()): the link failsafe stops it at
 * once, a STOP in that F8 reaches it when F8 ends, with the rail off
 * meanwhile.  An ESC wire or YGE target the session holds is no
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

#include "iomcu_rsn9.h"
#include "iomcu_rsn9_hw.h"
#include "rail_bind.h"
#include "rsn9_glue.h"
#include "rsn9_kv.h"
#include "rsn9_pins.h"
#include "rsn9_power.h"
#include "rsn9_rail.h"

_Static_assert(RSN9_INA_COUNT == RSN9_INA_PARTS,
               "rsn9_pins.h and rsn9_rail.h count the INA3221s alike");
_Static_assert(RSN9_SHUNT_DMOHM * 100u == RSN9_SHUNT_UOHM,
               "SENSE's port shunt is the rail controller's");

/** @brief Board 4's page, controller and session. */
static rsn9_glue_t s_g;
/** @brief The output of the pin a programming page last asked for. */
static int s_asked_k = PROG_RAIL_NO_PORT;

/**
 * @brief The output a pin is.
 *
 * @param pin The GPIO.
 * @return    0 to 8, or PROG_RAIL_NO_PORT.
 */
static int out_of(unsigned pin)
{
    return rsn9_glue_out_of(outbind_roles(IOMCU_BOARD_ID), pin);
}

/**
 * @brief The session's output (rsn9_glue_session_port()): the ESC wire
 *        target's while the ESC_WIRE page is held, so a pin another page
 *        asked for in STOPPING or NOT_BACK does not move it.
 *
 * @return 0 to 8, or PROG_RAIL_NO_PORT.
 */
static int session_port(void)
{
    const uint8_t q = (uint8_t)((kst_port_quiet_mask(&s_kst)
                                 | hitec_port_quiet_mask(&s_hitec)
                                 | yge_port_quiet_mask(&s_yge))
                                & ((1u << IOMCU_PROG_PORTS) - 1u));
    return rsn9_glue_session_port(&s_prog, IOMCU_PROG_PORTS, q,
                                  esc_port_target_pins(&s_esc), s_asked_k,
                                  outbind_roles(IOMCU_BOARD_ID));
}

/**
 * @brief What the decisions read now.
 *
 * @param in Takes it.
 */
static void read_in(rsn9_glue_in_t *in)
{
    memset(in, 0, sizeof(*in));
    in->sp       = &s_supply;
    in->beat_ok  = safety_gate_supply_ok(&s_beat, &s_dev);
    in->throttle = power_throttle(&s_outputs, &s_prog,
                                  outbind_roles(IOMCU_BOARD_ID));
    in->active   = rsn9_glue_active(&s_outputs, &s_prog,
                                    outbind_roles(IOMCU_BOARD_ID),
                                    thru_active());
    in->k        = session_port();
    in->esc_held = esc_port_supply_hold(&s_esc)
                   || yge_port_supply_hold(&s_yge);
    rsn9_glue_hold(in, ports_hold_supply(), esc_port_supply_hold(&s_esc),
                   yge_port_supply_hold(&s_yge), ports_writing(),
                   esc_port_writing(&s_esc), yge_port_writing(&s_yge));
}

void rsn_pins_off(void) {}

void rsn_boot(iomcu_state_t *s)
{
    (void)s;
    rsn9_glue_init(&s_g, rsn9_hw(), rsn9_chip_refused());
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
    return power_faults(&s_g.pg);
}

void rsn_off(void)
{
    if (rsn9_glue_off(&s_g)) {
        rsn9_off();
    }
}

uint16_t rsn_pass(uint32_t now)
{
    rsn9_glue_in_t in;
    read_in(&in);
    return rsn9_glue_pass(&s_g, &in, now);
}

void rsn_throttle_hold(void)
{
    rsn9_glue_in_t in;
    read_in(&in);
    rsn9_glue_throttle_hold(&s_g, &in);
}

void rsn_prog_pin(uint8_t pin)
{
    s_asked_k = out_of(pin);
}

bool rsn_prog_view(supply_port_view_t *out)
{
    rsn9_glue_in_t in;
    read_in(&in);
    rsn9_glue_view(&s_g, &in, out);
    return true;
}

int rsn_prog_set(bool on, uint16_t mv, uint16_t ma)
{
    (void)ma;   /* IOUT_LIMIT and the port's critical limit stand */
    rsn9_glue_in_t in;
    read_in(&in);
    uint16_t dropped = 0u;
    const bool taken = rsn9_glue_set(&s_g, &in, on, mv, s_now_ms, &dropped);
    /* The ports the session switched off: their PASS SOURCE goes to OFF. */
    thru_drop(dropped);
    return taken ? 1 : 0;
}

void rsn_prog_tell(void)
{
    rsn9_glue_in_t in;
    read_in(&in);
    rsn9_glue_tell(&s_g, &in, s_now_ms);
}

void rsn9_ctl_port_gate(bool supply_ok, bool failsafe, bool gate_off,
                        bool disarm, bool *safe, bool *stop)
{
    rsn9_glue_port_gate(&s_g, supply_ok, failsafe, gate_off, disarm, safe,
                        stop);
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
    return rsn9_glue_open(kst_port_quiet_mask(&s_kst),
                          hitec_port_quiet_mask(&s_hitec),
                          yge_port_quiet_mask(&s_yge),
                          esc_port_supply_hold(&s_esc));
}

uint8_t rsn_prog_refused(void)
{
    int k_of[IOMCU_PROG_PORTS];
    rsn9_glue_k_of(&s_prog, IOMCU_PROG_PORTS, outbind_roles(IOMCU_BOARD_ID),
                   k_of);
    /* One programming session at a time on the board. */
    return rsn9_glue_refused(&s_g, rsn9_glue_active(&s_outputs, &s_prog,
                                                    outbind_roles(IOMCU_BOARD_ID),
                                                    thru_active()),
                             k_of, IOMCU_PROG_PORTS, open_sessions());
}

uint16_t rsn_lock(void)
{
    return rail_bind_lock(&s_g.pg, open_sessions() != 0u, session_port());
}

bool rsn_esc_refused(void)
{
    return s_g.pg.bec != 0u;
}

bool rsn_esc_open_ok(uint8_t pin)
{
    const uint8_t held = (uint8_t)(kst_port_quiet_mask(&s_kst)
                                   | hitec_port_quiet_mask(&s_hitec));
    return rsn9_glue_esc_open_ok(&s_g,
                                 rsn9_glue_active(&s_outputs, &s_prog,
                                                  outbind_roles(IOMCU_BOARD_ID),
                                                  thru_active()),
                                 out_of(pin), held);
}

void power_page_rd(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    rsn9_glue_page_rd(&s_g, rsn9_pause_reg(), off, n, out);
}

uint8_t power_page_wr(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    (void)ctx;
    rsn9_glue_in_t gi;
    read_in(&gi);
    return rsn9_glue_page_wr(&s_g, &gi, off, n, in, s_now_ms);
}

void rsn9_ctl_status(rsn9_status_t *st)
{
    rsn9_rail_status(&s_g.ctl, st);
}

rsn9_reason_t rsn9_ctl_kept(void)
{
    return s_g.kept;
}

bool rsn9_ctl_requested(void)
{
    return s_g.req_on;
}

uint8_t rsn9_ctl_test(uint8_t tests)
{
    return rsn9_glue_test(&s_g, safety_gate_supply_ok(&s_beat, &s_dev),
                          s_outputs.armed, tests);
}

bool rsn9_ctl_busy(void)
{
    return rsn9_power_busy(s_g.ctl.state);
}

size_t rsn9_ctl_kv(char *buf, size_t cap)
{
    rsn9_status_t st;
    rsn9_rail_status(&s_g.ctl, &st);
    uint16_t pw[RSN9_KV_POWER_REGS];
    rsn9_glue_page_rd(&s_g, rsn9_pause_reg(), 0u, (uint8_t)RSN9_KV_POWER_REGS,
                      pw);
    const rsn9_hw_t *hw = rsn9_hw();
    const rsn9_kv_hw_t pins = {
        .kept      = s_g.kept,
        .asked     = s_g.req_on,
        .rail_en   = rsn9_rail_en_level(),
        .cut       = rsn9_cut(),
        .hb        = hw->hb_running(hw->ctx),
        .crit_n    = hw->crit_n(hw->ctx),
        .tps_int_n = hw->tps_int_n(hw->ctx),
    };
    rsn9_kv_t kv;
    rsn9_kv_fill(&st, pw, &pins, &kv);
    return rsn9_kv_format(&kv, buf, cap);
}

#endif /* IOMCU_BOARD_RSN9 */
