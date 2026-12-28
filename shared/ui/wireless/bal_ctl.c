/**
 * @file
 * @brief The balance node's controller on the panel (bal_ctl.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "bal_ctl.h"
#include "bal_ctl_test.h"

#include <stddef.h>
#include <string.h>

_Static_assert(RCNODE_INFO_LEN <= BLEU_PARAM_MAX, "INFO is kept whole");
_Static_assert(RCNODE_STATUS_LEN <= BLEU_EVT_DATA,
               "a STATUS comes in one event");
_Static_assert(RCNODE_BAL_REPORT_LEN <= BLEU_EVT_DATA,
               "a report comes in one event");
_Static_assert(RCNODE_CTL_MAX <= BLEU_WRITE_MAX, "a CONTROL write is one write");
_Static_assert(BAL_BLE_OWNER < BLEU_OWNER_MAX, "the owner fits a token");

_Static_assert(offsetof(bal_ctl_t, core) == 0u, "the core comes first");
_Static_assert((int)BAL_LINK_WAITING == (int)RNODE_LINK_WAITING
               && (int)BAL_LINK_OFF == (int)RNODE_LINK_OFF,
               "the core's link states are the balance node's");
_Static_assert((int)BAL_SCAN_NOT_READY == (int)RNODE_SCAN_NOT_READY,
               "the core's scan answers are the balance node's");

/** @brief The controller of a core: the core is its first member.
 *  @param r The core.  @return The controller. */
static bal_ctl_t *of(rnode_ctl_t *r)
{
    return (bal_ctl_t *)r;
}

/**
 * @brief What a new link starts with, and a link's end: INFO unread,
 *        nothing written, no battery, the mode the reports will choose.
 * @param r  The core.
 * @param up Whether the link came up or went down: both start over.
 */
static void link_reset(rnode_ctl_t *r, bool up)
{
    (void)up;
    bal_ctl_t *c = of(r);
    c->info_read = false;
    c->info_ok = false;
    c->info_role = 0u;
    c->info_proto = 0u;
    c->blades_sent = 0u;
    c->rpm_sent = BAL_RPM_UNSENT;
    c->wr_op = 0u;
    c->wr_any = false;
    c->bat_known = false;
    c->noidx_n = 0u;
    c->noidx = false;
    ncl_link(&c->nc);
}

/**
 * @brief A node restart, found from INFO's clock: the node's microseconds
 *        since the last report differ from the panel's time since it by
 *        more than BAL_BOOT_SLACK_US.  Both differences wrap at 2^32µs
 *        alike, so an outage of any length reads right; a restart counts
 *        in boots and the last report goes.
 * @param c      The controller.
 * @param t_node INFO's clock, µs.
 * @param now_ms The clock, ms.
 */
static void follow_boot(bal_ctl_t *c, uint32_t t_node, uint32_t now_ms)
{
    if (!c->have_rep) {
        return;
    }
    const uint32_t node_us = t_node - c->rep.hdr.t_node;
    const uint32_t panel_us = (now_ms - c->rep_ms) * 1000u;
    const uint32_t d = node_us - panel_us;
    const uint32_t off = d < 0x80000000u ? d : 0u - d;
    if (off > BAL_BOOT_SLACK_US) {
        ++c->boots;
        c->have_rep = false;
    }
}

/**
 * @brief INFO taken: accepted when it names the protocol and the balance
 *        role; its clock finds a restart.
 * @param r      The core.
 * @param i      INFO.
 * @param match  It names RCNODE_PROTO and RCNODE_ROLE_BALANCE.
 * @param now_ms The clock, ms.
 * @return @p match.
 */
static bool info(rnode_ctl_t *r, const rcnode_info_t *i, bool match,
                 uint32_t now_ms)
{
    follow_boot(of(r), i->hdr.t_node, now_ms);
    return match;
}

/**
 * @brief Another bind, a new address, or OFF: the last report goes.
 * @param r The core.
 */
static void drop_report(rnode_ctl_t *r)
{
    of(r)->have_rep = false;
}

