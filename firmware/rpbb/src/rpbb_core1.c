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
#include "rpbb_pins.h"
#include "rpbb_pwm.h"

/** @brief Trip interrupt priority: the highest. */
#define PRIO_TRIP 0x00u
/** @brief Control tick priority. */
#define PRIO_TICK 0x40u
/** @brief Ticks between two refreshes of the core 0 copy. */
#define VIEW_EVERY 64u

/** @brief Trip GPIO, bit n of the trip masks: TRIP_I1, TRIP_V1, TRIP_I2
 *         (GPIO8 to 10) and TRIP_V2 (GPIO42, layout pin swap). */
static const unsigned k_trip_gpio[4] = {
    RPBB_GPIO_TRIP_I1, RPBB_GPIO_TRIP_V1, RPBB_GPIO_TRIP_I2,
    RPBB_GPIO_TRIP_V2};

static rpbb_adcseq_t s_seq;          /**< ADC result ring reader */
static rpbb_scale_cfg_t s_cfg;       /**< scaling calibration */
static rpbb_sample_t s_sample;       /**< this tick's measurements */
static rpbb_ctl_t s_ctl;             /**< control state of both converters */
static rpbb_ctl_out_t s_out;         /**< this tick's lines and words */
static rpbb_cmds_t s_cmd;            /**< core 0's command in force */
static uint32_t s_cmd_seen;          /**< mailbox sequence taken */
static uint32_t s_cmd_taken;         /**< commands taken */
static uint32_t s_cc_late;           /**< ticks off a ring half boundary */
static uint32_t s_tick_n;            /**< ticks since the last publish */
static uint8_t s_test_left[2];       /**< ring halves still holding test words */

static volatile uint32_t s_box_seq;      /**< odd while s_box is written */
static rpbb_cmds_t s_box;                /**< core 0's mailbox */
static volatile uint32_t s_test_word;    /**< core 0: compare word, legs off */
static volatile bool s_hb_line = true;   /**< core 0: heartbeat line running */

static volatile uint32_t s_trip_pending; /**< edges, bit n = k_trip_gpio[n] */
static volatile uint32_t s_trip_armed;   /**< lines whose edges count */
static volatile uint32_t s_trip_edges;   /**< trip interrupts with an edge */

static volatile uint32_t s_ticks;        /**< heartbeat count for core 0 */

static volatile uint32_t s_view_seq;     /**< odd while s_view is written */
static rpbb_core1_view_t s_view;         /**< copy for core 0 */

/**
 * @brief Trip lines of converter @p k as a mask of s_trip_pending bits.
 * @param k the converter, from 0
 * @return its 2 bits: 2k and 2k + 1
 */
static uint32_t trip_bits(unsigned k)
{
    return 3u << (2u * k);
}

