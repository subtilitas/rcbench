/**
 * @file
 * @brief The servo node(9x) rail's part drivers (shared/rsn9/rsn9_parts.c): the TPS55285
 *         REF clamp and read-back of F13, the HUSB238 contract, the IOUT_LIMIT
 *         of F11, the FPWM rule of F6 and the INA3221 Critical limits.
 *
 * The failures this is about: a set point above 8.40V reaching REF, a
 * write that is taken as done without its read-back, a contract decoded
 * one table row off, an IOUT_LIMIT that lets the VIN current exceed a PD
 * contract, FPWM with a USB source attached, and a Critical limit off by
 * a factor or with the wrong sign.  Expected register values are
 * literals worked out from the data sheets.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "rsn9_fake.h"

static fake_t F;

/** A board with the converter enabled (RAIL_EN high, heartbeat seen). */
static void powered(void)
{
    fake_init(&F);
    fake_rail_en(&F, true);
}

/* --------------------------------------------------------- TPS55285 */

TEST_CASE(ref_codes_follow_intfb_01_and_clamp_at_8v40)
{
    CHECK_EQ(rsn9_tps_ref_code(8400u), 0x063Fu);
    CHECK_EQ(rsn9_tps_ref_code(8401u), 0x063Fu);
    CHECK_EQ(rsn9_tps_ref_code(10000u), 0x063Fu);
    CHECK_EQ(rsn9_tps_ref_code(65535u), 0x063Fu);
    CHECK_EQ(rsn9_tps_ref_code(800u), 0x0050u);
    CHECK_EQ(rsn9_tps_ref_code(0u), 0x0050u);
    /* 5.0V: (5.0 x 0.1128 - 0.045) / 0.0005645 = 919.4 -> 919 = 0397h. */
    CHECK_EQ(rsn9_tps_ref_code(5000u), 0x0397u);
}

TEST_CASE(a_ref_write_is_clamped_low_byte_first_and_read_back)
{
    powered();
    CHECK_EQ(rsn9_tps_write_ref(&F.hw, 0x07FFu), RSN9_OK);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x00u), 0x3Fu);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x01u), 0x06u);
    /* One write from 00h carries both bytes; no write starts at 01h. */
    const int lsb = fake_find(&F, 0u, EV_WR, 1u, 0x75u, 0x00, 0x3F);
    CHECK(lsb >= 0);
    CHECK_EQ(fake_count(&F, EV_WR, 1u, 0x75u, 0x00, -1), 1u);
    CHECK_EQ(fake_find(&F, 0u, EV_WR, 1u, 0x75u, 0x01, -1), -1);
    CHECK(fake_find(&F, (unsigned)lsb, EV_RD, 1u, 0x75u, 0x00, -1) == lsb + 1);
    CHECK(F.vref_max <= 0x063Fu);
}

TEST_CASE(a_ref_byte_that_does_not_read_back_is_a_ref_error)
{
    powered();
    F.ref_drift = true;
    CHECK_EQ(rsn9_tps_write_ref(&F.hw, 0x0397u), RSN9_E_REF);
}

TEST_CASE(a_register_that_keeps_its_value_is_a_readback_error)
{
    powered();
    F.drop_reg = 0x05;
    CHECK_EQ(rsn9_tps_write(&F.hw, 0x05u, 0xE0u), RSN9_E_READBACK);
    CHECK_EQ(rsn9_tps_write(&F.hw, 0x03u, 0x02u), RSN9_OK);
}

TEST_CASE(a_silent_converter_is_a_nack)
{
    fake_init(&F);
    CHECK_EQ(rsn9_tps_write(&F.hw, 0x06u, 0x30u), RSN9_E_NACK);
    CHECK_EQ(rsn9_tps_write_ref(&F.hw, 0x0397u), RSN9_E_NACK);
    CHECK(!rsn9_tps_answers(&F.hw));
    const uint8_t img[RSN9_TPS_REGS] = {0};
    CHECK_EQ(rsn9_tps_check(&F.hw, img), RSN9_E_NACK);
}

