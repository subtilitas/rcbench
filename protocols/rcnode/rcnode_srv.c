/**
 * @file
 * @brief The servo node's frames, RCNODE_T_SRV, RCNODE_T_SRV_PW,
 *        RCNODE_T_SRV_WIN and RCNODE_T_SRV_PASS, and the servo operations
 *        from RCNODE_OP_SRV_WINREP on: encode and decode.  See rcnode.h for
 *        the layouts.
 *
 * SPDX-License-Identifier: MIT
 */

#include "rcnode.h"
#include "rcnode_int.h"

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

/**
 * @brief Whether a frame's panel and arm fields are in range.
 *
 * @param s The frame.
 * @return true when they are.
 */
static bool srv_ok(const rcnode_srv_t *s)
{
    return s->panel <= RCNODE_SRV_STOPPED && s->arm <= RCNODE_SRV_ARM_ASK;
}

size_t rcnode_enc_srv(const rcnode_srv_t *p, uint8_t *out, size_t cap)
{
    if (p == NULL || out == NULL || cap < RCNODE_SRV_LEN || !srv_ok(p)) {
        return 0u;
    }
    out[0] = RCNODE_T_SRV;
    out[1] = p->hdr.seq;
    for (unsigned i = 0; i < 4u; ++i) {
        out[2u + i] = (uint8_t)((p->hdr.t_node >> (8u * i)) & 0xFFu);
    }
    out[6] = p->panel;
    out[7] = p->arm;
    put16(out + 8, p->flags);
    out[10] = p->board;
    out[11] = p->minor;
    put16(out + 12, p->faults);
    put16(out + 14, p->tripped);
    put16(out + 16, p->fitted);
    put16(out + 18, (uint16_t)((p->port_on & RCNODE_SPT_PORTS)
                               | (p->sup_off ? RCNODE_SRV_PORT_SUP_OFF : 0u)
                               | (p->unread ? RCNODE_SRV_PORT_UNREAD : 0u)));
    put16(out + 20, p->rail_mv);
    put16(out + 22, p->vin_mv);
    out[24] = p->events;
    out[25] = p->arm_why;
    return RCNODE_SRV_LEN;
}

rcnode_err_t rcnode_srv_body(const uint8_t *b, rcnode_srv_t *s)
{
    s->hdr.type = b[0];
    s->hdr.seq = b[1];
    s->hdr.t_node = (uint32_t)b[2] | ((uint32_t)b[3] << 8)
                    | ((uint32_t)b[4] << 16) | ((uint32_t)b[5] << 24);
    s->panel = b[6];
    s->arm = b[7];
    s->flags = get16(b + 8);
    s->board = b[10];
    s->minor = b[11];
    s->faults = get16(b + 12);
    s->tripped = get16(b + 14);
    s->fitted = get16(b + 16);
    const uint16_t ports = get16(b + 18);
    s->port_on = (uint16_t)(ports & RCNODE_SPT_PORTS);
    s->sup_off = (ports & RCNODE_SRV_PORT_SUP_OFF) != 0u;
    s->unread = (ports & RCNODE_SRV_PORT_UNREAD) != 0u;
    s->rail_mv = get16(b + 20);
    s->vin_mv = get16(b + 22);
    s->events = b[24];
    s->arm_why = b[25];
    return srv_ok(s) ? RCNODE_OK : RCNODE_ERR_RANGE;
}

/**
 * @brief Whether a rail packet's result, why and state are in range.
 *
 * @param s The packet.
 * @return true when they are.
 */
static bool srv_pw_ok(const rcnode_srv_pw_t *s)
{
    return s->result <= RCNODE_SPW_ALL_OFF && s->why <= RCNODE_SPY_GRANT
           && (s->state <= RCNODE_SPS_MAX || s->state == RCNODE_SPS_NONE);
}

size_t rcnode_enc_srv_pw(const rcnode_srv_pw_t *p, uint8_t *out, size_t cap)
{
    if (p == NULL || out == NULL || cap < RCNODE_SRV_PW_LEN || !srv_pw_ok(p)) {
        return 0u;
    }
    out[0] = RCNODE_T_SRV_PW;
    out[1] = p->hdr.seq;
    for (unsigned i = 0; i < 4u; ++i) {
        out[2u + i] = (uint8_t)((p->hdr.t_node >> (8u * i)) & 0xFFu);
    }
    out[6] = p->seq_end;
    out[7] = p->result;
    out[8] = p->why;
    out[9] = p->nack;
    put16(out + 10, p->what);
    put16(out + 12, p->want);
    put16(out + 14, p->bec);
    put16(out + 16, p->set_mv);
    out[18] = p->state;
    out[19] = p->reason;
    put16(out + 20, p->check);
    put16(out + 22, p->ka_gap_ms);
    return RCNODE_SRV_PW_LEN;
}

