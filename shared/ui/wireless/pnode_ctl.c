/**
 * @file
 * @brief The power node's controller on the panel (pnode_ctl.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "pnode_ctl.h"
#include "pnode_ctl_test.h"

#include <stddef.h>
#include <string.h>

_Static_assert(RCNODE_INFO_LEN <= BLEU_PARAM_MAX, "INFO is kept whole");
_Static_assert(RCNODE_PKT_MAX <= BLEU_EVT_DATA, "a packet is one event");
_Static_assert(RCNODE_CTL_MAX <= BLEU_WRITE_MAX, "a control is one write");
_Static_assert(PNODE_BLE_OWNER < BLEU_OWNER_MAX, "the owner fits a token");
_Static_assert(PNODE_ADDR_MAX == BLEU_ADDR_TEXT_MAX, "an address text fits");
_Static_assert(PNODE_NAME_MAX == BLEU_NAME_MAX, "a scan's name fits");
_Static_assert(PNODE_FOUND_MAX == BLEU_FOUND_MAX, "a scan's list fits");
_Static_assert(offsetof(pnode_ctl_t, core) == 0u, "the core comes first");
_Static_assert((int)PNODE_LINK_WAITING == (int)RNODE_LINK_WAITING
               && (int)PNODE_LINK_OFF == (int)RNODE_LINK_OFF,
               "the core's link states are the power node's");
_Static_assert((int)PNODE_SCAN_NOT_READY == (int)RNODE_SCAN_NOT_READY,
               "the core's scan answers are the power node's");

/** @brief The controller of a core: the core is its first member.
 *  @param r The core.  @return The controller. */
static pnode_ctl_t *of(rnode_ctl_t *r)
{
    return (pnode_ctl_t *)r;
}

/**
 * @brief The link came up: the meter's link, INFO and every write of the
 *        last link forgotten.  It went down: a drop after a reading is a
 *        loss.
 * @param r  The core.
 * @param up Which.
 */
static void edge(rnode_ctl_t *r, bool up)
{
    pnode_ctl_t *c = of(r);
    if (up) {
        pnode_meter_link(&c->m);
        c->info_read = false;
        c->info_ok = false;
        c->info_proto = 0u;
        c->info_role = 0u;
        c->info_board = 0u;
        c->info_i228 = 0u;
        c->info_shunt = 0u;
        c->info_range = 0u;
        c->shunt_sent = 0u;
        c->shunt_wr = false;
        c->info_owed = false;
        c->was_up = false;
        c->m.have_status = false;
        c->lang_sent = PNODE_LANG_NONE;
        c->adopt_uohm = 0u;
        c->sync_taken = 0u;
        ncl_link(&c->nc);
    } else {
        c->lost = c->was_up;
        c->info_ok = false;
    }
}

/**
 * @brief INFO's INA228 set-up kept; accepted when it names the protocol
 *        and the power role and the meter takes the set-up.
 * @param r      The core.
 * @param i      INFO.
 * @param match  It names RCNODE_PROTO and RCNODE_ROLE_POWER.
 * @param now_ms The clock, ms.
 * @return Whether INFO is accepted.
 */
static bool info(rnode_ctl_t *r, const rcnode_info_t *i, bool match,
                 uint32_t now_ms)
{
    (void)now_ms;
    pnode_ctl_t *c = of(r);
    c->info_i228 = i->i228_addr;
    c->info_shunt = i->shunt_uohm;
    c->info_range = i->adcrange;
    const bool ok = match && pnode_meter_info(&c->m, i);
    if (ok) {
        c->known_board = i->board;
    }
    return ok;
}

/**
 * @brief A bind or a new address: no loss; another node's board is not
 *        known, the address already bound keeps its link and its board.
 * @param r    The core.
 * @param same The address is the one bound before.
 */
static void rebind(rnode_ctl_t *r, bool same)
{
    pnode_ctl_t *c = of(r);
    c->lost = false;
    if (!same) {
        c->known_board = 0u;
        ncl_forget(&c->nc);
    }
}

/**
 * @brief Switched off on the panel: no loss, the link not followed as a
 *        drop.
 * @param r The core.
 */
static void off(rnode_ctl_t *r)
{
    pnode_ctl_t *c = of(r);
    c->linked = false;
    c->lost = false;
}

