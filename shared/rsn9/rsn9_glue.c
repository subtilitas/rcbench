/**
 * @file
 * @brief Board 4's POWER page, rail controller and programming sessions
 *        wired together; see rsn9_glue.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rsn9_glue.h"

#include <stddef.h>
#include <string.h>

#include "board_fix.h"
#include "link_msg.h"
#include "rsn9_power.h"
#include "rsn9_prog.h"

/**
 * @brief The bit of a port, 0 for none.
 *
 * @param k The port.
 * @return  1 << k for 0 to 8; 0 otherwise.
 */
static uint16_t bit_of(int k)
{
    if (k < 0 || k >= (int)LINK_PW_PORTS) {
        return 0u;
    }
    return (uint16_t)(1u << (unsigned)k);
}

void rsn9_glue_init(rsn9_glue_t *g, const rsn9_hw_t *hw, bool chip_refused)
{
    memset(g, 0, sizeof(*g));
    g->set_mv = (uint16_t)LINK_PW_MV_DEFAULT;
    g->chip_refused = chip_refused;
    g->dis_k = PROG_RAIL_NO_PORT;
    rsn9_rail_init(&g->ctl, hw);
    rsn9_status_t st;
    rsn9_rail_status(&g->ctl, &st);
    power_init(&g->pg, st.sw_fitted, !chip_refused);
    prog_rail_init(&g->rail);
}

int rsn9_glue_out_of(const outbind_roles_t *roles, unsigned pin)
{
    const int k = board_fix_out_index(roles, pin);
    return (k >= 0 && k < (int)LINK_PW_PORTS) ? k : PROG_RAIL_NO_PORT;
}

uint16_t rsn9_glue_active(const outputs_t *o, const prog_port_t *pp,
                          const outbind_roles_t *roles, uint16_t thru)
{
    uint16_t m = thru;
    for (unsigned i = 0; i < OUT_MAX_SLOTS; ++i) {
        if (o->slot[i].driver != OUT_DRIVER_NONE) {
            m |= bit_of(rsn9_glue_out_of(roles, o->slot[i].pin));
        }
    }
    for (uint8_t q = 0u; q < prog_port_count(pp); ++q) {
        const uint8_t pin = prog_port_pin(pp, q);
        if (pin != PROG_PORT_NO_PIN
            && prog_port_func(pp, q) != LINK_PG_FN_NONE) {
            m |= bit_of(rsn9_glue_out_of(roles, pin));
        }
    }
    return m;
}

int rsn9_glue_session_port(const prog_port_t *pp, uint8_t ports,
                           uint8_t quiet, uint64_t esc_pins, int asked_k,
                           const outbind_roles_t *roles)
{
    for (uint8_t i = 0u; i < ports && i < 8u; ++i) {
        if ((quiet & (1u << i)) != 0u) {
            const uint8_t pin = prog_port_pin(pp, i);
            return (pin != PROG_PORT_NO_PIN) ? rsn9_glue_out_of(roles, pin)
                                             : PROG_RAIL_NO_PORT;
        }
    }
    for (unsigned pin = 0u; pin < 64u; ++pin) {
        if ((esc_pins & ((uint64_t)1u << pin)) != 0u) {
            return rsn9_glue_out_of(roles, pin);
        }
    }
    return asked_k;
}

void rsn9_glue_k_of(const prog_port_t *pp, uint8_t ports,
                    const outbind_roles_t *roles, int *k_of)
{
    for (uint8_t q = 0u; q < ports && q < 8u; ++q) {
        const uint8_t pin = prog_port_pin(pp, q);
        k_of[q] = (pin != PROG_PORT_NO_PIN) ? rsn9_glue_out_of(roles, pin)
                                            : PROG_RAIL_NO_PORT;
    }
}

uint8_t rsn9_glue_open(uint8_t kst, uint8_t hitec, uint8_t yge, bool esc)
{
    return (uint8_t)(kst | hitec | yge | (esc ? 0xFFu : 0u));
}

