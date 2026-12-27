/**
 * @file
 * @brief The balance role on an ADXL345 breakout: no index, one axis over
 *        SPI, shared/vibe's digital path (vibe_dig.h), an
 *        RCNODE_T_BAL_REPORT every RCNODE_BAL_MS on STREAM with
 *        RCNODE_BF_NO_INDEX.
 *
 * Pins (the ESP32-C6-Zero's header, none of them used by the analogue
 * balance node): CS GPIO22, SCLK GPIO18, MOSI GPIO19, MISO GPIO21 with
 * the pad's pull-up, so a missing part reads 0xFF, INT1 GPIO14.
 *
 * The bus.  SPI2 in mode 3 at 2MHz, the lowest clock the data sheet
 * (Rev. G) gives for the 3,200Hz rate; the part allows up to 5MHz (Table 9).
 * 2MHz carries the sensor lead up to 50cm of twisted-pair cable.  Each FIFO pop is its own
 * transaction of 3 bytes (the command 0xF2 and X), CS high between them,
 * and BAL_POP_GAP_US after each: the part needs 5µs from the end of a data
 * read to the next FIFO read ("Retrieving Data from FIFO").
 *
 * Time.  INT1 rises when the FIFO holds ADXL345_WATERMARK samples.  Its
 * ISR (interrupt service routine) stamps esp_timer into adxl345_marks_t:
 * the stamp belongs to sample count popped + watermark, a mark of
 * vibe_clock, which measures the part's own rate.  A stamp taken while
 * the task pops is not a mark (its count is not exact); the task
 * publishes the new count and ends the pop in one critical section before
 * it pushes the samples on.  Every field the ISR shares is in s_marks,
 * under s_isr_mux; s_task is set before the handler is added.
 *
 * Breaks.  INT_SOURCE's overrun bit, read before each FIFO batch
 * (adxl345_drain()), says the full FIFO overwrote samples: the path takes
 * the samples before the loss and starts again, STATUS counts it in
 * errors and resets.  A mark
 * off the clock's line does the same.  No watermark for BAL_STALL_MS, or
 * DEVID read back wrong at that point, is a lost sensor
 * (RCNODE_SENSOR_OFFLINE).
 *
 * The self-test runs once at start, with the part in bypass mode: the
 * mean of BAL_ST_N samples with SELF_TEST off and on; the console line
 * says how it came out.  A rotor turning at start can fail it.
 *
 * Sleep: measurement off (standby, 0.1µA, Rev. G Table 1).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_b345.h"

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#include "adxl345.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "vibe_dig.h"

/** @brief Pins. @{ */
#define BAL_CS_GPIO   22   /**< CS, low active */
#define BAL_SCLK_GPIO 18   /**< SCLK: the breakout's SCL */
#define BAL_MOSI_GPIO 19   /**< SDI: the breakout's SDA */
#define BAL_MISO_GPIO 21   /**< SDO, pulled up on the pad */
#define BAL_INT_GPIO  14   /**< INT1: the FIFO's watermark */
/** @} */

#define BAL_HOST       SPI2_HOST  /**< the ESP32-C6's general SPI */
#define BAL_SPI_HZ     2000000    /**< 2MHz, the least for 3,200Hz */
#define BAL_POP_GAP_US 4u     /**< after each pop: with the next command byte, over 5µs */
#define BAL_STALL_MS   100u   /**< no watermark this long: a lost sensor */
#define BAL_ST_N       32u    /**< samples a self-test mean takes */

/** @brief The demodulator's flags that travel: bits 0 to 12 (rcnode.h). */
#define BAL_VIBE_FLAGS 0x1FFFu

static spi_device_handle_t s_dev;           /**< the part */
static vibe_dig_t s_g;                      /**< the path; the `b345` task's own */
static TaskHandle_t s_task;                 /**< `b345` */

/* Between the ISR and the task. */
static portMUX_TYPE s_isr_mux = portMUX_INITIALIZER_UNLOCKED; /**< guards s_marks */
static adxl345_marks_t s_marks;             /**< the watermark stamps and the popped count */

