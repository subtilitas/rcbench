/**
 * @file
 * @brief A bus receiver's channels on the PWM outputs; see rx_pass.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_pass.h"

#include <string.h>

#include "link_msg.h"

_Static_assert(LINK_RP_CHANNELS <= 16u, "the bank's masks are 16 bits");
_Static_assert(LINK_RP_COUNT <= LINK_MAX_REGS, "the page");
_Static_assert(RXBUS_CH_MAX >= LINK_RP_CHANNELS, "a frame holds MAP's channels");
_Static_assert(OUT_SPAN == RX_PASS_US_MAX - RX_PASS_US_MIN,
               "1us of the receiver's pulse is 1 unit of the command");

/**
 * @brief A count as a register: at most 65535.
 *
 * @param v The count.
 * @return  The register.
 */
static uint16_t sat16(uint32_t v)
{
    return (uint16_t)(v > 0xFFFFu ? 0xFFFFu : v);
}

/**
 * @brief Whether the bank's channel @p k may take a receiver's value: a
 *        surface, and no DShot, bidirectional DShot or PPM slot renders it.
 *        A channel no slot renders is taken: the slot comes later and is
 *        judged the same way each pass.
 *
 * @param o The bank.
 * @param k The channel, below LINK_RP_CHANNELS.
 * @return  true when the channel may be mapped.
 */
static bool bank_takes(const outputs_t *o, unsigned k)
{
    if (o->channel[k].role != OUT_ROLE_SURFACE) {
        return false;
    }
    for (unsigned i = 0u; i < OUT_MAX_SLOTS; ++i) {
        const out_slot_t *s = &o->slot[i];

        if (s->driver == OUT_DRIVER_NONE || s->driver == OUT_DRIVER_PWM) {
            continue;
        }
        if (k >= s->first_channel && k < (unsigned)s->first_channel + s->channels) {
            return false;
        }
    }
    return true;
}

/**
 * @brief The bank channels MAP feeds.
 *
 * @param p The pass-through.
 * @return  Bit k for each MAP register that is not 0.
 */
static uint16_t map_mask(const rx_pass_t *p)
{
    uint16_t m = 0u;

    for (unsigned k = 0u; k < LINK_RP_CHANNELS; ++k) {
        if ((p->map[k] & LINK_RP_MAP_CH) != 0u) {
            m |= (uint16_t)(1u << k);
        }
    }
    return m;
}

uint16_t rx_pass_fed(const rx_pass_t *p)
{
    return (p != NULL && p->enabled) ? map_mask(p) : 0u;
}

uint16_t rx_pass_pulsing(const rx_pass_t *p)
{
    if (p == NULL || !p->enabled
        || (p->state != (uint8_t)LINK_RXP_LIVE
            && p->state != (uint8_t)LINK_RXP_HOLD)) {
        return 0u;
    }
    return (uint16_t)(map_mask(p) & ~p->missing & ~p->stale);
}

link_rxp_state_t rx_pass_state(const rx_pass_t *p)
{
    return (p != NULL && p->enabled) ? (link_rxp_state_t)p->state
                                     : LINK_RXP_OFF;
}

/**
 * @brief The bank told which channels are fed and which carry no pulse.
 *
 * @param p      The pass-through.
 * @param now_ms The clock, ms.
 */
static void publish(rx_pass_t *p, uint32_t now_ms)
{
    const uint16_t fed = rx_pass_fed(p);

    outputs_set_fed(p->o, fed, now_ms);
    outputs_set_muted(p->o, (uint16_t)(fed & ~rx_pass_pulsing(p)));
}

/**
 * @brief ENABLE 1, the frames asked for: the counters 0, WAIT.
 *
 * @param p      The pass-through.
 * @param bus    The bus, an rxu_bus_t the IOmcu decodes.
 * @param scale  The S.BUS scale, an sbus_scale_t; 0 for any other bus.
 * @param now_ms The clock, ms.
 */
