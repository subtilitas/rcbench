/**
 * @file
 * @brief The BLE central's machine: scan, connect, discovery, subscribe,
 *        the write slot and the retries, run by bleu_event() and
 *        bleu_step(), for the service its profile names.
 *
 * Every action that the host stack answers carries a token, and only the
 * event with the token of the step under way moves the machine: a late
 * answer after a timeout, an abort or a drop is counted in bleu_t.stray
 * and changes nothing.  A connect that succeeds after it was given up is
 * disconnected.  A cancelled connect and a disconnect the central asked
 * for settle before the next connect or scan starts: the host stack runs
 * one GAP (generic access profile) procedure at a time.  The settle ends
 * on its event or after BLEU_SETTLE_MS.
 *
 * A token is the machine's owner in its top 3 bits and a count of 1 to
 * BLEU_TOKEN_SEQ in the rest, so tokens of different owners never meet.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "bleuart.h"

_Static_assert(sizeof(bleu_evt_t) <= 64u, "an event is one 64-byte element");
_Static_assert(BLEU_ITVL_MIN >= 6u && BLEU_ITVL_MAX <= 3200u
               && BLEU_ITVL_MIN <= BLEU_ITVL_MAX,
               "the interval is 7.5ms to 4s");
_Static_assert(BLEU_SUPERVISION >= 10u && BLEU_SUPERVISION <= 3200u,
               "the supervision timeout is 100ms to 32s");
_Static_assert(BLEU_SUPERVISION * 10u * 4u
               > (1u + BLEU_LATENCY) * BLEU_ITVL_MAX * 5u * 2u,
               "the supervision timeout exceeds twice the latency's span");
_Static_assert(BLEU_CONN_SCAN_ITVL >= 4u && BLEU_CONN_SCAN_ITVL <= 0x4000u
               && BLEU_CONN_SCAN_WINDOW >= 4u
               && BLEU_CONN_SCAN_WINDOW <= BLEU_CONN_SCAN_ITVL,
               "the connect's scan window is 2.5ms to its interval");
_Static_assert(BLEU_MTU >= 23u && BLEU_MTU <= 517u, "ATT MTU is 23 to 517");
_Static_assert(BLEU_SCAN_MS <= 0xFFFFu && BLEU_CONNECT_MS <= 0xFFFFu,
               "bleu_act_t.ms holds the scan and connect durations");
_Static_assert(BLEU_WRITE_MAX + 3u <= 23u,
               "a command write fits the smallest MTU");
_Static_assert(BLEU_WRITE_EXT_MAX + 3u <= BLEU_MTU,
               "a long write fits the MTU asked");
_Static_assert(BLEU_WRITE_MAX >= 16u,
               "a DISC_SVC action carries a 128-bit UUID in its data");

/** @brief The ISSC Transparent UART profile (bleuart.h). */
const bleu_profile_t bleu_profile_issc = {
    .svc = bleu_uuid_svc,
    .chr = {
        { .uuid = bleu_uuid_tx,    .role = BLEU_ROLE_STREAM, .flags = 0u },
        { .uuid = bleu_uuid_rx,    .role = BLEU_ROLE_CMD,    .flags = 0u },
        { .uuid = bleu_uuid_air,   .role = BLEU_ROLE_NONE,   .flags = 0u },
        { .uuid = bleu_uuid_param, .role = BLEU_ROLE_PARAM,  .flags = 0u },
    },
    .chr_n = 4u,
    .conn = {
        .itvl_min = BLEU_ITVL_MIN,
        .itvl_max = BLEU_ITVL_MAX,
        .latency = BLEU_LATENCY,
        .supervision = BLEU_SUPERVISION,
        .scan_itvl = BLEU_CONN_SCAN_ITVL,
        .scan_window = BLEU_CONN_SCAN_WINDOW,
    },
    .adv_svc = NULL,
    .adv_uuid16 = BLEU_UUID16_ADV,
};

/** @brief bleu_t.settle. @{ */
#define SETTLE_NONE   0u /**< nothing to settle */
#define SETTLE_CANCEL 1u /**< a cancelled connect's event is due */
#define SETTLE_CLOSE  2u /**< the disconnect of close_conn is due */
/** @} */

/**
 * @brief The machine's profile.
 * @param b The machine.
 * @return Its profile; bleu_profile_issc when none is set.
 */
static const bleu_profile_t *prof_of(const bleu_t *b)
{
    return b->prof != NULL ? b->prof : &bleu_profile_issc;
}

/**
 * @brief Hand out the next token: the owner in the top 3 bits, a count of
 *        1 to BLEU_TOKEN_SEQ in the rest; 0 is never one.
 * @param b The machine.
 * @return The token.
 */
static uint16_t next_token(bleu_t *b)
{
    uint16_t seq = (uint16_t)((b->token & BLEU_TOKEN_SEQ) + 1u);
    if (seq > BLEU_TOKEN_SEQ) {
        seq = 1u;
    }
    b->token = (uint16_t)(((unsigned)b->owner << BLEU_OWNER_SHIFT) | seq);
    return b->token;
}

