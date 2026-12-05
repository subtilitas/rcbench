/**
 * @file main.c
 * @brief rpbb firmware entry: console on UART0 (J6), the status LED, the
 *        two TPS55285 targets on the host bus and the hardware layer.
 *
 * The pins are already safe when main() runs (rpbb_safe.c runs before
 * it).  Start order: console, ADS131M08 (rpbb_ads_hw.c), host bus
 * (rpbb_host.c), core 1 with the PWM slices, ADC sequence and control
 * tick (rpbb_core1.c), the heartbeat line and the watchdog
 * (rpbb_safety.c), then the limit DAC (rpbb_dac.c), which the main loop
 * serves every 1ms, then core 0's supervision (rpbb_app.c).
 *
 * Then the main loop runs core 0's supervision (rpbb_app.c) and the
 * limit DAC, and serves the console.  The firmware answers on the host
 * bus as two TPS55285, converter 1 at 75h and converter 2 at 74h; each
 * register image drives its converter (core/rpbb_sup.h,
 * core/rpbb_ctl.h): MODE.OE starts and stops it, VREF, INTFB and FB set
 * its output voltage, VOUT_SR, CDC, IOUT_LIMIT and OCP_DELAY its slew,
 * cable compensation and current limit, FPWM its reverse current,
 * DISCHG its discharge while stopped.  ENk low takes converter k's block
 * off the bus and resets its registers; NINTk follows its STATUS flags
 * and CDC mask bits.  Console commands:
 *
 * | Command | Effect |
 * |---|---|
 * | `status` | per converter: EN, OE, run state, target, VOUT, IOUT, DCON, legs, discharge, STATUS; the latch |
 * | `pins` | level of every GPIO of the map |
 * | `regs` | both register images and their targets |
 * | `meas` | ADC and ADS131M08 readings, trip, clamp and EN lines, tick counts |
 * | `fault` | fault latch, cause, start answers, DCON and OE state |
 * | `dcon K 0/1` | connect output K (1 or 2) while its converter is not started; legs stay off |
 * | `pwm A B` | compare A and B (0 to 187) on the slices of stopped converters, legs off; refused while a converter runs; `pwm 0 0` ends it |
 * | `dac` | limit DAC codes, trip levels, read-back state per converter |
 * | `ilim K mA` | current trip of converter K (1 or 2), at most 16000mA |
 * | `help` | the list |
 *
 * The main loop takes at most 32 console characters and runs at most one
 * command per pass, between two supervision steps.  The longest output,
 * `help` (about 730 characters), takes about 65ms at 115200 baud; the
 * supervision waits that long, core 1 and the heartbeat watch do not.
 *
 * The LED toggles every 500ms.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "hardware/gpio.h"
#include "pico/stdlib.h"

#include "rcbench_version.h"
#include "rpbb_app.h"
#include "rpbb_ads_hw.h"
#include "rpbb_core1.h"
#include "rpbb_dac.h"
#include "rpbb_host.h"
#include "rpbb_mod.h"
#include "rpbb_pins.h"
#include "rpbb_safe.h"
#include "rpbb_safety.h"
#include "tps55285.h"
#include "tps55285_target.h"

/** @brief LED toggle interval in microseconds. */
#define LED_PERIOD_US 500000u

/** @brief Console characters taken per main loop pass. */
#define CONSOLE_CHARS_PER_PASS 32u

/** @brief Longest console line in characters, without its end. */
#define LINE_MAX_CHARS 31u

/** @brief One row of the map for the `pins` command. */
typedef struct {
    const char *name; /**< board net */
    uint8_t     gpio; /**< GPIO number */
} pin_row_t;

/// @cond RPBB_INTERNAL
#define PIN_ROW_(name, gpio, fsel, role, arg) {#name, gpio},
/// @endcond

/** @brief The map as the console prints it. */
static const pin_row_t k_rows[] = { RPBB_PIN_TABLE(PIN_ROW_) };

/** @brief Print every GPIO of the map: net, number, direction, level. */
static void print_pins(void)
{
    for (size_t i = 0; i < sizeof k_rows / sizeof k_rows[0]; ++i) {
        const unsigned g = k_rows[i].gpio;
        printf("GPIO%-2u %-12s %s %d\n", g, k_rows[i].name,
               gpio_is_dir_out(g) ? "out" : "in ", gpio_get(g) ? 1 : 0);
    }
}

/** @brief Print both register images 00h to 07h, their targets and the
 *         ACK counts. */
