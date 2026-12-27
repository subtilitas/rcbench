/**
 * @file
 * @brief The servo node's throttle and page subscriptions:
 *        RCNODE_OP_SRV_THR, RCNODE_OP_SRV_SUB, RCNODE_OP_SRV_STALL,
 *        RCNODE_OP_SRV_RUN, RCNODE_OP_SRV_GRANT and RCNODE_OP_SRV_WHO as control writes, and
 *        RCNODE_T_SRV_PAGE: encode and decode (rcnode_sub.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "rcnode_sub.h"
#include "rcnode_int.h"

#include <string.h>

/**
 * @brief Write a 16-bit value, little-endian.
 *
 * @param b The destination.
 * @param v The value.
 */
static void put16(uint8_t *b, uint16_t v)
{
    b[0] = (uint8_t)(v & 0xFFu);
    b[1] = (uint8_t)(v >> 8);
}

/**
 * @brief Read a 16-bit value, little-endian.
 *
 * @param b The source.
 * @return 0 to 65535.
 */
static uint16_t get16(const uint8_t *b)
{
    return (uint16_t)(b[0] | ((unsigned)b[1] << 8));
}

/* ------------------------------------------------- the control writes */

size_t rcnode_sub_ctl_len(uint8_t op)
{
    if (op == RCNODE_OP_SRV_RUN) {
        return 4u;
    }
    if (op == RCNODE_OP_SRV_GRANT) {
        return 6u + 2u * RCNODE_GRANT_MVS;
    }
    if (op == RCNODE_OP_SRV_WHO) {
        return 1u + RCNODE_UNAME_MAX;
    }
    return (op == RCNODE_OP_SRV_THR || op == RCNODE_OP_SRV_SUB
            || op == RCNODE_OP_SRV_STALL) ? 6u : 0u;
}

/**
 * @brief Whether a RCNODE_OP_SRV_GRANT is in range: a number, a port, roles
 *        and one set point or more, with nothing after the first 0.
 * @param c The write.
 * @return true when a RCNODE_OP_SRV_GRANT is in range.
 */
static bool grant_ok(const rcnode_ctl_t *c)
{
    bool ok = c->run != 0u && c->arm != 0u && c->run_port >= 1u
              && c->run_port <= RCNODE_SRV_CH && c->run_mv[0] != 0u;
    for (unsigned i = 0u; i < RCNODE_GRANT_MVS; ++i) {
        const uint16_t mv = c->run_mv[i];
        ok = ok && (mv == 0u || (mv >= RCNODE_SMV_MIN && mv <= RCNODE_SMV_MAX
                                 && (i == 0u || c->run_mv[i - 1u] != 0u)));
    }
    return ok;
}

/** @brief Whether a RCNODE_OP_SRV_WHO names somebody: printable characters
 *         without a space, and nothing after the first 0.  @param c It.
 *  @return true when a RCNODE_OP_SRV_WHO names somebody. */
static bool who_ok(const rcnode_ctl_t *c)
{
    bool ok = c->name[0] != '\0';
    for (unsigned i = 0u; i < RCNODE_UNAME_MAX; ++i) {
        const char ch = c->name[i];
        ok = ok && (ch == '\0' || (ch >= '!' && ch <= '~'
                                   && (i == 0u || c->name[i - 1u] != '\0')));
    }
    return ok;
}

