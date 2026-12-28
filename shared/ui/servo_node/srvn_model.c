/**
 * @file
 * @brief What the SERVO NODE screen reads from the node's view
 *        (srvn_model.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "srvn_model.h"
#include "srvn_model_test.h"

#include <stdio.h>
#include <string.h>

#include "link_pages_power.h"
#include "link_pw_names.h"
/* ui_text.h before ui_theme.h: ui_text.def ends by undefining UI_TEXT. */
#include "ui_text.h"
#include "ui_theme.h"

bool srvn_up(const srv_view_t *v)
{
    return v != NULL && v->link == (uint8_t)SRV_LINK_UP && v->fresh;
}

bool srvn_takes_off(const srv_view_t *v)
{
    return v != NULL && (srvn_up(v) || v->link == (uint8_t)SRV_LINK_QUIET);
}

bool srvn_stopped_there(const srv_view_t *v)
{
    return srvn_up(v) && v->f.panel == RCNODE_SRV_STOPPED
           && (v->f.flags & RCNODE_SF_KA_STOP) == 0u;
}

bool srvn_port_live(const srv_view_t *v, unsigned k)
{
    if (!srvn_up(v) || k >= 16u) {
        return false;
    }
    const uint16_t bit = (uint16_t)(1u << k);
    return (v->f.port_on & bit) != 0u && (v->f.tripped & bit) == 0u
           && (srvn_rail(v) == SRVN_RAIL_ON
               || (v->f.flags & RCNODE_SF_RAIL) != 0u);
}

const char *srvn_port_tag(const srv_view_t *v, unsigned k, gfx_color_t *ink)
{
    gfx_color_t unused;
    if (ink == NULL) {
        ink = &unused;
    }
    *ink = UI_TEXT_DIM;
    if (!srvn_up(v) || k >= 16u) {
        return "--";
    }
    const uint16_t bit = (uint16_t)(1u << k);
    if ((v->f.tripped & bit) != 0u) {
        *ink = UI_DANGER;
        static char crit[32];
        const int32_t tenths = (srvn_crit_ma(v, k) + 50) / 100;
        snprintf(crit, sizeof(crit), "%s %ld.%ldA", TR(SVN_PORT_CRIT),
                 (long)(tenths / 10), (long)(tenths % 10));
        return crit;
    }
    if ((v->f.port_on & bit) != 0u) {
        /* On with the rail on, it is red, as its OFF button; without the
         * rail the switch is closed and nothing is on it: amber, as the
         * band's NODE PORT ON. */
        *ink = srvn_port_live(v, k) ? UI_DANGER : UI_WARN;
        return TR(SVN_PORT_ON);
    }
    if ((v->f.fitted & bit) == 0u) {
        return TR(SVN_PORT_NOSW);
    }
    *ink = UI_WARN;
    if (v->pw_fresh && (v->pw.bec & bit) != 0u) {
        return "BEC";
    }
    return TR(SVN_PORT_OFF);
}

bool srvn_win(const srv_view_t *v)
{
    return srvn_up(v) && v->win_fresh && v->w.have_win;
}

bool srvn_pass(const srv_view_t *v, uint32_t now_ms)
{
    return srvn_win(v) && v->w.have_pst
           && (int32_t)(now_ms - v->w.pst_ms) < (int32_t)SRVN_PASS_STALE_MS;
}

bool srvn_armed(const srv_view_t *v)
{
    return srvn_up(v) && v->f.arm != RCNODE_SRV_SAFE
           && v->f.arm != RCNODE_SRV_ARM_ASK;
}

bool srvn_asking(const srv_view_t *v)
{
    return srvn_up(v) && v->f.arm == RCNODE_SRV_ARM_ASK;
}

srvn_rail_t srvn_rail(const srv_view_t *v)
{
    if (!srvn_up(v)) {
        return SRVN_RAIL_OFF;
    }
    if (v->pw_fresh && v->pw.state != RCNODE_SPS_NONE) {
        switch (v->pw.state) {
        case LINK_PW_STATE_OFF:
            return v->f.tripped != 0u ? SRVN_RAIL_FAULT : SRVN_RAIL_OFF;
        case LINK_PW_STATE_RUN:   return SRVN_RAIL_ON;
        case LINK_PW_STATE_FAULT: return SRVN_RAIL_FAULT;
        default:                  return SRVN_RAIL_STARTING;
        }
    }
    if ((v->f.flags & RCNODE_SF_RAIL) != 0u) {
        return SRVN_RAIL_ON;
    }
    if ((v->f.flags & RCNODE_SF_RAIL_BUSY) != 0u) {
        return SRVN_RAIL_STARTING;
    }
    return v->f.tripped != 0u ? SRVN_RAIL_FAULT : SRVN_RAIL_OFF;
}

