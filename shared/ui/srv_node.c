/**
 * @file
 * @brief The servo node's controller on the panel (srv_node.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "srv_node.h"

#include <stddef.h>
#include <string.h>

_Static_assert(RCNODE_INFO_LEN <= BLEU_PARAM_MAX, "INFO is kept whole");
_Static_assert(RCNODE_STATUS_LEN <= BLEU_EVT_DATA,
               "a STATUS comes in one event");
_Static_assert(RCNODE_SRV_LEN <= BLEU_EVT_DATA, "a frame comes in one event");
_Static_assert(RCNODE_CTL_MAX <= BLEU_WRITE_MAX, "a CONTROL write is one write");
_Static_assert(SRV_BLE_OWNER < BLEU_OWNER_MAX, "the owner fits a token");

_Static_assert(offsetof(srv_node_t, core) == 0u, "the core comes first");
_Static_assert((int)SRV_LINK_WAITING == (int)RNODE_LINK_WAITING
               && (int)SRV_LINK_WRONG == (int)RNODE_LINK_INFO,
               "the core's link states are the servo node's");
_Static_assert((int)SRV_SCAN_NOT_READY == (int)RNODE_SCAN_NOT_READY,
               "the core's scan answers are the servo node's");

/** @brief The controller of a core: the core is its first member.
 *  @param r The core.  @return The controller. */
static srv_node_t *of(rnode_ctl_t *r)
{
    return (srv_node_t *)r;
}

/**
 * @brief Whether the last frame is current: this link's, within
 *        SRV_STALE_MS, while the core runs the link and INFO stands.
 * @param c      The controller.
 * @param now_ms The clock.
 * @return true when it is.
 */
static bool fresh(const srv_node_t *c, uint32_t now_ms)
{
    return rnode_on(&c->core) && c->linked && c->info_ok && c->have_frame
           && (uint32_t)(now_ms - c->frame_ms) < SRV_STALE_MS;
}

/**
 * @brief The node no longer reads: a live one counts an error, once.
 * @param c The controller.
 */
static void lose(srv_node_t *c)
{
    if (c->live) {
        ++c->errors;
    }
    c->live = false;
}

/**
 * @brief What a new link starts with, and a link's end: INFO unread, no
 *        frame, nothing in flight, LANG owed again.  A STOP owed stays
 *        owed: it goes first on the next link.  An ARM owed goes: it
 *        belonged to this link's frames.
 * @param r  The core.
 * @param up Whether the link came up or went down.
 */
static void link_reset(rnode_ctl_t *r, bool up)
{
    srv_node_t *c = of(r);
    if (!up) {
        lose(c);
    }
    c->info_read = false;
    c->info_ok = false;
    c->info_role = 0u;
    c->info_proto = 0u;
    c->info_board = 0u;
    c->have_frame = false;
    c->events = 0u;
    c->fw_known = false;
    c->wr_op = 0u;
    c->ka_any = false;
    c->arm_due = false;
    c->safe_due = false;
    c->lang_sent = false;
    c->lang_none = false;
}

/**
 * @brief INFO taken: accepted when it names the protocol, the servo role
 *        and the ES3C28P.
 * @param r      The core.
 * @param i      INFO.
 * @param match  It names RCNODE_PROTO and RCNODE_ROLE_SERVO.
 * @param now_ms The clock.
 * @return Whether INFO is accepted.
 */
static bool info(rnode_ctl_t *r, const rcnode_info_t *i, bool match,
                 uint32_t now_ms)
{
    (void)r;
    (void)now_ms;
    return match && i->board == RCNODE_BOARD_ES3C28P;
}

/**
 * @brief Another node, or none: the last frame goes, and a live one counts
 *        its loss.
 * @param r The core.
 */
static void forget(rnode_ctl_t *r)
{
    srv_node_t *c = of(r);
    lose(c);
    c->have_frame = false;
    c->arm_due = false;
}

/**
 * @brief A bind or a new address: as forget().
 * @param r    The core.
 * @param same The address is the one bound before.
 */
static void rebind(rnode_ctl_t *r, bool same)
{
    (void)same;
    forget(r);
}

/** @brief The servo role's handler. */
static const rnode_role_t k_role = {
    .role = RCNODE_ROLE_SERVO,
    .owner = SRV_BLE_OWNER,
    .scan = RNODE_SCAN_MAKER,
    .edge = link_reset,
    .info = info,
    .rebind = rebind,
    .off = forget,
};

