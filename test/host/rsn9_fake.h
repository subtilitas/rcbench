/**
 * @file
 * @brief A model of the rsn9 board behind rsn9_hw_t, for test_rsn9_rail: the
 *         hardware gate (RAIL_EN AND heartbeat monostable AND CRIT_N), the
 *         TPS55285 converter (protocols/tps55285's target register model), the
 *         rail with its discharge pulse, the HUSB238 and three INA3221s with
 *         latched Critical alerts, and the display's heartbeat with the F8
 *         pause.
 *
 * Modelled, from the rsn9 integration notes 10.1, 12.4, 12.7 and study 02:
 * - the converter is enabled while the gate allows and VIN is 6.3V or
 *   more; enabled, it answers at 0x75, otherwise it NACKs; each disable
 *   resets its registers;
 * - with OE 1 the rail moves to the set point at 2.5V/ms; with OE 0 and
 *   DISCHG 1 it falls at 0.35V/ms (100mA into 287µF); the gate's
 *   blocking edge starts a 71ms discharge pulse, τ 6.5ms; otherwise the
 *   rail falls with τ 1.8s (0.81mA of divider and LED);
 * - the monostable holds the gate open 180ms after the last rising edge
 *   (inside 91ms-211ms); the firmware's own view, hb_running, holds
 *   150ms; the display gives a rising edge every 40ms;
 * - an INA3221 compares each channel with its Critical limit at every
 *   tick (13-bit signed), latches the flag, and a read of Mask/Enable
 *   clears it; CRIT_N is low while any flag is set.
 *
 * - each port switch (TPS22810) passes RAIL to its port 1.25ms after
 *   PORT_EN high at most (4V/ms); off, the port falls with τ port_tau_ms
 *   (1ms by default; a port with a large load capacitance falls slower);
 *   the INA3221 bus voltage of the port's channel reads the port.
 *
 * Faults a test sets: U403 output stuck high (from a time), Q402
 * gate-drain short, the discharge open or shorted, the monostable stuck
 * high, U403's CRIT_N input ignored, CRIT_N held low, a part absent, an
 * INA3221 that drops limit writes, a REF byte that changes after a write,
 * a rail pushed from outside, a source on a port's side (an ESC's BEC),
 * RAIL_EN held low by the firmware's
 * hardware layer (a flash write or a latched cut), which also refuses a
 * new enable, and a port switch missing or shorted.
 *
 * Each I2C transaction, RAIL_EN edge, PORT_EN change and heartbeat pause
 * goes into a trace, for the order of F11.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RSN9_FAKE_H
#define RSN9_FAKE_H

#include <math.h>
#include <string.h>

#include "rsn9_rail.h"
#include "tps55285_target.h"

/** Trace entry kinds. */
enum { EV_WR = 1, EV_RD, EV_RAIL_EN, EV_PORT, EV_PAUSE };

/** One trace entry. */
typedef struct {
    uint32_t t;
    uint8_t  kind, bus, addr, reg;
    uint16_t val; /**< written value, or the RAIL_EN/PORT_EN level */
    bool     ack;
} ev_t;

/** One modelled INA3221. */
typedef struct {
    bool     present;
    bool     drop_crit; /**< acknowledges limit writes and keeps none */
    uint16_t cfg, crit[3], me;
    int32_t  ma[3];     /**< channel current, mA */
    uint16_t flags;     /**< CF1..CF3 latched */
} fina_t;

#define FAKE_EVS 4096

