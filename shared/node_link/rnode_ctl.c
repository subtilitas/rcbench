/**
 * @file
 * @brief The panel's rcnode central, one for every node role (rnode_ctl.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "rnode_ctl.h"

#include <stdio.h>
#include <string.h>

#include "devimg.h"

_Static_assert(RCNODE_INFO_LEN <= BLEU_PARAM_MAX, "INFO is kept whole");
_Static_assert(RCNODE_PKT_MAX <= BLEU_EVT_DATA, "a packet is one event");
_Static_assert(RCNODE_CTL_MAX <= BLEU_WRITE_MAX, "a control is one write");
_Static_assert(RNODE_ADDR_MAX == BLEU_ADDR_TEXT_MAX, "an address text fits");
_Static_assert(RNODE_NAME_MAX == BLEU_NAME_MAX, "a scan's name fits");
_Static_assert(RNODE_FOUND_MAX == BLEU_FOUND_MAX, "a scan's list fits");

/** @brief An rcnode UUID, least significant byte first:
 *         72636265-6E63-6800-XXXX-000000000000 (rcnode_uuid()). */
#define RNODE_UUID_LE(id) 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, \
    (uint8_t)((id) & 0xFFu), (uint8_t)((id) >> 8), \
    0x00u, 0x68u, 0x63u, 0x6Eu, 0x65u, 0x62u, 0x63u, 0x72u

/** @brief The rcnode service. */
static const uint8_t k_svc[16] = { RNODE_UUID_LE(RCNODE_ID_SERVICE) };
/** @brief STREAM: the role's packets and STATUS, NOTIFY. */
static const uint8_t k_stream[16] = { RNODE_UUID_LE(RCNODE_ID_STREAM) };
/** @brief STATUS: READ and NOTIFY for a phone, never subscribed here. */
static const uint8_t k_status[16] = { RNODE_UUID_LE(RCNODE_ID_STATUS) };
/** @brief CONTROL: the role's writes, WRITE. */
static const uint8_t k_control[16] = { RNODE_UUID_LE(RCNODE_ID_CONTROL) };
/** @brief INFO: protocol, role, board and the role's set-up, READ. */
static const uint8_t k_info[16] = { RNODE_UUID_LE(RCNODE_ID_INFO) };

const bleu_profile_t rnode_profile = {
    .svc = k_svc,
    .chr = {
        { .uuid = k_stream,  .role = BLEU_ROLE_STREAM, .flags = 0u },
        { .uuid = k_control, .role = BLEU_ROLE_CMD,    .flags = 0u },
        { .uuid = k_info,    .role = BLEU_ROLE_PARAM,  .flags = 0u },
        { .uuid = k_status,  .role = BLEU_ROLE_NONE,   .flags = 0u },
    },
    .chr_n = 4u,
    /* The IMU's set: 30ms to 50ms carries the power node's 50 windows a
     * second in two or three notifications an interval. */
    .conn = {
        .itvl_min = BLEU_ITVL_MIN,
        .itvl_max = BLEU_ITVL_MAX,
        .latency = BLEU_LATENCY,
        .supervision = BLEU_SUPERVISION,
        .scan_itvl = BLEU_CONN_SCAN_ITVL,
        .scan_window = BLEU_CONN_SCAN_WINDOW,
    },
    .adv_svc = NULL,
    .adv_uuid16 = 0u,
};

/** @brief The RSSI of a report that carries none. */
#define RSSI_NONE 127

void rnode_init(rnode_ctl_t *r, const rnode_role_t *h)
{
    if (r == NULL || h == NULL) {
        return;
    }
    r->h = h;
    bleu_init(&r->b);
    (void)bleu_setup(&r->b, &rnode_profile, h->owner);
}

bool rnode_on(const rnode_ctl_t *r)
{
    return r != NULL && r->en && !r->held;
}

/**
 * @brief Run the central while the core runs the link and the radio is
 *        synced.
 * @param r      The core.
 * @param now_ms The clock, ms.
 */
static void apply(rnode_ctl_t *r, uint32_t now_ms)
{
    bleu_enable(&r->b, rnode_on(r) && r->radio == IMU_RADIO_READY, now_ms);
}

/**
 * @brief INFO, read once after the subscribe: its protocol, role, board
 *        and address kept, the handler's judgement taken; one that will
 *        not read or decode ends the link.
 * @param r      The core.
 * @param now_ms The clock, ms.
 * @return false when the link was ended.
 */