uint16_t srvn_set_mv(const srv_view_t *v)
{
    return (srvn_up(v) && v->pw_fresh) ? v->pw.set_mv : 0u;
}

uint8_t srvn_src(const srv_view_t *v, unsigned k)
{
    if (!srvn_win(v) || k >= RCNODE_SRV_CH
        || (v->w.win.flags & RCNODE_SWF_PASS) == 0u) {
        return 0xFFu;
    }
    return (uint8_t)((v->w.win.src >> (2u * k)) & 3u);
}

uint16_t srvn_powered(const srv_view_t *v)
{
    if (!srvn_up(v)) {
        return 0u;
    }
    uint16_t on = (uint16_t)(v->f.port_on & RCNODE_SPT_PORTS);
    if (srvn_rail(v) == SRVN_RAIL_ON) {
        on |= (uint16_t)(~v->f.fitted & RCNODE_SPT_PORTS);
    }
    return on;
}

uint16_t srvn_live(const srv_view_t *v)
{
    if (!srvn_armed(v)) {
        return 0u;
    }
    /* The IOmcu drives a channel's pulse by its source and ARM, not by the
     * rail or the port's switch: a port fed by its own BEC is live too, and
     * without the rail packet a BEC is not known, so every port counts. */
    const uint16_t ext = v->pw_fresh ? v->pw.bec : (uint16_t)RCNODE_SPT_PORTS;
    const uint16_t on = (uint16_t)(srvn_powered(v) | ext);
    uint16_t live = 0u;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if ((on & (1u << k)) != 0u && srvn_src(v, k) != RCNODE_SSRC_OFF) {
            live |= (uint16_t)(1u << k);
        }
    }
    return live;
}

uint16_t srvn_active_off(const srv_view_t *v)
{
    if (!srvn_win(v)) {
        return 0u;
    }
    const uint16_t bec = v->pw_fresh ? v->pw.bec : 0u;
    return (uint16_t)(v->w.win.active & v->f.fitted & ~bec & ~v->f.port_on
                      & RCNODE_SPT_PORTS);
}

/**
 * @brief The reasons every control shares: a node, its state, the stream.
 * @param v The view.  @return SRVN_WHY_OK or the first reason.
 */
static srvn_why_t node_why(const srv_view_t *v)
{
    if (v == NULL || v->link == (uint8_t)SRV_LINK_OFF
        || v->link == (uint8_t)SRV_LINK_NONE) {
        return SRVN_WHY_NO_NODE;
    }
    if (!srvn_up(v)) {
        return SRVN_WHY_NO_STATE;
    }
    if (v->stopped) {
        return SRVN_WHY_STOPPED;
    }
    return SRVN_WHY_OK;
}

/**
 * @brief node_why(), and before a stop an OFF of the node that is late: it
 *        outlasts the STOP's reset.  Not for a source: its list has OFF.
 * @param v The view.  @return SRVN_WHY_OK or the first reason.
 */
static srvn_why_t drive_why(const srv_view_t *v)
{
    const srvn_why_t why = node_why(v);
    return (why == SRVN_WHY_OK || why == SRVN_WHY_STOPPED) && v->off_late != 0u
               ? SRVN_WHY_OFF_LATE : why;
}

srvn_why_t srvn_off_why(const srv_view_t *v)
{
    if (srvn_takes_off(v)) {
        return SRVN_WHY_OK;
    }
    const srvn_why_t why = node_why(v);
    if (why != SRVN_WHY_NO_STATE) {
        return why;
    }
    switch (v->link) {
    case SRV_LINK_WAITING:
    case SRV_LINK_WRONG:
    case SRV_LINK_BOARD:
    case SRV_LINK_UP:
        return why;
    default:
        return SRVN_WHY_NO_LINK;
    }
}

srvn_why_t srvn_on_why(const srv_view_t *v)
{
    const srvn_why_t why = drive_why(v);
    if (why != SRVN_WHY_OK) {
        return why;
    }
    return (v->f.flags & RCNODE_SF_ACCEPTED) != 0u ? SRVN_WHY_OK
                                                   : SRVN_WHY_ARM_FIRST;
}

