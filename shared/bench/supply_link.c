/**
 * @file
 * @brief The panel's half of the SUPPLY link page.
 *
 * See supply_link.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "supply_link.h"

#include <stddef.h>
#include <string.h>

#include "link_msg.h"
#include "link_pages_status.h"

/** @brief The page's own bounds on the set points (shared/outputs/supply_page.c):
 * it refuses more and stores less as the module's least, so both ends are
 * kept here and a read-back matches what was written. */
#define PAGE_MIN_MV  1000u
#define PAGE_MAX_MV 20000u  /**< the highest voltage, mV */
#define PAGE_MIN_MA    50u  /**< the lowest current, mA */
#define PAGE_MAX_MA  3000u  /**< the highest current, mA */

void supply_link_init(supply_link_t *s)
{
    if (s != NULL) {
        memset(s, 0, sizeof(*s));
        s->want.tx = -1;
        s->want.rx = -1;
        s->want.baud = 1u;
        s->mv = (uint16_t)PAGE_MIN_MV;
        s->ma = (uint16_t)PAGE_MIN_MA;
        s->found = SUPPLY_LINK_BAUD_AUTO;
    }
}

void supply_link_lost(supply_link_t *s)
{
    if (s == NULL) {
        return;
    }
    s->wired     = false;
    s->wire_wait = false;
    s->refused   = false;
    s->wire_busy = false;
    s->commanded = false;
    s->pending   = SUPPLY_LINK_W_NONE;
    s->read_any  = false;
    s->asked     = false;
    s->found     = SUPPLY_LINK_BAUD_AUTO;
    s->reset_owed = false;
    s->port_held  = false;
    s->again      = false;
    s->judge      = false;
    s->adopted    = false;
    s->off_owed   = false;
    s->kept       = false;
    /* The caller sees the supply stop answering and switches its own ON
     * off with the operator told; this end only stops asking for it. */
    s->on = false;
}

/**
 * @brief The wiring as the page is to hold it: disabled unless both pins are
 *        set and differ, with unset pins written as 0.
 *
 * @param w The wiring the settings name.
 * @return The wiring the page holds.
 */
static supply_wiring_t as_written(const supply_wiring_t *w)
{
    supply_wiring_t out = *w;
    if (!out.en || out.tx < 0 || out.rx < 0 || out.tx == out.rx) {
        out.en = false;
    }
    if (out.tx < 0) {
        out.tx = 0;
    }
    if (out.rx < 0) {
        out.rx = 0;
    }
    return out;
}

/**
 * @brief Whether two wirings are the same, field by field.
 *
 * @param a The first wiring.
 * @param b The second wiring.
 * @return true when they are equal.
 */
static bool same_wiring(const supply_wiring_t *a, const supply_wiring_t *b)
{
    return a->en == b->en && a->tx == b->tx && a->rx == b->rx
           && a->baud == b->baud;
}

void supply_link_wire(supply_link_t *s, const supply_wiring_t *w)
{
    if (s == NULL || w == NULL) {
        return;
    }
    if (!same_wiring(&s->want, w)) {
        s->want    = *w;
        s->refused = false;
    }
}

void supply_link_command(supply_link_t *s, bool on, uint16_t mv, uint16_t ma)
{
    if (s == NULL) {
        return;
    }
    s->on = on;
    s->mv = (mv > PAGE_MAX_MV) ? (uint16_t)PAGE_MAX_MV
            : (mv < PAGE_MIN_MV) ? (uint16_t)PAGE_MIN_MV : mv;
    s->ma = (ma > PAGE_MAX_MA) ? (uint16_t)PAGE_MAX_MA
            : (ma < PAGE_MIN_MA) ? (uint16_t)PAGE_MIN_MA : ma;
}

void supply_link_cut(supply_link_t *s)
{
    if (s != NULL) {
        s->on       = false;
        s->off_owed = true;
    }
}

void supply_link_ask_off(supply_link_t *s, uint16_t far_minor)
{
    if (s != NULL
        && (!s->port_held || far_minor >= LINK_MINOR_PORT_CUT)) {
        supply_link_cut(s);
    }
}

