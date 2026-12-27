/**
 * @file
 * @brief The servo node's page tunnel, RCNODE_OP_SRV_TUN and
 *        RCNODE_T_SRV_TANS: encode and decode (rcnode_tun.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "rcnode_tun.h"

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
 * @brief Write a 32-bit value, little-endian.
 *
 * @param b The destination.
 * @param v The value.
 */
static void put32(uint8_t *b, uint32_t v)
{
    for (unsigned i = 0; i < 4u; ++i) {
        b[i] = (uint8_t)((v >> (8u * i)) & 0xFFu);
    }
}

/**
 * @brief Read a 32-bit value, little-endian.
 *
 * @param b The source.
 * @return 0 to 4294967295.
 */
static uint32_t get32(const uint8_t *b)
{
    return (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16)
           | ((uint32_t)b[3] << 24);
}

/**
 * @brief Whether a frame's identifier and DLC are in range.
 *
 * @param f The frame.
 * @return true when they are.
 */
static bool frame_ok(const rcnode_tun_frame_t *f)
{
    return f->id <= RCNODE_TUN_ID_MAX && f->dlc <= 8u;
}

/**
 * @brief Write frames, the bytes past each DLC as 0.
 *
 * @param f   The frames.
 * @param n   Their count.
 * @param out The destination, 13n bytes.
 */
static void put_frames(const rcnode_tun_frame_t *f, uint8_t n, uint8_t *out)
{
    for (size_t k = 0; k < n; ++k) {
        uint8_t *o = out + RCNODE_TUN_FRAME_LEN * k;
        put32(o, f[k].id);
        o[4] = f[k].dlc;
        memset(o + 5, 0, 8u);
        memcpy(o + 5, f[k].data, f[k].dlc);
    }
}

/**
 * @brief Read frames.
 *
 * @param b The source, 13n bytes.
 * @param n Their count.
 * @param f Receives them.
 * @return true when every identifier and DLC is in range.
 */
static bool get_frames(const uint8_t *b, uint8_t n, rcnode_tun_frame_t *f)
{
    bool ok = true;
    for (size_t k = 0; k < n; ++k) {
        const uint8_t *s = b + RCNODE_TUN_FRAME_LEN * k;
        f[k].id = get32(s);
        f[k].dlc = s[4];
        memcpy(f[k].data, s + 5, 8u);
        ok = ok && frame_ok(&f[k]);
    }
    return ok;
}

/**
 * @brief Whether n frames are in range.
 *
 * @param f The frames.
 * @param n Their count.
 * @return true when they are.
 */
static bool frames_ok(const rcnode_tun_frame_t *f, uint8_t n)
{
    for (unsigned k = 0; k < n; ++k) {
        if (!frame_ok(&f[k])) {
            return false;
        }
    }
    return true;
}

size_t rcnode_enc_tun(const rcnode_tun_t *t, uint8_t *out, size_t cap)
{
    if (t == NULL || out == NULL || t->n == 0u || t->n > RCNODE_TUN_N_MAX
        || t->tag == 0u || (t->ka & (uint8_t)~RCNODE_KA_ALL) != 0u
        || !frames_ok(t->f, t->n)) {
        return 0u;
    }
    const size_t len = RCNODE_TUN_HDR_LEN + (size_t)RCNODE_TUN_FRAME_LEN * t->n;
    if (cap < len) {
        return 0u;
    }
    out[0] = RCNODE_OP_SRV_TUN;
    out[1] = t->ka;
    put16(out + 2, t->ka_ms);
    out[4] = t->tag;
    out[5] = t->n;
    put_frames(t->f, t->n, out + RCNODE_TUN_HDR_LEN);
    return len;
}