TEST_CASE(the_check_tells_reset_ref_and_other_registers_apart)
{
    powered();
    uint8_t img[RSN9_TPS_REGS] = {0x97u, 0x03u, 0xFFu, 0x01u, 0x01u, 0xF0u, 0xB0u};
    CHECK_EQ(rsn9_tps_write_ref(&F.hw, 0x0397u), RSN9_OK);
    for (uint8_t a = 2u; a < RSN9_TPS_REGS; ++a)
        CHECK_EQ(rsn9_tps_write(&F.hw, a, img[a]), RSN9_OK);
    CHECK_EQ(rsn9_tps_check(&F.hw, img), RSN9_OK);
    F.tps.reg[1] = 0x04u;
    CHECK_EQ(rsn9_tps_check(&F.hw, img), RSN9_E_REF);
    F.tps.reg[1] = 0x03u;
    F.tps.reg[5] = 0xE0u;
    CHECK_EQ(rsn9_tps_check(&F.hw, img), RSN9_E_READBACK);
    /* Registers at reset: OE reads 0. */
    tps55285_target_set_en(&F.tps, false);
    tps55285_target_set_en(&F.tps, true);
    CHECK_EQ(rsn9_tps_check(&F.hw, img), RSN9_E_RESET);
}

/* ----------------------------------------------------------- HUSB238 */

TEST_CASE(pd_status_decodes_voltage_current_and_attach)
{
    rsn9_contract_t c;
    rsn9_pd_decode(0x6Au, 0x48u, &c); /* 20V, 3.0A, attached */
    CHECK(c.read_ok && c.attached);
    CHECK_EQ(c.mv, 20000u);
    CHECK_EQ(c.ma, 3000u);
    rsn9_pd_decode(0x4Fu, 0x40u, &c); /* 15V, 5.0A */
    CHECK_EQ(c.mv, 15000u);
    CHECK_EQ(c.ma, 5000u);
    rsn9_pd_decode(0x20u, 0x40u, &c); /* 9V, 0.5A */
    CHECK_EQ(c.mv, 9000u);
    CHECK_EQ(c.ma, 500u);
    rsn9_pd_decode(0x00u, 0x47u, &c); /* no PD: 5V at 3.0A (5V_CURRENT 11b) */
    CHECK_EQ(c.mv, 5000u);
    CHECK_EQ(c.ma, 3000u);
    rsn9_pd_decode(0x00u, 0x40u, &c); /* attached, nothing negotiated */
    CHECK(c.attached);
    CHECK_EQ(c.mv, 0u);
    rsn9_pd_decode(0x7Au, 0x40u, &c); /* reserved voltage code: no contract */
    CHECK(c.attached);
    CHECK_EQ(c.mv, 0u);
    CHECK_EQ(c.ma, 0u);
    rsn9_pd_decode(0xFFu, 0x44u, &c); /* reserved code, 5V_VOLTAGE set: 5V */
    CHECK_EQ(c.mv, 5000u);
    CHECK_EQ(c.ma, 500u);
    rsn9_pd_decode(0x6Au, 0xBFu, &c); /* CC_DIR and PD_RESPONSE bits ignored */
    CHECK_EQ(c.mv, 0u);
    CHECK(!c.attached);
    rsn9_pd_decode(0x6Au, 0x00u, &c); /* nothing attached */
    CHECK(c.read_ok && !c.attached);
    CHECK_EQ(c.mv, 0u);
    CHECK_EQ(c.ma, 0u);
}

