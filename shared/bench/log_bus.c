/**
 * @file
 * @brief The telemetry sensor's columns of a bench file, see log_bus.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "log_bus.h"

#include <stdio.h>

const char *log_bus_head(unsigned col)
{
    static const char *const k_head[LOG_BUS_COLS] = {
        "bus sensor voltage (V)", "bus sensor current (A)",
        "bus sensor age (ms)", "bus sensor interval (ms)",
    };

    return col < LOG_BUS_COLS ? k_head[col] : "";
}

bool log_bus_cells(char *line, size_t cap, int *n, char sep,
                   const bustel_feed_t *row)
{
    char v[16] = "";
    char a[16] = "";
    char age[8] = "";
    char iv[8] = "";

    if (line == NULL || n == NULL || *n < 0 || (size_t)*n >= cap) {
        return false;
    }
    if (row != NULL && row->volt_ok) {
        (void)snprintf(v, sizeof(v), "%.2f", (double)row->volts);
    }
    if (row != NULL && row->curr_ok) {
        (void)snprintf(a, sizeof(a), "%.2f", (double)row->amps);
    }
    if (row != NULL && (row->volt_ok || row->curr_ok)) {
        (void)snprintf(age, sizeof(age), "%u", (unsigned)row->age_ms);
        if (row->iv_n > 0u) {
            (void)snprintf(iv, sizeof(iv), "%u", (unsigned)row->iv_mean);
        }
    }
    const int k = snprintf(line + *n, cap - (size_t)*n, "%c%s%c%s%c%s%c%s",
                           sep, v, sep, a, sep, age, sep, iv);
    if (k < 0 || (size_t)k >= cap - (size_t)*n) {
        return false;
    }
    *n += k;
    return true;
}
