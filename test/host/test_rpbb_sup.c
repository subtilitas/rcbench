/**
 * @file test_rpbb_sup.c
 * @brief Core 0's supervision of both rpbb converters
 *        (firmware/rpbb/core/rpbb_sup.c), without core 1.
 *
 * Under test: EN low resets the model's registers and takes its block off
 * the bus, also for a fall core 1 counted between two steps; a latch
 * clears MODE.OE of both models; each OE 0 to 1 is one start request and
 * a refused start clears OE; STATUS takes the collected bits once and the
 * present bits always, INT follows the CDC mask; the target waits for a
 * VLIM level that covers it and a lower target goes at once; the DAC
 * read-back count latches on the third failure in a row of a running
 * converter and forgets a glitch; cable compensation waits for a VLIM
 * that covers its rise at 6.35A; a start waits for the target written
 * with it; OE 0 and 1 between two steps is a stop and a start; a braking
 * pull down disarms TRIP_V (not TRIP_I), owns CLAMPk and holds starts
 * from its first step until the VLIM read back covers the target.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <string.h>

#include "greatest.h"

#include "rpbb_limits.h"
#include "rpbb_sup.h"
#include "tps55285.h"
#include "tps55285_target.h"

/** @brief Rig: two models, supervision, report, DAC, commands. */
typedef struct {
    tps55285_target_t m[2];
    tps55285_target_t *mp[2];
    rpbb_sup_t s;
    rpbb_report_t r;
    rpbb_sup_dac_t dac;
    rpbb_cmds_t cmd;
    rpbb_sup_out_t out;
} rig_t;

/** @brief Models at reset, EN high, VLIM read back at 15V's level. */
static void rig_init(rig_t *g)
{
    memset(g, 0, sizeof *g);
    for (unsigned k = 0; k < 2u; ++k) {
        tps55285_target_init(&g->m[k], false, TPS55285_START_POWER_ON);
        g->mp[k] = &g->m[k];
        g->r.c[k].en = true;
        g->dac.armed[k] = true;
        g->dac.vlim_mv[k] = rpbb_vlim_mv(15000);
    }
    rpbb_sup_init(&g->s);
}

/** @brief One step. */
static void step(rig_t *g)
{
    rpbb_sup_step(&g->s, g->mp, &g->r, &g->dac, &g->cmd, &g->out);
}

/** @brief A host write of one register, as the bus delivers it. */
static void wr(tps55285_target_t *t, uint8_t reg, uint8_t v)
{
    CHECK(tps55285_target_start(t, false));
    CHECK(tps55285_target_write(t, reg));
    CHECK(tps55285_target_write(t, v));
    tps55285_target_stop(t);
}

/** @brief A host read of one register. */
static uint8_t rd(tps55285_target_t *t, uint8_t reg)
{
    tps55285_target_start(t, false);
    tps55285_target_write(t, reg);
    tps55285_target_start(t, true);
    const uint8_t v = tps55285_target_read(t);
    tps55285_target_stop(t);
    return v;
}

TEST_CASE(en_low_resets_registers_and_leaves_the_bus)
{
    rig_t g;
    rig_init(&g);
    step(&g);
    CHECK(g.out.listen[0] && g.out.listen[1]);
    wr(&g.m[1], TPS55285_REG_VOUT_SR, 0x03);
    g.r.c[1].en = false;
    step(&g);
    CHECK(!g.out.listen[1]);
    CHECK(g.out.listen[0]);
    CHECK_EQ(tps55285_target_reg(&g.m[1], TPS55285_REG_VOUT_SR),
             TPS55285_RESET_VOUT_SR);
    CHECK(!tps55285_target_start(&g.m[1], false));
    g.r.c[1].en = true;
    step(&g);
    CHECK(g.out.listen[1]);
    /* a fall and a rise between two steps still resets */
    wr(&g.m[1], TPS55285_REG_VOUT_SR, 0x03);
    g.r.c[1].en_falls = 1;
    step(&g);
    CHECK(g.out.listen[1]);
    CHECK_EQ(tps55285_target_reg(&g.m[1], TPS55285_REG_VOUT_SR),
             TPS55285_RESET_VOUT_SR);
    /* the same count again resets nothing */
    wr(&g.m[1], TPS55285_REG_VOUT_SR, 0x03);
    step(&g);
    CHECK_EQ(tps55285_target_reg(&g.m[1], TPS55285_REG_VOUT_SR), 0x03);
}