static void start(rx_pass_t *p, uint8_t bus, uint8_t scale, uint32_t now_ms)
{
    p->bus = bus;
    p->scale = scale;
    p->silent_ms = rxbus_silent_ms((rxbus_id_t)bus);
    p->frames = 0u;
    p->bad = 0u;
    p->nch = 0u;
    p->good_run = 0u;
    p->missing = 0u;
    p->stale = map_mask(p);
    p->flags = 0u;
    p->have_good = false;
    p->last_good_ms = now_ms;
    p->last_frame_ms = now_ms;
    p->state = (uint8_t)LINK_RXP_WAIT;
    p->enabled = true;
}

/**
 * @brief ENABLE 0: the mapped channels back to the bench, at their rest.
 *
 * @param p      The pass-through.
 * @param now_ms The clock, ms.
 */
static void stop(rx_pass_t *p, uint32_t now_ms)
{
    p->enabled = false;
    p->state = (uint8_t)LINK_RXP_OFF;
    rx_frames_off(&p->mem, RX_FRAMES_PASS);
    p->bus = 0xFFu;
    p->scale = 0u;
    p->missing = 0u;
    p->stale = 0u;
    p->good_run = 0u;
    publish(p, now_ms);
}

static void dropped(void *ctx, uint32_t now_ms);
static void frame(void *ctx, const rxbus_frame_t *f, uint32_t now_ms,
                  uint32_t late_ms);

void rx_pass_init(rx_pass_t *p, outputs_t *o)
{
    const rx_frames_taker_t t = { .frame = frame, .dropped = dropped,
                                  .ctx = p };

    if (p == NULL) {
        return;
    }
    memset(p, 0, sizeof(*p));
    p->o = o;
    p->bus = 0xFFu;
    rx_frames_init(&p->mem);
    rx_frames_taker(&p->mem, RX_FRAMES_PASS, &t);
}

/* --- the frames ------------------------------------------------------------ */

/**
 * @brief A good frame's values onto the fed channels.
 *
 * @param p      The pass-through.
 * @param f      The frame.
 * @param now_ms The clock, ms.
 */
static void apply(rx_pass_t *p, const rxbus_frame_t *f, uint32_t now_ms)
{
    uint16_t missing = 0u;

    for (unsigned k = 0u; k < LINK_RP_CHANNELS; ++k) {
        const unsigned ch = p->map[k] & LINK_RP_MAP_CH;

        if (ch == 0u) {
            continue;
        }
        if (ch > f->n) {
            missing |= (uint16_t)(1u << k);
            continue;
        }
        p->stale &= (uint16_t)~(1u << k);
        (void)outputs_feed(p->o, (uint8_t)k,
                           rx_pass_command(f->us[ch - 1u],
                                           (p->map[k] & LINK_RP_MAP_REVERSE) != 0u),
                           now_ms);
    }
    p->missing = missing;
}

/**
 * @brief A frame the decoder dropped, or a byte that spoilt one.
 *
 * @param p The pass-through.
 */
static void drop(rx_pass_t *p)
{
    if (p->bad < 0xFFFFFFFFu) {
        ++p->bad;
    }
    p->good_run = 0u;
    if (p->state == (uint8_t)LINK_RXP_LIVE) {
        p->state = (uint8_t)LINK_RXP_HOLD;
    }
}

/**
 * @brief rx_frames_taker_t::dropped: the decoder dropped a frame.
 *
 * @param ctx    The pass-through.
 * @param now_ms The clock, ms.
 */
static void dropped(void *ctx, uint32_t now_ms)
{
    rx_pass_t *p = (rx_pass_t *)ctx;

    drop(p);
    publish(p, now_ms);
}

/**
 * @brief Whether the bus's silence lies between two times on the line.
 *
 * @param p     The pass-through.
 * @param then  The earlier one, ms.
 * @param at_ms The later one, ms; one before @p then is no silence.
 * @return      true for silent_ms or more.
 */
static bool gap(const rx_pass_t *p, uint32_t then, uint32_t at_ms)
{
    const uint32_t ms = at_ms - then;

    return ms < 0x80000000u && ms >= p->silent_ms;
}