void rsn9_glue_port_gate(const rsn9_glue_t *g, bool supply_ok, bool failsafe,
                         bool gate_off, bool disarm, bool *safe, bool *stop)
{
    const bool own = rsn9_glue_session_pause(g) && !failsafe;
    *safe = own || supply_ok;
    *stop = (gate_off && !own) || disarm;
}

void rsn9_glue_hold(rsn9_glue_in_t *in, bool prog_hold, bool esc_hold,
                    bool yge_hold, bool prog_wr, bool esc_wr, bool yge_wr)
{
    in->held    = prog_hold || esc_hold || yge_hold;
    in->writing = prog_wr || esc_wr || yge_wr;
}

uint16_t rsn9_glue_throttles(const rsn9_glue_in_t *in)
{
    return rsn9_prog_throttle(in->throttle, in->k, in->esc_held);
}

void rsn9_glue_ctx(const rsn9_glue_t *g, const rsn9_glue_in_t *in,
                   bool pause, prog_rail_ctx_t *c)
{
    memset(c, 0, sizeof(*c));
    c->power.beat_alive  = in->beat_ok
                           || (pause && rsn9_power_own_pause(g->ctl.state));
    c->power.limits_held = true;   /* the controller writes them at each start */
    c->power.throttle    = rsn9_glue_throttles(in);
    c->active            = in->active;
}

void rsn9_glue_drive(rsn9_glue_t *g)
{
    const bool on = !g->chip_refused && power_rail_driven(&g->pg);
    if (on != g->req_on || (on && g->set_mv != g->req_mv)) {
        if (on && !g->req_on) {
            g->kept = RSN9_R_NONE;      /* a taken RAIL 1 */
        }
        rsn9_rail_request(&g->ctl, on, g->set_mv);
        g->req_on = on;
        g->req_mv = g->set_mv;
    }
    const uint16_t ports = on ? power_port_on(&g->pg) : 0u;
    for (uint8_t k = 0u; k < LINK_PW_PORTS; ++k) {
        const uint16_t bit = (uint16_t)(1u << k);
        if (((ports ^ g->req_ports) & bit) != 0u) {
            rsn9_rail_port_enable(&g->ctl, k, (ports & bit) != 0u);
        }
    }
    g->req_ports = ports;
}

/**
 * @brief An explicit OFF to the controller, whatever the page holds: it
 *        ends a console test run and clears a failure that does not hold.
 *
 * @param g The state.
 */
static void ctl_off(rsn9_glue_t *g)
{
    rsn9_rail_request(&g->ctl, false, g->set_mv);
}

bool rsn9_glue_off(rsn9_glue_t *g)
{
    if (rsn9_power_own_pause(g->ctl.state)) {
        g->off_owed = true;     /* F8's own pause: judged when F8 ends */
        return false;
    }
    power_off(&g->pg);
    prog_rail_off(&g->rail);
    ctl_off(g);
    rsn9_glue_drive(g);
    return true;
}

/**
 * @brief The wait for port k's discharge after the session's own OFF: it
 *        starts when the switch of the port the session holds opens, ends
 *        on a reading settled since then under RSN9_BEC_MV, and fails at
 *        RSN9_GLUE_DISCHARGE_MS.  A session's ON pending in it gets the
 *        usual wait from its end.
 *
 * @param g   The state.
 * @param in  What the firmware read.
 * @param st  The controller's report after its step.
 * @param now The clock, ms.
 */
static void discharge_step(rsn9_glue_t *g, const rsn9_glue_in_t *in,
                           const rsn9_status_t *st, uint32_t now)
{
    const uint16_t opened = rsn9_rail_take_opened(&g->ctl);
    if (!in->held || (g->dis_k >= 0 && in->k != g->dis_k)) {
        /* Without a session the controller's own rule stands: no switch
         * on before a reading under RSN9_BEC_MV since its EN went low. */
        g->dis_k = PROG_RAIL_NO_PORT;
        g->dis_live = false;
    }
    const uint16_t bit = bit_of(in->k);
    if (in->held && bit != 0u && (opened & bit) != 0u
        && (st->ports & bit) == 0u) {
        g->dis_k = in->k;
        g->dis_t0 = now;
        g->dis_live = false;
    }
    if (g->dis_k < 0) {
        return;
    }
    const uint16_t dbit = bit_of(g->dis_k);
    if ((st->ports & dbit) == 0u && (st->bec_read & dbit) != 0u
        && (st->bec & dbit) == 0u) {
        g->dis_k = PROG_RAIL_NO_PORT;
        g->dis_live = false;
        if (g->rail.pending) {
            /* The ON's usual wait starts here. */
            g->rail.pend_t0   = now;
            g->rail.samp0     = g->samples;
            g->rail.samp_seen = g->samples;
            g->rail.in_band   = false;
            g->rail.n_in      = 0u;
        }
        return;
    }
    if (!g->dis_live
        && (uint32_t)(now - g->dis_t0) >= RSN9_GLUE_DISCHARGE_MS) {
        g->dis_live = true;
    }
}