bool supply_link_keep(supply_link_t *s)
{
    if (s == NULL || !s->port_held || !s->read_any || !s->commanded
        || s->off_owed) {
        return false;
    }
    /* The page's command as the last read showed it, as a port's command
     * is adopted: nothing is owed against it. */
    s->page_on = s->regs[LINK_SP_OUTPUT] != 0u;
    s->page_mv = s->regs[LINK_SP_SET_MV];
    s->page_ma = s->regs[LINK_SP_SET_MA];
    s->on      = s->page_on;
    s->mv      = s->page_mv;
    s->ma      = s->page_ma;
    s->kept    = true;
    s->adopted = true;
    return true;
}

void supply_link_reset(supply_link_t *s)
{
    if (s != NULL) {
        s->reset_owed = true;
    }
}

void supply_link_again(supply_link_t *s)
{
    if (s != NULL) {
        s->again = true;
    }
}

/**
 * @brief Whether the page's output is off and nothing on it may be on, as a
 *        read since the last command showed: the page takes wiring then.
 *
 * @param s The link state.
 * @return true when the page's output is off and nothing on it may be on, as a
 *         read since the last command showed.
 */
static bool page_off(const supply_link_t *s)
{
    return s->commanded && !s->page_on && s->read_any
           && s->regs[LINK_SP_OUTPUT] == 0u
           && (s->regs[LINK_SP_FLAGS] & LINK_SP_LIVE) == 0u;
}

supply_link_write_t supply_link_next(supply_link_t *s, uint8_t *off,
                                     uint8_t *n, uint16_t *regs)
{
    if (s == NULL || off == NULL || n == NULL || regs == NULL) {
        return SUPPLY_LINK_W_NONE;
    }
    s->pending = SUPPLY_LINK_W_NONE;

    /* Who holds the page first: a read shows a port's hold, and a panel that
     * has just started writes no OFF of its own over it.  A cut goes anyway. */
    if (!s->read_any && !s->off_owed) {
        return SUPPLY_LINK_W_NONE;
    }
    /* An OFF first, alone, whatever else is owed -- and while what the
     * page holds is not known, whatever is asked. */
    if (!s->commanded || (!s->on && s->page_on) || s->off_owed) {
        s->out[LINK_SP_OUTPUT] = 0u;
        *off = (uint8_t)LINK_SP_OUTPUT;
        *n   = 1u;
        regs[0] = 0u;
        s->pending = SUPPLY_LINK_W_OFF;
        return s->pending;
    }
    if (s->judge) {
        return SUPPLY_LINK_W_NONE;       /* the read first */
    }

    /*
     * The wiring, with the page's output off and nothing on it that may be
     * on, as a read since showed: the page refuses it otherwise, and a
     * refusal is taken as the pins' and not written again.
     */
    const supply_wiring_t w = as_written(&s->want);
    if (s->wire_wait && same_wiring(&s->page, &w)) {
        /* Written and acknowledged; a read says whether the page holds
         * it, or waits on the module for it.  Nothing goes before. */
        return SUPPLY_LINK_W_NONE;
    }
    if (!s->refused && !s->wire_busy
        && (!s->wired || !same_wiring(&s->page, &w))) {
        if (!page_off(s)) {
            return SUPPLY_LINK_W_NONE;   /* the OFF's read first */
        }
        s->out[LINK_SP_ENABLE] = w.en ? 1u : 0u;
        s->out[LINK_SP_TX_PIN] = (uint16_t)w.tx;
        s->out[LINK_SP_RX_PIN] = (uint16_t)w.rx;
        s->out[LINK_SP_BAUD]   = w.baud;
        *off = (uint8_t)LINK_SP_ENABLE;
        *n   = 4u;
        memcpy(regs, &s->out[LINK_SP_ENABLE], 4u * sizeof(uint16_t));
        s->pending = SUPPLY_LINK_W_WIRING;
        return s->pending;
    }

    /* The page's own wiring again, for the save it asks of the IOmcu. */
    if (s->again && !s->port_held && page_off(s)
        && (s->regs[LINK_SP_FLAGS] & LINK_SP_WIRE_WAIT) == 0u) {
        *off = (uint8_t)LINK_SP_ENABLE;
        *n   = 4u;
        memcpy(regs, &s->regs[LINK_SP_ENABLE], 4u * sizeof(uint16_t));
        s->pending = SUPPLY_LINK_W_AGAIN;
        return s->pending;
    }

    /* A restart, alone, once the page's output is off and the wiring is
     * the page's: the far end refuses it otherwise.  A port that took the
     * page meanwhile ends it: its power cycle reads off too, and no restart
     * comes as a surprise after its session. */
    s->reset_owed = s->reset_owed && !s->port_held;
    if (s->reset_owed && !s->page_on && s->wired && s->page.en) {
        *off = (uint8_t)LINK_SP_RESET;
        *n   = 1u;
        regs[0] = 1u;
        s->pending = SUPPLY_LINK_W_RESET;
        return s->pending;
    }

    /* An ON with nothing wired to serve it is refused here, once -- and
     * one whose wiring was refused, though the page still holds the old:
     * the settings name other pins, and that may be another supply. */
    if (s->on && (s->refused || !s->wired || !s->page.en)) {
        /* Not an ON left to the port that holds the page: the port's. */
        if (!s->kept && (s->refused || (s->wired && !s->page.en))) {
            s->on = false;
            s->events |= SUPPLY_LINK_EV_ON_REFUSED;
        }
        return SUPPLY_LINK_W_NONE;
    }

    /* The command, ON and the set points in one frame; the set points with
     * the output off too, so the module holds them before it comes on. */
    if (!s->commanded || s->page_on != s->on || s->page_mv != s->mv
        || s->page_ma != s->ma) {
        s->out[LINK_SP_OUTPUT] = s->on ? 1u : 0u;
        s->out[LINK_SP_SET_MV] = s->mv;
        s->out[LINK_SP_SET_MA] = s->ma;
        *off = (uint8_t)LINK_SP_OUTPUT;
        *n   = 3u;
        memcpy(regs, &s->out[LINK_SP_OUTPUT], 3u * sizeof(uint16_t));
        s->pending = SUPPLY_LINK_W_COMMAND;
        return s->pending;
    }
    return SUPPLY_LINK_W_NONE;
}