/**
 * @brief A bind or a new address: the last report goes; another
 *        address's image kind is no longer known.
 * @param r    The core.
 * @param same The address is the one bound before; the same.
 */
static void rebind(rnode_ctl_t *r, bool same)
{
    if (!same) {
        ncl_forget(&of(r)->nc);
    }
    drop_report(r);
}

/** @brief The balance role's handler. */
static const rnode_role_t k_role = {
    .role = RCNODE_ROLE_BALANCE,
    .owner = BAL_BLE_OWNER,
    .scan = RNODE_SCAN_MAKER,
    .edge = link_reset,
    .info = info,
    .rebind = rebind,
    .off = drop_report,
};

void bal_ctl_init(bal_ctl_t *c)
{
    if (c == NULL) {
        return;
    }
    memset(c, 0, sizeof(*c));
    rnode_init(&c->core, &k_role);
    c->blades = 2u;
    c->rpm_sent = BAL_RPM_UNSENT;
}

void bal_ctl_config(bal_ctl_t *c, const bal_cfg_t *cfg, uint32_t now_ms)
{
    if (c == NULL || cfg == NULL) {
        return;
    }
    const bal_cfg_t was = c->cfg;
    c->cfg = *cfg;
    const rnode_cfg_t t = {
        .en = c->cfg.en, .was_en = was.en,
        .addr = c->cfg.addr, .name = c->cfg.name,
        .was_addr = was.addr, .was_name = was.name,
        .seq = &c->cfg.bind_seq,
    };
    rnode_config(&c->core, &t, now_ms);
}

void bal_ctl_radio(bal_ctl_t *c, imu_radio_t radio, uint32_t now_ms)
{
    if (c != NULL) {
        rnode_radio(&c->core, radio, now_ms);
    }
}

void bal_ctl_hold(bal_ctl_t *c, bool on, uint32_t now_ms)
{
    /* The last report stays, hidden while held (rnode_on()): INFO after
     * the take-back finds the node's restart on its new image from its
     * clock (follow_boot()), counts it in boots and drops the report, and
     * the balance runs clear their captures as at any restart.  An update
     * that ended without an install restarts nothing, and the report
     * stands.  A scan ends with the link. */
    if (c != NULL) {
        rnode_hold(&c->core, on, now_ms);
    }
}

bool bal_ctl_target(const bal_ctl_t *c, bleu_addr_t *addr, bool *linked,
                    fw_version_t *version, bool *down)
{
    if (c == NULL || linked == NULL || version == NULL
        || !rnode_target(&c->core, c->cfg.addr, addr, down)) {
        return false;
    }
    *linked = c->linked && c->info_ok && c->bat_known;
    *version = (fw_version_t){ c->fw[0], c->fw[1], c->fw[2], c->fw_rc };
    return true;
}

bal_scan_t bal_ctl_scan(bal_ctl_t *c, bool armed, uint32_t now_ms)
{
    return c != NULL ? (bal_scan_t)rnode_scan(&c->core, armed, now_ms)
                     : BAL_SCAN_NOT_READY;
}

bool bal_ctl_bind(bal_ctl_t *c, uint8_t i, uint32_t now_ms)
{
    if (c == NULL || !rnode_bind(&c->core, i, c->cfg.addr, c->cfg.name,
                                 now_ms)) {
        return false;
    }
    c->cfg.bind_seq = c->bind_seq;
    return true;
}

bool bal_ctl_unbind(bal_ctl_t *c, uint32_t now_ms)
{
    if (c == NULL || !rnode_unbind(&c->core, c->cfg.addr, c->cfg.name,
                                   now_ms)) {
        return false;
    }
    c->have_rep = false;
    ncl_forget(&c->nc);
    c->cfg.bind_seq = c->bind_seq;
    return true;
}

/**
 * @brief The mode the report asks for: no-index once BAL_NOIDX_REPORTS in
 *        a row came without an index edge, the index again with the first
 *        that has one.
 * @param c The controller.
 * @param r The report.
 */