srvn_why_t srvn_port_why(const srv_view_t *v, unsigned k)
{
    const srvn_why_t why = srvn_on_why(v);
    if (why != SRVN_WHY_OK || k >= RCNODE_SRV_CH) {
        return why;
    }
    if ((v->f.fitted & (1u << k)) == 0u) {
        return SRVN_WHY_NO_SWITCH;
    }
    if (v->pw_fresh && (v->pw.bec & (1u << k)) != 0u) {
        return SRVN_WHY_BEC;
    }
    return SRVN_WHY_OK;
}

srvn_why_t srvn_src_why(const srv_view_t *v)
{
    const srvn_why_t why = node_why(v);
    if (why != SRVN_WHY_OK) {
        return why;
    }
    if (v->win_st != (uint8_t)SRV_WINS_ON) {
        return SRVN_WHY_NO_STREAM;
    }
    return srvn_armed(v) ? SRVN_WHY_ARMED : SRVN_WHY_OK;
}

srvn_why_t srvn_src_on_why(const srv_view_t *v, uint16_t mask)
{
    const srvn_why_t why = srvn_src_why(v);
    return why == SRVN_WHY_OK && (v->src_late & mask) != 0u ? SRVN_WHY_OFF_LATE
                                                            : why;
}

srvn_why_t srvn_arm_why(const srv_view_t *v)
{
    return drive_why(v);
}

const char *srvn_why_text(srvn_why_t why, unsigned k, const srv_view_t *v,
                          char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    buf[0] = '\0';
    char volts[12] = "";
    switch (why) {
    case SRVN_WHY_NO_NODE:   snprintf(buf, n, "%s", TR(SVN_NO_NODE)); break;
    case SRVN_WHY_NO_STATE:  snprintf(buf, n, "%s", TR(SNODE_LOCK_NO_STATE)); break;
    case SRVN_WHY_NO_LINK:   snprintf(buf, n, "%s", TR(SNODE_LOCK_NO_LINK)); break;
    case SRVN_WHY_NO_STREAM: snprintf(buf, n, "%s", TR(SVN_NO_STREAM)); break;
    case SRVN_WHY_STOPPED:   snprintf(buf, n, "%s", TR(SNODE_LOCK_STOPPED)); break;
    case SRVN_WHY_OFF_LATE:  snprintf(buf, n, "%s", TR(SNODE_LOCK_OFF_LATE)); break;
    case SRVN_WHY_ARM_FIRST: snprintf(buf, n, "%s", TR(SVN_ARM_FIRST)); break;
    case SRVN_WHY_ARMED:     snprintf(buf, n, "%s", TR(SVN_SAFE_ONLY)); break;
    case SRVN_WHY_NO_SWITCH:
        snprintf(buf, n, TR(SVN_NO_SWITCH_ON), k + 1u);
        break;
    case SRVN_WHY_BEC:
        /* The BEC check reads 0.5V or more on a port that is off; the
         * window's mean is the voltage the port shows. */
        if (srvn_win(v) && k < RCNODE_SRV_CH
            && (v->w.win.have_v & (1u << k)) != 0u) {
            (void)srvn_fmt_v(v->w.win.ch[k].mean_mv, volts, sizeof(volts));
        }
        snprintf(buf, n, TR(SVN_BEC_ON), volts[0] != '\0' ? volts : "BEC",
                 k + 1u);
        break;
    case SRVN_WHY_NO_SET:    snprintf(buf, n, "%s", TR(SVN_NO_SET)); break;
    case SRVN_WHY_RANGE:     snprintf(buf, n, "%s", TR(SVN_SET_RANGE)); break;
    case SRVN_WHY_NONE_ACTIVE: snprintf(buf, n, "%s", TR(SVN_NONE_ACTIVE)); break;
    case SRVN_WHY_USER_LOGS: snprintf(buf, n, "%s", TR(SVN_LOG_USER_OFF)); break;
    case SRVN_WHY_NO_LOG:    snprintf(buf, n, "%s", TR(SVN_LOG_NONE_YET)); break;
    case SRVN_WHY_TEST:      snprintf(buf, n, "%s", TR(SNT_LOG_TEST)); break;
    case SRVN_WHY_OK:
    default:
        break;
    }
    return buf;
}

