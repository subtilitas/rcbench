/**
 * @file
 * @brief Programming on board 4's servo rail; see rsn9_prog.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rsn9_prog.h"

#include <stddef.h>
#include <string.h>

#include "link_msg.h"
#include "link_pages_power.h"
#include "rsn9_power.h"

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

uint16_t rsn9_prog_mv(uint16_t mv)
{
    if (mv < RSN9_SET_MIN_MV) {
        return (uint16_t)RSN9_SET_MIN_MV;
    }
    return (mv > RSN9_SET_MAX_MV) ? (uint16_t)RSN9_SET_MAX_MV : mv;
}

/**
 * @brief Whether the page carries what the module reads.
 *
 * @param io Board 4's side.
 * @return   true with the page, the SUPPLY page and RAIL_MV.
 */
static bool io_ok(const rsn9_prog_io_t *io)
{
    return io != NULL && io->pg != NULL && io->sp != NULL
           && io->set_mv != NULL;
}

/**
 * @brief The rules of a session's ON (rsn9_prog_judge()), with the OFFs that
 *        stand or without them.
 *
 * @param r    The session's state.
 * @param io   Board 4's side.
 * @param ctx  What the ON is judged against.
 * @param why  Takes the converter's reason, RSN9_R_NONE for none; may be NULL.
 * @param offs Whether an OFF that stands refuses.
 * @return     PROG_RAIL_OK, or the first rule that refuses.
 */
static prog_rail_refusal_t judge(const prog_rail_t *r,
                                 const rsn9_prog_io_t *io,
                                 const prog_rail_ctx_t *ctx,
                                 rsn9_reason_t *why, bool offs)
{
    if (why != NULL) {
        *why = RSN9_R_NONE;
    }
    if (!io_ok(io)) {
        return PROG_RAIL_PORT;
    }
    const uint16_t bit = (r != NULL) ? bit_of(r->port) : 0u;
    if ((io->live & bit) != 0u) {
        if (why != NULL) {
            *why = RSN9_R_PORT_LIVE;
        }
        return PROG_RAIL_CONTROLLER;
    }
    /* While port k waits for its discharge, its BEC bit is the target's
     * own charge or a source: the wait decides (rsn9_glue_t). */
    power_page_t pg = *io->pg;
    if ((io->settling & bit) != 0u) {
        pg.bec = (uint16_t)(pg.bec & (uint16_t)~bit);
    }
    const prog_rail_refusal_t j =
        offs ? prog_rail_judge(r, &pg, io->sp, ctx)
             : prog_rail_judge_port(r, &pg, ctx);
    if (j != PROG_RAIL_OK) {
        return j;
    }
    /* A port the port check found no switch on is never powered. */
    if (io->pg->fitted != 0u && (io->pg->fitted & bit_of(r->port)) == 0u) {
        if (why != NULL) {
            *why = RSN9_R_PORT_MISSING;
        }
        return PROG_RAIL_CONTROLLER;
    }
    const rsn9_reason_t w = rsn9_power_refusal(&io->st);
    if (w != RSN9_R_NONE) {
        if (why != NULL) {
            *why = w;
        }
        return PROG_RAIL_CONTROLLER;
    }
    return PROG_RAIL_OK;
}

prog_rail_refusal_t rsn9_prog_judge(const prog_rail_t *r,
                                    const rsn9_prog_io_t *io,
                                    const prog_rail_ctx_t *ctx,
                                    rsn9_reason_t *why)
{
    return judge(r, io, ctx, why, true);
}

void rsn9_prog_view(const prog_rail_t *r, const rsn9_prog_io_t *io,
                    supply_port_view_t *out)
{
    if (r == NULL || !io_ok(io) || out == NULL) {
        return;
    }
    const uint16_t bit = bit_of(r->port);
    const bool sw   = (power_port_on(io->pg) & bit) != 0u;
    const bool drv  = (io->st.ports & bit) != 0u;
    const bool rail = power_rail_driven(io->pg);
    const uint16_t set = *io->set_mv;
    supply_port_view_t pd;
    supply_page_port_view(io->sp, &pd);
    memset(out, 0, sizeof(*out));
    out->online   = true;
    out->asked_on = rail && (sw || r->pending);
    out->on       = rail && sw && drv && io->st.state == RSN9_ST_RUN
                    && (uint32_t)io->st.rail_mv
                           <= (uint32_t)set + PROG_RAIL_OVER_MV;
    /* A port switched off is discharged by its switch's QOD at once. */
    const bool conv_off = !rail && io->st.rail_mv < RSN9_RAIL_OFF_MV;
    out->off      = (conv_off || !sw) && !r->pending;
    out->set_mv   = set;
    out->set_ma   = (r->port >= 0 && r->port < (int)RSN9_PORTS)
                    ? io->st.crit_ma[r->port]
                                         : (uint16_t)RSN9_CRIT_MA;
    out->vin_mv   = 0u;
    out->latched  = pd.latched || r->sticky || io->pg->tripped != 0u
                    || rsn9_power_refusal(&io->st) != RSN9_R_NONE
                    || (io->live & bit) != 0u;
    /* The PD mini's own state is no matter of this rail: its page's OFF
     * alone. */
    out->fault     = r->fault || io->pg->tripped != 0u
                     || rsn9_power_refusal(&io->st) != RSN9_R_NONE
                     || (io->live & bit) != 0u;
    out->off_asked = (pd.latched || r->panel_off) && !out->fault;
    out->max_mv   = (uint16_t)RSN9_SET_MAX_MV;
}