/**
 * @brief Queue an action of @p kind for bleu_step().
 * @param b    The machine.
 * @param kind A bleu_act_kind_t.
 * @return The queued action, filled with the kind and the link's
 *         connection handle, or NULL when the queue is full (counted).
 */
static bleu_act_t *push(bleu_t *b, uint8_t kind)
{
    if (b->q_n >= BLEU_ACT_QUEUE) {
        ++b->act_drops;
        return NULL;
    }
    bleu_act_t *a = &b->q[(b->q_head + b->q_n) % BLEU_ACT_QUEUE];
    ++b->q_n;
    memset(a, 0, sizeof *a);
    a->kind = kind;
    a->conn = b->conn;
    return a;
}

/**
 * @brief Queue a link step that the host stack answers, and time it.
 * @param b      The machine.
 * @param st     The state the step stands for.
 * @param kind   The action.
 * @param h1     Its first handle.
 * @param h2     Its second handle.
 * @param now_ms The clock, ms.
 * @return The queued action, or NULL when the queue is full.
 */
static bleu_act_t *step_to(bleu_t *b, bleu_state_t st, uint8_t kind,
                           uint16_t h1, uint16_t h2, uint32_t now_ms)
{
    b->st = st;
    b->t_link = now_ms;
    b->tok_link = next_token(b);
    bleu_act_t *a = push(b, kind);
    if (a != NULL) {
        a->token = b->tok_link;
        a->h1 = h1;
        a->h2 = h2;
    }
    return a;
}

/**
 * @brief The state with no link: WAIT for the next attempt after @p gap
 *        ms when on and bound, IDLE when on and unbound, OFF when off.
 * @param b      The machine.
 * @param on     The central is on.
 * @param gap    The retry gap.
 * @param now_ms The clock, ms.
 */
static void unlinked(bleu_t *b, bool on, uint32_t gap, uint32_t now_ms)
{
    b->tok_link = 0;
    b->conn = 0;
    b->param_due = false;
    b->ent_due = false;
    b->rd_busy = false;
    if (b->wr == BLEU_WR_BUSY) {
        b->wr = BLEU_WR_FAILED;
        b->wr_status = BLEU_STATUS_LOST;
    }
    b->tok_wr = 0;
    b->wr_retry = false;
    b->st = !on ? BLEU_ST_OFF : b->bound ? BLEU_ST_WAIT : BLEU_ST_IDLE;
    b->t_gap = now_ms;
    b->gap_ms = gap;
}

/**
 * @brief A connect that went unanswered, timed out or failed to be
 *        established: retried after the backoff, at least @p floor, and
 *        the backoff doubled up to BLEU_BACKOFF_MAX_MS.  A peer that is
 *        away so holds the host stack's one connect less and less often.
 * @param b      The machine.
 * @param floor  The least gap: BLEU_RETRY_MS or BLEU_RETRY_CONNECT_MS.
 * @param now_ms The clock, ms.
 */
static void unanswered(bleu_t *b, uint32_t floor, uint32_t now_ms)
{
    uint32_t gap = b->backoff_ms == 0u ? BLEU_RETRY_MS : b->backoff_ms;
    gap = gap < floor ? floor : gap;
    gap = gap > BLEU_BACKOFF_MAX_MS ? BLEU_BACKOFF_MAX_MS : gap;
    b->backoff_ms = gap >= BLEU_BACKOFF_MAX_MS / 2u ? BLEU_BACKOFF_MAX_MS
                                                    : 2u * gap;
    unlinked(b, true, gap, now_ms);
}

/**
 * @brief Whether the link holds a connection.
 * @param st The state.
 * @return true from DISC_SVC to UP.
 */
static bool connected(bleu_state_t st)
{
    return st >= BLEU_ST_DISC_SVC && st <= BLEU_ST_UP;
}

/**
 * @brief End the link as it stands: cancel a connect, disconnect a
 *        connection, and let either settle.
 * @param b      The machine.
 * @param now_ms The clock, ms.
 */
static void tear_down(bleu_t *b, uint32_t now_ms)
{
    if (b->st == BLEU_ST_CONNECTING) {
        (void)push(b, BLEU_ACT_CANCEL);
        b->settle = SETTLE_CANCEL;
        b->tok_cancel = b->tok_link;
        b->t_settle = now_ms;
    } else if (connected(b->st)) {
        (void)push(b, BLEU_ACT_DISCONNECT);
        b->settle = SETTLE_CLOSE;
        b->close_conn = b->conn;
        b->t_settle = now_ms;
    }
}

/**
 * @brief End the link on a failure: tear it down, keep @p err, and retry
 *        after BLEU_RETRY_MS, or never for BLEU_ERR_NOT_PEER.
 * @param b      The machine.
 * @param err    Why.
 * @param status The status that ended it, 0 for a timeout.
 * @param now_ms The clock, ms.
 */
static void fail(bleu_t *b, bleu_err_t err, uint16_t status, uint32_t now_ms)
{
    tear_down(b, now_ms);
    b->err = err;
    b->err_status = status;
    unlinked(b, true, BLEU_RETRY_MS, now_ms);
    if (err == BLEU_ERR_NOT_PEER) {
        b->st = BLEU_ST_NOT_PEER;
    }
}

