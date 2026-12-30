/**
 * @file
 * @brief The panel's end of RX_PASS.  See rx_pass_link.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_pass_link.h"

#include <stdatomic.h>
#include <string.h>

#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "rxbus_auto.h"
#include "sbus.h"

/** @brief Whether @p every ms have passed since @p then. */
#define DUE(now, then, every) ((uint32_t)((now) - (then)) >= (every))

/** @brief Registers a map frame carries: one link frame. */
#define FRAME_REGS 4u

_Static_assert(LINK_RP_CHANNELS % FRAME_REGS == 0u, "the map is whole frames");
_Static_assert(LINK_RP_COUNT <= LINK_MAX_REGS, "the status is one read");
_Static_assert(LINK_CC_COUNT <= LINK_MAX_REGS
               && LINK_RP_CHANNELS == RXP_LINK_ENDS_PAGES * LINK_OUT_CHANNELS,
               "the endpoints are one read a page");

void rx_pass_link_init(rx_pass_link_t *l)
{
    if (l != NULL) {
        memset(l, 0, sizeof(*l));
        l->bind_no = 1u;        /* no binding is read, no map is of one */
    }
}

/**
 * @brief The IOmcu's ENABLE as last read.
 * @param l The module.
 * @return true when it reads 1.
 */
static bool enabled(const rx_pass_link_t *l)
{
    return l->known && l->regs[LINK_RP_ENABLE] != 0u;
}

/**
 * @brief Whether an ENABLE 0 is owed: the ask is not ON and the IOmcu may
 *        have ENABLE 1.
 * @param l The module.
 * @return true until a read or an acknowledged write shows ENABLE 0.
 */
static bool off_owed(const rx_pass_link_t *l)
{
    return !l->want_on && l->may_on;
}

/**
 * @brief The scale a bus is read in: the one the panel holds for S.BUS, 0
 *        for any other bus.
 * @param l   The module.
 * @param bus An rxbus_id_t.
 * @return An sbus_scale_t.
 */
static uint8_t scale_for(const rx_pass_link_t *l, uint8_t bus)
{
    return bus == (uint8_t)RXBUS_SBUS ? l->scale : 0u;
}

/**
 * @brief The ENABLE value that starts the pass-through: ON, with the scale
 *        the ask was taken with when the IOmcu takes one.
 * @param l The module.
 * @return The register value.
 */
static uint16_t enable_value(const rx_pass_link_t *l)
{
    return (uint16_t)(LINK_RP_EN_ON
                      | (l->scale_ok ? (unsigned)l->on_scale
                                           << LINK_RP_EN_SCALE_SHIFT
                                     : 0u));
}

/**
 * @brief Whether the scale in force is the one the ask was taken with: the
 *        IOmcu's ENABLE says so (4.56 or later) and the panel still holds it.
 *        An IOmcu before 4.56 has no scale to compare.
 * @param l The module.
 * @return true when they agree.
 */
static bool scale_agrees(const rx_pass_link_t *l)
{
    return !l->scale_ok
           || (((l->regs[LINK_RP_ENABLE] & LINK_RP_EN_SCALE)
                >> LINK_RP_EN_SCALE_SHIFT) == l->on_scale
               && scale_for(l, l->bus) == l->on_scale);
}

/**
 * @brief The ask ends.
 * @param l      The module.
 * @param reason An rxp_reason_t.
 */
static void drop(rx_pass_link_t *l, rxp_reason_t reason)
{
    if (l->want_on) {
        l->want_on = false;
        /* The IOmcu may be enabled still: may_on says so, whatever ended
         * the ask. */
        l->ran = false;
        l->en_sent = false;
        l->reason = (uint8_t)reason;
    }
}

/**
 * @brief Whether the ON is stale: a STOP has passed since it was accepted, or
 *        there is no count to tell (no ENABLE 1 is written without one).
 * @param l The module.
 * @return true for an ON the count has passed.
 */
static bool on_stale(const rx_pass_link_t *l)
{
    return l->want_on && (l->stop_count == NULL || l->stop_count() != l->on_gen);
}

