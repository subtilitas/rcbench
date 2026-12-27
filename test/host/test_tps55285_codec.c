/**
 * @file
 * @brief The TPS55285 register codec (protocols/tps55285), held to TI SLVSI72A.
 *
 * The failures this is about: a reset value or a write mask one bit off,
 * a field read from the wrong bits, a reserved bit that reads back 1, and
 * a scaling that misses a data-sheet anchor or rounds the wrong way at an
 * end of its range.  Expected values are literals from SLVSI72A or
 * computed by hand from its formulas, never with the module's own code.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "tps55285.h"

/* --------------------------------------------------- registers and masks */

TEST_CASE(every_register_has_its_reset_value)
{
    static const uint8_t want[TPS55285_REG_COUNT] = {
        0xA4u, 0x01u, 0xE4u, 0x01u, 0x03u, 0xF0u, 0x20u, 0x01u,
    };
    for (unsigned a = 0; a < TPS55285_REG_COUNT; ++a) {
        CHECK(tps55285_reg_defined((uint8_t)a));
        CHECK_EQ(tps55285_reset_value((uint8_t)a), want[a]);
    }
    CHECK(!tps55285_reg_defined(0x08u));
    CHECK(!tps55285_reg_defined(0xFFu));
    CHECK_EQ(tps55285_reset_value(0x08u), 0u);
    CHECK_EQ(tps55285_reset_value(0xFFu), 0u);
}

TEST_CASE(write_and_read_masks_leave_out_reserved_and_read_only_bits)
{
    /* R/W bits per SLVSI72A Tables 7-2 to 7-9. */
    static const uint8_t w[TPS55285_REG_COUNT] = {
        0xFFu, 0x07u, 0xFFu, 0x33u, 0xC3u, 0xFFu, 0xFFu, 0x00u,
    };
    static const uint8_t r[TPS55285_REG_COUNT] = {
        0xFFu, 0x07u, 0xFFu, 0x33u, 0xC3u, 0xFFu, 0xFFu, 0xF3u,
    };
    for (unsigned a = 0; a < TPS55285_REG_COUNT; ++a) {
        CHECK_EQ(tps55285_write_mask((uint8_t)a), w[a]);
        CHECK_EQ(tps55285_read_mask((uint8_t)a), r[a]);
        /* A reset value sets no reserved bit. */
        CHECK_EQ(tps55285_reset_value((uint8_t)a)
                     & (uint8_t)~tps55285_read_mask((uint8_t)a), 0u);
    }
    CHECK_EQ(tps55285_write_mask(0x08u), 0u);
    CHECK_EQ(tps55285_read_mask(0x08u), 0u);
    CHECK_EQ(tps55285_write_mask(0x80u), 0u);
}

TEST_CASE(the_reset_configuration_decodes_from_the_reset_bytes)
{
    tps55285_cfg_t c;
    tps55285_cfg_reset(&c, false);
    CHECK_EQ(c.vref, 0x1A4u);
    CHECK(c.current_limit_en);
    CHECK_EQ(c.current_limit, 100u);
    CHECK_EQ(c.ocp_delay, 0u);
    CHECK_EQ(c.sr, 1u);
    CHECK(!c.fb);
    CHECK(!c.fb_ovp);
    CHECK_EQ(c.intfb, 3u);
    CHECK(c.sc_mask && c.ocp_mask && c.ovp_mask && c.tsd_mask);
    CHECK(!c.cdc_option);
    CHECK_EQ(c.cdc, 0u);
    CHECK(!c.oe);
    CHECK(!c.spreadspectrum);
    CHECK(c.hiccup);
    CHECK(!c.dischg);
    CHECK_EQ(c.fsw, 0u);
    CHECK(!c.fpwm);
    CHECK(!c.dischg_2);

    uint8_t regs[TPS55285_CFG_REGS];
    tps55285_encode(&c, regs);
    for (unsigned a = 0; a < TPS55285_CFG_REGS; ++a)
        CHECK_EQ(regs[a], tps55285_reset_value((uint8_t)a));
}

