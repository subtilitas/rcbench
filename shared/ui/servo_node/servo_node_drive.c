/**
 * @file
 * @brief A servo node port's readiness and readings for the SERVO screen's
 *        functions; see servo_node_drive.h.
 *
 * State: the snapshot last handed in, whether it was current then, and
 * the SOURCE BENCH asks owed.  The UI task's alone.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_node_drive.h"
#include "servo_node_drive_test.h"

#include <stdio.h>
#include <string.h>

#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "out_bind.h"
#include "prog_port.h"
#include "rcnode.h"
#include "servo_node_target.h"
#include "servo_node_link.h"
#include "srv_win.h"
#include "srvn_screen.h"
#include "ui_text.h"

static rio_snap_t s_snap;       /**< the snapshot last handed in */
static bool       s_snap_ok;    /**< it was current then */
static uint16_t   s_source_due; /**< SOURCE BENCH owed: bit k-1 port k */

void servo_node_drive_set_snap(const rio_snap_t *snap, uint32_t now_ms)
{
    if (snap == NULL) {
        memset(&s_snap, 0, sizeof(s_snap));
        s_snap_ok = false;
        return;
    }
    s_snap = *snap;
    s_snap_ok = rio_snap_fresh(snap, now_ms) && snap->have_out
                && snap->have_cfg;
}

/**
 * @brief The node's view as the frame task hands it over each frame
 *        (srvn_screen_view(): the whole view, the stream's included),
 *        while its stream's last packet is current (win_fresh: younger
 *        than SRV_WIN_STALE_MS).
 * @return The view; NULL without one.
 */
static const srv_view_t *view_streaming(void)
{
    const srv_view_t *v = srvn_screen_view();
    if (!v->fresh || v->win_st != (uint8_t)SRV_WINS_ON || !v->win_fresh
        || !v->w.have_win) {
        return NULL;
    }
    return v;
}

/** @brief A run's channel, as START found it. */
static snd_chan_t s_held;
/** @brief The port a run holds, 1 to 9; 0 none. */
static unsigned   s_held_k;

void servo_node_drive_hold(unsigned k, const snd_chan_t *c)
{
    s_held_k = (c != NULL && k >= 1u && k <= PORT_REF_NODE_PORTS) ? k : 0u;
    if (s_held_k != 0u) {
        s_held = *c;
    }
}

unsigned servo_node_drive_held(void)
{
    return s_held_k;
}

/**
 * @brief The channel a run holds the port with: it stands as START found
 *        it, through snapshots a programmer session lets expire.
 * @param k   The port.
 * @param out Cleared, then receives it; NULL is allowed.
 * @return true while a run holds @p k.
 */
static bool held_chan(unsigned k, snd_chan_t *out)
{
    const bool held = k != 0u && k == s_held_k;
    if (out != NULL) {
        memset(out, 0, sizeof(*out));
        if (held) {
            *out = s_held;
        }
    }
    return held;
}

const rio_snap_t *servo_node_drive_snap(void)
{
    return s_snap_ok ? &s_snap : NULL;
}

snd_why_t servo_node_drive_chan(unsigned k, snd_chan_t *out)
{
    if (held_chan(k, out)) {
        return SND_OK;
    }
    if (!s_snap_ok) {
        return SND_NOT_READ;
    }
    /* Board 4's GPIO: a node target is offered on board 4 alone
     * (servo_node_target.h). */
    const uint8_t gpio = port_ref_node_gpio((uint8_t)OUTBIND_BOARD_RSN9, k);
    if (gpio == PORT_REF_NO_GPIO) {
        return SND_NO_SLOT;
    }
    for (unsigned i = 0; i < LINK_OUT_SLOTS_ALL; ++i) {
        const uint16_t *r = &s_snap.out[(size_t)i * LINK_OS_STRIDE];
        const uint8_t ch = LINK_OS_FIRST(r[LINK_OS_RANGE]);
        if (r[LINK_OS_DRIVER] != (uint16_t)LINK_DRIVER_PWM
            || r[LINK_OS_PIN] != gpio || ch >= LINK_OUT_CHANNELS_ALL
            || LINK_OS_CHANNELS(r[LINK_OS_RANGE]) == 0u) {
            continue;
        }
        const uint16_t *cc = &s_snap.cfg[(size_t)ch * LINK_CC_STRIDE];
        if (out != NULL) {
            out->slot = (uint8_t)i;
            out->ch = ch;
            out->role = (uint8_t)cc[LINK_CC_ROLE];
            out->min_us = cc[LINK_CC_MIN_US];
            out->max_us = cc[LINK_CC_MAX_US];
            out->rate_hz = r[LINK_OS_RATE_HZ];
            out->slew = cc[LINK_CC_SLEW];
        }
        return cc[LINK_CC_ROLE] == LINK_CC_ROLE_SURFACE ? SND_OK
                                                        : SND_THROTTLE;
    }
    return rio_snap_pport(&s_snap, gpio) != RIO_NO_PPORT ? SND_PROG
                                                         : SND_NO_SLOT;
}

