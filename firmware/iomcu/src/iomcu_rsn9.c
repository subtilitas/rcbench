/**
 * @file
 * @brief The rsn9 carrier's POWER page and rail controller
 *        (IOMCU_BOARD=rsn9): the rsn_* functions of iomcu.h for board 4,
 *        and iomcu_rsn9.h.
 *
 * The page keeps board 3's rules for registers 0 to 5 (power_page.h): RAIL
 * and PORT_WANT as the panel writes them, the throttle hold of rail_bind.h,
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
 * Programming sessions (prog_rail.h) do not switch the converter: their
 * supply is the SUPPLY page's, as on boards 1 and 2.
 *
 * SPDX-License-Identifier: MIT
 */
#include "iomcu.h"

#if defined(IOMCU_BOARD_RSN9) && IOMCU_BOARD_RSN9

#include <string.h>

#include "pico/stdlib.h"

#include "iomcu_rsn9.h"
#include "iomcu_rsn9_hw.h"
#include "power_page.h"
#include "rail_bind.h"
#include "rsn9_pins.h"
#include "rsn9_power.h"
#include "rsn9_rail.h"

_Static_assert(RSN9_INA_COUNT == RSN9_INA_PARTS,
               "rsn9_pins.h and rsn9_rail.h count the INA3221s alike");
_Static_assert(RSN9_SHUNT_DMOHM * 100u == RSN9_SHUNT_UOHM,
               "SENSE's port shunt is the rail controller's");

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
    return power_throttle(&s_outputs, &s_prog, outbind_roles(IOMCU_BOARD_ID));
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
        rsn9_status_t st;
        status(&st);
        trip = rsn9_power_trip(was, &st, s_req_on);
        if (st.state == RSN9_ST_FAULT && was != RSN9_ST_FAULT) {
            s_kept = st.reason;
        }
    }
    if (s_off_owed && !rsn9_power_own_pause(s_rail9.state)) {
        s_off_owed = false;
        if (!safety_gate_supply_ok(&s_beat, &s_dev)) {
            power_off(&s_power);
            ctl_off();
        }
    }
    if (trip != 0u) {
        power_trip(&s_power, trip);
    }
    (void)power_hold(&s_power, throttles());
    drive();
    return trip;
}

void rsn_throttle_hold(void)
{
    (void)rail_bind_hold(&s_power, &s_outputs, &s_prog,
                         outbind_roles(IOMCU_BOARD_ID));
    drive();
}

void rsn_prog_pin(uint8_t pin) { (void)pin; }

bool rsn_prog_view(supply_port_view_t *out)
{
    (void)out;
    return false;
}

int rsn_prog_set(bool on, uint16_t mv, uint16_t ma)
{
    (void)on;
    (void)mv;
    (void)ma;
    return -1;
}

void rsn_prog_tell(void) {}

uint8_t rsn_prog_refused(void) { return 0u; }

uint16_t rsn_lock(void) { return 0u; }

bool rsn_esc_refused(void) { return false; }

bool rsn_esc_open_ok(uint8_t pin)
{
    (void)pin;
    return true;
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
    const power_ctx_t c = page_ctx();
    if (plan.off_first) {
        /* RAIL 0 first, whatever the rest of the write is answered. */
        static const uint16_t k_off = 0u;
        (void)power_write(&s_power, LINK_PW_RAIL, 1u, &k_off, &c);
        ctl_off();
    }
    uint8_t nack = plan.nack;
    if (nack == (uint8_t)LINK_NACK_BAD_VALUE && off == LINK_PW_RAIL && in[0] == 1u
        && !power_rail(&s_power) && rsn9_power_refusal(&st) != RSN9_R_NONE) {
        s_kept = rsn9_power_refusal(&st);
    }
    if (nack == 0u && plan.page_n != 0u) {
        nack = power_write(&s_power, off, plan.page_n, in, &c);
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
