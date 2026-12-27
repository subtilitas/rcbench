/**
 * @file
 * @brief A receiver's bus on a programming port behind the RX_CTL and
 *        RX_DATA pages; see rx_port.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "rx_port.h"

#include <stddef.h>
#include <string.h>

#include "link_msg.h"
#include "link_pages_prog.h"

_Static_assert(LINK_RD_BYTES == RXU_BLOCK_BYTES, "RX_DATA carries one block");
_Static_assert(LINK_RD_COUNT == RXU_BLOCK_REGS, "RX_DATA's registers");
_Static_assert(LINK_RC_COUNT <= LINK_MAX_REGS && LINK_RC_W_COUNT <= LINK_MAX_REGS
               && LINK_RD_COUNT <= LINK_MAX_REGS, "the pages");
_Static_assert(LINK_RX_OP_COUNT <= 16, "the op's field");
_Static_assert(RX_PORT_OTHER_ALL >= (1u << LINK_PG_PORTS_MAX),
               "the ports' bits");
_Static_assert(LINK_RX_BUS_PPM == (unsigned)RXU_BUS_PPM
               && LINK_RX_BUS_PPM + 1u == (unsigned)RXU_BUS_COUNT,
               "RX_CTL's bus 7 is the edge bus and the last one");
/* An edge is 2 bytes and a record never holds half of one: every request of
 * pump() is an even number of bytes, so the line returns whole edges only
 * (rxu_edge_take()). */
_Static_assert((RX_PORT_PULL_MAX & 1u) == 0u && (RX_PORT_PULL_CHUNK & 1u) == 0u
               && RX_PORT_PULL_CHUNK <= RX_PORT_PULL_MAX
               && ((RX_PORT_PULL_MAX % RX_PORT_PULL_CHUNK) == 0u),
               "the pump asks for whole edges");
_Static_assert(RX_PORT_PULL_CHUNK <= RX_PORT_DECODE_MAX
               && (RX_PORT_DECODE_MAX % RX_PORT_PULL_CHUNK) == 0u
               && RX_PORT_DECODE_MAX <= RX_PORT_PULL_MAX,
               "so does a pump whose bytes are decoded");

/* --- states -------------------------------------------------------------- */

/**
 * @brief Enter a state.
 * @param p     the page
 * @param state the state
 */
static void go(rx_port_t *p, link_rx_state_t state)
{
    p->state = (uint8_t)state;
    p->t0_ms = p->now_ms;
}

/**
 * @brief The line parked or listening.
 * @param p      the page
 * @param listen true to receive
 */
static void line_set(rx_port_t *p, bool listen)
{
    p->hw.listen(p->hw.ctx, listen);
    p->line = (uint8_t)(listen ? LINK_RX_LINE_LISTEN : LINK_RX_LINE_PARK);
}

/**
 * @brief The bus's burst and the queue empty, the counters 0.  Frames decoded
 *        here store no record: a burst without a queue counts only.
 * @param p   the page
 * @param bus the bus, an rxu_bus_t, or past the table for none
 */
static void collect_reset(rx_port_t *p, unsigned bus)
{
    const rxu_cfg_t *cfg = rxu_cfg_get(bus);

    ++p->session;
    rxu_block_init(&p->blocks);
    rxu_burst_init(&p->burst, p->frames ? NULL : &p->blocks,
                   cfg != NULL ? rxu_gap_us(cfg) : 1u);
}

/**
 * @brief Back to free: the line closed, the pin its port's.  A port that does
 *        not take the pin back keeps the page held, LINK_RX_NOT_BACK: the
 *        port stays out of PWM, and a CLOSE tries again.
 * @param p the page
 * @return false when the port did not take the pin back
 */