static void print_regs(void)
{
    static const uint8_t addr[RPBB_HOST_CONVERTERS] = {RPBB_ADDR_CONV1,
                                                       RPBB_ADDR_CONV2};
    const rpbb_sup_t *sup = rpbb_app_sup();
    for (unsigned k = 0; k < RPBB_HOST_CONVERTERS; ++k) {
        const tps55285_target_t *t = rpbb_host_model(k);
        printf("%02Xh:", addr[k]);
        for (uint8_t r = 0; r <= TPS55285_REG_STATUS; ++r) {
            printf(" %02X", tps55285_target_reg(t, r));
        }
        const rpbb_map_t *m = &sup->c[k].map;
        printf("  acked %lu%s\n", (unsigned long)rpbb_host_acked(k),
               t->en ? "" : "  (EN low: off the bus)");
        printf("     VOUT %ldmV (gated %ldmV)  SR %.2fmV/us  limit %.2fA%s"
               "  OCP delay %lu ticks  CDC %.0fmV/A  OE %d  FPWM %d"
               "  DISCHG %d\n",
               (long)m->vset_mv, (long)sup->c[k].vset_mv,
               (double)m->sp.sr_v_per_s / 1000.0, (double)m->sp.ilim_a,
               m->sp.ilim_en ? "" : " (off)",
               (unsigned long)m->sp.ocp_delay_ticks,
               (double)m->sp.cdc_v_per_a * 1000.0, m->oe, m->fpwm, m->dischg);
    }
}

/** @brief Print the readings of core 1's last copy. */
static void print_meas(void)
{
    rpbb_core1_view_t v;
    rpbb_core1_view(&v);
    const rpbb_fast_t *f = &v.s.fast;
    const rpbb_prec_t *p = &v.s.prec;
    printf("ADC  VIN %ldmV  VOUT_PRE %ld %ldmV  IL %ld %ldmA  NTC %ld %ld"
           " (0.1C)  sequence %s\n",
           (long)f->vin_mv, (long)f->vpre_mv[0], (long)f->vpre_mv[1],
           (long)f->il_ma[0], (long)f->il_ma[1], (long)f->temp_dc[0],
           (long)f->temp_dc[1], v.s.adc_ok ? "running" : "lost");
    printf("ADS  VIN %ldmV IIN %ldmA  VOUT %ld %ldmV  IOUT %ld %ldmA"
           "  IL %ld %ldmA  status %04Xh  frames %lu  CRC errors %lu%s\n",
           (long)p->vin_mv, (long)p->iin_ma, (long)p->vout_mv[0],
           (long)p->vout_mv[1], (long)p->iout_ma[0], (long)p->iout_ma[1],
           (long)p->il_ma[0], (long)p->il_ma[1], p->status,
           (unsigned long)v.s.prec_frames,
           (unsigned long)v.s.prec_crc_errors,
           v.s.prec_valid ? "" : "  (no frame)");
    printf("TRIP_I %d %d  TRIP_V %d %d  CLAMP %d %d  EN %d %d  trip edges"
           " %lu\n",
           v.s.trip_i[0], v.s.trip_i[1], v.s.trip_v[0], v.s.trip_v[1],
           v.s.clamp[0], v.s.clamp[1], v.s.en[0], v.s.en[1],
           (unsigned long)v.trip_edges);
    printf("ticks %lu  ADC late %lu  compare late %lu  heartbeat %s\n",
           (unsigned long)v.ticks, (unsigned long)v.adc_late,
           (unsigned long)v.cc_late,
           rpbb_safety_loop_ok() ? "running" : "stopped");
}

/** @brief Names of the fault causes, rpbb_fault_cause_t order. */
static const char *const k_cause[] = {
    "none", "TRIP_I", "TRIP_V", "OVP", "VIN_OV", "VIN_UV", "SCP", "OTP",
    "REVERSE", "ADC", "MODEL", "HEARTBEAT", "NTC open", "DAC read-back",
};

/**
 * @brief Name of a fault cause.
 * @param c cause
 * @return the name
 */
static const char *cause_name(rpbb_fault_cause_t c)
{
    const unsigned i = (unsigned)c;
    return i < sizeof k_cause / sizeof k_cause[0] ? k_cause[i] : "?";
}

/** @brief Print the fault latch and the output state. */
static void print_fault(void)
{
    rpbb_core1_view_t v;
    rpbb_core1_view(&v);
    const rpbb_report_t *r = &v.r;
    printf("latch %s  cause %s  converter %d  latches %lu%s\n",
           r->latched ? "on" : "off", cause_name(r->cause),
           r->cause_conv == 0xFFu ? 0 : r->cause_conv + 1,
           (unsigned long)r->latch_count,
           r->reset_only ? "  (only a reset ends it)" : "");
    for (unsigned k = 0; k < 2u; ++k) {
        const rpbb_report_conv_t *c = &r->c[k];
        printf("output %u: DCON %d  legs %s  start %lu %s%s%s\n", k + 1u,
               c->dcon, c->legs ? "on" : "off", (unsigned long)c->start_ack,
               c->start_ok ? "accepted" : "refused",
               c->clamped ? "  held off by clamp current" : "",
               c->ovp_stop ? "  braking OVP stop" : "");
    }
}