void srv_node_init(srv_node_t *c)
{
    if (c == NULL) {
        return;
    }
    memset(c, 0, sizeof(*c));
    rnode_init(&c->core, &k_role);
}

void srv_node_config(srv_node_t *c, const srv_cfg_t *cfg, uint32_t now_ms)
{
    if (c == NULL || cfg == NULL) {
        return;
    }
    const srv_cfg_t was = c->cfg;
    c->cfg = *cfg;
    c->cfg.lang = cfg->lang == RCNODE_LANG_DE ? RCNODE_LANG_DE
                                               : RCNODE_LANG_EN;
    const rnode_cfg_t t = {
        .en = c->cfg.en, .was_en = was.en,
        .addr = c->cfg.addr, .name = c->cfg.name,
        .was_addr = was.addr, .was_name = was.name,
        .seq = &c->cfg.bind_seq,
    };
    rnode_config(&c->core, &t, now_ms);
}

void srv_node_radio(srv_node_t *c, imu_radio_t radio, uint32_t now_ms)
{
    if (c != NULL) {
        rnode_radio(&c->core, radio, now_ms);
    }
}

void srv_node_panel(srv_node_t *c, bool alive, bool stopped,
                    uint32_t stop_seq)
{
    if (c == NULL) {
        return;
    }
    c->alive = alive;
    c->stopped = stopped;
    if (c->seq_known && stop_seq != c->stop_seq) {
        c->stop_due = true;
        c->arm_due = false;     /* a stop wins over an ARM owed */
    }
    c->stop_seq = stop_seq;
    c->seq_known = true;
    if (stopped) {
        c->arm_due = false;
    }
}

void srv_node_lang(srv_node_t *c, uint8_t lang)
{
    if (c != NULL) {
        c->cfg.lang = lang == RCNODE_LANG_DE ? RCNODE_LANG_DE : RCNODE_LANG_EN;
    }
}

srv_scan_t srv_node_scan(srv_node_t *c, bool armed, uint32_t now_ms)
{
    return c != NULL ? (srv_scan_t)rnode_scan(&c->core, armed, now_ms)
                     : SRV_SCAN_NOT_READY;
}

bool srv_node_bind(srv_node_t *c, uint8_t i, uint32_t now_ms)
{
    if (c == NULL || !rnode_bind(&c->core, i, c->cfg.addr, c->cfg.name,
                                 now_ms)) {
        return false;
    }
    c->cfg.bind_seq = c->bind_seq;
    return true;
}

bool srv_node_unbind(srv_node_t *c, uint32_t now_ms)
{
    if (c == NULL || !rnode_unbind(&c->core, c->cfg.addr, c->cfg.name,
                                   now_ms)) {
        return false;
    }
    forget(&c->core);
    c->cfg.bind_seq = c->bind_seq;
    return true;
}

bool srv_node_frame_live(const rcnode_srv_t *f)
{
    if (f == NULL) {
        return false;
    }
    /* ARM ASK is SAFE: the node's card waits, nothing is armed. */
    return (f->arm != RCNODE_SRV_SAFE && f->arm != RCNODE_SRV_ARM_ASK)
           || (f->flags & (RCNODE_SF_RAIL | RCNODE_SF_RAIL_BUSY)) != 0u
           || (f->port_on & 0x01FFu) != 0u;
}

/**
 * @brief One STREAM notification: a frame or a STATUS taken once INFO was
 *        accepted.
 * @param c      The controller.
 * @param data   The bytes.
 * @param len    Their count.
 * @param now_ms The arrival.
 */
static void take_stream(srv_node_t *c, const uint8_t *data, size_t len,
                        uint32_t now_ms)
{
    if (!c->info_ok) {
        ++c->unread;
        return;
    }
    rcnode_pkt_t p;
    if (rcnode_decode(data, len, &p) != RCNODE_OK) {
        ++c->bad;
        return;
    }
    if (p.hdr.type == RCNODE_T_STATUS) {
        c->unbind_due = c->unbind_due
                        || (p.u.status.flags & RCNODE_ST_UNBIND) != 0u;
        c->fw_known = true;
        memcpy(c->fw, p.u.status.fw, sizeof(c->fw));
        return;
    }
    if (p.hdr.type != RCNODE_T_SRV) {
        ++c->bad;
        return;
    }
    if (c->have_frame) {
        c->lost += rcnode_seq_lost(c->frame.hdr.seq, p.u.srv.hdr.seq);
    }
    c->frame = p.u.srv;
    c->frame_ms = now_ms;
    c->have_frame = true;
    c->events |= p.u.srv.events;
    c->live = srv_node_frame_live(&c->frame);
    ++c->frames;
}