bool bleu_evt_admit(uint8_t kind, uint32_t free)
{
    if (kind == BLEU_EV_NOTIFY || kind == BLEU_EV_ADV) {
        return free > BLEU_EVQ_RESERVE;
    }
    return free > 0u;
}

void bleu_init(bleu_t *b)
{
    if (b != NULL) {
        memset(b, 0, sizeof *b);
        b->prof = &bleu_profile_issc;
    }
}

/**
 * @brief Whether connection parameters lie inside the ranges
 *        bleu_conn_params_t names, the ones the BLEU_ITVL_* set is held to
 *        at compile time.
 * @param c The parameters.
 * @return true when they do.
 */
static bool conn_params_valid(const bleu_conn_params_t *c)
{
    return c->itvl_min >= 6u && c->itvl_max <= 3200u
           && c->itvl_min <= c->itvl_max
           && c->supervision >= 10u && c->supervision <= 3200u
           && (uint32_t)c->supervision * 10u * 4u
              > (1u + (uint32_t)c->latency) * c->itvl_max * 5u * 2u
           && c->scan_itvl >= 4u && c->scan_itvl <= 0x4000u
           && c->scan_window >= 4u && c->scan_window <= c->scan_itvl;
}

bool bleu_profile_valid(const bleu_profile_t *p)
{
    if (p == NULL || p->svc == NULL || p->chr_n == 0u
        || p->chr_n > BLEU_CHR_MAX || !conn_params_valid(&p->conn)) {
        return false;
    }
    unsigned n[BLEU_ROLE_PARAM + 1u] = { 0u };
    for (uint8_t i = 0; i < p->chr_n; ++i) {
        if ((p->chr[i].uuid == NULL && p->chr[i].uuid16 == 0u)
            || p->chr[i].role > BLEU_ROLE_PARAM) {
            return false;
        }
        ++n[p->chr[i].role];
    }
    return n[BLEU_ROLE_STREAM] == 1u && n[BLEU_ROLE_CMD] <= 1u
           && n[BLEU_ROLE_PARAM] <= 1u;
}

bool bleu_setup(bleu_t *b, const bleu_profile_t *p, uint8_t owner)
{
    if (b == NULL || !bleu_profile_valid(p) || owner >= BLEU_OWNER_MAX) {
        return false;
    }
    b->prof = p;
    b->owner = owner;
    return true;
}

void bleu_set_match(bleu_t *b, bleu_match_fn fn, void *ctx)
{
    if (b != NULL) {
        b->match_fn = fn;
        b->match_ctx = fn != NULL ? ctx : NULL;
    }
}

uint16_t bleu_uuid16_of(const uint8_t *u)
{
    if (u == NULL || memcmp(u, bleu_uuid_base, 12u) != 0 || u[14] != 0u
        || u[15] != 0u) {
        return 0u;
    }
    return (uint16_t)(u[12] | (u[13] << 8));
}

uint8_t bleu_token_owner(uint16_t token)
{
    return (uint8_t)(token >> BLEU_OWNER_SHIFT);
}

void bleu_fail_link(bleu_t *b, uint16_t status, uint32_t now_ms)
{
    if (b == NULL || !connected(b->st)) {
        return;
    }
    fail(b, BLEU_ERR_GATT, status, now_ms);
}

void bleu_scan_stop(bleu_t *b, uint32_t now_ms)
{
    (void)now_ms;
    if (b != NULL && b->scanning) {
        if (b->tok_scan != 0u) {
            (void)push(b, BLEU_ACT_SCAN_STOP);
        }
        b->scanning = false;
        b->tok_scan = 0;
    }
}

uint32_t bleu_scan_left_ms(const bleu_t *b, uint32_t now_ms)
{
    if (b == NULL || !b->scanning) {
        return 0u;
    }
    if (b->tok_scan == 0u) {
        return BLEU_SCAN_MS;    /* not asked of the host stack yet */
    }
    const uint32_t ran = (uint32_t)(now_ms - b->t_scan);
    return ran >= BLEU_SCAN_MS ? 0u : BLEU_SCAN_MS - ran;
}

void bleu_enable(bleu_t *b, bool on, uint32_t now_ms)
{
    if (b == NULL || on == (b->st != BLEU_ST_OFF)) {
        return;
    }
    if (!on) {
        bleu_scan_stop(b, now_ms);
        tear_down(b, now_ms);
        b->hurry = false;
    }
    b->err = BLEU_ERR_NONE;
    b->backoff_ms = 0;
    unlinked(b, on, 0, now_ms);
}

void bleu_bind(bleu_t *b, const bleu_addr_t *addr, uint32_t now_ms)
{
    if (b == NULL) {
        return;
    }
    const bool same = addr != NULL && b->bound && bleu_addr_eq(addr, &b->addr);
    if (same && b->st >= BLEU_ST_CONNECTING && b->st <= BLEU_ST_UP) {
        return;
    }
    tear_down(b, now_ms);
    b->bound = addr != NULL;
    if (addr != NULL) {
        b->addr = *addr;
    }
    b->hurry = false;
    b->err = BLEU_ERR_NONE;
    b->backoff_ms = 0;
    unlinked(b, b->st != BLEU_ST_OFF, 0, now_ms);
}

