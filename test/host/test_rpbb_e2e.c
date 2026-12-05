/**
 * @file test_rpbb_e2e.c
 * @brief Both rpbb converters end to end on the host: a host's I2C bytes
 *        through the TPS55285 adapters and register models, core 0's
 *        supervision (rpbb_sup.c), core 1's control tick (rpbb_ctl.c) and
 *        two plant simulators (rpbb_plant.c).
 *
 * The board rig samples both plants as the RP2354B ADC reads them,
 * scales the codes as the firmware does (rpbb_scale.c), runs one control
 * tick, and applies its compare words in the following tick with the
 * legs off where the tick holds them off.  Core 1's report is copied
 * every 64 ticks (0.64ms), as the firmware publishes it; core 0's step
 * and a limit DAC that reads back at once run every 100 ticks (about
 * 1ms).  VIN 12V, each output 10ohm.
 *
 * Under test, in one run: soft start of converter 1 to 5.0V and of
 * converter 2 to 12.0V; a VOUT change of converter 1 to 9.0V that waits
 * for a VLIM level covering it; host OE = 0 and 1 on converter 2 with
 * the output kept connected; EN low on converter 1 resetting its
 * registers while converter 2 runs on; a stage overtemperature latching
 * both converters, STATUS.TSD and INT of converter 2, a refused release
 * while hot and the restart of both after; three failed DAC read-backs
 * latching, one glitch retried.  A second run without load: a start with
 * the output at 12V and a new target of 5V is taken at once; FPWM 1
 * pulls the output down through the converter, FPWM 0 through a braking
 * stop and the clamp (modelled at 1.0049 x VLIM + 0.75V, up to 8.8A,
 * CLAMPk above 0.08A) to below 112.7% of the target, where it runs
 * again; OE stays 1, no fault, no abort.  TRIP_Vk is modelled as VOUT_PRE
 * above the VLIM level.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "rpbb_ctl.h"
#include "rpbb_limits.h"
#include "rpbb_plant.h"
#include "rpbb_scale.h"
#include "rpbb_sup.h"
#include "tps55285.h"
#include "tps55285_i2c.h"
#include "tps55285_target.h"

/** @brief Ticks between two report copies. */
#define REPORT_EVERY 64u
/** @brief Ticks between two core 0 steps. */
#define SUP_EVERY 100u
/** @brief One tick, us (9.973us, the clock counts whole microseconds). */
#define TICK_S ((double)RPBB_TICK_CLKS / RPBB_CLK_SYS_HZ)

/** @brief The board on the host. */
typedef struct {
    tps55285_target_t m[2];
    tps55285_target_t *mp[2];
    tps55285_i2c_t a[2];
    rpbb_sup_t sup;
    rpbb_sup_out_t sout;
    rpbb_ctl_t ctl;
    rpbb_ctl_out_t out;
    rpbb_cmds_t cmd;
    rpbb_report_t r;
    rpbb_plant_t p[2];
    rpbb_vlim_track_t vt[2];
    rpbb_sup_dac_t dac;
    bool dac_fail[2];
    rpbb_scale_cfg_t scfg;
    rpbb_sample_t s;
    uint16_t ntc[2];
    uint32_t pending[2][RPBB_PERIODS_PER_TICK];
    bool pending_legs[2];
    bool en[2];
    double t_us;
    uint32_t ticks;
    uint32_t uncovered; /* ticks with a target above the VLIM read back */
    int32_t vlim_mv[2];  /* VLIM level the DAC holds, mV of VOUT_PRE */
    double clamp_j[2];   /* energy the clamp took, J */
    double clamp_max_a[2]; /* highest clamp current of a tick, A */
} board_t;

/** @brief NTC code of a temperature: the first code at or below it. */
static uint16_t ntc_code(int32_t dc)
{
    for (uint16_t c = 1; c < 4095u; ++c) {
        if (rpbb_ntc_dc(c) <= dc) {
            return c;
        }
    }
    return 4095u;
}

static void board_init(board_t *b, float r_load)
{
    memset(b, 0, sizeof *b);
    for (unsigned k = 0; k < 2u; ++k) {
        tps55285_target_init(&b->m[k], false, TPS55285_START_POWER_ON);
        b->mp[k] = &b->m[k];
        tps55285_i2c_init(&b->a[k], &b->m[k]);
        rpbb_plant_init(&b->p[k], 12.0f, r_load);
        rpbb_vlim_track_init(&b->vt[k]);
        b->ntc[k] = ntc_code(250);
        b->en[k] = true;
    }
    rpbb_sup_init(&b->sup);
    b->sout.vlim_mv[0] = -1;
    b->sout.vlim_mv[1] = -1;
    rpbb_ctl_init(&b->ctl, RPBB_RESET_POWER_ON);
    rpbb_scale_default_cfg(&b->scfg);
}