static bool go_free(rx_port_t *p)
{
    const bool had_pin = p->has_pin || p->state == (uint8_t)LINK_RX_NOT_BACK;

    p->has_pin = false;
    p->line = (uint8_t)LINK_RX_LINE_PARK;
    if (had_pin && !p->hw.give(p->hw.ctx)) {
        p->stopped = true;
        p->result = (uint8_t)LINK_RX_RESULT_NOT_BACK;
        go(p, LINK_RX_NOT_BACK);
        return false;
    }
    p->frames = false;
    collect_reset(p, RXU_BUS_COUNT);
    go(p, LINK_RX_FREE);
    p->stopped = false;
    p->port = RX_PORT_NO_PIN;
    p->bus = 0xFFu;
    return true;
}

/**
 * @brief Whether the held bus is the edge bus, whose table row has the edge
 *        flag (rxu_cfg_t::edge): bus 7.
 * @param p the page
 * @return true on bus 7
 */
static bool edge_bus(const rx_port_t *p)
{
    return p->bus == (uint8_t)RXU_BUS_PPM;
}

static void pump(rx_port_t *p, bool final);

/**
 * @brief A stop: the line parked at once.  The page stays held, STOPPED,
 *        until CLOSE.  Everything the line has received is taken first.
 * @param p the page
 */
static void park(rx_port_t *p)
{
    if (p->state == (uint8_t)LINK_RX_RUN) {
        /* The line takes no new character and what it pushed is in the rings
         * and the channels are stopped; then what it has received and the
         * burst under way become records and a sealed block, readable until
         * CLOSE.  An entry that did not arrive in time is counted lost. */
        const bool arrived = p->hw.quiesce == NULL
                             || p->hw.quiesce(p->hw.ctx);

        pump(p, true);
        if (!arrived) {
            rxu_burst_lost(&p->burst);
        }
        line_set(p, false);
        p->stopped = true;
        p->result = (uint8_t)LINK_RX_RESULT_CUT;
        go(p, LINK_RX_STOPPED);
    }
}

/* --- commands ------------------------------------------------------------ */

/**
 * @brief The bus a command names, and whether its frames are decoded here.
 * @param p      the page
 * @param reg    the command's BUS register
 * @param frames takes LINK_RX_BUS_FRAMES
 * @return the bus, or RXU_BUS_COUNT for one that is refused: no such bus, or
 *         the bit on a bus or a build that does not decode it
 */
static uint16_t bus_asked(const rx_port_t *p, uint16_t reg, bool *frames)
{
    const uint16_t bus = (uint16_t)(reg & (uint16_t)~LINK_RX_BUS_FRAMES);

    *frames = reg != bus;
    if (bus >= (uint16_t)RXU_BUS_COUNT
        || (*frames && !(p->hw.frames && rxbus_on_iomcu((rxbus_id_t)bus)))) {
        return (uint16_t)RXU_BUS_COUNT;
    }
    return bus;
}

/**
 * @brief OPEN: take the port's pin and listen on it.
 * @param p  the page
 * @param in the frame
 * @return why nothing started, or LINK_RX_REF_NONE
 */
static link_rx_ref_t cmd_open(rx_port_t *p, const uint16_t *in)
{
    const uint16_t port = in[LINK_RC_W_PORT];
    bool frames;
    const uint16_t bus = bus_asked(p, in[LINK_RC_W_BUS], &frames);
    uint8_t pin;

    if (p->state != (uint8_t)LINK_RX_FREE) {
        return LINK_RX_REF_BUSY;
    }
    if ((p->other & RX_PORT_OTHER_ALL) != 0u) {
        return LINK_RX_REF_HELD;
    }
    if (!p->safe) {
        return LINK_RX_REF_UNSAFE;
    }
    if (port >= p->hw.ports) {
        return LINK_RX_REF_TARGET;
    }
    if (bus >= (uint16_t)RXU_BUS_COUNT) {
        return LINK_RX_REF_BUS;
    }
    if ((p->other & (1u << port)) != 0u) {
        return LINK_RX_REF_HELD;
    }
    pin = p->hw.pin(p->hw.ctx, (uint8_t)port);
    if (pin == RX_PORT_NO_PIN) {
        return LINK_RX_REF_NO_PIN;
    }
    p->pin = pin;
    p->port = (uint8_t)port;
    p->bus = (uint8_t)bus;
    p->frames = frames;
    p->stopped = false;
    collect_reset(p, bus);
    /* The page holds the pin from here: the port's pulse ends with it. */
    p->has_pin = true;
    if (!p->hw.take(p->hw.ctx, p->port, p->pin, p->bus)) {
        if (go_free(p)) {
            p->result = (uint8_t)LINK_RX_RESULT_NO_LINE;
        }
        return LINK_RX_REF_NONE;
    }
    line_set(p, true);
    p->result = (uint8_t)LINK_RX_RESULT_DONE;
    go(p, LINK_RX_RUN);
    return LINK_RX_REF_NONE;
}