void supply_link_written(supply_link_t *s, int result)
{
    if (s == NULL) {
        return;
    }
    const supply_link_write_t w = s->pending;
    s->pending = SUPPLY_LINK_W_NONE;
    if (result == SUPPLY_LINK_NO_ANSWER) {
        return;                          /* owed still: tried again */
    }
    switch (w) {
    case SUPPLY_LINK_W_OFF:
        /* Answered: an OFF the page refused is not asked again. */
        s->off_owed = false;
        if (result == SUPPLY_LINK_ACK) {
            if (!s->commanded) {
                /* What set points the page holds is not known yet. */
                s->page_mv = 0xFFFFu;
                s->page_ma = 0xFFFFu;
            }
            s->commanded = true;
            s->page_on   = false;
        }
        break;
    case SUPPLY_LINK_W_WIRING:
        if (result == SUPPLY_LINK_ACK) {
            /* The page's once a read shows it holding it: a 4.5
             * IOmcu may hold it back for a read of the module. */
            s->wired     = false;
            s->wire_wait = true;
            s->page.en   = s->out[LINK_SP_ENABLE] != 0u;
            s->page.tx   = (int8_t)s->out[LINK_SP_TX_PIN];
            s->page.rx   = (int8_t)s->out[LINK_SP_RX_PIN];
            s->page.baud = (uint8_t)s->out[LINK_SP_BAUD];
        } else if (result == LINK_NACK_BUSY) {
            /* A port's hold keeps the wiring for now: no word on these
             * pins.  Written again when a read shows the hold over. */
            s->wire_busy = true;
        } else {
            s->refused = true;
            s->events |= SUPPLY_LINK_EV_WIRING_REFUSED;
        }
        break;
    case SUPPLY_LINK_W_COMMAND:
        if (result == SUPPLY_LINK_ACK || s->out[LINK_SP_OUTPUT] == 0u) {
            /* Taken -- or set points refused with the output off, which
             * are not asked for again until they change. */
            s->commanded = true;
            s->page_on   = s->out[LINK_SP_OUTPUT] != 0u
                           && result == SUPPLY_LINK_ACK;
            s->page_mv   = s->out[LINK_SP_SET_MV];
            s->page_ma   = s->out[LINK_SP_SET_MA];
        } else if (s->commanded && s->page_on) {
            /* Set points refused on an output that is on: a programming
             * port may hold the supply, and then the output stays as it
             * is.  The next read says. */
            s->judge = true;
        } else {
            /* An ON refused: no heartbeat at the far end, or no supply. */
            s->on = false;
            s->events |= SUPPLY_LINK_EV_ON_REFUSED;
        }
        break;
    case SUPPLY_LINK_W_RESET:
        s->reset_owed = false;         /* taken, or refused: not repeated */
        break;
    case SUPPLY_LINK_W_AGAIN:
        /* A port that took the page meanwhile answers BUSY: once it lets
         * go.  Any other answer ends it. */
        s->again     = result == LINK_NACK_BUSY;
        s->port_held = s->port_held || s->again;
        break;
    case SUPPLY_LINK_W_NONE:
    default:
        break;
    }
}