/** @brief Trip interrupt: rising edges on the four trip lines. */
static void trip_isr(void)
{
    uint32_t ev = 0;
    for (unsigned n = 0; n < 4u; ++n) {
        const unsigned g = k_trip_gpio[n];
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

/** @brief Read the trip, clamp and EN lines into the sample. */
static void read_lines(void)
{
    const uint64_t g = gpio_get_all64();
    s_sample.trip_i[0] = (g >> RPBB_GPIO_TRIP_I1) & 1u;
    s_sample.trip_v[0] = (g >> RPBB_GPIO_TRIP_V1) & 1u;
    s_sample.trip_i[1] = (g >> RPBB_GPIO_TRIP_I2) & 1u;
    s_sample.trip_v[1] = (g >> RPBB_GPIO_TRIP_V2) & 1u;
    s_sample.clamp[0] = (g >> RPBB_GPIO_CLAMP1) & 1u;
    s_sample.clamp[1] = (g >> RPBB_GPIO_CLAMP2) & 1u;
    s_sample.en[0] = (g >> RPBB_GPIO_EN1) & 1u;
    s_sample.en[1] = (g >> RPBB_GPIO_EN2) & 1u;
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

/** @brief Take core 0's newest command; keep the last while it writes. */
static void take_command(void)
{
    const uint32_t a = s_box_seq;
    if (a == s_cmd_seen || (a & 1u)) {
        return;
    }
    __dmb();
    rpbb_cmds_t c;
    memcpy(&c, &s_box, sizeof c);
    __dmb();
    if (s_box_seq != a) {
        return;
    }
    s_cmd = c;
    s_cmd_seen = a;
    ++s_cmd_taken;
}

/**
 * @brief Compare words, DISCH, OE and DCON lines of converter @p k.
 * @param k 0 or 1
 */
static void drive(unsigned k)
{
    bool late = false;
    uint32_t *w = rpbb_pwm_fill_words(k, &late);
    s_cc_late += late;
    /* the test word only on a converter not asked to run; after it, both
     * ring halves are rewritten before the legs may switch */
    const uint32_t test = s_ctl.want[k] ? 0u : s_test_word;
    for (unsigned i = 0; i < RPBB_CC_HALF; ++i) {
        w[i] = s_ctl.conv[k].running ? s_out.words[k][i] : test;
    }
    if (!s_ctl.conv[k].running && test != 0u) {
        s_test_left[k] = 2u;
    } else if (s_test_left[k] > 0u) {
        --s_test_left[k];
    }
    const unsigned disch = k == 0u ? RPBB_GPIO_DISCH1 : RPBB_GPIO_DISCH2;
    if (!s_out.disch[k]) {
        gpio_put(disch, false);
    }
    /* OE first, then DCON; a trip edge since the last look keeps OE high */
    const uint32_t irq = save_and_disable_interrupts();
    const bool trip = (s_trip_pending & s_trip_armed & trip_bits(k)) != 0u;
    rpbb_pwm_legs(k, s_out.legs[k] && !trip && s_test_left[k] == 0u);
    restore_interrupts(irq);
    gpio_put(k == 0u ? RPBB_GPIO_DCON1 : RPBB_GPIO_DCON2, s_out.dcon[k]);
    if (s_out.disch[k]) {
        gpio_put(disch, true);
    }
}

/** @brief Refresh the copy core 0 reads. */
static void publish(void)
{
    s_view_seq = s_view_seq + 1u; /* odd: writing */
    __dmb();
    s_view.s = s_sample;
    rpbb_ctl_report(&s_ctl, s_cmd.status_ack, &s_view.r);
    s_view.ticks = s_ticks;
    s_view.adc_late = s_seq.late;
    s_view.cc_late = s_cc_late;
    s_view.trip_edges = s_trip_edges;
    s_view.cmd_taken = s_cmd_taken;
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
    take_command();

    uint32_t armed = 0;
    for (unsigned k = 0; k < 2u; ++k) {
        if (s_cmd.c[k].levels_armed && s_ctl.want[k]) {
            /* TRIP_I always; TRIP_V not while a pull down owns VLIM */
            armed |= (s_cmd.c[k].vtrip_armed ? 3u : 1u) << (2u * k);
        }
    }
    s_trip_armed = armed;

    const uint32_t irq = save_and_disable_interrupts();
    const uint32_t pend = s_trip_pending;
    s_trip_pending = 0;
    restore_interrupts(irq);

    rpbb_ctl_step(&s_ctl, &s_cmd, &s_sample, pend, s_hb_line, now, &s_out);
    if (s_out.latch_now) {
        rpbb_pwm_all_legs_off();
    }
    for (unsigned k = 0; k < 2u; ++k) {
        drive(k);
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
        gpio_acknowledge_irq(k_trip_gpio[n], GPIO_IRQ_EDGE_RISE);
        gpio_set_irq_enabled(k_trip_gpio[n], GPIO_IRQ_EDGE_RISE, true);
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
    rpbb_ctl_init(&s_ctl, cause);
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

void rpbb_core1_command(const rpbb_cmds_t *c)
{
    s_box_seq = s_box_seq + 1u; /* odd: writing */
    __dmb();
    memcpy(&s_box, c, sizeof s_box);
    __dmb();
    s_box_seq = s_box_seq + 1u; /* even: done */
}

void rpbb_core1_set_test_word(uint32_t word)
{
    s_test_word = word;
}

void rpbb_core1_set_hb_line(bool ok)
{
    s_hb_line = ok;
}
