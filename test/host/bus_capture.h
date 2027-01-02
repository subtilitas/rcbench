/**
 * @file
 * @brief Reads a recorded or made telemetry wire: the files
 *        fixtures/bustel_<bus>_<sensor>.txt that tools/bus_capture.py writes.
 *
 * Include it after greatest.h, once per suite.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef BUS_CAPTURE_H
#define BUS_CAPTURE_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define BUS_CAPTURE_MAX 4096u

/* One character of the wire. */
typedef struct {
    uint32_t us;        /* its start bit, after the first character's */
    uint16_t value;
    bool     parity;    /* the parity bit is wrong */
    bool     framing;   /* the stop bit is low */
} bus_char_t;

static bus_char_t g_cap[BUS_CAPTURE_MAX];
static unsigned   g_cap_n;

/* False for a file that is missing, empty, longer than g_cap or broken. */
static bool bus_capture_read(const char *path)
{
    char line[80];
    FILE *f = fopen(path, "r");

    g_cap_n = 0u;
    if (f == NULL) {
        return false;
    }
    while (fgets(line, sizeof(line), f) != NULL) {
        unsigned us;
        unsigned value;
        char flag[2] = { 0 };
        char more[2] = { 0 };

        if (line[0] == '#') {
            continue;
        }
        if (g_cap_n == BUS_CAPTURE_MAX
            || sscanf(line, "%u %x %1[PF] %1[PF]", &us, &value, &flag[0],
                      &more[0]) < 2) {
            fclose(f);
            return false;
        }
        g_cap[g_cap_n++] = (bus_char_t){
            .us = us,
            .value = (uint16_t)value,
            .parity = flag[0] == 'P',
            .framing = flag[0] == 'F' || more[0] == 'F',
        };
    }
    fclose(f);
    return g_cap_n > 0u;
}

#endif /* BUS_CAPTURE_H */
