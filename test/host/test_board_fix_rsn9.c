/**
 * @file
 * @brief The servo node(9x) carrier, board 4 (shared/outputs/out_board_rsn9.c,
 *         rsn9_pins.h, board_fix.c): its entry, its catalogue, its roles, and
 *         the arithmetic the IOmcu image runs on its pins.
 *
 * Under test: the board's entry and identity; the 20 catalogue entries,
 * each channel on its printed number, the outputs free and the inputs
 * reserved and named, the sensor bus free on its J826 pin numbers, the
 * reserved mask handing out S1 to S9 and the sensor bus only; each
 * output on a PWM slice of its own, its input one GPIO above it, every PIO
 * pin in GPIO 16 to 47; the port enable table (GPIO 6 skipped); a driven
 * slot taken on each output and refused on the pins either side; SENSE on
 * I2C0 (GPIO 4 and 1) and nothing else, SUPPLY and TONE holding no pin;
 * the three INA3221s fitted, watching S1 to S9, read only, the map with
 * them taken and any other refused; a programming port taking any output and
 * no input; the VIN and RAIL counts against the dividers, with the 8.0V
 * cutoff (F1) and the 9.0V ceiling (F13) on their exact counts; the
 * heartbeat pull-down's rule (F3).
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "board_fix.h"
#include "link_page_ids.h"
#include "link_pages_outputs.h"
#include "link_pages_pins.h"
#include "link_pages_prog.h"
#include "link_pages_sense.h"
#include "link_pages_sense_map.h"
#include "link_pages_supply.h"
#include "link_pages_tone.h"
#include "out_bind.h"
#include "out_pwm_map.h"
#include "out_store_rec.h"
#include "rsn9_pins.h"

#define RSN9 ((uint16_t)OUTBIND_BOARD_RSN9)
#define BIT(pin) ((uint64_t)1u << (pin))

static const outbind_roles_t *roles(void) { return outbind_roles(RSN9); }

/* One register written: whether the carrier takes @p v. */
static bool one(uint8_t page, unsigned reg, uint16_t v)
{
    return board_fix_write_ok(roles(), page, (uint8_t)reg, 1u, &v);
}

/* ------------------------------------------------------------ the board */

TEST_CASE(board_4_is_the_rsn9_carrier_with_its_outputs)
{
    const outbind_board_t *bd = outbind_board(RSN9);
    const outbind_roles_t *r = roles();
    if (bd == NULL || r == NULL) { T_FAIL("no board 4"); return; }
    CHECK_EQ(OUTBIND_BOARD_RSN9, 4);
    CHECK(strcmp(bd->name, "SERVO NODE(9x)") == 0);
    CHECK(bd->fixed);
    CHECK(bd->roles == r);
    CHECK_EQ(bd->count, 20u);
    CHECK(bd->shape == NULL);
    CHECK(bd->pads == NULL);
    CHECK_EQ(outbind_out_count(r), 9u);
    static const uint8_t s[9] = { 20, 16, 18, 24, 22, 26, 28, 30, 32 };
    for (unsigned k = 0; k < RSN9_OUT_COUNT; ++k) {
        CHECK_EQ(r->out[k], s[k]);
        CHECK_EQ(rsn9_out_pin(k), s[k]);
        CHECK_EQ(board_fix_out_index(r, s[k]), (int)k);
        CHECK_EQ(r->conns[k].count, 1u);
        CHECK_EQ(r->conns[k].gpio[0], s[k]);
    }
    CHECK_EQ(rsn9_out_pin(9u), 0xFFu);
    CHECK_EQ(rsn9_in_pin(9u), 0xFFu);
    CHECK_EQ(r->conn_count, 9u);
    CHECK_EQ(r->sda, RSN9_PIN_I2C0_SDA);
    CHECK_EQ(r->scl, RSN9_PIN_I2C0_SCL);
    CHECK(link_sn_pins_pair(r->sda, r->scl));
    CHECK_EQ(r->pd_tx, OUTBIND_NO_GPIO);
    CHECK_EQ(r->pd_rx, OUTBIND_NO_GPIO);
    CHECK_EQ(r->tap, OUTBIND_NO_GPIO);
    CHECK_EQ(r->prog_5v_en, OUTBIND_NO_GPIO);
    CHECK_EQ(r->heartbeat, 37u);
    CHECK(r->prog_on_outs);
    CHECK(r->prog_dshot);
    CHECK(r->no_encoder);
    CHECK(r->ina.on);
    CHECK(r->ina.ro);
    CHECK_EQ(r->ina.part, 0u);
    CHECK_EQ(r->ina.parts, 3u);
    CHECK_EQ(r->ina.shunt_dmohm, 200u);
    CHECK_EQ(r->ina.crit_ma, 0u);
    for (unsigned k = 0; k < RSN9_OUT_COUNT; ++k) {
        CHECK_EQ(r->ina.watch[k], (uint8_t)LINK_SM_WATCH_OUT(k));
        CHECK_EQ(r->ina.feeds[k], BIT(rsn9_out_pin(k)));
    }
    CHECK_EQ(r->supply_max_mv, 8400u);
    /* Board 3 keeps its own entry. */
    CHECK(outbind_board(OUTBIND_BOARD_RSN) != bd);
    CHECK_EQ(outbind_board(OUTBIND_BOARD_RSN)->count, 27u);
}