/**
 * @brief CLOSE: the line and the pin given back.
 * @param p the page
 * @return why not, or LINK_RX_REF_NONE
 */
static link_rx_ref_t cmd_close(rx_port_t *p)
{
    if (p->state == (uint8_t)LINK_RX_FREE) {
        return LINK_RX_REF_NOT_OPEN;
    }
    if (p->state != (uint8_t)LINK_RX_NOT_BACK) {
        line_set(p, false);
    }
    if (go_free(p)) {
        p->result = (uint8_t)LINK_RX_RESULT_DONE;
    }
    return LINK_RX_REF_NONE;
}

/**
 * @brief REFORMAT: the held line takes another bus.  The page keeps the pin,
 *        so the port's PWM stays off through the change; a STOPPED page
 *        listens again.
 * @param p  the page
 * @param in the frame
 * @return why nothing started, or LINK_RX_REF_NONE
 */
static link_rx_ref_t cmd_reformat(rx_port_t *p, const uint16_t *in)
{
    const uint16_t port = in[LINK_RC_W_PORT];
    bool frames;
    const uint16_t bus = bus_asked(p, in[LINK_RC_W_BUS], &frames);

    if (p->state == (uint8_t)LINK_RX_FREE) {
        return LINK_RX_REF_NOT_OPEN;
    }
    if (p->state == (uint8_t)LINK_RX_NOT_BACK) {
        return LINK_RX_REF_BUSY;
    }
    if (port != p->port) {
        return LINK_RX_REF_TARGET;
    }
    if (bus >= (uint16_t)RXU_BUS_COUNT) {
        return LINK_RX_REF_BUS;
    }
    if (!p->safe) {
        return LINK_RX_REF_UNSAFE;
    }
    line_set(p, false);
    p->bus = (uint8_t)bus;
    p->frames = frames;
    p->stopped = false;
    collect_reset(p, bus);
    if (!p->hw.reformat(p->hw.ctx, p->bus)) {
        /* The line is closed and the pin still the page's: parked, held. */
        p->line = (uint8_t)LINK_RX_LINE_PARK;
        p->stopped = true;
        p->result = (uint8_t)LINK_RX_RESULT_NO_LINE;
        go(p, LINK_RX_STOPPED);
        return LINK_RX_REF_NONE;
    }
    line_set(p, true);
    p->result = (uint8_t)LINK_RX_RESULT_DONE;
    go(p, LINK_RX_RUN);
    return LINK_RX_REF_NONE;
}

/**
 * @brief One command.
 * @param p  the page
 * @param op the operation
 * @param in the frame
 * @return why nothing started, or LINK_RX_REF_NONE
 */
static link_rx_ref_t dispatch(rx_port_t *p, link_rx_op_t op, const uint16_t *in)
{
    link_rx_ref_t r = LINK_RX_REF_NONE;

    switch (op) {
    case LINK_RX_OP_OPEN:
        r = cmd_open(p, in);
        break;
    case LINK_RX_OP_CLOSE:
        r = cmd_close(p);
        break;
    case LINK_RX_OP_REFORMAT:
        r = cmd_reformat(p, in);
        break;
    case LINK_RX_OP_ABORT:
    case LINK_RX_OP_STOP:
    case LINK_RX_OP_NONE:
    case LINK_RX_OP_COUNT:
    default:
        park(p);
        break;
    }
    if (r == LINK_RX_REF_NONE) {
        p->op = (uint8_t)op;
    }
    return r;
}