/** @brief Print both converters in one line each. */
static void print_status(void)
{
    rpbb_core1_view_t v;
    rpbb_core1_view(&v);
    const rpbb_report_t *r = &v.r;
    static const char *const op[] = {"boost", "buck", "buck-boost", "?"};
    for (unsigned k = 0; k < 2u; ++k) {
        const rpbb_report_conv_t *c = &r->c[k];
        const tps55285_target_t *t = rpbb_host_model(k);
        const uint8_t mode = tps55285_target_reg(t, TPS55285_REG_MODE);
        printf("%u: EN %d OE %d %s  target %ldmV  VOUT_PRE %ldmV  VOUT %ldmV"
               "  IOUT %ldmA  %s  DCON %d legs %d DISCH %d  STATUS %02Xh"
               " INT %d\n",
               k + 1u, c->en, (mode & TPS55285_MODE_OE) != 0u,
               c->running ? "running" : (c->want ? "starting" : "off"),
               (long)(c->running ? c->vtarget_mv
                                 : rpbb_app_cmds()->c[k].vset_mv),
               (long)v.s.fast.vpre_mv[k], (long)v.s.prec.vout_mv[k],
               (long)v.s.prec.iout_ma[k], op[c->op & 3u], c->dcon, c->legs,
               c->disch, tps55285_target_reg(t, TPS55285_REG_STATUS),
               tps55285_target_int(t));
    }
    printf("latch %s  cause %s  VIN %ldmV\n", r->latched ? "on" : "off",
           cause_name(r->cause), (long)v.s.fast.vin_mv);
}

/** @brief Print the limit DAC state. */
static void print_dac(void)
{
    rpbb_dac_state_t d;
    rpbb_dac_state(&d);
    printf("DAC  ILIM1 %u  VLIM1 %u  ILIM2 %u  VLIM2 %u (codes)  %s\n",
           d.codes[0], d.codes[1], d.codes[2], d.codes[3],
           !d.bus_ok ? "bus not set up"
                     : (d.verified ? "read back" : "not read back"));
    const rpbb_sup_t *sup = rpbb_app_sup();
    for (unsigned k = 0; k < 2u; ++k) {
        printf("converter %u: ILIM %ldmA  VLIM %ldmV  trips %s (VLIM %ldmV)"
               "  failed read-backs in a row %u\n",
               k + 1u, (long)d.ilim_ma[k], (long)d.vlim_mv[k],
               d.armed[k] ? "armed" : "not armed", (long)d.vlim_armed_mv[k],
               sup->c[k].dac_fails);
    }
    printf("writes %lu  NAKs %lu  read-back mismatches %lu  timeouts %lu\n",
           (unsigned long)d.writes, (unsigned long)d.naks,
           (unsigned long)d.mismatches, (unsigned long)d.timeouts);
}

/**
 * @brief `dcon K 0/1`, `pwm A B` and `ilim K mA`.
 * @param line the line
 * @return true when the line was one of them
 */
static bool run_bench(const char *line)
{
    unsigned a = 0, b = 0;
    if (sscanf(line, "dcon %u %u", &a, &b) == 2) {
        if (a < 1u || a > 2u || b > 1u) {
            printf("dcon K 0/1, K = 1 or 2\n");
        } else {
            rpbb_app_set_connect_test(a - 1u, b == 1u);
        }
        return true;
    }
    if (sscanf(line, "ilim %u %u", &a, &b) == 2) {
        if (a < 1u || a > 2u || b > 16000u) {
            printf("ilim K mA, K = 1 or 2, 0 to 16000\n");
        } else {
            rpbb_dac_set_ilim(a - 1u, (int32_t)b);
        }
        return true;
    }
    if (sscanf(line, "pwm %u %u", &a, &b) == 2) {
        rpbb_core1_view_t v;
        rpbb_core1_view(&v);
        if (a > RPBB_PWM_COUNTS || b > RPBB_PWM_COUNTS) {
            printf("pwm A B, 0 to %u\n", RPBB_PWM_COUNTS);
        } else if ((a != 0u || b != 0u) &&
                   (v.r.c[0].want || v.r.c[0].running || v.r.c[1].want ||
                    v.r.c[1].running)) {
            printf("pwm: a converter runs; stop both first (OE 0)\n");
        } else {
            rpbb_core1_set_test_word(rpbb_mod_word((uint16_t)a, (uint16_t)b));
        }
        return true;
    }
    return false;
}