TEST_CASE(start_requests_refusal_and_latch_clear_oe)
{
    rig_t g;
    rig_init(&g);
    step(&g);
    CHECK_EQ(g.cmd.c[0].start_seq, 0u);
    wr(&g.m[0], TPS55285_REG_MODE, TPS55285_RESET_MODE | TPS55285_MODE_OE);
    step(&g);
    step(&g);
    CHECK(g.cmd.c[0].run);
    CHECK_EQ(g.cmd.c[0].start_seq, 1u);
    /* core 1 refuses: OE back to 0, the host reads it */
    g.r.c[0].start_ack = 1;
    g.r.c[0].start_ok = false;
    step(&g);
    CHECK_EQ(rd(&g.m[0], TPS55285_REG_MODE) & TPS55285_MODE_OE, 0);
    step(&g);
    CHECK(!g.cmd.c[0].run);
    /* a second write is a second request, accepted */
    wr(&g.m[0], TPS55285_REG_MODE, TPS55285_RESET_MODE | TPS55285_MODE_OE);
    step(&g);
    CHECK_EQ(g.cmd.c[0].start_seq, 2u);
    g.r.c[0].start_ack = 2;
    g.r.c[0].start_ok = true;
    wr(&g.m[1], TPS55285_REG_MODE, TPS55285_RESET_MODE | TPS55285_MODE_OE);
    step(&g);
    CHECK(g.cmd.c[0].run);
    CHECK(g.cmd.c[1].run);
    /* a latch clears OE of both */
    g.r.latch_count = 1;
    step(&g);
    CHECK_EQ(tps55285_target_reg(&g.m[0], TPS55285_REG_MODE) &
                 TPS55285_MODE_OE, 0);
    CHECK_EQ(tps55285_target_reg(&g.m[1], TPS55285_REG_MODE) &
                 TPS55285_MODE_OE, 0);
    CHECK(!g.cmd.c[0].run && !g.cmd.c[1].run);
}

TEST_CASE(status_bits_once_present_bits_always_and_int)
{
    rig_t g;
    rig_init(&g);
    g.r.status_seq = 1;
    g.r.status_bits[0] = TPS55285_STATUS_OCP;
    g.r.c[1].live = TPS55285_STATUS_TSD;
    g.r.c[0].op = 2;
    step(&g);
    CHECK_EQ(g.cmd.status_ack, 1u);
    CHECK(g.out.nint[0]); /* reset CDC F0h enables every indication */
    CHECK(g.out.nint[1]);
    CHECK_EQ(rd(&g.m[0], TPS55285_REG_STATUS), TPS55285_STATUS_OCP | 2u);
    /* read once: cleared, not set again by the same hand-over */
    step(&g);
    CHECK_EQ(rd(&g.m[0], TPS55285_REG_STATUS), 2u);
    step(&g);
    CHECK(!g.out.nint[0]);
    /* the present TSD returns after every read */
    CHECK_EQ(rd(&g.m[1], TPS55285_REG_STATUS) & 0xF0u, TPS55285_STATUS_TSD);
    step(&g);
    CHECK_EQ(rd(&g.m[1], TPS55285_REG_STATUS) & 0xF0u, TPS55285_STATUS_TSD);
    /* mask bit 0: no INT */
    wr(&g.m[1], TPS55285_REG_CDC, 0xE0);
    step(&g);
    CHECK(!g.out.nint[1]);
}