TEST_CASE(a_default_oe_strap_sets_oe_and_external_feedback)
{
    tps55285_cfg_t c;
    tps55285_cfg_reset(&c, true);
    CHECK(c.oe);
    CHECK(c.fb);
    CHECK_EQ(c.vref, 0x1A4u);
    CHECK_EQ(tps55285_encode_reg(&c, TPS55285_REG_MODE), 0xA0u);
    CHECK_EQ(tps55285_encode_reg(&c, TPS55285_REG_VOUT_FS), 0x83u);
}

TEST_CASE(each_field_sits_on_its_bits)
{
    tps55285_cfg_t c;
    tps55285_cfg_t z;
    memset(&z, 0, sizeof z);

    /* One field at a time from all-zero: exactly its bits are set. */
#define ONE(field, val, addr, byte)                                           \
    do {                                                                      \
        c = z;                                                                \
        c.field = (val);                                                      \
        CHECK_EQ(tps55285_encode_reg(&c, (addr)), (byte));                    \
        tps55285_cfg_t d = z;                                                 \
        CHECK(tps55285_decode_reg(&d, (addr), (byte)));                       \
        CHECK_EQ(d.field, c.field);                                           \
    } while (0)
    ONE(vref, 0x0FFu, 0x00u, 0xFFu);
    ONE(vref, 0x700u, 0x01u, 0x07u);
    ONE(current_limit_en, true, 0x02u, 0x80u);
    ONE(current_limit, 0x7Fu, 0x02u, 0x7Fu);
    ONE(ocp_delay, 3u, 0x03u, 0x30u);
    ONE(ocp_delay, 1u, 0x03u, 0x10u);
    ONE(sr, 3u, 0x03u, 0x03u);
    ONE(sr, 2u, 0x03u, 0x02u);
    ONE(fb, true, 0x04u, 0x80u);
    ONE(fb_ovp, true, 0x04u, 0x40u);
    ONE(intfb, 3u, 0x04u, 0x03u);
    ONE(intfb, 1u, 0x04u, 0x01u);
    ONE(sc_mask, true, 0x05u, 0x80u);
    ONE(ocp_mask, true, 0x05u, 0x40u);
    ONE(ovp_mask, true, 0x05u, 0x20u);
    ONE(tsd_mask, true, 0x05u, 0x10u);
    ONE(cdc_option, true, 0x05u, 0x08u);
    ONE(cdc, 7u, 0x05u, 0x07u);
    ONE(cdc, 5u, 0x05u, 0x05u);
    ONE(oe, true, 0x06u, 0x80u);
    ONE(spreadspectrum, true, 0x06u, 0x40u);
    ONE(hiccup, true, 0x06u, 0x20u);
    ONE(dischg, true, 0x06u, 0x10u);
    ONE(fsw, 3u, 0x06u, 0x0Cu);
    ONE(fsw, 2u, 0x06u, 0x08u);
    ONE(fpwm, true, 0x06u, 0x02u);
    ONE(dischg_2, true, 0x06u, 0x01u);
#undef ONE
}

TEST_CASE(reserved_bits_decode_to_nothing_and_encode_as_zero)
{
    tps55285_cfg_t c;
    tps55285_cfg_reset(&c, false);
    /* Every byte with every reserved bit set: the fields are those of the
     * R/W bits alone, and the encoded byte drops the reserved bits. */
    for (unsigned a = 0; a < TPS55285_CFG_REGS; ++a) {
        for (unsigned v = 0; v < 256u; ++v) {
            tps55285_cfg_t d = c;
            CHECK(tps55285_decode_reg(&d, (uint8_t)a, (uint8_t)v));
            CHECK_EQ(tps55285_encode_reg(&d, (uint8_t)a),
                     (uint8_t)(v & tps55285_write_mask((uint8_t)a)));
        }
    }
}

TEST_CASE(the_two_ref_bytes_each_keep_the_other_half)
{
    tps55285_cfg_t c;
    tps55285_cfg_reset(&c, false);
    CHECK(tps55285_decode_reg(&c, 0x00u, 0x80u));
    CHECK_EQ(c.vref, 0x180u);
    CHECK(tps55285_decode_reg(&c, 0x01u, 0xFFu)); /* bits 7:3 reserved */
    CHECK_EQ(c.vref, 0x780u);
    CHECK(tps55285_decode_reg(&c, 0x00u, 0xFEu));
    CHECK_EQ(c.vref, 0x7FEu);
    CHECK_EQ(tps55285_encode_reg(&c, 0x00u), 0xFEu);
    CHECK_EQ(tps55285_encode_reg(&c, 0x01u), 0x07u);
}