void bleu_hurry(bleu_t *b)
{
    if (b != NULL && b->bound) {
        b->hurry = true;
    }
}

bool bleu_scan(bleu_t *b, uint32_t now_ms)
{
    if (b == NULL || b->st == BLEU_ST_OFF || b->scanning) {
        return false;
    }
    if (b->st == BLEU_ST_CONNECTING) {
        tear_down(b, now_ms);
        unlinked(b, true, 0, now_ms);
    }
    b->backoff_ms = 0;
    bleu_list_clear(&b->list);
    b->scanning = true;
    b->scan_status = 0;
    b->t_scan = now_ms;
    b->tok_scan = 0;
    return true;
}

bool bleu_link_up(const bleu_t *b)
{
    return b != NULL && b->st == BLEU_ST_UP;
}

bool bleu_can_send(const bleu_t *b)
{
    return bleu_link_up(b) && b->rx_val != 0u && b->wr != BLEU_WR_BUSY
           && !b->rd_busy && !b->param_due && !b->ent_due;
}

bool bleu_reread(bleu_t *b)
{
    if (!bleu_link_up(b) || b->param_val == 0u || b->param_due
        || b->rd_busy) {
        return false;
    }
    b->param_due = true;
    return true;
}

bool bleu_read_entry(bleu_t *b, uint8_t i)
{
    if (!bleu_link_up(b) || i >= prof_of(b)->chr_n || b->chr_val[i] == 0u
        || (b->chr_props[i] & BLEU_PROP_READ) == 0u || b->ent_due
        || b->rd_busy) {
        return false;
    }
    b->ent_due = true;
    b->ent_idx = i;
    return true;
}

bool bleu_send(bleu_t *b, const uint8_t *data, size_t len, uint32_t now_ms)
{
    if (!bleu_can_send(b) || data == NULL || len == 0u
        || len > BLEU_WRITE_MAX) {
        return false;
    }
    const bool rsp = (b->rx_props & BLEU_PROP_WRITE) != 0u;
    bleu_act_t *a = push(b, rsp ? BLEU_ACT_WRITE : BLEU_ACT_WRITE_NR);
    if (a == NULL) {
        return false;
    }
    b->tok_wr = next_token(b);
    a->token = b->tok_wr;
    a->h1 = b->rx_val;
    a->len = (uint8_t)len;
    memcpy(a->data, data, len);
    b->wr = BLEU_WR_BUSY;
    b->wr_kind = a->kind;
    b->wr_status = 0;
    b->t_wr = now_ms;
    return true;
}

/**
 * @brief Queue a long write of @p kind on the CMD, under a new token.
 * @param b    The machine.
 * @param kind BLEU_ACT_WRITE_EXT or BLEU_ACT_WRITE_NR_EXT.
 * @param len  Its length.
 * @return false when the queue is full.
 */
static bool push_ext(bleu_t *b, uint8_t kind, uint16_t len)
{
    bleu_act_t *a = push(b, kind);
    if (a == NULL) {
        return false;
    }
    b->tok_wr = next_token(b);
    a->token = b->tok_wr;
    a->h1 = b->rx_val;
    a->h2 = len;
    return true;
}

/**
 * @brief Start a long write of @p kind: the property it needs, the length
 *        the link takes, then the slot.
 * @param b      The machine.
 * @param kind   BLEU_ACT_WRITE_EXT or BLEU_ACT_WRITE_NR_EXT.
 * @param prop   The CMD's property it needs.
 * @param len    Its length.
 * @param now_ms The clock, ms.
 * @return true when it was queued.
 */
static bool send_long(bleu_t *b, uint8_t kind, uint8_t prop, uint16_t len,
                      uint32_t now_ms)
{
    const uint16_t mtu = (b != NULL && b->mtu >= 23u) ? b->mtu : 23u;
    if (!bleu_can_send(b) || (b->rx_props & prop) == 0u || len == 0u
        || len > BLEU_WRITE_EXT_MAX || len > mtu - 3u
        || !push_ext(b, kind, len)) {
        return false;
    }
    b->wr = BLEU_WR_BUSY;
    b->wr_kind = kind;
    b->wr_len = len;
    b->wr_retry = false;
    b->wr_status = 0;
    b->t_wr = now_ms;
    return true;
}

bool bleu_send_ext(bleu_t *b, uint16_t len, uint32_t now_ms)
{
    return send_long(b, BLEU_ACT_WRITE_EXT, BLEU_PROP_WRITE, len, now_ms);
}

bool bleu_send_ext_nr(bleu_t *b, uint16_t len, uint32_t now_ms)
{
    return send_long(b, BLEU_ACT_WRITE_NR_EXT, BLEU_PROP_WRITE_NR, len,
                     now_ms);
}

/**
 * @brief Whether @p e's data is the 16-bit UUID @p u16.
 * @param e   The event.
 * @param u16 The UUID.
 * @return true for a 2-byte UUID equal to it.
 */
static bool uuid16_is(const bleu_evt_t *e, uint16_t u16)
{
    return e->len == 2u && (uint16_t)(e->data[0] | e->data[1] << 8) == u16;
}

/**
 * @brief Whether @p e's data is the 128-bit UUID @p u.
 * @param e The event.
 * @param u The UUID, least significant byte first.
 * @return true for a 16-byte UUID equal to it.
 */