/** @brief The limit DAC: VLIM follows, read back at once unless failing. */
static void dac_poll(board_t *b)
{
    uint8_t failed = 0;
    for (unsigned k = 0; k < 2u; ++k) {
        int32_t v = b->sout.vlim_mv[k];
        if (v >= 0) {
            rpbb_vlim_track_init(&b->vt[k]);
        } else {
            v = rpbb_vlim_track(&b->vt[k], b->sout.final_mv[k],
                                b->sout.now_mv[k], b->s.fast.vpre_mv[k]);
        }
        b->vlim_mv[k] = v;
        if (b->dac_fail[k]) {
            b->dac.armed[k] = false;
            failed = (uint8_t)(failed | (1u << k));
        } else {
            b->dac.armed[k] = true;
            b->dac.vlim_mv[k] = v;
        }
    }
    rpbb_sup_dac_result(&b->sup, &b->r, failed, &b->cmd);
}

/**
 * @brief The output over-voltage clamp of output @p k for one tick: it
 *        holds VOUT at 1.0049 x the VLIM level + 0.75V with up to 8.8A,
 *        taken from the whole output capacitance (376uF, lumped);
 *        CLAMPk is high above 0.08A.
 * @param b board
 * @param k 0 or 1
 * @param dt_s tick, s
 */
static void clamp_tick(board_t *b, unsigned k, double dt_s)
{
    const double c_f = 376e-6;
    rpbb_plant_t *p = &b->p[k];
    const double hold = (double)b->vlim_mv[k] / 1000.0 * 1.0049 + 0.75;
    double q = 0.0;
    if (b->vlim_mv[k] > 0 && p->vout > hold) {
        q = c_f * (p->vout - hold);
    }
    if (q > 8.8 * dt_s) {
        q = 8.8 * dt_s;
    }
    const double dv = q / c_f;
    b->clamp_j[k] += q * p->vout;
    if (q / dt_s > b->clamp_max_a[k]) {
        b->clamp_max_a[k] = q / dt_s;
    }
    p->vout -= dv;
    p->vdamp -= dv;
    p->vpre -= dv;
    p->vbulk -= dv;
    b->s.clamp[k] = q / dt_s > 0.08;
}

/** @brief One control tick of the board. */
static void board_tick(board_t *b)
{
    rpbb_adc_codes_t codes;
    memset(&codes, 0, sizeof codes);
    uint16_t vin = 0, vpre = 0, il = 0;
    for (unsigned k = 0; k < 2u; ++k) {
        rpbb_plant_codes(&b->p[k], &vin, &vpre, &il);
        codes.code[k == 0u ? RPBB_AIN_VOUT1 : RPBB_AIN_VOUT2] = vpre;
        codes.code[k == 0u ? RPBB_AIN_ISNS1 : RPBB_AIN_ISNS2] = il;
        codes.code[k == 0u ? RPBB_AIN_NTC1 : RPBB_AIN_NTC2] = b->ntc[k];
        b->s.prec.vout_mv[k] = (int32_t)lround(b->p[k].vout * 1000.0);
        b->s.en[k] = b->en[k];
    }
    codes.code[RPBB_AIN_VIN] = vin;
    codes.fresh = (uint8_t)((1u << RPBB_AIN_COUNT) - 1u);
    rpbb_scale_fast(&b->scfg, &codes, &b->s.fast);
    b->s.prec_valid = true;
    if (b->ticks % 26u == 0u) {
        ++b->s.prec_frames; /* a frame every 259us: 3.906kSPS */
    }
    b->s.adc_ok = true;

    /* TRIP_Vk: the comparator of VOUT_PRE against the VLIM level */
    uint32_t trips = 0;
    for (unsigned k = 0; k < 2u; ++k) {
        const bool tv = b->vlim_mv[k] > 0 &&
                        b->p[k].vpre * 1000.0f > (float)b->vlim_mv[k];
        if (tv && !b->s.trip_v[k]) {
            trips |= 2u << (2u * k);
        }
        b->s.trip_v[k] = tv;
    }
    rpbb_ctl_step(&b->ctl, &b->cmd, &b->s, trips, true, (uint32_t)b->t_us,
                  &b->out);
    for (unsigned k = 0; k < 2u; ++k) {
        for (unsigned i = 0; i < RPBB_PERIODS_PER_TICK; ++i) {
            if (b->pending_legs[k]) {
                rpbb_plant_period(&b->p[k], b->pending[k][i]);
            } else {
                rpbb_plant_idle(&b->p[k]);
            }
        }
        clamp_tick(b, k, TICK_S);
        memcpy(b->pending[k], b->out.words[k], sizeof b->pending[k]);
        b->pending_legs[k] = b->out.legs[k];
        if (b->dac.armed[k] &&
            rpbb_vlim_mv(b->cmd.c[k].vset_mv) > b->dac.vlim_mv[k]) {
            ++b->uncovered;
        }
    }
    b->t_us += TICK_S * 1e6;
    ++b->ticks;
    if (b->ticks % REPORT_EVERY == 0u) {
        rpbb_ctl_report(&b->ctl, b->cmd.status_ack, &b->r);
    }
    if (b->ticks % SUP_EVERY == 0u) {
        rpbb_sup_step(&b->sup, b->mp, &b->r, &b->dac, &b->cmd, &b->sout);
        dac_poll(b);
    }
}