void rx_pass_link_set_stop_source(rx_pass_link_t *l, uint32_t (*count)(void))
{
    if (l != NULL) {
        l->stop_count = count;
    }
}

bool rx_pass_link_check_stop(rx_pass_link_t *l)
{
    if (l == NULL || !on_stale(l)) {
        return false;
    }
    drop(l, RXP_R_STOP);
    return true;
}

void rx_pass_link_clearing(rx_pass_link_t *l)
{
    if (l != NULL && l->want_on && !enabled(l)) {
        drop(l, RXP_R_CLEAR);
    }
}

/**
 * @brief The outputs a map names, the panel's and the IOmcu's as last read.
 * @param l The module.
 * @return Bit k for output k with an entry in either.
 */
static uint16_t mapped_outputs(const rx_pass_link_t *l)
{
    uint16_t m = 0u;

    for (unsigned k = 0u; k < LINK_RP_CHANNELS; ++k) {
        if (l->want_map[k] != 0u || l->regs[(size_t)LINK_RP_MAP + k] != 0u) {
            m = (uint16_t)(m | (1u << k));
        }
    }
    return m;
}

void rx_pass_link_came_up(rx_pass_link_t *l, uint16_t minor, uint16_t caps)
{
    if (l == NULL) {
        return;
    }
    l->up = true;
    l->has_page = minor >= RXP_LINK_MINOR
                  && (caps & (uint16_t)LINK_CAP_RECEIVER) != 0u;
    l->scale_ok = l->has_page && minor >= LINK_MINOR_SBUS_SCALE;
    l->ppm_ok = l->has_page && minor >= RXP_LINK_MINOR_PPM;
    l->crsf_ok = l->has_page && minor >= RXP_LINK_MINOR_CRSF;
    l->known = false;
    l->tries = 0u;
    l->poll_now = true;
}

void rx_pass_link_set_scale(rx_pass_link_t *l, unsigned scale)
{
    if (l == NULL) {
        return;
    }
    l->scale = (uint8_t)(scale < (unsigned)SBUS_SCALE_COUNT
                             ? scale : (unsigned)SBUS_SCALE_DEFAULT);
    if (l->want_on && l->scale_ok && scale_for(l, l->bus) != l->on_scale) {
        /* The ask stands on a scale the screen no longer shows: it ends
         * here, and the ENABLE 0 it owes goes out first in the pass. */
        drop(l, RXP_R_SCALE);
    }
}

void rx_pass_link_lost(rx_pass_link_t *l)
{
    if (l == NULL) {
        return;
    }
    drop(l, RXP_R_LINK);
    /* The IOmcu clears ENABLE itself when the link is silent. */
    l->may_on = false;
    /* fed_may stays: a lost link does not prove the IOmcu stopped feeding.
     * Only a status read after the link is back sets it. */
    l->up = false;
    l->known = false;
    l->polled = false;
    memset(l->regs, 0, sizeof(l->regs));
}

bool rx_pass_link_unconfirmed(const rx_pass_link_t *l)
{
    return l != NULL && l->up && l->has_page
           && (!l->known || off_owed(l) || (l->want_on && !enabled(l)));
}

bool rx_pass_link_servo_block(const rx_pass_link_t *l)
{
    return l != NULL
           && (rx_pass_link_unconfirmed(l)
               || (l->up && l->has_page && l->fed_may != 0u));
}

/** @brief rx_pass_map_of_post()'s number. */
static atomic_uint_least32_t s_map_of;

/**
 * @brief Whether the map is of the binding the IOmcu holds, and the screens
 *        are not moving it.
 * @param l The module.
 * @return true then; false until the first reading is followed.
 */
static bool bound(const rx_pass_link_t *l)
{
    return l->map_no == l->bind_no && atomic_load(&s_map_of) == l->bind_no;
}

uint32_t rx_pass_link_rebound(rx_pass_link_t *l)
{
    if (l == NULL) {
        return 0u;
    }
    if (++l->bind_no == 0u) {
        l->bind_no = 1u;
    }
    l->map_refused = false;
    l->poll_now = true;
    return l->bind_no;
}

