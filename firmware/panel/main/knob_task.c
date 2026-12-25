/**
 * @file knob_task.c
 * @brief The knob's I2C bus, its sensor's registration and the task that
 *        polls it.
 *
 * SPDX-License-Identifier: MIT
 */

#include "knob_task.h"

#include <stdatomic.h>
#include <stddef.h>

#include "board_pins.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "knob.h"

static const char *TAG = "knob";  /**< ESP-IDF log tag. */

/**
 * @brief The longest one transaction waits, in milliseconds.
 *
 * The bus is the knob's alone, so a transaction waits for nothing else.
 * The three transactions of one poll take about 0.3ms at 400kHz.  A
 * failed one costs more: the driver resets the controller and clears the
 * bus, which waits up to 50ms (I2C_CLR_BUS_TIMEOUT_MS) while SDA is held
 * low.
 */
#define KNOB_I2C_TIMEOUT_MS 5

static atomic_bool s_on;  /**< Whether the sensor is polled. */
/** @brief Steps turned since the last knob_task_take(). */
static atomic_int  s_steps;
/** @brief The last poll was answered (knob_task_answers()); the task's. */
static atomic_bool s_answers;
/** @brief The knob's own bus; NULL when it did not come up. */
static i2c_master_bus_handle_t s_bus;
static i2c_master_dev_handle_t s_dev;  /**< The sensor's device on s_bus. */
/**
 * @brief Written by knob_task_attach() before the task exists, then the
 *        task's.
 */
static knob_t s_knob;

/**
 * @brief One register per transaction, Angle[13:6] at 0x03 first and
 *        Angle[5:0] at 0x04 second, as the MT6701 datasheet's figure 20 reads
 *        them, then 0x03 again to catch a high byte that moved in between
 *        (knob.h).
 * @param reg the register, 0x03 or 0x04
 * @param byte receives its value
 * @return true when the sensor answered within KNOB_I2C_TIMEOUT_MS (5ms)
 */
static bool knob_read(uint8_t reg, uint8_t *byte)
{
    return i2c_master_transmit_receive(s_dev, &reg, 1, byte, 1,
                                       KNOB_I2C_TIMEOUT_MS) == ESP_OK;
}

/**
 * @brief The polling task: one poll every KNOB_POLL_MS while the sensor
 *        answers, every KNOB_POLL_IDLE_MS while it does not or the setting
 *        is off.
 *
 * Logs one line when the sensor first answers and one when it stops
 * answering after that: a change, not a poll.
 *
 * @param arg Unused.
 */
static void knob_task(void *arg)
{
    (void)arg;
    knob_reset(&s_knob);
    uint32_t period_ms = KNOB_POLL_IDLE_MS;
    bool found = false;     /* the last poll's answer, for the log lines */

    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(period_ms));
        if (!atomic_load(&s_on)) {
            knob_reset(&s_knob);
            period_ms = KNOB_POLL_IDLE_MS;
            found = false;
            atomic_store(&s_answers, false);
            continue;
        }
        uint8_t bytes[KNOB_POLL_READS] = { 0 };
        const int addr = knob_poll_addr(&s_knob);
        bool answered = addr >= 0;
        /* No reference: an unlogged probe first, so a missing sensor costs
         * one address byte a poll and no driver error lines. */
        if (answered && knob_poll_probe_first(&s_knob)) {
            answered = i2c_master_probe(s_bus, (uint16_t)addr,
                                        KNOB_I2C_TIMEOUT_MS) == ESP_OK;
        }
        for (int i = 0; answered && i < KNOB_POLL_READS; ++i) {
            answered = knob_read(knob_poll_regs[i], &bytes[i]);
        }
        const int d = knob_poll_done(&s_knob, answered, bytes);
        atomic_store(&s_answers, answered);
        if (d != 0) {
            atomic_fetch_add(&s_steps, d);
        }
        if (answered != found) {
            found = answered;
            if (found) {
                ESP_LOGI(TAG, "found at 0x%02x on I2C%d (GPIO%d/%d)",
                         (unsigned)addr, (int)BOARD_KNOB_I2C_PORT,
                         (int)BOARD_KNOB_PIN_SDA, (int)BOARD_KNOB_PIN_SCL);
            } else {
                ESP_LOGI(TAG, "lost at 0x%02x on I2C%d (GPIO%d/%d)",
                         (unsigned)addr, (int)BOARD_KNOB_I2C_PORT,
                         (int)BOARD_KNOB_PIN_SDA, (int)BOARD_KNOB_PIN_SCL);
            }
        }
        /* A sensor that does not answer backs off to the idle period. */
        period_ms = answered ? KNOB_POLL_MS : KNOB_POLL_IDLE_MS;
    }
}

void knob_task_attach(void)
{
    /*
     * The knob's own controller on BOARD_KNOB_PIN_SDA and _SCL, with the
     * internal pull-ups.  The bus and the device handle are made once and
     * stay; the setting only gates the polling.  knob_attach() refuses an
     * address of panel_i2c.h's table, and the host tests hold it.
     * Registering sends nothing.
     */
    if (!knob_attach(&s_knob, KNOB_I2C_ADDR)) {
        ESP_LOGE(TAG, "0x%02x refused; knob off", KNOB_I2C_ADDR);
        return;
    }
    const i2c_master_bus_config_t bus_cfg = {
        .i2c_port = BOARD_KNOB_I2C_PORT,
        .sda_io_num = BOARD_KNOB_PIN_SDA,
        .scl_io_num = BOARD_KNOB_PIN_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    if (i2c_new_master_bus(&bus_cfg, &s_bus) != ESP_OK) {
        s_bus = NULL;
        ESP_LOGE(TAG, "bus on GPIO%d/%d not set up; knob off",
                 (int)BOARD_KNOB_PIN_SDA, (int)BOARD_KNOB_PIN_SCL);
        return;
    }
    const i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = KNOB_I2C_ADDR,
        .scl_speed_hz = BOARD_KNOB_I2C_FREQ_HZ,
    };
    if (i2c_master_bus_add_device(s_bus, &dev_cfg, &s_dev) != ESP_OK) {
        s_dev = NULL;
        ESP_LOGE(TAG, "sensor not registered on the bus");
    }
}

void knob_task_start(void)
{
    if (s_dev == NULL) {
        return;     /* nothing to poll; the knob stays inert */
    }
    /*
     * Core 0 beside the renderer, below it in nothing it needs: 10ms polls
     * of about 0.2ms each.  Priority 2, under the card task's 3, and not on
     * core 1 where the control task owns the deadlines.  Stack 3072 bytes:
     * the task's deepest chain is the I2C driver's transaction.
     */
    if (xTaskCreatePinnedToCore(knob_task, "knob", 3072, NULL, 2, NULL, 0)
        != pdPASS) {
        ESP_LOGE(TAG, "task not created");
    }
}

void knob_task_set_enabled(bool on)
{
    atomic_store(&s_on, on);
}

int knob_task_take(void)
{
    return atomic_exchange(&s_steps, 0);
}

bool knob_task_answers(void)
{
    return atomic_load(&s_answers);
}