/** @brief Bytes of a reason's words: 58 cells of the table, every one of
 *         them 2 bytes at most, and the end. */
#define SRVN_REASON_MAX (2u * 58u + 1u)

/**
 * @brief A node's reason (RCNODE_SOY_* and RCNODE_SPY_*'s first four
 *        share their values) in words.
 * @param why The reason.  @return The words.
 */
static const char *soy_text(uint8_t why)
{
    switch (why) {
    case RCNODE_SOY_NO_PANEL: return TR(SVN_R_NO_PANEL);
    case RCNODE_SOY_STOP:     return TR(SVN_R_STOP);
    case RCNODE_SOY_NO_IOMCU: return TR(SVN_R_NO_IOMCU);
    case RCNODE_SOY_OFF_OWED: return TR(SVN_R_OFF_OWED);
    case RCNODE_SOY_ARMED:    return TR(SVN_SAFE_ONLY);
    case RCNODE_SOY_HOLD:     return TR(SVN_R_HOLD);
    case RCNODE_SOY_NO_RAIL:  return TR(SVN_R_NO_RAIL);
    case RCNODE_SOY_NO_PASS:  return TR(SVN_R_NO_PASS);
    case RCNODE_SOY_NO_BENCH: return TR(SVN_R_NO_BENCH);
    case RCNODE_SOY_STALE:    return TR(SVN_R_STALE);
    case RCNODE_SOY_NOT_ARMED: return TR(SVN_R_NOT_ARMED);
    case RCNODE_SOY_NOT_THROTTLE: return TR(SVN_R_NOT_THR);
    case RCNODE_SOY_THR_AGED:
    case RCNODE_SOY_THR_FIRST: return TR(SVN_R_THR_0);
    case RCNODE_SOY_GRANT:    return TR(SVN_R_GRANT);
    case RCNODE_SOY_NO_CRIT:  return TR(SVN_R_NO_CRIT);
    default: {
        static char other[SRVN_REASON_MAX];
        snprintf(other, sizeof(other), TR(SVN_R_OTHER), (unsigned)why);
        return other;
    }
    }
}

/**
 * @brief An operation's name.  @param op RCNODE_OP_SRV_*.
 * @return The name, static text.
 */
static const char *op_name(uint8_t op)
{
    switch (op) {
    case RCNODE_OP_SRV_SETMV:  return TR(SVN_OP_SETMV);
    case RCNODE_OP_SRV_SOURCE: return TR(SVN_OP_SOURCE);
    case RCNODE_OP_SRV_PEAKS:  return TR(SVN_OP_PEAKS);
    case RCNODE_OP_SRV_CMD:    return TR(SVN_OP_CMD);
    case RCNODE_OP_SRV_THR:    return TR(SVN_OP_THR);
    case RCNODE_OP_SRV_TRIP:   return TR(SVN_OP_TRIP);
    default:                   return "?";
    }
}

/**
 * @brief The end of a write that the node or the IOmcu refused, joined.
 * @param what The operation.  @param why The reason's words.
 * @param buf The text.  @param n Its size.  @return The length, 0 on none.
 */
static size_t refused(const char *what, const char *why, char *buf, size_t n)
{
    const int len = snprintf(buf, n, TR(SVN_REFUSED), what, why);
    return len > 0 ? ((size_t)len < n ? (size_t)len : n - 1u) : 0u;
}

size_t srvn_op_text(const rcnode_srv_win_t *w, char *buf, size_t n)
{
    if (w == NULL || buf == NULL || n == 0u) {
        return 0u;
    }
    buf[0] = '\0';
    char why[SRVN_REASON_MAX];
    switch (w->op_res) {
    case RCNODE_SOR_REFUSED:
        return refused(op_name(w->op), soy_text(w->op_why), buf, n);
    case RCNODE_SOR_NACK:
        snprintf(why, sizeof(why), TR(SVN_R_NACK), (unsigned)w->op_why);
        return refused(op_name(w->op), why, buf, n);
    case RCNODE_SOR_NO_ANSWER:
        return refused(op_name(w->op), TR(SVN_R_NO_ANSWER), buf, n);
    default:
        return 0u;
    }
}

/**
 * @brief A RCNODE_SPY_* in words.  @param why It.  @return The words.
 */