TEST_CASE(a_field_wider_than_its_bits_is_cut)
{
    tps55285_cfg_t c;
    memset(&c, 0, sizeof c);
    c.vref = 0xFFFFu;
    c.current_limit = 0xFFu;
    c.ocp_delay = 0xFFu;
    c.sr = 0xFEu;
    c.intfb = 0x06u;
    c.cdc = 0x0Fu;
    c.fsw = 0x05u;
    CHECK_EQ(tps55285_encode_reg(&c, 0x00u), 0xFFu);
    CHECK_EQ(tps55285_encode_reg(&c, 0x01u), 0x07u);
    CHECK_EQ(tps55285_encode_reg(&c, 0x02u), 0x7Fu);
    CHECK_EQ(tps55285_encode_reg(&c, 0x03u), 0x32u);
    CHECK_EQ(tps55285_encode_reg(&c, 0x04u), 0x02u);
    CHECK_EQ(tps55285_encode_reg(&c, 0x05u), 0x07u);
    CHECK_EQ(tps55285_encode_reg(&c, 0x06u), 0x04u);
}

TEST_CASE(status_and_undefined_addresses_are_refused_by_the_config_codec)
{
    tps55285_cfg_t c;
    tps55285_cfg_reset(&c, false);
    tps55285_cfg_t before = c;
    CHECK(!tps55285_decode_reg(&c, TPS55285_REG_STATUS, 0xFFu));
    CHECK(!tps55285_decode_reg(&c, 0x08u, 0xFFu));
    CHECK(!tps55285_decode_reg(&c, 0xFFu, 0xFFu));
    CHECK(!tps55285_decode_reg(NULL, 0x00u, 0x00u));
    CHECK(memcmp(&c, &before, sizeof c) == 0);
    CHECK_EQ(tps55285_encode_reg(&c, TPS55285_REG_STATUS), 0u);
    CHECK_EQ(tps55285_encode_reg(&c, 0x08u), 0u);
    CHECK_EQ(tps55285_encode_reg(NULL, 0x02u), 0u);
}

TEST_CASE(a_whole_image_round_trips)
{
    /* The register sequence SLVSI72A describes for 10V out with internal
     * feedback: VOUT_FS 01h, REF 0780h, then MODE with OE. */
    const uint8_t img[TPS55285_CFG_REGS] = {
        0x80u, 0x07u, 0xBCu, 0x23u, 0x41u, 0x5Bu, 0xDEu,
    };
    tps55285_cfg_t c;
    tps55285_decode(img, &c);
    CHECK_EQ(c.vref, 0x780u);
    CHECK(c.current_limit_en);
    CHECK_EQ(c.current_limit, 0x3Cu);
    CHECK_EQ(c.ocp_delay, 2u);
    CHECK_EQ(c.sr, 3u);
    CHECK(!c.fb);
    CHECK(c.fb_ovp);
    CHECK_EQ(c.intfb, 1u);
    CHECK(!c.sc_mask);
    CHECK(c.ocp_mask);
    CHECK(!c.ovp_mask);
    CHECK(c.tsd_mask);
    CHECK(c.cdc_option);
    CHECK_EQ(c.cdc, 3u);
    CHECK(c.oe);
    CHECK(c.spreadspectrum);
    CHECK(!c.hiccup);
    CHECK(c.dischg);
    CHECK_EQ(c.fsw, 3u);
    CHECK(c.fpwm);
    CHECK(!c.dischg_2);
    uint8_t out[TPS55285_CFG_REGS];
    tps55285_encode(&c, out);
    CHECK(memcmp(out, img, sizeof out) == 0);

    /* NULL on either side leaves the other untouched. */
    memset(out, 0x5Au, sizeof out);
    tps55285_encode(NULL, out);
    tps55285_encode(&c, NULL);
    CHECK_EQ(out[0], 0x5Au);
    tps55285_cfg_t keep = c;
    tps55285_decode(NULL, &c);
    tps55285_decode(img, NULL);
    CHECK(memcmp(&keep, &c, sizeof c) == 0);
    tps55285_cfg_reset(NULL, true);
}