static bool uuid128_is(const bleu_evt_t *e, const uint8_t *u)
{
    return e->len == 16u && memcmp(e->data, u, 16u) == 0;
}

/**
 * @brief Whether @p e's UUID is the characteristic @p c names: its 128-bit
 *        UUID, or its 16-bit UUID in 16 bits or in the Bluetooth base's 128.
 * @param e The CHR event.
 * @param c The profile's entry.
 * @return true when @p e's UUID is the characteristic @p c names.
 */
static bool chr_is(const bleu_evt_t *e, const bleu_chr_spec_t *c)
{
    if (c->uuid != NULL && uuid128_is(e, c->uuid)) {
        return true;
    }
    if (c->uuid16 == 0u) {
        return false;
    }
    if (uuid16_is(e, c->uuid16)) {
        return true;
    }
    return e->len == 16u && memcmp(e->data, bleu_uuid_base, 12u) == 0
           && e->data[12] == (uint8_t)c->uuid16
           && e->data[13] == (uint8_t)(c->uuid16 >> 8)
           && e->data[14] == 0u && e->data[15] == 0u;
}

/**
 * @brief Take one characteristic of the service by its roles in the
 *        profile: every entry with its UUID takes it, so one
 *        characteristic can be the STREAM and the CMD, and each entry's
 *        value handle is kept in chr_val[].  The declarations come in
 *        ascending handle order (ATT Read By Type), so the first one after
 *        the STREAM ends the STREAM's descriptors.
 * @param b The machine.
 * @param e The CHR event.
 */
static void take_chr(bleu_t *b, const bleu_evt_t *e)
{
    if (b->tx_val != 0u && b->tx_end == b->svc_end && e->h1 > b->tx_val) {
        b->tx_end = (uint16_t)(e->h1 - 1u);
    }
    const bleu_profile_t *p = prof_of(b);
    for (uint8_t i = 0; i < p->chr_n; ++i) {
        if (!chr_is(e, &p->chr[i])) {
            continue;
        }
        b->chr_val[i] = e->h2;
        b->chr_props[i] = e->props;
        switch (p->chr[i].role) {
        case BLEU_ROLE_STREAM:
            b->tx_val = e->h2;
            b->tx_props = e->props;
            b->tx_end = b->svc_end;
            break;
        case BLEU_ROLE_CMD:
            b->rx_val = e->h2;
            b->rx_props = e->props;
            break;
        case BLEU_ROLE_PARAM:
            if ((e->props & BLEU_PROP_READ) != 0u) {
                b->param_val = e->h2;
            }
            break;
        default:
            break;
        }
    }
}

/**
 * @brief Whether the characteristics found make the peer: the STREAM with
 *        NOTIFY, and the CMD with WRITE or WRITE NO RESPONSE unless the
 *        profile has none or marks it optional.  An optional CMD that
 *        cannot be written is dropped, so bleu_send() refuses.
 * @param b The machine, after its CHR_DONE.
 * @return true when the link goes on.
 */
static bool chrs_ok(bleu_t *b)
{
    if (b->tx_val == 0u || (b->tx_props & BLEU_PROP_NOTIFY) == 0u) {
        return false;
    }
    const bleu_profile_t *p = prof_of(b);
    const bleu_chr_spec_t *cmd = NULL;
    for (uint8_t i = 0; i < p->chr_n; ++i) {
        if (p->chr[i].role == BLEU_ROLE_CMD) {
            cmd = &p->chr[i];
        }
    }
    if (b->rx_val != 0u
        && (b->rx_props & (BLEU_PROP_WRITE | BLEU_PROP_WRITE_NR)) != 0u) {
        return true;
    }
    b->rx_val = 0u;
    return cmd == NULL || (cmd->flags & BLEU_CHR_OPTIONAL) != 0u;
}

/**
 * @brief The end of a discovery step: on to @p next, or fail.
 * @param b      The machine.
 * @param e      The DONE event.
 * @param ok     The step found what it needs.
 * @param now_ms The clock, ms.
 * @return true when the machine goes on.
 */
static bool step_done(bleu_t *b, const bleu_evt_t *e, bool ok,
                      uint32_t now_ms)
{
    if (e->status != 0u) {
        fail(b, BLEU_ERR_GATT, e->status, now_ms);
        return false;
    }
    if (!ok) {
        fail(b, BLEU_ERR_NOT_PEER, 0, now_ms);
        return false;
    }
    return true;
}

/**
 * @brief Take an event that answers the link step under way.
 * @param b      The machine.
 * @param e      The event, its token the link's.
 * @param now_ms The clock, ms.
 */