static const char *spy_text(uint8_t why)
{
    switch (why) {
    case RCNODE_SPY_NO_SUPPLY:     return TR(SVN_R_NO_SUPPLY);
    case RCNODE_SPY_SUPPLY_UNSET:  return TR(SVN_R_SUPPLY_UNSET);
    case RCNODE_SPY_ON_BUSY:       return TR(SVN_R_ON_BUSY);
    case RCNODE_SPY_GRANT:         return TR(SVN_R_GRANT);
    default:                       return soy_text(why);
    }
}

size_t srvn_pw_text(const rcnode_srv_pw_t *p, char *buf, size_t n)
{
    if (p == NULL || buf == NULL || n == 0u) {
        return 0u;
    }
    buf[0] = '\0';
    char what[24], why[SRVN_REASON_MAX];
    const uint16_t t = (uint16_t)(p->what & (RCNODE_SPT_RAIL | RCNODE_SPT_PORTS));
    if ((t & RCNODE_SPT_RAIL) != 0u) {
        snprintf(what, sizeof(what), "%s", TR(SVN_OP_RAIL));
    } else {
        unsigned k = 0u;
        while (k < RCNODE_SRV_CH && (t & (1u << k)) == 0u) {
            ++k;
        }
        snprintf(what, sizeof(what), TR(SVN_OP_PORT), k + 1u);
    }
    switch (p->result) {
    case RCNODE_SPW_REFUSED:
        return refused(what, spy_text(p->why), buf, n);
    case RCNODE_SPW_NACK:
        snprintf(why, sizeof(why), TR(SVN_R_NACK), (unsigned)p->nack);
        return refused(what, why, buf, n);
    case RCNODE_SPW_NO_ANSWER:
        return refused(what, TR(SVN_R_NO_ANSWER), buf, n);
    case RCNODE_SPW_TIMEOUT:
        return refused(what, TR(SVN_R_TIMEOUT), buf, n);
    case RCNODE_SPW_SUPPLY_OFF:
        return refused(what, TR(SVN_R_SUPPLY_OFF), buf, n);
    case RCNODE_SPW_PORTS_OFF:
    case RCNODE_SPW_ALL_OFF: {
        const int len = snprintf(buf, n,
                                 p->result == RCNODE_SPW_PORTS_OFF
                                     ? TR(SVN_OFF_PORTS) : TR(SVN_OFF_ALL),
                                 what);
        return len > 0 ? ((size_t)len < n ? (size_t)len : n - 1u) : 0u;
    }
    default:
        return 0u;
    }
}

/**
 * @brief The lowest set bit of a ports' mask.
 * @param bits The mask.  @return 0 to 8; -1 for none.
 */
static int lowest(uint16_t bits)
{
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if ((bits & (1u << k)) != 0u) {
            return (int)k;
        }
    }
    return -1;
}

size_t srvn_fault_text(const srv_view_t *v, char *buf, size_t n)
{
    if (buf == NULL || n < 32u) {
        return 0u;
    }
    buf[0] = '\0';
    if (!srvn_up(v)) {
        return 0u;
    }
    if (v->pw_fresh && v->pw.state != RCNODE_SPS_NONE
        && v->pw.reason != LINK_PW_REASON_NONE) {
        int k = -1;
        if (v->pw.reason == LINK_PW_REASON_CRIT) {
            k = lowest((uint16_t)(v->f.tripped & RCNODE_SPT_PORTS));
        } else if (v->pw.reason == LINK_PW_REASON_PORT_MISSING
                   && (v->pw.check & LINK_PW_CK_CHECKED) != 0u) {
            k = lowest((uint16_t)(v->pw.want & ~v->pw.check & RCNODE_SPT_PORTS));
        }
        const int len = k >= 0
            ? snprintf(buf, n, "%s S%d", link_pw_reason_name(v->pw.reason), k + 1)
            : snprintf(buf, n, "%s", link_pw_reason_name(v->pw.reason));
        return len > 0 && (size_t)len < n ? (size_t)len : 0u;
    }
    return link_pw_trip_text(v->f.tripped, buf, n);
}

const char *srvn_ranges(uint16_t mask, char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    buf[0] = '\0';
    size_t at = 0u;
    unsigned k = 0u;
    while (k < RCNODE_SRV_CH) {
        if ((mask & (1u << k)) == 0u) {
            ++k;
            continue;
        }
        unsigned end = k;
        while (end + 1u < RCNODE_SRV_CH && (mask & (1u << (end + 1u))) != 0u) {
            ++end;
        }
        const int len = end > k
            ? snprintf(buf + at, n - at, "%sS%u-S%u", at > 0u ? "," : "",
                       k + 1u, end + 1u)
            : snprintf(buf + at, n - at, "%sS%u", at > 0u ? "," : "", k + 1u);
        if (len < 0 || (size_t)len >= n - at) {
            break;
        }
        at += (size_t)len;
        k = end + 1u;
    }
    return buf;
}

