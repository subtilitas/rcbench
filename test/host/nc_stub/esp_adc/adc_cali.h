/**
 * @file
 * @brief A stand-in for ESP-IDF, as far as test_nc_glue needs it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
typedef void *adc_cali_handle_t;
int adc_cali_raw_to_voltage(adc_cali_handle_t c, int raw, int *mv);