void srv_node_event(srv_node_t *c, const bleu_evt_t *e, uint32_t now_ms)
{
    if (c != NULL && rnode_event(&c->core, e, now_ms)) {
        take_stream(c, e->data, e->len, now_ms);
    }
}

/**
 * @brief The write in flight ended.  A STOP, a SAFE or an ARM that did
 *        not reach the node (timed out, the link's drop) stays as the
 *        node's rules leave it: a STOP is owed again, a SAFE as well, an
 *        ARM is not.  A refused LANG gets no more on this link.
 * @param c The controller.
 */
static void follow_write(srv_node_t *c)
{
    if (c->wr_op == 0u || c->b.wr == BLEU_WR_BUSY) {
        return;
    }
    if (c->b.wr == BLEU_WR_OK) {
        if (c->wr_op == RCNODE_OP_LANG) {
            c->lang_sent = true;
            c->lang_was = c->lang_wr;
        }
    } else {
        ++c->wr_failed;
        if (c->wr_op == RCNODE_OP_SRV_STOP) {
            c->stop_due = true;
        } else if (c->wr_op == RCNODE_OP_SRV_SAFE) {
            c->safe_due = true;
        } else if (c->wr_op == RCNODE_OP_LANG
                   && c->b.wr_status != BLEU_STATUS_LOST) {
            c->lang_none = true;
        }
    }
    c->wr_op = 0u;
}

/**
 * @brief Hand one write to the central.
 * @param c      The controller.
 * @param w      The write.
 * @param now_ms The clock.
 * @return true when the central took it.
 */
static bool send(srv_node_t *c, const rcnode_ctl_t *w, uint32_t now_ms)
{
    if (!rnode_send(&c->core, w, now_ms)) {
        return false;
    }
    c->wr_op = w->op;
    return true;
}

/**
 * @brief The write due now, in its order: STOP, SAFE, a KEEPALIVE, ARM,
 *        LANG.  None without a node whose INFO stands, or with a write in
 *        flight.
 * @param c      The controller.
 * @param now_ms The clock.
 * @return true when one went to the central.
 */
static bool write_due(srv_node_t *c, uint32_t now_ms)
{
    if (!c->info_ok || c->wr_op != 0u || !bleu_can_send(&c->b)) {
        return false;
    }
    rcnode_ctl_t w;
    memset(&w, 0, sizeof(w));
    if (c->stop_due) {
        w.op = RCNODE_OP_SRV_STOP;
        if (send(c, &w, now_ms)) {
            c->stop_due = false;
            ++c->stops;
            return true;
        }
        return false;
    }
    if (c->safe_due) {
        w.op = RCNODE_OP_SRV_SAFE;
        if (send(c, &w, now_ms)) {
            c->safe_due = false;
            ++c->safes;
            return true;
        }
        return false;
    }
    const bool arm_ready = c->arm_due && c->alive && !c->stopped && fresh(c, now_ms);
    const bool lang_ready = !c->lang_none
                            && (!c->lang_sent || c->lang_was != c->cfg.lang);
    const uint32_t ka_age = (uint32_t)(now_ms - c->t_ka);
    /* A slow link answers each write in 50ms or more, so a KEEPALIVE is
     * due at every completion; an ARM or LANG owed goes between them
     * while the last one is young and said what the panel now says. */
    const bool ka_young = c->ka_any && ka_age < SRV_KA_SLACK_MS
                          && c->ka_stop_last == c->stopped;
    const bool ka_due = !c->ka_any || ka_age >= SRV_KA_MS;
    if (c->alive && ka_due && !((arm_ready || lang_ready) && ka_young)) {
        w.op = RCNODE_OP_SRV_KA;
        w.ka = c->stopped ? RCNODE_KA_STOP : 0u;
        if (send(c, &w, now_ms)) {
            c->ka_any = true;
            c->t_ka = now_ms;
            c->ka_stop_last = c->stopped;
            ++c->kas;
            c->ka_stops += c->stopped ? 1u : 0u;
            return true;
        }
        return false;
    }
    if (arm_ready) {
        w.op = RCNODE_OP_SRV_ARM;
        w.arm = SRV_ARM_ALL;
        if (send(c, &w, now_ms)) {
            c->arm_due = false;
            ++c->arms;
            return true;
        }
        return false;
    }
    if (lang_ready) {
        w.op = RCNODE_OP_LANG;
        w.lang = c->cfg.lang;
        if (send(c, &w, now_ms)) {
            c->lang_wr = c->cfg.lang;
            return true;
        }
    }
    return false;
}