bool supply_link_settled(const supply_link_t *s)
{
    if (s == NULL) {
        return false;
    }
    const supply_wiring_t w = as_written(&s->want);
    return s->commanded && !s->off_owed && !s->again && s->page_on == s->on
           && s->page_mv == s->mv
           && s->page_ma == s->ma
           && (s->refused || (s->wired && same_wiring(&s->page, &w)));
}

bool supply_link_event_stands(const supply_link_t *s, uint16_t ev)
{
    if (s == NULL) {
        return false;
    }
    if (ev != SUPPLY_LINK_EV_WIRING_REFUSED
        && ev != SUPPLY_LINK_EV_WIRING_LIVE) {
        return true;
    }
    const supply_wiring_t w = as_written(&s->want);
    return s->refused || !s->wired || !same_wiring(&s->page, &w);
}

bool supply_link_read_due(const supply_link_t *s, uint32_t now_ms)
{
    return s != NULL
           && (!s->asked
               || (uint32_t)(now_ms - s->asked_ms) >= SUPPLY_LINK_READ_MS);
}

void supply_link_read(supply_link_t *s, const uint16_t *regs,
                      uint32_t now_ms)
{
    if (s == NULL) {
        return;
    }
    s->asked    = true;
    s->asked_ms = now_ms;
    if (regs == NULL) {
        return;
    }
    const uint16_t was = s->read_any ? s->regs[LINK_SP_FLAGS] : 0u;
    /* A new reading of the module only when SAMPLES moved: the voltage and
     * current on a page whose count stands are the last reading's again. */
    if (!s->read_any || regs[LINK_SP_SAMPLES] != s->samples_seen) {
        s->samples_seen = regs[LINK_SP_SAMPLES];
        s->sample_ms    = now_ms;
    }
    memcpy(s->regs, regs, sizeof(s->regs));
    s->read_any = true;
    s->read_ms  = now_ms;

    const uint16_t f = regs[LINK_SP_FLAGS];
    if (s->wire_wait && (f & LINK_SP_WIRE_WAIT) == 0u) {
        /* The wiring written: held, refused on a read of the module that
         * did not show it off, or neither -- an IOmcu that restarted
         * since -- and owed again. */
        const bool held = regs[LINK_SP_ENABLE] == (s->page.en ? 1u : 0u)
                          && regs[LINK_SP_TX_PIN] == (uint16_t)s->page.tx
                          && regs[LINK_SP_RX_PIN] == (uint16_t)s->page.rx
                          && regs[LINK_SP_BAUD] == s->page.baud;
        s->wire_wait = false;
        if (held) {
            s->wired = true;
        } else if ((f & LINK_SP_WIRE_REFUSED) != 0u) {
            s->refused = true;
            s->events |= SUPPLY_LINK_EV_WIRING_LIVE;
        }
    }
    /* The page holding other than was written: owed again. */
    if (s->wired
        && (regs[LINK_SP_ENABLE] != (s->page.en ? 1u : 0u)
            || regs[LINK_SP_TX_PIN] != (uint16_t)s->page.tx
            || regs[LINK_SP_RX_PIN] != (uint16_t)s->page.rx
            || regs[LINK_SP_BAUD] != s->page.baud)) {
        s->wired = false;
    }
    const bool port = (f & LINK_SP_PORT) != 0u || s->port_held;
    const bool judge = s->judge;
    s->port_held = (f & LINK_SP_PORT) != 0u;
    s->kept = s->kept && s->port_held;
    s->wire_busy = s->wire_busy && s->port_held;
    /* A port's hold found by a panel that commanded nothing yet: what the page
     * holds is the port's, and nothing is owed against it. */
    if (s->port_held && !s->commanded && !s->off_owed) {
        s->commanded = true;
        s->page_on = regs[LINK_SP_OUTPUT] != 0u;
        s->page_mv = regs[LINK_SP_SET_MV];
        s->page_ma = regs[LINK_SP_SET_MA];
        s->on = s->page_on;
        s->mv = s->page_mv;
        s->ma = s->page_ma;
        s->adopted = true;
    }
    s->judge = false;
    if (judge && !port) {
        /* Refused, and by no port: the ON is over, as ever. */
        s->on = false;
        s->events |= SUPPLY_LINK_EV_ON_REFUSED;
    }
    if (port && s->commanded
        && (judge || regs[LINK_SP_OUTPUT] != (s->page_on ? 1u : 0u)
            || regs[LINK_SP_SET_MV] != s->page_mv
            || regs[LINK_SP_SET_MA] != s->page_ma)) {
        /* A programming port's command: what the page holds is what is
         * asked.  Set points not known yet (0xFFFF after an OFF) are the
         * page's too. */
        s->page_on = regs[LINK_SP_OUTPUT] != 0u;
        s->page_mv = regs[LINK_SP_SET_MV];
        s->page_ma = regs[LINK_SP_SET_MA];
        s->on = s->page_on;
        s->mv = s->page_mv;
        s->ma = s->page_ma;
        s->adopted = true;
    } else if (s->commanded
               && regs[LINK_SP_OUTPUT] != (s->page_on ? 1u : 0u)) {
        if (s->page_on && s->on && regs[LINK_SP_OUTPUT] == 0u) {
            /* Switched off at the far end: the heartbeat stopped, or the
             * IOmcu started again.  Not switched back on. */
            s->on = false;
            s->events |= SUPPLY_LINK_EV_ON_LOST;
        }
        s->commanded = false;
    } else if (s->commanded
               && (regs[LINK_SP_SET_MV] != s->page_mv
                   || regs[LINK_SP_SET_MA] != s->page_ma)) {
        /* The set points not as written: written again. */
        s->page_mv = 0xFFFFu;
        s->page_ma = 0xFFFFu;
    }

    /* A hold over, this end's wiring not written: adopted at the first read, or
     * answered BUSY.  An output left on would bar the wiring, and with no wiring
     * no reading comes: the OFF, as at any other start.  No ON is lost by it. */
    if (port && !s->port_held && !s->wired && !s->wire_wait && !s->refused) {
        s->on = false;
        s->off_owed = true;
        s->adopted = true;
    }

    if ((f & LINK_SP_STUCK) != 0u && (was & LINK_SP_STUCK) == 0u) {
        s->events |= SUPPLY_LINK_EV_STUCK;
    }
    if ((f & LINK_SP_SET_STUCK) != 0u && (was & LINK_SP_SET_STUCK) == 0u) {
        s->events |= SUPPLY_LINK_EV_SET_STUCK;
    }
    if (regs[LINK_SP_BAUD_FOUND] >= SUPPLY_LINK_BAUD_AUTO) {
        s->found = SUPPLY_LINK_BAUD_AUTO;   /* looking again: say it again */
    } else if (s->page.baud == SUPPLY_LINK_BAUD_AUTO
               && s->found != regs[LINK_SP_BAUD_FOUND]) {
        s->found = (uint8_t)regs[LINK_SP_BAUD_FOUND];
        s->events |= SUPPLY_LINK_EV_BAUD_FOUND;
    }
    if ((f & LINK_SP_TRIPPED) != 0u && (was & LINK_SP_TRIPPED) == 0u) {
        /* The module switched its output off: the ON is over here too, and
         * comes back only with a new one. */
        s->on = false;
        s->events |= SUPPLY_LINK_EV_TRIPPED;
    }
    if ((f & LINK_SP_SAGGED) != 0u && (was & LINK_SP_SAGGED) == 0u) {
        /* The IOmcu switched it off for a sagging input: the same,
         * with the input and set point it was read with. */
        s->on = false;
        s->events |= SUPPLY_LINK_EV_SAGGED;
        s->sag_vin_mv = regs[LINK_SP_VIN_MV];
        s->sag_set_mv = regs[LINK_SP_SET_MV_RB];
    }
}