TEST_CASE(pd_read_reports_a_silent_part)
{
    fake_init(&F);
    F.husb_present = false;
    rsn9_contract_t c = {true, true, 1u, 1u};
    CHECK(!rsn9_pd_read(&F.hw, &c));
    CHECK(!c.read_ok && !c.attached);
    CHECK_EQ(c.mv, 0u);
    F.husb_present = true;
    fake_usb(&F, 6u, 10u);
    CHECK(rsn9_pd_read(&F.hw, &c));
    CHECK_EQ(c.mv, 20000u);
    CHECK_EQ(fake_find(&F, 0u, EV_RD, 0u, 0x08u, 0x00, -1) >= 0, true);
}

TEST_CASE(iout_limit_keeps_the_vin_current_inside_the_contract)
{
    rsn9_contract_t c = {true, true, 20000u, 3000u};
    /* (60W - 3.9W) x 0.90 / 8.40V = 6.010A. */
    CHECK_EQ(rsn9_ilim_ma(&c, 20000u), 6010u);
    c.mv = 15000u;
    /* (45W - 3.9W) x 0.90 / 8.40V = 4.403A. */
    CHECK_EQ(rsn9_ilim_ma(&c, 15000u), 4403u);
    c.mv = 9000u;
    c.ma = 2000u;
    /* (18W - 3.9W) x 0.90 / 8.40V = 1.510A. */
    CHECK_EQ(rsn9_ilim_ma(&c, 9000u), 1510u);
    c.mv = 5000u;
    c.ma = 500u;
    CHECK_EQ(rsn9_ilim_ma(&c, 5000u), 500u);
    c.mv = 20000u;
    c.ma = 5000u;
    CHECK_EQ(rsn9_ilim_ma(&c, 20000u), 6350u);
    /* A pack: the HUSB238 answers, nothing attached. */
    const rsn9_contract_t pack = {true, false, 0u, 0u};
    CHECK_EQ(rsn9_ilim_ma(&pack, 16800u), 6350u);
    /* No readable contract: 3A x VIN. */
    const rsn9_contract_t none = {false, false, 0u, 0u};
    CHECK_EQ(rsn9_ilim_ma(&none, 12000u), 3439u);
    CHECK_EQ(rsn9_ilim_ma(&none, 1000u), 500u);
}

TEST_CASE(fpwm_needs_a_pack_and_a_pack_voltage)
{
    const rsn9_contract_t pack = {true, false, 0u, 0u};
    const rsn9_contract_t usb = {true, true, 20000u, 3000u};
    const rsn9_contract_t none = {false, false, 0u, 0u};
    CHECK(rsn9_fpwm_allowed(&pack, 16800u));
    CHECK(rsn9_fpwm_allowed(&pack, 8000u));
    CHECK(rsn9_fpwm_allowed(&pack, 21000u));
    CHECK(!rsn9_fpwm_allowed(&pack, 7999u));
    CHECK(!rsn9_fpwm_allowed(&pack, 21001u));
    CHECK(!rsn9_fpwm_allowed(&usb, 16800u));
    CHECK(!rsn9_fpwm_allowed(&none, 16800u));
}

/* ----------------------------------------------------------- INA3221 */

TEST_CASE(critical_limits_are_40uv_steps_in_bits_15_to_3)
{
    CHECK_EQ(rsn9_ina_crit_reg(4000), 0x3E80u); /* 80mV, code 2000 */
    CHECK_EQ(rsn9_ina_crit_reg(3000), 0x2EE0u); /* 60mV, code 1500 */
    CHECK_EQ(rsn9_ina_crit_reg(0), 0x0000u);
    CHECK_EQ(rsn9_ina_crit_reg(-16), 0xFFC0u);  /* code -8 */
    CHECK_EQ(rsn9_ina_crit_reg(100000), 0x7FF8u);
    CHECK_EQ(rsn9_ina_crit_reg(-100000), 0x8000u);
}