static void link_event(bleu_t *b, const bleu_evt_t *e, uint32_t now_ms)
{
    switch (e->kind) {
    case BLEU_EV_SVC:
        if (b->st == BLEU_ST_DISC_SVC && b->svc_start == 0u) {
            b->svc_start = e->h1;
            b->svc_end = e->h2;
        }
        break;
    case BLEU_EV_SVC_DONE:
        if (b->st == BLEU_ST_DISC_SVC
            && step_done(b, e, b->svc_start != 0u, now_ms)) {
            (void)step_to(b, BLEU_ST_DISC_CHR, BLEU_ACT_DISC_CHRS,
                          b->svc_start, b->svc_end, now_ms);
        }
        break;
    case BLEU_EV_CHR:
        if (b->st == BLEU_ST_DISC_CHR) {
            take_chr(b, e);
        }
        break;
    case BLEU_EV_CHR_DONE:
        if (b->st == BLEU_ST_DISC_CHR
            && step_done(b, e, e->status != 0u || chrs_ok(b), now_ms)) {
            if (prof_of(b)->cccd_next) {
                /* The handle after the value, inside the characteristic,
                 * without a Find Information the peer refuses. */
                b->cccd = (b->tx_val < b->tx_end) ? (uint16_t)(b->tx_val + 1u)
                                                  : 0u;
                if (step_done(b, e, b->cccd != 0u, now_ms)) {
                    (void)step_to(b, BLEU_ST_MTU, BLEU_ACT_MTU, 0, 0, now_ms);
                }
                break;
            }
            (void)step_to(b, BLEU_ST_DISC_DSC, BLEU_ACT_DISC_DSCS,
                          b->tx_val, b->tx_end, now_ms);
        }
        break;
    case BLEU_EV_DSC:
        if (b->st == BLEU_ST_DISC_DSC && b->cccd == 0u && e->h1 > b->tx_val
            && e->h1 <= b->tx_end && uuid16_is(e, BLEU_UUID16_CCCD)) {
            b->cccd = e->h1;
        }
        break;
    case BLEU_EV_DSC_DONE:
        if (b->st == BLEU_ST_DISC_DSC
            && step_done(b, e, b->cccd != 0u, now_ms)) {
            (void)step_to(b, BLEU_ST_MTU, BLEU_ACT_MTU, 0, 0, now_ms);
        }
        break;
    case BLEU_EV_MTU:
        if (b->st == BLEU_ST_MTU) {
            b->mtu = e->status == 0u ? e->h1 : 0u;
            bleu_act_t *a = step_to(b, BLEU_ST_SUBSCRIBE, BLEU_ACT_SUBSCRIBE,
                                    b->cccd, 0, now_ms);
            if (a != NULL) {
                a->data[0] = 0x01u;
                a->data[1] = 0x00u;
                a->len = 2u;
            }
        }
        break;
    case BLEU_EV_WRITE_DONE:
        if (b->st == BLEU_ST_SUBSCRIBE
            && step_done(b, e, true, now_ms)) {
            b->st = BLEU_ST_UP;
            b->tok_link = 0;
            b->t_setup = now_ms - b->t_conn_at;
            b->err = BLEU_ERR_NONE;
            b->param_due = b->param_val != 0u;
        }
        break;
    case BLEU_EV_READ:
        if (b->rd_busy && b->rd_ent) {
            const size_t n = e->len < BLEU_PARAM_MAX ? e->len
                                                     : BLEU_PARAM_MAX;
            b->rd_busy = false;
            b->tok_link = 0;
            b->ent_status = e->status;
            b->ent_len = 0;
            if (e->status == 0u) {
                memcpy(b->ent, e->data, n);
                b->ent_len = (uint8_t)n;
            }
            ++b->ent_reads;
        } else if (b->rd_busy) {
            b->rd_busy = false;
            b->tok_link = 0;
            b->param_status = e->status;
            b->param_len = 0;
            if (e->status == 0u) {
                const size_t n = e->len < BLEU_PARAM_MAX ? e->len
                                                         : BLEU_PARAM_MAX;
                memcpy(b->param, e->data, n);
                b->param_len = (uint8_t)n;
            }
        }
        break;
    default:
        break;
    }
}

/**
 * @brief Take a CONNECT event.
 * @param b      The machine.
 * @param e      The event.
 * @param now_ms The clock, ms.
 */