TEST_CASE(target_waits_for_a_covering_vlim_and_falls_at_once)
{
    rig_t g;
    rig_init(&g);
    g.dac.vlim_mv[0] = rpbb_vlim_mv(5002); /* the reset target */
    step(&g);
    CHECK_EQ(g.cmd.c[0].vset_mv, 5002);
    CHECK_EQ(g.out.final_mv[0], 5002);
    CHECK_EQ(g.out.now_mv[0], 5002);
    /* 10V asked: the DAC gets it as final target, core 1 not yet */
    wr(&g.m[0], TPS55285_REG_VOUT_FS, 0x02); /* INTFB 10b: 1A4h = 3.75V */
    wr(&g.m[0], TPS55285_REG_VOUT_FS, 0x01); /* INTFB 01b: 1A4h = 2.50V */
    step(&g);
    CHECK_EQ(g.cmd.c[0].vset_mv, 2501); /* lower: at once */
    wr(&g.m[0], TPS55285_REG_VOUT_FS, 0x03);
    wr(&g.m[0], TPS55285_REG_REF_LSB, 0x80);
    wr(&g.m[0], TPS55285_REG_REF_MSB, 0x07); /* 780h at 0.0564: 15.0V */
    step(&g);
    CHECK_EQ(g.out.final_mv[0], 15000);
    CHECK_EQ(g.cmd.c[0].vset_mv, 2501);
    g.dac.vlim_mv[0] = rpbb_vlim_mv(15000) - 1;
    step(&g);
    CHECK_EQ(g.cmd.c[0].vset_mv, 2501);
    g.dac.vlim_mv[0] = rpbb_vlim_mv(15000);
    g.dac.armed[0] = false;
    step(&g);
    CHECK_EQ(g.cmd.c[0].vset_mv, 2501);
    g.dac.armed[0] = true;
    step(&g);
    CHECK_EQ(g.cmd.c[0].vset_mv, 15000);
    CHECK(g.cmd.c[0].levels_armed);
    CHECK(g.cmd.c[0].vtrip_armed);
    CHECK_EQ(g.cmd.c[0].vtrip_mv, rpbb_vlim_mv(15000));
    /* running: the DAC's present target is core 1's */
    g.r.c[0].running = true;
    g.r.c[0].vtarget_mv = 7123;
    step(&g);
    CHECK_EQ(g.out.now_mv[0], 7123);
}

TEST_CASE(dac_count_latches_on_the_third_failure_in_a_row)
{
    rig_t g;
    rig_init(&g);
    /* off: no count */
    for (int i = 0; i < 5; ++i) {
        rpbb_sup_dac_result(&g.s, &g.r, 3u, &g.cmd);
    }
    CHECK_EQ(g.cmd.c[0].dac_fault_seq, 0u);
    g.r.c[0].want = true;
    g.r.c[1].want = true;
    /* a glitch and a good read-back: forgotten */
    rpbb_sup_dac_result(&g.s, &g.r, 1u, &g.cmd);
    rpbb_sup_dac_result(&g.s, &g.r, 1u, &g.cmd);
    rpbb_sup_dac_result(&g.s, &g.r, 0u, &g.cmd);
    rpbb_sup_dac_result(&g.s, &g.r, 1u, &g.cmd);
    rpbb_sup_dac_result(&g.s, &g.r, 1u, &g.cmd);
    CHECK_EQ(g.cmd.c[0].dac_fault_seq, 0u);
    rpbb_sup_dac_result(&g.s, &g.r, 1u, &g.cmd);
    CHECK_EQ(g.cmd.c[0].dac_fault_seq, 1u);
    CHECK_EQ(g.cmd.c[1].dac_fault_seq, 0u);
    /* both channels pairs: converter 2 counts on its own */
    rpbb_sup_dac_result(&g.s, &g.r, 2u, &g.cmd);
    rpbb_sup_dac_result(&g.s, &g.r, 2u, &g.cmd);
    rpbb_sup_dac_result(&g.s, &g.r, 2u, &g.cmd);
    CHECK_EQ(g.cmd.c[1].dac_fault_seq, 1u);
    /* the request survives the next step */
    step(&g);
    CHECK_EQ(g.cmd.c[0].dac_fault_seq, 1u);
    CHECK_EQ(g.cmd.c[1].dac_fault_seq, 1u);
}

TEST_CASE(cdc_waits_for_a_vlim_covering_its_rise)
{
    rig_t g;
    rig_init(&g);
    g.dac.vlim_mv[0] = rpbb_vlim_mv(5002);
    step(&g);
    CHECK_FEQ(g.cmd.c[0].sp.cdc_v_per_a, 0.0f);
    /* CDC 111b on: 5.002V + 0.14V/A x 6.35A = 5.891V needs its VLIM */
    wr(&g.m[0], TPS55285_REG_CDC, 0xF0 | TPS55285_CDC_OPTION | 7u);
    step(&g);
    CHECK_FEQ(g.cmd.c[0].sp.cdc_v_per_a, 0.0f);
    CHECK_EQ(g.out.final_mv[0], 5891);
    g.dac.vlim_mv[0] = rpbb_vlim_mv(5891);
    step(&g);
    CHECK_NEAR(g.cmd.c[0].sp.cdc_v_per_a, 0.14f, 1e-6f);
    CHECK_EQ(g.out.now_mv[0], 5891);
    /* off again: at once */
    wr(&g.m[0], TPS55285_REG_CDC, 0xF0);
    step(&g);
    CHECK_FEQ(g.cmd.c[0].sp.cdc_v_per_a, 0.0f);
}