/**
 * @brief Run one console line.
 * @param line the line without its end
 */
static void run_line(const char *line)
{
    if (strcmp(line, "status") == 0) {
        print_status();
    } else if (strcmp(line, "pins") == 0) {
        print_pins();
    } else if (strcmp(line, "regs") == 0) {
        print_regs();
    } else if (strcmp(line, "meas") == 0) {
        print_meas();
    } else if (strcmp(line, "fault") == 0) {
        print_fault();
    } else if (strcmp(line, "dac") == 0) {
        print_dac();
    } else if (run_bench(line)) {
        /* done */
    } else if (strcmp(line, "help") == 0) {
        printf("status     both converters: EN, OE, state, target, VOUT,\n"
               "           IOUT, DCON, legs, discharge, STATUS; the latch\n"
               "pins       level of every GPIO\n"
               "regs       registers 00h to 07h of 75h and 74h, their\n"
               "           targets, and the bytes ACKed that a TPS55285\n"
               "           NACKs\n"
               "meas       ADC and ADS131M08 readings, trip, clamp, EN lines\n"
               "fault      fault latch, start answers, DCON and OE state\n"
               "dcon K 0/1 connect output K while its converter is not\n"
               "           started; legs stay off\n"
               "pwm A B    compare counts on the slices of stopped\n"
               "           converters, legs off; pwm 0 0 ends it\n"
               "dac        limit DAC codes, levels, read-back per converter\n"
               "ilim K mA  current trip of converter K, at most 16000\n"
               "help       this list\n");
    } else if (line[0] != '\0') {
        printf("unknown command: %s (help lists them)\n", line);
    }
}

/**
 * @brief Take at most CONSOLE_CHARS_PER_PASS waiting characters; run at
 *        most one line, at its end.  The main loop runs the supervision
 *        before and after each call, so console input never holds back a
 *        host's OE write by more than one command.
 * @param buf line buffer of LINE_MAX_CHARS + 1 characters
 * @param len characters in @p buf
 */
static void poll_console(char *buf, size_t *len)
{
    for (unsigned n = 0; n < CONSOLE_CHARS_PER_PASS; ++n) {
        const int c = getchar_timeout_us(0);
        if (c == PICO_ERROR_TIMEOUT) {
            return;
        }
        if (c == '\r' || c == '\n') {
            buf[*len] = '\0';
            run_line(buf);
            *len = 0;
            return;
        }
        if (*len < LINE_MAX_CHARS) {
            buf[(*len)++] = (char)c;
        }
    }
}

/**
 * @brief Start the console and serve it.
 * @return never returns
 */
int main(void)
{
    rpbb_safe_pins();
    stdio_init_all();
    const rpbb_reset_t cause = rpbb_safety_reset_cause();
    printf("rpbb %s: legs off (OE high), outputs disconnected, "
           "discharge off, VBUS off, both converters off (OE 0); "
           "reset cause %d\n",
           RCBENCH_VERSION_STRING, (int)cause);
    const rpbb_ads_start_t ads = rpbb_ads_hw_init();
    printf("ADS131M08: reset %s, clock %s, ID %04Xh%s\n",
           ads.reset_ack ? "acknowledged" : "not acknowledged",
           ads.clock_ack ? "written" : "not acknowledged", ads.id,
           ads.id_ok ? "" : " (not an ADS131M08)");
    if (!rpbb_host_start(cause != RPBB_RESET_POWER_ON)) {
        printf("host bus: an I2C block did not open\n");
    }
    rpbb_core1_start(cause);
    if (!rpbb_safety_start()) {
        printf("heartbeat timer did not start: no heartbeat, no watchdog\n");
    }
    if (!rpbb_dac_init()) {
        printf("limit DAC: no PIO state machine for its bus\n");
    }
    rpbb_app_init();

    char line[LINE_MAX_CHARS + 1u];
    size_t len = 0;
    bool led = false;
    uint64_t next = time_us_64() + LED_PERIOD_US;
    for (;;) {
        rpbb_app_poll();
        poll_console(line, &len);
        rpbb_app_poll();
        uint8_t failed = 0;
        if (rpbb_dac_poll(time_us_32(), &failed)) {
            rpbb_app_dac_result(failed);
        }
        if (time_us_64() >= next) {
            next += LED_PERIOD_US;
            led = !led;
            gpio_put(RPBB_GPIO_LED, led);
        }
    }
}
