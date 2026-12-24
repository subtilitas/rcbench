/**
 * @file
 * @brief The angle node's controller on the panel (ang_node.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "ang_node.h"

#include <stddef.h>
#include <string.h>

#include "hinge.h"

_Static_assert(RCNODE_INFO_LEN <= BLEU_PARAM_MAX, "INFO is kept whole");
_Static_assert(RCNODE_STATUS_LEN <= BLEU_EVT_DATA,
               "a STATUS comes in one event");
_Static_assert(RCNODE_ANG_LEN <= BLEU_EVT_DATA, "a frame comes in one event");
_Static_assert(RCNODE_CTL_MAX <= BLEU_WRITE_MAX, "a CONTROL write is one write");
_Static_assert(ANG_BLE_OWNER < BLEU_OWNER_MAX, "the owner fits a token");

_Static_assert(offsetof(ang_node_t, core) == 0u, "the core comes first");
_Static_assert((int)ANG_LINK_WAITING == (int)RNODE_LINK_WAITING
               && (int)ANG_LINK_WRONG == (int)RNODE_LINK_INFO,
               "the core's link states are the angle node's");
_Static_assert((int)ANG_SCAN_NOT_READY == (int)RNODE_SCAN_NOT_READY,
               "the core's scan answers are the angle node's");

/** @brief A full turn, 0.01°. */
#define TURN_CDEG 36000

/** @brief The controller of a core: the core is its first member.
 *  @param r The core.  @return The controller. */
static ang_node_t *of(rnode_ctl_t *r)
{
    return (ang_node_t *)r;
}

/**
 * @brief What a new link starts with, and a link's end: INFO unread,
 *        nothing written, no battery.  The last frame and the zero stay:
 *        they are the same node's, and the frame goes stale on its own.
 *        A ZERO the link's end cut in flight is owed again, for the next
 *        link.
 * @param r  The core.
 * @param up Whether the link came up or went down: both start over.
 */
static void link_reset(rnode_ctl_t *r, bool up)
{
    (void)up;
    ang_node_t *c = of(r);
    c->zero_due = c->zero_due || (c->zeroed && c->wr_op == RCNODE_OP_ZERO);
    c->zero_none = false;   /* the node may come back on new firmware */
    c->link_frame = false;  /* the node may have restarted: warm again */
    c->zref_was = false;
    c->info_read = false;
    c->info_ok = false;
    c->info_role = 0u;
    c->info_proto = 0u;
    c->info_board = 0u;
    c->wr_op = 0u;
    c->wr_any = false;
    c->bat_known = false;
    c->len_sent = ANG_LEN_UNSENT;
    c->len_none = false;
    c->unbind_due = false;
    /* The next frame seeds the model's filter, as a connect does the
     * IMU's. */
    imu_reseed(&c->m);
    ncl_link(&c->nc);
}

/**
 * @brief INFO taken: accepted when it names the protocol, the angle role
 *        and a board with the role: the 1.85, the 1.69, or the C6-1.47,
 *        discontinued, whose nodes in use send the same frames.
 * @param r      The core.
 * @param i      INFO.
 * @param match  It names RCNODE_PROTO and RCNODE_ROLE_ANGLE.
 * @param now_ms The clock.
 * @return Whether INFO is accepted.
 */
static bool info(rnode_ctl_t *r, const rcnode_info_t *i, bool match,
                 uint32_t now_ms)
{
    (void)r;
    (void)now_ms;
    return match && (i->board == RCNODE_BOARD_WS185
                     || i->board == RCNODE_BOARD_WS169
                     || i->board == RCNODE_BOARD_C6147);
}

/**
 * @brief Another node, or none: the last frame and the zero go.
 * @param r The core.
 */
static void forget(rnode_ctl_t *r)
{
    ang_node_t *c = of(r);
    /* Another node, or none, is another source: a zero RUDDER took on the
     * one before goes, whether or not the node's own zero was set. */
    ++c->zero_gen;
    c->have_frame = false;
    c->zeroed = false;
    c->zero_due = false;
    imu_init(&c->m);
    imu_set_filter(&c->m, c->cfg.filter);
    c->m_seen = false;
    c->steep_was = 0u;
}

/**
 * @brief A bind or a new address: the last frame and the zero go.
 * @param r    The core.
 * @param same The address is the one bound before; the same.
 */
static void rebind(rnode_ctl_t *r, bool same)
{
    (void)same;
    forget(r);
}