void rx_pass_link_take(rx_pass_link_t *l, uint16_t *map)
{
    if (l == NULL || map == NULL) {
        return;
    }
    /* Before the entries: a map that moves while it is read is of the number
     * the screens took back, and bound() sees that. */
    l->map_no = atomic_load(&s_map_of);
    rx_pass_map_poll(map);
}

uint16_t rx_pass_link_map_diff(const rx_pass_link_t *l)
{
    uint16_t diff = 0u;

    if (l == NULL) {
        return 0u;
    }
    if (!l->known || !bound(l)) {
        return 0xFFFFu;
    }
    for (unsigned k = 0u; k < LINK_RP_CHANNELS; ++k) {
        if (l->want_map[k] != l->regs[(size_t)LINK_RP_MAP + k]) {
            diff |= (uint16_t)(1u << k);
        }
    }
    return diff;
}

bool rx_pass_link_arm_ok(const rx_pass_link_t *l)
{
    /* The outputs follow the map the IOmcu holds: ARM waits for a read that
     * shows it is the one the panel wants. */
    return l != NULL && l->up && l->want_on && !off_owed(l) && enabled(l)
           && scale_agrees(l) && rx_pass_link_map_diff(l) == 0u;
}

void rx_pass_link_set_armed(rx_pass_link_t *l, bool armed)
{
    if (l != NULL) {
        l->armed = armed;
    }
}

void rx_pass_link_set_owner(rx_pass_link_t *l, bool own)
{
    if (l != NULL) {
        l->own = own;
    }
}

void rx_pass_link_stop(rx_pass_link_t *l)
{
    if (l != NULL) {
        drop(l, RXP_R_STOP);
    }
}

void rx_pass_link_error(rx_pass_link_t *l)
{
    if (l != NULL && !enabled(l)) {
        drop(l, RXP_R_STOP);
    }
}

bool rx_pass_link_wants_line(const rx_pass_link_t *l)
{
    return l != NULL && l->want_on;
}

/**
 * @brief An ON the panel refuses before it asks: no ask stands for it, no line
 *        is held, nothing is written, and the reason is kept for the footer.
 *        An ask that already stands is left as it is, with its line, its
 *        beliefs (may_on, fed_may) and its way to ENABLE 0 (OFF, STOP, a cut):
 *        a refused ON changes nothing of a running pass-through.
 * @param l      The module.
 * @param reason An rxp_reason_t.
 */
static void refuse_on(rx_pass_link_t *l, rxp_reason_t reason)
{
    if (!l->want_on) {
        l->ran = false;
        l->reason = (uint8_t)reason;
    }
}