void supply_link_state(const supply_link_t *s, uint32_t now_ms,
                       supply_state_t *st)
{
    if (s == NULL || st == NULL) {
        return;
    }
    st->modelled = false;
    const bool fresh = s->read_any
                       && (uint32_t)(now_ms - s->read_ms) < SUPPLY_LINK_STALE_MS;
    const uint16_t f = s->regs[LINK_SP_FLAGS];
    /* Under a port's hold, before this end's wiring is the page's, the page's
     * own is in force.  A wiring refused is an error of its own. */
    const bool wired = (s->wired && s->page.en)
                       || (s->port_held && !s->refused
                           && s->regs[LINK_SP_ENABLE] != 0u);

    st->online = fresh && wired && (f & LINK_SP_ONLINE) != 0u;
    if (!st->online) {
        st->mode = SUPPLY_MODE_OFF;
        st->ok   = 0u;
        return;
    }
    st->mode   = ((f & LINK_SP_ON) == 0u) ? SUPPLY_MODE_OFF
                 : (LINK_SP_MODE(f) == 0u) ? SUPPLY_MODE_CV
                                           : SUPPLY_MODE_CC;
    st->v      = (float)s->regs[LINK_SP_V_MV] / 1000.0f;
    st->i      = (float)s->regs[LINK_SP_I_MA] / 1000.0f;
    st->p      = st->v * st->i;
    st->set_v  = (float)s->regs[LINK_SP_SET_MV_RB] / 1000.0f;
    st->set_i  = (float)s->regs[LINK_SP_SET_MA_RB] / 1000.0f;
    /* Which reading this is, and when the panel had it: the IOmcu
     * counts the module's readings, and the page read that first showed
     * this count brought it -- not a later read of the same count.  A
     * count that has not moved for SUPPLY_LINK_STALE_MS is a module whose
     * display read fails behind a page that still answers: the values
     * are the last ones, and no total or trip takes them as new. */
    st->samples  = s->samples_seen;
    st->taken_ms = s->sample_ms;
    st->stamped  = true;
    st->ok = ((uint32_t)(now_ms - s->sample_ms) < SUPPLY_LINK_STALE_MS)
                 ? (uint8_t)(SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT) : 0u;
}