/* Between the tasks. */
static atomic_uint s_blades = 2u;           /**< the blade count written */
static atomic_uint s_rpm;                   /**< the panel's rpm, 0 none */
static atomic_bool s_stop;                  /**< the task is to stop */
static atomic_bool s_stopped;               /**< it has */
static atomic_int  s_sensor = RCNODE_SENSOR_UNPROBED; /**< rcnode_sensor_t */
static atomic_uint s_errors;                /**< overruns and gaps */
static atomic_uint s_resets;                /**< path restarts */
static atomic_uint s_samples;               /**< samples taken, for the console's rate */
static atomic_uint s_reports;               /**< reports sent */
static atomic_uint s_odr_mhz;               /**< the measured rate */
static atomic_uint s_peak_snr;              /**< the last search's peak over the floor, 0 none */
static atomic_bool s_online_once;           /**< the DC was in range once */
static int s_selftest = -1;                 /**< 1 passed, 0 failed, -1 not run */
static portMUX_TYPE s_last_mux = portMUX_INITIALIZER_UNLOCKED; /**< guards s_last */
static vibe_report_t s_last;                /**< the last report, for the console */

/**
 * @brief Converts µg to the packet's mg, rounded, held to 16 bits.
 *
 * @param ug The value, µg.
 * @return mg.
 */
static uint16_t to_mg(uint32_t ug)
{
    const uint32_t mg = (ug + 500u) / 1000u;
    return mg > UINT16_MAX ? (uint16_t)UINT16_MAX : (uint16_t)mg;
}

/**
 * @brief One SPI transaction: @p n bytes out, the same number in.
 *
 * @param tx Bytes out.
 * @param rx Bytes in; may be NULL.
 * @param n  How many, up to 8.
 * @return true when the driver took it.
 */
static bool xfer(const uint8_t *tx, uint8_t *rx, size_t n)
{
    spi_transaction_t t = { 0 };
    t.length = n * 8u;
    t.tx_buffer = tx;
    t.rx_buffer = rx;
    return spi_device_polling_transmit(s_dev, &t) == ESP_OK;
}

/**
 * @brief Writes one register.
 *
 * @param reg The register.
 * @param val Its value.
 * @return true when the driver took it.
 */
static bool wr(uint8_t reg, uint8_t val)
{
    const uint8_t tx[2] = { adxl345_cmd(reg, false, false), val };
    return xfer(tx, NULL, 2u);
}

/**
 * @brief Reads one register.
 *
 * @param reg The register.
 * @return Its value; 0xFF when the driver refused.
 */
static uint8_t rd(uint8_t reg)
{
    const uint8_t tx[2] = { adxl345_cmd(reg, true, false), 0u };
    uint8_t rx[2] = { 0xFFu, 0xFFu };
    (void)xfer(tx, rx, 2u);
    return rx[1];
}

/**
 * @brief Reads X, Y and Z of one sample (a FIFO pop in a FIFO mode).
 *
 * @param v Receives the three axes, counts.
 */
static void rd_xyz(int16_t v[3])
{
    const uint8_t tx[7] = { adxl345_cmd(ADXL345_DATAX0, true, true) };
    uint8_t rx[7] = { 0 };
    (void)xfer(tx, rx, sizeof tx);
    for (unsigned k = 0; k < 3u; ++k) {
        v[k] = adxl345_axis(&rx[1u + 2u * k]);
    }
}

/**
 * @brief Pops one sample's X: 3 bytes, CS high after.
 *
 * @return X, counts.
 */
static int16_t pop_x(void)
{
    const uint8_t tx[3] = { adxl345_cmd(ADXL345_DATAX0, true, true), 0u, 0u };
    uint8_t rx[3] = { 0 };
    (void)xfer(tx, rx, sizeof tx);
    esp_rom_delay_us(BAL_POP_GAP_US);
    return adxl345_axis(&rx[1]);
}

/**
 * @brief The FIFO's watermark: the stamp and the count.  ISR context.
 *
 * @param arg Unused.
 */