typedef struct {
    rsn9_hw_t hw;
    uint32_t  now;
    uint16_t  vin;
    uint16_t  vin_late;       /**< VIN once vin_reads_left reads are done */
    unsigned  vin_reads_left; /**< 0 = vin always */
    double    rail;
    double    rail_force; /**< a source holding the rail up from outside */
    bool      rail_en, port[RSN9_PORTS], sw_fitted;
    /* heartbeat */
    bool      display_on;
    uint32_t  pause_until;
    bool      paused;
    uint32_t  last_edge;
    bool      edge_seen;
    uint32_t  tw, fw_window;
    unsigned  pauses;
    uint16_t  pause_ms;
    /* gate and discharge */
    bool      gate_prev;
    uint32_t  block_t;
    bool      pulse;
    /* faults */
    uint32_t  gate_stuck_from; /**< 0 = never; else from this time on */
    bool      q402_gd, dis_open, dis_short, mono_stuck, crit_ignored,
              crit_line_low, tps_dead, husb_present, ref_drift;
    bool      cut;  /**< the hardware layer holds RAIL_EN low (flash write, latched cut) */
    uint8_t   husb[2];
    fina_t    ina[3];
    tps55285_target_t tps;
    bool      tps_en;
    bool      en_req;   /**< EN_UVLO allows (before the VCC delay) */
    uint32_t  en_t;     /**< when EN_UVLO started to allow */
    uint32_t  vcc_ms;   /**< converter VCC start-up: no ACK this long after EN */
    uint16_t  vref_max; /**< highest VREF the converter took at any STOP */
    bool      sw_present[RSN9_PORTS]; /**< the port's switch is fitted */
    bool      sw_short[RSN9_PORTS];   /**< the port's switch conducts always */
    double    port_v[RSN9_PORTS];     /**< the port's switched side, mV */
    double    port_tau_ms;            /**< the port's fall with EN low */
    double    port_force[RSN9_PORTS]; /**< a source on the port's side (an
                                           ESC's BEC), mV; 0 none */
    bool      port_ever[RSN9_PORTS];  /**< the port's EN has been high */
    unsigned  refused;                /**< enables the hardware layer refused */
    int       drop_reg; /**< a converter register that keeps its value on a write; -1 none */
    ev_t      ev[FAKE_EVS];
    unsigned  nev;
} fake_t;

static inline void fake_log(fake_t *f, uint8_t kind, uint8_t bus, uint8_t addr,
                            uint8_t reg, uint16_t val, bool ack)
{
    if (f->nev < FAKE_EVS)
        f->ev[f->nev++] = (ev_t){f->now, kind, bus, addr, reg, val, ack};
}

static inline bool fake_hb_q(const fake_t *f)
{
    return f->mono_stuck
           || (f->edge_seen && (uint32_t)(f->now - f->last_edge) < f->tw);
}

static inline bool fake_crit_n(const fake_t *f)
{
    if (f->crit_line_low)
        return false;
    for (unsigned p = 0; p < 3u; ++p)
        if (f->ina[p].flags != 0u)
            return false;
    return true;
}

static inline bool fake_gate(const fake_t *f)
{
    if (f->gate_stuck_from != 0u && f->now >= f->gate_stuck_from)
        return true;
    return f->rail_en && !f->cut && fake_hb_q(f) && (fake_crit_n(f) || f->crit_ignored);
}

/** Converter enable: the gate's EN_UVLO and VIN over the UVLO on level. */
static inline void fake_update_en(fake_t *f)
{
    const bool gate = fake_gate(f);
    bool en = f->q402_gd ? !gate : gate;
    en = en && f->vin >= 6300u && !f->tps_dead;
    if (en && !f->en_req)
        f->en_t = f->now;
    f->en_req = en;
    en = en && (uint32_t)(f->now - f->en_t) >= f->vcc_ms;
    if (en != f->tps_en) {
        f->tps_en = en;
        tps55285_target_set_en(&f->tps, en);
    }
    if (f->gate_prev && !gate && !f->dis_open) {
        f->pulse = true;
        f->block_t = f->now;
    }
    f->gate_prev = gate;
}

static inline void fake_ina_tick(fake_t *f)
{
    for (unsigned p = 0; p < 3u; ++p) {
        fina_t *n = &f->ina[p];
        if (!n->present)
            continue;
        for (unsigned ch = 0; ch < 3u; ++ch) {
            const int32_t shunt = n->ma[ch] / 2; /* 40µV steps over 20mΩ */
            const int32_t lim = (int16_t)n->crit[ch] / 8;
            if (shunt > lim)
                n->flags |= (uint16_t)(0x0200u >> ch);
        }
    }
}