TEST_CASE(status_encodes_and_decodes_every_flag_and_mode)
{
    tps55285_status_t s;
    tps55285_status_decode(0x01u, &s);
    CHECK(!s.scp && !s.ocp && !s.ovp && !s.tsd);
    CHECK_EQ(s.op, TPS55285_OP_BUCK);
    tps55285_status_decode(0xFEu, &s); /* reserved bits 3:2 set */
    CHECK(s.scp && s.ocp && s.ovp && s.tsd);
    CHECK_EQ(s.op, TPS55285_OP_BUCK_BOOST);
    CHECK_EQ(tps55285_status_encode(&s), 0xF2u);
    tps55285_status_decode(0x40u, &s);
    CHECK(!s.scp && s.ocp && !s.ovp && !s.tsd);
    CHECK_EQ(s.op, TPS55285_OP_BOOST);
    CHECK_EQ(tps55285_status_encode(&s), 0x40u);
    s.op = TPS55285_OP_RESERVED;
    s.ocp = false;
    s.scp = true;
    CHECK_EQ(tps55285_status_encode(&s), 0x83u);
    s.op = (tps55285_op_t)7; /* cut to 2 bits */
    CHECK_EQ(tps55285_status_encode(&s), 0x83u);
    CHECK_EQ(tps55285_status_encode(NULL), 0x01u);
    tps55285_status_decode(0x00u, NULL);
}

TEST_CASE(the_mode_pin_selects_address_and_default_oe)
{
    CHECK_EQ(tps55285_mode_pin_addr(TPS55285_MODE_PIN_0R), 0x75u);
    CHECK_EQ(tps55285_mode_pin_addr(TPS55285_MODE_PIN_24K9), 0x75u);
    CHECK_EQ(tps55285_mode_pin_addr(TPS55285_MODE_PIN_48K7), 0x74u);
    CHECK_EQ(tps55285_mode_pin_addr(TPS55285_MODE_PIN_OPEN), 0x74u);
    CHECK_EQ(tps55285_mode_pin_addr((tps55285_mode_pin_t)9), 0x74u);
    CHECK(!tps55285_mode_pin_default_oe(TPS55285_MODE_PIN_0R));
    CHECK(tps55285_mode_pin_default_oe(TPS55285_MODE_PIN_24K9));
    CHECK(!tps55285_mode_pin_default_oe(TPS55285_MODE_PIN_48K7));
    CHECK(tps55285_mode_pin_default_oe(TPS55285_MODE_PIN_OPEN));
    CHECK(tps55285_mode_pin_default_oe((tps55285_mode_pin_t)9));
}

/* ------------------------------------------------------------- scaling */

TEST_CASE(vref_meets_every_data_sheet_anchor)
{
    /* SLVSI72A Table 7-2, in microvolts: 45mV + code x 0.5645mV. */
    CHECK_EQ(tps55285_vref_uv(0x000u), 45000u);
    CHECK_EQ(tps55285_vref_uv(0x001u), 45565u);   /* 45.5645mV, rounded */
    CHECK_EQ(tps55285_vref_uv(0x002u), 46129u);
    CHECK_EQ(tps55285_vref_uv(0x1A4u), 282090u);  /* 282mV */
    CHECK_EQ(tps55285_vref_uv(0x334u), 507890u);  /* 508mV */
    CHECK_EQ(tps55285_vref_uv(0x58Cu), 846590u);  /* 846mV */
    CHECK_EQ(tps55285_vref_uv(0x780u), 1128840u); /* 1129mV */
    CHECK_EQ(tps55285_vref_uv(0x7FEu), 1199967u); /* 1200mV */
    CHECK_EQ(tps55285_vref_uv(0x7FFu), 1200532u);
    CHECK_EQ(tps55285_vref_uv(0x800u), 1200532u); /* clamped */
    CHECK_EQ(tps55285_vref_uv(0xFFFFu), 1200532u);
}