TEST_CASE(the_catalogue_is_the_channels_on_their_numbers)
{
    const outbind_board_t *bd = outbind_board(RSN9);
    if (bd == NULL) { T_FAIL("no board 4"); return; }
    uint16_t regs[LINK_CAT_COUNT];
    outbind_board_to_regs(bd, regs);
    uint64_t outs = 0u;
    for (unsigned k = 0; k < RSN9_OUT_COUNT; ++k) {
        outs |= BIT(rsn9_out_pin(k));
        const uint8_t o = outbind_index_of(RSN9, rsn9_out_pin(k));
        const uint8_t i = outbind_index_of(RSN9, rsn9_in_pin(k));
        if (o >= bd->count || i >= bd->count) {
            T_FAIL("channel %u not listed", k + 1u);
            continue;
        }
        CHECK(!bd->pins[o].reserved);
        CHECK_EQ(bd->pins[o].pad, k + 1u);
        CHECK(bd->pins[i].reserved);
        CHECK_EQ(bd->pins[i].pad, k + 1u);
        CHECK(bd->pins[i].held_by != NULL
              && strncmp(bd->pins[i].held_by, "RX IN", 5) == 0
              && (unsigned)(bd->pins[i].held_by[5] - '0') == k + 1u);
        CHECK_EQ(LINK_CAT_GPIO(regs[o]), rsn9_out_pin(k));
        CHECK_EQ(LINK_CAT_PAD(regs[o]), k + 1u);
    }
    CHECK_EQ(outs, RSN9_OUT_MASK);
    CHECK_EQ(LINK_CAT_PAD(regs[20]), 0u);       /* past the 20: no pin */
    /* The sensor bus: free, on its J826 pin numbers. */
    const uint8_t scl = outbind_index_of(RSN9, RSN9_PIN_I2C0_SCL);
    const uint8_t sda = outbind_index_of(RSN9, RSN9_PIN_I2C0_SDA);
    if (scl >= bd->count || sda >= bd->count) {
        T_FAIL("the sensor bus is not listed");
    } else {
        CHECK(!bd->pins[scl].reserved);
        CHECK(!bd->pins[sda].reserved);
        CHECK_EQ(bd->pins[scl].pad, 2u);
        CHECK_EQ(bd->pins[sda].pad, 3u);
    }
    /* The mask hands out S1 to S9 and the sensor bus, nothing else. */
    const uint64_t mask = outbind_reserved_mask(RSN9);
    CHECK_EQ(~mask, RSN9_OUT_MASK | BIT(RSN9_PIN_I2C0_SDA)
                        | BIT(RSN9_PIN_I2C0_SCL));
    CHECK((mask & BIT(RSN9_PIN_HEARTBEAT)) != 0u);
    CHECK((mask & BIT(RSN9_PIN_RAIL_EN)) != 0u);
    CHECK((mask & BIT(RSN9_PIN_UART_TX)) != 0u);
    CHECK((mask & BIT(RSN9_PIN_UART_RX)) != 0u);
    CHECK_EQ(outbind_cell_count(RSN9), 9u);
}