static bool take_info(rnode_ctl_t *r, uint32_t now_ms)
{
    rcnode_pkt_t p;
    r->info_read = true;
    if (r->b.param_status != 0u
        || rcnode_decode(r->b.param, r->b.param_len, &p) != RCNODE_OK
        || p.hdr.type != RCNODE_T_INFO) {
        ++r->info_failed;
        bleu_fail_link(&r->b, r->b.param_status, now_ms);
        return false;
    }
    const rcnode_info_t *i = &p.u.info;
    r->info_proto = i->proto;
    r->info_role = i->role;
    r->info_board = i->board;
    memcpy(r->info_addr, i->addr, sizeof(r->info_addr));
    const bool match = i->proto == RCNODE_PROTO && i->role == r->h->role;
    r->info_ok = r->h->info(r, i, match, now_ms);
    return true;
}

void rnode_follow(rnode_ctl_t *r, uint32_t now_ms)
{
    if (r == NULL) {
        return;
    }
    const bool up = bleu_link_up(&r->b);
    if (up != r->linked) {
        r->h->edge(r, up);
    }
    r->linked = up;
    if (up && !r->info_read && !r->b.param_due && !r->b.rd_busy
        && !take_info(r, now_ms)) {
        rnode_follow(r, now_ms);
    }
}

/**
 * @brief The role RNODE_SCAN_NAMED's reports named for @p a.
 * @param r The core.  @param a The address.
 * @return RCNODE_ROLE_*, 0 for none named.
 */
static uint8_t role_seen(const rnode_ctl_t *r, const bleu_addr_t *a)
{
    for (uint8_t i = 0; i < r->roles_n; ++i) {
        if (bleu_addr_eq(&r->role_addr[i], a)) {
            return r->role_of[i];
        }
    }
    return 0u;
}

/**
 * @brief RNODE_SCAN_NAMED: one report's role, kept for its address.  The
 *        first report that names a role decides, and the advertising,
 *        whose manufacturer data names it, comes before the scan
 *        response's name.
 * @param r The core.  @param e The report.
 */
static void take_report(rnode_ctl_t *r, const bleu_evt_t *e)
{
    uint8_t role = 0u;
    if (!rcnode_adv_match(e->data, e->len, &role) || role == 0u
        || role_seen(r, &e->addr) != 0u || r->roles_n >= RNODE_ROLES_MAX) {
        return;
    }
    r->role_addr[r->roles_n] = e->addr;
    r->role_of[r->roles_n] = role;
    ++r->roles_n;
}

/**
 * @brief RNODE_SCAN_NAMED at the scan's end: the central's devices of the
 *        handler's role listed, the rest counted as hidden.
 * @param r The core.
 */
static void list_named(rnode_ctl_t *r)
{
    const bleu_list_t *l = &r->b.list;
    memset(r->found, 0, sizeof(r->found));
    r->found_n = 0u;
    r->hidden = l->hidden;
    for (uint8_t i = 0; i < l->found_n; ++i) {
        if (role_seen(r, &l->found[i].addr) != r->h->role) {
            ++r->hidden;    /* another role, or no role named */
            continue;
        }
        rnode_dev_t *o = &r->found[r->found_n];
        r->found_addr[r->found_n] = l->found[i].addr;
        ++r->found_n;
        (void)bleu_addr_format(&l->found[i].addr, true, o->addr,
                               sizeof(o->addr));
        memcpy(o->name, l->found[i].name, sizeof(o->name) - 1u);
        o->rssi = l->found[i].rssi;
    }
}

/**
 * @brief RNODE_SCAN_MAKER: an address that is no node of the role,
 *        counted once.
 * @param r The core.
 * @param a The address.
 */
static void count_other(rnode_ctl_t *r, const bleu_addr_t *a)
{
    for (uint8_t i = 0; i < r->seen_n; ++i) {
        if (bleu_addr_eq(&r->seen[i], a)) {
            return;
        }
    }
    for (uint8_t i = 0; i < r->found_n; ++i) {
        if (bleu_addr_eq(&r->found_addr[i], a)) {
            return;
        }
    }
    if (r->seen_n < RNODE_SEEN_MAX) {
        r->seen[r->seen_n++] = *a;
    }
    if (r->hidden < UINT16_MAX) {
        ++r->hidden;
    }
}

/**
 * @brief The order of two RSSI values, a missing one last.
 * @param v The RSSI.
 * @return A key that sorts the strongest first.
 */
static int rssi_key(int8_t v)
{
    return v == RSSI_NONE ? -1000 : (int)v;
}