uint16_t rsn9_glue_pass(rsn9_glue_t *g, const rsn9_glue_in_t *in,
                        uint32_t now)
{
    uint16_t trip = 0u;
    if (now != g->step_ms) {
        g->step_ms = now;
        const rsn9_state_t was = g->ctl.state;
        rsn9_rail_step(&g->ctl, now);
        ++g->samples;
        rsn9_status_t st;
        rsn9_rail_status(&g->ctl, &st);
        discharge_step(g, in, &st, now);
        g->pg.bec = st.bec;
        /* Once the port check found switches, those are the page's. */
        if (st.ports_checked && st.ports_found != 0u) {
            g->pg.fitted = (uint16_t)(st.ports_found & LINK_PW_PORT_ALL);
        }
        trip = rsn9_power_trip(was, &st, g->req_on);
        if (st.state == RSN9_ST_FAULT && was != RSN9_ST_FAULT) {
            g->kept = st.reason;
        }
    }
    if (g->off_owed && !rsn9_power_own_pause(g->ctl.state)) {
        g->off_owed = false;
        if (!in->beat_ok) {
            power_off(&g->pg);
            prog_rail_off(&g->rail);
            ctl_off(g);
        }
    }
    if (trip != 0u) {
        power_trip(&g->pg, trip);
        prog_rail_off(&g->rail);        /* no session switches a trip on */
    }
    (void)power_hold(&g->pg, rsn9_glue_throttles(in));
    rsn9_glue_drive(g);
    return trip;
}

void rsn9_glue_throttle_hold(rsn9_glue_t *g, const rsn9_glue_in_t *in)
{
    (void)power_hold(&g->pg, rsn9_glue_throttles(in));
    rsn9_glue_drive(g);
}

void rsn9_glue_io(rsn9_glue_t *g, const rsn9_glue_in_t *in,
                  rsn9_prog_io_t *io)
{
    io->pg      = &g->pg;
    io->sp      = in->sp;
    io->set_mv  = &g->set_mv;
    rsn9_rail_status(&g->ctl, &io->st);
    io->samples = g->samples;
    const uint16_t bit = (g->dis_k >= 0 && g->dis_k == in->k)
                         ? bit_of(g->dis_k) : 0u;
    io->settling = g->dis_live ? 0u : bit;
    io->live     = g->dis_live ? bit : 0u;
}

void rsn9_glue_view(rsn9_glue_t *g, const rsn9_glue_in_t *in,
                    supply_port_view_t *out)
{
    rsn9_prog_io_t io;
    rsn9_glue_io(g, in, &io);
    prog_rail_port(&g->rail, in->k);
    rsn9_prog_view(&g->rail, &io, out);
}

bool rsn9_glue_set(rsn9_glue_t *g, const rsn9_glue_in_t *in, bool on,
                   uint16_t mv, uint32_t now, uint16_t *dropped)
{
    prog_rail_ctx_t c;
    rsn9_glue_ctx(g, in, false, &c);
    prog_rail_port(&g->rail, in->k);
    rsn9_prog_io_t io;
    rsn9_glue_io(g, in, &io);
    const uint16_t was = g->rail.dropped;
    const bool driven = power_rail_driven(&g->pg);
    rsn9_reason_t why = RSN9_R_NONE;
    const bool taken = rsn9_prog_set(&g->rail, &io, on, mv, &c, now, &why);
    if (rsn9_prog_started(driven, taken, on, &g->pg)) {
        g->started = true;
    }
    if (why != RSN9_R_NONE) {
        g->kept = why;          /* REASON, as for a refused RAIL 1 */
    }
    if (dropped != NULL) {
        *dropped = (uint16_t)(g->rail.dropped & (uint16_t)~was);
    }
    rsn9_glue_drive(g);
    return taken;
}

