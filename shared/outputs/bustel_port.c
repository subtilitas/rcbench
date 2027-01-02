/**
 * @file
 * @brief The poller of a telemetry sensor behind the BUSTEL_CTL and
 *        BUSTEL_DATA pages; see bustel_port.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "bustel_port.h"

#include <stddef.h>
#include <string.h>

#include "link_msg.h"
#include "link_pages_prog.h"

_Static_assert(LINK_BT_SPORT_IDS == SPORT_IDS, "FOUND has a bit an ID");
_Static_assert(SPORT_IDS <= 32u, "FOUND is 2 registers");
_Static_assert(LINK_BTC_COUNT <= LINK_MAX_REGS && LINK_BTD_COUNT <= LINK_MAX_REGS,
               "the pages");
_Static_assert(SPORT_POLL_BYTES <= BTL_TX_MAX && SPORT_ANSWER_MAX < BTL_RX_MAX,
               "a poll and its answer fit the line");

/** @brief Characters one request asks the line for. */
#define RECV_CHUNK 16u
/** @brief bustel_port_other(): bits from here up refuse every port. */
#define OTHER_ALL 0xF0u

/* --- states -------------------------------------------------------------- */

/**
 * @brief Enter a state.
 * @param p     the page
 * @param state the state
 */
static void go(bustel_port_t *p, link_bt_state_t state)
{
    p->state = (uint8_t)state;
    p->t0_ms = p->now_ms;
}

/**
 * @brief No value, no count and no poll out: another sensor or none follows.
 * @param p the page
 */
static void forget(bustel_port_t *p)
{
    bustel_read_init(&p->read, p->now_ms);
    p->inst_v = BUSTEL_PORT_NO_INST;
    p->inst_a = BUSTEL_PORT_NO_INST;
    p->polls = 0u;
    p->answers = 0u;
    p->bad = 0u;
    p->silent = 0u;
    p->asked = false;
}

/**
 * @brief Back to free: the line closed, the pin its port's.  A port that does
 *        not take the pin back keeps the page held, LINK_BT_NOT_BACK.
 * @param p the page
 * @return false when the port did not take the pin back
 */
static bool go_free(bustel_port_t *p)
{
    forget(p);
    p->id = LINK_BT_NO_ID;
    p->has_pin = false;
    if (!p->hw.give(p->hw.ctx, p->port)) {
        p->result = (uint8_t)LINK_BT_RESULT_NOT_BACK;
        go(p, LINK_BT_NOT_BACK);
        return false;
    }
    p->port = BUSTEL_PORT_NO_PIN;
    p->bus = 0xFFu;
    go(p, LINK_BT_FREE);
    return true;
}

/**
 * @brief Whether the page sends.
 * @param p the page
 * @return true in RUN and SEARCH
 */
static bool polling(const bustel_port_t *p)
{
    return p->state == (uint8_t)LINK_BT_RUN
           || p->state == (uint8_t)LINK_BT_SEARCH;
}

/**
 * @brief A stop: the pad an input at once, the values unknown, the page held.
 *        A search that was cut names no sensor to resume.
 * @param p the page
 */
static void park(bustel_port_t *p)
{
    if (!polling(p)) {
        return;
    }
    p->hw.park(p->hw.ctx);
    if (p->state == (uint8_t)LINK_BT_SEARCH) {
        p->id = LINK_BT_NO_ID;
    }
    bustel_read_init(&p->read, p->now_ms);
    p->asked = false;
    p->result = (uint8_t)LINK_BT_RESULT_CUT;
    go(p, LINK_BT_STOPPED);
}

/* --- the poll ------------------------------------------------------------ */

/**
 * @brief The poll of sensor bustel_port_t::id.
 * @param p the page
 */
static void poll(bustel_port_t *p)
{
    uint8_t byte[SPORT_POLL_BYTES];
    uint16_t chars[SPORT_POLL_BYTES];

    p->poll_ms = p->now_ms;
    p->asked = true;
    p->heard = false;
    p->answered = false;
    sport_rx_start(&p->rx);
    (void)sport_poll(p->id, byte);
    for (unsigned i = 0u; i < SPORT_POLL_BYTES; ++i) {
        chars[i] = byte[i];
    }
    (void)p->hw.send(p->hw.ctx, chars, SPORT_POLL_BYTES);
    ++p->polls;
}

/**
 * @brief A value into the readings.  Of several sensors of a kind under one
 *        ID the one with the lowest data ID counts.
 * @param p the page
 * @param v the answer of the sensor, as decoded
 */