/**
 * @brief Why a run has no programming port on @p gpio: what holds it.
 * @param gpio S<k>'s.
 * @return SND_THROTTLE, SND_SLOT or SND_NO_PROG.
 */
static snd_why_t slot_holds(uint8_t gpio)
{
    for (unsigned i = 0; i < LINK_OUT_SLOTS_ALL; ++i) {
        const uint16_t *r = &s_snap.out[(size_t)i * LINK_OS_STRIDE];
        const uint8_t ch = LINK_OS_FIRST(r[LINK_OS_RANGE]);
        if (r[LINK_OS_DRIVER] == (uint16_t)LINK_DRIVER_NONE
            || r[LINK_OS_PIN] != gpio) {
            continue;
        }
        return ch < LINK_OUT_CHANNELS_ALL
                       && s_snap.cfg[(size_t)ch * LINK_CC_STRIDE + LINK_CC_ROLE]
                              == LINK_CC_ROLE_THROTTLE
                   ? SND_THROTTLE : SND_SLOT;
    }
    return SND_NO_PROG;
}

snd_why_t servo_node_drive_run_chan(unsigned k, snd_chan_t *out)
{
    if (held_chan(k, out)) {
        return SND_OK;
    }
    if (!s_snap_ok || !s_snap.have_prog) {
        return SND_NOT_READ;
    }
    const uint8_t gpio = port_ref_node_gpio((uint8_t)OUTBIND_BOARD_RSN9, k);
    if (gpio == PORT_REF_NO_GPIO) {
        return SND_NO_PROG;
    }
    const uint8_t port = rio_snap_pport(&s_snap, gpio);
    if (port == RIO_NO_PPORT) {
        return slot_holds(gpio);
    }
    const uint16_t fn = s_snap.prog[LINK_PG_FUNC(port)];
    if (fn != (uint16_t)LINK_PG_FN_SERVO_PWM) {
        return LINK_PG_FN_IS_DSHOT(fn) ? SND_THROTTLE : SND_PROG_NONE;
    }
    if (out != NULL) {
        out->pport = (uint8_t)(port + 1u);
        out->role = (uint8_t)LINK_CC_ROLE_SURFACE;
        out->min_us = s_snap.prog[LINK_PG_REG(port, LINK_PG_MIN_US)];
        out->max_us = s_snap.prog[LINK_PG_REG(port, LINK_PG_MAX_US)];
        out->rate_hz = (uint16_t)PROG_PORT_RATE_HZ;
    }
    return SND_OK;
}

bool servo_node_drive_not_bench(unsigned k)
{
    const srv_view_t *v = view_streaming();
    return v != NULL && k >= 1u && k <= PORT_REF_NODE_PORTS
           && (v->w.win.flags & RCNODE_SWF_PASS) != 0u
           && rcnode_srv_src(v->w.win.src, k - 1u) != RCNODE_SSRC_BENCH;
}

/**
 * @brief The checks in their order, the port's channel as @p ch finds it.
 * @param k  1 to 9.
 * @param ch servo_node_drive_chan()'s or servo_node_drive_run_chan()'s.
 * @return SND_OK or the reason.
 */
static snd_why_t check_with(unsigned k, snd_why_t ch)
{
    const srv_view_t *v = view_streaming();
    if (v == NULL) {
        return SND_NO_STREAM;
    }
    if (ch != SND_OK) {
        return ch;
    }
    if (servo_node_drive_not_bench(k)) {
        return SND_SOURCE;
    }
    if ((v->f.flags & RCNODE_SF_RAIL) == 0u) {
        return SND_RAIL_OFF;
    }
    const uint16_t bit = (uint16_t)(1u << (k - 1u));
    if ((v->f.fitted & bit) != 0u && (v->f.port_on & bit) == 0u) {
        return SND_PORT_OFF;
    }
    return SND_OK;
}

snd_why_t servo_node_drive_check(unsigned k)
{
    return k < 1u || k > PORT_REF_NODE_PORTS
               ? SND_NO_SLOT : check_with(k, servo_node_drive_chan(k, NULL));
}

snd_why_t servo_node_drive_run_check(unsigned k)
{
    return k < 1u || k > PORT_REF_NODE_PORTS
               ? SND_NO_PROG
               : check_with(k, servo_node_drive_run_chan(k, NULL));
}

/**
 * @brief The band's line for @p why.
 * @param why The reason.  @param k The port.
 * @param buf Receives the line.  @param n Its size.
 * @return @p buf; NULL for SND_OK.
 */