TEST_CASE(vref_code_is_the_nearest_and_clamps)
{
    CHECK_EQ(tps55285_vref_code(0u), 0u);
    CHECK_EQ(tps55285_vref_code(45000u), 0u);
    CHECK_EQ(tps55285_vref_code(45282u), 0u);   /* below half a step */
    CHECK_EQ(tps55285_vref_code(45283u), 1u);   /* at or past half a step */
    CHECK_EQ(tps55285_vref_code(282000u), 0x1A4u);
    CHECK_EQ(tps55285_vref_code(1129000u), 0x780u);
    CHECK_EQ(tps55285_vref_code(1200000u), 0x7FEu);
    CHECK_EQ(tps55285_vref_code(1200532u), 0x7FFu);
    CHECK_EQ(tps55285_vref_code(5000000u), 0x7FFu);
    CHECK_EQ(tps55285_vref_code(UINT32_MAX), 0x7FFu);
    /* Every code maps back to itself. */
    for (uint16_t k = 0; k <= TPS55285_VREF_MAX; ++k)
        CHECK_EQ(tps55285_vref_code(tps55285_vref_uv(k)), k);
}

TEST_CASE(internal_feedback_ratios_and_output_voltages)
{
    CHECK_EQ(tps55285_intfb_ratio_e6(0u), 225600u);
    CHECK_EQ(tps55285_intfb_ratio_e6(1u), 112800u);
    CHECK_EQ(tps55285_intfb_ratio_e6(2u), 75200u);
    CHECK_EQ(tps55285_intfb_ratio_e6(3u), 56400u);
    CHECK_EQ(tps55285_intfb_ratio_e6(7u), 56400u); /* cut to 2 bits */

    /* REF 0780h (1128.84mV): 5V, 10V, 15V, 20V nominal (Table 7-6). */
    CHECK_EQ(tps55285_vout_uv(0x780u, 0u), 5003723u);
    CHECK_EQ(tps55285_vout_uv(0x780u, 1u), 10007447u);
    CHECK_EQ(tps55285_vout_uv(0x780u, 2u), 15011170u);
    CHECK_EQ(tps55285_vout_uv(0x780u, 3u), 20014894u);
    /* Inside the electrical-characteristics band of VOUT_FULL. */
    CHECK(tps55285_vout_uv(0x780u, 0u) >= 4930000u
          && tps55285_vout_uv(0x780u, 0u) <= 5070000u);
    CHECK(tps55285_vout_uv(0x780u, 1u) >= 9850000u
          && tps55285_vout_uv(0x780u, 1u) <= 10150000u);
    CHECK(tps55285_vout_uv(0x780u, 2u) >= 14780000u
          && tps55285_vout_uv(0x780u, 2u) <= 15220000u);

    /* REF 0000h (45mV): 0.2V, 0.4V, 0.6V, 0.8V (VOUT_ZERO). */
    CHECK_EQ(tps55285_vout_uv(0x000u, 0u), 199468u);
    CHECK_EQ(tps55285_vout_uv(0x000u, 1u), 398936u);
    CHECK_EQ(tps55285_vout_uv(0x000u, 2u), 598404u);
    CHECK_EQ(tps55285_vout_uv(0x000u, 3u), 797872u);
    /* Reset values: 282.09mV / 0.0564 = 5.0V. */
    CHECK_EQ(tps55285_vout_uv(0x1A4u, 3u), 5001596u);
    /* Top code with the lowest ratio, and a clamped code. */
    CHECK_EQ(tps55285_vout_uv(0x7FFu, 3u), 21286020u);
    CHECK_EQ(tps55285_vout_uv(0xFFFFu, 3u), 21286020u);
}

TEST_CASE(one_vref_step_is_the_data_sheet_output_step)
{
    /* 10mV, 7.5mV, 5mV, 2.5mV per code (Table 7-6), within 0.1%. */
    static const uint32_t step_nom[4] = { 2500u, 5000u, 7500u, 10000u };
    for (uint8_t f = 0; f < 4u; ++f) {
        uint32_t d = tps55285_vout_uv(0x401u, f) - tps55285_vout_uv(0x400u, f);
        CHECK(d >= step_nom[f] && d <= step_nom[f] + step_nom[f] / 1000u + 1u);
    }
}