void rx_pass_link_ask(rx_pass_link_t *l, unsigned cmd, uint8_t port,
                      uint8_t bus, const uint16_t *map, bool want_ends,
                      uint32_t now_ms)
{
    if (l == NULL) {
        return;
    }
    if (map != NULL) {
        if (memcmp(map, l->want_map, sizeof(l->want_map)) != 0) {
            memcpy(l->want_map, map, sizeof(l->want_map));
            l->poll_now = true;
        }
    }
    l->want_ends = want_ends;
    if (cmd == 1u && bus == RXBUS_AUTO_ASK) {
        /* AUTO has found no bus: there is none to ask for. */
        refuse_on(l, RXP_R_NO_BUS);
    } else if (cmd == 1u && (l->stop_count == NULL
                      || !rxbus_on_outputs((rxbus_id_t)bus))) {
        /* No count of STOPs to hold the ON against, or a bus the IOmcu does
         * not decode (it would refuse ENABLE 1): nothing is enabled. */
        refuse_on(l, RXP_R_REFUSED);
    } else if (cmd == 1u && (!l->up || !l->has_page)) {
        /* Nothing to ask: no link, or an IOmcu without the page. */
        l->want_on = false;
        l->ran = false;
        l->reason = (uint8_t)(l->up ? RXP_R_NO_PAGE : RXP_R_LINK);
    } else if (cmd == 1u && l->armed) {
        /* The bench is ARMED: ENABLE 1 would be refused with BUSY. */
        refuse_on(l, RXP_R_ARMED);
    } else if (cmd == 1u && bus == (uint8_t)RXBUS_PPM && !l->ppm_ok) {
        /* An IOmcu before 4.58 refuses bus 7 in ENABLE: it is not asked. */
        refuse_on(l, RXP_R_PPM_OLD);
    } else if (cmd == 1u && bus == (uint8_t)RXBUS_CRSF && !l->crsf_ok) {
        /* And one before 4.60 refuses bus 3. */
        refuse_on(l, RXP_R_CRSF_OLD);
    } else if (cmd == 1u) {
        l->want_on = true;
        l->on_gen = l->stop_count();
        l->port = (uint8_t)(port & 3u);
        l->bus = bus;
        l->on_scale = scale_for(l, bus);
        l->ran = false;
        l->en_sent = false;
        l->reason = (uint8_t)RXP_R_NONE;
        l->ask_ms = now_ms;
        l->poll_now = true;
    } else if (cmd == 2u) {
        l->want_on = false;
        l->ran = false;
        l->en_sent = false;
        l->may_on = true;       /* an OFF is taken for one that may be needed */
        l->reason = (uint8_t)RXP_R_NONE;
        l->poll_now = true;
    }
}

/**
 * @brief One exchange, counted: the link is down after RXP_LINK_RETRIES
 *        without an answer in a row.
 * @param l    The module.
 * @param x    The exchange.
 * @param regs Receives a read.
 * @param xchg The carrier.
 * @param ctx  Its context.
 * @return The carrier's result.
 */
static int exchange(rx_pass_link_t *l, const rx_link_xfer_t *x, uint16_t *regs,
                    rx_link_xchg_fn xchg, void *ctx)
{
    const int r = xchg(ctx, x, regs);

    if (r == RX_LINK_NO_ANSWER) {
        if (++l->tries >= RXP_LINK_RETRIES) {
            l->known = false;
            l->tries = RXP_LINK_RETRIES;
        }
    } else {
        l->tries = 0u;
    }
    return r;
}

/**
 * @brief Reads RX_PASS.
 * @param l      The module.
 * @param now_ms The time, ms.
 * @param xchg   The carrier.
 * @param ctx    Its context.
 */
static void read_status(rx_pass_link_t *l, uint32_t now_ms,
                        rx_link_xchg_fn xchg, void *ctx)
{
    const rx_link_xfer_t x = { false, LINK_PAGE_RX_PASS, 0u,
                               (uint8_t)LINK_RP_COUNT, { 0u } };
    uint16_t regs[LINK_MAX_REGS] = { 0u };
    int r;

    l->status_ms = now_ms;
    l->polled = true;
    l->poll_now = false;
    r = exchange(l, &x, regs, xchg, ctx);
    if (r == (int)LINK_NACK_BAD_PAGE) {
        /* An answer of the live link: the IOmcu has no such page, so nothing
         * can be fed. */
        l->has_page = false;
        l->scale_ok = false;
        l->ppm_ok = false;
        l->crsf_ok = false;
        l->known = false;
        l->fed_may = 0u;
        drop(l, RXP_R_REFUSED);
        return;
    }
    if (r != RX_LINK_ACK) {
        return;
    }
    memcpy(l->regs, regs, sizeof(l->regs));
    l->known = true;
    if (l->regs[LINK_RP_ENABLE] != 0u) {
        l->ran = true;
        if (l->want_on && !scale_agrees(l)) {
            /* The IOmcu runs another scale than the ask: nothing it feeds
             * is in the scale the screen shows.  The ask ends, ENABLE 0 is
             * owed (may_on is set below). */
            drop(l, RXP_R_SCALE);
        }
    } else if (l->want_on && (l->ran || l->en_sent)) {
        /* An ENABLE 1 went out (answered or not: it may have been applied)
         * and the status reads 0: a stop of the line, a CLOSE or a lost link
         * cut it, or the line's source changed (LINK_RP_F_BUS).  One ON
         * writes no second ENABLE 1 after that; the way back is a tap. */
        drop(l, (l->regs[LINK_RP_FLAGS] & LINK_RP_F_BUS) != 0u ? RXP_R_BUS
                                                               : RXP_R_CUT);
    }
    /* The read is the one evidence there is: it sets and clears may_on. */
    l->may_on = l->regs[LINK_RP_ENABLE] != 0u;
    /* This read is taken after every write the panel has made: what it says
     * is the belief now.  ENABLE 0 feeds nothing. */
    l->fed_may = l->may_on ? l->regs[LINK_RP_FED] : 0u;
}