static void IRAM_ATTR on_int1(void *arg)
{
    (void)arg;
    const uint64_t now = (uint64_t)esp_timer_get_time();
    portENTER_CRITICAL_ISR(&s_isr_mux);
    adxl345_marks_isr(&s_marks, now);
    portEXIT_CRITICAL_ISR(&s_isr_mux);
    BaseType_t woken = pdFALSE;
    if (s_task != NULL) {
        vTaskNotifyGiveFromISR(s_task, &woken);
    }
    portYIELD_FROM_ISR(woken);
}

/**
 * @brief The path's report: out on STREAM as RCNODE_T_BAL_REPORT.  Runs in
 *        `b345`, inside vibe_dig_push().
 *
 * @param r      The report, rpm on the host's clock.
 * @param end_us The host's time of its last sample, us.
 * @param ctx    Unused.
 */
static void on_report(const vibe_report_t *r, uint64_t end_us, void *ctx)
{
    (void)ctx;
    rcnode_bal_report_t p;
    memset(&p, 0, sizeof p);
    p.hdr.seq    = node_ble_stream_seq();
    p.hdr.t_node = (uint32_t)end_us;
    p.flags      = (uint16_t)(r->flags & BAL_VIBE_FLAGS);
    p.quality    = (uint8_t)(r->quality_pct > 100u ? 100u : r->quality_pct);
    p.revs       = r->revs;
    const uint32_t rpm = (r->rpm_x10 + 5u) / 10u;
    p.rpm        = rpm > UINT16_MAX ? (uint16_t)UINT16_MAX : (uint16_t)rpm;
    p.spread_pm  = r->spread_pm;
    p.mag_1x     = to_mg(r->mag_ug[VIBE_H_1X]);
    p.phase_1x   = 0u;
    p.mag_2x     = to_mg(r->mag_ug[VIBE_H_2X]);
    p.mag_blade  = to_mg(r->mag_ug[VIBE_H_BLADE]);
    p.rms        = to_mg(r->rms_ug);
    uint8_t b[RCNODE_PKT_MAX];
    const size_t n = rcnode_enc_bal_report(&p, b, sizeof b);
    node_ble_stream(b, n);
    atomic_fetch_add(&s_reports, 1u);
    if ((r->flags & VIBE_F_DC_OK) != 0u) {
        atomic_store(&s_online_once, true);
        atomic_store(&s_sensor, RCNODE_SENSOR_ONLINE);
    } else {
        atomic_store(&s_sensor, atomic_load(&s_online_once) ? RCNODE_SENSOR_OFFLINE
                                                            : RCNODE_SENSOR_ABSENT);
    }
    taskENTER_CRITICAL(&s_last_mux);
    s_last = *r;
    taskEXIT_CRITICAL(&s_last_mux);
}

/** @brief A break: counted, the path started again. */
static void path_restart(void)
{
    atomic_fetch_add(&s_errors, 1u);
    atomic_fetch_add(&s_resets, 1u);
    vibe_dig_restart(&s_g);
}

/**
 * @brief rd() for adxl345_drain().
 *
 * @param ctx Unused.
 * @param reg The register.
 * @return Its value.
 */
static uint8_t io_rd(void *ctx, uint8_t reg)
{
    (void)ctx;
    return rd(reg);
}

/**
 * @brief pop_x() for adxl345_drain().
 *
 * @param ctx Unused.
 * @return X, counts.
 */
static int16_t io_pop(void *ctx)
{
    (void)ctx;
    return pop_x();
}

/**
 * @brief Empties the FIFO into the path (adxl345_drain(): INT_SOURCE read
 *        before each batch).  An overrun, before the first batch or a later
 *        one, restarts the path after the samples taken before it.
 *
 * @return Samples taken.
 */