TEST_CASE(vout_code_is_the_nearest_and_clamps)
{
    CHECK_EQ(tps55285_vout_code(10000000u, 1u), 0x77Fu); /* 10.002V vs 10.007V */
    CHECK_EQ(tps55285_vout_code(10007447u, 1u), 0x780u);
    CHECK_EQ(tps55285_vout_code(5000000u, 3u), 0x1A4u);
    CHECK_EQ(tps55285_vout_code(800000u, 3u), 0u);
    CHECK_EQ(tps55285_vout_code(0u, 0u), 0u);
    CHECK_EQ(tps55285_vout_code(100000000u, 3u), 0x7FFu);
    CHECK_EQ(tps55285_vout_code(UINT32_MAX, 0u), 0x7FFu);
    /* Every code of every ratio maps back to itself. */
    for (uint8_t f = 0; f < 4u; ++f)
        for (uint16_t k = 0; k <= TPS55285_VREF_MAX; ++k)
            CHECK_EQ(tps55285_vout_code(tps55285_vout_uv(k, f), f), k);
}

TEST_CASE(external_feedback_scales_vref_by_the_divider)
{
    /* 100k over 10k: 11 x VREF. */
    CHECK_EQ(tps55285_vout_ext_uv(0x1A4u, 100000u, 10000u), 3102990u);
    CHECK_EQ(tps55285_vout_ext_uv(0x780u, 100000u, 10000u), 12417240u);
    /* 102k over 11.3k: 1128.84mV x 10.0265. */
    CHECK_EQ(tps55285_vout_ext_uv(0x780u, 102000u, 11300u), 11318369u);
    /* No upper resistor: VREF itself. */
    CHECK_EQ(tps55285_vout_ext_uv(0x000u, 0u, 1000u), 45000u);
    CHECK_EQ(tps55285_vout_ext_uv(0x780u, 100000u, 0u), 0u);
    CHECK_EQ(tps55285_vout_ext_uv(0x7FFu, UINT32_MAX, 1u), UINT32_MAX);
}

TEST_CASE(current_limit_codes_meet_the_table)
{
    /* SLVSI72A Table 7-3. */
    CHECK_EQ(tps55285_ilim_ma(0u), 500u);
    CHECK_EQ(tps55285_ilim_ma(1u), 500u);
    CHECK_EQ(tps55285_ilim_ma(10u), 500u);
    CHECK_EQ(tps55285_ilim_ma(11u), 550u);
    CHECK_EQ(tps55285_ilim_ma(12u), 600u);
    CHECK_EQ(tps55285_ilim_ma(20u), 1000u);
    CHECK_EQ(tps55285_ilim_ma(40u), 2000u);
    CHECK_EQ(tps55285_ilim_ma(60u), 3000u);
    CHECK_EQ(tps55285_ilim_ma(100u), 5000u);
    CHECK_EQ(tps55285_ilim_ma(127u), 6350u);
    CHECK_EQ(tps55285_ilim_ma(0xFFu), 6350u); /* cut to 7 bits */
    CHECK_EQ(tps55285_ilim_ma(0x8Au), 500u);  /* 0x0A after the cut */
    /* The electrical-characteristics register bytes: 1A, 3A, 5A. */
    CHECK_EQ(tps55285_ilim_ma(0x94u & TPS55285_IOUT_LIMIT_SETTING), 1000u);
    CHECK_EQ(tps55285_ilim_ma(0xBCu & TPS55285_IOUT_LIMIT_SETTING), 3000u);
    CHECK_EQ(tps55285_ilim_ma(0xE4u & TPS55285_IOUT_LIMIT_SETTING), 5000u);
    CHECK((0x94u & TPS55285_IOUT_LIMIT_EN) != 0u);
}

TEST_CASE(current_limit_code_is_the_highest_limit_not_above)
{
    CHECK_EQ(tps55285_ilim_code(0u), 10u);
    CHECK_EQ(tps55285_ilim_code(500u), 10u);
    CHECK_EQ(tps55285_ilim_code(549u), 10u);
    CHECK_EQ(tps55285_ilim_code(550u), 11u);
    CHECK_EQ(tps55285_ilim_code(3049u), 60u);
    CHECK_EQ(tps55285_ilim_code(3050u), 61u);
    CHECK_EQ(tps55285_ilim_code(6349u), 126u);
    CHECK_EQ(tps55285_ilim_code(6350u), 127u);
    CHECK_EQ(tps55285_ilim_code(UINT32_MAX), 127u);
    for (uint8_t k = 10; k <= 127u; ++k)
        CHECK_EQ(tps55285_ilim_code(tps55285_ilim_ma(k)), k);
}