static void on_connect(bleu_t *b, const bleu_evt_t *e, uint32_t now_ms)
{
    const bool live = b->st == BLEU_ST_CONNECTING && e->token == b->tok_link
                      && e->token != 0u;
    const bool cancelled = b->settle == SETTLE_CANCEL
                           && e->token == b->tok_cancel;
    if (cancelled) {
        b->settle = SETTLE_NONE;
    }
    if (!live) {
        if (!cancelled) {
            ++b->stray;
        }
        if (e->status == 0u) {
            /* A connect given up on that came through all the same. */
            bleu_act_t *a = push(b, BLEU_ACT_DISCONNECT);
            if (a != NULL) {
                a->conn = e->conn;
            }
            if (b->settle == SETTLE_NONE) {
                b->settle = SETTLE_CLOSE;
                b->close_conn = e->conn;
                b->t_settle = now_ms;
            }
        }
        return;
    }
    if (e->status == BLEU_STATUS_BUSY) {
        /* Another machine holds the host stack's one connect or scan. */
        unlinked(b, true, BLEU_RETRY_MS, now_ms);
        return;
    }
    if (e->status == BLEU_STATUS_TURN) {
        /* ...and the hub keeps the next turn for this one. */
        unlinked(b, true, BLEU_RETRY_TURN_MS, now_ms);
        return;
    }
    b->hurry = false;
    if (e->status != 0u) {
        b->err = BLEU_ERR_CONNECT;
        b->err_status = e->status;
        unanswered(b, BLEU_RETRY_CONNECT_MS, now_ms);
        return;
    }
    b->backoff_ms = 0;
    b->t_connect = now_ms - b->t_link;
    b->t_conn_at = now_ms;
    b->t_setup = 0;
    b->conn = e->conn;
    b->itvl = e->h1;
    b->latency = e->h2;
    b->supervision = e->h3;
    b->svc_start = b->svc_end = 0;
    b->tx_val = b->tx_end = b->cccd = b->rx_val = b->param_val = 0;
    b->tx_props = b->rx_props = 0;
    memset(b->chr_val, 0, sizeof(b->chr_val));
    memset(b->chr_props, 0, sizeof(b->chr_props));
    b->mtu = 0;
    b->param_len = 0;
    b->param_status = 0;
    b->wr = BLEU_WR_IDLE;
    /* A service in the Bluetooth base is searched as its 16-bit UUID: a
     * peer may declare it in 16 bits, which a 128-bit search misses. */
    bleu_act_t *a = step_to(b, BLEU_ST_DISC_SVC, BLEU_ACT_DISC_SVC,
                            bleu_uuid16_of(prof_of(b)->svc), 0, now_ms);
    if (a != NULL) {
        memcpy(a->data, prof_of(b)->svc, 16u);
        a->len = 16u;
    }
}

/**
 * @brief Take a DISCONNECT event.  One with the token of the connect in
 *        flight ends that connect as failed (HCI 0x3E, failed to be
 *        established): retried after BLEU_RETRY_CONNECT_MS or the longer
 *        backoff.
 * @param b      The machine.
 * @param e      The event.
 * @param now_ms The clock, ms.
 */
static void on_disconnect(bleu_t *b, const bleu_evt_t *e, uint32_t now_ms)
{
    if (b->st == BLEU_ST_CONNECTING && e->token != 0u
        && e->token == b->tok_link) {
        b->hurry = false;
        b->reason = e->status;
        b->err = BLEU_ERR_CONNECT;
        b->err_status = e->status;
        unanswered(b, BLEU_RETRY_CONNECT_MS, now_ms);
        return;
    }
    if (b->settle == SETTLE_CLOSE && e->conn == b->close_conn) {
        b->settle = SETTLE_NONE;
        b->reason = e->status;
        return;
    }
    if (!connected(b->st) || e->conn != b->conn) {
        ++b->stray;
        return;
    }
    b->reason = e->status;
    b->err = BLEU_ERR_LOST;
    b->err_status = e->status;
    unlinked(b, true, BLEU_RETRY_MS, now_ms);
}

bool bleu_event(bleu_t *b, const bleu_evt_t *e, uint32_t now_ms)
{
    if (b == NULL || e == NULL) {
        return false;
    }
    switch (e->kind) {
    case BLEU_EV_ADV:
        if (b->scanning) {
            const size_t n = e->len < BLEU_EVT_DATA ? e->len : BLEU_EVT_DATA;
            if (b->match_fn != NULL) {
                bleu_list_report_match(&b->list, b->match_fn, b->match_ctx,
                                       &e->addr, e->rssi, e->data, n);
            } else {
                bleu_list_report_for(&b->list, prof_of(b), &e->addr,
                                     e->rssi, e->data, n);
            }
        } else {
            ++b->stray;
        }
        return false;
    case BLEU_EV_SCAN_END:
        if (b->scanning && e->token == b->tok_scan && e->token != 0u) {
            b->scanning = false;
            b->tok_scan = 0;
            b->scan_status = e->status;
        } else {
            ++b->stray;
        }
        return false;
    case BLEU_EV_CONNECT:
        on_connect(b, e, now_ms);
        return false;
    case BLEU_EV_DISCONNECT:
        on_disconnect(b, e, now_ms);
        return false;
    case BLEU_EV_CONN_UPDATE:
        if (connected(b->st) && e->conn == b->conn) {
            b->itvl = e->h1;
            b->latency = e->h2;
            b->supervision = e->h3;
        } else {
            ++b->stray;
        }
        return false;
    case BLEU_EV_NOTIFY:
        if (connected(b->st) && e->conn == b->conn && b->tx_val != 0u
            && e->h1 == b->tx_val && e->len <= BLEU_EVT_DATA) {
            ++b->notifies;
            return true;
        }
        ++b->stray;
        return false;
    case BLEU_EV_WRITE_DONE:
        if (b->wr == BLEU_WR_BUSY && e->token == b->tok_wr
            && e->token != 0u) {
            if (e->status == BLEU_STATUS_NOMEM
                && b->wr_kind == BLEU_ACT_WRITE_NR_EXT) {
                /* The host stack's buffers are full: the same bytes go
                 * again after BLEU_NOMEM_RETRY_MS, inside BLEU_WRITE_MS. */
                b->wr_retry = true;
                b->t_retry = now_ms;
                b->tok_wr = 0;
                ++b->nomem;
                return false;
            }
            b->wr = e->status == 0u ? BLEU_WR_OK : BLEU_WR_FAILED;
            b->wr_status = e->status;
            b->tok_wr = 0;
            return false;
        }
        break;
    default:
        break;
    }
    if (e->token != 0u && e->token == b->tok_link) {
        link_event(b, e, now_ms);
    } else {
        ++b->stray;
    }
    return false;
}