rcnode_err_t rcnode_srv_pw_body(const uint8_t *b, rcnode_srv_pw_t *s)
{
    s->hdr.type = b[0];
    s->hdr.seq = b[1];
    s->hdr.t_node = (uint32_t)b[2] | ((uint32_t)b[3] << 8)
                    | ((uint32_t)b[4] << 16) | ((uint32_t)b[5] << 24);
    s->seq_end = b[6];
    s->result = b[7];
    s->why = b[8];
    s->nack = b[9];
    s->what = get16(b + 10);
    s->want = get16(b + 12);
    s->bec = get16(b + 14);
    s->set_mv = get16(b + 16);
    s->state = b[18];
    s->reason = b[19];
    s->check = get16(b + 20);
    s->ka_gap_ms = get16(b + 22);
    return srv_pw_ok(s) ? RCNODE_OK : RCNODE_ERR_RANGE;
}

/**
 * @brief Write a header.
 *
 * @param out  The destination.
 * @param type RCNODE_T_*.
 * @param h    The header.
 */
static void put_hdr(uint8_t *out, uint8_t type, const rcnode_hdr_t *h)
{
    out[0] = type;
    out[1] = h->seq;
    for (unsigned i = 0; i < 4u; ++i) {
        out[2u + i] = (uint8_t)((h->t_node >> (8u * i)) & 0xFFu);
    }
}

/**
 * @brief Read a header.
 *
 * @param b The source.
 * @param h Receives it.
 */
static void get_hdr(const uint8_t *b, rcnode_hdr_t *h)
{
    h->type = b[0];
    h->seq = b[1];
    h->t_node = (uint32_t)b[2] | ((uint32_t)b[3] << 8)
                | ((uint32_t)b[4] << 16) | ((uint32_t)b[5] << 24);
}

/** @brief The channel masks' bits: channels 0 to 8. */
#define CH_MASK ((uint16_t)RCNODE_SPT_PORTS)

uint8_t rcnode_srv_src(uint32_t src, unsigned k)
{
    if (k >= RCNODE_SRV_CH) {
        return RCNODE_SSRC_OFF;
    }
    return (uint8_t)((src >> (2u * k)) & 3u);
}

/**
 * @brief Whether a window packet's fields are in range.
 *
 * @param s The packet.
 * @return true when they are.
 */
static bool srv_win_ok(const rcnode_srv_win_t *s)
{
    const uint16_t masks = (uint16_t)(s->active | s->lost | s->glitch
                                      | s->have_i | s->have_v | s->clip);
    if (s->state > RCNODE_SRV_ARM_ASK || (masks & (uint16_t)~CH_MASK) != 0u
        || s->op_res > RCNODE_SOR_NO_ANSWER
        || (s->src >> (2u * RCNODE_SRV_CH)) != 0u) {
        return false;
    }
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if (rcnode_srv_src(s->src, k) > RCNODE_SSRC_BENCH) {
            return false;
        }
    }
    return true;
}

size_t rcnode_enc_srv_win(const rcnode_srv_win_t *p, uint8_t *out, size_t cap)
{
    if (p == NULL || out == NULL || cap < RCNODE_SRV_WIN_LEN || !srv_win_ok(p)) {
        return 0u;
    }
    put_hdr(out, RCNODE_T_SRV_WIN, &p->hdr);
    put16(out + 6, p->num);
    put16(out + 8, p->swin);
    put16(out + 10, p->active);
    out[12] = p->state;
    out[13] = p->flags;
    put16(out + 14, p->ka_ms);
    put16(out + 16, p->ka_age_ms);
    put16(out + 18, p->lost);
    put16(out + 20, p->glitch);
    put16(out + 22, p->have_i);
    put16(out + 24, p->have_v);
    const uint32_t word = p->src | ((uint32_t)p->clip << RCNODE_SRV_CLIP_SHIFT);
    put16(out + 26, (uint16_t)(word & 0xFFFFu));
    put16(out + 28, (uint16_t)(word >> 16));
    out[30] = p->op_seq;
    out[31] = p->op;
    out[32] = p->op_res;
    out[33] = p->op_why;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        uint8_t *c = out + 34u + (size_t)10u * k;
        put16(c, (uint16_t)p->ch[k].mean_ma);
        put16(c + 2, (uint16_t)p->ch[k].max_ma);
        put16(c + 4, p->ch[k].mean_mv);
        put16(c + 6, p->ch[k].out_us);
        put16(c + 8, p->ch[k].in_us);
    }
    return RCNODE_SRV_WIN_LEN;
}