void rsn9_glue_tell(rsn9_glue_t *g, const rsn9_glue_in_t *in, uint32_t now)
{
    prog_rail_port(&g->rail, in->k);
    prog_rail_ctx_t c;
    rsn9_glue_ctx(g, in, true, &c);
    rsn9_prog_io_t io;
    rsn9_glue_io(g, in, &io);
    const bool waited = g->rail.pending;
    rsn9_prog_tell(&g->rail, &io, in->held, in->writing, &c, now);
    if (waited && !g->rail.pending
        && (power_port_on(&g->pg) & bit_of(in->k)) == 0u) {
        /* The wait ended refused: REASON says why when the controller or
         * the port check refuses. */
        rsn9_reason_t why = RSN9_R_NONE;
        rsn9_glue_io(g, in, &io);
        (void)rsn9_prog_judge(&g->rail, &io, &c, &why);
        if (why != RSN9_R_NONE) {
            g->kept = why;
        }
        if (why == RSN9_R_PORT_LIVE) {
            /* No later reading switches it on for a session that ended. */
            power_port_set(&g->pg, (unsigned)in->k, false);
        }
    }
    rsn9_glue_drive(g);
    g->started = rsn9_prog_start_runs(g->started, in->held,
                                      power_rail_driven(&g->pg),
                                      g->ctl.state);
}

bool rsn9_glue_session_pause(const rsn9_glue_t *g)
{
    return rsn9_prog_own_pause(g->started, g->rail.held, g->ctl.state);
}

/**
 * @brief Whether output @p k has no switch the port check found.
 *
 * @param g The state.
 * @param k The output.
 * @return  true for an output outside FITTED once FITTED is narrowed.
 */
static bool unfound(const rsn9_glue_t *g, int k)
{
    return bit_of(k) != 0u && g->pg.fitted != 0u
           && (g->pg.fitted & bit_of(k)) == 0u;
}

uint8_t rsn9_glue_refused(rsn9_glue_t *g, uint16_t active,
                          const int *k_of, uint8_t ports, uint8_t open)
{
    /* CONNECT's rules read the BEC check and the active ports only. */
    prog_rail_ctx_t c;
    memset(&c, 0, sizeof(c));
    c.active = active;
    uint8_t m = prog_rail_connect_mask(&g->pg, k_of, ports, open, &c);
    /* Called every pass: REASON is left to the refused ON or OPEN. */
    for (uint8_t q = 0u; q < ports && q < 8u; ++q) {
        if (unfound(g, k_of[q])) {
            m |= (uint8_t)(1u << q);
        }
    }
    return m;
}

bool rsn9_glue_esc_open_ok(rsn9_glue_t *g, uint16_t active, int k,
                           uint8_t held)
{
    if (unfound(g, k)) {
        g->kept = RSN9_R_PORT_MISSING;
        return false;
    }
    prog_rail_ctx_t c;
    memset(&c, 0, sizeof(c));
    c.active = active;
    return prog_rail_open_ok(&g->pg, k, held, &c);
}

void rsn9_glue_page_rd(const rsn9_glue_t *g, uint16_t pause, uint8_t off,
                       uint8_t n, uint16_t *out)
{
    rsn9_status_t st;
    rsn9_rail_status(&g->ctl, &st);
    uint16_t regs[LINK_PW_COUNT_CRIT];
    memset(regs, 0, sizeof(regs));   /* PORT_SET and PORT_CLR read 0 */
    power_read(&g->pg, 0u, LINK_PW_COUNT, regs);
    regs[LINK_PW_FITTED]  = rsn9_power_fitted(&st);
    regs[LINK_PW_PORT_ON] = st.ports;
    /* The session's output reads wanted, so the panel's write keeps it. */
    if (g->pg.fitted != 0u) {
        regs[LINK_PW_PORT_WANT] |= prog_rail_claim(&g->rail);
    }
    rsn9_power_regs(&st, g->set_mv, g->kept, pause, &regs[LINK_PW_RAIL_MV]);
    regs[LINK_PW_RAIL_MA] = st.ilim_ma;
    for (unsigned k = 0; k < RSN9_PORTS; ++k) {
        regs[LINK_PW_CRIT_MA(k)] = st.crit_ma[k];
    }
    for (unsigned i = 0; i < n; ++i) {
        const unsigned r = (unsigned)off + i;
        out[i] = (r < LINK_PW_COUNT_CRIT) ? regs[r] : 0u;
    }
}