static void value(bustel_port_t *p, const sport_value_t *v)
{
    const uint8_t inst = (uint8_t)(v->id & SPORT_DATA_INSTANCE);
    uint16_t cv;
    int16_t ca;

    if (sport_voltage_cv(v, &cv) && inst <= p->inst_v) {
        p->inst_v = inst;
        bustel_read_volt(&p->read, cv, p->now_ms);
    } else if (sport_current_ca(v, &ca) && inst <= p->inst_a) {
        p->inst_a = inst;
        bustel_read_curr(&p->read, ca, p->now_ms);
    }
}

/**
 * @brief The characters that arrived since the last pass.
 * @param p the page, with a poll out
 */
static void take(bustel_port_t *p)
{
    btl_char_t c[RECV_CHUNK];
    bool lost = false;
    unsigned got;

    do {
        got = p->hw.recv(p->hw.ctx, c, RECV_CHUNK, &lost);
        for (unsigned i = 0u; i < got && !p->answered; ++i) {
            sport_value_t v;
            sport_result_t r = SPORT_BAD_FORM;

            p->heard = true;
            if (!c[i].parity && !c[i].framing) {
                r = sport_rx_feed(&p->rx, (uint8_t)c[i].value, &v);
            }
            if (r == SPORT_MORE) {
                continue;
            }
            p->answered = true;
            if (r == SPORT_BAD_SUM || r == SPORT_BAD_FORM) {
                ++p->bad;
                continue;
            }
            ++p->answers;
            if (p->state == (uint8_t)LINK_BT_SEARCH) {
                p->found |= 1u << p->id;
            } else if (r == SPORT_VALUE) {
                value(p, &v);
            }
        }
    } while (got == RECV_CHUNK);
    if (lost && !p->answered) {
        p->answered = true;
        ++p->bad;
    }
}

/**
 * @brief The poll that ran out: what it did not bring is counted.
 * @param p the page
 */
static void judge(bustel_port_t *p)
{
    if (p->asked && !p->answered) {
        if (p->heard) {
            ++p->bad;
        } else {
            ++p->silent;
        }
    }
    p->asked = false;
}

/**
 * @brief The characters, and the next poll when it is due.
 * @param p the page, polling
 */
static void pump(bustel_port_t *p)
{
    if (p->asked) {
        take(p);
        if (p->now_ms - p->poll_ms < SPORT_POLL_MS) {
            return;
        }
        judge(p);
        if (p->state == (uint8_t)LINK_BT_SEARCH) {
            ++p->id;
            if (p->id >= SPORT_IDS) {
                p->hw.park(p->hw.ctx);
                p->id = LINK_BT_NO_ID;
                p->result = (uint8_t)LINK_BT_RESULT_DONE;
                go(p, LINK_BT_IDLE);
                return;
            }
        }
    }
    poll(p);
}

/* --- commands ------------------------------------------------------------ */

/**
 * @brief OPEN and SEARCH: the port's pin taken, unless the page has it.
 * @param p    the page
 * @param in   the frame
 * @param held takes whether the line is open on the port
 * @return why nothing started, or LINK_BT_REF_NONE
 */
static link_bt_ref_t cmd_take(bustel_port_t *p, const uint16_t *in, bool *held)
{
    const uint16_t port = in[LINK_BTC_W_PORT];

    *held = true;
    if (p->state == (uint8_t)LINK_BT_NOT_BACK) {
        return LINK_BT_REF_BUSY;
    }
    if (port >= p->hw.ports) {
        return LINK_BT_REF_TARGET;
    }
    if (p->state != (uint8_t)LINK_BT_FREE && port != p->port) {
        return LINK_BT_REF_BUSY;
    }
    if ((in[LINK_BTC_W_SENSOR] >> 8) >= (uint16_t)LINK_BT_BUS_COUNT) {
        return LINK_BT_REF_BUS;
    }
    if (in[LINK_BTC_W_CMD] == (uint16_t)LINK_BT_OP_OPEN
        && (in[LINK_BTC_W_SENSOR] & 0xFFu) >= SPORT_IDS) {
        return LINK_BT_REF_ID;
    }
    if ((p->other & (OTHER_ALL | (1u << port))) != 0u) {
        return LINK_BT_REF_HELD;
    }
    if (!p->safe) {
        return LINK_BT_REF_UNSAFE;
    }
    if (p->state != (uint8_t)LINK_BT_FREE) {
        return LINK_BT_REF_NONE;
    }
    const uint8_t pin = p->hw.pin(p->hw.ctx, (uint8_t)port);

    if (pin == BUSTEL_PORT_NO_PIN) {
        return LINK_BT_REF_NO_PIN;
    }
    /* The page holds the pin from here: the port's pulse ends with it. */
    p->pin = pin;
    p->has_pin = true;
    p->port = (uint8_t)port;
    p->bus = (uint8_t)(in[LINK_BTC_W_SENSOR] >> 8);
    if (!p->hw.take(p->hw.ctx, pin, BTL_57600_8N1_INV)) {
        *held = false;
        if (go_free(p)) {
            p->result = (uint8_t)LINK_BT_RESULT_NO_ROOM;
        }
    }
    return LINK_BT_REF_NONE;
}