bool rcnode_sub_ctl_ok(const rcnode_ctl_t *c)
{
    if (c->op == RCNODE_OP_SRV_RUN) {
        return c->run_on <= RCNODE_RUN_NEXT
               && (c->run_on == RCNODE_RUN_BEGIN) == (c->arm != 0u)
               && (c->run_on == RCNODE_RUN_GRANTED) == (c->run != 0u);
    }
    if (c->op == RCNODE_OP_SRV_GRANT) {
        return grant_ok(c);
    }
    if (c->op == RCNODE_OP_SRV_WHO) {
        return who_ok(c);
    }
    if (c->op == RCNODE_OP_SRV_THR) {
        return c->thr <= RCNODE_THR_MAX && c->thr_mask != 0u
               && (c->thr_mask & (uint16_t)~RCNODE_SPT_PORTS) == 0u;
    }
    if (c->op == RCNODE_OP_SRV_STALL) {
        if ((c->stall_mask & (uint16_t)~RCNODE_SPT_PORTS) != 0u) {
            return false;
        }
        return c->stall_mask == 0u
               || (c->stall_ma >= 1u && c->stall_ma <= RCNODE_STALL_MA_MAX
                   && c->stall_wins >= 1u && c->stall_wins <= RCNODE_STALL_WINS_MAX);
    }
    if (c->op == RCNODE_OP_SRV_SUB) {
        if (c->sub_slot >= RCNODE_SUB_SLOTS || c->sub_period > RCNODE_SUB_PERIOD_MAX) {
            return false;
        }
        return c->sub_period == 0u
               || (c->sub_count >= 1u && c->sub_count <= RCNODE_SUB_COUNT_MAX
                   && (unsigned)c->sub_off + c->sub_count <= RCNODE_SUB_COUNT_MAX);
    }
    return true;
}

void rcnode_sub_ctl_put(const rcnode_ctl_t *c, uint8_t *out)
{
    if (c->op == RCNODE_OP_SRV_RUN) {
        out[1] = c->run_on;
        put16(out + 2, c->run_on == RCNODE_RUN_GRANTED ? c->run : c->arm);
    } else if (c->op == RCNODE_OP_SRV_GRANT) {
        put16(out + 1, c->run);
        out[3] = c->run_port;
        put16(out + 4, c->arm);
        for (unsigned i = 0u; i < RCNODE_GRANT_MVS; ++i) {
            put16(out + 6u + (size_t)2u * i, c->run_mv[i]);
        }
    } else if (c->op == RCNODE_OP_SRV_WHO) {
        memcpy(out + 1, c->name, RCNODE_UNAME_MAX);
    } else if (c->op == RCNODE_OP_SRV_THR) {
        out[1] = c->thr_seq;
        put16(out + 2, c->thr);
        put16(out + 4, c->thr_mask);
    } else if (c->op == RCNODE_OP_SRV_SUB) {
        out[1] = c->sub_slot;
        out[2] = c->sub_page;
        out[3] = c->sub_off;
        out[4] = c->sub_count;
        out[5] = c->sub_period;
    } else if (c->op == RCNODE_OP_SRV_STALL) {
        put16(out + 1, c->stall_mask);
        put16(out + 3, c->stall_ma);
        out[5] = c->stall_wins;
    }
}

void rcnode_sub_ctl_get(const uint8_t *b, rcnode_ctl_t *c)
{
    if (c->op == RCNODE_OP_SRV_RUN) {
        c->run_on = b[1];
        *(c->run_on == RCNODE_RUN_GRANTED ? &c->run : &c->arm) = get16(b + 2);
    } else if (c->op == RCNODE_OP_SRV_GRANT) {
        c->run = get16(b + 1);
        c->run_port = b[3];
        c->arm = get16(b + 4);
        for (unsigned i = 0u; i < RCNODE_GRANT_MVS; ++i) {
            c->run_mv[i] = get16(b + 6u + (size_t)2u * i);
        }
    } else if (c->op == RCNODE_OP_SRV_WHO) {
        memcpy(c->name, b + 1, RCNODE_UNAME_MAX);
        c->name[RCNODE_UNAME_MAX] = '\0';
    } else if (c->op == RCNODE_OP_SRV_THR) {
        c->thr_seq = b[1];
        c->thr = get16(b + 2);
        c->thr_mask = get16(b + 4);
    } else if (c->op == RCNODE_OP_SRV_SUB) {
        c->sub_slot = b[1];
        c->sub_page = b[2];
        c->sub_off = b[3];
        c->sub_count = b[4];
        c->sub_period = b[5];
    } else if (c->op == RCNODE_OP_SRV_STALL) {
        c->stall_mask = get16(b + 1);
        c->stall_ma = get16(b + 3);
        c->stall_wins = b[5];
    }
}

