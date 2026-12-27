/**
 * @file
 * @brief A stand-in for ESP-IDF, as far as test_nc_glue needs it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
#include "esp_adc/adc_cali.h"
typedef struct {
    int unit_id;
    int chan;
    int atten;
    int bitwidth;
} adc_cali_curve_fitting_config_t;
int adc_cali_create_scheme_curve_fitting(
    const adc_cali_curve_fitting_config_t *k, adc_cali_handle_t *c);