/**
 * @brief OPEN and SEARCH.
 * @param p  the page
 * @param in the frame
 * @return why nothing started, or LINK_BT_REF_NONE
 */
static link_bt_ref_t cmd_start(bustel_port_t *p, const uint16_t *in)
{
    const bool search = in[LINK_BTC_W_CMD] == (uint16_t)LINK_BT_OP_SEARCH;
    bool held;
    const link_bt_ref_t r = cmd_take(p, in, &held);

    if (r != LINK_BT_REF_NONE || !held) {
        return r;
    }
    forget(p);
    p->id = search ? 0u : (uint8_t)(in[LINK_BTC_W_SENSOR] & 0xFFu);
    if (search) {
        p->found = 0u;
    }
    p->result = (uint8_t)LINK_BT_RESULT_DONE;
    go(p, search ? LINK_BT_SEARCH : LINK_BT_RUN);
    return LINK_BT_REF_NONE;
}

/**
 * @brief CLOSE: the line and the pin given back.
 * @param p the page
 * @return why not, or LINK_BT_REF_NONE
 */
static link_bt_ref_t cmd_close(bustel_port_t *p)
{
    if (p->state == (uint8_t)LINK_BT_FREE) {
        return LINK_BT_REF_NOT_OPEN;
    }
    if (go_free(p)) {
        p->result = (uint8_t)LINK_BT_RESULT_DONE;
    }
    return LINK_BT_REF_NONE;
}

/**
 * @brief RESUME: the sensor of a STOPPED page polled again.
 * @param p the page
 * @return why not, or LINK_BT_REF_NONE
 */
static link_bt_ref_t cmd_resume(bustel_port_t *p)
{
    if (p->state != (uint8_t)LINK_BT_STOPPED || p->id == LINK_BT_NO_ID) {
        return LINK_BT_REF_NOT_OPEN;
    }
    if ((p->other & OTHER_ALL) != 0u) {
        return LINK_BT_REF_HELD;
    }
    if (!p->safe) {
        return LINK_BT_REF_UNSAFE;
    }
    forget(p);
    p->result = (uint8_t)LINK_BT_RESULT_DONE;
    go(p, LINK_BT_RUN);
    return LINK_BT_REF_NONE;
}

/**
 * @brief One command.
 * @param p  the page
 * @param in the frame, its CMD in range
 * @return why nothing started, or LINK_BT_REF_NONE
 */
static link_bt_ref_t dispatch(bustel_port_t *p, const uint16_t *in)
{
    switch ((link_bt_op_t)in[LINK_BTC_W_CMD]) {
    case LINK_BT_OP_OPEN:
    case LINK_BT_OP_SEARCH:
        return cmd_start(p, in);
    case LINK_BT_OP_CLOSE:
        return cmd_close(p);
    case LINK_BT_OP_RESUME:
        return cmd_resume(p);
    case LINK_BT_OP_STOP:
    case LINK_BT_OP_NONE:
    case LINK_BT_OP_COUNT:
    default:
        park(p);
        return LINK_BT_REF_NONE;
    }
}

uint8_t bustel_port_write(bustel_port_t *p, uint8_t off, uint8_t n,
                          const uint16_t *in, uint32_t now_ms)
{
    if (p == NULL || in == NULL || off != 0u
        || n != (uint8_t)LINK_BTC_W_COUNT) {
        return LINK_NACK_BAD_RANGE;
    }
    const uint16_t cmd = in[LINK_BTC_W_CMD];

    if (cmd == (uint16_t)LINK_BT_OP_NONE || cmd >= (uint16_t)LINK_BT_OP_COUNT
        || p->hw.ports == 0u) {
        return LINK_NACK_BAD_VALUE;
    }
    p->now_ms = now_ms;
    /* The frame just taken, sent again: its answer was lost. */
    if (memcmp(in, p->last_cmd, sizeof(p->last_cmd)) == 0) {
        return 0u;
    }
    if (in[LINK_BTC_W_SEQ] != (uint16_t)(p->seq + 1u)) {
        return LINK_NACK_BAD_VALUE;
    }
    p->seq = in[LINK_BTC_W_SEQ];
    memcpy(p->last_cmd, in, sizeof(p->last_cmd));
    p->refusal = (uint8_t)dispatch(p, in);
    if (p->refusal == (uint8_t)LINK_BT_REF_NONE) {
        p->op = (uint8_t)cmd;
    }
    return 0u;
}

/* --- the pages ----------------------------------------------------------- */