rcnode_err_t rcnode_srv_win_body(const uint8_t *b, rcnode_srv_win_t *s)
{
    get_hdr(b, &s->hdr);
    s->num = get16(b + 6);
    s->swin = get16(b + 8);
    s->active = get16(b + 10);
    s->state = b[12];
    s->flags = b[13];
    s->ka_ms = get16(b + 14);
    s->ka_age_ms = get16(b + 16);
    s->lost = get16(b + 18);
    s->glitch = get16(b + 20);
    s->have_i = get16(b + 22);
    s->have_v = get16(b + 24);
    const uint32_t word = (uint32_t)get16(b + 26) | ((uint32_t)get16(b + 28) << 16);
    s->src = word & ((1u << RCNODE_SRV_CLIP_SHIFT) - 1u);
    /* The clip mask's 9 bits and the 5 above them: a bit past channel 8's
     * reaches the mask check. */
    s->clip = (uint16_t)(word >> RCNODE_SRV_CLIP_SHIFT);
    s->op_seq = b[30];
    s->op = b[31];
    s->op_res = b[32];
    s->op_why = b[33];
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        const uint8_t *c = b + 34u + (size_t)10u * k;
        s->ch[k].mean_ma = (int16_t)get16(c);
        s->ch[k].max_ma = (int16_t)get16(c + 2);
        s->ch[k].mean_mv = get16(c + 4);
        s->ch[k].out_us = get16(c + 6);
        s->ch[k].in_us = get16(c + 8);
    }
    return srv_win_ok(s) ? RCNODE_OK : RCNODE_ERR_RANGE;
}

size_t rcnode_enc_srv_pass(const rcnode_srv_pass_t *p, uint8_t *out, size_t cap)
{
    if (p == NULL || out == NULL || cap < RCNODE_SRV_PASS_LEN) {
        return 0u;
    }
    put_hdr(out, RCNODE_T_SRV_PASS, &p->hdr);
    put16(out + 6, p->glitches);
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        uint8_t *c = out + 8u + (size_t)6u * k;
        put16(c, p->in[k].period_us);
        put16(c + 2, p->in[k].missed);
        put16(c + 4, p->in[k].frames);
    }
    return RCNODE_SRV_PASS_LEN;
}

void rcnode_srv_pass_body(const uint8_t *b, rcnode_srv_pass_t *s)
{
    get_hdr(b, &s->hdr);
    s->glitches = get16(b + 6);
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        const uint8_t *c = b + 8u + (size_t)6u * k;
        s->in[k].period_us = get16(c);
        s->in[k].missed = get16(c + 2);
        s->in[k].frames = get16(c + 4);
    }
}

bool rcnode_trip_ma_ok(uint16_t ma)
{
    return ma == 0u || (ma >= RCNODE_TRIP_MA_MIN && ma <= RCNODE_TRIP_MA_MAX);
}

/**
 * @brief Whether RCNODE_T_SRV_LIM's fields are in range.
 * @param s the packet's fields
 * @return false for an unknown flag or trip bit or a limit rcnode_trip_ma_ok()
 *         refuses
 */
static bool srv_lim_ok(const rcnode_srv_lim_t *s)
{
    if ((s->flags & (uint8_t)~RCNODE_SLM_ALL) != 0u) {
        return false;
    }
    if ((s->trip & (uint16_t)~RCNODE_SLM_TRIP_ALL) != 0u) {
        return false;
    }
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if (!rcnode_trip_ma_ok(s->limit_ma[k])) {
            return false;
        }
    }
    return true;
}

size_t rcnode_enc_srv_lim(const rcnode_srv_lim_t *p, uint8_t *out, size_t cap)
{
    if (p == NULL || out == NULL || cap < RCNODE_SRV_LIM_LEN || !srv_lim_ok(p)) {
        return 0u;
    }
    put_hdr(out, RCNODE_T_SRV_LIM, &p->hdr);
    out[6] = p->flags;
    out[7] = 0u;
    put16(out + 8, p->rail_ma);
    put16(out + 10, p->trip);
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        put16(out + 12u + (size_t)2u * k, p->limit_ma[k]);
    }
    return RCNODE_SRV_LIM_LEN;
}

rcnode_err_t rcnode_srv_lim_body(const uint8_t *b, rcnode_srv_lim_t *s)
{
    get_hdr(b, &s->hdr);
    s->flags = b[6];
    s->rail_ma = get16(b + 8);
    s->trip = get16(b + 10);
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        s->limit_ma[k] = get16(b + 12u + (size_t)2u * k);
    }
    return (b[7] == 0u && srv_lim_ok(s)) ? RCNODE_OK : RCNODE_ERR_RANGE;
}