/** One millisecond of the board. */
static inline void fake_tick(fake_t *f)
{
    f->now++;
    if (f->paused && f->now >= f->pause_until)
        f->paused = false;
    /* Level change every 20ms: a rising edge every 40ms. */
    if (f->display_on && !f->paused && f->now % 40u == 0u) {
        f->last_edge = f->now;
        f->edge_seen = true;
    }
    fake_ina_tick(f);
    fake_update_en(f);
    tps55285_cfg_t c;
    tps55285_target_cfg(&f->tps, &c);
    if (f->pulse && f->now - f->block_t >= 71u)
        f->pulse = false;
    if (f->tps_en && c.oe) {
        const double target = (double)tps55285_vout_uv(c.vref, c.intfb) / 1000.0;
        const double d = target - f->rail;
        f->rail += d > 2500.0 ? 2500.0 : (d < -2500.0 ? -2500.0 : d);
    } else if (f->pulse || f->dis_short) {
        f->rail *= exp(-1.0 / 6.5);
    } else if (f->tps_en && c.dischg) {
        f->rail = f->rail > 350.0 ? f->rail - 350.0 : 0.0;
    } else {
        f->rail *= exp(-1.0 / 1800.0);
    }
    if (f->rail < f->rail_force)
        f->rail = f->rail_force;
    for (unsigned k = 0; k < RSN9_PORTS; ++k) {
        double *v = &f->port_v[k];
        if ((f->port[k] && f->sw_present[k]) || f->sw_short[k]) {
            const double d = f->rail - *v;
            *v += d > 4000.0 ? 4000.0 : d;
        } else {
            *v *= exp(-1.0 / f->port_tau_ms);
        }
        if (*v < f->port_force[k])
            *v = f->port_force[k];
        /* A closed switch joins the source to the rail. */
        if (f->port[k] && f->sw_present[k] && f->rail < f->port_force[k])
            f->rail = f->port_force[k];
        if (f->port[k])
            f->port_ever[k] = true;
    }
}

/* --------------------------------------------------------- rsn9_hw_t */

static inline int fake_i2c_wr(void *ctx, uint8_t bus, uint8_t addr,
                              const uint8_t *buf, size_t n)
{
    fake_t *f = ctx;
    if (bus == RSN9_BUS_I2C1 && addr == RSN9_ADDR_TPS) {
        const uint8_t keep = (f->drop_reg >= 0) ? f->tps.reg[f->drop_reg] : 0u;
        bool ack = tps55285_target_start(&f->tps, false);
        for (size_t i = 0; ack && i < n; ++i)
            ack = tps55285_target_write(&f->tps, buf[i]);
        tps55285_target_stop(&f->tps);
        if (f->drop_reg >= 0 && buf[0] == (uint8_t)f->drop_reg)
            f->tps.reg[f->drop_reg] = keep;
        if (f->tps.vref > f->vref_max)
            f->vref_max = f->tps.vref;
        if (ack && f->ref_drift && buf[0] == TPS55285_REG_REF_LSB)
            f->tps.reg[0] ^= 0x01u;
        fake_log(f, EV_WR, bus, addr, buf[0], n > 1 ? buf[1] : 0u, ack);
        return ack ? 0 : -1;
    }
    if (bus == RSN9_BUS_I2C0 && addr >= 0x40u && addr <= 0x42u && n == 3u) {
        fina_t *p = &f->ina[addr - 0x40u];
        const uint16_t v = (uint16_t)((buf[1] << 8) | buf[2]);
        fake_log(f, EV_WR, bus, addr, buf[0], v, p->present);
        if (!p->present)
            return -1;
        if (buf[0] == 0x00u)
            p->cfg = v;
        else if (buf[0] == 0x0Fu)
            p->me = (uint16_t)(v & 0xFC00u);
        else if ((buf[0] == 0x07u || buf[0] == 0x09u || buf[0] == 0x0Bu) && !p->drop_crit)
            p->crit[(buf[0] - 0x07u) / 2u] = (uint16_t)(v & 0xFFF8u);
        return 0;
    }
    fake_log(f, EV_WR, bus, addr, n ? buf[0] : 0u, 0u, false);
    return -1;
}