/** @brief Run the board for @p ms milliseconds. */
static void run_ms(board_t *b, double ms)
{
    const long n = lround(ms * 1e-3 / TICK_S);
    for (long i = 0; i < n; ++i) {
        board_tick(b);
    }
}

/** @brief A host write: register address, then bytes, then STOP. */
static void i2c_write(board_t *b, unsigned k, uint8_t reg, const uint8_t *v,
                      unsigned n)
{
    tps55285_i2c_rx(&b->a[k], reg, true);
    for (unsigned i = 0; i < n; ++i) {
        tps55285_i2c_rx(&b->a[k], v[i], false);
    }
    tps55285_i2c_bus_stop(b->a, 2, NULL, NULL);
}

/** @brief A host write of one register. */
static void i2c_write1(board_t *b, unsigned k, uint8_t reg, uint8_t v)
{
    i2c_write(b, k, reg, &v, 1);
}

/** @brief A host read: address write, repeated START, one byte, STOP. */
static uint8_t i2c_read(board_t *b, unsigned k, uint8_t reg)
{
    tps55285_i2c_rx(&b->a[k], reg, true);
    tps55285_i2c_restart(&b->a[k]);
    const uint8_t v = tps55285_i2c_tx(&b->a[k]);
    tps55285_i2c_bus_stop(b->a, 2, NULL, NULL);
    return v;
}

/** @brief Write VREF for @p mv at INTFB 11b (ratio 0.0564), both bytes. */
static void set_vout(board_t *b, unsigned k, uint32_t mv)
{
    const uint16_t code = tps55285_vout_code(mv * 1000u, 3);
    const uint8_t ref[2] = { (uint8_t)(code & 0xFFu), (uint8_t)(code >> 8) };
    i2c_write(b, k, TPS55285_REG_REF_LSB, ref, 2);
}

/** @brief MODE with OE as given, everything else at reset. */
static void set_oe(board_t *b, unsigned k, bool oe)
{
    i2c_write1(b, k, TPS55285_REG_MODE,
               (uint8_t)(TPS55285_RESET_MODE | (oe ? TPS55285_MODE_OE : 0u)));
}

/** @brief Output voltage after the filter, V. */
static double vout(const board_t *b, unsigned k)
{
    return b->p[k].vout;
}

/** @brief Print and check a voltage within @p tol of @p want. */
static void check_v(const char *what, double v, double want, double tol)
{
    if (fabs(v - want) > tol) {
        printf("      %s: %.3fV, want %.3fV +-%.3fV\n", what, v, want, tol);
    }
    CHECK_NEAR(v, want, tol);
}