/**
 * @brief rx_frames_taker_t::frame: a complete frame.
 *
 * @param ctx    The pass-through.
 * @param f      The frame.
 * @param now_ms The clock, ms.
 * @param late_ms How long before it the frame ended, ms.
 */
static void frame(void *ctx, const rxbus_frame_t *f, uint32_t now_ms,
                  uint32_t late_ms)
{
    rx_pass_t *p = (rx_pass_t *)ctx;
    /* The times silence is judged by are the line's: when the frame ended,
     * not when a pass came to read it. */
    const uint32_t at_ms = now_ms - late_ms;

    if ((p->state == (uint8_t)LINK_RXP_LIVE
         || p->state == (uint8_t)LINK_RXP_HOLD)
        && gap(p, p->last_good_ms, at_ms)) {
        /* The silence ended LIVE before this frame, in the pass that reads it:
         * rx_pass_step() comes after the bytes and would not see it. */
        p->state = (uint8_t)LINK_RXP_SILENT;
        p->good_run = 0u;
    }
    /* Frames count as consecutive only within the silence timeout: a gap of
     * that long between two frames ends the run, in every state. */
    if (gap(p, p->last_frame_ms, at_ms)) {
        p->good_run = 0u;
    }
    p->last_frame_ms = at_ms;
    if (f->failsafe) {
        p->state = (uint8_t)LINK_RXP_FAILSAFE;
        p->good_run = 0u;
        publish(p, now_ms);
        return;
    }
    if (f->frame_lost) {
        drop(p);
        return;
    }
    ++p->frames;
    p->have_good = true;
    p->last_good_ms = at_ms;
    p->nch = f->n;
    if (p->state == (uint8_t)LINK_RXP_LIVE
        || p->state == (uint8_t)LINK_RXP_HOLD) {
        p->state = (uint8_t)LINK_RXP_LIVE;
    } else if (late_ms < p->silent_ms) {
        /* An older frame says nothing of a line that may have died since. */
        if (p->good_run < 0xFFu) {
            ++p->good_run;
        }
        if (p->good_run >= RX_PASS_RESUME_FRAMES) {
            p->state = (uint8_t)LINK_RXP_LIVE;
        }
    }
    if (p->state == (uint8_t)LINK_RXP_LIVE) {
        apply(p, f, now_ms);
    }
    publish(p, now_ms);
}

/**
 * @brief Whether the last frame is too old by the clock, whatever the ring
 *        still holds.  WAIT has no such limit: it carries no pulse, and what
 *        waited at ENABLE is older than the ENABLE.
 * @param p      The pass-through.
 * @param since  When the last frame that counts in this state ended, ms.
 * @param now_ms The clock, ms.
 * @return true in LIVE, HOLD and FAILSAFE from RX_PASS_CEILING timeouts on.
 */
static bool too_old(const rx_pass_t *p, uint32_t since, uint32_t now_ms)
{
    const uint32_t ms = now_ms - since;

    /* A frame that ended after the clock was read is not old. */
    return p->state != (uint8_t)LINK_RXP_WAIT && ms < 0x80000000u
           && ms >= RX_PASS_CEILING * p->silent_ms;
}

/* --- the pass --------------------------------------------------------------- */

/**
 * @brief Whether the command the page took since its SEQ read @p seq_before
 *        was an OPEN, CLOSE or REFORMAT it performed: a refused operation, a
 *        frame sent again (SEQ unchanged) and any other operation are not.
 * @param port       The page.
 * @param seq_before LINK_RC_SEQ before the write.
 * @return true when the line's configuration changed.
 */
static bool line_changed(const rx_port_t *port, uint16_t seq_before)
{
    return port->seq != seq_before && port->refusal == 0u
           && (port->op == (uint8_t)LINK_RX_OP_OPEN
               || port->op == (uint8_t)LINK_RX_OP_CLOSE
               || port->op == (uint8_t)LINK_RX_OP_REFORMAT);
}