/** @brief The power role's handler. */
static const rnode_role_t k_role = {
    .role = RCNODE_ROLE_POWER,
    .owner = PNODE_BLE_OWNER,
    .scan = RNODE_SCAN_NAMED,
    .edge = edge,
    .info = info,
    .rebind = rebind,
    .off = off,
};

void pnode_ctl_init(pnode_ctl_t *c)
{
    if (c == NULL) {
        return;
    }
    memset(c, 0, sizeof(*c));
    rnode_init(&c->core, &k_role);
    pnode_meter_init(&c->m);
}

void pnode_ctl_config(pnode_ctl_t *c, const pnode_cfg_t *cfg,
                      uint32_t now_ms)
{
    if (c == NULL || cfg == NULL) {
        return;
    }
    const pnode_cfg_t was = c->cfg;
    c->cfg = *cfg;
    if (c->configured && was.shunt_uohm != cfg->shunt_uohm) {
        /* NODE SHUNT changed: its age is known from here on. */
        c->shunt_set_known = true;
        c->shunt_set_ms = now_ms;
    }
    const rnode_cfg_t t = {
        .en = c->cfg.en, .was_en = was.en,
        .addr = c->cfg.addr, .name = c->cfg.name,
        .was_addr = was.addr, .was_name = was.name,
        .seq = &c->cfg.bind_seq,
    };
    rnode_config(&c->core, &t, now_ms);
}

void pnode_ctl_radio(pnode_ctl_t *c, imu_radio_t radio, uint32_t now_ms)
{
    if (c != NULL) {
        rnode_radio(&c->core, radio, now_ms);
    }
}

void pnode_ctl_hold(pnode_ctl_t *c, bool on, uint32_t now_ms)
{
    if (c == NULL || on == c->held) {
        return;
    }
    /* The link ends for the update and comes back to a node that
     * restarted: neither is a loss, as POWER NODE OFF is none. */
    c->lost = false;
    rnode_hold(&c->core, on, now_ms);
}

bool pnode_ctl_target(const pnode_ctl_t *c, bleu_addr_t *addr, bool *linked,
                      fw_version_t *version, bool *down)
{
    if (c == NULL || linked == NULL || version == NULL
        || !rnode_target(&c->core, c->cfg.addr, addr, down)) {
        return false;
    }
    *linked = c->linked && c->info_ok && c->m.have_status;
    const rcnode_status_t *s = &c->m.status;
    *version = (fw_version_t){ s->fw[0], s->fw[1], s->fw[2], s->fw_rc };
    return true;
}

uint8_t pnode_ctl_board(const pnode_ctl_t *c)
{
    return c != NULL ? c->known_board : 0u;
}

uint8_t pnode_ctl_kind(const pnode_ctl_t *c)
{
    return c != NULL ? ncl_kind(&c->nc) : 0u;
}

pnode_scan_t pnode_ctl_scan(pnode_ctl_t *c, bool armed, uint32_t now_ms)
{
    return c != NULL ? (pnode_scan_t)rnode_scan(&c->core, armed, now_ms)
                     : PNODE_SCAN_NOT_READY;
}

bool pnode_ctl_bind(pnode_ctl_t *c, uint8_t i, uint32_t now_ms)
{
    if (c == NULL || !rnode_bind(&c->core, i, c->cfg.addr, c->cfg.name,
                                 now_ms)) {
        return false;
    }
    c->cfg.bind_seq = c->bind_seq;
    return true;
}

bool pnode_ctl_unbind(pnode_ctl_t *c, uint32_t now_ms)
{
    if (c == NULL || !rnode_unbind(&c->core, c->cfg.addr, c->cfg.name,
                                   now_ms)) {
        return false;
    }
    c->known_board = 0u;
    ncl_forget(&c->nc);
    c->run_owed = false;
    c->cfg.bind_seq = c->bind_seq;
    /* After the link followed: the link's end is the operator's, no
     * loss. */
    c->lost = false;
    return true;
}

/**
 * @brief A CONFIG taken: when its range choice gives another ADCRANGE on
 *        INFO's shunt than INFO named, INFO is read again (follow_shunt()'s
 *        rules: only while SAFE and the meter's run not live), so the meter
 *        calibrates at the range the node now runs.
 * @param c The controller.
 */