/**
 * @brief The endpoint page to read now: one with a mapped output that was not
 *        asked yet, or was RXP_LINK_ENDS_MS ago.  While no screen lists the
 *        driven outputs, or ENABLE does not read 1, none is, and what was read
 *        is forgotten: SERVO may write the endpoints then.  It is forgotten
 *        too when the bench arms or disarms: an ARM of the pass-through writes
 *        the servo profile's endpoints before it lands.
 * @param l      The module.
 * @param now_ms The time, ms.
 * @return 0 for CHAN_CFG, 1 for CHAN_CFG_HI; RXP_LINK_ENDS_PAGES for none.
 */
static unsigned ends_due(rx_pass_link_t *l, uint32_t now_ms)
{
    const bool shown = l->want_ends && enabled(l);
    unsigned p;

    if (!shown || l->ends_armed != l->armed) {
        l->ends_armed = l->armed;
        l->ends_read = 0u;
        memset(l->min_us, 0, sizeof(l->min_us));
        memset(l->max_us, 0, sizeof(l->max_us));
    }
    if (!shown) {
        return RXP_LINK_ENDS_PAGES;
    }
    for (p = 0u; p < RXP_LINK_ENDS_PAGES; ++p) {
        const unsigned mask = 0xFFu << (p * LINK_OUT_CHANNELS);

        if ((l->regs[LINK_RP_FED] & mask) != 0u
            && ((l->ends_read & (1u << p)) == 0u
                || DUE(now_ms, l->ends_ms[p], RXP_LINK_ENDS_MS))) {
            break;
        }
    }
    return p;
}

/**
 * @brief Reads the endpoints of 8 of the bank's channels.  A read that brings
 *        none leaves the ones held.
 * @param l      The module.
 * @param p      0 for CHAN_CFG, 1 for CHAN_CFG_HI.
 * @param now_ms The time, ms.
 * @param xchg   The carrier.
 * @param ctx    Its context.
 */
static void read_ends(rx_pass_link_t *l, unsigned p, uint32_t now_ms,
                      rx_link_xchg_fn xchg, void *ctx)
{
    const rx_link_xfer_t x = {
        false,
        (uint8_t)(p == 0u ? LINK_PAGE_CHAN_CFG : LINK_PAGE_CHAN_CFG_HI), 0u,
        (uint8_t)LINK_CC_COUNT, { 0u }
    };
    uint16_t regs[LINK_MAX_REGS] = { 0u };

    l->ends_ms[p] = now_ms;
    l->ends_read |= (uint8_t)(1u << p);
    if (exchange(l, &x, regs, xchg, ctx) == RX_LINK_ACK) {
        for (unsigned i = 0u; i < LINK_OUT_CHANNELS; ++i) {
            const uint16_t *r = &regs[(size_t)i * LINK_CC_STRIDE];
            const size_t k = (size_t)p * LINK_OUT_CHANNELS + i;

            const uint16_t a = r[LINK_CC_MIN_US];
            const uint16_t b = r[LINK_CC_MAX_US];

            /* The page returns them as written; the bank drives between the
             * lower and the higher (outputs_set_endpoints()). */
            l->min_us[k] = a < b ? a : b;
            l->max_us[k] = a < b ? b : a;
        }
    }
}

