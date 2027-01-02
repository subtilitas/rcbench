/**
 * @file
 * @brief The panel's end of BUSTEL_CTL and BUSTEL_DATA.  See bustel_link.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "bustel_link.h"

#include <string.h>

#include "link_page_ids.h"
#include "link_pages_identity.h"

_Static_assert(sizeof(((rx_link_xfer_t *)0)->regs)
                   == LINK_BTC_W_COUNT * sizeof(uint16_t),
               "a command fits an exchange");

/**
 * @brief The page's state as last read.
 * @param l The module.
 * @return A link_bt_state_t; LINK_BT_FREE before the first read.
 */
static uint8_t state(const bustel_link_t *l)
{
    return (uint8_t)l->regs[LINK_BTC_STATE];
}

/**
 * @brief Whether the sensor is wanted on a port there is.
 * @param l The module.
 * @return true for both.
 */
static bool wanted(const bustel_link_t *l)
{
    return l->want_on && l->want_port < BUSTEL_LINK_PORTS;
}

void bustel_link_init(bustel_link_t *l)
{
    memset(l, 0, sizeof(*l));
    l->want_port = (uint8_t)BUSTEL_LINK_PORTS;
    l->want_id = (uint8_t)LINK_BT_NO_ID;
}

/**
 * @brief Forgets what was read and the command in flight; a search cut
 *        here is owed again.
 * @param l The module.
 */
static void forget(bustel_link_t *l)
{
    l->known = false;
    l->have = false;
    l->judge = false;
    l->backoff = false;
    l->no_room = false;
    l->ref = (uint8_t)LINK_BT_REF_NONE;
    l->tries = 0u;
    l->search_owed = l->search_owed || l->searching;
    l->searching = false;
    memset(l->regs, 0, sizeof(l->regs));
}

void bustel_link_came_up(bustel_link_t *l, uint16_t minor, uint16_t caps)
{
    forget(l);
    l->up = true;
    l->has_page = minor >= LINK_MINOR_BUSTEL
                  && (caps & (uint16_t)LINK_CAP_BUSTEL) != 0u;
    l->poll_now = true;
}

void bustel_link_lost(bustel_link_t *l)
{
    forget(l);
    l->up = false;
    l->stop_owed = false;     /* the IOmcu stops on the lost link itself */
}

void bustel_link_want(bustel_link_t *l, bool on, uint8_t port, uint8_t id)
{
    if (on == l->want_on && port == l->want_port && id == l->want_id) {
        return;
    }
    if (on != l->want_on || port != l->want_port) {
        /* Another port has other sensors. */
        l->found = 0u;
        l->searching = false;
        l->search_owed = false;
    }
    l->want_on = on;
    l->want_port = port;
    l->want_id = id;
    l->backoff = false;
    l->no_room = false;
    l->ref = (uint8_t)LINK_BT_REF_NONE;
    if (wanted(l) && id == (uint8_t)LINK_BT_NO_ID) {
        l->search_owed = true;
    }
}

void bustel_link_search(bustel_link_t *l)
{
    if (wanted(l)) {
        l->search_owed = true;
        l->backoff = false;
    }
}

void bustel_link_stop(bustel_link_t *l)
{
    l->stop_owed = true;
}

void bustel_link_hold(bustel_link_t *l, bool held)
{
    l->held = held;
}

/**
 * @brief The command that brings the page to what is wanted.
 * @param l      The module.
 * @param now_ms The time, ms.
 * @return A link_bt_op_t; LINK_BT_OP_NONE when nothing is owed.
 */
static link_bt_op_t next_op(bustel_link_t *l, uint32_t now_ms)
{
    const uint8_t st = state(l);
    const bool polls = st == LINK_BT_RUN || st == LINK_BT_SEARCH;

    if (polls && (l->stop_owed || l->held)) {
        return LINK_BT_OP_STOP;
    }
    l->stop_owed = false;
    if (l->backoff) {
        if ((uint32_t)(now_ms - l->refused_ms) < BUSTEL_LINK_RETRY_MS) {
            return LINK_BT_OP_NONE;
        }
        l->backoff = false;
    }
    if (st != LINK_BT_FREE
        && (!wanted(l) || st == LINK_BT_NOT_BACK
            || (uint8_t)l->regs[LINK_BTC_PORT] != l->want_port)) {
        return LINK_BT_OP_CLOSE;
    }
    if (!wanted(l) || l->held) {
        return LINK_BT_OP_NONE;
    }
    if (l->search_owed) {
        return LINK_BT_OP_SEARCH;
    }
    if (l->want_id == (uint8_t)LINK_BT_NO_ID || st == LINK_BT_SEARCH) {
        return LINK_BT_OP_NONE;
    }
    const bool same = (uint8_t)l->regs[LINK_BTC_ID] == l->want_id;
    if (st == LINK_BT_STOPPED && same) {
        return LINK_BT_OP_RESUME;
    }
    return (st == LINK_BT_RUN && same) ? LINK_BT_OP_NONE : LINK_BT_OP_OPEN;
}