TEST_CASE(delay_slew_and_frequency_tables)
{
    CHECK_EQ(tps55285_ocp_delay_us(0u), 128u);
    CHECK_EQ(tps55285_ocp_delay_us(1u), 3072u);
    CHECK_EQ(tps55285_ocp_delay_us(2u), 6144u);
    CHECK_EQ(tps55285_ocp_delay_us(3u), 12288u);
    CHECK_EQ(tps55285_ocp_delay_us(4u), 128u);
    CHECK_EQ(tps55285_sr_uv_per_us(0u), 1250u);
    CHECK_EQ(tps55285_sr_uv_per_us(1u), 2500u);
    CHECK_EQ(tps55285_sr_uv_per_us(2u), 5000u);
    CHECK_EQ(tps55285_sr_uv_per_us(3u), 10000u);
    CHECK_EQ(tps55285_sr_uv_per_us(7u), 10000u);
    CHECK_EQ(tps55285_fsw_hz(0u), 400000u);
    CHECK_EQ(tps55285_fsw_hz(1u), 800000u);
    CHECK_EQ(tps55285_fsw_hz(2u), 1600000u);
    CHECK_EQ(tps55285_fsw_hz(3u), 2100000u);
    CHECK_EQ(tps55285_fsw_hz(5u), 800000u);
}

TEST_CASE(cable_compensation_rise_is_linear_in_current)
{
    /* code x 0.1V at 5A. */
    CHECK_EQ(tps55285_cdc_rise_uv(0u, 5000u), 0u);
    CHECK_EQ(tps55285_cdc_rise_uv(1u, 5000u), 100000u);
    CHECK_EQ(tps55285_cdc_rise_uv(4u, 5000u), 400000u);
    CHECK_EQ(tps55285_cdc_rise_uv(7u, 5000u), 700000u);
    CHECK_EQ(tps55285_cdc_rise_uv(7u, 1000u), 140000u); /* EC: 140mV at 1A */
    CHECK_EQ(tps55285_cdc_rise_uv(1u, 1u), 20u);
    CHECK_EQ(tps55285_cdc_rise_uv(7u, 0u), 0u);
    CHECK_EQ(tps55285_cdc_rise_uv(9u, 5000u), 100000u); /* cut to 3 bits */
    CHECK_EQ(tps55285_cdc_rise_uv(7u, UINT32_MAX), UINT32_MAX);
}

int main(void)
{
    RUN(every_register_has_its_reset_value);
    RUN(write_and_read_masks_leave_out_reserved_and_read_only_bits);
    RUN(the_reset_configuration_decodes_from_the_reset_bytes);
    RUN(a_default_oe_strap_sets_oe_and_external_feedback);
    RUN(each_field_sits_on_its_bits);
    RUN(reserved_bits_decode_to_nothing_and_encode_as_zero);
    RUN(the_two_ref_bytes_each_keep_the_other_half);
    RUN(a_field_wider_than_its_bits_is_cut);
    RUN(status_and_undefined_addresses_are_refused_by_the_config_codec);
    RUN(a_whole_image_round_trips);
    RUN(status_encodes_and_decodes_every_flag_and_mode);
    RUN(the_mode_pin_selects_address_and_default_oe);
    RUN(vref_meets_every_data_sheet_anchor);
    RUN(vref_code_is_the_nearest_and_clamps);
    RUN(internal_feedback_ratios_and_output_voltages);
    RUN(one_vref_step_is_the_data_sheet_output_step);
    RUN(vout_code_is_the_nearest_and_clamps);
    RUN(external_feedback_scales_vref_by_the_divider);
    RUN(current_limit_codes_meet_the_table);
    RUN(current_limit_code_is_the_highest_limit_not_above);
    RUN(delay_slew_and_frequency_tables);
    RUN(cable_compensation_rise_is_linear_in_current);
    return test_summary("tps55285_codec");
}
