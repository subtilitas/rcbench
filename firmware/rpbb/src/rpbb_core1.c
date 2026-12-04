/**
 * @file rpbb_core1.c
 * @brief Control tick and trip interrupt on core 1 (rpbb_core1.h).
 *
 * The image is linked to run from RAM (copy_to_ram), so neither
 * interrupt touches flash.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_core1.h"

#include <string.h>

#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/pwm.h"
#include "hardware/sync.h"
#include "pico/multicore.h"
#include "pico/time.h"

#include "rpbb_adc.h"
#include "rpbb_ads_hw.h"
#include "rpbb_hwseq.h"
#include "rpbb_mod.h"
#include "rpbb_outsw.h"
#include "rpbb_pins.h"
#include "rpbb_pwm.h"

/** @brief Trip interrupt priority: the highest. */
#define PRIO_TRIP 0x00u
/** @brief Control tick priority. */
#define PRIO_TICK 0x40u
/** @brief Ticks between two refreshes of the core 0 copy. */
#define VIEW_EVERY 64u

/** @brief First trip GPIO; TRIP_I1, TRIP_V1, TRIP_I2, TRIP_V2 follow. */
#define TRIP_FIRST RPBB_GPIO_TRIP_I1
_Static_assert(RPBB_GPIO_TRIP_V1 == TRIP_FIRST + 1 &&
                   RPBB_GPIO_TRIP_I2 == TRIP_FIRST + 2 &&
                   RPBB_GPIO_TRIP_V2 == TRIP_FIRST + 3,
               "trip lines on four GPIO in a row");

static rpbb_adcseq_t s_seq;          /**< ADC result ring reader */
static rpbb_scale_cfg_t s_cfg;       /**< scaling calibration */
static rpbb_sample_t s_sample;       /**< this tick's measurements */
static rpbb_fault_t s_fault;         /**< fault policy state */
static rpbb_mod_t s_mod[2];          /**< modulator per converter */
static rpbb_outsw_t s_sw[2];         /**< disconnect sequence per output */
static bool s_legs[2];               /**< OE lines low per converter */
static bool s_dcon[2];               /**< DCON level per output */
static bool s_clamped[2];            /**< output held off by a clamp event */
static uint32_t s_cc_late;           /**< ticks off a ring half boundary */
static uint32_t s_tick_n;            /**< ticks since the last publish */

static volatile bool s_connect[2];       /**< core 0: connect asked */
static volatile bool s_run[2];           /**< switching asked; never set here */
static volatile bool s_levels_armed[2];  /**< core 0: trip levels written */
static volatile int32_t s_vtrip_mv[2];   /**< core 0: VLIM trip level, mV */
static volatile uint32_t s_test_word;    /**< core 0: compare word, legs off */
static volatile bool s_hb_line = true;   /**< core 0: heartbeat line running */

static volatile uint32_t s_trip_pending; /**< edges, bit n = TRIP_FIRST + n */
static volatile uint32_t s_trip_armed;   /**< lines whose edges count */
static volatile uint32_t s_trip_edges;   /**< trip interrupts with an edge */

static volatile uint32_t s_ticks;        /**< heartbeat count for core 0 */

static volatile uint32_t s_view_seq;     /**< odd while s_view is written */
static rpbb_core1_view_t s_view;         /**< copy for core 0 */

/** @brief Trip lines of converter @p k as a mask of s_trip_pending bits. */
static uint32_t trip_bits(unsigned k)
{
    return 3u << (2u * k);
}

/** @brief Trip interrupt: rising edges on the four trip lines. */
static void trip_isr(void)
{
    uint32_t ev = 0;
    for (unsigned n = 0; n < 4u; ++n) {
        const unsigned g = TRIP_FIRST + n;
        if (gpio_get_irq_event_mask(g) & GPIO_IRQ_EDGE_RISE) {
            gpio_acknowledge_irq(g, GPIO_IRQ_EDGE_RISE);
            ev |= 1u << n;
        }
    }
    if (ev & s_trip_armed) {
        rpbb_pwm_all_legs_off();
    }
    s_trip_pending |= ev;
    s_trip_edges += (ev != 0u);
}

/** @brief Converter k enabled for the fault policy: run asked and legs on. */
static bool enabled(unsigned k)
{
    return s_run[k] && s_legs[k];
}

