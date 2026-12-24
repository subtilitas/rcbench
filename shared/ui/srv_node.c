/**
 * @file
 * @brief The servo node's controller on the panel (srv_node.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "srv_node.h"
#include "srv_node_int.h"

#include <stddef.h>
#include <string.h>

_Static_assert(RCNODE_INFO_LEN <= BLEU_PARAM_MAX, "INFO is kept whole");
_Static_assert(RCNODE_STATUS_LEN <= BLEU_EVT_DATA,
               "a STATUS comes in one event");
_Static_assert(RCNODE_SRV_LEN <= BLEU_EVT_DATA, "a frame comes in one event");
_Static_assert(RCNODE_SRV_PW_LEN <= BLEU_EVT_DATA, "a rail packet comes in one event");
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
 * @brief Whether the stream lets an ARM go: no stream on this link, or
 *        its last RCNODE_T_SRV_WIN younger than SRV_WIN_STALE_MS.  Asked
 *        when ARM is asked for and again when it would go.
 * @param c      The controller.
 * @param now_ms The clock.
 * @return true when it does.
 */
static bool stream_lets_arm(const srv_node_t *c, uint32_t now_ms)
{
    return c->win_st != SRV_WINS_ON || srv_win_fresh(&c->wm, now_ms);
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
 * @brief Every ARM and ACCEPT owed goes, the pair's and other callers'.
 * @param c The controller.
 */
static void drop_cards(srv_node_t *c)
{
    c->arm_due = false;
    c->accept_due = false;
    c->pair_due = SRV_PAIR_NONE;
}

/** @brief The run's GRANT goes no more: a hold before a stop, or on another
 *         link, is none now.  @param c The controller. */
static void go_over(srv_node_t *c)
{
    c->go_due = false;
    c->go_dead = true;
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
    srv_tun_link(c->tun, up);
    srv_thr_link(c->thr, up);
    c->run_end_due = false;  /* a link's end ended the node's grant */
    go_over(c);
    c->info_read = false;
    c->info_ok = false;
    c->info_role = 0u;
    c->info_proto = 0u;
    c->info_board = 0u;
    c->have_frame = false;
    c->have_seq = false;
    c->events = 0u;
    c->fw_known = false;
    c->wr_op = 0u;
    c->ka_any = false;
    c->ka_off = false;
    drop_cards(c);
    c->safe_due = false;
    c->lang_sent = false;
    c->lang_none = false;
    c->who_sent = false;
    srv_asm_drop(&c->as);
    srv_win_stop(&c->wm);
    c->win_st = SRV_WINS_OWED;
    c->win_lost = false;
    c->rail_off_due = false;
    c->port_off_due = 0u;
    c->rail_on_due = false;
    c->port_on_due = 0u;
    c->mv_due = false;
    memset(c->src_due, 0, sizeof(c->src_due));
    c->off_wait = false;
    c->off_no = 0u;
    c->src_off_no = false;
    c->off_seen = 0u;
    c->off_late = 0u;
    c->off_tried = 0u;
    c->stop_wait = false;
    c->safe_wait = false;
    c->peaks_due = 0u;
    srv_node_cmd_drop(c);
    c->stall_due = false;
    c->pw_st = SRV_WINS_OWED;
    c->have_pw = false;
    c->lim_st = SRV_WINS_OWED;
    c->have_lim = false;
    c->bonded = false;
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
    drop_cards(c);
    c->have_seq = false;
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
    c->win_steps = 1u;
}

void srv_node_tun(srv_node_t *c, srv_tun_t *t)
{
    if (c != NULL) {
        c->tun = t;
    }
}

void srv_node_thr(srv_node_t *c, srv_thr_t *t)
{
    if (c != NULL) {
        c->thr = t;
    }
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

void srv_node_panel(srv_node_t *c, bool alive, bool stopped, uint32_t stop_seq)
{
    if (c == NULL) {
        return;
    }
    c->alive = alive;
    c->stopped = stopped;
    if (c->seq_known && stop_seq != c->stop_seq) {
        c->stop_due = true;
        c->stop_wait = false;   /* a new one goes at once */
        drop_cards(c);          /* a stop wins over an ARM owed */
        go_over(c);
    }
    c->stop_seq = stop_seq;
    c->seq_known = true;
    srv_tun_panel(c->tun, stopped || c->stop_due);
    srv_thr_panel(c->thr, stopped || c->stop_due);
    if (stopped || c->stop_due) {
        /* A stop drops every ON owed; the OFFs stay owed. */
        drop_cards(c);
        c->rail_on_due = false;
        c->port_on_due = 0u;
        c->mv_due = false;
        c->src_due[RCNODE_SSRC_PASS] = 0u;
        c->src_due[RCNODE_SSRC_BENCH] = 0u;
        srv_node_cmd_drop(c);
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
 * @brief The rail tripped: SAFE, the rail's OFF and every port's that is
 *        wanted or on owed, every ON and every card owed dropped
 *        (srv_node.h).
 * @param c The controller.
 * @param f The frame that showed the trip.
 */
static void trip(srv_node_t *c, const rcnode_srv_t *f)
{
    ++c->trips;
    drop_cards(c);           /* ARM, ACCEPT and the bench pair's card */
    c->safe_due = true;
    c->rail_on_due = false;
    c->port_on_due = 0u;
    c->mv_due = false;
    c->src_due[RCNODE_SSRC_PASS] = 0u;
    c->src_due[RCNODE_SSRC_BENCH] = 0u;
    srv_node_cmd_drop(c);
    c->rail_off_due = true;
    const uint16_t want = c->have_pw ? c->pw.want : (uint16_t)RCNODE_SPT_PORTS;
    c->port_off_due |= (uint16_t)((want | f->port_on | c->frame.port_on)
                                  & RCNODE_SPT_PORTS);
}

/**
 * @brief One STREAM notification: a frame or a STATUS taken once INFO was
 *        accepted.  Every STREAM packet but STATUS counts in lost by its
 *        seq, which the node numbers across SRV, SRV_PW, SRV_WIN and
 *        SRV_PASS.
 * @param c      The controller.
 * @param data   The bytes.
 * @param len    Their count.
 * @param off    The slice's offset in its notification (the event's h2).
 * @param note   The notification's number (the event's h3).
 * @param now_ms The arrival.
 */
static void take_stream(srv_node_t *c, const uint8_t *data, size_t len,
                        uint16_t off, uint16_t note, uint32_t now_ms)
{
    if (!c->info_ok) {
        ++c->unread;
        return;
    }
    const uint8_t *pkt = NULL;
    size_t n = 0u;
    if (!srv_asm_feed(&c->as, data, len, off, note, &pkt, &n)) {
        return;
    }
    if (srv_tun_feed(c->tun, pkt, n, now_ms)) {
        return;
    }
    rcnode_pkt_t p;
    rcnode_page_t pg;
    const bool page = n > 0u && pkt[0] == RCNODE_T_SRV_PAGE;
    if (page ? rcnode_dec_page(pkt, n, &pg) != RCNODE_OK
             : rcnode_decode(pkt, n, &p) != RCNODE_OK) {
        ++c->bad;
        return;
    }
    if (page) {
        p.hdr = pg.hdr;
    }
    if (page || p.hdr.type == RCNODE_T_SRV || p.hdr.type == RCNODE_T_SRV_PW
        || p.hdr.type == RCNODE_T_SRV_WIN || p.hdr.type == RCNODE_T_SRV_PASS
        || p.hdr.type == RCNODE_T_SRV_LIM) {
        /* These share the node's STREAM seq; STATUS counts its own, and
         * a packet of another role is no packet of this node's. */
        if (c->have_seq) {
            c->lost += rcnode_seq_lost(c->seq, p.hdr.seq);
        }
        c->seq = p.hdr.seq;
        c->have_seq = true;
    }
    if (page) {
        srv_thr_page(c->thr, &pg, now_ms);
        return;
    }
    if ((c->win_st == SRV_WINS_SENT || c->win_st == SRV_WINS_ON)
        && srv_win_take(&c->wm, &p, now_ms)) {
        if (p.hdr.type == RCNODE_T_SRV_WIN) {
            c->win_lost = false;
        }
        return;
    }
    if (p.hdr.type == RCNODE_T_SRV_PW) {
        c->pw = p.u.srv_pw;
        c->pw_ms = now_ms;
        c->have_pw = true;
        return;
    }
    if (p.hdr.type == RCNODE_T_SRV_LIM) {
        c->lim = p.u.srv_lim;
        c->lim_ms = now_ms;
        c->have_lim = true;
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
    if (c->have_frame && c->frame.tripped == 0u && p.u.srv.tripped != 0u) {
        trip(c, &p.u.srv);
    }
    c->frame = p.u.srv;
    c->frame_ms = now_ms;
    c->have_frame = true;
    srv_node_off_judge(c);
    c->events |= p.u.srv.events;
    c->ev_new |= p.u.srv.events;
    if ((p.u.srv.events & (RCNODE_SEV_STOP | RCNODE_SEV_KA_LOST
                           | RCNODE_SEV_IOMCU_LOST | RCNODE_SEV_STALL))
        != 0u) {
        ++c->node_errs;
    }
    c->live = srv_node_frame_live(&c->frame);
    ++c->frames;
}

void srv_node_event(srv_node_t *c, const bleu_evt_t *e, uint32_t now_ms)
{
    if (c != NULL && rnode_event(&c->core, e, now_ms)) {
        take_stream(c, e->data, e->len, e->h2, e->h3, now_ms);
    }
}

/**
 * @brief The write in flight ended.  A STOP, a SAFE or an ARM that did
 *        not reach the node (timed out, the link's drop) stays as the
 *        node's rules leave it: a STOP is owed again, a SAFE as well, each
 *        after SRV_OFF_RETRY_MS unless it timed out; an ARM is not.  An OFF (SRV_POWER OFF, SOURCE OFF) is owed again
 *        unless the node refused it (srv_node_off_failed()); an ON, SETMV,
 *        PEAKS or CMD is not.  A refused LANG gets no more on
 *        this link; a refused WINREP is a node without the stream, a
 *        timed-out one goes again.  A rate change on a running stream
 *        counts as sent once the node acknowledged it or refused it; one
 *        that timed out goes again.
 * @param c      The controller.
 * @param now_ms The clock.
 */
static void follow_write(srv_node_t *c, uint32_t now_ms)
{
    if (c->wr_op == 0u || c->b.wr == BLEU_WR_BUSY) {
        return;
    }
    const bool pw_off = c->wr_op == RCNODE_OP_SRV_POWER && c->wr_src == 0u;
    if (c->b.wr == BLEU_WR_OK) {
        srv_node_off_took(c, now_ms);
        if (c->wr_op == RCNODE_OP_LANG) {
            c->lang_sent = true;
            c->lang_was = c->lang_wr;
        } else if (c->wr_op == RCNODE_OP_SRV_WINREP) {
            if (c->win_st == SRV_WINS_SENT) {
                c->win_st = SRV_WINS_ON;
            }
            if (c->win_st == SRV_WINS_ON) {
                c->win_sent = (uint8_t)c->wr_what;
            }
        } else if (c->wr_op == RCNODE_OP_SRV_POWER && c->wr_src == 1u) {
            ++c->on_acks;
        } else if (c->wr_op == RCNODE_OP_SRV_CMD) {
            srv_node_cmd_took(c);
        } else if (c->wr_op == RCNODE_OP_SRV_PWREP && c->pw_st == SRV_WINS_SENT) {
            c->pw_st = SRV_WINS_ON;
        } else if (c->wr_op == RCNODE_OP_SRV_TRIP && c->lim_st == SRV_WINS_SENT) {
            c->lim_st = SRV_WINS_ON;
        }
    } else {
        /* A refused first WINREP or PWREP is an older node's answer, not a
         * failure. */
        const bool probe = ((c->wr_op == RCNODE_OP_SRV_WINREP
                             && c->win_st == SRV_WINS_SENT)
                            || (c->wr_op == RCNODE_OP_SRV_PWREP
                                && c->pw_st == SRV_WINS_SENT)
                            || (c->wr_op == RCNODE_OP_SRV_TRIP
                                && c->lim_st == SRV_WINS_SENT))
                           && c->b.wr_status != BLEU_STATUS_TIMEOUT
                           && c->b.wr_status != BLEU_STATUS_LOST;
        c->wr_failed += probe ? 0u : 1u;
        if (c->wr_op == RCNODE_OP_SRV_STOP) {
            /* One pressed while this was in flight goes at once. */
            c->stop_wait = !c->stop_due
                           && c->b.wr_status != BLEU_STATUS_TIMEOUT;
            c->stop_due = true;
            c->stop_ms = now_ms;
        } else if (c->wr_op == RCNODE_OP_SRV_SAFE) {
            c->safe_wait = !c->safe_due
                           && c->b.wr_status != BLEU_STATUS_TIMEOUT;
            c->safe_due = true;
            c->safe_ms = now_ms;
        } else if (c->wr_op == RCNODE_OP_SRV_WHO) {
            c->who_sent = c->b.wr_status != BLEU_STATUS_TIMEOUT;
        } else if (c->wr_op == RCNODE_OP_SRV_GRANT) {
            c->go_due = !c->go_dead;    /* the same bytes: a word if it came */
        } else if (pw_off || (c->wr_op == RCNODE_OP_SRV_SOURCE
                              && c->wr_src == 0xFFu)) {
            srv_node_off_failed(c, now_ms);
        } else if (c->wr_op == RCNODE_OP_SRV_WINREP && c->win_st == SRV_WINS_SENT) {
            /* Refused: a node built before the stream.  Timed out: again. */
            c->win_st = c->b.wr_status == BLEU_STATUS_TIMEOUT ? SRV_WINS_OWED
                                                               : SRV_WINS_NONE;
            srv_win_stop(&c->wm);
        } else if (c->wr_op == RCNODE_OP_SRV_PWREP && c->pw_st == SRV_WINS_SENT) {
            c->pw_st = c->b.wr_status == BLEU_STATUS_TIMEOUT ? SRV_WINS_OWED
                                                              : SRV_WINS_NONE;
        } else if (c->wr_op == RCNODE_OP_SRV_TRIP && c->lim_st == SRV_WINS_SENT) {
            /* Refused: a node built before the limits. */
            c->lim_st = c->b.wr_status == BLEU_STATUS_TIMEOUT ? SRV_WINS_OWED
                                                               : SRV_WINS_NONE;
        } else if (c->wr_op == RCNODE_OP_SRV_WINREP && c->win_st == SRV_WINS_ON
                   && c->b.wr_status != BLEU_STATUS_TIMEOUT
                   && c->b.wr_status != BLEU_STATUS_LOST) {
            /* A rate change the streaming node refuses goes no more; one
             * that timed out leaves win_sent as it was: owed again. */
            c->win_sent = (uint8_t)c->wr_what;
        } else if (c->wr_op == RCNODE_OP_LANG
                   && c->b.wr_status != BLEU_STATUS_LOST) {
            c->lang_none = true;
        }
    }
    if (c->wr_op == RCNODE_OP_SRV_TUN) {
        srv_tun_written(c->tun, c->b.wr == BLEU_WR_OK, c->b.wr_status, now_ms);
    }
    if (srv_thr_owns(c->thr, c->wr_op)) {
        srv_thr_written(c->thr, c->b.wr == BLEU_WR_OK, c->b.wr_status, now_ms);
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
    const uint8_t arg = w->op == RCNODE_OP_SRV_POWER ? w->pw_on
                        : w->op == RCNODE_OP_SRV_SOURCE ? w->src
                        : w->op == RCNODE_OP_SRV_TRIP ? w->trip_ch : 0u;
    if (!c->bonded && rcnode_srv_bond_class(w->op, arg) != RCNODE_BOND_ALWAYS) {
        return false;   /* only a bonded link carries the panel's own */
    }
    if (!rnode_send(&c->core, w, now_ms)) {
        return false;
    }
    c->wr_op = w->op;
    c->wr_what = 0u;
    c->wr_src = 0u;
    return true;
}

/**
 * @brief The tunnel's write in a KEEPALIVE's place, with its flags and
 *        clock, while the stream runs (the node takes it as SRV_KAT).
 * @param c      The controller.
 * @param w      The KEEPALIVE that would go.
 * @param now_ms The clock.
 * @return true when a SRV_TUN went to the central.
 */
static bool tun_send(srv_node_t *c, const rcnode_ctl_t *w, uint32_t now_ms)
{
    const uint16_t len = c->win_st == SRV_WINS_ON && c->bonded
                             ? srv_tun_build(c->tun, w->ka, w->ka_ms, c->b.mtu,
                                           now_ms) : 0u;
    if (len == 0u || !bleu_send_ext(&c->b, len, now_ms)) {
        return false;
    }
    srv_tun_sent(c->tun, now_ms);
    c->wr_op = RCNODE_OP_SRV_TUN;
    return true;
}

/**
 * @brief The lowest bit of a mask.
 * @param m The mask, not 0.  @return Its lowest bit.
 */
static uint16_t low_bit(uint16_t m)
{
    return (uint16_t)(m & (uint16_t)(~m + 1u));
}

static void drop_bonded(srv_node_t *c);

/**
 * @brief An OFF owed: the rail's, a port's, a SOURCE OFF; one a call.
 * @param c      The controller.
 * @param now_ms The clock.
 * @return true when one went to the central.
 */
static bool off_due(srv_node_t *c, uint32_t now_ms)
{
    const uint32_t bits = srv_node_off_next(c);
    if (bits == 0u) {
        return false;
    }
    const bool rail = (bits & ~((1u << (2u * RCNODE_SRV_CH)) - 1u)) != 0u;
    const uint16_t ports = (uint16_t)(bits & RCNODE_SPT_PORTS);
    rcnode_ctl_t w;
    memset(&w, 0, sizeof(w));
    if (rail || ports != 0u) {
        w.op = RCNODE_OP_SRV_POWER;
        w.pw_what = rail ? (uint16_t)RCNODE_SPT_RAIL : ports;
    } else {
        w.op = RCNODE_OP_SRV_SOURCE;
        w.src = RCNODE_SSRC_OFF;
        w.src_mask = c->src_due[RCNODE_SSRC_OFF];
    }
    if (!send(c, &w, now_ms)) {
        return false;
    }
    const bool power = w.op == RCNODE_OP_SRV_POWER;
    c->wr_what = power ? w.pw_what : w.src_mask;
    c->wr_src = power ? 0u : 0xFFu;   /* an OFF: owed again on a failure */
    srv_node_off_sent(c, bits);
    ++c->chan_writes;
    return true;
}

/**
 * @brief Whether a channel write other than an OFF is owed and may go now.
 * @param c      The controller.
 * @param now_ms The clock.
 * @return true when one is.
 */
static bool chan_ready(const srv_node_t *c, uint32_t now_ms)
{
    if (c->win_st == SRV_WINS_OWED || c->rail_on_due || c->port_on_due != 0u
        || (c->pw_want && c->pw_st == SRV_WINS_OWED)
        || (c->pw_st == SRV_WINS_ON && c->lim_st == SRV_WINS_OWED)) {
        return true;
    }
    if (c->win_st != SRV_WINS_ON) {
        return false;
    }
    const bool cmd = c->cmd_due && (uint32_t)(now_ms - c->cmd_sent_ms) >= SRV_CMD_MS;
    return c->win_sent != c->win_steps || c->mv_due || c->src_due[RCNODE_SSRC_PASS] != 0u
           || c->src_due[RCNODE_SSRC_BENCH] != 0u || c->peaks_due != 0u || c->stall_due
           || cmd;
}

/**
 * @brief The next channel write but an OFF, in its order: WINREP, PWREP,
 *        rail ON, port ON, SETMV, SOURCE, PEAKS, CMD.  A CMD older than
 *        RCNODE_CMD_STALE_MS is dropped instead.
 * @param c      The controller.
 * @param now_ms The clock.
 * @return true when one went to the central.
 */
static bool chan_due(srv_node_t *c, uint32_t now_ms)
{
    rcnode_ctl_t w;
    memset(&w, 0, sizeof(w));
    if (c->win_st == SRV_WINS_OWED
        || (c->win_st == SRV_WINS_ON && c->win_sent != c->win_steps)) {
        w.op = RCNODE_OP_SRV_WINREP;
        w.win = c->win_steps;
        if (!send(c, &w, now_ms)) {
            return false;
        }
        if (c->win_st == SRV_WINS_OWED) {
            /* The node streams from its write: packets that come before
             * the write's answer count. */
            c->win_st = SRV_WINS_SENT;
            srv_win_expect(&c->wm, now_ms);
        }
        c->wr_what = w.win;   /* win_sent once the node answered */
        return true;
    }
    if (c->pw_want && c->pw_st == SRV_WINS_OWED) {
        w.op = RCNODE_OP_SRV_PWREP;
        if (!send(c, &w, now_ms)) {
            return false;
        }
        c->pw_st = SRV_WINS_SENT;
        return true;
    }
    if (c->pw_st == SRV_WINS_ON && c->lim_st == SRV_WINS_OWED) {
        /* The limits' report alone: the panel writes no limit. */
        w.op = RCNODE_OP_SRV_TRIP;
        w.trip_ch = RCNODE_TRIP_REPORT;
        if (!send(c, &w, now_ms)) {
            return false;
        }
        c->lim_st = SRV_WINS_SENT;
        return true;
    }
    /* SETMV, SOURCE, PEAKS and CMD only with the stream running. */
    const bool on = c->win_st == SRV_WINS_ON;
    if (c->rail_on_due || c->port_on_due != 0u) {
        w.op = RCNODE_OP_SRV_POWER;
        w.pw_on = 1u;
        w.pw_what = c->rail_on_due ? (uint16_t)RCNODE_SPT_RAIL : low_bit(c->port_on_due);
        if (!send(c, &w, now_ms)) {
            return false;
        }
        c->wr_src = 1u;   /* an ON: sent once */
        if (c->rail_on_due) {
            c->rail_on_due = false;
        } else {
            c->port_on_due &= (uint16_t)~w.pw_what;
        }
    } else if (on && c->mv_due) {
        w.op = RCNODE_OP_SRV_SETMV;
        w.mv = c->mv;
        w.mv_flags = c->mv_hold ? RCNODE_SMV_HOLD : 0u;
        if (!send(c, &w, now_ms)) {
            return false;
        }
        c->mv_due = false;
    } else if (on && (c->src_due[RCNODE_SSRC_PASS] != 0u || c->src_due[RCNODE_SSRC_BENCH] != 0u)) {
        w.op = RCNODE_OP_SRV_SOURCE;
        w.src = c->src_due[RCNODE_SSRC_PASS] != 0u ? RCNODE_SSRC_PASS : RCNODE_SSRC_BENCH;
        w.src_mask = c->src_due[w.src];
        if (!send(c, &w, now_ms)) {
            return false;
        }
        c->src_due[w.src] = 0u;
    } else if (on && c->peaks_due != 0u) {
        w.op = RCNODE_OP_SRV_PEAKS;
        w.peaks = c->peaks_due;
        if (!send(c, &w, now_ms)) {
            return false;
        }
        c->peaks_due = 0u;
    } else if (on && c->stall_due) {
        w.op = RCNODE_OP_SRV_STALL;
        w.stall_mask = c->stall_mask;
        w.stall_ma = c->stall_ma;
        w.stall_wins = c->stall_wins;
        if (!send(c, &w, now_ms)) {
            return false;
        }
        c->stall_due = false;
    } else if (on && c->cmd_due && (uint32_t)(now_ms - c->cmd_sent_ms) >= SRV_CMD_MS) {
        c->cmd_due = false;
        if ((uint32_t)(now_ms - c->cmd_at) >= RCNODE_CMD_STALE_MS) {
            return false;   /* stale: the node takes one younger only */
        }
        w.op = RCNODE_OP_SRV_CMD;
        memcpy(w.cmd, c->cmd, sizeof(w.cmd));
        if (!send(c, &w, now_ms)) {
            c->cmd_due = true;
            return false;
        }
        srv_node_cmd_sent(c, now_ms);
    } else {
        return false;
    }
    ++c->chan_writes;
    return true;
}

/**
 * @brief The run's THROTTLE or BENCH subscription, as srv_thr_build()
 *        picks it.
 * @param c      The controller.
 * @param w      Room for the write.
 * @param now_ms The clock.
 * @return true when one went to the central.
 */
static bool thr_send(srv_node_t *c, rcnode_ctl_t *w, uint32_t now_ms)
{
    if (!srv_thr_build(c->thr, now_ms, w) || !send(c, w, now_ms)) {
        return false;
    }
    srv_thr_sent(c->thr, w, now_ms);
    return true;
}

/**
 * @brief Whether a STOP or a SAFE that failed waits for its next try.
 * @param wait   Its flag, cleared once SRV_OFF_RETRY_MS are over.
 * @param at_ms  When it failed.
 * @param now_ms The clock.
 * @return true while it does.
 */
static bool retry_waits(bool *wait, uint32_t at_ms, uint32_t now_ms)
{
    if (*wait && (uint32_t)(now_ms - at_ms) >= SRV_OFF_RETRY_MS) {
        *wait = false;
    }
    return *wait;
}

/**
 * @brief The KEEPALIVE: with the stream it carries the clock (KAT), and the
 *        tunnel's write goes in its place.
 * @param c      The controller.
 * @param stop   With the STOP flag.
 * @param now_ms The clock.
 * @return true when one went to the central.
 */
static bool ka_send(srv_node_t *c, bool stop, uint32_t now_ms)
{
    rcnode_ctl_t w;
    memset(&w, 0, sizeof(w));
    const uint16_t clock = (uint16_t)now_ms;
    w.op = c->win_st == SRV_WINS_ON ? RCNODE_OP_SRV_KAT : RCNODE_OP_SRV_KA;
    w.ka = stop ? RCNODE_KA_STOP : 0u;
    w.ka_ms = clock != 0u ? clock : 1u;   /* 0 is no echo on the node */
    if (!tun_send(c, &w, now_ms) && !send(c, &w, now_ms)) {
        return false;
    }
    c->ka_any = true;
    c->t_ka = now_ms;
    c->ka_off = srv_node_off_next(c) != 0u;
    c->ka_stop_last = stop;
    ++c->kas;
    c->ka_stops += stop ? 1u : 0u;
    return true;
}

/**
 * @brief The write due now, in its order: STOP, SAFE, an OFF (rail,
 *        port, SOURCE OFF) with a KEEPALIVE between two of them
 *        (srv_node_off_ka_ms()), the run's THROTTLE due after another write
 *        (srv_thr_first()), a KEEPALIVE (KAT with the stream), a run's end,
 *        the run's THROTTLE or SUB,
 *        ACCEPT, ARM, the channel writes (chan_due()), LANG.  None without
 *        a node whose INFO stands, or with a write in flight.  On a link
 *        without a bond every write that needs one is dropped first
 *        (drop_bonded()), so none is owed in front of the others.
 * @param c      The controller.
 * @param now_ms The clock.
 * @return true when one went to the central.
 */
static bool write_due(srv_node_t *c, uint32_t now_ms)
{
    if (!c->info_ok || c->wr_op != 0u || !bleu_can_send(&c->b)) {
        return false;
    }
    if (!c->bonded) {
        /* No write that needs a bond stays owed on a link without one: it
         * would be refused and hold STOP, SAFE, the OFFs and the
         * KEEPALIVE behind it.  A run's end goes with it: the node ends
         * the grant on the link's end and after 30000ms of SAFE. */
        drop_bonded(c);
    }
    rcnode_ctl_t w;
    memset(&w, 0, sizeof(w));
    if (c->stop_due && !retry_waits(&c->stop_wait, c->stop_ms, now_ms)) {
        w.op = RCNODE_OP_SRV_STOP;
        if (send(c, &w, now_ms)) {
            c->stop_due = false;
            ++c->stops;
            return true;
        }
        return false;
    }
    /* While a STOP waits for its retry the OFFs have their turn, no SAFE:
     * a STOP holds it. */
    if (c->safe_due && !c->stop_due
        && !retry_waits(&c->safe_wait, c->safe_ms, now_ms)) {
        w.op = RCNODE_OP_SRV_SAFE;
        if (send(c, &w, now_ms)) {
            c->safe_due = false;
            ++c->safes;
            return true;
        }
        return false;
    }
    /* A STOP or a SAFE that waits lets the OFFs pass, and a KEEPALIVE with
     * the STOP flag: a write sent in the 20ms holds the retry back by its
     * own length.  One without it would keep a node ARMED that is to be
     * SAFE: it stays back, and the node stops by itself at 300ms. */
    const bool owed = c->stop_due || c->safe_due;
    const bool ka_stop = c->stopped || c->stop_due;
    /* An OFF that waits for its retry lets the KEEPALIVE and THROTTLE pass,
     * no ARM, ACCEPT or channel write: the OFF came first. */
    const bool off_waits = srv_node_off_waits(c, now_ms);
    const uint32_t ka_age = (uint32_t)(now_ms - c->t_ka);
    const bool ka_may = c->alive && (!c->safe_due || ka_stop);
    /* OFFs in a row would age the KEEPALIVE past the node's 300ms: one goes
     * between, never two, so no OFF waits longer than for one of them,
     * also while a STOP that fails takes its own turns. */
    if (!off_waits && ka_may && c->ka_any && !c->ka_off
        && ka_age >= srv_node_off_ka_ms(c)) {
        return ka_send(c, ka_stop, now_ms);
    }
    if (!off_waits && off_due(c, now_ms)) {
        return true;
    }
    /* A THROTTLE due after another write goes now: one write at most
     * between two, on a link of 60ms writes 120ms, under the node's
     * 150ms (srv_thr_first()). */
    if (c->alive && c->bonded && !owed && srv_thr_first(c->thr, now_ms)) {
        return thr_send(c, &w, now_ms);
    }
    if ((c->arm_due || c->pair_due == SRV_PAIR_ARM) && !stream_lets_arm(c, now_ms)) {
        /* The stream went stale while the ARM waited: it goes no more. */
        c->arm_due = false;
        c->pair_due = c->pair_due == SRV_PAIR_ARM ? SRV_PAIR_NONE : c->pair_due;
        ++c->arm_refused;
        c->arm_why = SRV_ARM_NO_NODE;
    }
    const bool arm_ready = (c->arm_due || c->accept_due
                            || c->pair_due != SRV_PAIR_NONE)
                           && c->alive && !c->stopped && c->bonded
                           && !off_waits && !owed && fresh(c, now_ms);
    /* One card a write: the pair's first, the latest ask in each. */
    const bool accept = c->pair_due == SRV_PAIR_ACCEPT
                        || (c->pair_due == SRV_PAIR_NONE && c->accept_due);
    const bool lang_ready = !owed && !c->lang_none
                            && (!c->lang_sent || c->lang_was != c->cfg.lang);
    const bool chan = c->alive && !off_waits && !owed && chan_ready(c, now_ms);
    /* SRV_THR and SRV_SUB are a bonded link's own (RCNODE_BOND_PANEL). */
    const bool thr = c->alive && c->bonded && !owed && srv_thr_due(c->thr, now_ms);
    const bool go = c->go.run != 0u && !c->go_dead && c->alive && !c->stopped
                    && c->bonded && !owed
                    && (c->go_due
                        || (c->go.word != c->go_word
                            && (uint32_t)(now_ms - c->go_ms) >= SRV_GO_EVERY_MS));
    /* A slow link answers each write in 50ms or more, so a KEEPALIVE is
     * due at every completion; an ARM or LANG owed goes between them
     * while the last one is young and said what the panel now says. */
    const bool ka_young = c->ka_any && ka_age < SRV_KA_SLACK_MS
                          && c->ka_stop_last == ka_stop;
    const bool ka_due = !c->ka_any || ka_age >= SRV_KA_MS;
    if (ka_may && ka_due
        && !((arm_ready || lang_ready || chan || thr || go) && ka_young)) {
        return ka_send(c, ka_stop, now_ms);
    }
    if (c->run_end_due && !owed) {
        /* A bonded link's own write: after STOP, SAFE, the OFFs and the
         * KEEPALIVE, never in their way. */
        w.op = RCNODE_OP_SRV_RUN;
        w.run_on = 0u;
        w.arm = 0u;
        if (send(c, &w, now_ms)) {
            c->run_end_due = false;
            ++c->run_ends;
            return true;
        }
        return false;
    }
    if (go) {
        /* Before the run's ARM, ONs and set points, after the end of the
         * run before it. */
        w.op = RCNODE_OP_SRV_GRANT;
        w.run = c->go.run;
        w.run_port = c->go.port;
        w.arm = c->go.roles;
        memcpy(w.run_mv, c->go.mv, sizeof(w.run_mv));
        if (send(c, &w, now_ms)) {
            c->go_due = false;
            c->go_ms = now_ms;
            c->go_word = c->go.word;
            ++c->goes;
            return true;
        }
        return false;
    }
    /* The run's THROTTLE and its BENCH subscription (srv_thr.h). */
    if (thr && thr_send(c, &w, now_ms)) {
        return true;
    }
    if (arm_ready && accept) {
        /* SRV_ACCEPT: one byte, sent as the op (link protocol 4.47). */
        static const uint8_t k_accept[1] = { RCNODE_OP_SRV_ACCEPT };
        if (!bleu_can_send(&c->b) || !bleu_send(&c->b, k_accept, 1u, now_ms)) {
            return false;
        }
        c->wr_op = RCNODE_OP_SRV_ACCEPT;
        c->wr_what = 0u;
        c->wr_src = 0u;
        if (c->pair_due == SRV_PAIR_ACCEPT) {
            c->pair_due = SRV_PAIR_NONE;
        } else {
            c->accept_due = false;
        }
        ++c->accepts;
        return true;
    }
    if (arm_ready && stream_lets_arm(c, now_ms)) {
        const bool own = c->pair_due == SRV_PAIR_ARM;
        const uint16_t roles = own ? c->pair_roles : c->arm_roles;
        /* A run's ARM: the node's card once, its grant after. */
        w.op = c->run_scope ? RCNODE_OP_SRV_RUN : RCNODE_OP_SRV_ARM;
        w.run_on = c->run_scope ? RCNODE_RUN_BEGIN : 0u;
        w.arm = roles != 0u ? roles : (uint16_t)SRV_ARM_ALL;
        if (c->run_scope && c->go.run != 0u) {
            w.run_on = RCNODE_RUN_GRANTED;  /* the node judges it */
            w.run = c->go.run;
            w.arm = 0u;
        }
        if (send(c, &w, now_ms)) {
            if (own) {
                c->pair_due = SRV_PAIR_NONE;
            } else {
                c->arm_due = false;
            }
            ++c->arms;
            return true;
        }
        return false;
    }
    if (chan && chan_due(c, now_ms)) {
        return true;
    }
    /* The name, once a link, to a node that shows it. */
    if (!owed && c->bonded && !c->who_sent && c->cfg.who[0] != '\0'
        && fresh(c, now_ms) && (c->frame.flags & RCNODE_SF_RUN_FREE) != 0u) {
        w.op = RCNODE_OP_SRV_WHO;
        memcpy(w.name, c->cfg.who, sizeof(w.name));
        c->who_sent = send(c, &w, now_ms);
        return c->who_sent;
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
    /* The gap first: a command answered late does not excuse it. */
    srv_node_cmd_watch(c, now_ms);
    follow_write(c, now_ms);
    srv_node_off_watch(c, now_ms);
    srv_tun_tick(c->tun, now_ms);
    if (c->live && c->have_frame
        && (uint32_t)(now_ms - c->frame_ms) >= SRV_STALE_MS) {
        lose(c);
    }
    /* REMOTE SERVO NODE LOST WHILE ARMED: the stream stalled for T_ka. */
    const bool armed_frame = c->have_frame && c->frame.arm != RCNODE_SRV_SAFE
                             && c->frame.arm != RCNODE_SRV_ARM_ASK;
    if (c->win_st == SRV_WINS_ON && armed_frame && !c->win_lost
        && srv_win_age(&c->wm, now_ms) >= SRV_WIN_STALE_MS) {
        c->win_lost = true;
        lose(c);
    }
    if (rnode_step(&c->core, now_ms, armed, out)) {
        srv_thr_other(c->thr);   /* the core's read holds the link too */
        return true;
    }
    if (write_due(c, now_ms)) {
        if (!srv_thr_owns(c->thr, c->wr_op)) {
            srv_thr_other(c->thr);
        }
        return bleu_step(&c->b, now_ms, out);
    }
    return false;
}

srv_arm_t srv_node_arm(srv_node_t *c, uint32_t now_ms)
{
    return srv_node_arm_roles(c, SRV_ARM_ALL, now_ms);
}

/**
 * @brief Whether an ARM or an ACCEPT may be owed now.
 * @param c      The controller.
 * @param now_ms The clock.
 * @return SRV_ARM_OK, or why not, counted in arm_refused.
 */
static srv_arm_t arm_check(srv_node_t *c, uint32_t now_ms)
{
    srv_arm_t why = SRV_ARM_OK;
    if (c->off_late != 0u) {
        why = SRV_ARM_OFF_LATE;
    } else if (!fresh(c, now_ms) || !stream_lets_arm(c, now_ms)) {
        why = SRV_ARM_NO_NODE;
    } else if (c->stopped || c->stop_due) {
        why = SRV_ARM_STOPPED;
    } else if (!c->alive) {
        why = SRV_ARM_DEAD;
    } else if (!c->bonded) {
        why = SRV_ARM_UNBONDED;
    }
    if (why != SRV_ARM_OK) {
        ++c->arm_refused;
        c->arm_why = why;
    }
    return why;
}

srv_arm_t srv_node_arm_roles(srv_node_t *c, uint16_t roles, uint32_t now_ms)
{
    return srv_node_arm_run(c, roles, false, now_ms);
}

srv_arm_t srv_node_arm_run(srv_node_t *c, uint16_t roles, bool board4,
                           uint32_t now_ms)
{
    if (c == NULL || roles == 0u) {
        return SRV_ARM_NO_NODE;
    }
    const srv_arm_t why = arm_check(c, now_ms);
    if (why == SRV_ARM_OK) {
        c->arm_due = true;
        c->accept_due = false;   /* the later card replaces the earlier */
        c->arm_roles = roles;
        c->arm_board4 = board4;
        ++c->arm_asks;
    }
    return why;
}

srv_arm_t srv_node_accept(srv_node_t *c, uint32_t now_ms)
{
    if (c == NULL) {
        return SRV_ARM_NO_NODE;
    }
    const srv_arm_t why = arm_check(c, now_ms);
    if (why == SRV_ARM_OK) {
        c->accept_due = true;
        c->arm_due = false;      /* the later card replaces the earlier */
        ++c->accept_asks;
    }
    return why;
}

void srv_node_run_scope(srv_node_t *c, bool on)
{
    if (c == NULL || c->run_scope == on) {
        return;
    }
    c->run_scope = on;
    /* A run's end is a bonded link's write (RCNODE_BOND_PANEL). */
    if (!on && c->linked && c->bonded) {
        c->run_end_due = true;
    }
}

void srv_node_run_go(srv_node_t *c, const srv_go_t *go)
{
    if (c == NULL || go == NULL) {
        return;
    }
    if (go->run == c->go.run) {
        c->go.word = go->word;
        return;
    }
    /* A run's end is a bonded link's write; it goes before the next one's
     * grant, also where the row's scope stands on. */
    c->run_end_due = c->run_end_due
                     || (c->go.run != 0u && c->linked && c->bonded);
    c->go = *go;
    c->go_dead = !c->linked || !c->bonded || c->stopped || c->stop_due;
    c->go_due = go->run != 0u && !c->go_dead;
}

srv_arm_t srv_node_pair_card(srv_node_t *c, srv_pair_due_t card,
                             uint16_t roles, uint32_t now_ms)
{
    if (c == NULL || card == SRV_PAIR_NONE
        || (card == SRV_PAIR_ARM && roles == 0u)) {
        return SRV_ARM_NO_NODE;
    }
    const srv_arm_t why = arm_check(c, now_ms);
    if (why == SRV_ARM_OK) {
        c->pair_due = card;
        c->pair_roles = roles;
    }
    return why;
}

uint8_t srv_node_take_events(srv_node_t *c)
{
    if (c == NULL) {
        return 0u;
    }
    const uint8_t ev = c->ev_new;
    c->ev_new = 0u;
    return ev;
}

bool srv_node_safe(srv_node_t *c)
{
    if (c == NULL) {
        return false;
    }
    ++c->safe_asks;
    drop_cards(c);           /* SAFE closes the card on the node */
    c->rail_on_due = false;  /* and drops every ON owed */
    c->port_on_due = 0u;
    srv_node_cmd_drop(c);    /* and the BENCH command owed */
    if (!rnode_on(&c->core) || !c->linked || !c->info_ok) {
        return false;
    }
    c->safe_due = true;
    c->safe_wait = false;    /* a new one goes at once */
    return true;
}

/**
 * @brief Drop every write owed that needs a bond: the cards, the ONs, the
 *        set point, PASS and BENCH sources, peaks, the command, the stall
 *        rule and a run's end.  The OFFs stay owed.
 * @param c The controller.
 */
static void drop_bonded(srv_node_t *c)
{
    drop_cards(c);
    c->rail_on_due = false;
    c->port_on_due = 0u;
    c->mv_due = false;
    c->src_due[RCNODE_SSRC_PASS] = 0u;
    c->src_due[RCNODE_SSRC_BENCH] = 0u;
    c->peaks_due = 0u;
    srv_node_cmd_drop(c);
    c->stall_due = false;
    c->run_end_due = false;
    go_over(c);
}

void srv_node_bonded(srv_node_t *c, bool on)
{
    if (c == NULL) {
        return;
    }
    if (c->bonded && !on) {
        srv_node_cmd_unbonded(c);   /* before the drop ends its watch */
        drop_bonded(c);
    }
    if (c->bonded != on) {
        /* The throttle's writer starts anew with the bond: nothing of it
         * is owed on a link without one, its seq and SUB begin again on
         * the bonded link. */
        srv_thr_link(c->thr, on);
    }
    c->bonded = on;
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
    /* WAITING too: each try links for a moment before the node says it. */
    if (((srv_link_t)l == SRV_LINK_CONNECTING || (srv_link_t)l == SRV_LINK_WAITING)
        && c->b.err == BLEU_ERR_LOST
        && c->b.err_status == (uint16_t)RCNODE_DISC_TAKEN) {
        return SRV_LINK_TAKEN;
    }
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
    out->stops = c->stop_seq;
    out->ka_flowing = c->linked && c->ka_any
                      && (uint32_t)(now_ms - c->t_ka) < 3u * SRV_KA_MS;
    out->arm_refused = (uint16_t)c->arm_refused;
    out->arm_why = (uint8_t)c->arm_why;
    out->events = c->linked ? c->events : 0u;
    out->fw_known = c->fw_known && c->linked;
    memcpy(out->fw, c->fw, sizeof(out->fw));
    out->win_st = (uint8_t)c->win_st;
    out->win_steps = c->win_sent == 2u ? 2u : 1u;
    out->win_fresh = srv_win_fresh(&c->wm, now_ms);
    out->win_age_ms = srv_win_age(&c->wm, now_ms);
    out->w = c->wm;
    out->pw_st = (uint8_t)c->pw_st;
    out->pw_fresh = srv_node_up(c) && c->have_pw
                    && (uint32_t)(now_ms - c->pw_ms) < SRV_STALE_MS;
    if (out->pw_fresh) {
        out->pw = c->pw;
    }
    out->lim_fresh = srv_node_up(c) && c->have_lim
                     && (uint32_t)(now_ms - c->lim_ms) < SRV_LIM_STALE_MS;
    if (out->lim_fresh) {
        out->lim = c->lim;
    }
    out->trips = c->trips;
    out->node_errs = c->node_errs;
    out->safe_asks = c->safe_asks;
    out->cmd_gaps = c->cmd_gaps;
    srv_node_view_off(c, out);
    out->src_late = srv_node_src_late(c);
    out->bond_held = srv_node_bond_held(c);
}
