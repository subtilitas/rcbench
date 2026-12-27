/**
 * @file
 * @brief The angle node's frame, RCNODE_T_ANG, and its settings and
 *        remote CALIBRATE, RCNODE_T_ANG_SET: encode, decode and the field
 *        units.  See rcnode.h for the layouts.
 *
 * SPDX-License-Identifier: MIT
 */

#include "rcnode.h"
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

/**
 * @brief A 16-bit two's complement value as a signed one.
 *
 * @param u The bits.
 * @return -32768 to 32767.
 */
static int16_t as_i16(uint16_t u)
{
    return (int16_t)(u <= 0x7FFFu ? (int32_t)u : (int32_t)u - 65536);
}

/**
 * @brief Whether a frame's angles and sample count are in range.
 *
 * @param a The frame.
 * @return true when they are.
 */
static bool ang_ok(const rcnode_ang_t *a)
{
    return a->ang_x >= RCNODE_ANG_CDEG_MIN && a->ang_x <= RCNODE_ANG_CDEG_MAX
           && a->ang_y >= RCNODE_ANG_CDEG_MIN
           && a->ang_y <= RCNODE_ANG_CDEG_MAX
           && a->n >= 1u && a->n <= RCNODE_ANG_N_MAX;
}

size_t rcnode_enc_ang(const rcnode_ang_t *p, uint8_t *out, size_t cap)
{
    if (p == NULL || out == NULL || cap < RCNODE_ANG_LEN || !ang_ok(p)) {
        return 0u;
    }
    out[0] = RCNODE_T_ANG;
    out[1] = p->hdr.seq;
    for (unsigned i = 0; i < 4u; ++i) {
        out[2u + i] = (uint8_t)((p->hdr.t_node >> (8u * i)) & 0xFFu);
    }
    put16(out + 6, (uint16_t)p->ang_x);
    put16(out + 8, (uint16_t)p->ang_y);
    put16(out + 10, p->qx);
    put16(out + 12, p->qy);
    put16(out + 14, p->flags);
    out[16] = p->n;
    out[17] = (uint8_t)p->temp;
    out[18] = (uint8_t)p->warm;
    out[19] = 0u;
    return RCNODE_ANG_LEN;
}

rcnode_err_t rcnode_ang_body(const uint8_t *b, rcnode_ang_t *a)
{
    a->hdr.type = b[0];
    a->hdr.seq = b[1];
    a->hdr.t_node = (uint32_t)b[2] | ((uint32_t)b[3] << 8)
                    | ((uint32_t)b[4] << 16) | ((uint32_t)b[5] << 24);
    a->ang_x = as_i16(get16(b + 6));
    a->ang_y = as_i16(get16(b + 8));
    a->qx = get16(b + 10);
    a->qy = get16(b + 12);
    a->flags = get16(b + 14);
    a->n = b[16];
    a->temp = (int8_t)(b[17] <= 0x7Fu ? (int32_t)b[17] : (int32_t)b[17] - 256);
    a->warm = (int8_t)(b[18] <= 0x7Fu ? (int32_t)b[18] : (int32_t)b[18] - 256);
    return ang_ok(a) ? RCNODE_OK : RCNODE_ERR_RANGE;
}

float rcnode_ang_deg(int16_t cdeg)
{
    return (float)cdeg / 100.0f;
}

float rcnode_ang_g(uint16_t steps)
{
    return (float)steps / 10000.0f;
}

bool rcnode_arc_ok(uint8_t deg)
{
    return deg == 10u || deg == 20u || deg == 30u || deg == 45u
           || deg == 60u || deg == 90u;
}

/**
 * @brief Whether an RCNODE_T_ANG_SET's fields are in range.
 *
 * @param a The packet.
 * @return true when the encoder takes it.
 */
static bool ang_set_ok(const rcnode_ang_set_t *a)
{
    return a->axis <= RCNODE_AXIS_Y && rcnode_arc_ok(a->arc_deg)
           && rcnode_len_ok(a->len_mm) && a->state <= RCNODE_ACS_REFUSED
           && (a->face < RCNODE_FACES || a->face == 0xFFu)
           && a->held_ms <= 2000u;
}

size_t rcnode_enc_ang_set(const rcnode_ang_set_t *p, uint8_t *out,
                          size_t cap)
{
    if (p == NULL || out == NULL || cap < RCNODE_ANG_SET_LEN
        || !ang_set_ok(p)) {
        return 0u;
    }
    memset(out, 0, RCNODE_ANG_SET_LEN);
    out[0] = RCNODE_T_ANG_SET;
    out[1] = p->hdr.seq;
    for (unsigned i = 0; i < 4u; ++i) {
        out[2u + i] = (uint8_t)((p->hdr.t_node >> (8u * i)) & 0xFFu);
    }
    out[6] = p->axis;
    out[7] = p->arc_deg;
    put16(out + 8, p->len_mm);
    out[10] = p->state;
    out[11] = p->face;
    out[12] = p->have;
    out[13] = p->why;
    put16(out + 14, p->held_ms);
    put16(out + 16, p->spread_mg);
    put16(out + 18, p->why_mg);
    out[20] = p->result;
    out[21] = p->bad;
    out[22] = p->flags;
    for (unsigned k = 0; k < RCNODE_FACES; ++k) {
        out[24u + k] = (uint8_t)p->dg[k];
    }
    return RCNODE_ANG_SET_LEN;
}

rcnode_err_t rcnode_ang_set_body(const uint8_t *b, rcnode_ang_set_t *a)
{
    a->hdr.type = b[0];
    a->hdr.seq = b[1];
    a->hdr.t_node = (uint32_t)b[2] | ((uint32_t)b[3] << 8)
                    | ((uint32_t)b[4] << 16) | ((uint32_t)b[5] << 24);
    a->axis = b[6];
    a->arc_deg = b[7];
    a->len_mm = get16(b + 8);
    a->state = b[10];
    a->face = b[11];
    a->have = b[12];
    a->why = b[13];
    a->held_ms = get16(b + 14);
    a->spread_mg = get16(b + 16);
    a->why_mg = get16(b + 18);
    a->result = b[20];
    a->bad = b[21];
    a->flags = b[22];
    for (unsigned k = 0; k < RCNODE_FACES; ++k) {
        a->dg[k] = (int8_t)(b[24u + k] <= 0x7Fu ? (int32_t)b[24u + k]
                                                 : (int32_t)b[24u + k] - 256);
    }
    return ang_set_ok(a) ? RCNODE_OK : RCNODE_ERR_RANGE;
}