rcnode_err_t rcnode_dec_tun(const uint8_t *b, size_t len, rcnode_tun_t *out)
{
    if (b == NULL || out == NULL) {
        return RCNODE_ERR_ARG;
    }
    if (len == 0u) {
        return RCNODE_ERR_LEN;
    }
    if (b[0] != RCNODE_OP_SRV_TUN) {
        return RCNODE_ERR_TYPE;
    }
    if (len < RCNODE_TUN_HDR_LEN) {
        return RCNODE_ERR_LEN;
    }
    const uint8_t n = b[5];
    if (n <= RCNODE_TUN_N_MAX
        && len != RCNODE_TUN_HDR_LEN + (size_t)RCNODE_TUN_FRAME_LEN * n) {
        return RCNODE_ERR_LEN;
    }
    if (n == 0u || n > RCNODE_TUN_N_MAX) {
        return len > RCNODE_TUN_MAX ? RCNODE_ERR_LEN : RCNODE_ERR_RANGE;
    }
    memset(out, 0, sizeof *out);
    out->ka = b[1];
    out->ka_ms = (uint16_t)(b[2] | ((unsigned)b[3] << 8));
    out->tag = b[4];
    out->n = n;
    const bool frames = get_frames(b + RCNODE_TUN_HDR_LEN, n, out->f);
    if (!frames || out->tag == 0u || (out->ka & (uint8_t)~RCNODE_KA_ALL) != 0u) {
        return RCNODE_ERR_RANGE;
    }
    return RCNODE_OK;
}

size_t rcnode_tans_len(uint8_t n)
{
    if (n > RCNODE_TUN_N_MAX) {
        return 0u;
    }
    return RCNODE_TANS_HDR_LEN + (size_t)RCNODE_TUN_FRAME_LEN * n;
}

size_t rcnode_enc_tans(const rcnode_tans_t *a, uint8_t *out, size_t cap)
{
    if (a == NULL || out == NULL || a->n > RCNODE_TUN_N_MAX || a->tag == 0u
        || a->status > RCNODE_TUN_STATUS_MAX || !frames_ok(a->f, a->n)) {
        return 0u;
    }
    const size_t len = rcnode_tans_len(a->n);
    if (cap < len) {
        return 0u;
    }
    out[0] = RCNODE_T_SRV_TANS;
    out[1] = a->hdr.seq;
    put32(out + 2, a->hdr.t_node);
    out[6] = a->tag;
    out[7] = a->n;
    out[8] = a->status;
    put_frames(a->f, a->n, out + RCNODE_TANS_HDR_LEN);
    return len;
}

rcnode_err_t rcnode_dec_tans(const uint8_t *b, size_t len, rcnode_tans_t *out)
{
    if (b == NULL || out == NULL) {
        return RCNODE_ERR_ARG;
    }
    if (len == 0u) {
        return RCNODE_ERR_LEN;
    }
    if (b[0] != RCNODE_T_SRV_TANS) {
        return RCNODE_ERR_TYPE;
    }
    if (len < RCNODE_TANS_HDR_LEN) {
        return RCNODE_ERR_LEN;
    }
    const uint8_t n = b[7];
    if (n > RCNODE_TUN_N_MAX) {
        return len > RCNODE_TANS_MAX ? RCNODE_ERR_LEN : RCNODE_ERR_RANGE;
    }
    if (len != rcnode_tans_len(n)) {
        return RCNODE_ERR_LEN;
    }
    memset(out, 0, sizeof *out);
    out->hdr.type = b[0];
    out->hdr.seq = b[1];
    out->hdr.t_node = get32(b + 2);
    out->tag = b[6];
    out->n = n;
    out->status = b[8];
    const bool frames = get_frames(b + RCNODE_TANS_HDR_LEN, n, out->f);
    if (!frames || out->tag == 0u || out->status > RCNODE_TUN_STATUS_MAX) {
        return RCNODE_ERR_RANGE;
    }
    return RCNODE_OK;
}

uint8_t rcnode_tun_n_for_mtu(uint16_t mtu)
{
    if (mtu < 25u) {
        return 0u;
    }
    const unsigned n = ((unsigned)mtu - 12u) / RCNODE_TUN_FRAME_LEN;
    return (uint8_t)(n > RCNODE_TUN_N_MAX ? RCNODE_TUN_N_MAX : n);
}

uint8_t rcnode_tun_tag_next(uint8_t tag)
{
    return tag == 255u ? 1u : (uint8_t)(tag + 1u);
}
