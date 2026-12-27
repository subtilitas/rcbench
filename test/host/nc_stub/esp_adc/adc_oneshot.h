/**
 * @file
 * @brief A stand-in for ESP-IDF, as far as test_nc_glue needs it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
#define ESP_OK 0
#define ADC_ATTEN_DB_6 2
#define ADC_BITWIDTH_DEFAULT 0
typedef void *adc_oneshot_unit_handle_t;
typedef int adc_channel_t;
typedef int adc_unit_t;
typedef struct {
    int unit_id;
} adc_oneshot_unit_init_cfg_t;
typedef struct {
    int atten;
    int bitwidth;
} adc_oneshot_chan_cfg_t;
int adc_oneshot_io_to_channel(int io, adc_unit_t *unit, adc_channel_t *ch);
int adc_oneshot_new_unit(const adc_oneshot_unit_init_cfg_t *c,
                         adc_oneshot_unit_handle_t *u);
int adc_oneshot_config_channel(adc_oneshot_unit_handle_t u, adc_channel_t ch,
                               const adc_oneshot_chan_cfg_t *c);
int adc_oneshot_read(adc_oneshot_unit_handle_t u, adc_channel_t ch,
                     int *raw);