uint8_t rx_pass_rx_ctl_write(rx_pass_t *p, rx_port_t *port, uint8_t off,
                             uint8_t n, const uint16_t *in, uint32_t now_ms)
{
    const uint16_t before = port != NULL ? port->seq : 0u;
    const uint8_t nack = rx_port_write(port, off, n, in, now_ms);

    if (p != NULL && port != NULL && p->enabled && line_changed(port, before)) {
        /* The line's source changed under the decoder: the way back is a
         * write of ENABLE 1, which starts the decoder of the bus then
         * held. */
        stop(p, now_ms);
        p->flags |= LINK_RP_F_BUS;
    }
    return nack;
}

void rx_pass_step(rx_pass_t *p, bool line_run, uint32_t now_ms)
{
    if (p == NULL) {
        return;
    }
    if (p->enabled && !line_run) {
        /* STOP, ABORT, CLOSE, a lost heartbeat or link: the way back is a
         * write of ENABLE 1. */
        stop(p, now_ms);
        p->flags |= LINK_RP_F_CUT;
        return;
    }
    if (!p->enabled) {
        return;
    }
    /* A channel that became a throttle, or that an ESC's or a PPM slot
     * renders, goes back to the bench. */
    for (unsigned k = 0u; k < LINK_RP_CHANNELS; ++k) {
        if (p->map[k] != 0u && !bank_takes(p->o, k)) {
            p->map[k] = 0u;
            p->missing &= (uint16_t)~(1u << k);
            p->stale &= (uint16_t)~(1u << k);
            p->flags |= LINK_RP_F_DROPPED;
        }
    }
    /* Judged at the time the line has been read to: bytes that wait may hold
     * the next frame, and once none waits that time is now. */
    const uint32_t since = p->state == (uint8_t)LINK_RXP_FAILSAFE
                               ? p->last_frame_ms : p->last_good_ms;
    if (rx_frames_elapsed(&p->mem, now_ms, since) >= p->silent_ms
        || too_old(p, since, now_ms)) {
        /* The silence timeout ends a run of good frames in every state. */
        p->good_run = 0u;
        p->state = (uint8_t)LINK_RXP_SILENT;
    }
    if (p->state == (uint8_t)LINK_RXP_HOLD) {
        /* The last value stays, and is no stale command. */
        for (unsigned k = 0u; k < LINK_RP_CHANNELS; ++k) {
            if ((p->map[k] & LINK_RP_MAP_CH) != 0u) {
                (void)outputs_keepalive(p->o, (uint8_t)k, now_ms);
            }
        }
    }
    publish(p, now_ms);
}

/* --- the page --------------------------------------------------------------- */