/**
 * @brief Row @p i moved up to its place by RSSI.
 * @param r The core.
 * @param i The row.
 */
static void resort(rnode_ctl_t *r, uint8_t i)
{
    while (i > 0u && i < RNODE_FOUND_MAX
           && rssi_key(r->found[i].rssi) > rssi_key(r->found[i - 1u].rssi)) {
        const rnode_dev_t d = r->found[i];
        const bleu_addr_t a = r->found_addr[i];
        r->found[i] = r->found[i - 1u];
        r->found_addr[i] = r->found_addr[i - 1u];
        r->found[i - 1u] = d;
        r->found_addr[i - 1u] = a;
        --i;
    }
}

/**
 * @brief RNODE_SCAN_MAKER: one report.  Manufacturer data that names the
 *        role lists its device; a report of a listed device refreshes its
 *        RSSI and gives it a name while it has none; a scan response of an
 *        rcnode device, a name or the service without manufacturer data,
 *        lists nothing and counts nothing; anything else is counted
 *        hidden.
 * @param r The core.
 * @param e The report.
 */
static void take_maker(rnode_ctl_t *r, const bleu_evt_t *e)
{
    uint8_t i = 0u;
    while (i < r->found_n && !bleu_addr_eq(&r->found_addr[i], &e->addr)) {
        ++i;
    }
    bleu_adv_t adv;
    (void)bleu_adv_parse(e->data, e->len, &adv);
    if (i < r->found_n) {
        if (r->found[i].name[0] == '\0') {
            memcpy(r->found[i].name, adv.name, sizeof(r->found[i].name) - 1u);
        }
        if (e->rssi != RSSI_NONE) {
            r->found[i].rssi = e->rssi;
            resort(r, i);
        }
        return;
    }
    const uint8_t role = rcnode_adv_maker_role(e->data, e->len);
    if (role != r->h->role) {
        uint8_t any = 0u;
        if (role != 0u || !rcnode_adv_match(e->data, e->len, &any)) {
            count_other(r, &e->addr);
        }
        return;
    }
    if (r->found_n >= RNODE_FOUND_MAX) {
        count_other(r, &e->addr);
        return;
    }
    rnode_dev_t *d = &r->found[r->found_n];
    memset(d, 0, sizeof(*d));
    (void)bleu_addr_format(&e->addr, true, d->addr, sizeof(d->addr));
    memcpy(d->name, adv.name, sizeof(d->name) - 1u);
    d->rssi = e->rssi;
    r->found_addr[r->found_n] = e->addr;
    ++r->found_n;
    resort(r, (uint8_t)(r->found_n - 1u));
}

/**
 * @brief A scan's end, read once.
 * @param r The core.
 */
static void take_scan(rnode_ctl_t *r)
{
    if (!r->scan_open || r->b.scanning) {
        return;
    }
    r->scan_open = false;
    r->scan_done = true;
    if (r->h->scan == RNODE_SCAN_NAMED) {
        list_named(r);
    }
}

/**
 * @brief The address SETUP keeps: bind it, or unbind for "" or a text
 *        bleu_addr_parse() does not take.
 * @param r      The core.
 * @param addr   The text.
 * @param now_ms The clock, ms.
 */
static void set_addr(rnode_ctl_t *r, const char *addr, uint32_t now_ms)
{
    bleu_addr_t a;
    bleu_bind(&r->b, bleu_addr_parse(addr, &a) ? &a : NULL, now_ms);
}

void rnode_config(rnode_ctl_t *r, const rnode_cfg_t *t, uint32_t now_ms)
{
    if (r == NULL || t == NULL || t->addr == NULL || t->name == NULL
        || t->was_addr == NULL || t->was_name == NULL || t->seq == NULL) {
        return;
    }
    r->en = t->en;
    if (*t->seq != r->bind_seq) {
        /* Read from SETUP before the frame kept the last bind there: its
         * address is the one before the bind, and taking it would unbind
         * the node just picked.  The write-back's values come next. */
        memcpy(t->addr, t->was_addr, RNODE_ADDR_MAX);
        memcpy(t->name, t->was_name, RNODE_NAME_MAX);
        *t->seq = r->bind_seq;
    }
    t->addr[RNODE_ADDR_MAX - 1u] = '\0';
    t->name[RNODE_NAME_MAX - 1u] = '\0';
    if (!r->configured || strcmp(t->was_addr, t->addr) != 0) {
        set_addr(r, t->addr, now_ms);
        if (r->h->rebind != NULL) {
            r->h->rebind(r, false);
        }
    }
    if (!r->configured || t->was_en != t->en) {
        if (!t->en) {
            /* Switched off on the panel: nothing of the scan kept. */
            r->scan_open = false;
            r->scan_done = false;
            r->scan_cut = false;
            r->found_n = 0u;
            r->hidden = 0u;
            if (r->h->off != NULL) {
                r->h->off(r);
            }
        }
        apply(r, now_ms);
        rnode_follow(r, now_ms);
    }
    r->configured = true;
}