TEST_CASE(start_waits_for_the_target_written_with_it)
{
    rig_t g;
    rig_init(&g);
    g.dac.vlim_mv[0] = rpbb_vlim_mv(5002);
    step(&g);
    /* 15V and OE in one go: no start request until the target is gated */
    wr(&g.m[0], TPS55285_REG_REF_LSB, 0x80);
    wr(&g.m[0], TPS55285_REG_REF_MSB, 0x07);
    wr(&g.m[0], TPS55285_REG_MODE, TPS55285_RESET_MODE | TPS55285_MODE_OE);
    step(&g);
    step(&g);
    CHECK(g.cmd.c[0].run);
    CHECK_EQ(g.cmd.c[0].start_seq, 0u);
    g.dac.vlim_mv[0] = rpbb_vlim_mv(15000);
    step(&g);
    CHECK_EQ(g.cmd.c[0].vset_mv, 15000);
    CHECK_EQ(g.cmd.c[0].start_seq, 1u);
    step(&g);
    CHECK_EQ(g.cmd.c[0].start_seq, 1u);
    /* OE 0 before the target was gated: the pending start is dropped */
    wr(&g.m[1], TPS55285_REG_REF_LSB, 0x80);
    wr(&g.m[1], TPS55285_REG_REF_MSB, 0x07);
    g.dac.vlim_mv[1] = rpbb_vlim_mv(5002);
    wr(&g.m[1], TPS55285_REG_MODE, TPS55285_RESET_MODE | TPS55285_MODE_OE);
    step(&g);
    wr(&g.m[1], TPS55285_REG_MODE, TPS55285_RESET_MODE);
    step(&g);
    g.dac.vlim_mv[1] = rpbb_vlim_mv(15000);
    step(&g);
    CHECK_EQ(g.cmd.c[1].start_seq, 0u);
}

TEST_CASE(oe_off_and_on_between_steps_is_a_stop_and_a_start)
{
    rig_t g;
    rig_init(&g);
    wr(&g.m[0], TPS55285_REG_MODE, TPS55285_RESET_MODE | TPS55285_MODE_OE);
    step(&g);
    CHECK_EQ(g.cmd.c[0].start_seq, 1u);
    CHECK_EQ(g.cmd.c[0].stop_seq, 0u);
    wr(&g.m[0], TPS55285_REG_MODE, TPS55285_RESET_MODE);
    wr(&g.m[0], TPS55285_REG_MODE, TPS55285_RESET_MODE | TPS55285_MODE_OE);
    step(&g);
    CHECK(g.cmd.c[0].run);
    CHECK_EQ(g.cmd.c[0].stop_seq, 1u);
    CHECK_EQ(g.cmd.c[0].start_seq, 2u);
    /* a FPWM change with OE kept is neither */
    wr(&g.m[0], TPS55285_REG_MODE,
       TPS55285_RESET_MODE | TPS55285_MODE_OE | TPS55285_MODE_FPWM);
    step(&g);
    CHECK_EQ(g.cmd.c[0].stop_seq, 1u);
    CHECK_EQ(g.cmd.c[0].start_seq, 2u);
}

TEST_CASE(discharge_ramps_vlim_then_dischk_and_start_waits_for_vlim)
{
    rig_t g;
    rig_init(&g);
    g.r.c[0].vpre_mv = 12000;
    wr(&g.m[0], TPS55285_REG_MODE, TPS55285_RESET_MODE | TPS55285_MODE_DISCHG);
    step(&g); /* the map takes DISCHG */
    CHECK_EQ(g.out.vlim_mv[0], -1);
    g.r.ticks = 1;
    step(&g);
    CHECK_EQ(g.out.vlim_mv[0], 12000);
    CHECK(!g.cmd.c[0].dischg);
    CHECK_EQ(g.out.vlim_mv[1], -1);
    /* one 0.1V step per report, at least 1ms apart */
    g.r.ticks += 101u;
    step(&g);
    CHECK_EQ(g.out.vlim_mv[0], 11900);
    g.r.ticks += 50u;
    step(&g);
    CHECK_EQ(g.out.vlim_mv[0], 11900);
    g.r.ticks += 101u;
    step(&g);
    CHECK_EQ(g.out.vlim_mv[0], 11800);
    /* the output at 1.0V: DISCHk */
    g.r.c[0].vpre_mv = 1000;
    g.r.ticks += 100u;
    step(&g);
    CHECK(g.cmd.c[0].dischg);
    CHECK_EQ(g.out.vlim_mv[0], 0);
    /* OE 1: the ramp ends; the start waits for VLIM to cover 5.0V */
    g.dac.vlim_mv[0] = 0;
    wr(&g.m[0], TPS55285_REG_MODE,
       TPS55285_RESET_MODE | TPS55285_MODE_DISCHG | TPS55285_MODE_OE);
    step(&g);
    g.r.ticks += 100u;
    step(&g);
    /* the host's OE ends the discharge before core 1 accepts the start */
    CHECK(!g.r.c[0].want);
    CHECK_EQ(g.out.vlim_mv[0], -1);
    CHECK(!g.cmd.c[0].dischg);
    CHECK_EQ(g.cmd.c[0].start_seq, 0u);
    g.dac.vlim_mv[0] = rpbb_vlim_mv(5002);
    step(&g);
    CHECK_EQ(g.cmd.c[0].start_seq, 1u);
}

