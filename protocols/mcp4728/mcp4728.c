/**
 * @file mcp4728.c
 * @brief MCP4728 command bytes, read-back parsing and code conversion
 *        (mcp4728.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "mcp4728.h"

/** @brief Multi-Write command bits 7:3: C2:C0 = 010, W1:W0 = 00. */
#define CMD_MULTI 0x40u

/**
 * @brief Clamp a code to 12 bits.
 * @param code code
 * @return 0 to 4095
 */
static uint16_t clamp_code(uint16_t code)
{
    return code > MCP4728_CODE_MAX ? (uint16_t)MCP4728_CODE_MAX : code;
}

void mcp4728_pack_multi(uint8_t out[MCP4728_MULTI_BYTES], unsigned ch,
                        const mcp4728_ch_t *c)
{
    const uint16_t code = clamp_code(c->code);
    /* UDAC 0: the output follows at the last byte's acknowledge */
    out[0] = (uint8_t)(CMD_MULTI | ((ch & 3u) << 1));
    out[1] = (uint8_t)((c->vref_int ? 0x80u : 0u) | ((c->pd & 3u) << 5) |
                       (c->gain2 ? 0x10u : 0u) | (code >> 8));
    out[2] = (uint8_t)code;
}

void mcp4728_pack_all_vdd(uint8_t out[MCP4728_MULTI_ALL_BYTES],
                          const uint16_t codes[MCP4728_CHANNELS])
{
    for (unsigned ch = 0; ch < MCP4728_CHANNELS; ++ch) {
        const mcp4728_ch_t c = {codes[ch], false, false, 0};
        mcp4728_pack_multi(out + (size_t)ch * MCP4728_MULTI_BYTES, ch, &c);
    }
}

/**
 * @brief Parse one 3-byte block.
 * @param p    3 bytes
 * @param ch   channel the block belongs to
 * @param c    settings out
 * @param rdy  RDY/BSY out
 * @param por  POR out
 * @return false when the channel bits or bit 3 do not fit
 */
static bool parse_block(const uint8_t *p, unsigned ch, mcp4728_ch_t *c,
                        bool *rdy, bool *por)
{
    if (((p[0] >> 4) & 3u) != ch || (p[0] & 0x08u) != 0u) {
        return false;
    }
    *rdy = (p[0] & 0x80u) != 0u;
    *por = (p[0] & 0x40u) != 0u;
    c->vref_int = (p[1] & 0x80u) != 0u;
    c->pd = (uint8_t)((p[1] >> 5) & 3u);
    c->gain2 = (p[1] & 0x10u) != 0u;
    c->code = (uint16_t)(((uint16_t)(p[1] & 0x0Fu) << 8) | p[2]);
    return true;
}

bool mcp4728_parse_read(const uint8_t in[MCP4728_READ_BYTES],
                        mcp4728_read_ch_t out[MCP4728_CHANNELS])
{
    bool ok = true;
    for (unsigned ch = 0; ch < MCP4728_CHANNELS; ++ch) {
        const uint8_t *p = in + (size_t)ch * 6u;
        bool rdy_e = false;
        bool por_e = false;
        ok = parse_block(p, ch, &out[ch].reg, &out[ch].ready, &out[ch].por) &&
             ok;
        ok = parse_block(p + 3, ch, &out[ch].eeprom, &rdy_e, &por_e) && ok;
    }
    return ok;
}

bool mcp4728_reg_is_vdd(const mcp4728_read_ch_t *r, uint16_t code)
{
    return r->reg.code == code && !r->reg.vref_int && !r->reg.gain2 &&
           r->reg.pd == 0u;
}

uint16_t mcp4728_code_of_uv(int64_t uv, uint32_t vref_uv)
{
    if (uv <= 0 || vref_uv == 0u) {
        return 0;
    }
    const int64_t code = (uv * MCP4728_CODES + vref_uv / 2u) / vref_uv;
    return code > (int64_t)MCP4728_CODE_MAX ? (uint16_t)MCP4728_CODE_MAX
                                            : (uint16_t)code;
}

uint32_t mcp4728_uv_of_code(uint16_t code, uint32_t vref_uv)
{
    return (uint32_t)(((uint64_t)clamp_code(code) * vref_uv +
                       MCP4728_CODES / 2u) / MCP4728_CODES);
}

uint32_t mcp4728_pio_byte(bool start, uint8_t byte, bool ack_out)
{
    return (start ? 0x80000000u : 0u) | ((uint32_t)byte << 22) |
           (ack_out ? 0x00200000u : 0u);
}

uint32_t mcp4728_pio_stop(void)
{
    return 0x40000000u;
}

uint8_t mcp4728_pio_rx_byte(uint32_t rx)
{
    return (uint8_t)(rx >> 1);
}

bool mcp4728_pio_rx_acked(uint32_t rx)
{
    return (rx & 1u) == 0u;
}