/**
 * @brief Whether @p ms have passed since @p since.
 * @param now_ms The clock, ms.
 * @param since  The start, ms.
 * @param ms     The wait.
 * @return true at and past the wait, across the clock's wrap.
 */
static bool elapsed(uint32_t now_ms, uint32_t since, uint32_t ms)
{
    return (uint32_t)(now_ms - since) >= ms;
}

/**
 * @brief Run the timers and start what is due.
 * @param b      The machine.
 * @param now_ms The clock, ms.
 */
static void run_timers(bleu_t *b, uint32_t now_ms)
{
    if (b->settle != SETTLE_NONE
        && elapsed(now_ms, b->t_settle, BLEU_SETTLE_MS)) {
        b->settle = SETTLE_NONE;
    }
    if (b->scanning && b->tok_scan != 0u
        && elapsed(now_ms, b->t_scan, BLEU_SCAN_MS)) {
        bleu_scan_stop(b, now_ms);
    }
    if (b->wr == BLEU_WR_BUSY && elapsed(now_ms, b->t_wr, BLEU_WRITE_MS)) {
        b->wr = BLEU_WR_FAILED;
        b->wr_status = b->wr_retry ? BLEU_STATUS_NOMEM : BLEU_STATUS_TIMEOUT;
        b->wr_retry = false;
        b->tok_wr = 0;
    }
    if (b->wr == BLEU_WR_BUSY && b->wr_retry && b->st == BLEU_ST_UP
        && elapsed(now_ms, b->t_retry, BLEU_NOMEM_RETRY_MS)) {
        if (push_ext(b, BLEU_ACT_WRITE_NR_EXT, b->wr_len)) {
            b->wr_retry = false;
        } else {
            b->t_retry = now_ms;    /* the queue is full: the next wait */
        }
    }
    if (b->st == BLEU_ST_CONNECTING
        && elapsed(now_ms, b->t_link, BLEU_CONNECT_MS)) {
        b->err = BLEU_ERR_CONNECT;
        b->err_status = 0;
        b->hurry = false;
        tear_down(b, now_ms);
        unanswered(b, BLEU_RETRY_MS, now_ms);
    } else if (b->tok_link != 0u && b->st != BLEU_ST_CONNECTING
               && elapsed(now_ms, b->t_link, BLEU_GATT_MS)) {
        fail(b, BLEU_ERR_GATT, 0, now_ms);
    }
    if (b->st == BLEU_ST_UP && (b->param_due || b->ent_due)
        && b->wr != BLEU_WR_BUSY && !b->rd_busy) {
        /* The PARAM first: an entry read waits for it. */
        b->rd_ent = !b->param_due;
        const uint16_t h = b->rd_ent ? b->chr_val[b->ent_idx] : b->param_val;
        if (b->rd_ent) {
            b->ent_due = false;
        } else {
            b->param_due = false;
        }
        b->rd_busy = true;
        b->t_link = now_ms;
        b->tok_link = next_token(b);
        bleu_act_t *a = push(b, BLEU_ACT_READ);
        if (a != NULL) {
            a->token = b->tok_link;
            a->h1 = h;
        }
    }
    if (b->settle != SETTLE_NONE) {
        return;
    }
    /* The GAP procedures, one at a time: the scan first. */
    if (b->scanning && b->tok_scan == 0u) {
        b->tok_scan = next_token(b);
        b->t_scan = now_ms;
        bleu_act_t *a = push(b, BLEU_ACT_SCAN);
        if (a != NULL) {
            a->token = b->tok_scan;
            a->ms = (uint16_t)BLEU_SCAN_MS;
        }
    } else if (b->st == BLEU_ST_WAIT && !b->scanning
               && elapsed(now_ms, b->t_gap, b->gap_ms)) {
        ++b->attempts;
        bleu_act_t *a = step_to(b, BLEU_ST_CONNECTING, BLEU_ACT_CONNECT, 0, 0,
                                now_ms);
        if (a != NULL) {
            a->addr = b->addr;
            a->flags = b->hurry ? BLEU_ACT_F_HURRY : 0u;
            a->cp = prof_of(b)->conn;
            a->ms = (uint16_t)BLEU_CONNECT_MS;
        }
    }
}

bool bleu_step(bleu_t *b, uint32_t now_ms, bleu_act_t *out)
{
    if (out != NULL) {
        memset(out, 0, sizeof *out);
    }
    if (b == NULL) {
        return false;
    }
    if (b->st != BLEU_ST_OFF) {
        run_timers(b, now_ms);
    } else if (b->settle != SETTLE_NONE
               && elapsed(now_ms, b->t_settle, BLEU_SETTLE_MS)) {
        b->settle = SETTLE_NONE;
    }
    if (b->q_n == 0u || out == NULL) {
        return false;
    }
    *out = b->q[b->q_head];
    b->q_head = (uint8_t)((b->q_head + 1u) % BLEU_ACT_QUEUE);
    --b->q_n;
    return true;
}