static uint32_t drain(void)
{
    static int16_t x[ADXL345_DRAIN_MAX];
    static const adxl345_io_t io = { io_rd, io_pop, NULL };
    portENTER_CRITICAL(&s_isr_mux);
    adxl345_marks_pop_begin(&s_marks);
    portEXIT_CRITICAL(&s_isr_mux);
    const adxl345_drain_t d = adxl345_drain(&io, x);
    /* The count is published and the pop ended in one step, before the
     * push and its spectrum search: a watermark during them counts these
     * samples. */
    portENTER_CRITICAL(&s_isr_mux);
    adxl345_marks_pop_end(&s_marks, d.n);
    if (d.overrun) {
        adxl345_marks_drop(&s_marks);
    }
    portEXIT_CRITICAL(&s_isr_mux);
    if (d.n > 0u) {
        vibe_dig_push(&s_g, x, d.n);
    }
    if (d.overrun) {
        /* Samples were overwritten after these: the counts no longer
         * match the part's. */
        path_restart();
    }
    return d.n;
}

/**
 * @brief `b345`: a watermark at a time, until s_stop.
 *
 * @param arg Unused.
 */
static void b345_task(void *arg)
{
    (void)arg;
    unsigned blades_now = atomic_load(&s_blades);
    unsigned rpm_now = 0u;
    vibe_dig_set_blades(&s_g, (uint8_t)blades_now);
    while (!atomic_load(&s_stop)) {
        const bool woke = ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(BAL_STALL_MS)) != 0u;
        const unsigned blades = atomic_load(&s_blades);
        if (blades != blades_now) {
            blades_now = blades;
            vibe_dig_set_blades(&s_g, (uint8_t)blades);
        }
        const unsigned rpm = atomic_load(&s_rpm);
        if (rpm != rpm_now) {
            rpm_now = rpm;
            vibe_dig_set_rpm(&s_g, rpm);
        }
        if (!woke && rd(ADXL345_DEVID) != ADXL345_ID) {
            atomic_store(&s_sensor, RCNODE_SENSOR_OFFLINE);
            continue;
        }
        uint32_t mn = 0u;
        uint64_t mt = 0u;
        portENTER_CRITICAL(&s_isr_mux);
        const bool mark = adxl345_marks_take(&s_marks, &mn, &mt);
        portEXIT_CRITICAL(&s_isr_mux);
        if (mark && vibe_dig_mark(&s_g, mn, mt) == VIBE_CLOCK_GAP) {
            atomic_fetch_add(&s_errors, 1u);
            atomic_fetch_add(&s_resets, 1u);
        }
        atomic_fetch_add(&s_samples, drain());
        atomic_store(&s_odr_mhz, vibe_dig_odr_mhz(&s_g));
        atomic_store(&s_peak_snr, s_g.peak.found ? s_g.peak.snr : 0u);
    }
    (void)wr(ADXL345_POWER_CTL, 0u);
    atomic_store(&s_stopped, true);
    vTaskSuspend(NULL);
}

/**
 * @brief The mean of BAL_ST_N samples of each axis, in bypass mode.
 *
 * @param m Receives the three means, counts.
 */
static void mean_xyz(int32_t m[3])
{
    int32_t s[3] = { 0, 0, 0 };
    for (unsigned i = 0; i < BAL_ST_N; ++i) {
        esp_rom_delay_us(400u);     /* over one sample at 3,200Hz */
        int16_t v[3];
        rd_xyz(v);
        for (unsigned k = 0; k < 3u; ++k) {
            s[k] += v[k];
        }
    }
    for (unsigned k = 0; k < 3u; ++k) {
        m[k] = s[k] / (int32_t)BAL_ST_N;
    }
}