/**
 * @brief The PORT_WANT bits a write adds.
 *
 * @param pg    The page.
 * @param claim The session's claimed bit (prog_rail_claim()).
 * @param off   First register.
 * @param n     Registers.
 * @param v     The values.
 * @return      The new bits.
 */
static uint16_t added_bits(const power_page_t *pg, uint16_t claim,
                           uint8_t off, uint8_t n, const uint16_t *v)
{
    if ((unsigned)off <= (unsigned)LINK_PW_PORT_WANT
        && (unsigned)off + n > (unsigned)LINK_PW_PORT_WANT) {
        /* The session's claimed bit reads set and is the session's: it is
         * no new bit of the panel's (prog_rail_write()). */
        return (uint16_t)(v[LINK_PW_PORT_WANT - off] & (uint16_t)~pg->want
                          & (uint16_t)~claim);
    }
    return 0u;
}

/**
 * @brief A write of CRIT_MA: every value 0 or LINK_PW_CRIT_MIN to
 *        LINK_PW_CRIT_MAX, taken whole into the controller.
 * @param g The glue.  @param off First register, 16 or more.
 * @param n Count.  @param v Values.
 * @return 0, LINK_NACK_BAD_RANGE past the page or LINK_NACK_BAD_VALUE.
 */
static uint8_t crit_wr(rsn9_glue_t *g, uint8_t off, uint8_t n, const uint16_t *v)
{
    if ((unsigned)off + n > (unsigned)LINK_PW_COUNT_CRIT) {
        return (uint8_t)LINK_NACK_BAD_RANGE;
    }
    for (unsigned i = 0; i < n; ++i) {
        if (v[i] != 0u && (v[i] < LINK_PW_CRIT_MIN || v[i] > LINK_PW_CRIT_MAX)) {
            return (uint8_t)LINK_NACK_BAD_VALUE;
        }
    }
    for (unsigned i = 0; i < n; ++i) {
        rsn9_rail_set_crit(&g->ctl, (uint8_t)(off + i - LINK_PW_CRIT_MA0), v[i]);
    }
    return 0u;
}