static void range_check(pnode_ctl_t *c)
{
    const rcnode_config_t *g = &c->nc.cfg;
    if (ncl_have(&c->nc) && (g->flags & RCNODE_CF_RANGE) != 0u
        && c->info_ok && c->info_shunt != 0u
        && rcnode_adcrange_for(rcnode_cfg_range(g), c->info_shunt)
               != c->info_range) {
        c->info_owed = true;
    }
}

void pnode_ctl_event(pnode_ctl_t *c, const bleu_evt_t *e, uint32_t now_ms)
{
    if (c == NULL || !rnode_event(&c->core, e, now_ms)) {
        return;
    }
    if (ncl_packet(&c->nc, e->data, e->len, now_ms)) {
        range_check(c);
        if (ncl_have(&c->nc)) {
            pnode_meter_config(&c->m, &c->nc.cfg);
        }
        return;
    }
    if (!c->info_ok) {
        ++c->unread;
        return;
    }
    c->unbind_due = c->unbind_due || rnode_asks_unbind(e->data, e->len);
    const uint32_t readings = c->m.r.win_n;
    if (pnode_meter_packet(&c->m, e->data, e->len, now_ms) != 0u) {
        ++c->packets;
    }
    if (c->m.r.win_n != readings) {
        c->was_up = true;
        c->lost = false;
    }
}

/**
 * @brief The RUN write owed, when the central can send: the run's tag.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 * @return true when it was handed to the central.
 */
static bool send_run(pnode_ctl_t *c, uint32_t now_ms)
{
    if (!c->run_owed || !c->info_ok || !bleu_can_send(&c->b)) {
        return false;
    }
    const rcnode_ctl_t w = { .op = RCNODE_OP_RUN, .tag = c->m.tag };
    if (!rnode_send(&c->core, &w, now_ms)) {
        return false;
    }
    c->run_owed = false;
    ++c->runs_sent;
    return true;
}

/**
 * @brief The LANG write owed, when the central can send and no RUN write
 *        waits: the panel's language, once a link and once a change.  A
 *        refused LANG (a node built before it) is not sent again before
 *        the next link or change.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 * @return true when it was handed to the central.
 */
static bool send_lang(pnode_ctl_t *c, uint32_t now_ms)
{
    if (c->lang_sent == c->lang || c->run_owed || !c->info_ok
        || !bleu_can_send(&c->b)) {
        return false;
    }
    const rcnode_ctl_t w = { .op = RCNODE_OP_LANG, .lang = c->lang };
    if (!rnode_send(&c->core, &w, now_ms)) {
        return false;
    }
    c->lang_sent = c->lang;
    return true;
}

/**
 * @brief The SHUNT write owed, when the central can send, no RUN write
 *        waits and the bench is SAFE: with CONFIG known, what
 *        rcnode_shunt_sync() decides at each change of NODE SHUNT and each
 *        CONFIG taken; without it, NODE SHUNT once a link and once a
 *        change, when INFO names another shunt.
 * @param c      The controller.
 * @param armed  The bench is ARMED, or a switch to ARMED waits.
 * @param now_ms The clock, ms.
 * @return true when it was handed to the central.
 */
static bool send_shunt(pnode_ctl_t *c, bool armed, uint32_t now_ms)
{
    const uint16_t want = c->cfg.shunt_uohm;
    if (c->adopt_uohm != 0u && want == c->adopt_uohm) {
        c->adopt_uohm = 0u;         /* the take is seen: NODE SHUNT holds it */
    }
    /* A CONFIG since the last decision decides again, also for a value
     * already sent: one that came after the fallback to INFO's rule. */
    const bool fresh = ncl_have(&c->nc) && c->nc.taken != c->sync_taken;
    if (armed || c->run_owed || !c->info_ok || !c->info_read || c->shunt_wr
        || c->info_owed || want == 0u || ncl_pending(&c->nc)
        || (want == c->shunt_sent && !fresh) || !bleu_can_send(&c->b)) {
        return false;
    }
    if (ncl_have(&c->nc)) {
        const rcnode_config_t *g = &c->nc.cfg;
        const uint32_t panel_age = c->shunt_set_known
                                   ? now_ms - c->shunt_set_ms : UINT32_MAX;
        const rcnode_sync_t r = rcnode_shunt_sync(
            want, g->shunt_uohm, g->shunt_agreed,
            ncl_node_age_s(&c->nc, now_ms), panel_age);
        if (r == RCNODE_SYNC_ADOPT && c->adopt_uohm != g->shunt_uohm) {
            /* The node's change is the newer: the frame task takes it. */
            c->adopt_uohm = g->shunt_uohm;
            ++c->adopt_seq;
        }
        if (r != RCNODE_SYNC_WRITE && r != RCNODE_SYNC_ACK) {
            c->sync_taken = c->nc.taken;
            return false;
        }
    } else if (want == c->info_shunt) {
        return false;   /* a node without CONFIG: INFO decides */
    }
    rcnode_ctl_t w;
    memset(&w, 0, sizeof(w));
    w.op = RCNODE_OP_SHUNT;
    w.shunt_uohm = want;
    if (!rnode_send(&c->core, &w, now_ms)) {
        return false;
    }
    c->shunt_sent = want;
    c->shunt_wr = true;
    c->sync_taken = c->nc.taken;
    return true;
}

