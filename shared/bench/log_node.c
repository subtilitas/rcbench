/**
 * @file
 * @brief The servo node's columns of a bench file, see log_node.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "log_node.h"

#include <stdio.h>

unsigned log_node_cols(uint16_t ports)
{
    unsigned k = 0u;
    for (unsigned p = 0u; p < LOG_NODE_PORTS; ++p) {
        k += ((unsigned)ports >> p) & 1u;
    }
    return (k == 0u) ? 0u : 1u + 3u * k;
}

bool log_node_head(uint16_t ports, unsigned col, char *out, size_t cap)
{
    if (out == NULL || cap == 0u) {
        return false;
    }
    out[0] = '\0';
    if (col >= log_node_cols(ports)) {
        return false;
    }
    if (col == 0u) {
        (void)snprintf(out, cap, "%s", LOG_NODE_WINDOW_HEAD);
        return true;
    }
    static const char *const k_what[3] = { "current (A)", "max (A)",
                                           "voltage (V)" };
    unsigned group = (col - 1u) / 3u;
    for (unsigned p = 0u; p < LOG_NODE_PORTS; ++p) {
        if ((((unsigned)ports >> p) & 1u) == 0u) {
            continue;
        }
        if (group == 0u) {
            (void)snprintf(out, cap, "node s%u %s", p + 1u,
                           k_what[(col - 1u) % 3u]);
            return true;
        }
        --group;
    }
    return false;   /* not reached: col is below log_node_cols() */
}

/**
 * @brief One cell: the separator, then @p v to 3 decimals when @p present.
 * @param line The row text.  @param cap Its size.
 * @param n The length so far; updated.  @param sep The separator.
 * @param present Whether a value goes in.  @param v The value.
 * @param decimals Digits after the point.
 * @return true when it fits.
 */
static bool put_cell(char *line, size_t cap, int *n, char sep, bool present,
                     float v, int decimals)
{
    if (*n < 0 || (size_t)*n + 2u >= cap) {
        return false;
    }
    line[(*n)++] = sep;
    if (!present) {
        return true;
    }
    const int k = snprintf(line + *n, cap - (size_t)*n, "%.*f", decimals,
                           (double)v);
    if (k < 0 || (size_t)*n + (size_t)k >= cap) {
        return false;
    }
    *n += k;
    return true;
}

bool log_node_cells(char *line, size_t cap, int *n, char sep, uint16_t ports,
                    const log_node_t *row)
{
    if (line == NULL || n == NULL) {
        return false;
    }
    if (log_node_cols(ports) == 0u) {
        return true;
    }
    const bool have = row != NULL && row->have;
    bool fits = put_cell(line, cap, n, sep, have,
                         have ? (float)row->swin : 0.0f, 0);
    for (unsigned p = 0u; p < LOG_NODE_PORTS && fits; ++p) {
        if ((((unsigned)ports >> p) & 1u) == 0u) {
            continue;
        }
        const uint16_t bit = (uint16_t)(1u << p);
        const bool i = have && (row->have_i & bit) != 0u;
        const bool v = have && (row->have_v & bit) != 0u;
        fits = put_cell(line, cap, n, sep, i,
                        i ? (float)row->mean_ma[p] / 1000.0f : 0.0f, 3)
               && put_cell(line, cap, n, sep, i,
                           i ? (float)row->max_ma[p] / 1000.0f : 0.0f, 3)
               && put_cell(line, cap, n, sep, v,
                           v ? (float)row->mean_mv[p] / 1000.0f : 0.0f, 3);
    }
    return fits;
}
