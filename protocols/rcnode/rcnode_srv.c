/**
 * @file
 * @brief The servo node's frame, RCNODE_T_SRV: encode and decode.  See
 *        rcnode.h for the layout.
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
 * @return The value.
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
    put16(out + 18, p->port_on);
    put16(out + 20, p->rail_mv);
    put16(out + 22, p->vin_mv);
    out[24] = p->events;
    out[25] = 0u;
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
    s->port_on = get16(b + 18);
    s->rail_mv = get16(b + 20);
    s->vin_mv = get16(b + 22);
    s->events = b[24];
    return srv_ok(s) ? RCNODE_OK : RCNODE_ERR_RANGE;
}