void rnode_radio(rnode_ctl_t *r, imu_radio_t radio, uint32_t now_ms)
{
    if (r != NULL) {
        r->radio = radio;
        apply(r, now_ms);
        rnode_follow(r, now_ms);
    }
}

void rnode_hold(rnode_ctl_t *r, bool on, uint32_t now_ms)
{
    if (r == NULL || on == r->held) {
        return;
    }
    r->held = on;
    r->scan_open = false;
    r->scan_cut = false;
    apply(r, now_ms);
    rnode_follow(r, now_ms);
}

rnode_scan_t rnode_scan(rnode_ctl_t *r, bool armed, uint32_t now_ms)
{
    if (r == NULL) {
        return RNODE_SCAN_NOT_READY;
    }
    if (armed) {
        /* A scan holds the host stack's one scan or connect for up to
         * 12s: a node or a Dial that drops then could not come back. */
        ++r->refused;
        return RNODE_SCAN_ARMED;
    }
    if (!rnode_on(r) || r->radio != IMU_RADIO_READY || r->b.scanning) {
        ++r->scan_unready;
        return RNODE_SCAN_NOT_READY;
    }
    r->found_n = 0u;
    r->hidden = 0u;
    r->scan_done = false;
    r->scan_cut = false;
    r->roles_n = 0u;
    r->seen_n = 0u;
    r->scan_open = bleu_scan(&r->b, now_ms);
    if (!r->scan_open) {
        ++r->scan_unready;
        return RNODE_SCAN_NOT_READY;
    }
    return RNODE_SCAN_STARTED;
}

bool rnode_bind(rnode_ctl_t *r, uint8_t i, char *addr, char *name,
                uint32_t now_ms)
{
    if (r == NULL || addr == NULL || name == NULL) {
        return false;
    }
    if (i >= r->found_n || r->b.scanning) {
        ++r->bind_refused;
        return false;
    }
    const bool same = strcmp(addr, r->found[i].addr) == 0;
    snprintf(addr, RNODE_ADDR_MAX, "%s", r->found[i].addr);
    snprintf(name, RNODE_NAME_MAX, "%s", r->found[i].name);
    bleu_bind(&r->b, &r->found_addr[i], now_ms);
    bleu_hurry(&r->b);
    if (r->h->rebind != NULL) {
        r->h->rebind(r, same);
    }
    ++r->bind_seq;
    rnode_follow(r, now_ms);
    return true;
}

bool rnode_unbind(rnode_ctl_t *r, char *addr, char *name, uint32_t now_ms)
{
    if (r == NULL || addr == NULL || name == NULL || !r->b.bound) {
        return false;
    }
    memset(addr, 0, RNODE_ADDR_MAX);
    memset(name, 0, RNODE_NAME_MAX);
    bleu_bind(&r->b, NULL, now_ms);
    ++r->bind_seq;
    rnode_follow(r, now_ms);
    return true;
}

bool rnode_asks_unbind(const uint8_t *data, size_t len)
{
    rcnode_pkt_t p;
    return data != NULL && rcnode_decode(data, len, &p) == RCNODE_OK
           && p.hdr.type == RCNODE_T_STATUS
           && (p.u.status.flags & RCNODE_ST_UNBIND) != 0u;
}

bool rnode_event(rnode_ctl_t *r, const bleu_evt_t *e, uint32_t now_ms)
{
    if (r == NULL || e == NULL) {
        return false;
    }
    if (e->kind == BLEU_EV_ADV && r->scan_open) {
        if (r->h->scan == RNODE_SCAN_NAMED) {
            take_report(r, e);
        } else {
            take_maker(r, e);
        }
    }
    const bool stream = bleu_event(&r->b, e, now_ms);
    take_scan(r);
    rnode_follow(r, now_ms);
    return stream && rnode_on(r);
}