/** @brief The angle role's handler. */
static const rnode_role_t k_role = {
    .role = RCNODE_ROLE_ANGLE,
    .owner = ANG_BLE_OWNER,
    .scan = RNODE_SCAN_MAKER,
    .edge = link_reset,
    .info = info,
    .rebind = rebind,
    .off = forget,
};

void ang_node_init(ang_node_t *c)
{
    if (c == NULL) {
        return;
    }
    memset(c, 0, sizeof(*c));
    c->len_sent = ANG_LEN_UNSENT;
    imu_init(&c->m);
    rnode_init(&c->core, &k_role);
}

void ang_node_config(ang_node_t *c, const ang_cfg_t *cfg, uint32_t now_ms)
{
    if (c == NULL || cfg == NULL) {
        return;
    }
    const ang_cfg_t was = c->cfg;
    c->cfg = *cfg;
    c->cfg.filter = imu_filter_clamp(cfg->filter);
    imu_set_filter(&c->m, c->cfg.filter);
    const rnode_cfg_t t = {
        .en = c->cfg.en, .was_en = was.en,
        .addr = c->cfg.addr, .name = c->cfg.name,
        .was_addr = was.addr, .was_name = was.name,
        .seq = &c->cfg.bind_seq,
    };
    rnode_config(&c->core, &t, now_ms);
}

void ang_node_radio(ang_node_t *c, imu_radio_t radio, uint32_t now_ms)
{
    if (c != NULL) {
        rnode_radio(&c->core, radio, now_ms);
    }
}

ang_scan_t ang_node_scan(ang_node_t *c, bool armed, uint32_t now_ms)
{
    return c != NULL ? (ang_scan_t)rnode_scan(&c->core, armed, now_ms)
                     : ANG_SCAN_NOT_READY;
}

bool ang_node_bind(ang_node_t *c, uint8_t i, uint32_t now_ms)
{
    if (c == NULL || !rnode_bind(&c->core, i, c->cfg.addr, c->cfg.name,
                                 now_ms)) {
        return false;
    }
    c->cfg.bind_seq = c->bind_seq;
    return true;
}

bool ang_node_unbind(ang_node_t *c, uint32_t now_ms)
{
    if (c == NULL || !rnode_unbind(&c->core, c->cfg.addr, c->cfg.name,
                                   now_ms)) {
        return false;
    }
    forget(&c->core);
    c->cfg.bind_seq = c->bind_seq;
    return true;
}

/**
 * @brief The frame just taken into the node's IMU model: X as roll, Y as
 *        pitch, yaw 0.0 (the node sends none).  The first frame with an
 *        axis level again after frames flagged it steep seeds the filter.  A frame ANG_STALE_MS or
 *        more after the one before counts a gap, timed at the stale point.
 * @param c      The controller.
 * @param now_ms The arrival.
 */
static void feed_model(ang_node_t *c, uint32_t now_ms)
{
    const uint32_t before = c->m.r.taken_ms;
    /* An axis level again after a steep stretch: the frame seeds the
     * filter, so no angle of the stretch reaches a reading. */
    const uint16_t steep = c->frame.flags
                           & (uint16_t)(RCNODE_ANF_STEEP_X | RCNODE_ANF_STEEP_Y);
    if ((c->steep_was & (uint16_t)~steep) != 0u) {
        imu_reseed(&c->m);
    }
    c->steep_was = steep;
    imu_feed_angles(&c->m, (float)c->frame.ang_x / 100.0f,
                    (float)c->frame.ang_y / 100.0f, 0.0f, now_ms);
    if (c->m_seen && (uint32_t)(now_ms - before) >= ANG_STALE_MS) {
        ++c->gaps;
        c->gap_at_ms = before + ANG_STALE_MS;
    }
    c->m_seen = true;
}

/**
 * @brief One STREAM notification: a frame or the battery taken once INFO
 *        was accepted.
 * @param c      The controller.
 * @param data   The bytes.
 * @param len    Their count.
 * @param now_ms The arrival.
 */