static inline int fake_i2c_rd(void *ctx, uint8_t bus, uint8_t addr, uint8_t reg,
                              uint8_t *buf, size_t n)
{
    fake_t *f = ctx;
    if (bus == RSN9_BUS_I2C1 && addr == RSN9_ADDR_TPS) {
        bool ack = tps55285_target_start(&f->tps, false)
                   && tps55285_target_write(&f->tps, reg)
                   && tps55285_target_start(&f->tps, true);
        for (size_t i = 0; ack && i < n; ++i)
            buf[i] = tps55285_target_read(&f->tps);
        tps55285_target_stop(&f->tps);
        fake_log(f, EV_RD, bus, addr, reg, 0u, ack);
        return ack ? 0 : -1;
    }
    if (bus == RSN9_BUS_I2C0 && addr == RSN9_ADDR_PD) {
        fake_log(f, EV_RD, bus, addr, reg, 0u, f->husb_present);
        if (!f->husb_present)
            return -1;
        for (size_t i = 0; i < n; ++i)
            buf[i] = (uint8_t)((reg + i < 2u) ? f->husb[reg + i] : 0u);
        return 0;
    }
    if (bus == RSN9_BUS_I2C0 && addr >= 0x40u && addr <= 0x42u && n == 2u) {
        fina_t *p = &f->ina[addr - 0x40u];
        fake_log(f, EV_RD, bus, addr, reg, 0u, p->present);
        if (!p->present)
            return -1;
        uint16_t v = 0u;
        if (reg == 0x02u || reg == 0x04u || reg == 0x06u) {
            const double mv = f->port_v[(addr - 0x40u) * 3u + (reg - 0x02u) / 2u];
            v = (uint16_t)((uint16_t)(mv / 8.0) << 3);
        } else if (reg == 0x00u)
            v = p->cfg;
        else if (reg == 0x07u || reg == 0x09u || reg == 0x0Bu)
            v = p->crit[(reg - 0x07u) / 2u];
        else if (reg == 0x0Fu) {
            v = (uint16_t)(p->me | p->flags);
            p->flags = 0u;
        }
        buf[0] = (uint8_t)(v >> 8);
        buf[1] = (uint8_t)(v & 0xFFu);
        fake_update_en(f);
        return 0;
    }
    fake_log(f, EV_RD, bus, addr, reg, 0u, false);
    return -1;
}

static inline uint16_t fake_vin(void *ctx)
{
    fake_t *f = ctx;
    if (f->vin_reads_left == 0u)
        return f->vin;
    const uint16_t v = f->vin;
    if (--f->vin_reads_left == 0u)
        f->vin = f->vin_late;
    return v;
}

static inline uint16_t fake_rail(void *ctx)
{
    const double r = ((fake_t *)ctx)->rail;
    return (uint16_t)(r < 0.0 ? 0.0 : r + 0.5);
}

static inline bool fake_rail_en(void *ctx, bool on)
{
    fake_t *f = ctx;
    if (on && f->cut) {
        /* The hardware layer refuses a new enable while its cut stands. */
        f->refused++;
        return false;
    }
    if (on != f->rail_en)
        fake_log(f, EV_RAIL_EN, 0u, 0u, 0u, on ? 1u : 0u, true);
    f->rail_en = on;
    fake_update_en(f);
    return true;
}

static inline void fake_port_en(void *ctx, uint8_t k, bool on)
{
    fake_t *f = ctx;
    if (k < RSN9_PORTS && f->port[k] != on) {
        fake_log(f, EV_PORT, 0u, k, 0u, on ? 1u : 0u, true);
        f->port[k] = on;
    }
}

/* The callback type takes a non-const context. */
// cppcheck-suppress constParameterCallback
static inline bool fake_crit(void *ctx) { return fake_crit_n(ctx); }