/**
 * @brief The command frame.
 * @param p  the page
 * @param in its 4 registers
 * @return 0, or LINK_NACK_BAD_VALUE for a bad frame or SEQ
 */
static uint8_t command(rx_port_t *p, const uint16_t *in)
{
    const uint16_t cmd = in[LINK_RC_W_CMD];

    if (cmd == (uint16_t)LINK_RX_OP_NONE || cmd >= (uint16_t)LINK_RX_OP_COUNT) {
        return LINK_NACK_BAD_VALUE;
    }
    /* The frame just taken, sent again: its answer was lost. */
    if (memcmp(in, p->last_cmd, sizeof(p->last_cmd)) == 0) {
        return 0u;
    }
    if (in[LINK_RC_W_SEQ] != (uint16_t)(p->seq + 1u)) {
        return LINK_NACK_BAD_VALUE;
    }
    p->seq = in[LINK_RC_W_SEQ];
    memcpy(p->last_cmd, in, sizeof(p->last_cmd));
    p->refusal = (uint8_t)dispatch(p, (link_rx_op_t)cmd, in);
    return 0u;
}

uint8_t rx_port_write(rx_port_t *p, uint8_t off, uint8_t n,
                      const uint16_t *in, uint32_t now_ms)
{
    if (p == NULL || in == NULL || n == 0u
        || (unsigned)off + n > LINK_RC_COUNT) {
        return LINK_NACK_BAD_RANGE;
    }
    p->now_ms = now_ms;
    if (off < LINK_RC_W_CMD_FRAME) {
        if (off != 0u || n != LINK_RC_W_CMD_FRAME) {
            return LINK_NACK_BAD_RANGE;
        }
        return command(p, in);
    }
    if (off != (uint8_t)LINK_RC_W_ACK || n != 1u) {
        return (unsigned)off + n > LINK_RC_W_COUNT ? LINK_NACK_READ_ONLY
                                                   : LINK_NACK_BAD_RANGE;
    }
    if (rxu_block_ack(&p->blocks, in[0])) {
        /* The block being filled is sealed behind the ones that wait, so
         * the host's next read in the same drain takes it; also while the
         * page is parked and no pass pumps: it stays readable. */
        rxu_block_flush(&p->blocks);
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
    return (uint16_t)(v > 0xFFFFu ? 0xFFFFu : v);
}

void rx_port_read(const rx_port_t *p, uint8_t off, uint8_t n, uint16_t *out)
{
    uint16_t all[LINK_RC_COUNT];
    bool held;

    if (p == NULL || out == NULL || (unsigned)off + n > LINK_RC_COUNT) {
        return;
    }
    held = p->state != (uint8_t)LINK_RX_FREE;
    memset(all, 0, sizeof(all));
    all[LINK_RC_STATE] = p->state;
    all[LINK_RC_SEQ] = p->seq;
    all[LINK_RC_OP] = p->op;
    all[LINK_RC_RESULT] = (uint16_t)(p->result | ((uint16_t)p->refusal << 8));
    all[LINK_RC_FLAGS] = (uint16_t)((p->stopped ? LINK_RC_F_STOPPED : 0u)
                                    | (p->blocks.count != 0u ? LINK_RC_F_READY
                                                             : 0u)
                                    | (p->frames ? LINK_RC_F_FRAMES : 0u));
    all[LINK_RC_LINE] = (uint16_t)(p->line
                                   | ((uint16_t)(p->has_pin ? p->pin
                                                            : RX_PORT_NO_PIN)
                                      << 8));
    all[LINK_RC_PORT] = p->port;
    all[LINK_RC_BUS] = p->bus;
    all[LINK_RC_BYTES_LO] = (uint16_t)p->burst.bytes;
    all[LINK_RC_BYTES_HI] = (uint16_t)(p->burst.bytes >> 16);
    all[LINK_RC_BURSTS] = sat16(p->burst.bursts);
    all[LINK_RC_BLOCKS] = sat16(p->blocks.sealed);
    all[LINK_RC_PARITY] = sat16(p->burst.parity);
    all[LINK_RC_FRAMING] = sat16(p->burst.framing);
    all[LINK_RC_LOST] = sat16(p->burst.lost);
    all[LINK_RC_DROPPED] = sat16(p->blocks.dropped);
    all[LINK_RC_STALE_ACKS] = sat16(p->blocks.stale_acks);
    all[LINK_RC_T_MS] = sat16(p->now_ms - p->t0_ms);
    /* An edge bus has no bit time: ERR_PPM reads 0 whatever the hook says. */
    all[LINK_RC_ERR_PPM] = held && p->state != (uint8_t)LINK_RX_NOT_BACK
                                   && !edge_bus(p)
                               ? sat16(p->hw.err_ppm(p->hw.ctx))
                               : 0u;
    for (unsigned i = 0u; i < n; ++i) {
        out[i] = all[off + i];
    }
}

void rx_port_data_read(const rx_port_t *p, uint8_t off, uint8_t n,
                       uint16_t *out)
{
    uint16_t regs[RXU_BLOCK_REGS];

    if (p == NULL || out == NULL || (unsigned)off + n > LINK_RD_COUNT) {
        return;
    }
    (void)rxu_block_front(&p->blocks, regs);
    memcpy(out, regs + off, (size_t)n * sizeof(out[0]));
}

/* --- the pass ------------------------------------------------------------ */

/**
 * @brief How long ago a byte arrived.
 * @param now_us   the 1us timer
 * @param stamp_us the byte's stamp from the same timer; one after @p now_us
 *                 arrived while the step ran
 * @return whole ms, 0 for a byte of the step's own time
 */
static uint32_t late(uint32_t now_us, uint32_t stamp_us)
{
    const uint32_t us = now_us - stamp_us;

    return us < 0x80000000u ? us / 1000u : 0u;
}

/**
 * @brief The bytes the line has received into the records and blocks, and a
 *        burst that went quiet closed.
 * @param p     the page, listening
 * @param final true when the line is about to park: the burst under way is
 *              closed whatever the wall clock says
 */
static void pump(rx_port_t *p, bool final)
{
    bool drained = false;
    const uint32_t now_us = p->hw.now_us(p->hw.ctx);
    uint32_t late_ms = 0u;

    rxu_ev_t ev[RX_PORT_PULL_CHUNK];
    /* An entry of the ring is a byte on a UART bus and an edge, 2 bytes, on
     * the edge bus. */
    const unsigned per_entry = edge_bus(p) ? RXU_EDGE_BYTES : 1u;
    /* The final pass takes everything the ring holds: it is bounded by the
     * ring's RXU_RING_ENTRIES entries, and the cap is twice that, for the
     * entries the line writes meanwhile. */
    unsigned limit = final ? 2u * RXU_RING_ENTRIES * per_entry
                           : RX_PORT_PULL_MAX;
    unsigned taken = 0u;

    /* Every limit is a whole number of requests, and a step's first request
     * says whether its bytes are decoded. */
    while (taken < limit) {
        const size_t want = RX_PORT_PULL_CHUNK;
        bool lost = false;
        const size_t got = p->hw.pull(p->hw.ctx, ev, want, &lost);

        if (lost) {
            rxu_burst_lost(&p->burst);
            if (!final && p->tap_lost != NULL) {
                p->tap_lost(p->tap_ctx);
            }
        }
        for (size_t i = 0u; i < got; ++i) {
            /* Not a byte a stop drains: the stop's frame is not applied. */
            if (!final && p->tap != NULL) {
                late_ms = late(now_us, ev[i].stamp_us);
                if (p->tap(p->tap_ctx, &ev[i], p->now_ms, late_ms)) {
                    limit = RX_PORT_DECODE_MAX;
                }
            }
            rxu_burst_byte(&p->burst, &ev[i]);
        }
        taken += (unsigned)got;
        if (got < want) {
            drained = true;
            break;
        }
    }
    if (p->tap != NULL) {
        /* The bytes of a stop are not given: late_ms is 0 then. */
        (void)p->tap(p->tap_ctx, NULL, p->now_ms, drained ? 0u : late_ms);
    }
    /* A spent budget is no idle line: bytes may still wait, and the next
     * byte's own stamp decides where the burst ends. */
    if (final) {
        rxu_burst_idle(&p->burst, p->burst.last_us + p->burst.gap_us);
    } else if (drained) {
        rxu_burst_idle(&p->burst, p->hw.now_us(p->hw.ctx));
    }
    rxu_block_seal(&p->blocks);
}

void rx_port_step(rx_port_t *p, bool safe, bool stop, uint32_t now_ms)
{
    if (p == NULL) {
        return;
    }
    p->now_ms = now_ms;
    p->safe = safe;
    if (!safe || stop) {
        park(p);
    }
    if (p->state == (uint8_t)LINK_RX_RUN) {
        pump(p, false);
    }
}

void rx_port_tap(rx_port_t *p, rx_port_tap_fn tap, rx_port_lost_fn lost,
                 void *ctx)
{
    if (p != NULL) {
        p->tap = tap;
        p->tap_lost = lost;
        p->tap_ctx = ctx;
    }
}

bool rx_port_init(rx_port_t *p, const rx_port_hw_t *hw)
{
    if (p == NULL) {
        return false;
    }
    memset(p, 0, sizeof(*p));
    p->port = RX_PORT_NO_PIN;
    p->bus = 0xFFu;
    collect_reset(p, RXU_BUS_COUNT);
    if (hw == NULL || hw->ports == 0u || hw->ports > LINK_PG_PORTS_MAX
        || hw->pin == NULL || hw->take == NULL || hw->give == NULL
        || hw->reformat == NULL
        || hw->listen == NULL || hw->pull == NULL || hw->now_us == NULL
        || hw->err_ppm == NULL) {
        return false;
    }
    p->hw = *hw;
    return true;
}

link_rx_state_t rx_port_state(const rx_port_t *p)
{
    return p != NULL ? (link_rx_state_t)p->state : LINK_RX_FREE;
}

uint8_t rx_port_pin_mask(const rx_port_t *p)
{
    return (uint8_t)(p != NULL && p->has_pin && p->port < LINK_PG_PORTS_MAX
                         ? 1u << p->port
                         : 0u);
}

bool rx_port_rebind_refused(const rx_port_t *p, uint8_t port, uint8_t pin_was,
                            uint8_t pin_now, uint8_t func_was,
                            uint8_t func_now)
{
    return (rx_port_pin_mask(p) & (uint8_t)(port < 8u ? 1u << port : 0u)) != 0u
           && (pin_was != pin_now || func_was != func_now);
}

bool rx_port_hold(const rx_port_t *p)
{
    return p != NULL && p->state != (uint8_t)LINK_RX_FREE;
}

void rx_port_other(rx_port_t *p, uint8_t mask)
{
    if (p != NULL) {
        p->other = mask;
    }
}

uint8_t rx_port_others(uint8_t servo_ports, bool esc, bool yge, bool update,
                       uint8_t rail)
{
    uint8_t m = (uint8_t)(rail & ~RX_PORT_OTHER_ALL);

    m |= servo_ports != 0u ? RX_PORT_OTHER_SERVO : 0u;
    m |= esc ? RX_PORT_OTHER_ESC : 0u;
    m |= yge ? RX_PORT_OTHER_YGE : 0u;
    m |= update ? RX_PORT_OTHER_UPDATE : 0u;
    return m;
}