static void take_stream(ang_node_t *c, const uint8_t *data, size_t len,
                        uint32_t now_ms)
{
    if (!c->info_ok) {
        ++c->unread;
        return;
    }
    if (ncl_packet(&c->nc, data, len, now_ms)) {
        return;     /* the node's own settings, not a frame */
    }
    rcnode_pkt_t p;
    if (rcnode_decode(data, len, &p) != RCNODE_OK) {
        ++c->bad;
        return;
    }
    if (p.hdr.type == RCNODE_T_STATUS) {
        c->unbind_due = c->unbind_due
                        || (p.u.status.flags & RCNODE_ST_UNBIND) != 0u;
        c->bat_known = true;
        c->bat_mv = p.u.status.vbat;
        c->bat_flags = p.u.status.flags;
        memcpy(c->fw, p.u.status.fw, sizeof(c->fw));
        return;
    }
    if (p.hdr.type != RCNODE_T_ANG) {
        ++c->bad;
        return;
    }
    if (c->have_frame) {
        c->lost += rcnode_seq_lost(c->frame.hdr.seq, p.u.ang.hdr.seq);
    }
    c->frame = p.u.ang;
    c->frame_ms = now_ms;
    c->have_frame = true;
    c->link_frame = true;
    /* A ZERO the node refused after it acknowledged the write: owed
     * again, once per refusal. */
    const bool zref = (p.u.ang.flags & RCNODE_ANF_ZERO_REFUSED) != 0u;
    if (zref && !c->zref_was && c->zeroed && !c->zero_none) {
        c->zero_due = true;
        c->zero_tries = 0u;
    }
    c->zref_was = zref;
    ++c->frames;
    feed_model(c, now_ms);
}

void ang_node_event(ang_node_t *c, const bleu_evt_t *e, uint32_t now_ms)
{
    if (c != NULL && rnode_event(&c->core, e, now_ms)) {
        take_stream(c, e->data, e->len, now_ms);
    }
}

/**
 * @brief The write in flight ended: a ZERO the node took is paid; one that
 *        timed out is owed again until ANG_ZERO_TRIES writes went; any
 *        other failure is the node's refusal, final on this link.  A write
 *        the link's drop cut is link_reset()'s.
 * @param c The controller.
 */
static void follow_write(ang_node_t *c)
{
    if (c->wr_op == 0u || c->b.wr == BLEU_WR_BUSY) {
        return;
    }
    if (c->b.wr == BLEU_WR_OK && c->wr_op == RCNODE_OP_LENGTH) {
        c->len_sent = c->len_wr;
    }
    if (c->b.wr != BLEU_WR_OK) {
        ++c->wr_failed;
        if (c->wr_op == RCNODE_OP_LENGTH
            && c->b.wr_status != BLEU_STATUS_LOST) {
            c->len_none = true;     /* refused or timed out: not again */
            ++c->len_refused;
        }
        if (c->wr_op == RCNODE_OP_ZERO) {
            const bool again = c->b.wr_status == BLEU_STATUS_LOST
                               || (c->b.wr_status == BLEU_STATUS_TIMEOUT
                                   && ++c->zero_tries < ANG_ZERO_TRIES);
            if (again) {
                c->zero_due = c->zeroed;
            } else if (c->b.wr_status != BLEU_STATUS_TIMEOUT) {
                c->zero_none = true;
                ++c->zero_refused;
            }
        }
    }
    c->wr_op = 0u;
}

/**
 * @brief Whether the last write is ANG_CTL_MS old, or none went.
 * @param c      The controller.
 * @param now_ms The clock.
 * @return true when the next may go.
 */
static bool paced(const ang_node_t *c, uint32_t now_ms)
{
    return !c->wr_any || (uint32_t)(now_ms - c->t_wr) >= ANG_CTL_MS;
}

/**
 * @brief Whether the node may warm up: no frame came on this link yet, or
 *        the newest one carries RCNODE_ANF_WARMING.  It refuses ZERO
 *        then.
 * @param c The controller.
 * @return true while it may.
 */
static bool node_warming(const ang_node_t *c)
{
    return !c->link_frame || (c->frame.flags & RCNODE_ANF_WARMING) != 0u;
}

/**
 * @brief Whether an owed ZERO goes first: the other writes wait behind
 *        it.  A ZERO the warm-up holds back stays owed and lets them go.
 * @param c The controller.
 * @return true while a ZERO is owed and the node is not warming up.
 */
static bool zero_first(const ang_node_t *c)
{
    return c->zero_due && !node_warming(c);
}

/**
 * @brief The ZERO owed, when the link takes a write and the node is not
 *        warming up.
 * @param c      The controller.
 * @param now_ms The clock.
 * @return true when it was handed to the central.
 */
static bool write_due(ang_node_t *c, uint32_t now_ms)
{
    /* A node warming up refuses ZERO: the write waits for its warm-up. */
    if (!c->zero_due || !c->info_ok || c->wr_op != 0u || node_warming(c)
        || !bleu_can_send(&c->b) || !paced(c, now_ms)) {
        return false;
    }
    rcnode_ctl_t w;
    memset(&w, 0, sizeof(w));
    w.op = RCNODE_OP_ZERO;
    if (!rnode_send(&c->core, &w, now_ms)) {
        return false;
    }
    c->zero_due = false;
    c->wr_op = w.op;
    c->wr_any = true;
    c->t_wr = now_ms;
    ++c->writes;
    return true;
}