uint8_t rsn9_glue_page_wr(rsn9_glue_t *g, const rsn9_glue_in_t *in,
                          uint8_t off, uint8_t n, const uint16_t *v,
                          uint32_t now)
{
    if (off >= (uint8_t)LINK_PW_CRIT_MA0) {
        return crit_wr(g, off, n, v);
    }
    if ((unsigned)off + n > (unsigned)LINK_PW_RAIL_MA) {
        return (uint8_t)LINK_NACK_READ_ONLY;   /* RAIL_MA */
    }
    uint16_t bits = 0u;
    bool set = false;
    const int b = prog_rail_bits(off, n, v, &bits, &set);
    if (b > 0) {
        return (uint8_t)b;
    }
    if (b == 0 && !set) {
        /* PORT_CLR: always taken, a claimed bit the panel's OFF. */
        prog_rail_clear(&g->rail, &g->pg, bits, now);
        rsn9_glue_drive(g);
        return 0u;
    }
    if (b == 0) {
        /* PORT_SET: the PORT_WANT write of the page as it reads with the
         * bits added, through every rule below. */
        const uint16_t want = (uint16_t)(prog_rail_shown(&g->rail, &g->pg) | bits);
        return rsn9_glue_page_wr(g, in, (uint8_t)LINK_PW_PORT_WANT, 1u, &want, now);
    }
    rsn9_status_t st;
    rsn9_rail_status(&g->ctl, &st);
    rsn9_power_plan_t plan;
    rsn9_power_plan(off, n, v, &st, power_rail(&g->pg), &plan);
    prog_rail_ctx_t c;
    rsn9_glue_ctx(g, in, false, &c);
    if (plan.off_first) {
        /* RAIL 0 first, whatever the rest of the write is answered; it
         * stands for a session that holds its port. */
        static const uint16_t k_off = 0u;
        (void)prog_rail_write(&g->rail, &g->pg, (uint8_t)LINK_PW_RAIL, 1u,
                              &k_off, &c, now);
        /* Not while a session's write holds the rail: the OFF reaches the
         * controller when the hold ends (rsn9_glue_drive()). */
        if (rsn9_prog_off_now(&g->pg)) {
            ctl_off(g);
        }
    }
    uint8_t nack = plan.nack;
    if (nack == (uint8_t)LINK_NACK_BAD_VALUE && off == LINK_PW_RAIL
        && v[0] == 1u && !power_rail(&g->pg)
        && rsn9_power_refusal(&st) != RSN9_R_NONE) {
        g->kept = rsn9_power_refusal(&st);
    }
    /* The session's voltage stands while it holds its port's supply. */
    if (nack == 0u && plan.set_mv && plan.mv != g->set_mv && g->rail.held
        && g->rail.port != PROG_RAIL_NO_PORT) {
        nack = (uint8_t)LINK_NACK_BUSY;
    }
    /* No port without a switch the port check found. */
    if (nack == 0u && plan.page_n != 0u && g->pg.fitted != 0u
        && (added_bits(&g->pg, prog_rail_claim(&g->rail), off, plan.page_n, v)
            & (uint16_t)~g->pg.fitted) != 0u) {
        nack = (uint8_t)LINK_NACK_BAD_VALUE;
        g->kept = RSN9_R_PORT_MISSING;
    }
    /* No port with a source of its own (BEC) is switched on. */
    if (nack == 0u && plan.page_n != 0u) {
        /* Judged without the session's claimed bit, as for FITTED. */
        uint16_t vv[LINK_PW_COUNT];
        memcpy(vv, v, (size_t)plan.page_n * sizeof(v[0]));
        if ((unsigned)off <= (unsigned)LINK_PW_PORT_WANT
            && (unsigned)off + plan.page_n > (unsigned)LINK_PW_PORT_WANT) {
            vv[LINK_PW_PORT_WANT - off] &=
                (uint16_t)~(prog_rail_claim(&g->rail) & (uint16_t)~g->pg.want);
        }
        if (rsn9_prog_bec_refuses(&g->pg, off, plan.page_n, vv)) {
            nack = (uint8_t)LINK_NACK_BAD_VALUE;
        }
    }
    if (nack == 0u && plan.page_n != 0u) {
        nack = prog_rail_write(&g->rail, &g->pg, off, plan.page_n, v, &c,
                               now);
    }
    if (nack == 0u && plan.set_mv) {
        g->set_mv = plan.mv;
    }
    rsn9_glue_drive(g);
    return nack;
}

uint8_t rsn9_glue_test(rsn9_glue_t *g, bool beat_ok, bool armed,
                       uint8_t tests)
{
    rsn9_status_t st;
    rsn9_rail_status(&g->ctl, &st);
    if (g->chip_refused || !beat_ok) {
        return (uint8_t)LINK_NACK_NOT_ARMED;
    }
    if (armed || g->req_on || power_rail(&g->pg)) {
        return (uint8_t)LINK_NACK_BUSY;
    }
    if (st.state == RSN9_ST_FAULT && !st.latched) {
        /* A failure that does not hold clears as RAIL 0 clears it. */
        ctl_off(g);
        rsn9_rail_status(&g->ctl, &st);
    }
    if (rsn9_power_refusal(&st) != RSN9_R_NONE) {
        return (uint8_t)LINK_NACK_BAD_VALUE;
    }
    return rsn9_rail_test(&g->ctl, tests) ? 0u : (uint8_t)LINK_NACK_BUSY;
}
