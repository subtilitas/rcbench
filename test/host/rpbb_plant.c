/**
 * @file rpbb_plant.c
 * @brief Averaged plant of one rpbb converter with its output filter, and
 *        the closed-loop rig.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_plant.h"

#include <math.h>
#include <string.h>

/** @brief Integration steps per PWM period. */
#define SUBSTEPS 32
/** @brief One PWM period, s: 374 / 150MHz. */
#define PERIOD_S (374.0 / 150.0e6)

/* Part values of the rpbb schematic (rpbb_plant.h). */
#define L_H 4.7e-6
#define R_L 0.020
#define C_PRE 27.0e-6
#define C_BULK 100.0e-6
#define R_BULK 0.030
#define L_F 1.0e-6
#define R_F 0.0074
#define C_OUT 49.0e-6
#define C_DAMP 200.0e-6
#define R_DAMP 0.115
#define HALL_TAU 1.5e-6
#define V_DIODE 0.7

void rpbb_plant_init(rpbb_plant_t *p, float vin, float r_load)
{
    memset(p, 0, sizeof *p);
    p->vin = vin;
    p->r_load = r_load;
    p->trip_a = 16.0;
}

/**
 * @brief One integration step.
 * @param p  plant
 * @param db buck duty
 * @param k  1 - DB
 * @param on stages switching; off: IL decays through the body diodes
 * @param dt step, s
 */
static void step(rpbb_plant_t *p, double db, double k, bool on, double dt)
{
    if (on && p->il_hall > p->trip_a) {
        on = false; /* comparator trip: both legs off while it is high */
        p->tripped = true;
    }
    if (on) {
        p->il += (db * p->vin - k * p->vpre - R_L * p->il) / L_H * dt;
    } else if (p->il > 0.0) {
        /* both stages off: IL flows through two body diodes into VOUT_PRE */
        p->il += (-2.0 * V_DIODE - p->vpre) / L_H * dt;
        if (p->il < 0.0) {
            p->il = 0.0;
        }
        k = 1.0;
    } else if (p->il < 0.0) {
        /* reverse IL with both stages off: from GND through the boost
         * low-side diode, out through the buck high-side diode into VIN */
        p->il += (p->vin + 2.0 * V_DIODE) / L_H * dt;
        if (p->il > 0.0) {
            p->il = 0.0;
        }
        k = 0.0;
    } else {
        p->il = 0.0;
        k = 0.0;
    }
    const double i_bulk = (p->vpre - p->vbulk) / R_BULK;
    const double i_damp = (p->vout - p->vdamp) / R_DAMP;
    double iload = p->vout > 0.0 ? p->i_load : 0.0;
    if (p->r_load > 0.0f) {
        iload += p->vout / p->r_load;
    }
    p->i_f += (p->vpre - p->vout - R_F * p->i_f) / L_F * dt;
    p->vpre += (k * p->il - p->i_f - i_bulk) / C_PRE * dt;
    if (p->vpre < -2.0 * V_DIODE) {
        /* the boost leg's two body diodes conduct from GND */
        p->vpre = -2.0 * V_DIODE;
    }
    p->vbulk += i_bulk / C_BULK * dt;
    p->vout += (p->i_f - i_damp - iload) / C_OUT * dt;
    p->vdamp += i_damp / C_DAMP * dt;
    p->il_hall += (p->il - p->il_hall) * dt / HALL_TAU;
}

void rpbb_plant_period(rpbb_plant_t *p, uint32_t word)
{
    const double db = (double)(word & 0xFFFFu) / RPBB_PWM_COUNTS;
    const double k = (double)(word >> 16) / RPBB_PWM_COUNTS; /* 1 - DB */
    for (int i = 0; i < SUBSTEPS; ++i) {
        step(p, db, k, true, PERIOD_S / SUBSTEPS);
    }
    p->t += PERIOD_S;
}

void rpbb_plant_idle(rpbb_plant_t *p)
{
    for (int i = 0; i < SUBSTEPS; ++i) {
        step(p, 0.0, 0.0, false, PERIOD_S / SUBSTEPS);
    }
    p->t += PERIOD_S;
}

/**
 * @brief A 12-bit reading of the ADC input @p volts (0 to 3.000V).
 * @param volts ADC input, V
 * @return the code's voltage, V
 */
static float adc_volts(double volts)
{
    const double lsb = 3.0 / 4096.0;
    double code = floor(volts / lsb);
    if (code < 0.0) {
        code = 0.0;
    }
    if (code > 4095.0) {
        code = 4095.0;
    }
    return (float)(code * lsb);
}

/**
 * @brief The 12-bit code of the ADC input @p volts (0 to 3.000V).
 * @param volts ADC input, V
 * @return the code
 */
static uint16_t adc_code(double volts)
{
    return (uint16_t)lround(adc_volts(volts) / (3.0 / 4096.0));
}

void rpbb_plant_codes(const rpbb_plant_t *p, uint16_t *vin, uint16_t *vpre,
                      uint16_t *il)
{
    *vin = adc_code(p->vin * 12.0 / 112.0);
    *vpre = adc_code(p->vpre * 18.0 / 118.0);
    *il = adc_code(1.65 + 0.044 * p->il_hall);
}

/** @brief VIN as read: 100k / 12k divider, 28.0V full scale. */
static float read_vin(const rpbb_plant_t *p)
{
    return adc_volts(p->vin * 12.0 / 112.0) * 112.0f / 12.0f;
}

/** @brief VOUT_PRE as read: 100k / 18k divider, 19.7V full scale. */
static float read_vpre(const rpbb_plant_t *p)
{
    return adc_volts(p->vpre * 18.0 / 118.0) * 118.0f / 18.0f;
}

/** @brief IL as read: Hall 1.65V + 44mV/A. */
static float read_il(const rpbb_plant_t *p)
{
    return (adc_volts(1.65 + 0.044 * p->il_hall) - 1.65f) / 0.044f;
}

void rpbb_rig_init(rpbb_rig_t *r, float vin, float r_load)
{
    memset(r, 0, sizeof *r);
    rpbb_plant_init(&r->p, vin, r_load);
    rpbb_conv_init(&r->c);
}

void rpbb_rig_start(rpbb_rig_t *r, float vset)
{
    r->c.sp.cfg.vset = vset;
    rpbb_conv_start(&r->c, read_vpre(&r->p));
}

void rpbb_rig_tick(rpbb_rig_t *r)
{
    uint32_t next[RPBB_PERIODS_PER_TICK] = { 0 };
    if (r->c.running) {
        rpbb_conv_meas_t m;
        m.vin = read_vin(&r->p);
        m.vpre = read_vpre(&r->p);
        m.il = read_il(&r->p);
        m.vout_post = (float)r->p.vout;
        m.post_valid = true;
        rpbb_conv_step(&r->c, &m, next);
    }
    const bool skip_now = r->pending_skip;
    for (unsigned i = 0; i < RPBB_PERIODS_PER_TICK; ++i) {
        if (r->c.running && !skip_now) {
            rpbb_plant_period(&r->p, r->pending[i]);
        } else {
            rpbb_plant_idle(&r->p);
        }
    }
    memcpy(r->pending, next, sizeof next);
    r->pending_skip = r->c.running && r->c.mod.skipping;
    r->ticks++;
}

void rpbb_rig_run(rpbb_rig_t *r, double seconds)
{
    const double tick_s = (double)RPBB_TICK_CLKS / RPBB_CLK_SYS_HZ;
    const long n = lround(seconds / tick_s);
    for (long i = 0; i < n; ++i) {
        rpbb_rig_tick(r);
    }
}