TEST_CASE(two_converters_through_start_change_stop_en_and_faults)
{
    static board_t b; /* two plants and the models: keep off the stack */
    board_init(&b, 10.0f);
    run_ms(&b, 2.0);
    CHECK(b.sout.listen[0] && b.sout.listen[1]);
    CHECK_EQ(i2c_read(&b, 0, TPS55285_REG_REF_MSB), TPS55285_RESET_REF_MSB);

    /* converter 1 at its 5.0V reset target, converter 2 at 12.0V */
    set_vout(&b, 1, 12000);
    set_oe(&b, 0, true);
    set_oe(&b, 1, true);
    /* converter 2's start waits for the 12V VLIM: about two core 0 steps */
    run_ms(&b, 3.5);
    CHECK(b.r.c[0].dcon && b.r.c[1].dcon);
    CHECK(!b.r.c[0].legs && !b.r.c[1].legs); /* the 18ms wait */
    double peak2 = 0.0;
    for (int i = 0; i < 40; ++i) {
        run_ms(&b, 1.0);
        peak2 = fmax(peak2, vout(&b, 1));
    }
    CHECK(b.r.c[0].running && b.r.c[1].running);
    check_v("converter 1 at 5V", vout(&b, 0), 5.0, 0.05);
    check_v("converter 2 at 12V", vout(&b, 1), 12.0, 0.12);
    CHECK(peak2 < 12.0 * 1.05);
    CHECK_EQ(i2c_read(&b, 0, TPS55285_REG_MODE) & TPS55285_MODE_OE,
             TPS55285_MODE_OE);
    /* 5V from 12V is buck (01b), 12V from 12V buck-boost (10b) */
    CHECK_EQ(i2c_read(&b, 0, TPS55285_REG_STATUS) & 0x03u, 0x01u);
    CHECK_EQ(i2c_read(&b, 1, TPS55285_REG_STATUS) & 0x03u, 0x02u);

    /* converter 1 to 9.0V: the target waits for its VLIM level */
    set_vout(&b, 0, 9000);
    run_ms(&b, 15.0);
    check_v("converter 1 at 9V", vout(&b, 0), 9.0, 0.09);
    check_v("converter 2 runs on", vout(&b, 1), 12.0, 0.12);
    CHECK_EQ(b.uncovered, 0u);

    /* host OE = 0 on converter 2: legs off, output kept connected */
    set_oe(&b, 1, false);
    run_ms(&b, 5.0);
    CHECK(!b.r.c[1].legs && !b.r.c[1].running);
    CHECK(b.r.c[1].dcon);
    CHECK(vout(&b, 1) < 11.0);
    set_oe(&b, 1, true);
    run_ms(&b, 2.0);
    CHECK(b.r.c[1].running); /* no new 18ms wait */
    run_ms(&b, 10.0);
    check_v("converter 2 restarted", vout(&b, 1), 12.0, 0.12);

    /* EN low on converter 1: stop, off the bus, registers reset */
    b.en[0] = false;
    run_ms(&b, 0.05);
    CHECK(!b.out.legs[0] && !b.out.dcon[0]);
    run_ms(&b, 2.0);
    CHECK(!b.sout.listen[0]);
    CHECK_EQ(i2c_read(&b, 0, TPS55285_REG_MODE), 0xFFu); /* no answer */
    b.en[0] = true;
    run_ms(&b, 2.0);
    CHECK(b.sout.listen[0]);
    CHECK_EQ(i2c_read(&b, 0, TPS55285_REG_MODE), TPS55285_RESET_MODE);
    CHECK_EQ(i2c_read(&b, 0, TPS55285_REG_REF_LSB), TPS55285_RESET_REF_LSB);
    CHECK(!b.r.c[0].dcon && !b.r.c[0].running);
    check_v("converter 2 unaffected", vout(&b, 1), 12.0, 0.12);

    /* converter 1 back on at 5.0V */
    set_oe(&b, 0, true);
    run_ms(&b, 30.0);
    check_v("converter 1 back at 5V", vout(&b, 0), 5.0, 0.05);

    /* stage 2 at 115C: both latch, TSD and INT on converter 2 */
    b.ntc[1] = ntc_code(1150);
    run_ms(&b, 2.0);
    CHECK(b.r.latched);
    CHECK_EQ(b.r.cause, RPBB_FAULT_OTP);
    CHECK_EQ(b.r.cause_conv, 1);
    CHECK(!b.r.c[0].running && !b.r.c[1].running);
    CHECK(!b.r.c[0].dcon && !b.r.c[1].dcon);
    CHECK_EQ(i2c_read(&b, 0, TPS55285_REG_MODE) & TPS55285_MODE_OE, 0);
    CHECK_EQ(i2c_read(&b, 1, TPS55285_REG_MODE) & TPS55285_MODE_OE, 0);
    CHECK(b.sout.nint[1]);
    CHECK_EQ(i2c_read(&b, 1, TPS55285_REG_STATUS) & TPS55285_STATUS_TSD,
             TPS55285_STATUS_TSD);
    /* a release while still hot is refused: OE reads 0 again */
    set_oe(&b, 0, true);
    run_ms(&b, 3.0);
    CHECK(b.r.latched);
    CHECK_EQ(i2c_read(&b, 0, TPS55285_REG_MODE) & TPS55285_MODE_OE, 0);
    /* cooled to 25C: both restart */
    b.ntc[1] = ntc_code(250);
    run_ms(&b, 2.0);
    (void)i2c_read(&b, 1, TPS55285_REG_STATUS);
    run_ms(&b, 2.0);
    CHECK_EQ(i2c_read(&b, 1, TPS55285_REG_STATUS) & 0xF0u, 0);
    CHECK(!b.sout.nint[1]);
    set_oe(&b, 0, true);
    set_oe(&b, 1, true);
    run_ms(&b, 40.0);
    CHECK(!b.r.latched);
    check_v("converter 1 after the latch", vout(&b, 0), 5.0, 0.05);
    check_v("converter 2 after the latch", vout(&b, 1), 12.0, 0.12);

    /* one failed DAC read-back is retried; three in a row latch */
    b.dac_fail[0] = true;
    run_ms(&b, 1.0);
    b.dac_fail[0] = false;
    run_ms(&b, 3.0);
    CHECK(!b.r.latched);
    b.dac_fail[0] = true;
    run_ms(&b, 4.0);
    b.dac_fail[0] = false;
    run_ms(&b, 1.0);
    CHECK(b.r.latched);
    CHECK_EQ(b.r.cause, RPBB_FAULT_DAC);
    CHECK_EQ(b.r.cause_conv, 0);
    CHECK_EQ(b.uncovered, 0u);
}