/** @brief The self-test (Rev. G "Self-Test"): 3,200Hz, normal power. */
static void self_test(void)
{
    const uint8_t fmt = ADXL345_FULL_RES | ADXL345_RANGE_16G;
    (void)wr(ADXL345_POWER_CTL, 0u);
    (void)wr(ADXL345_FIFO_CTL, 0u);
    (void)wr(ADXL345_DATA_FORMAT, fmt);
    (void)wr(ADXL345_BW_RATE, ADXL345_RATE_3200);
    (void)wr(ADXL345_POWER_CTL, ADXL345_MEASURE);
    vTaskDelay(pdMS_TO_TICKS(5));
    int32_t off[3];
    int32_t on[3];
    mean_xyz(off);
    (void)wr(ADXL345_DATA_FORMAT, fmt | ADXL345_SELF_TEST);
    vTaskDelay(pdMS_TO_TICKS(5));   /* over 4 x 1/3,200Hz */
    mean_xyz(on);
    (void)wr(ADXL345_DATA_FORMAT, fmt);
    s_selftest = adxl345_selftest_ok(on[0] - off[0], on[1] - off[1], on[2] - off[2]) ? 1 : 0;
    ESP_LOGI(NODE_TAG, "bal: ADXL345 self-test %s: X %ld, Y %ld, Z %ld counts",
             s_selftest ? "pass" : "fail", (long)(on[0] - off[0]),
             (long)(on[1] - off[1]), (long)(on[2] - off[2]));
}

bool node_b345_probe(void)
{
    const spi_bus_config_t bus = {
        .mosi_io_num = BAL_MOSI_GPIO,
        .miso_io_num = BAL_MISO_GPIO,
        .sclk_io_num = BAL_SCLK_GPIO,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 16,
    };
    const spi_device_interface_config_t dev = {
        .mode = 3,
        .clock_speed_hz = BAL_SPI_HZ,
        .spics_io_num = BAL_CS_GPIO,
        .queue_size = 1,
    };
    if (spi_bus_initialize(BAL_HOST, &bus, SPI_DMA_DISABLED) != ESP_OK) {
        return false;
    }
    if (spi_bus_add_device(BAL_HOST, &dev, &s_dev) != ESP_OK) {
        (void)spi_bus_free(BAL_HOST);
        return false;
    }
    (void)gpio_pullup_en(BAL_MISO_GPIO);
    const uint8_t id = rd(ADXL345_DEVID);
    if (id == ADXL345_ID) {
        return true;
    }
    (void)spi_bus_remove_device(s_dev);
    s_dev = NULL;
    (void)spi_bus_free(BAL_HOST);
    static const int pins[] = { BAL_CS_GPIO, BAL_SCLK_GPIO, BAL_MOSI_GPIO, BAL_MISO_GPIO };
    for (unsigned k = 0; k < sizeof pins / sizeof pins[0]; ++k) {
        (void)gpio_reset_pin(pins[k]);
    }
    return false;
}

/** @brief The self-test, the set-up, INT1 and the task. */
static void b345_start(void)
{
    self_test();
    const adxl345_write_t *w = adxl345_setup();
    for (unsigned k = 0; k < ADXL345_SETUP_N; ++k) {
        if (!wr(w[k].reg, w[k].val)) {
            ESP_LOGE(NODE_TAG, "bal: ADXL345 set-up refused at 0x%02x", w[k].reg);
            atomic_store(&s_sensor, RCNODE_SENSOR_REFUSED);
            return;
        }
    }
    vibe_dig_cfg_t cfg;
    vibe_dig_cfg_default(&cfg);
    vibe_dig_init(&s_g, &cfg, on_report, NULL);
    adxl345_marks_init(&s_marks);
    const gpio_config_t io = {
        .pin_bit_mask = 1ull << BAL_INT_GPIO,
        .mode = GPIO_MODE_INPUT,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_POSEDGE,
    };
    const esp_err_t isr = gpio_install_isr_service(0);
    if (gpio_config(&io) != ESP_OK || (isr != ESP_OK && isr != ESP_ERR_INVALID_STATE)
        || xTaskCreate(b345_task, "b345", 4096, NULL, 6, &s_task) != pdPASS
        || gpio_isr_handler_add(BAL_INT_GPIO, on_int1, NULL) != ESP_OK) {
        ESP_LOGE(NODE_TAG, "bal: ADXL345 interrupt or task not started");
        atomic_store(&s_sensor, RCNODE_SENSOR_REFUSED);
        return;
    }
    /* A watermark already high gives no edge: the first wake drains it. */
    xTaskNotifyGive(s_task);
    ESP_LOGI(NODE_TAG, "bal: ADXL345 at %uHz, 3.9mg a count, +-16g, no index",
             (unsigned)ADXL345_ODR_HZ);
}