/**
 * @brief One exchange, counted: the page is unknown after
 *        BUSTEL_LINK_RETRIES without an answer in a row.
 * @param l    The module.
 * @param x    The exchange.
 * @param regs Receives a read.
 * @param xchg The carrier.
 * @param ctx  Its context.
 * @return true when the IOmcu acknowledged.
 */
static bool exchange(bustel_link_t *l, const rx_link_xfer_t *x, uint16_t *regs,
                     rx_link_xchg_fn xchg, void *ctx)
{
    const int r = xchg(ctx, x, regs);

    if (r != RX_LINK_NO_ANSWER) {
        l->tries = 0u;
    } else if (l->tries < BUSTEL_LINK_RETRIES) {
        ++l->tries;
        if (l->tries == BUSTEL_LINK_RETRIES) {
            l->known = false;
            l->have = false;
        }
    }
    return r == RX_LINK_ACK;
}

/**
 * @brief Follows a search to its end, and a command's refusal.
 * @param l      The module.
 * @param now_ms The time, ms.
 */
static void judge(bustel_link_t *l, uint32_t now_ms)
{
    const uint8_t st = state(l);

    if (l->judge) {
        l->judge = false;
        l->ref = (uint8_t)(l->regs[LINK_BTC_RESULT] >> 8);
        l->no_room = st == LINK_BT_FREE
                     && (l->regs[LINK_BTC_RESULT] & 0xFFu)
                            == (uint16_t)LINK_BT_RESULT_NO_ROOM;
        if (l->ref != (uint8_t)LINK_BT_REF_NONE || l->no_room) {
            l->backoff = true;
            l->refused_ms = now_ms;
        }
    }
    if (l->searching && st != LINK_BT_SEARCH) {
        l->searching = false;
        if (st == LINK_BT_IDLE) {
            l->found = (uint32_t)l->regs[LINK_BTC_FOUND_LO]
                       | ((uint32_t)l->regs[LINK_BTC_FOUND_HI] << 16);
            ++l->searches;
        } else {
            l->search_owed = true;      /* cut or refused: still to be done */
        }
    }
    if (st != LINK_BT_RUN) {
        l->have = false;
    }
}

/**
 * @brief Writes a command.
 * @param l    The module.
 * @param op   The command.
 * @param xchg The carrier.
 * @param ctx  Its context.
 */
static void command(bustel_link_t *l, link_bt_op_t op, rx_link_xchg_fn xchg,
                    void *ctx)
{
    const uint8_t id = (op == LINK_BT_OP_OPEN) ? l->want_id : 0u;
    const rx_link_xfer_t x = {
        true, LINK_PAGE_BUSTEL_CTL, 0u, LINK_BTC_W_COUNT,
        { (uint16_t)op, (uint16_t)(l->regs[LINK_BTC_SEQ] + 1u),
          (l->want_port < BUSTEL_LINK_PORTS) ? l->want_port : 0u,
          (uint16_t)(((uint16_t)LINK_BT_BUS_SPORT << 8) | id) },
    };

    l->poll_now = true;       /* the state after it, or after a refusal */
    if (!exchange(l, &x, NULL, xchg, ctx)) {
        return;
    }
    l->judge = true;
    l->have = false;
    if (op == LINK_BT_OP_STOP) {
        l->stop_owed = false;
    }
    if (op == LINK_BT_OP_SEARCH) {
        l->search_owed = false;
        l->searching = true;
    }
}

unsigned bustel_link_service(bustel_link_t *l, uint32_t now_ms,
                             rx_link_xchg_fn xchg, void *ctx)
{
    if (!l->up || !l->has_page) {
        return 0u;
    }
    if (l->known && !l->poll_now) {
        const link_bt_op_t op = next_op(l, now_ms);
        if (op != LINK_BT_OP_NONE) {
            command(l, op, xchg, ctx);
            return 1u;
        }
    }
    /* Nothing wanted and the page free: it is asked nothing. */
    if (l->known && !l->poll_now && !wanted(l)) {
        return 0u;
    }
    if (l->poll_now
        || (uint32_t)(now_ms - l->status_ms) >= BUSTEL_LINK_STATUS_MS) {
        const rx_link_xfer_t x = { false, LINK_PAGE_BUSTEL_CTL, 0u,
                                   LINK_BTC_COUNT, { 0u } };
        uint16_t regs[LINK_BTC_COUNT] = { 0u };
        l->poll_now = false;
        l->status_ms = now_ms;
        if (exchange(l, &x, regs, xchg, ctx)) {
            memcpy(l->regs, regs, sizeof(regs));
            l->known = true;
            judge(l, now_ms);
        }
        return 1u;
    }
    if (l->known && state(l) == LINK_BT_RUN
        && (uint32_t)(now_ms - l->data_ms) >= BUSTEL_LINK_DATA_MS) {
        const rx_link_xfer_t x = { false, LINK_PAGE_BUSTEL_DATA, 0u,
                                   LINK_BTD_COUNT, { 0u } };
        uint16_t regs[LINK_BTD_COUNT] = { 0u };
        l->data_ms = now_ms;
        if (exchange(l, &x, regs, xchg, ctx)) {
            memcpy(l->data, regs, sizeof(regs));
            l->read_ms = now_ms;
            l->have = true;
        }
        return 1u;
    }
    return 0u;
}