static const char *line_of(snd_why_t why, unsigned k, char *buf, size_t n)
{
    if (why == SND_OK || buf == NULL || n == 0u) {
        return why == SND_OK ? NULL : "";
    }
    port_ref_t r;
    char name[32] = "";
    if (port_ref_node(k, &r)) {
        (void)port_ref_compact(&r, name, sizeof(name));
    }
    /* Each format a literal lookup, so tools/check_formats.py holds it to
     * this call. */
    switch (why) {
    case SND_NO_STREAM: snprintf(buf, n, TR(SND_NO_STREAM), name); break;
    case SND_NOT_READ:  snprintf(buf, n, TR(SND_NOT_READ), name); break;
    case SND_NO_SLOT:   snprintf(buf, n, TR(SND_NO_SLOT), name); break;
    case SND_THROTTLE:  snprintf(buf, n, TR(SND_THROTTLE), name); break;
    case SND_SOURCE:    snprintf(buf, n, TR(SND_SOURCE), name); break;
    case SND_RAIL_OFF:  snprintf(buf, n, TR(SND_RAIL_OFF), name); break;
    case SND_PROG:      snprintf(buf, n, TR(SND_PROG), name); break;
    case SND_NO_PROG:   snprintf(buf, n, TR(SND_NO_PROG), name); break;
    case SND_SLOT:      snprintf(buf, n, TR(SND_SLOT), name); break;
    case SND_PROG_NONE: snprintf(buf, n, TR(SND_PROG_NONE), name); break;
    case SND_PORT_OFF:
    default:            snprintf(buf, n, TR(SND_PORT_OFF), name); break;
    }
    return buf;
}

const char *servo_node_drive_refusal(unsigned k, char *buf, size_t n)
{
    return line_of(servo_node_drive_check(k), k, buf, n);
}

const char *servo_node_drive_run_refusal(unsigned k, char *buf, size_t n)
{
    return line_of(servo_node_drive_run_check(k), k, buf, n);
}

const char *servo_node_drive_tag(snd_why_t why)
{
    switch (why) {
    case SND_NO_STREAM: return TR(SND_ROW_NO_STREAM);
    case SND_NOT_READ:  return TR(SND_ROW_NOT_READ);
    case SND_NO_SLOT:   return TR(SND_ROW_NO_SLOT);
    case SND_THROTTLE:  return TR(SND_ROW_THROTTLE);
    case SND_SOURCE:    return TR(SND_ROW_SOURCE);
    case SND_PROG:      return TR(SND_ROW_PROG);
    case SND_NO_PROG:   return TR(SND_ROW_NO_PROG);
    case SND_SLOT:      return TR(SND_ROW_SLOT);
    case SND_PROG_NONE: return TR(SND_ROW_PROG_NONE);
    default:            return NULL;
    }
}

bool servo_node_drive_reading(unsigned k, snd_reading_t *out)
{
    if (out == NULL) {
        return false;
    }
    memset(out, 0, sizeof(*out));
    const srv_view_t *v = view_streaming();
    if (v == NULL || k < 1u || k > RCNODE_SRV_CH) {
        return false;
    }
    const rcnode_srv_win_t *w = &v->w.win;
    const rcnode_srv_ch_t *c = &w->ch[k - 1u];
    const uint16_t bit = (uint16_t)(1u << (k - 1u));
    out->fresh = true;
    out->i_ok = (w->have_i & bit) != 0u;
    out->v_ok = (w->have_v & bit) != 0u;
    out->ma = out->i_ok ? c->mean_ma : 0;
    out->mv = out->v_ok ? c->mean_mv : 0u;
    out->out_us = c->out_us;
    return true;
}

uint32_t servo_node_drive_wins(void)
{
    const srv_view_t *v = view_streaming();
    return v != NULL ? v->w.wins : 0u;
}

uint16_t servo_node_drive_period_ms(void)
{
    const srv_view_t *v = view_streaming();
    if (v == NULL) {
        return 0u;
    }
    return (uint16_t)((v->win_steps == 2u ? 2u : 1u) * RCNODE_SRV_WIN_MS);
}

const char *servo_node_drive_sweep_refusal(uint16_t mhz)
{
    return snl_sweep_too_fast(mhz) ? TR(SND_SWEEP_FAST) : NULL;
}

const char *servo_node_drive_sync_refusal(const port_ref_t *a,
                                          const port_ref_t *b)
{
    if (a == NULL || b == NULL || a->iomcu != b->iomcu) {
        return TR(SND_SYNC_BOARDS);
    }
    return NULL;
}

bool servo_node_drive_source(unsigned k)
{
    if (servo_node_drive_check(k) != SND_SOURCE
        && servo_node_drive_run_check(k) != SND_SOURCE) {
        return false;
    }
    s_source_due |= (uint16_t)(1u << (k - 1u));
    return true;
}

uint16_t servo_node_drive_take_source(void)
{
    const uint16_t m = s_source_due;
    s_source_due = 0u;
    return m;
}

bool servo_node_drive_surfaces(bool local)
{
    const unsigned k = servo_node_target();
    return k == 0u ? local
                   : servo_node_drive_chan(k, NULL) == SND_OK
                         || servo_node_drive_run_chan(k, NULL) == SND_OK;
}

bool servo_node_drive_feed_name(char *buf, size_t n)
{
    if (buf != NULL && n > 0u) {
        buf[0] = '\0';
    }
    port_ref_t r;
    if (!port_ref_node(servo_node_target(), &r)) {
        return false;
    }
    if (buf != NULL && n > 0u) {
        (void)port_ref_compact(&r, buf, n);
    }
    return true;
}
