/**
 * @file test_mcp4728.c
 * @brief The MCP4728 codec (protocols/mcp4728/mcp4728.c).
 *
 * Under test, against data sheet DS22187E: the Multi-Write bytes of
 * Figure 5-8 for each channel, reference, gain and power-down bit and a
 * code clamped to 4095; all four channels with VDD, gain 1; a read-back
 * of Figure 5-15 parsed (channel order, RDY/BSY, POR, input register and
 * EEPROM apart), a wrong channel order or a set fixed bit refused; the
 * VDD check; code conversion at 0, mid and full scale with rounding; the
 * PIO record words and RX words of the bus driver.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "mcp4728.h"

TEST_CASE(multi_write_bytes_of_figure_5_8)
{
    uint8_t b[3];
    mcp4728_ch_t c = {0x0ABC, false, false, 0};
    mcp4728_pack_multi(b, 0, &c);
    /* 0100 0 DAC1 DAC0 UDAC | VREF PD1 PD0 Gx D11..D8 | D7..D0 */
    CHECK_EQ(b[0], 0x40);
    CHECK_EQ(b[1], 0x0A);
    CHECK_EQ(b[2], 0xBC);
    mcp4728_pack_multi(b, 3, &c);
    CHECK_EQ(b[0], 0x46);
    c.vref_int = true;
    c.gain2 = true;
    c.pd = 2;
    mcp4728_pack_multi(b, 1, &c);
    CHECK_EQ(b[0], 0x42);
    CHECK_EQ(b[1], 0x80 | 0x40 | 0x10 | 0x0A);
    c.pd = 1;
    mcp4728_pack_multi(b, 2, &c);
    CHECK_EQ(b[0], 0x44);
    CHECK_EQ(b[1], 0x80 | 0x20 | 0x10 | 0x0A);
    /* a code above 12 bits is clamped, not wrapped */
    const mcp4728_ch_t big = {0x1234, false, false, 0};
    mcp4728_pack_multi(b, 0, &big);
    CHECK_EQ(b[1], 0x0F);
    CHECK_EQ(b[2], 0xFF);

    const uint16_t codes[4] = {0, 1, 0x800, 4095};
    uint8_t all[MCP4728_MULTI_ALL_BYTES];
    mcp4728_pack_all_vdd(all, codes);
    const uint8_t want[12] = {0x40, 0x00, 0x00, 0x42, 0x00, 0x01,
                              0x44, 0x08, 0x00, 0x46, 0x0F, 0xFF};
    CHECK(memcmp(all, want, sizeof want) == 0);
}

/** @brief A read-back block. */
static void block(uint8_t *p, unsigned ch, bool rdy, bool por, uint8_t b1,
                  uint8_t b2)
{
    p[0] = (uint8_t)((rdy ? 0x80u : 0u) | (por ? 0x40u : 0u) | (ch << 4));
    p[1] = b1;
    p[2] = b2;
}