static void follow_index(bal_ctl_t *c, const rcnode_bal_report_t *r)
{
    if ((r->flags & RCNODE_BF_INDEX_SEEN) != 0u) {
        c->noidx_n = 0u;
        c->noidx = false;
    } else if (c->noidx_n < BAL_NOIDX_REPORTS) {
        if (++c->noidx_n >= BAL_NOIDX_REPORTS) {
            c->noidx = true;
        }
    }
}

/**
 * @brief One STREAM notification: a report taken once INFO matched.
 * @param c      The controller.
 * @param data   The bytes.
 * @param len    Their count.
 * @param now_ms The arrival, ms.
 */
static void take_stream(bal_ctl_t *c, const uint8_t *data, size_t len,
                        uint32_t now_ms)
{
    if (!c->info_ok) {
        ++c->unread;
        return;
    }
    if (ncl_packet(&c->nc, data, len, now_ms)) {
        return;     /* the node's own settings, not a report */
    }
    rcnode_pkt_t p;
    if (rcnode_decode(data, len, &p) != RCNODE_OK) {
        ++c->bad;
        return;
    }
    if (p.hdr.type == RCNODE_T_STATUS) {
        /* The node's battery, on STREAM with its own seq: no report. */
        c->unbind_due = c->unbind_due
                        || (p.u.status.flags & RCNODE_ST_UNBIND) != 0u;
        c->bat_known = true;
        c->bat_mv = p.u.status.vbat;
        c->bat_flags = p.u.status.flags;
        memcpy(c->fw, p.u.status.fw, sizeof(c->fw));
        c->fw_rc = p.u.status.fw_rc;
        return;
    }
    if (p.hdr.type != RCNODE_T_BAL_REPORT) {
        ++c->bad;
        return;
    }
    if (c->have_rep) {
        c->lost += rcnode_seq_lost(c->rep.hdr.seq, p.u.bal.hdr.seq);
    }
    c->rep = p.u.bal;
    c->rep_ms = now_ms;
    c->have_rep = true;
    ++c->reports;
    follow_index(c, &c->rep);
}

void bal_ctl_event(bal_ctl_t *c, const bleu_evt_t *e, uint32_t now_ms)
{
    if (c != NULL && rnode_event(&c->core, e, now_ms)) {
        take_stream(c, e->data, e->len, now_ms);
    }
}

void bal_ctl_drive(bal_ctl_t *c, uint8_t blades, uint32_t rpm)
{
    if (c == NULL) {
        return;
    }
    if (blades < RCNODE_BLADES_MIN) {
        blades = RCNODE_BLADES_MIN;
    } else if (blades > RCNODE_BLADES_MAX) {
        blades = RCNODE_BLADES_MAX;
    }
    c->blades = blades;
    c->bench_rpm = (uint16_t)(rpm > RCNODE_RPM_MAX ? RCNODE_RPM_MAX : rpm);
}

/**
 * @brief The write in flight ended: what it set is what the node holds, or
 *        it goes again.
 * @param c The controller.
 */
static void follow_write(bal_ctl_t *c)
{
    if (c->wr_op == 0u || c->b.wr == BLEU_WR_BUSY) {
        return;
    }
    if (c->b.wr == BLEU_WR_OK) {
        if (c->wr_op == RCNODE_OP_BLADES) {
            c->blades_sent = (uint8_t)c->wr_val;
        } else {
            c->rpm_sent = c->wr_val;
        }
    } else {
        ++c->wr_failed;
    }
    c->wr_op = 0u;
}

/**
 * @brief The next CONTROL write, when one is due and the last one is
 *        BAL_CTL_MS old: BLADES before RPM.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 * @return true when a write was handed to the central.
 */