const char *srvn_live_text(const srv_view_t *v, char *buf, size_t n,
                           gfx_color_t *ink)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    char chans[40], volts[12];
    const uint16_t live = srvn_live(v);
    if (live != 0u) {
        unsigned pass = 0u, bench = 0u;
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            const uint8_t s = srvn_src(v, k);
            pass += ((live & (1u << k)) != 0u && s == RCNODE_SSRC_PASS) ? 1u : 0u;
            bench += ((live & (1u << k)) != 0u && s == RCNODE_SSRC_BENCH) ? 1u : 0u;
        }
        snprintf(buf, n, TR(SVN_LIVE), srvn_ranges(live, chans, sizeof(chans)),
                 pass, bench);
        if (ink != NULL) {
            *ink = UI_DANGER;
        }
        return buf;
    }
    const srvn_rail_t r = srvn_rail(v);
    if (r == SRVN_RAIL_ON || r == SRVN_RAIL_STARTING) {
        (void)srvn_fmt_v(v->f.rail_mv, volts, sizeof(volts));
        const uint16_t on = (uint16_t)(v->f.port_on & RCNODE_SPT_PORTS);
        if (on != 0u) {
            snprintf(buf, n, TR(SVN_LIVE_RAIL), volts,
                     srvn_ranges(on, chans, sizeof(chans)));
        } else {
            snprintf(buf, n, TR(SVN_LIVE_RAIL_NONE), volts);
        }
        if (ink != NULL) {
            *ink = r == SRVN_RAIL_ON ? UI_DANGER : UI_WARN;
        }
        return buf;
    }
    const bool port = srvn_up(v) && (v->f.port_on & RCNODE_SPT_PORTS) != 0u;
    snprintf(buf, n, "%s", port ? TR(SVN_LIVE_PORT) : TR(SVN_LIVE_NONE));
    if (ink != NULL) {
        *ink = port ? UI_WARN : UI_TEXT_DIM;
    }
    return buf;
}

const char *srvn_fmt_v(uint32_t mv, char *buf, size_t n)
{
    if (buf != NULL && n > 0u) {
        const uint32_t cv = (mv + 5u) / 10u;
        snprintf(buf, n, "%lu.%02luV", (unsigned long)(cv / 100u),
                 (unsigned long)(cv % 100u));
    }
    return buf != NULL ? buf : "";
}

const char *srvn_fmt_a(int32_t ma, char *buf, size_t n)
{
    if (buf != NULL && n > 0u) {
        const bool neg = ma < 0;
        const uint32_t a = neg ? (uint32_t)(-(int64_t)ma) : (uint32_t)ma;
        const uint32_t ca = (a + 5u) / 10u;
        snprintf(buf, n, "%s%lu.%02luA", neg && ca != 0u ? "-" : "",
                 (unsigned long)(ca / 100u), (unsigned long)(ca % 100u));
    }
    return buf != NULL ? buf : "";
}

int32_t srvn_crit_ma(const srv_view_t *v, unsigned k)
{
    if (v == NULL || !v->lim_fresh || (v->lim.flags & RCNODE_SLM_LIMITS) == 0u
        || k >= RCNODE_SRV_CH || v->lim.limit_ma[k] == 0u) {
        return SRVN_CRIT_MA;
    }
    return (int32_t)v->lim.limit_ma[k];
}

bool srvn_crit_same(const srv_view_t *v)
{
    for (unsigned k = 1; k < RCNODE_SRV_CH; ++k) {
        if (srvn_crit_ma(v, k) != srvn_crit_ma(v, 0u)) {
            return false;
        }
    }
    return true;
}

const char *srvn_state_name(uint8_t state)
{
    static const char *const k_names[] = {
        "OFF", "ACK", "RAMP", "F7", "F8", "F9A", "F9B", "PORTS", "RUN",
        "HOLD", "FAULT",
    };
    return state < sizeof(k_names) / sizeof(k_names[0]) ? k_names[state] : "--";
}