/**
 * @brief The first frame of the map the IOmcu does not have.
 * @param l The module.
 * @return The frame, 0 to 3; LINK_RP_CHANNELS / 4 when the maps agree.
 */
static unsigned map_frame_due(const rx_pass_link_t *l)
{
    unsigned f;

    for (f = 0u; f < LINK_RP_CHANNELS / FRAME_REGS; ++f) {
        const size_t at = (size_t)f * FRAME_REGS;

        if (memcmp(&l->want_map[at], &l->regs[(size_t)LINK_RP_MAP + at],
                   FRAME_REGS * sizeof(l->want_map[0])) != 0) {
            break;
        }
    }
    return f;
}

/**
 * @brief Writes one frame of the map.
 * @param l      The module.
 * @param f      The frame, 0 to 3.
 * @param now_ms The time, ms.
 * @param xchg   The carrier.
 * @param ctx    Its context.
 */
static void write_map_frame(rx_pass_link_t *l, unsigned f, uint32_t now_ms,
                            rx_link_xchg_fn xchg, void *ctx)
{
    rx_link_xfer_t x = { true, LINK_PAGE_RX_PASS,
                         (uint8_t)(LINK_RP_MAP + f * FRAME_REGS),
                         (uint8_t)FRAME_REGS, { 0u } };
    uint16_t none[LINK_MAX_REGS];
    int r;

    memcpy(x.regs, &l->want_map[(size_t)f * FRAME_REGS],
           FRAME_REGS * sizeof(x.regs[0]));
    if (l->may_on) {
        /* Enabled, a frame that lands feeds its outputs at once. */
        l->fed_may = (uint16_t)(l->fed_may | mapped_outputs(l));
    }
    r = exchange(l, &x, none, xchg, ctx);
    l->poll_now = true;
    if (r == (int)LINK_NACK_BUSY) {
        l->busy = true;
        l->busy_ms = now_ms;
    } else if (r == (int)LINK_NACK_BAD_VALUE) {
        /* Not asked again until the panel's map changes. */
        memcpy(l->refused_map, l->want_map, sizeof(l->refused_map));
        l->map_refused = true;
    } else if (r == RX_LINK_ACK) {
        l->map_refused = false;
    }
}

/**
 * @brief Writes ENABLE.
 * @param l      The module.
 * @param value  0, or LINK_RP_EN_ON with the scale.
 * @param xchg   The carrier.
 * @param ctx    Its context.
 * @return The carrier's result.
 */
static int write_enable(rx_pass_link_t *l, uint16_t value,
                        rx_link_xchg_fn xchg, void *ctx)
{
    rx_link_xfer_t x = { true, LINK_PAGE_RX_PASS, (uint8_t)LINK_RP_ENABLE, 1u,
                         { 0u } };
    uint16_t none[LINK_MAX_REGS];
    int r;

    x.regs[0] = value;
    r = exchange(l, &x, none, xchg, ctx);
    l->poll_now = true;
    return r;
}

unsigned rx_pass_link_urgent(rx_pass_link_t *l, uint32_t now_ms,
                             rx_link_xchg_fn xchg, void *ctx)
{
    int r;

    if (l == NULL || xchg == NULL || !l->up || !l->has_page
        || !off_owed(l) || (l->off_tried && l->off_ms == now_ms)) {
        return 0u;
    }
    l->off_tried = true;
    l->off_ms = now_ms;
    r = write_enable(l, 0u, xchg, ctx);
    if (r == RX_LINK_ACK) {
        l->may_on = false;
        l->regs[LINK_RP_ENABLE] = 0u;
    } else if (r == (int)LINK_NACK_BAD_PAGE) {
        l->may_on = false;          /* no page: nothing to switch off */
        l->fed_may = 0u;
    }
    return 1u;
}