/**
 * @brief The SHUNT write in flight ended, and INFO's read owed after it.
 *        Taken: INFO is owed.  Refused with PNODE_ATT_NOT_ALLOWED: counted,
 *        not sent again on this link before a change.  Ended by the link's
 *        drop: nothing, the next link reads INFO.  Timed out or failed
 *        otherwise: the node may hold it, so INFO is owed, and SHUNT goes
 *        again when INFO still names another shunt.  The read owed goes
 *        only while the bench is SAFE and the meter's run is not live.
 * @param c     The controller.
 * @param armed The bench is ARMED, or a switch to ARMED waits.
 */
static void follow_shunt(pnode_ctl_t *c, bool armed)
{
    if (c->shunt_wr && c->b.wr != BLEU_WR_BUSY) {
        c->shunt_wr = false;
        if (c->b.wr == BLEU_WR_OK) {
            c->info_owed = true;
        } else if (c->b.wr_status == PNODE_ATT_NOT_ALLOWED) {
            ++c->shunt_refused;
        } else if (c->b.wr_status != BLEU_STATUS_LOST) {
            c->info_owed = true;
            c->shunt_sent = 0u;
        }
    }
    if (c->info_owed && !armed && !c->m.live && bleu_reread(&c->b)) {
        c->info_owed = false;
        c->info_read = false;
    }
}

void pnode_ctl_lang(pnode_ctl_t *c, uint8_t lang)
{
    if (c != NULL) {
        c->lang = lang == RCNODE_LANG_DE ? RCNODE_LANG_DE : RCNODE_LANG_EN;
    }
}

bool pnode_ctl_step(pnode_ctl_t *c, uint32_t now_ms, bool armed,
                    bool bench_run, bleu_act_t *out)
{
    if (c == NULL || out == NULL) {
        return false;
    }
    if (c->unbind_due) {
        c->unbind_due = false;
        if (pnode_ctl_unbind(c, now_ms)) {
            ++c->node_unbinds;   /* the node's PWR key held 10s */
        }
    }
    rnode_follow(&c->core, now_ms);
    ncl_follow(&c->nc, &c->b, now_ms);
    if (ncl_take_reread(&c->nc) && c->info_ok) {
        c->info_owed = true;    /* RANGE ended: INFO's ADCRANGE, read once
                                   SAFE and the run not live */
    }
    follow_shunt(c, armed);
    if (pnode_meter_step(&c->m, now_ms, armed, c->cfg.src_node,
                         bench_run)) {
        c->run_owed = true;
    }
    if (c->m.tag_wrong) {
        /* The node started again since the run's RUN write. */
        c->m.tag_wrong = false;
        c->run_owed = true;
    }
    if (!armed) {
        c->run_owed = false;
    }
    if (rnode_step(&c->core, now_ms, armed, out)) {
        return true;
    }
    if (send_run(c, now_ms)
        || ncl_send(&c->nc, &c->b, c->info_ok && !c->run_owed, armed, now_ms)
        || send_shunt(c, armed, now_ms) || send_lang(c, now_ms)) {
        return bleu_step(&c->b, now_ms, out);
    }
    return false;
}

ncl_req_t pnode_ctl_name(pnode_ctl_t *c, const char *name, bool armed)
{
    return c != NULL ? ncl_set_name(&c->nc, name, armed) : NCL_REQ_UNKNOWN;
}