TEST_CASE(each_output_has_its_slice_and_its_input_one_above)
{
    static const uint8_t slice[9] = { 2, 0, 1, 4, 3, 5, 6, 7, 8 };
    uint16_t slices = 0u;
    for (unsigned k = 0; k < RSN9_OUT_COUNT; ++k) {
        const uint8_t s = out_pwm_slice_of(rsn9_out_pin(k));
        CHECK_EQ(s, slice[k]);
        CHECK_EQ(out_pwm_channel_of(rsn9_out_pin(k)), 0u);   /* A */
        slices |= (uint16_t)(1u << s);
        CHECK_EQ(rsn9_in_pin(k), rsn9_out_pin(k) + 1u);
        CHECK(rsn9_out_pin(k) >= 16u && rsn9_in_pin(k) <= 47u);
    }
    CHECK_EQ(slices, 0x01FFu);
}

TEST_CASE(the_port_enables_skip_crit_n)
{
    static const uint8_t en[9] = { 5, 7, 8, 9, 10, 11, 12, 13, 14 };
    uint64_t used = 0u;
    for (unsigned k = 0; k < RSN9_OUT_COUNT; ++k) {
        CHECK_EQ(rsn9_port_en_pin(k), en[k]);
        used |= BIT(rsn9_port_en_pin(k));
    }
    CHECK_EQ(rsn9_port_en_pin(9u), 0xFFu);
    CHECK((used & BIT(RSN9_PIN_CRIT_N)) == 0u);
    /* No signal on a pin that is not connected, none on an output. */
    const uint64_t sig = used | BIT(RSN9_PIN_I2C0_SCL) | BIT(RSN9_PIN_UART_TX)
                         | BIT(RSN9_PIN_UART_RX) | BIT(RSN9_PIN_I2C0_SDA)
                         | BIT(RSN9_PIN_CRIT_N) | BIT(RSN9_PIN_LED)
                         | BIT(RSN9_PIN_I2C1_SDA) | BIT(RSN9_PIN_RAIL_EN)
                         | BIT(RSN9_PIN_TPS_INT_N) | BIT(RSN9_PIN_HEARTBEAT)
                         | BIT(RSN9_PIN_I2C1_SCL) | BIT(RSN9_PIN_VIN_SENSE)
                         | BIT(RSN9_PIN_RAIL_SENSE) | BIT(RSN9_PIN_SW_FITTED);
    CHECK_EQ(__builtin_popcountll(sig), 23);
    CHECK((sig & RSN9_NC_MASK) == 0u);
    CHECK((sig & RSN9_OUT_MASK) == 0u);
    /* Every GPIO is a signal, an output, an input or not connected. */
    uint64_t ins = 0u;
    for (unsigned k = 0; k < RSN9_OUT_COUNT; ++k) { ins |= BIT(rsn9_in_pin(k)); }
    CHECK_EQ(sig | RSN9_OUT_MASK | ins | RSN9_NC_MASK,
             (1ull << RSN9_GPIOS) - 1u);
    /* The analogue inputs on their ADC channels: GPIO 40 + n. */
    CHECK_EQ(RSN9_PIN_VIN_SENSE, 40u + RSN9_ADC_VIN);
    CHECK_EQ(RSN9_PIN_RAIL_SENSE, 40u + RSN9_ADC_RAIL);
}

/* ------------------------------------------------------------ the pages */

TEST_CASE(a_driven_slot_sits_on_one_of_the_nine_outputs)
{
    const outbind_roles_t *r = roles();
    uint16_t slots[LINK_OS_ALL];
    memset(slots, 0, sizeof(slots));
    for (unsigned k = 0; k < RSN9_OUT_COUNT; ++k) {
        uint16_t *x = &slots[k * LINK_OS_STRIDE];
        x[LINK_OS_DRIVER]  = LINK_DRIVER_PWM;
        x[LINK_OS_PIN]     = rsn9_out_pin(k);
        x[LINK_OS_RANGE]   = LINK_OS_RANGE_OF(k, 1u);
        x[LINK_OS_RATE_HZ] = 50u;
    }
    CHECK(board_fix_slots_ok(r, slots));
    uint16_t *x = &slots[12u * LINK_OS_STRIDE];
    x[LINK_OS_DRIVER] = LINK_DRIVER_DSHOT;
    for (unsigned g = 0; g < 64u; ++g) {
        x[LINK_OS_PIN] = (uint16_t)g;
        const bool out = g < 48u && (RSN9_OUT_MASK & BIT(g)) != 0u;
        if (board_fix_slots_ok(r, slots) != out) {
            T_FAIL("a slot on GP%u: taken %d", g, !out);
        }
    }
}