/**
 * @brief A 32-bit count as a register.
 * @param v the count
 * @return v, or 65535 above it
 */
static uint16_t sat16(uint32_t v)
{
    return (uint16_t)(v > UINT16_MAX ? UINT16_MAX : v);
}

void bustel_port_read(const bustel_port_t *p, uint8_t off, uint8_t n,
                      uint16_t *out)
{
    if (p == NULL || out == NULL || (unsigned)off + n > LINK_BTC_COUNT) {
        return;
    }
    const uint16_t all[LINK_BTC_COUNT] = {
        [LINK_BTC_STATE] = p->state,
        [LINK_BTC_SEQ] = p->seq,
        [LINK_BTC_OP] = p->op,
        [LINK_BTC_RESULT] = (uint16_t)(p->result
                                       | ((uint16_t)p->refusal << 8)),
        [LINK_BTC_PIN] = p->has_pin ? p->pin : BUSTEL_PORT_NO_PIN,
        [LINK_BTC_PORT] = p->port,
        [LINK_BTC_BUS] = p->bus,
        [LINK_BTC_ID] = p->id,
        [LINK_BTC_FOUND_LO] = (uint16_t)p->found,
        [LINK_BTC_FOUND_HI] = (uint16_t)(p->found >> 16),
        [LINK_BTC_POLLS] = sat16(p->polls),
        [LINK_BTC_ANSWERS] = sat16(p->answers),
        [LINK_BTC_BAD] = sat16(p->bad),
        [LINK_BTC_SILENT] = sat16(p->silent),
        [LINK_BTC_T_MS] = sat16(p->now_ms - p->t0_ms),
        [LINK_BTC_ERR_PPM] = p->has_pin
                                 ? sat16(p->hw.err_ppm(p->hw.ctx))
                                 : 0u,
    };

    memcpy(out, all + off, (size_t)n * sizeof(out[0]));
}

void bustel_port_data(const bustel_port_t *p, uint8_t off, uint8_t n,
                      uint16_t *out, uint32_t now_ms)
{
    uint16_t all[LINK_BTD_COUNT];

    if (p == NULL || out == NULL || (unsigned)off + n > LINK_BTD_COUNT) {
        return;
    }
    bustel_read_regs(&p->read, now_ms, all);
    all[LINK_BTD_ID] = p->state == (uint8_t)LINK_BT_SEARCH ? LINK_BT_NO_ID
                                                           : p->id;
    memcpy(out, all + off, (size_t)n * sizeof(out[0]));
}

/* --- the pass ------------------------------------------------------------ */

void bustel_port_step(bustel_port_t *p, bool safe, bool stop,
                      uint32_t now_ms)
{
    if (p == NULL) {
        return;
    }
    p->now_ms = now_ms;
    p->safe = safe;
    if (!safe || stop) {
        park(p);
    }
    bustel_read_step(&p->read, now_ms);
    if (polling(p)) {
        pump(p);
    }
}

bool bustel_port_init(bustel_port_t *p, const bustel_port_hw_t *hw)
{
    if (p == NULL) {
        return false;
    }
    memset(p, 0, sizeof(*p));
    p->port = BUSTEL_PORT_NO_PIN;
    p->bus = 0xFFu;
    p->id = LINK_BT_NO_ID;
    forget(p);
    if (hw == NULL || hw->ports == 0u || hw->ports > LINK_PG_PORTS_MAX
        || hw->pin == NULL || hw->take == NULL || hw->give == NULL
        || hw->send == NULL || hw->recv == NULL || hw->park == NULL
        || hw->err_ppm == NULL) {
        return false;
    }
    p->hw = *hw;
    return true;
}

link_bt_state_t bustel_port_state(const bustel_port_t *p)
{
    return p != NULL ? (link_bt_state_t)p->state : LINK_BT_FREE;
}

uint8_t bustel_port_pin_mask(const bustel_port_t *p)
{
    return (uint8_t)(p != NULL && p->has_pin && p->port < LINK_PG_PORTS_MAX
                         ? 1u << p->port
                         : 0u);
}

bool bustel_port_rebind_refused(const bustel_port_t *p, uint8_t port,
                                uint8_t pin_was, uint8_t pin_now,
                                uint8_t func_was, uint8_t func_now)
{
    const uint8_t bit = (uint8_t)(port < LINK_PG_PORTS_MAX ? 1u << port : 0u);

    return (bustel_port_pin_mask(p) & bit) != 0u
           && (pin_was != pin_now || func_was != func_now);
}

bool bustel_port_hold(const bustel_port_t *p)
{
    return p != NULL && p->state != (uint8_t)LINK_BT_FREE;
}

void bustel_port_other(bustel_port_t *p, uint8_t mask)
{
    if (p != NULL) {
        p->other = mask;
    }
}