unsigned rx_pass_link_service(rx_pass_link_t *l, uint32_t now_ms, bool safe,
                              bool line_run, rx_link_xchg_fn xchg, void *ctx)
{
    unsigned n = 0u;

    if (l == NULL || xchg == NULL) {
        return 0u;
    }
    l->now_ms = now_ms;
    l->armed = !safe;
    (void)rx_pass_link_check_stop(l);
    if (l->busy && DUE(now_ms, l->busy_ms, RXP_LINK_BUSY_MS)) {
        l->busy = false;
    }
    if (!l->up || !l->has_page) {
        return 0u;
    }
    if (l->want_on && !line_run && DUE(now_ms, l->ask_ms, RXP_LINK_OPEN_MS)) {
        drop(l, RXP_R_LINE);
    }
    if (l->want_on && !enabled(l) && !bound(l)
        && DUE(now_ms, l->ask_ms, RXP_LINK_OPEN_MS)) {
        drop(l, RXP_R_UNREAD);  /* no reading of the outputs came */
    }
    n += rx_pass_link_urgent(l, now_ms, xchg, ctx);
    while (n < RXP_LINK_PASS_MAX && l->up && l->has_page) {
        unsigned ends;
        const uint32_t every = l->want_on || enabled(l) || off_owed(l)
                                   ? RXP_LINK_STATUS_MS
                                                        : RXP_LINK_IDLE_MS;

        if (!l->known || l->poll_now || !l->polled
            || DUE(now_ms, l->status_ms, every)) {
            if (l->polled && l->tries >= RXP_LINK_RETRIES
                && !DUE(now_ms, l->status_ms, RXP_LINK_STATUS_MS)) {
                break;
            }
            read_status(l, now_ms, xchg, ctx);
            ++n;
            continue;
        }
        if (safe && !l->busy && bound(l)
            && map_frame_due(l) < LINK_RP_CHANNELS / FRAME_REGS
            && !(l->map_refused
                 && memcmp(l->want_map, l->refused_map,
                           sizeof(l->want_map)) == 0)) {
            write_map_frame(l, map_frame_due(l), now_ms, xchg, ctx);
            ++n;
            continue;
        }
        if (l->want_on && !on_stale(l) && !enabled(l) && line_run && safe
            && bound(l) && map_frame_due(l) == LINK_RP_CHANNELS / FRAME_REGS) {
            const bool was_on = l->may_on;
            const uint16_t was_fed = l->fed_may;
            int r;

            if (rx_pass_link_check_stop(l)) {
                continue;           /* a stop passed since the ON: no ENABLE 1 */
            }
            l->en_sent = true;
            l->may_on = true;       /* from the send, answered or not */
            l->fed_may = (uint16_t)(l->fed_may | mapped_outputs(l));
            r = write_enable(l, enable_value(l), xchg, ctx);
            ++n;
            if (r == (int)LINK_NACK_BUSY || r == (int)LINK_NACK_BAD_VALUE) {
                l->en_sent = false;     /* refused: it is not in force */
                l->may_on = was_on;
                l->fed_may = was_fed;
            }
            if (r == (int)LINK_NACK_BUSY) {
                drop(l, RXP_R_ARMED);
            } else if (r == (int)LINK_NACK_BAD_VALUE) {
                drop(l, RXP_R_REFUSED);
            } else if (r == RX_LINK_ACK) {
                l->regs[LINK_RP_ENABLE] = enable_value(l);
                l->ran = true;
            }
            continue;
        }
        if (l->want_on && !enabled(l) && !safe) {
            /* An ON that finds the bench ARMED is refused here. */
            drop(l, RXP_R_ARMED);
            continue;
        }
        if (l->want_on && !enabled(l) && l->map_refused
            && memcmp(l->want_map, l->refused_map, sizeof(l->want_map)) == 0) {
            /* The IOmcu cannot take the map this ON stands on. */
            drop(l, RXP_R_MAP);
            continue;
        }
        ends = ends_due(l, now_ms);
        if (ends < RXP_LINK_ENDS_PAGES) {
            read_ends(l, ends, now_ms, xchg, ctx);
            ++n;
            continue;
        }
        break;
    }
    return n;
}