ncl_req_t pnode_ctl_i228(pnode_ctl_t *c, uint8_t a, bool armed)
{
    return c != NULL ? ncl_set_i228(&c->nc, a, armed) : NCL_REQ_UNKNOWN;
}

ncl_req_t pnode_ctl_range(pnode_ctl_t *c, uint8_t choice, bool armed)
{
    return c != NULL ? ncl_set_range(&c->nc, choice, armed) : NCL_REQ_UNKNOWN;
}

ncl_req_t pnode_ctl_front(pnode_ctl_t *c, uint16_t factor, bool reversed,
                          bool armed)
{
    return c != NULL ? ncl_set_front(&c->nc, factor, reversed, armed)
                     : NCL_REQ_UNKNOWN;
}

pnode_link_t pnode_ctl_link(const pnode_ctl_t *c, uint32_t now_ms)
{
    if (c == NULL) {
        return PNODE_LINK_OFF;
    }
    const rnode_link_t l = rnode_link(&c->core);
    if (l == RNODE_LINK_CONNECTING && c->lost) {
        return PNODE_LINK_LOST;
    }
    if (l != RNODE_LINK_INFO) {
        return (pnode_link_t)l;
    }
    if (c->info_proto != RCNODE_PROTO) {
        return PNODE_LINK_PROTO;
    }
    if (c->info_role != RCNODE_ROLE_POWER) {
        return PNODE_LINK_NOT_NODE;
    }
    if (!c->info_ok) {
        return PNODE_LINK_SETUP;
    }
    const pnode_reading_t *r = &c->m.r;
    if (r->have_win && now_ms - r->win_ms <= PNODE_STALE_MS) {
        return PNODE_LINK_UP;
    }
    if (c->m.have_any && now_ms - c->m.any_ms <= PNODE_STALE_MS) {
        /* Windows without a reading. */
        return r->unread ? PNODE_LINK_UNREAD : PNODE_LINK_NO_SENSOR;
    }
    return c->was_up ? PNODE_LINK_STALE : PNODE_LINK_WAITING;
}

void pnode_ctl_view(const pnode_ctl_t *c, uint32_t now_ms, pnode_view_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (c == NULL) {
        return;
    }
    out->link = (uint8_t)pnode_ctl_link(c, now_ms);
    rnode_view(&c->core, c->cfg.addr, c->cfg.name, now_ms, &out->rv);
    out->proto = c->info_proto;
    /* INFO's last read on this link: a read again after a SHUNT write
     * keeps the last one's values until it ends. */
    if (c->linked && c->info_proto == RCNODE_PROTO
        && c->info_role == RCNODE_ROLE_POWER) {
        out->have_info = true;
        out->i228_addr = c->info_i228;
        out->shunt_uohm = c->info_shunt;
        out->adcrange = c->info_range;
        out->fs_ma = rcnode_fs_ma(c->info_range, c->info_shunt);
    }
    out->shunt_refused = (uint16_t)c->shunt_refused;
    if (out->have_cfg) {
        out->i228_set = c->nc.cfg.i228_set;
        out->range_known = (c->nc.cfg.flags & RCNODE_CF_RANGE) != 0u;
        out->range_set = rcnode_cfg_range(&c->nc.cfg);
        out->front_known = ncl_front_state(&c->nc) == NCL_HAVE;
        out->front_old = ncl_front_state(&c->nc) == NCL_NONE;
        if (out->front_known) {
            out->factor = c->nc.front.factor;
            out->reversed = (c->nc.front.flags & RCNODE_FF_REVERSED) != 0u;
        }
        out->addr_unread = c->m.no_addr;
        out->shunt_unread = c->m.no_shunt;
    }
    out->adopt_uohm = c->adopt_uohm;
    out->adopt_seq = c->adopt_seq;
    if (c->linked && c->m.have_status) {
        const uint16_t f = c->m.status.flags;
        out->have_status = true;
        out->bat_low = (f & RCNODE_ST_BAT_LOW) != 0u;
        out->bat_none = (f & RCNODE_ST_BAT_NONE) != 0u;
        out->bat_err = (f & RCNODE_ST_BAT_ERR) != 0u;
        out->vbat_mv = c->m.status.vbat;
    }
}