/**
 * @brief Whether the converter runs at @p mv: in RUN at that set point,
 *        written and read back, RAIL from PROG_RAIL_UNDER_MV under to
 *        PROG_RAIL_OVER_MV over it.
 *
 * @param io Board 4's side.
 * @param mv The voltage, mV.
 * @return   true when the converter runs at @p mv.
 */
static bool conv_at(const rsn9_prog_io_t *io, uint16_t mv)
{
    const uint32_t v = io->st.rail_mv;
    return io->st.state == RSN9_ST_RUN && *io->set_mv == mv
           && io->st.set_mv == mv && io->st.run_mv == mv
           && v + PROG_RAIL_UNDER_MV >= (uint32_t)mv
           && v <= (uint32_t)mv + PROG_RAIL_OVER_MV;
}

/**
 * @brief The rail off, as the panel's RAIL 0: always taken.
 *
 * @param pg  The POWER page.
 * @param ctx What the write is judged against.
 */
static void rail_off(power_page_t *pg, const prog_rail_ctx_t *ctx)
{
    const uint16_t zero = 0u;
    (void)power_write(pg, (uint8_t)LINK_PW_RAIL, 1u, &zero, &ctx->power);
}

/**
 * @brief A pending ON judged: port k on once the converter has read the
 *        voltage long enough and every rule holds; refused at
 *        PROG_RAIL_WAIT_MS.
 *
 * @param r   The session's state.
 * @param io  Board 4's side.
 * @param ctx What the ON is judged against.
 * @param now The clock, ms.
 */
static void pending_step(prog_rail_t *r, rsn9_prog_io_t *io,
                         const prog_rail_ctx_t *ctx, uint32_t now)
{
    /* Any refusal ends the wait: an OFF that stands, a trip, a lost
     * heartbeat or a controller that cannot start never meets a switch-on
     * below. */
    if (rsn9_prog_judge(r, io, ctx, NULL) != PROG_RAIL_OK) {
        r->pending = false;
        return;
    }
    if ((io->settling & bit_of(r->port)) != 0u) {
        /* Port k waits for its discharge; the wait restarts this one when
         * it ends (rsn9_glue_t), and refuses the ON when it fails. */
        return;
    }
    const uint16_t n = io->samples;
    const bool fresh = n != r->samp_seen
                       && (uint16_t)(n - r->samp0)
                              >= (r->moved ? PROG_RAIL_SKIP_SAMPLES + 1u
                                           : 1u);
    r->samp_seen = n;
    if (fresh) {
        const bool at = conv_at(io, r->want_mv);
        if (at && !r->in_band) {
            r->band_t0 = now;   /* the window starts with this sample */
            r->n_in    = 0u;
        }
        r->in_band = at;
        r->last_t  = now;
        if (at) {
            r->n_in = (uint8_t)(r->n_in < 255u ? r->n_in + 1u : 255u);
        }
        if (at && (!r->moved
                   || (r->n_in >= 2u
                       && (uint32_t)(now - r->band_t0)
                              >= PROG_RAIL_SETTLE_MS))) {
            r->pending = false;
            power_port_set(io->pg, (unsigned)r->port, true);
            return;
        }
    } else if (r->in_band
               && (uint32_t)(now - r->last_t) >= PROG_RAIL_SAMPLE_GAP_MS) {
        r->in_band = false;     /* no sample: the window starts anew */
    }
    if ((uint32_t)(now - r->pend_t0) >= PROG_RAIL_WAIT_MS) {
        r->pending = false;
        r->sticky  = true;      /* refused: the session ends with it */
        r->fault   = true;
        if (r->moved) {
            rail_off(io->pg, ctx);
        }
    }
}

