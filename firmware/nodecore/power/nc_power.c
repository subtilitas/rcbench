/**
 * @file nc_power.c
 * @brief The node core's cell read and power latch (nc_power.h), from the
 *        node's node_bat.c and the M5 Dial's dial_power.c.
 *
 * The cell reaches its ADC pin through the board's divider: 2 on the
 * C6-Zero (200kΩ over 200kΩ), the ES3C28P and the K518, 3 on the
 * Waveshare 1.85 and 1.69.  ADC1 at the board's NC_BAT_ATTEN (12dB, on the
 * 1.69 6dB) with ESP-IDF's curve-fitting calibration; 16 samples a reading.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nc_power.h"

#include <stddef.h>

#include "driver/gpio.h"
#include "esp_log.h"
#include "ncore_policy.h"

#if NC_PIN_BAT >= 0
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

/** @brief The log's tag. */
static const char *TAG = "node";

static adc_oneshot_unit_handle_t s_unit;   /**< ADC1 */
static adc_cali_handle_t         s_cali;   /**< the calibration */
static adc_channel_t             s_chan;   /**< the pin's channel */
/** @brief One reading at a time: a second task's adc_oneshot_read() on the
 *         claimed unit fails at once. @{ */
static StaticSemaphore_t s_lock_mem;
static SemaphoreHandle_t s_lock;   /**< the mutex; NULL before the set-up */
/** @} */

void nc_bat_init(void)
{
    if (s_unit != NULL) {
        return;   /* set up already: a second unit on the pin fails */
    }
    if (s_lock == NULL) {
        s_lock = xSemaphoreCreateMutexStatic(&s_lock_mem);
    }
    adc_unit_t unit;
    if (adc_oneshot_io_to_channel(NC_PIN_BAT, &unit, &s_chan) != ESP_OK) {
        ESP_LOGE(TAG, "bat: GPIO%d has no ADC channel", NC_PIN_BAT);
        return;
    }
    const adc_oneshot_unit_init_cfg_t uc = { .unit_id = unit };
    if (adc_oneshot_new_unit(&uc, &s_unit) != ESP_OK) {
        s_unit = NULL;
        return;
    }
    const adc_oneshot_chan_cfg_t cc = {
        .atten    = NC_BAT_ATTEN,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    (void)adc_oneshot_config_channel(s_unit, s_chan, &cc);
    const adc_cali_curve_fitting_config_t kc = {
        .unit_id  = unit,
        .chan     = s_chan,
        .atten    = NC_BAT_ATTEN,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    if (adc_cali_create_scheme_curve_fitting(&kc, &s_cali) != ESP_OK) {
        s_cali = NULL;
        ESP_LOGW(TAG, "bat: no ADC calibration");
    }
}

/**
 * @brief The samples of one reading; the caller holds s_lock.
 * @return the cell, mV; NCORE_BAT_ERR when a sample failed
 */
static uint16_t read_samples(void)
{
    uint32_t sum = 0u;
    for (unsigned k = 0; k < NC_BAT_SAMPLES; ++k) {
        int raw = 0;
        int mv = 0;
        if (adc_oneshot_read(s_unit, s_chan, &raw) != ESP_OK
            || adc_cali_raw_to_voltage(s_cali, raw, &mv) != ESP_OK) {
            return NCORE_BAT_ERR;
        }
        sum += (uint32_t)(mv < 0 ? 0 : mv);
    }
    return ncore_bat_mv(sum, NC_BAT_DIVIDER, NC_BAT_SAMPLES);
}

uint16_t nc_bat_read(void)
{
    if (s_unit == NULL || s_cali == NULL) {
        return NCORE_BAT_ERR;
    }
    (void)xSemaphoreTake(s_lock, portMAX_DELAY);
    const uint16_t mv = read_samples();
    (void)xSemaphoreGive(s_lock);
    return mv;
}
#else
void nc_bat_init(void)
{
}

uint16_t nc_bat_read(void)
{
    return NCORE_BAT_ERR;
}
#endif

void nc_power_hold(void)
{
#if NC_BOARD_LATCH
    const gpio_config_t io = {
        .pin_bit_mask = 1ULL << NC_PIN_HOLD,
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_set_level(NC_PIN_HOLD, 1);
    gpio_config(&io);
    gpio_set_level(NC_PIN_HOLD, 1);
#endif
}

void nc_power_release(void)
{
#if NC_BOARD_LATCH
    gpio_set_level(NC_PIN_HOLD, 0);
#endif
}