/**
 * @brief The values that are measured now, into the feed.
 * @param l      The module.
 * @param now_ms The time, ms.
 * @param out    Its values are set.
 */
static void values(const bustel_link_t *l, uint32_t now_ms, bustel_feed_t *out)
{
    const uint32_t since = (uint32_t)(now_ms - l->read_ms);
    uint32_t v_age;
    uint32_t a_age;

    if (!l->have || since > LINK_BT_FRESH_MS
        || (uint8_t)l->data[LINK_BTD_ID] != (uint8_t)l->regs[LINK_BTC_ID]) {
        return;
    }
    v_age = l->data[LINK_BTD_V_AGE] + since;
    a_age = l->data[LINK_BTD_A_AGE] + since;
    out->volt_ok = (l->data[LINK_BTD_FLAGS] & (uint16_t)LINK_BTD_F_VOLT) != 0u
                   && v_age <= LINK_BT_FRESH_MS;
    out->curr_ok = (l->data[LINK_BTD_FLAGS] & (uint16_t)LINK_BTD_F_CURR) != 0u
                   && a_age <= LINK_BT_FRESH_MS;
    if (out->volt_ok) {
        out->volts = (float)l->data[LINK_BTD_VOLT] / 100.0f;
        out->age_ms = (uint16_t)v_age;
    }
    if (out->curr_ok) {
        out->amps = (float)(int16_t)l->data[LINK_BTD_CURR] / 100.0f;
        if (a_age > out->age_ms) {
            out->age_ms = (uint16_t)a_age;
        }
    }
    if (!out->volt_ok && !out->curr_ok) {
        return;
    }
    out->iv_mean = l->data[LINK_BTD_IV_MEAN];
    out->iv_max = l->data[LINK_BTD_IV_MAX];
    out->iv_n = l->data[LINK_BTD_IV_N];
    if (out->iv_n > 0u && out->iv_max > BUSTEL_LINK_GRADE_MS) {
        out->grade = (uint8_t)BUSTEL_GRADE_MEASURE;
    } else if (out->iv_n >= BUSTEL_LINK_GRADE_N) {
        out->grade = (uint8_t)BUSTEL_GRADE_SOURCE;
    }
}

/**
 * @brief The state of a page that answers and a sensor that is wanted.
 * @param l   The module.
 * @param out The feed, its values set.
 * @return A bustel_state_t.
 */
static bustel_state_t page_state(const bustel_link_t *l,
                                 const bustel_feed_t *out)
{
    const uint8_t st = state(l);

    if (l->held || st == LINK_BT_STOPPED) {
        return BUSTEL_STOPPED;
    }
    if (l->no_room) {
        return BUSTEL_NO_ROOM;
    }
    if (l->ref != (uint8_t)LINK_BT_REF_NONE) {
        return BUSTEL_REFUSED;
    }
    if (l->searching || l->search_owed || st == LINK_BT_SEARCH) {
        return BUSTEL_SEARCHING;
    }
    if (l->want_id == (uint8_t)LINK_BT_NO_ID) {
        return l->found != 0u ? BUSTEL_CHOOSE : BUSTEL_NONE_FOUND;
    }
    if (st != LINK_BT_RUN) {
        return BUSTEL_ASKING;
    }
    if (out->volt_ok || out->curr_ok) {
        return BUSTEL_LIVE;
    }
    return l->regs[LINK_BTC_POLLS] >= BUSTEL_LINK_SILENT_POLLS
               ? BUSTEL_NO_ANSWER : BUSTEL_ASKING;
}

void bustel_link_feed(const bustel_link_t *l, uint32_t now_ms,
                      bustel_feed_t *out)
{
    memset(out, 0, sizeof(*out));
    out->id = (uint8_t)LINK_BT_NO_ID;
    out->found = l->found;
    out->searches = l->searches;
    if (!l->want_on) {
        out->state = (uint8_t)BUSTEL_OFF;
    } else if (l->want_port >= BUSTEL_LINK_PORTS) {
        out->state = (uint8_t)BUSTEL_NO_PORT;
    } else if (!l->up || (l->has_page && !l->known)) {
        out->state = (uint8_t)BUSTEL_NO_LINK;
    } else if (!l->has_page) {
        out->state = (uint8_t)BUSTEL_TOO_OLD;
    } else {
        if (state(l) == LINK_BT_RUN) {
            out->id = (uint8_t)l->regs[LINK_BTC_ID];
            values(l, now_ms, out);
        }
        out->state = (uint8_t)page_state(l, out);
        out->ref = (out->state == (uint8_t)BUSTEL_REFUSED) ? l->ref : 0u;
    }
}