bool rsn9_prog_set(prog_rail_t *r, rsn9_prog_io_t *io, bool on, uint16_t mv,
                   const prog_rail_ctx_t *ctx, uint32_t now,
                   rsn9_reason_t *why)
{
    if (why != NULL) {
        *why = RSN9_R_NONE;
    }
    if (r == NULL || !io_ok(io) || ctx == NULL) {
        return false;
    }
    power_page_t *pg = io->pg;
    const uint16_t bit = bit_of(r->port);
    if (!on) {
        r->pending = false;
        power_port_set(pg, (unsigned)r->port, false);   /* nothing for none */
        return true;
    }
    if (rsn9_prog_judge(r, io, ctx, why) != PROG_RAIL_OK) {
        return false;
    }
    mv = rsn9_prog_mv(mv);
    if ((power_port_on(pg) & bit) != 0u) {
        /* The servo has power already: never raised under it. */
        if (*io->set_mv == mv) {
            return true;
        }
        if (mv > *io->set_mv) {
            return false;
        }
        if (pg->fitted != 0u) {
            r->dropped |= (uint16_t)(power_port_on(pg) & (uint16_t)~bit);
            power_drop(pg, bit);
            r->alone = true;
        }
        *io->set_mv = mv;
        return true;
    }
    const bool same = power_rail_driven(pg) && *io->set_mv == mv;
    if (pg->fitted != 0u && (!same || !pg->rail)) {
        /* Another voltage than the rail's, or the rail off: every other
         * port off for the session, before the converter moves. */
        r->dropped |= (uint16_t)((power_port_on(pg) | pg->want)
                                 & (uint16_t)~bit);
        power_drop(pg, bit);
        r->alone = r->alone || !same;
    }
    *io->set_mv = mv;
    if (!pg->rail) {
        /* RAIL 1 with port k off: the controller starts, port k waits. */
        power_port_set(pg, (unsigned)r->port, true);
        power_drop(pg, (uint16_t)~bit);
    }
    /* Port k waits for the converter to read the voltage. */
    r->pending   = true;
    r->moved     = !same;
    r->in_band   = false;
    r->want_mv   = mv;
    r->pend_t0   = now;
    r->samp0     = io->samples;
    r->samp_seen = r->samp0;
    r->n_in      = 0u;
    return true;
}

/**
 * @brief The SUPPLY page's held OFF as the panel's OFF of port k, once:
 *        PORT_WANT without bit k with the switches, RAIL 0 without them,
 *        through prog_rail_write(), so a running write keeps the port on.
 *
 * @param r   The session's state.
 * @param pg  The POWER page.
 * @param ctx What the write is judged against.
 * @param now The clock, ms.
 */
static void supply_off(prog_rail_t *r, power_page_t *pg,
                       const prog_rail_ctx_t *ctx, uint32_t now)
{
    if (pg->fitted != 0u) {
        const uint16_t want = (uint16_t)(pg->want & (uint16_t)~bit_of(r->port));
        (void)prog_rail_write(r, pg, (uint8_t)LINK_PW_PORT_WANT, 1u, &want,
                              ctx, now);
    } else {
        const uint16_t zero = 0u;
        (void)prog_rail_write(r, pg, (uint8_t)LINK_PW_RAIL, 1u, &zero, ctx,
                              now);
    }
    r->sticky  = true;
    r->pending = false;
}

void rsn9_prog_tell(prog_rail_t *r, rsn9_prog_io_t *io, bool held,
                    bool writing, const prog_rail_ctx_t *ctx, uint32_t now)
{
    if (r == NULL || !io_ok(io)) {
        return;
    }
    /* The hold, the write and a let-go as on board 3; a pending ON is
     * judged here against the converter, not the PD mini. */
    prog_rail_tell(r, io->pg, NULL, held, writing, NULL, now);
    if (ctx == NULL) {
        return;
    }
    if (r->held && judge(r, io, ctx, NULL, false) != PROG_RAIL_OK) {
        r->fault = true;
    }
    if (io->sp->sticky && r->held && !r->sticky
        && bit_of(r->port) != 0u) {
        supply_off(r, io->pg, ctx, now);
    }
    if (r->pending) {
        pending_step(r, io, ctx, now);
    }
}

bool rsn9_prog_started(bool was, bool taken, bool on, const power_page_t *pg)
{
    return !was && taken && on && power_rail_driven(pg);
}

bool rsn9_prog_start_runs(bool started, bool held, bool driven,
                          rsn9_state_t s)
{
    return started && held && driven && s != RSN9_ST_RUN
           && s != RSN9_ST_FAULT;
}

bool rsn9_prog_own_pause(bool started, bool held, rsn9_state_t s)
{
    return started && held && rsn9_power_own_pause(s);
}

uint16_t rsn9_prog_throttle(uint16_t throttle, int k, bool esc_held)
{
    return esc_held ? (uint16_t)(throttle & (uint16_t)~bit_of(k)) : throttle;
}

bool rsn9_prog_off_now(const power_page_t *pg)
{
    return !power_rail_driven(pg);
}

bool rsn9_prog_bec_refuses(const power_page_t *pg, uint8_t off, uint8_t n,
                           const uint16_t *in)
{
    if (pg == NULL || in == NULL) {
        return false;
    }
    bool rail = pg->rail;
    uint16_t want = pg->want;
    for (unsigned i = 0u; i < n; ++i) {
        const unsigned reg = (unsigned)off + i;
        if (reg == (unsigned)LINK_PW_RAIL) {
            rail = in[i] == 1u;
        } else if (reg == (unsigned)LINK_PW_PORT_WANT) {
            want = in[i];
        }
    }
    const uint16_t powered = !rail ? 0u
                             : (pg->fitted != 0u) ? (uint16_t)(want & pg->fitted)
                                                  : (uint16_t)LINK_PW_PORT_ALL;
    return (powered & (uint16_t)~power_port_on(pg) & pg->bec) != 0u;
}