uint16_t supply_link_input_mv(const supply_link_t *s, uint32_t now_ms)
{
    if (s == NULL) {
        return 0u;
    }
    supply_state_t st;
    memset(&st, 0, sizeof(st));
    supply_link_state(s, now_ms, &st);
    return st.online ? s->regs[LINK_SP_VIN_MV] : 0u;
}

uint16_t supply_link_input_live_mv(const supply_link_t *s, uint32_t now_ms)
{
    const uint16_t mv = supply_link_input_mv(s, now_ms);
    return (mv != 0u && (s->regs[LINK_SP_FLAGS] & LINK_SP_INPUT_OLD) == 0u)
               ? mv : 0u;
}

bool supply_link_blind(const supply_link_t *s, uint32_t now_ms)
{
    return s != NULL && s->read_any
           && (uint32_t)(now_ms - s->sample_ms) >= SUPPLY_LINK_BLIND_MS;
}

bool supply_link_adopted(supply_link_t *s, bool *on, uint16_t *mv,
                         uint16_t *ma)
{
    if (s == NULL || on == NULL || mv == NULL || ma == NULL
        || !s->adopted) {
        return false;
    }
    s->adopted = false;
    *on = s->on;
    *mv = s->mv;
    *ma = s->ma;
    return true;
}