TEST_CASE(setup_writes_config_limits_and_latch_and_reads_them_back)
{
    fake_init(&F);
    const uint16_t ma[3] = {4000u, 3000u, 2000u};
    F.ina[1].flags = 0x0200u;
    CHECK_EQ(rsn9_ina_setup(&F.hw, 1u, ma), RSN9_OK);
    CHECK_EQ(F.ina[1].cfg, 0x7007u);
    CHECK_EQ(F.ina[1].crit[0], 0x3E80u);
    CHECK_EQ(F.ina[1].crit[1], 0x2EE0u);
    CHECK_EQ(F.ina[1].crit[2], 0x1F40u);
    CHECK_EQ(F.ina[1].me, 0x0400u);
    CHECK_EQ(F.ina[1].flags, 0u); /* cleared by the Mask/Enable read */
    F.ina[2].drop_crit = true;
    CHECK_EQ(rsn9_ina_setup(&F.hw, 2u, ma), RSN9_E_READBACK);
    F.ina[0].present = false;
    CHECK_EQ(rsn9_ina_setup(&F.hw, 0u, ma), RSN9_E_NACK);
}

TEST_CASE(the_alert_names_the_first_flagged_port_and_clears_all)
{
    fake_init(&F);
    CHECK_EQ(rsn9_ina_take_alert(&F.hw), 0xFFu);
    F.ina[1].flags = 0x0100u;        /* CF2 of 0x41: port 5 (k 4) */
    F.ina[2].flags = 0x0080u;        /* CF3 of 0x42: port 9 (k 8) */
    CHECK_EQ(rsn9_ina_take_alert(&F.hw), 4u);
    CHECK_EQ(F.ina[2].flags, 0u);
    CHECK_EQ(rsn9_ina_set_crit(&F.hw, 8u, -16), RSN9_OK);
    CHECK_EQ(F.ina[2].crit[2], 0xFFC0u);
}

TEST_CASE(ina_bus_voltage_reads_the_port_s_channel_in_8mv_steps)
{
    powered();
    F.port_v[4] = 5004.0; /* part 0x41, channel 2: register 04h */
    uint16_t mv = 1u;
    CHECK_EQ(rsn9_ina_bus_mv(&F.hw, 4u, &mv), RSN9_OK);
    CHECK_EQ(mv, 5000u);
    CHECK(fake_find(&F, 0u, EV_RD, 0u, 0x41u, 0x04, -1) >= 0);
    F.port_v[8] = 8400.0; /* part 0x42, channel 3: register 06h */
    CHECK_EQ(rsn9_ina_bus_mv(&F.hw, 8u, &mv), RSN9_OK);
    CHECK_EQ(mv, 8400u);
    CHECK_EQ(rsn9_ina_bus_mv(&F.hw, 9u, &mv), RSN9_E_NACK);
    F.ina[1].present = false;
    CHECK_EQ(rsn9_ina_bus_mv(&F.hw, 3u, &mv), RSN9_E_NACK);
}

int main(void)
{
    RUN(ref_codes_follow_intfb_01_and_clamp_at_8v40);
    RUN(a_ref_write_is_clamped_low_byte_first_and_read_back);
    RUN(a_ref_byte_that_does_not_read_back_is_a_ref_error);
    RUN(a_register_that_keeps_its_value_is_a_readback_error);
    RUN(a_silent_converter_is_a_nack);
    RUN(the_check_tells_reset_ref_and_other_registers_apart);
    RUN(pd_status_decodes_voltage_current_and_attach);
    RUN(pd_read_reports_a_silent_part);
    RUN(iout_limit_keeps_the_vin_current_inside_the_contract);
    RUN(fpwm_needs_a_pack_and_a_pack_voltage);
    RUN(critical_limits_are_40uv_steps_in_bits_15_to_3);
    RUN(setup_writes_config_limits_and_latch_and_reads_them_back);
    RUN(the_alert_names_the_first_flagged_port_and_clears_all);
    RUN(ina_bus_voltage_reads_the_port_s_channel_in_8mv_steps);
    return test_summary("rsn9_parts");
}