static bool write_due(bal_ctl_t *c, uint32_t now_ms)
{
    if (!c->info_ok || c->wr_op != 0u || !bleu_can_send(&c->b)
        || (c->wr_any && (uint32_t)(now_ms - c->t_wr) < BAL_CTL_MS)) {
        return false;
    }
    rcnode_ctl_t w;
    memset(&w, 0, sizeof(w));
    const uint32_t rpm = c->noidx ? c->bench_rpm : 0u;
    if (c->blades != c->blades_sent) {
        w.op = RCNODE_OP_BLADES;
        w.blades = c->blades;
    } else if (rpm != c->rpm_sent) {
        w.op = RCNODE_OP_RPM;
        w.rpm = (uint16_t)rpm;
    } else {
        return false;
    }
    if (!rnode_send(&c->core, &w, now_ms)) {
        return false;
    }
    c->wr_op = w.op;
    c->wr_val = w.op == RCNODE_OP_BLADES ? w.blades : w.rpm;
    c->wr_any = true;
    c->t_wr = now_ms;
    ++c->writes;
    return true;
}

bool bal_ctl_step(bal_ctl_t *c, uint32_t now_ms, bool armed, bleu_act_t *out)
{
    if (c == NULL || out == NULL) {
        return false;
    }
    if (c->unbind_due) {
        c->unbind_due = false;
        if (bal_ctl_unbind(c, now_ms)) {
            ++c->node_unbinds;   /* the node's PWR key held 10s */
        }
    }
    rnode_follow(&c->core, now_ms);
    follow_write(c);
    ncl_follow(&c->nc, &c->b, now_ms);
    if (rnode_step(&c->core, now_ms, armed, out)) {
        return true;
    }
    if (write_due(c, now_ms)) {
        return bleu_step(&c->b, now_ms, out);
    }
    /* The node's own settings' writes keep BAL_CTL_MS from the others. */
    const bool paced = !c->wr_any || (uint32_t)(now_ms - c->t_wr) >= BAL_CTL_MS;
    if (ncl_send(&c->nc, &c->b, c->info_ok && c->wr_op == 0u && paced, armed,
                 now_ms)) {
        c->wr_any = true;
        c->t_wr = now_ms;
        return bleu_step(&c->b, now_ms, out);
    }
    return false;
}

ncl_req_t bal_ctl_name(bal_ctl_t *c, const char *name, bool armed)
{
    return c != NULL ? ncl_set_name(&c->nc, name, armed) : NCL_REQ_UNKNOWN;
}

uint8_t bal_ctl_kind(const bal_ctl_t *c)
{
    return c != NULL ? ncl_kind(&c->nc) : 0u;
}

bal_link_t bal_ctl_link(const bal_ctl_t *c, uint32_t now_ms)
{
    if (c == NULL) {
        return BAL_LINK_OFF;
    }
    const rnode_link_t l = rnode_link(&c->core);
    if (l != RNODE_LINK_INFO) {
        return (bal_link_t)l;
    }
    if (!c->info_ok) {
        return BAL_LINK_WRONG;
    }
    if (c->have_rep && (uint32_t)(now_ms - c->rep_ms) < BAL_STALE_MS) {
        return BAL_LINK_UP;
    }
    return BAL_LINK_QUIET;
}

void bal_ctl_view(const bal_ctl_t *c, uint32_t now_ms, bal_view_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (c == NULL) {
        return;
    }
    out->link = (uint8_t)bal_ctl_link(c, now_ms);
    rnode_view(&c->core, c->cfg.addr, c->cfg.name, now_ms, &out->rv);
    out->info_role = c->info_role;
    out->info_proto = c->info_proto;
    out->bat_known = c->bat_known && c->linked;
    out->bat_mv = c->bat_mv;
    out->bat_flags = c->bat_flags;
    out->boots = c->boots;
    out->held = c->held;
}

bool bal_ctl_report(const bal_ctl_t *c, uint32_t now_ms,
                    rcnode_bal_report_t *out, uint32_t *age_ms)
{
    if (c == NULL || out == NULL || age_ms == NULL || !rnode_on(&c->core)
        || !c->have_rep) {
        return false;
    }
    *out = c->rep;
    *age_ms = (uint32_t)(now_ms - c->rep_ms);
    return true;
}