/** @brief Read the trip and clamp lines into the sample. */
static void read_lines(void)
{
    const uint64_t g = gpio_get_all64();
    s_sample.trip_i[0] = (g >> RPBB_GPIO_TRIP_I1) & 1u;
    s_sample.trip_v[0] = (g >> RPBB_GPIO_TRIP_V1) & 1u;
    s_sample.trip_i[1] = (g >> RPBB_GPIO_TRIP_I2) & 1u;
    s_sample.trip_v[1] = (g >> RPBB_GPIO_TRIP_V2) & 1u;
    s_sample.clamp[0] = (g >> RPBB_GPIO_CLAMP1) & 1u;
    s_sample.clamp[1] = (g >> RPBB_GPIO_CLAMP2) & 1u;
}

/** @brief Step the ADS131M08 read; keep the last frame with a good CRC. */
static void read_precision(void)
{
    rpbb_ads_frame_t f;
    if (!rpbb_ads_hw_poll(&f)) {
        return;
    }
    if (f.crc_ok) {
        rpbb_scale_prec(&f, &s_sample.prec);
        s_sample.prec_valid = true;
        ++s_sample.prec_frames;
    } else {
        ++s_sample.prec_crc_errors;
    }
}

/** @brief Run the fault policy on this tick's sample. */
static void run_faults(void)
{
    rpbb_fault_in_t in;
    memset(&in, 0, sizeof in);
    for (unsigned k = 0; k < 2u; ++k) {
        in.c[k].enabled = enabled(k);
        in.c[k].trips_armed = s_levels_armed[k];
        in.c[k].trip_i = s_sample.trip_i[k];
        in.c[k].trip_v = s_sample.trip_v[k];
        in.c[k].vpre_mv = s_sample.fast.vpre_mv[k];
        in.c[k].il_ma = s_sample.fast.il_ma[k];
        in.c[k].temp_dc = s_sample.fast.temp_dc[k];
    }
    in.vin_mv = s_sample.fast.vin_mv;
    in.adc_ok = s_sample.adc_ok;
    in.model_ok = true;

    const uint32_t irq = save_and_disable_interrupts();
    const uint32_t pend = s_trip_pending;
    s_trip_pending = 0;
    restore_interrupts(irq);
    for (unsigned k = 0; k < 2u; ++k) {
        if (!in.c[k].enabled || !in.c[k].trips_armed) {
            continue;
        }
        if (pend & (1u << (2u * k))) {
            rpbb_fault_raise(&s_fault, RPBB_FAULT_TRIP_I, (uint8_t)k);
        }
        if (pend & (2u << (2u * k))) {
            rpbb_fault_raise(&s_fault, RPBB_FAULT_TRIP_V, (uint8_t)k);
        }
    }
    rpbb_fault_step(&s_fault, &in);
    if (rpbb_fault_take_latch(&s_fault)) {
        rpbb_pwm_all_legs_off();
        for (unsigned k = 0; k < 2u; ++k) {
            rpbb_mod_stop(&s_mod[k]);
            s_legs[k] = false;
        }
    }
}

/**
 * @brief Disconnect sequence, OE and DCON lines and compare words of
 *        converter @p k.
 * @param k   0 or 1
 * @param now time, us
 */
static void drive(unsigned k, uint32_t now)
{
    rpbb_outsw_in_t in;
    in.connect = s_connect[k];
    in.run = s_run[k] && rpbb_fault_may_switch(&s_fault, (uint8_t)k);
    in.fault = s_fault.latched;
    in.hb_ok = s_hb_line;
    in.clamp = s_sample.clamp[k];
    in.vout_mv = s_sample.fast.vpre_mv[k];
    in.vtrip_mv = s_vtrip_mv[k];
    const rpbb_outsw_out_t o = rpbb_outsw_step(&s_sw[k], &in, now);

    bool late = false;
    uint32_t *w = rpbb_pwm_fill_words(k, &late);
    s_cc_late += late;
    const uint32_t test = s_test_word;
    if (s_mod[k].on) {
        rpbb_mod_fill(&s_mod[k], w, RPBB_CC_HALF);
    } else {
        for (unsigned i = 0; i < RPBB_CC_HALF; ++i) {
            w[i] = test; /* legs stay off: run is not asked */
        }
    }

    const bool on = o.legs_on && s_mod[k].on && !s_mod[k].skipping;
    /* OE first, then DCON; a trip edge since the last look keeps OE high */
    const uint32_t irq = save_and_disable_interrupts();
    const bool trip = (s_trip_pending & s_trip_armed & trip_bits(k)) != 0u;
    rpbb_pwm_legs(k, on && !trip);
    restore_interrupts(irq);
    s_legs[k] = on && !trip;
    gpio_put(k == 0u ? RPBB_GPIO_DCON1 : RPBB_GPIO_DCON2, o.dcon);
    s_dcon[k] = o.dcon;
    s_clamped[k] = o.clamped;
}