void rx_pass_link_feed(const rx_pass_link_t *l, rx_pass_feed_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (l == NULL) {
        return;
    }
    out->up = l->up;
    out->has_page = l->has_page;
    out->known = l->known;
    out->want_on = l->want_on;
    out->reason = l->reason;
    out->map_refused = l->map_refused;
    out->scale_old = l->up && l->has_page && !l->scale_ok
                     && (l->want_on ? scale_for(l, l->bus) : l->scale) != 0u;
    out->ppm_old = l->up && l->has_page && !l->ppm_ok;
    out->crsf_old = l->up && l->has_page && !l->crsf_ok;
    out->armed = l->armed;
    out->armed_own = l->armed && l->own;
    out->unconfirmed = rx_pass_link_unconfirmed(l);
    out->fed_may = (l->up && l->has_page) ? l->fed_may : 0u;
    out->map_diff = rx_pass_link_map_diff(l);
    out->bus = 0xFFu;
    if (l->known) {
        out->bus = (uint8_t)l->regs[LINK_RP_BUS];
        out->enabled = l->regs[LINK_RP_ENABLE] != 0u;
        out->state = out->enabled ? (uint8_t)l->regs[LINK_RP_STATE]
                                  : (uint8_t)LINK_RXP_OFF;
        out->flags = l->regs[LINK_RP_FLAGS];
        out->frames = l->regs[LINK_RP_FRAMES];
        out->bad = l->regs[LINK_RP_BAD];
        out->age_ms = l->regs[LINK_RP_AGE_MS];
        out->nch = (uint8_t)l->regs[LINK_RP_NCH];
        out->fed = l->regs[LINK_RP_FED];
        out->pulsing = l->regs[LINK_RP_PULSING];
        memcpy(out->map, &l->regs[LINK_RP_MAP], sizeof(out->map));
        memcpy(out->min_us, l->min_us, sizeof(out->min_us));
        memcpy(out->max_us, l->max_us, sizeof(out->max_us));
    }
}

/* --- from the screens to the task ---------------------------------------- */

/** @brief The newest command: kind in bits 17 to 16 (1 ON, 2 OFF), bus in
 *         bits 15 to 8, port in bits 7 to 0; 0 for none taken. */
static atomic_uint s_cmd;
/** @brief The map's entries, each one atomic: a poll that meets a post half
 *         way gets old entries and new ones, and the next poll the new. */
static atomic_ushort s_map[LINK_RP_CHANNELS];

void rx_pass_cmd_on(uint8_t port, uint8_t bus)
{
    atomic_store(&s_cmd, (1u << 16) | ((unsigned)bus << 8)
                             | (unsigned)(port & 3u));
}

void rx_pass_cmd_off(void)
{
    atomic_store(&s_cmd, 2u << 16);
}

unsigned rx_pass_cmd_poll(uint8_t *port, uint8_t *bus)
{
    const unsigned c = atomic_exchange(&s_cmd, 0u);

    if (port != NULL) {
        *port = (uint8_t)(c & 0xFFu);
    }
    if (bus != NULL) {
        *bus = (uint8_t)((c >> 8) & 0xFFu);
    }
    return (c >> 16) & 3u;
}

/** @brief A screen lists the driven outputs. */
static atomic_bool s_ends;

void rx_pass_ends_post(bool on)
{
    atomic_store(&s_ends, on);
}

bool rx_pass_ends_poll(void)
{
    return atomic_load(&s_ends);
}

void rx_pass_map_post(const uint16_t *map)
{
    if (map == NULL) {
        return;
    }
    for (unsigned k = 0u; k < LINK_RP_CHANNELS; ++k) {
        atomic_store(&s_map[k], map[k]);
    }
}

void rx_pass_map_set(unsigned k, uint16_t entry)
{
    if (k < LINK_RP_CHANNELS) {
        atomic_store(&s_map[k], entry);
    }
}

void rx_pass_map_of_post(uint32_t number)
{
    atomic_store(&s_map_of, number);
}

void rx_pass_map_poll(uint16_t *map)
{
    if (map == NULL) {
        return;
    }
    for (unsigned k = 0u; k < LINK_RP_CHANNELS; ++k) {
        map[k] = atomic_load(&s_map[k]);
    }
}