TEST_CASE(read_back_of_figure_5_15)
{
    uint8_t in[MCP4728_READ_BYTES];
    for (unsigned ch = 0; ch < 4; ++ch) {
        /* input register: VDD, gain 1, code 100h * ch + 23h;
         * EEPROM: factory, internal reference, code 0 */
        block(in + 6 * ch, ch, true, true, (uint8_t)ch, 0x23);
        block(in + 6 * ch + 3, ch, true, true, 0x80, 0x00);
    }
    in[18] &= 0x7F; /* channel D input block: RDY/BSY low (EEPROM busy) */
    mcp4728_read_ch_t r[4];
    CHECK(mcp4728_parse_read(in, r));
    for (unsigned ch = 0; ch < 4; ++ch) {
        CHECK_EQ(r[ch].reg.code, 0x100 * ch + 0x23);
        CHECK(!r[ch].reg.vref_int);
        CHECK(r[ch].eeprom.vref_int);
        CHECK_EQ(r[ch].eeprom.code, 0);
        CHECK(r[ch].por);
        CHECK(mcp4728_reg_is_vdd(&r[ch], (uint16_t)(0x100 * ch + 0x23)));
        CHECK(!mcp4728_reg_is_vdd(&r[ch], (uint16_t)(0x100 * ch + 0x24)));
    }
    CHECK(r[0].ready);
    CHECK(!r[3].ready);
    /* the VDD check refuses internal reference, gain 2 and power-down */
    mcp4728_read_ch_t x = r[0];
    x.reg.vref_int = true;
    CHECK(!mcp4728_reg_is_vdd(&x, 0x23));
    x = r[0];
    x.reg.gain2 = true;
    CHECK(!mcp4728_reg_is_vdd(&x, 0x23));
    x = r[0];
    x.reg.pd = 3;
    CHECK(!mcp4728_reg_is_vdd(&x, 0x23));

    /* channel bits out of order, and the fixed 0 bit set */
    uint8_t bad[MCP4728_READ_BYTES];
    memcpy(bad, in, sizeof bad);
    bad[6] = (uint8_t)(bad[6] & ~0x30u); /* B's input block says A */
    CHECK(!mcp4728_parse_read(bad, r));
    memcpy(bad, in, sizeof bad);
    bad[9] |= 0x08u;
    CHECK(!mcp4728_parse_read(bad, r));
    /* an all-FFh read (no device answering, SDA high) is refused */
    memset(bad, 0xFF, sizeof bad);
    CHECK(!mcp4728_parse_read(bad, r));
}

TEST_CASE(code_conversion_at_3v)
{
    const uint32_t vref = 3000000u;
    CHECK_EQ(mcp4728_code_of_uv(0, vref), 0);
    CHECK_EQ(mcp4728_code_of_uv(-5, vref), 0);
    CHECK_EQ(mcp4728_code_of_uv(1500000, vref), 2048);
    CHECK_EQ(mcp4728_code_of_uv(3000000, vref), 4095); /* clamped */
    CHECK_EQ(mcp4728_code_of_uv(366, vref), 0);        /* 0.4997 code */
    CHECK_EQ(mcp4728_code_of_uv(367, vref), 1);        /* 0.5011 code */
    CHECK_EQ(mcp4728_code_of_uv(1000, 0), 0);
    CHECK_EQ(mcp4728_uv_of_code(2048, vref), 1500000);
    CHECK_EQ(mcp4728_uv_of_code(1, vref), 732);
    CHECK_EQ(mcp4728_uv_of_code(4095, vref), 2999268);
    CHECK_EQ(mcp4728_uv_of_code(9999, vref), 2999268); /* clamped */
}

TEST_CASE(pio_records)
{
    /* START + address 60h, write: 1100000 0, release SDA for the ACK */
    CHECK_EQ(mcp4728_pio_byte(true, 0xC0, true), 0x80000000u | (0xC0u << 22) | 0x00200000u);
    CHECK_EQ(mcp4728_pio_byte(false, 0xFF, false), 0xFFu << 22);
    CHECK_EQ(mcp4728_pio_stop(), 0x40000000u);
    /* the byte record leaves STOP clear and bits 20:0 zero */
    CHECK_EQ(mcp4728_pio_byte(false, 0xFF, true) & 0x401FFFFFu, 0);
    /* RX: 9 bits, byte then acknowledge */
    CHECK_EQ(mcp4728_pio_rx_byte(0x1FE), 0xFF);
    CHECK(mcp4728_pio_rx_acked(0x1FE));
    CHECK(!mcp4728_pio_rx_acked(0x1FF));
    CHECK_EQ(mcp4728_pio_rx_byte((0xA5u << 1) | 1u), 0xA5);
}

int main(void)
{
    RUN(multi_write_bytes_of_figure_5_8);
    RUN(read_back_of_figure_5_15);
    RUN(code_conversion_at_3v);
    RUN(pio_records);
    return test_summary("mcp4728");
}