bool supply_link_port_free_off(const supply_link_t *s)
{
    if (s == NULL || !s->read_any) {
        return false;
    }
    const uint16_t f = s->regs[LINK_SP_FLAGS];
    return (f & (LINK_SP_PORT | LINK_SP_ON | LINK_SP_LIVE)) == 0u
           && s->regs[LINK_SP_OUTPUT] == 0u;
}

uint16_t supply_link_events(supply_link_t *s)
{
    if (s == NULL) {
        return 0u;
    }
    const uint16_t e = s->events;
    s->events = 0u;
    return e;
}

bool supply_link_ev_error(uint16_t ev)
{
    return (ev & (uint16_t)SUPPLY_LINK_EV_ERRORS) != 0u;
}

supply_link_say_t supply_link_refused_by(uint16_t faults)
{
    if ((faults & (uint16_t)LINK_FAULT_HEARTBEAT) != 0u) {
        return SUPPLY_LINK_SAY_HEARTBEAT;
    }
    return ((faults & (uint16_t)LINK_FAULT_LINK_SILENT) != 0u)
               ? SUPPLY_LINK_SAY_FAILSAFE : SUPPLY_LINK_SAY_REFUSED;
}

supply_link_say_t supply_link_on_ended(uint16_t ev, uint16_t faults)
{
    if ((ev & (uint16_t)SUPPLY_LINK_EV_TRIPPED) != 0u) {
        return SUPPLY_LINK_SAY_TRIPPED;
    }
    if ((ev & (uint16_t)SUPPLY_LINK_EV_ON_LOST) != 0u) {
        return SUPPLY_LINK_SAY_LOST;
    }
    if ((ev & (uint16_t)SUPPLY_LINK_EV_ON_REFUSED) == 0u) {
        return SUPPLY_LINK_SAY_NONE;
    }
    return supply_link_refused_by(faults);
}

void supply_link_sag(const supply_link_t *s, uint16_t *vin_mv,
                     uint16_t *set_mv)
{
    if (s == NULL || vin_mv == NULL || set_mv == NULL) {
        return;
    }
    *vin_mv = s->sag_vin_mv;
    *set_mv = s->sag_set_mv;
}

bool supply_link_wiring_moved(supply_link_follow_t *f, unsigned edits,
                              unsigned word)
{
    if (f == NULL) {
        return false;
    }
    const bool moved = !f->seen || edits != f->edits || word != f->word;
    f->seen  = true;
    f->edits = edits;
    f->word  = word;
    return moved;
}

bool supply_link_held_pins(const supply_link_t *s, int *tx, int *rx)
{
    const bool known = s != NULL && s->read_any;
    const bool on = known && s->regs[LINK_SP_ENABLE] != 0u;
    if (tx != NULL) {
        *tx = on ? (int)s->regs[LINK_SP_TX_PIN] : -1;
    }
    if (rx != NULL) {
        *rx = on ? (int)s->regs[LINK_SP_RX_PIN] : -1;
    }
    return known;
}

bool supply_link_port_held(const supply_link_t *s)
{
    return s != NULL && s->port_held;
}

bool supply_link_port_holds(const supply_link_t *s, bool pdmini,
                            bool session)
{
    return pdmini && session && supply_link_port_held(s);
}

bool supply_link_session_blocks(bool session, bool ports_own)
{
    return session && !ports_own;
}