TEST_CASE(sense_is_on_i2c0_and_supply_and_tone_hold_no_pin)
{
    CHECK(one(LINK_PAGE_SENSE, LINK_SN_SDA_PIN, RSN9_PIN_I2C0_SDA));
    CHECK(one(LINK_PAGE_SENSE, LINK_SN_SCL_PIN, RSN9_PIN_I2C0_SCL));
    CHECK(!one(LINK_PAGE_SENSE, LINK_SN_SDA_PIN, 16u));
    CHECK(!one(LINK_PAGE_SENSE, LINK_SN_SCL_PIN, 5u));
    CHECK(!one(LINK_PAGE_SENSE, LINK_SN_SDA_PIN, OUTBIND_NO_GPIO));
    CHECK(!one(LINK_PAGE_SUPPLY, LINK_SP_TX_PIN, 34u));
    CHECK(!one(LINK_PAGE_SENSE, LINK_SN_ENABLE, LINK_SN_EN_AS5600));
    CHECK(!one(LINK_PAGE_TONE, LINK_TN_ENABLE, 0u));
}

/* The three port monitors: fitted and watching S1 to S9 whatever a kept
 * record says, read only, no critical limit of SENSE's. */
TEST_CASE(the_ina3221s_are_fitted_read_only_and_watch_the_ports)
{
    const outbind_roles_t *r = roles();
    out_store_t cfg;
    out_store_cfg_defaults(&cfg);
    cfg.sense[LINK_SN_SDA_PIN] = 16u;
    cfg.sense[LINK_SN_SCL_PIN] = 17u;
    board_fix_store(r, &cfg);
    CHECK_EQ(cfg.sense[LINK_SN_SDA_PIN], 4u);
    CHECK_EQ(cfg.sense[LINK_SN_SCL_PIN], 1u);
    CHECK_EQ(cfg.sense_map_set, 1u);
    CHECK_EQ(cfg.sense_map[LINK_SM_ENABLE] & 0x0Fu, 0x07u);
    CHECK(board_fix_map_ok(r, cfg.sense_map));
    for (unsigned c = 0; c < 9u; ++c) {
        CHECK_EQ(cfg.sense_map[LINK_SM_SHUNT(c)], 200u);
        CHECK_EQ(cfg.sense_map[LINK_SM_WATCH(c)], (uint16_t)LINK_SM_WATCH_OUT(c));
        CHECK_EQ(cfg.sense_limit[c], 0u);
    }
    /* A part dropped, a watch or a shunt changed: refused. */
    uint16_t m[LINK_SM_KEPT];
    memcpy(m, cfg.sense_map, sizeof(m));
    m[LINK_SM_ENABLE] = 0x03u;
    CHECK(!board_fix_map_ok(r, m));
    memcpy(m, cfg.sense_map, sizeof(m));
    m[LINK_SM_SHUNT(4)] = 1000u;
    CHECK(!board_fix_map_ok(r, m));
    CHECK_EQ(board_fix_ina_ro(r), 0x07u);
    uint16_t crit[LINK_SM_CHANNELS];
    uint16_t lim[LINK_SM_CHANNELS];
    memset(lim, 0, sizeof(lim));
    lim[0] = 1000u;
    board_fix_crit(r, lim, crit);
    for (unsigned c = 0; c < LINK_SM_CHANNELS; ++c) {
        CHECK_EQ(crit[c], 0u);
    }
}

TEST_CASE(a_programming_port_takes_any_output_and_no_input)
{
    for (unsigned port = 0; port < LINK_PG_PORTS_MAX; ++port) {
        const unsigned pin = LINK_PG_REG(port, LINK_PG_PIN);
        for (unsigned k = 0; k < RSN9_OUT_COUNT; ++k) {
            if (!one(LINK_PAGE_PROG, pin, rsn9_out_pin(k))) {
                T_FAIL("port %u refused S%u", port, k + 1u);
            }
            if (one(LINK_PAGE_PROG, pin, rsn9_in_pin(k))) {
                T_FAIL("port %u took IN%u", port, k + 1u);
            }
        }
        CHECK(one(LINK_PAGE_PROG, pin, LINK_PG_PIN_NONE));
        CHECK(!one(LINK_PAGE_PROG, pin, RSN9_PIN_HEARTBEAT));
        CHECK(!one(LINK_PAGE_PROG, pin, RSN9_PIN_RAIL_EN));
    }
}