/** @brief Refresh the copy core 0 reads. */
static void publish(void)
{
    s_view_seq = s_view_seq + 1u; /* odd: writing */
    __dmb();
    s_view.s = s_sample;
    s_view.latched = s_fault.latched;
    s_view.cause = s_fault.cause;
    s_view.cause_conv = s_fault.cause_conv;
    for (unsigned k = 0; k < 2u; ++k) {
        s_view.dcon[k] = s_dcon[k];
        s_view.legs_on[k] = s_legs[k];
        s_view.clamped[k] = s_clamped[k];
    }
    s_view.ticks = s_ticks;
    s_view.adc_late = s_seq.late;
    s_view.cc_late = s_cc_late;
    s_view.trip_edges = s_trip_edges;
    __dmb();
    s_view_seq = s_view_seq + 1u; /* even: done */
}

/** @brief Control tick. */
static void tick_isr(void)
{
    pwm_clear_irq(RPBB_PWM_SLICE_TICK);
    const uint32_t now = time_us_32();

    rpbb_adc_codes_t codes;
    s_sample.adc_ok = rpbb_adcseq_take(&s_seq, rpbb_adc_write_index(),
                                       rpbb_adc_ring(), &codes);
    rpbb_scale_fast(&s_cfg, &codes, &s_sample.fast);
    read_lines();
    read_precision();

    uint32_t armed = 0;
    for (unsigned k = 0; k < 2u; ++k) {
        if (s_levels_armed[k] && enabled(k)) {
            armed |= trip_bits(k);
        }
    }
    s_trip_armed = armed;

    run_faults();
    for (unsigned k = 0; k < 2u; ++k) {
        drive(k, now);
    }
    s_ticks = s_ticks + 1u;
    if (++s_tick_n >= VIEW_EVERY) {
        s_tick_n = 0;
        publish();
    }
}

/** @brief Core 1 entry: its interrupts, then the PWM start. */
static void core1_main(void)
{
    /* handler first: gpio_set_irq_enabled() asserts that IO_IRQ_BANK0 has
     * one */
    irq_set_exclusive_handler(IO_IRQ_BANK0, trip_isr);
    irq_set_priority(IO_IRQ_BANK0, PRIO_TRIP);
    for (unsigned n = 0; n < 4u; ++n) {
        gpio_acknowledge_irq(TRIP_FIRST + n, GPIO_IRQ_EDGE_RISE);
        gpio_set_irq_enabled(TRIP_FIRST + n, GPIO_IRQ_EDGE_RISE, true);
    }
    irq_set_enabled(IO_IRQ_BANK0, true);

    pwm_clear_irq(RPBB_PWM_SLICE_TICK);
    pwm_set_irq0_enabled(RPBB_PWM_SLICE_TICK, true);
    irq_set_exclusive_handler(PWM_IRQ_WRAP_0, tick_isr);
    irq_set_priority(PWM_IRQ_WRAP_0, PRIO_TICK);
    irq_set_enabled(PWM_IRQ_WRAP_0, true);

    rpbb_pwm_start();
    for (;;) {
        __wfi();
    }
}

void rpbb_core1_start(rpbb_reset_t cause)
{
    rpbb_scale_default_cfg(&s_cfg);
    rpbb_adcseq_init(&s_seq);
    rpbb_fault_init(&s_fault, cause);
    for (unsigned k = 0; k < 2u; ++k) {
        rpbb_mod_init(&s_mod[k], NULL);
        rpbb_outsw_init(&s_sw[k]);
    }
    rpbb_pwm_init();
    rpbb_adc_init();
    multicore_launch_core1(core1_main);
    while (s_ticks < 2u) {
        tight_loop_contents();
    }
}

uint32_t rpbb_core1_ticks(void)
{
    return s_ticks;
}

void rpbb_core1_view(rpbb_core1_view_t *v)
{
    uint32_t a, b;
    do {
        a = s_view_seq;
        __dmb();
        memcpy(v, &s_view, sizeof *v);
        __dmb();
        b = s_view_seq;
    } while (a != b || (a & 1u));
}

void rpbb_core1_set_connect(unsigned conv, bool connect)
{
    if (conv < 2u) {
        s_connect[conv] = connect;
    }
}

void rpbb_core1_set_levels_armed(unsigned conv, bool armed)
{
    if (conv < 2u) {
        s_levels_armed[conv] = armed;
    }
}

void rpbb_core1_set_vtrip(unsigned conv, int32_t mv)
{
    if (conv < 2u) {
        s_vtrip_mv[conv] = mv;
    }
}

void rpbb_core1_set_test_word(uint32_t word)
{
    s_test_word = word;
}

void rpbb_core1_set_hb_line(bool ok)
{
    s_hb_line = ok;
}