/* ------------------------------------------------------- the packet */

size_t rcnode_page_len(uint8_t n)
{
    if (n > RCNODE_SUB_COUNT_MAX) {
        return 0u;
    }
    return RCNODE_PAGE_HDR_LEN + 2u * (size_t)n;
}

/**
 * @brief Whether a packet's fields are in range.
 *
 * @param p The packet.
 * @return true when they are.
 */
static bool page_ok(const rcnode_page_t *p)
{
    if (p->slot >= RCNODE_SUB_SLOTS || p->status > RCNODE_SUB_STATUS_MAX
        || p->n > RCNODE_SUB_COUNT_MAX) {
        return false;
    }
    return p->status == RCNODE_SUB_DATA ? p->n != 0u : p->n == 0u;
}

size_t rcnode_enc_page(const rcnode_page_t *p, uint8_t *out, size_t cap)
{
    if (p == NULL || out == NULL || !page_ok(p)) {
        return 0u;
    }
    const size_t len = rcnode_page_len(p->n);
    if (cap < len) {
        return 0u;
    }
    out[0] = RCNODE_T_SRV_PAGE;
    out[1] = p->hdr.seq;
    for (unsigned i = 0; i < 4u; ++i) {
        out[2u + i] = (uint8_t)((p->hdr.t_node >> (8u * i)) & 0xFFu);
    }
    out[6] = p->slot;
    out[7] = p->status;
    out[8] = p->page;
    out[9] = p->off;
    out[10] = p->n;
    out[11] = p->why;
    put16(out + 12, p->age_ms);
    for (unsigned k = 0; k < p->n; ++k) {
        put16(out + RCNODE_PAGE_HDR_LEN + (size_t)2u * k, p->regs[k]);
    }
    return len;
}

rcnode_err_t rcnode_dec_page(const uint8_t *b, size_t len, rcnode_page_t *out)
{
    if (b == NULL || out == NULL) {
        return RCNODE_ERR_ARG;
    }
    if (len == 0u) {
        return RCNODE_ERR_LEN;
    }
    if (b[0] != RCNODE_T_SRV_PAGE) {
        return RCNODE_ERR_TYPE;
    }
    if (len < RCNODE_PAGE_HDR_LEN) {
        return RCNODE_ERR_LEN;
    }
    const uint8_t n = b[10];
    if (n > RCNODE_SUB_COUNT_MAX) {
        return len > RCNODE_PAGE_MAX ? RCNODE_ERR_LEN : RCNODE_ERR_RANGE;
    }
    if (len != rcnode_page_len(n)) {
        return RCNODE_ERR_LEN;
    }
    memset(out, 0, sizeof *out);
    out->hdr.type = b[0];
    out->hdr.seq = b[1];
    out->hdr.t_node = (uint32_t)b[2] | ((uint32_t)b[3] << 8)
                      | ((uint32_t)b[4] << 16) | ((uint32_t)b[5] << 24);
    out->slot = b[6];
    out->status = b[7];
    out->page = b[8];
    out->off = b[9];
    out->n = n;
    out->why = b[11];
    out->age_ms = get16(b + 12);
    for (unsigned k = 0; k < n; ++k) {
        out->regs[k] = get16(b + RCNODE_PAGE_HDR_LEN + (size_t)2u * k);
    }
    return page_ok(out) ? RCNODE_OK : RCNODE_ERR_RANGE;
}

uint32_t rcnode_page_stale_ms(uint8_t period)
{
    if (period == 0u || period > RCNODE_SUB_PERIOD_MAX) {
        return 0u;
    }
    return 2u * RCNODE_SUB_STEP_MS * period + 100u;
}