/* ------------------------------------------------- the analogue inputs */

TEST_CASE(vin_and_rail_follow_their_dividers)
{
    CHECK_EQ(rsn9_vin_mv(0u), 0u);
    CHECK_EQ(rsn9_rail_mv(0u), 0u);
    /* Full scale: 3.31V x 37.7 / 4.7 and 3.31V x 133 / 33. */
    CHECK_EQ(rsn9_vin_mv(4095u), 26543u);
    CHECK_EQ(rsn9_rail_mv(4095u), 13337u);
    /* Bits above the 12 of a count are not read. */
    CHECK_EQ(rsn9_vin_mv(0x1000u), 0u);
    /* 20V of a PD contract: 0.1247 x 20V = 2.494V, count 3086. */
    CHECK(rsn9_vin_mv(3086u) >= 19990u && rsn9_vin_mv(3086u) <= 20010u);
    /* 8.4V on the rail: 2.084V, count 2579. */
    CHECK(rsn9_rail_mv(2579u) >= 8390u && rsn9_rail_mv(2579u) <= 8410u);
}

TEST_CASE(the_cutoff_counts_sit_on_8v_and_9v)
{
    CHECK_EQ(RSN9_VIN_OK_RAW, 1235u);
    CHECK(rsn9_vin_mv(RSN9_VIN_OK_RAW) >= RSN9_VIN_CUT_MV);
    CHECK(rsn9_vin_mv(RSN9_VIN_OK_RAW - 1u) < RSN9_VIN_CUT_MV);
    CHECK_EQ(RSN9_RAIL_MAX_RAW, 2763u);
    CHECK(rsn9_rail_mv(RSN9_RAIL_MAX_RAW) <= RSN9_RAIL_CUT_MV);
    CHECK(rsn9_rail_mv(RSN9_RAIL_MAX_RAW + 1u) > RSN9_RAIL_CUT_MV);
    /* F1 and F13 on the sampler's pair. */
    CHECK_EQ(rsn9_cut_of(RSN9_VIN_OK_RAW, 0u), RSN9_CUT_NONE);
    CHECK_EQ(rsn9_cut_of(RSN9_VIN_OK_RAW - 1u, 0u), RSN9_CUT_VIN_LOW);
    CHECK_EQ(rsn9_cut_of(0u, 0u), RSN9_CUT_VIN_LOW);
    CHECK_EQ(rsn9_cut_of(4095u, RSN9_RAIL_MAX_RAW), RSN9_CUT_NONE);
    CHECK_EQ(rsn9_cut_of(4095u, RSN9_RAIL_MAX_RAW + 1u), RSN9_CUT_RAIL_HIGH);
    CHECK_EQ(rsn9_cut_of(0u, 4095u),
             RSN9_CUT_VIN_LOW | RSN9_CUT_RAIL_HIGH);
    /* A count with the ADC's error bit (bit 15) above it: the 12 bits. */
    CHECK_EQ(rsn9_cut_of((uint16_t)(0x8000u | 4095u), 0u), RSN9_CUT_NONE);
}

TEST_CASE(the_heartbeat_pull_down_is_on_while_the_link_is_silent)
{
    CHECK(rsn9_hb_pull_down(false, 0u));
    CHECK(rsn9_hb_pull_down(false, 5u));
    CHECK(!rsn9_hb_pull_down(true, 0u));
    CHECK(!rsn9_hb_pull_down(true, RSN9_LINK_QUIET_MS - 1u));
    CHECK(rsn9_hb_pull_down(true, RSN9_LINK_QUIET_MS));
    CHECK(rsn9_hb_pull_down(true, 0xFFFFFFFFu));
}