/**
 * @brief BLADES and RPM for the path; RUN changes nothing here.
 *
 * @param c The write.
 */
static void b345_control(const rcnode_ctl_t *c)
{
    if (c->op == RCNODE_OP_BLADES) {
        atomic_store(&s_blades, c->blades);
    } else if (c->op == RCNODE_OP_RPM) {
        atomic_store(&s_rpm, c->rpm);
    }
}

/**
 * @brief The sensor's state and the counters.
 *
 * @param s The status.
 */
static void b345_status(rcnode_status_t *s)
{
    s->sensor = (uint8_t)atomic_load(&s_sensor);
    s->errors = (uint16_t)atomic_load(&s_errors);
    s->resets = (uint16_t)atomic_load(&s_resets);
    if (s->sensor == RCNODE_SENSOR_ONLINE) {
        s->flags |= RCNODE_ST_SENSOR;
    }
}

/**
 * @brief No role part in INFO: the 4 bytes stay 0, as on the analogue node.
 *
 * @param i The info.
 */
static void b345_info(rcnode_info_t *i)
{
    (void)i;
}

/**
 * @brief The role's part of the console line.
 *
 * @param buf The buffer.
 * @param n   Its size.
 */
static void b345_line(char *buf, size_t n)
{
    static unsigned s_prev_samples;
    static unsigned s_prev_reps;
    const unsigned smp = atomic_load(&s_samples);
    const unsigned reps = atomic_load(&s_reports);
    vibe_report_t r;
    taskENTER_CRITICAL(&s_last_mux);
    r = s_last;
    taskEXIT_CRITICAL(&s_last_mux);
    const unsigned odr = atomic_load(&s_odr_mhz);
    snprintf(buf, n, "%u rep/s, adxl %u/s, odr %u.%03uHz, %urpm, peak %u, 1x %umg, "
             "2x %umg, blade %umg (%u), rms %umg, panel %urpm, flags 0x%04x, "
             "self-test %s",
             reps - s_prev_reps, smp - s_prev_samples, odr / 1000u, odr % 1000u,
             (unsigned)((r.rpm_x10 + 5u) / 10u), atomic_load(&s_peak_snr),
             (unsigned)to_mg(r.mag_ug[VIBE_H_1X]),
             (unsigned)to_mg(r.mag_ug[VIBE_H_2X]),
             (unsigned)to_mg(r.mag_ug[VIBE_H_BLADE]), atomic_load(&s_blades),
             (unsigned)to_mg(r.rms_ug), atomic_load(&s_rpm), (unsigned)r.flags,
             s_selftest < 0 ? "not run" : (s_selftest ? "pass" : "fail"));
    s_prev_samples = smp;
    s_prev_reps = reps;
}

/** @brief Nothing holds the node awake but the link and the console.
 *  @return always false. */
static bool b345_busy(void)
{
    return false;
}

/** @brief The task stopped, the part in standby. */
static void b345_sleep(void)
{
    if (s_task != NULL) {
        atomic_store(&s_stop, true);
        xTaskNotifyGive(s_task);
        for (unsigned k = 0; k < 30u && !atomic_load(&s_stopped); ++k) {
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    } else if (s_dev != NULL) {
        (void)wr(ADXL345_POWER_CTL, 0u);
    }
}

/**
 * @brief Not called: a balance node has no timer wake.
 *
 * @param vbus_uv Receives 0.
 * @return always false.
 */
static bool b345_wake(int32_t *vbus_uv)
{
    *vbus_uv = 0;
    return false;
}

const node_role_t node_b345_role = {
    .role    = RCNODE_ROLE_BALANCE,
    .word    = "bal",
    .timer_wake = false,
    .start   = b345_start,
    .control = b345_control,
    .status  = b345_status,
    .info    = b345_info,
    .line    = b345_line,
    .busy    = b345_busy,
    .sleep   = b345_sleep,
    .wake    = b345_wake,
};