/**
 * @brief The LENGTH owed, when the link takes a write: the panel's, once
 *        a link and on each change, 0 once after it was cleared.
 * @param c      The controller.
 * @param now_ms The clock.
 * @return true when it was handed to the central.
 */
static bool length_due(ang_node_t *c, uint32_t now_ms)
{
    const uint16_t mm = c->cfg.len_mm;
    const bool owed = rcnode_len_ok(mm) && mm != c->len_sent
                      && !(mm == RCNODE_LEN_NONE
                           && c->len_sent == ANG_LEN_UNSENT);
    if (!owed || c->len_none || !c->info_ok || c->wr_op != 0u
        || zero_first(c) || !bleu_can_send(&c->b) || !paced(c, now_ms)) {
        return false;
    }
    rcnode_ctl_t w;
    memset(&w, 0, sizeof(w));
    w.op = RCNODE_OP_LENGTH;
    w.len_mm = mm;
    if (!rnode_send(&c->core, &w, now_ms)) {
        return false;
    }
    c->len_wr = mm;
    c->wr_op = w.op;
    c->wr_any = true;
    c->t_wr = now_ms;
    return true;
}

bool ang_node_step(ang_node_t *c, uint32_t now_ms, bool armed,
                   bleu_act_t *out)
{
    if (c == NULL || out == NULL) {
        return false;
    }
    if (c->unbind_due) {
        c->unbind_due = false;
        if (ang_node_unbind(c, now_ms)) {
            ++c->node_unbinds;   /* the node's PWR key held 10s */
        }
    }
    rnode_follow(&c->core, now_ms);
    imu_tick(&c->m, now_ms);
    follow_write(c);
    ncl_follow(&c->nc, &c->b, now_ms);
    if (rnode_step(&c->core, now_ms, armed, out)) {
        return true;
    }
    if (write_due(c, now_ms)) {
        return bleu_step(&c->b, now_ms, out);
    }
    /* The node's own settings after the ZERO, ANG_CTL_MS from it. */
    if (ncl_send(&c->nc, &c->b,
                 c->info_ok && c->wr_op == 0u && !zero_first(c)
                     && paced(c, now_ms),
                 armed, now_ms)) {
        c->wr_any = true;
        c->t_wr = now_ms;
        return bleu_step(&c->b, now_ms, out);
    }
    /* LENGTH after the node's own settings, ANG_CTL_MS from them. */
    if (length_due(c, now_ms)) {
        return bleu_step(&c->b, now_ms, out);
    }
    return false;
}

/**
 * @brief Whether the last frame is current: the bound node's, within
 *        ANG_STALE_MS, while the core runs the link and INFO stands.
 * @param c      The controller.
 * @param now_ms The clock.
 * @return true when it is.
 */
static bool fresh(const ang_node_t *c, uint32_t now_ms)
{
    return rnode_on(&c->core) && c->info_ok && c->have_frame
           && (uint32_t)(now_ms - c->frame_ms) < ANG_STALE_MS;
}

bool ang_node_zero(ang_node_t *c, uint32_t now_ms)
{
    if (c == NULL || !fresh(c, now_ms)
        || node_warming(c)) {
        return false;
    }
    c->zeroed = true;
    c->zero_x = c->frame.ang_x;
    c->zero_y = c->frame.ang_y;
    c->zero_tries = 0u;
    /* The model's zero is the same: the frame's angles. */
    c->m.r.zero[0] = (float)c->zero_x / 100.0f;
    c->m.r.zero[1] = (float)c->zero_y / 100.0f;
    c->m.r.zero[2] = 0.0f;
    c->m.r.zeroed = true;
    ++c->zero_gen;
    if (c->zero_none) {
        ++c->zero_refused;  /* the node refused ZERO on this link */
        c->zero_due = false;
    } else {
        c->zero_due = true;
    }
    return true;
}

bool ang_node_unzero(ang_node_t *c)
{
    if (c == NULL || !c->zeroed) {
        return false;
    }
    c->zeroed = false;
    c->zero_due = false;
    imu_unzero(&c->m);
    ++c->zero_gen;
    return true;
}