TEST_CASE(the_fifo_flags_clear_and_the_fifo_set_up_stays)
{
    /* EN, THRESH 2, an overflow, LEVEL 8, FULL: as the handler reads it. */
    const uint32_t fcs = 0x02000001u | 0x00000800u | 0x00080000u | 0x200u;
    const uint32_t w = rsn9_fcs_ack(fcs);
    CHECK_EQ(w & 0x1u, 0x1u);                  /* EN kept: results enter */
    CHECK_EQ((w >> 24) & 0xFu, 2u);            /* THRESH kept: the IRQ */
    CHECK_EQ(w & 0xC00u, 0xC00u);              /* OVER, UNDER cleared */
    CHECK_EQ(w & ~(RSN9_FCS_RW_MASK | RSN9_FCS_WC_MASK), 0u);
    /* Every read-write field as read, whatever it holds. */
    CHECK_EQ(rsn9_fcs_ack(0xFFFFFFFFu), RSN9_FCS_RW_MASK | RSN9_FCS_WC_MASK);
    CHECK_EQ(rsn9_fcs_ack(0u), RSN9_FCS_WC_MASK);
}

TEST_CASE(a_calibrated_avdd_moves_the_cutoffs_with_it)
{
    /* At the typical AVDD the calibrated forms are the fixed ones. */
    CHECK_EQ(rsn9_vin_ok_raw_at(RSN9_ADC_AVDD_MV), RSN9_VIN_OK_RAW);
    CHECK_EQ(rsn9_rail_max_raw_at(RSN9_ADC_AVDD_MV), RSN9_RAIL_MAX_RAW);
    CHECK_EQ(rsn9_vin_ok_raw_at(0u), RSN9_VIN_OK_RAW);
    CHECK_EQ(rsn9_vin_mv_at(3086u, RSN9_ADC_AVDD_MV), rsn9_vin_mv(3086u));
    CHECK_EQ(rsn9_rail_mv_at(2579u, RSN9_ADC_AVDD_MV), rsn9_rail_mv(2579u));
    /* At either end of the AVDD range the cut stays on 8.0V and 9.0V: the
     * fixed counts would cut at 7.64V and 8.27V instead. */
    static const uint16_t k_avdd[] = { RSN9_ADC_AVDD_MIN_MV, RSN9_ADC_AVDD_MAX_MV };
    for (unsigned i = 0; i < 2u; ++i) {
        const uint16_t a = k_avdd[i];
        const uint16_t ok = rsn9_vin_ok_raw_at(a);
        const uint16_t hi = rsn9_rail_max_raw_at(a);
        CHECK(rsn9_vin_mv_at(ok, a) >= RSN9_VIN_CUT_MV);
        CHECK(rsn9_vin_mv_at((uint16_t)(ok - 1u), a) < RSN9_VIN_CUT_MV);
        CHECK(rsn9_rail_mv_at(hi, a) <= RSN9_RAIL_CUT_MV);
        CHECK(rsn9_rail_mv_at((uint16_t)(hi + 1u), a) > RSN9_RAIL_CUT_MV);
        CHECK_EQ(rsn9_cut_at((uint16_t)(ok - 1u), hi, ok, hi), RSN9_CUT_VIN_LOW);
        CHECK_EQ(rsn9_cut_at(ok, (uint16_t)(hi + 1u), ok, hi), RSN9_CUT_RAIL_HIGH);
        CHECK_EQ(rsn9_cut_at(ok, hi, ok, hi), RSN9_CUT_NONE);
    }
    CHECK(rsn9_vin_ok_raw_at(RSN9_ADC_AVDD_MIN_MV) > rsn9_vin_ok_raw_at(RSN9_ADC_AVDD_MAX_MV));
}

int main(void)
{
    RUN(board_4_is_the_rsn9_carrier_with_its_outputs);
    RUN(the_catalogue_is_the_channels_on_their_numbers);
    RUN(each_output_has_its_slice_and_its_input_one_above);
    RUN(the_port_enables_skip_crit_n);
    RUN(a_driven_slot_sits_on_one_of_the_nine_outputs);
    RUN(sense_is_on_i2c0_and_supply_and_tone_hold_no_pin);
    RUN(the_ina3221s_are_fitted_read_only_and_watch_the_ports);
    RUN(a_programming_port_takes_any_output_and_no_input);
    RUN(vin_and_rail_follow_their_dividers);
    RUN(the_cutoff_counts_sit_on_8v_and_9v);
    RUN(the_heartbeat_pull_down_is_on_while_the_link_is_silent);
    RUN(the_fifo_flags_clear_and_the_fifo_set_up_stays);
    RUN(a_calibrated_avdd_moves_the_cutoffs_with_it);
    return test_summary("board_fix_rsn9");
}