uint8_t rx_pass_write(rx_pass_t *p, uint8_t off, uint8_t n,
                      const uint16_t *in, const rx_pass_ctx_t *c,
                      uint32_t now_ms)
{
    uint16_t map[LINK_RP_CHANNELS];
    bool enable;
    uint8_t scale;

    if (p == NULL || in == NULL || c == NULL) {
        return LINK_NACK_BAD_RANGE;
    }
    enable = p->enabled;
    scale = p->scale;
    if ((unsigned)off + n > (unsigned)LINK_RP_COUNT) {
        return LINK_NACK_BAD_RANGE;
    }
    if (n == 0u) {
        return 0u;
    }
    if (off < (uint8_t)LINK_RP_ENABLE) {
        return LINK_NACK_READ_ONLY;
    }
    memcpy(map, p->map, sizeof(map));
    for (unsigned i = 0u; i < n; ++i) {
        const unsigned r = (unsigned)off + i;

        if (r == (unsigned)LINK_RP_ENABLE) {
            const unsigned sc = (in[i] & LINK_RP_EN_SCALE) >> LINK_RP_EN_SCALE_SHIFT;

            if ((in[i] & ~(uint16_t)(LINK_RP_EN_ON | LINK_RP_EN_SCALE)) != 0u
                || sc >= (unsigned)SBUS_SCALE_COUNT
                || (sc != 0u && (in[i] & LINK_RP_EN_ON) == 0u)) {
                return LINK_NACK_BAD_VALUE;
            }
            enable = (in[i] & LINK_RP_EN_ON) != 0u;
            scale = (uint8_t)sc;
        } else {
            const unsigned k = r - (unsigned)LINK_RP_MAP;
            const uint16_t v = in[i];
            const uint16_t ch = (uint16_t)(v & LINK_RP_MAP_CH);

            if ((v & (uint16_t)~(LINK_RP_MAP_CH | LINK_RP_MAP_REVERSE)) != 0u
                || ch > LINK_RP_CHANNELS
                || (ch == 0u && v != 0u)
                || (ch != 0u && !bank_takes(p->o, k))) {
                return LINK_NACK_BAD_VALUE;
            }
            map[k] = v;
        }
    }
    const bool map_change = memcmp(map, p->map, sizeof(map)) != 0;
    /* Another scale than the one that runs is an ON again: the decoder
     * starts fresh in WAIT, so no frame read in the old scale feeds a pulse
     * after it. */
    const bool on = enable && (!p->enabled || scale != p->scale);

    if ((on || map_change) && c->armed) {
        return LINK_NACK_BUSY;
    }
    /* The buses of the outputs only, whatever buses the panel decodes; the
     * scale is S.BUS's. */
    if (on && (!c->line_run || !rxbus_on_outputs((rxbus_id_t)c->bus)
               || (scale != 0u && c->bus != (uint8_t)RXBUS_SBUS)
               || !rx_frames_on(&p->mem, RX_FRAMES_PASS, c->bus, scale))) {
        return LINK_NACK_BAD_VALUE;
    }
    for (unsigned k = 0u; k < LINK_RP_CHANNELS; ++k) {
        if (map[k] != p->map[k]) {
            /* A new entry takes its value from the next good frame: no
             * cached value of an earlier frame, and no command of the
             * bench's, is sent meanwhile. */
            p->stale |= (uint16_t)(1u << k);
            p->missing &= (uint16_t)~(1u << k);
        }
    }
    memcpy(p->map, map, sizeof(map));
    if (on) {
        start(p, c->bus, scale, now_ms);
    } else if (!enable && p->enabled) {
        stop(p, now_ms);
        p->flags = 0u;
        return 0u;
    }
    p->missing &= map_mask(p);
    p->stale &= map_mask(p);
    publish(p, now_ms);
    return 0u;
}

void rx_pass_read(const rx_pass_t *p, uint8_t off, uint8_t n, uint16_t *out,
                  uint32_t now_ms)
{
    uint16_t all[LINK_RP_COUNT];

    if (p == NULL || out == NULL || (unsigned)off + n > (unsigned)LINK_RP_COUNT) {
        return;
    }
    memset(all, 0, sizeof(all));
    all[LINK_RP_STATE] = (uint16_t)rx_pass_state(p);
    all[LINK_RP_FLAGS] = (uint16_t)(p->flags
                                    | (p->enabled && p->missing != 0u
                                           ? LINK_RP_F_MISSING : 0u));
    all[LINK_RP_BUS] = p->enabled ? p->bus : 0xFFu;
    all[LINK_RP_FRAMES] = (uint16_t)p->frames;
    all[LINK_RP_BAD] = sat16(p->bad);
    all[LINK_RP_AGE_MS] = p->enabled && p->have_good
                              ? sat16((uint32_t)(now_ms - p->last_good_ms))
                              : 0xFFFFu;
    all[LINK_RP_NCH] = p->nch;
    all[LINK_RP_FED] = rx_pass_fed(p);
    all[LINK_RP_PULSING] = rx_pass_pulsing(p);
    all[LINK_RP_ENABLE] = p->enabled
        ? (uint16_t)(LINK_RP_EN_ON
                     | ((unsigned)p->scale << LINK_RP_EN_SCALE_SHIFT))
        : 0u;
    for (unsigned k = 0u; k < LINK_RP_CHANNELS; ++k) {
        all[LINK_RP_MAP + k] = p->map[k];
    }
    for (unsigned i = 0u; i < n; ++i) {
        out[i] = all[off + i];
    }
}