/* ------------------------------------------------ the servo operations */

size_t rcnode_srv_ctl_len(uint8_t op)
{
    switch (op) {
    case RCNODE_OP_SRV_WINREP:
    case RCNODE_OP_SRV_PEAKS:  return 2u;
    case RCNODE_OP_SRV_KAT:
    case RCNODE_OP_SRV_SETMV:
    case RCNODE_OP_SRV_TRIP:
    case RCNODE_OP_SRV_SOURCE: return 4u;
    case RCNODE_OP_SRV_CMD:    return 1u + 2u * RCNODE_SRV_CH;
    default:                   return rcnode_sub_ctl_len(op);
    }
}

bool rcnode_srv_ctl_ok(const rcnode_ctl_t *c)
{
    switch (c->op) {
    case RCNODE_OP_SRV_WINREP:
        return c->win <= RCNODE_WIN_STEPS_MAX;
    case RCNODE_OP_SRV_KAT:
        return (c->ka & (uint8_t)~RCNODE_KA_ALL) == 0u;
    case RCNODE_OP_SRV_SETMV:
        return (c->mv_flags & (uint8_t)~RCNODE_SMV_ALL) == 0u
               && c->mv >= RCNODE_SMV_MIN && c->mv <= RCNODE_SMV_MAX;
    case RCNODE_OP_SRV_SOURCE:
        return c->src <= RCNODE_SSRC_BENCH && c->src_mask != 0u
               && (c->src_mask & (uint16_t)~CH_MASK) == 0u;
    case RCNODE_OP_SRV_PEAKS:
        return c->peaks != 0u && (c->peaks & (uint8_t)~RCNODE_SPK_ALL) == 0u;
    case RCNODE_OP_SRV_TRIP:
        return c->trip_ch == RCNODE_TRIP_REPORT
                   ? c->trip_ma == 0u
                   : c->trip_ch < RCNODE_SRV_CH && rcnode_trip_ma_ok(c->trip_ma);
    case RCNODE_OP_SRV_CMD:
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            if (c->cmd[k] > RCNODE_CMD_MAX && c->cmd[k] != RCNODE_CMD_NONE) {
                return false;
            }
        }
        return true;
    default:
        return rcnode_sub_ctl_ok(c);
    }
}

void rcnode_srv_ctl_put(const rcnode_ctl_t *c, uint8_t *out)
{
    switch (c->op) {
    case RCNODE_OP_SRV_WINREP:
        out[1] = c->win;
        break;
    case RCNODE_OP_SRV_KAT:
        out[1] = c->ka;
        put16(out + 2, c->ka_ms);
        break;
    case RCNODE_OP_SRV_SETMV:
        out[1] = c->mv_flags;
        put16(out + 2, c->mv);
        break;
    case RCNODE_OP_SRV_SOURCE:
        out[1] = c->src;
        put16(out + 2, c->src_mask);
        break;
    case RCNODE_OP_SRV_PEAKS:
        out[1] = c->peaks;
        break;
    case RCNODE_OP_SRV_TRIP:
        out[1] = c->trip_ch;
        put16(out + 2, c->trip_ma);
        break;
    case RCNODE_OP_SRV_CMD:
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            put16(out + 1u + (size_t)2u * k, c->cmd[k]);
        }
        break;
    default:
        rcnode_sub_ctl_put(c, out);
        break;
    }
}

void rcnode_srv_ctl_get(const uint8_t *b, rcnode_ctl_t *c)
{
    switch (c->op) {
    case RCNODE_OP_SRV_WINREP:
        c->win = b[1];
        break;
    case RCNODE_OP_SRV_KAT:
        c->ka = b[1];
        c->ka_ms = get16(b + 2);
        break;
    case RCNODE_OP_SRV_SETMV:
        c->mv_flags = b[1];
        c->mv = get16(b + 2);
        break;
    case RCNODE_OP_SRV_SOURCE:
        c->src = b[1];
        c->src_mask = get16(b + 2);
        break;
    case RCNODE_OP_SRV_PEAKS:
        c->peaks = b[1];
        break;
    case RCNODE_OP_SRV_TRIP:
        c->trip_ch = b[1];
        c->trip_ma = get16(b + 2);
        break;
    case RCNODE_OP_SRV_CMD:
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            c->cmd[k] = get16(b + 1u + (size_t)2u * k);
        }
        break;
    default:
        rcnode_sub_ctl_get(b, c);
        break;
    }
}