static inline bool fake_int_n(void *ctx)
{
    const fake_t *f = ctx;
    return !(f->tps_en && tps55285_target_int(&f->tps));
}

static inline bool fake_sw(void *ctx) { return ((fake_t *)ctx)->sw_fitted; }

static inline bool fake_hb(void *ctx)
{
    const fake_t *f = ctx;
    return f->edge_seen && (uint32_t)(f->now - f->last_edge) < f->fw_window;
}

static inline void fake_pause(void *ctx, uint16_t ms)
{
    fake_t *f = ctx;
    f->pauses++;
    f->pause_ms = ms;
    f->paused = true;
    f->pause_until = f->now + ms;
    fake_log(f, EV_PAUSE, 0u, 0u, 0u, ms, true);
}

static inline uint32_t fake_now(void *ctx) { return ((fake_t *)ctx)->now; }

/**
 * Start the board: VIN 16.8V from a pack (HUSB238 present, nothing
 * attached), display running, every part present, no fault.  The clock
 * starts at 1000ms with a heartbeat edge seen.
 */
static inline void fake_init(fake_t *f)
{
    memset(f, 0, sizeof *f);
    f->hw = (rsn9_hw_t){f, fake_i2c_wr, fake_i2c_rd, fake_vin, fake_rail,
                        fake_rail_en, fake_port_en, fake_crit, fake_int_n,
                        fake_sw, fake_hb, fake_pause, fake_now};
    f->now = 1000u;
    f->vin = 16800u;
    f->sw_fitted = true;
    f->display_on = true;
    f->last_edge = 1000u;
    f->edge_seen = true;
    f->tw = 180u;
    f->fw_window = 150u;
    f->husb_present = true;
    f->drop_reg = -1;
    f->port_tau_ms = 1.0;
    for (unsigned k = 0; k < RSN9_PORTS; ++k)
        f->sw_present[k] = true;
    for (unsigned p = 0; p < 3u; ++p) {
        f->ina[p].present = true;
        f->ina[p].cfg = 0x7127u;
        f->ina[p].me = 0x0000u; /* reset 0002h: only TCF, a flag, set */
        for (unsigned ch = 0; ch < 3u; ++ch)
            f->ina[p].crit[ch] = 0x7FF8u;
    }
    tps55285_target_init(&f->tps, false, TPS55285_START_POWER_ON);
    tps55285_target_set_en(&f->tps, false);
}

/** A USB-C PD source attached with a contract of @p v (1..6) and @p i (0..15). */
static inline void fake_usb(fake_t *f, uint8_t v, uint8_t i)
{
    f->husb[0] = (uint8_t)((v << 4) | i);
    f->husb[1] = 0x40u | 0x08u; /* ATTACH, PD_RESPONSE success */
}

/** Run @p ms of board time, stepping the controller every @p period ms. */
static inline void fake_run(fake_t *f, rsn9_rail_t *r, uint32_t ms, uint32_t period)
{
    for (uint32_t i = 0; i < ms; ++i) {
        fake_tick(f);
        if (f->now % period == 0u)
            rsn9_rail_step(r, f->now);
    }
}

/** Index of the first trace entry matching, from @p from; -1 for none. */
static inline int fake_find(const fake_t *f, unsigned from, uint8_t kind,
                            uint8_t bus, uint8_t addr, int reg, int val)
{
    for (unsigned i = from; i < f->nev; ++i) {
        const ev_t *e = &f->ev[i];
        if (e->kind == kind && e->bus == bus && e->addr == addr
            && (reg < 0 || e->reg == reg) && (val < 0 || e->val == val))
            return (int)i;
    }
    return -1;
}

/** Count of trace entries matching. */
static inline unsigned fake_count(const fake_t *f, uint8_t kind, uint8_t bus,
                                  uint8_t addr, int reg, int val)
{
    unsigned n = 0u;
    for (int i = fake_find(f, 0u, kind, bus, addr, reg, val); i >= 0;
         i = fake_find(f, (unsigned)i + 1u, kind, bus, addr, reg, val))
        ++n;
    return n;
}

#endif /* RSN9_FAKE_H */