bool rnode_step(rnode_ctl_t *r, uint32_t now_ms, bool armed,
                bleu_act_t *out)
{
    if (r == NULL || out == NULL) {
        return false;
    }
    /* No scan while ARMED: one started while SAFE ends at the switch. */
    if (armed && r->b.scanning) {
        bleu_scan_stop(&r->b, now_ms);
        r->scan_cut = true;
    }
    if (bleu_step(&r->b, now_ms, out)) {
        take_scan(r);
        rnode_follow(r, now_ms);
        return true;
    }
    take_scan(r);
    return false;
}

bool rnode_send(rnode_ctl_t *r, const rcnode_ctl_t *w, uint32_t now_ms)
{
    if (r == NULL || w == NULL || !bleu_can_send(&r->b)) {
        return false;
    }
    uint8_t buf[RCNODE_CTL_MAX];
    const size_t n = rcnode_enc_ctl(w, buf, sizeof(buf));
    return n != 0u && bleu_send(&r->b, buf, n, now_ms);
}

ncl_req_t rnode_role(rnode_ctl_t *r, uint8_t role, bool armed)
{
    if (r == NULL) {
        return NCL_REQ_UNKNOWN;
    }
    return ncl_set_role(&r->nc, role,
                        devimg_node_roles(r->info_board, ncl_kind(&r->nc)),
                        armed);
}

rnode_link_t rnode_link(const rnode_ctl_t *r)
{
    if (!rnode_on(r)) {
        return RNODE_LINK_OFF;
    }
    switch (r->radio) {
    case IMU_RADIO_NO_LINK: return RNODE_LINK_C6_FAILED;
    case IMU_RADIO_NO_SYNC: return RNODE_LINK_NO_BT;
    case IMU_RADIO_READY:   break;
    case IMU_RADIO_OFF:
    case IMU_RADIO_STARTING:
    default:                return RNODE_LINK_STARTING;
    }
    if (r->b.scanning) {
        return RNODE_LINK_SCANNING;
    }
    if (!r->b.bound) {
        return RNODE_LINK_NONE;
    }
    if (r->b.st == BLEU_ST_NOT_PEER) {
        return RNODE_LINK_NOT_NODE;
    }
    if (!bleu_link_up(&r->b)) {
        return RNODE_LINK_CONNECTING;
    }
    return r->info_read ? RNODE_LINK_INFO : RNODE_LINK_WAITING;
}

bool rnode_target(const rnode_ctl_t *r, const char *bound, bleu_addr_t *addr,
                  bool *down)
{
    if (r == NULL || bound == NULL || addr == NULL || down == NULL
        || !r->b.bound || !bleu_addr_parse(bound, addr)) {
        return false;
    }
    *down = !r->linked && r->b.settle == 0u
            && (r->b.st == BLEU_ST_OFF || r->b.st == BLEU_ST_IDLE);
    return true;
}

void rnode_view(const rnode_ctl_t *r, const char *addr, const char *name,
                uint32_t now_ms, rnode_view_t *out)
{
    if (r == NULL || addr == NULL || name == NULL || out == NULL) {
        return;
    }
    out->scan_done = r->scan_done;
    out->scan_cut = r->scan_cut;
    out->found_n = r->found_n;
    out->scan_left_s =
        (uint8_t)((bleu_scan_left_ms(&r->b, now_ms) + 999u) / 1000u);
    memcpy(out->found, r->found, sizeof(out->found));
    out->hidden = r->hidden;
    if (r->b.bound) {
        memcpy(out->bound_addr, addr, sizeof(out->bound_addr));
        memcpy(out->bound_name, name, sizeof(out->bound_name));
    }
    out->bind_refused = (uint16_t)r->bind_refused;
    out->scan_armed = (uint16_t)r->refused;
    out->scan_unready = (uint16_t)r->scan_unready;
    if (r->linked && ncl_have(&r->nc)) {
        out->have_cfg = true;
        if (r->nc.cfg.name[0] != '\0') {
            memcpy(out->node_name, r->nc.cfg.name, sizeof(out->node_name));
        } else {
            (void)rcnode_name(r->h->role, r->info_addr, out->node_name);
        }
    }
    out->cfg_refused = (uint16_t)r->nc.refused;
    out->cfg_req_no = (uint16_t)r->nc.req_no;
    out->cfg_req_why = r->nc.req_why;
    out->cfg_dropped = (uint16_t)r->nc.dropped;
    if (r->linked && r->info_read) {
        out->node_role = r->info_role;
    }
    if (out->have_cfg) {
        out->node_roles = devimg_node_roles(r->info_board, ncl_kind(&r->nc));
    }
}