TEST_CASE(braking_pull_down_disarms_the_voltage_trip_until_vlim_covers)
{
    rig_t g;
    rig_init(&g);
    /* 5.0V target, running, a braking stop at 12V */
    wr(&g.m[0], TPS55285_REG_VOUT_FS, 0x03);
    wr(&g.m[0], TPS55285_REG_REF_LSB, 0x8A);
    wr(&g.m[0], TPS55285_REG_REF_MSB, 0x02); /* 28Ah at 0.0564: 5.0V */
    g.dac.vlim_mv[0] = rpbb_vlim_mv(15000);
    wr(&g.m[0], TPS55285_REG_MODE, TPS55285_RESET_MODE | TPS55285_MODE_OE);
    step(&g);
    CHECK_EQ(g.s.c[0].start_seq, 1u);
    g.r.c[0].want = true;
    g.r.c[0].running = true;
    g.r.c[0].vpre_mv = 12000;
    g.r.c[0].ovp_stop = true;
    g.r.ticks += 1u; /* a new report */
    step(&g);
    /* the first step of the ramp already disarms TRIP_V, not TRIP_I */
    CHECK(g.out.vlim_mv[0] >= 0);
    CHECK(!g.cmd.c[0].vtrip_armed);
    CHECK(g.cmd.c[0].levels_armed);
    CHECK(g.cmd.c[0].dis_owns_clamp);
    /* no start while disarmed: an OE 0, 1 waits */
    wr(&g.m[0], TPS55285_REG_MODE, TPS55285_RESET_MODE);
    wr(&g.m[0], TPS55285_REG_MODE, TPS55285_RESET_MODE | TPS55285_MODE_OE);
    step(&g);
    CHECK_EQ(g.s.c[0].start_seq, 1u);
    /* the ramp read back low */
    g.dac.vlim_mv[0] = 4000;
    g.r.ticks += 101u;
    step(&g);
    CHECK(!g.cmd.c[0].vtrip_armed);
    /* the stop ends: still disarmed until VLIM covers again */
    g.r.c[0].ovp_stop = false;
    g.r.c[0].vpre_mv = 5600;
    g.r.ticks += 101u;
    step(&g);
    CHECK_EQ(g.out.vlim_mv[0], -1);
    CHECK(!g.cmd.c[0].vtrip_armed);
    CHECK(g.cmd.c[0].dis_owns_clamp);
    CHECK_EQ(g.s.c[0].start_seq, 1u);
    g.dac.vlim_mv[0] = rpbb_vlim_mv(15000);
    step(&g);
    CHECK(g.cmd.c[0].vtrip_armed);
    CHECK(!g.cmd.c[0].dis_owns_clamp);
    CHECK_EQ(g.s.c[0].start_seq, 2u);
}

int main(void)
{
    RUN(en_low_resets_registers_and_leaves_the_bus);
    RUN(start_requests_refusal_and_latch_clear_oe);
    RUN(status_bits_once_present_bits_always_and_int);
    RUN(target_waits_for_a_covering_vlim_and_falls_at_once);
    RUN(dac_count_latches_on_the_third_failure_in_a_row);
    RUN(cdc_waits_for_a_vlim_covering_its_rise);
    RUN(start_waits_for_the_target_written_with_it);
    RUN(oe_off_and_on_between_steps_is_a_stop_and_a_start);
    RUN(discharge_ramps_vlim_then_dischk_and_start_waits_for_vlim);
    RUN(braking_pull_down_disarms_the_voltage_trip_until_vlim_covers);
    return test_summary("rpbb_sup");
}