ncl_req_t ang_node_name(ang_node_t *c, const char *name, bool armed)
{
    return c != NULL ? ncl_set_name(&c->nc, name, armed) : NCL_REQ_UNKNOWN;
}

ang_link_t ang_node_link(const ang_node_t *c, uint32_t now_ms)
{
    if (c == NULL) {
        return ANG_LINK_OFF;
    }
    const rnode_link_t l = rnode_link(&c->core);
    if (l != RNODE_LINK_INFO) {
        return (ang_link_t)l;
    }
    if (c->info_proto != RCNODE_PROTO || c->info_role != RCNODE_ROLE_ANGLE) {
        return ANG_LINK_WRONG;
    }
    if (!c->info_ok) {
        return ANG_LINK_BOARD;
    }
    return fresh(c, now_ms) ? ANG_LINK_UP : ANG_LINK_QUIET;
}

int16_t ang_node_from_zero(int16_t a, int16_t zero)
{
    int32_t d = (int32_t)a - (int32_t)zero;
    if (d > RCNODE_ANG_CDEG_MAX) {
        d -= TURN_CDEG;
    } else if (d < RCNODE_ANG_CDEG_MIN) {
        d += TURN_CDEG;
    }
    return (int16_t)d;
}

void ang_node_view(const ang_node_t *c, uint32_t now_ms, ang_view_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (c == NULL) {
        return;
    }
    out->link = (uint8_t)ang_node_link(c, now_ms);
    rnode_view(&c->core, c->cfg.addr, c->cfg.name, now_ms, &out->rv);
    out->info_role = c->info_role;
    out->info_proto = c->info_proto;
    out->info_board = c->info_board;
    out->bat_known = c->bat_known && c->linked;
    out->bat_mv = c->bat_mv;
    out->bat_flags = c->bat_flags;
    out->zeroed = c->zeroed;
    out->zero_none = c->zero_none && c->linked;
    out->zero_refused = (uint16_t)c->zero_refused;
    out->fresh = fresh(c, now_ms);
    if (out->fresh) {
        out->ang_x = c->zeroed ? ang_node_from_zero(c->frame.ang_x, c->zero_x)
                               : c->frame.ang_x;
        out->ang_y = c->zeroed ? ang_node_from_zero(c->frame.ang_y, c->zero_y)
                               : c->frame.ang_y;
        out->qx = c->frame.qx;
        out->qy = c->frame.qy;
        out->flags = c->frame.flags;
        out->warm = c->frame.warm;
    }
}

bool ang_node_frame(const ang_node_t *c, uint32_t now_ms, rcnode_ang_t *out,
                    uint32_t *age_ms)
{
    if (c == NULL || out == NULL || age_ms == NULL || !rnode_on(&c->core)
        || !c->have_frame) {
        return false;
    }
    *out = c->frame;
    *age_ms = (uint32_t)(now_ms - c->frame_ms);
    return true;
}

void ang_node_reading(const ang_node_t *c, ang_reading_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (c == NULL) {
        return;
    }
    (void)imu_reading(&c->m, &out->r);
    out->gaps = c->gaps;
    out->gap_at_ms = c->gap_at_ms;
    out->zero_gen = c->zero_gen;
    out->flags = c->have_frame ? c->frame.flags : 0u;
}

void ang_node_axes(const ang_reading_t *r, servo_node_axes_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (r == NULL || !r->r.valid) {
        return;
    }
    out->valid = true;
    for (unsigned k = 0u; k < 2u; ++k) {
        out->deg[k] = imu_deg(&r->r, (imu_axis_t)k, false);
        out->still_ms[k] = imu_still_ms(&r->r, (imu_axis_t)k);
    }
    out->level = hinge_gravity(r->r.angle[0], r->r.angle[1], out->g);
    out->steep = (uint8_t)(((r->flags & RCNODE_ANF_STEEP_X) != 0u
                                ? SERVO_NODE_STEEP_X : 0u)
                           | ((r->flags & RCNODE_ANF_STEEP_Y) != 0u
                                  ? SERVO_NODE_STEEP_Y : 0u));
}

bool ang_handout_angle(const ang_reading_t *r, imu_axis_t axis, bool neg,
                       servo_angle_in_t *out)
{
    if (r == NULL) {
        return false;
    }
    const uint16_t steep = (axis == IMU_AXIS_Y) ? RCNODE_ANF_STEEP_Y
                                                : RCNODE_ANF_STEEP_X;
    if ((r->flags & steep) != 0u) {
        return false;
    }
    return imu_handout_angle(&r->r, axis, neg, out);
}