TEST_CASE(start_with_the_output_above_the_new_target_pulls_it_down)
{
    static board_t b;
    board_init(&b, 0.0f); /* no load: only the converter or the clamp */
    run_ms(&b, 2.0);
    /* both outputs to 12V, then stopped with the outputs connected */
    set_vout(&b, 0, 12000);
    set_vout(&b, 1, 12000);
    i2c_write1(&b, 0, TPS55285_REG_MODE,
               TPS55285_RESET_MODE | TPS55285_MODE_OE | TPS55285_MODE_FPWM);
    set_oe(&b, 1, true);
    run_ms(&b, 40.0);
    check_v("converter 1 at 12V", vout(&b, 0), 12.0, 0.12);
    check_v("converter 2 at 12V", vout(&b, 1), 12.0, 0.25);
    i2c_write1(&b, 0, TPS55285_REG_MODE,
               TPS55285_RESET_MODE | TPS55285_MODE_FPWM);
    set_oe(&b, 1, false);
    run_ms(&b, 5.0);
    CHECK(vout(&b, 0) > 11.5 && vout(&b, 1) > 11.5);
    /* target 5V and OE together: the start is taken at once */
    set_vout(&b, 0, 5000);
    set_vout(&b, 1, 5000);
    i2c_write1(&b, 0, TPS55285_REG_MODE,
               TPS55285_RESET_MODE | TPS55285_MODE_OE | TPS55285_MODE_FPWM);
    set_oe(&b, 1, true);
    /* converter 1, FPWM 1: the boost leg returns the charge to VIN */
    run_ms(&b, 30.0);
    check_v("converter 1 pulled down to 5V", vout(&b, 0), 5.0, 0.05);
    CHECK_EQ(i2c_read(&b, 0, TPS55285_REG_MODE) & TPS55285_MODE_OE,
             TPS55285_MODE_OE);
    CHECK(b.clamp_j[0] < 1e-3);
    /* converter 2, FPWM 0: no reverse current, VIN takes nothing back;
     * a braking stop and the clamp's pull down take the output to 5V */
    run_ms(&b, 270.0);
    printf("      FPWM 0 pull down: VOUT %.3fV, clamp %.1fmJ, peak %.2fA\n",
           vout(&b, 1), b.clamp_j[1] * 1e3, b.clamp_max_a[1]);
    /* below the 112.7% resume level the converter runs again; with
     * FPWM 0 and no load nothing takes the last part, as on a TPS55285
     * in PFM */
    CHECK(vout(&b, 1) < 5.0 * 1.127);
    CHECK(vout(&b, 1) > 4.95);
    CHECK_EQ(i2c_read(&b, 1, TPS55285_REG_MODE) & TPS55285_MODE_OE,
             TPS55285_MODE_OE);
    CHECK(b.r.c[1].running);
    CHECK(!b.r.latched);
    CHECK(!b.r.c[1].dis_abort);
    CHECK(b.clamp_max_a[1] <= 8.8);
    /* the energy of 376uF from 12V to about 5.6V */
    CHECK(b.clamp_j[1] < 0.5 * 376e-6 * (12.0 * 12.0 - 5.0 * 5.0) * 1.2);
}

int main(void)
{
    RUN(two_converters_through_start_change_stop_en_and_faults);
    RUN(start_with_the_output_above_the_new_target_pulls_it_down);
    return test_summary("rpbb_e2e");
}