bool srv_node_step(srv_node_t *c, uint32_t now_ms, bool armed,
                   bleu_act_t *out)
{
    if (c == NULL || out == NULL) {
        return false;
    }
    if (c->unbind_due) {
        c->unbind_due = false;
        (void)srv_node_unbind(c, now_ms);
    }
    rnode_follow(&c->core, now_ms);
    follow_write(c);
    if (c->live && c->have_frame
        && (uint32_t)(now_ms - c->frame_ms) >= SRV_STALE_MS) {
        lose(c);
    }
    if (rnode_step(&c->core, now_ms, armed, out)) {
        return true;
    }
    if (write_due(c, now_ms)) {
        return bleu_step(&c->b, now_ms, out);
    }
    return false;
}

srv_arm_t srv_node_arm(srv_node_t *c, uint32_t now_ms)
{
    if (c == NULL) {
        return SRV_ARM_NO_NODE;
    }
    srv_arm_t why = SRV_ARM_OK;
    if (!fresh(c, now_ms)) {
        why = SRV_ARM_NO_NODE;
    } else if (c->stopped || c->stop_due) {
        why = SRV_ARM_STOPPED;
    } else if (!c->alive) {
        why = SRV_ARM_DEAD;
    }
    if (why != SRV_ARM_OK) {
        ++c->arm_refused;
        c->arm_why = why;
        return why;
    }
    c->arm_due = true;
    return SRV_ARM_OK;
}

bool srv_node_safe(srv_node_t *c)
{
    if (c == NULL) {
        return false;
    }
    c->arm_due = false;
    if (!rnode_on(&c->core) || !c->linked || !c->info_ok) {
        return false;
    }
    c->safe_due = true;
    return true;
}

uint32_t srv_node_errors(const srv_node_t *c)
{
    return c != NULL ? c->errors : 0u;
}

srv_link_t srv_node_link(const srv_node_t *c, uint32_t now_ms)
{
    if (c == NULL) {
        return SRV_LINK_OFF;
    }
    const rnode_link_t l = rnode_link(&c->core);
    if (l != RNODE_LINK_INFO) {
        return (srv_link_t)l;
    }
    if (c->info_proto != RCNODE_PROTO || c->info_role != RCNODE_ROLE_SERVO) {
        return SRV_LINK_WRONG;
    }
    if (!c->info_ok) {
        return SRV_LINK_BOARD;
    }
    return fresh(c, now_ms) ? SRV_LINK_UP : SRV_LINK_QUIET;
}

void srv_node_view(const srv_node_t *c, uint32_t now_ms, srv_view_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (c == NULL) {
        return;
    }
    out->link = (uint8_t)srv_node_link(c, now_ms);
    rnode_view(&c->core, c->cfg.addr, c->cfg.name, now_ms, &out->rv);
    out->info_role = c->info_role;
    out->info_proto = c->info_proto;
    out->info_board = c->info_board;
    out->fresh = fresh(c, now_ms);
    if (out->fresh) {
        out->f = c->frame;
    }
    out->live = c->live;
    out->alive = c->alive;
    out->stopped = c->stopped;
    out->ka_flowing = c->linked && c->ka_any
                      && (uint32_t)(now_ms - c->t_ka) < 3u * SRV_KA_MS;
    out->arm_refused = (uint16_t)c->arm_refused;
    out->arm_why = (uint8_t)c->arm_why;
    out->events = c->linked ? c->events : 0u;
    out->fw_known = c->fw_known && c->linked;
    memcpy(out->fw, c->fw, sizeof(out->fw));
}
