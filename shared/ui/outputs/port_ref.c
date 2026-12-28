/**
 * @file
 * @brief Port references and their names; see port_ref.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "port_ref.h"
#include "port_ref_test.h"

#include <stdio.h>
#include <string.h>

#include "out_bind.h"
#include "port_name.h"
#include "ui_pinlist.h"
#include "ui_text.h"

bool port_ref_node(unsigned k, port_ref_t *out)
{
    if (out == NULL || k < 1u || k > PORT_REF_NODE_PORTS) {
        return false;
    }
    out->iomcu = (uint8_t)PORT_IOMCU_NODE;
    out->kind = (uint8_t)PORT_KIND_NODE_S;
    out->index = (uint8_t)k;
    return true;
}

bool port_ref_valid(const port_ref_t *r)
{
    if (r == NULL) {
        return false;
    }
    if (r->iomcu == (uint8_t)PORT_IOMCU_NODE) {
        return r->kind == (uint8_t)PORT_KIND_NODE_S && r->index >= 1u
               && r->index <= PORT_REF_NODE_PORTS;
    }
    if (r->iomcu != (uint8_t)PORT_IOMCU_LOCAL) {
        return false;
    }
    if (r->kind == (uint8_t)PORT_KIND_OUTPUT) {
        return r->index < UI_PINLIST_PINS || r->index == PORT_REF_NO_GPIO;
    }
    return r->kind == (uint8_t)PORT_KIND_PROG && r->index >= 1u
           && r->index <= PORT_REF_PROG_PORTS;
}

bool port_ref_from_target(int target, port_ref_t *out)
{
    if (out == NULL) {
        return false;
    }
    if (target >= PORT_REF_TARGET_NODE_FIRST
        && target <= PORT_REF_TARGET_NODE_LAST) {
        return port_ref_node(
            (unsigned)(target - PORT_REF_TARGET_NODE_FIRST + 1), out);
    }
    if (target < 0 || target > (int)PORT_REF_PROG_PORTS) {
        return false;
    }
    out->iomcu = (uint8_t)PORT_IOMCU_LOCAL;
    out->kind = (uint8_t)((target == 0) ? PORT_KIND_OUTPUT : PORT_KIND_PROG);
    out->index = (uint8_t)((target == 0) ? (int)PORT_REF_NO_GPIO : target);
    return true;
}

int port_ref_to_target(const port_ref_t *r)
{
    if (!port_ref_valid(r)) {
        return -1;
    }
    switch (r->kind) {
    case PORT_KIND_NODE_S:
        return PORT_REF_TARGET_NODE_FIRST + (int)r->index - 1;
    case PORT_KIND_PROG:
        return (int)r->index;
    default:
        return (r->index == PORT_REF_NO_GPIO) ? 0 : -1;
    }
}

unsigned port_ref_target_node(int target)
{
    port_ref_t r;
    return (port_ref_from_target(target, &r)
            && r.kind == (uint8_t)PORT_KIND_NODE_S)
               ? r.index
               : 0u;
}

uint8_t port_ref_node_gpio(uint8_t board, unsigned k)
{
    if ((board != (uint8_t)OUTBIND_BOARD_RSN
         && board != (uint8_t)OUTBIND_BOARD_RSN9)
        || k < 1u || k > PORT_REF_NODE_PORTS) {
        return PORT_REF_NO_GPIO;
    }
    const outbind_roles_t *roles = outbind_roles(board);
    if (roles == NULL || k > OUTBIND_FIXED_OUTS) {
        return PORT_REF_NO_GPIO;
    }
    return roles->out[k - 1u];
}

/**
 * @brief snprintf()'s length cut to what @p size holds.
 * @param n    snprintf()'s return
 * @param size the buffer's bytes
 * @return the characters written
 */
static size_t written(int n, size_t size)
{
    if (n <= 0 || size == 0u) {
        return 0u;
    }
    return ((size_t)n < size) ? (size_t)n : size - 1u;
}

size_t port_ref_compact(const port_ref_t *r, char *out, size_t size)
{
    if (out == NULL || size == 0u) {
        return 0u;
    }
    out[0] = '\0';
    if (!port_ref_valid(r)) {
        return 0u;
    }
    switch (r->kind) {
    case PORT_KIND_NODE_S:
        return written(snprintf(out, size, TR(PREF_NODE), (unsigned)r->index),
                       size);
    case PORT_KIND_PROG:
        port_name_bench_port(r->index, PORT_NAME_NO_PIN, PORT_NAME_PORT, out, size);
        return strlen(out);
    default:
        return port_name_bench_pin(r->index, out, size);
    }
}

size_t port_ref_full(const port_ref_t *r, uint8_t board, char *out,
                     size_t size)
{
    if (out == NULL || size == 0u) {
        return 0u;
    }
    if (!port_ref_valid(r) || r->kind != (uint8_t)PORT_KIND_NODE_S) {
        return port_ref_compact(r, out, size);
    }
    const uint8_t gpio = port_ref_node_gpio(board, r->index);
    if (gpio == PORT_REF_NO_GPIO) {
        return written(snprintf(out, size, TR(PREF_NODE_FULL_NOPIN),
                                (unsigned)r->index),
                       size);
    }
    return written(snprintf(out, size, TR(PREF_NODE_FULL),
                            (unsigned)r->index, (unsigned)gpio),
                   size);
}

/** @brief The most names port_ref_list() writes: 64 pins and 9 ports. */
#define LIST_NAMES (UI_PINLIST_PINS + PORT_REF_NODE_PORTS)

/**
 * @brief Name @p i of the list: local pins lowest first, then node ports.
 * @param pins local pins @param node node ports
 * @param i    the name's place, 0 first
 * @param out  receives it @param size its bytes
 * @return its length; 0 past the last
 */
static size_t name_at(uint64_t pins, uint16_t node, unsigned i, char *out,
                      size_t size)
{
    unsigned seen = 0u;
    for (unsigned g = 0u; g < UI_PINLIST_PINS; ++g) {
        if (((pins >> g) & 1u) != 0u && seen++ == i) {
            return port_name_bench_pin((uint8_t)g, out, size);
        }
    }
    for (unsigned k = 1u; k <= PORT_REF_NODE_PORTS; ++k) {
        port_ref_t r;
        if (((node >> (k - 1u)) & 1u) != 0u && seen++ == i
            && port_ref_node(k, &r)) {
            return port_ref_compact(&r, out, size);
        }
    }
    return 0u;
}

/**
 * @brief The decimal digits of @p v.
 * @param v the number @return its digits, 1 for 0
 */
static unsigned digits(unsigned v)
{
    unsigned d = 1u;
    while (v >= 10u) {
        v /= 10u;
        ++d;
    }
    return d;
}

size_t port_ref_list(char *out, size_t size, const char *protocol,
                     uint64_t pins, uint16_t node, unsigned cells)
{
    if (out == NULL || size == 0u) {
        return 0u;
    }
    out[0] = '\0';
    if (protocol == NULL) {
        protocol = "";
    }
    const unsigned limit = (cells < size - 1u) ? cells : (unsigned)(size - 1u);
    size_t len = strlen(protocol);
    if (len > limit) {
        len = limit;
    }
    memcpy(out, protocol, len);
    out[len] = '\0';
    node &= (uint16_t)((1u << PORT_REF_NODE_PORTS) - 1u);
    const unsigned total = ui_pinlist_count(pins) + ui_pinlist_count(node);
    /* The most leading names whose text, plus " +N" for the rest, fits. */
    unsigned best = 0u;
    size_t width = len;
    char name[32];
    for (unsigned i = 0u; i < total && i < LIST_NAMES; ++i) {
        width += ((width > 0u) ? 1u : 0u)
                 + name_at(pins, node, i, name, sizeof(name));
        const unsigned left = total - i - 1u;
        const size_t need =
            width + ((left == 0u) ? 0u : 1u + 1u + digits(left));
        if (need > limit) {
            break;
        }
        best = i + 1u;
    }
    if (best == 0u) {
        return len;     /* the protocol alone: no name and its count fit */
    }
    for (unsigned i = 0u; i < best; ++i) {
        const size_t n = name_at(pins, node, i, name, sizeof(name));
        len += written(snprintf(out + len, size - len, "%s%.*s",
                                (len > 0u) ? " " : "", (int)n, name),
                       size - len);
    }
    if (best < total) {
        len += written(snprintf(out + len, size - len, " +%u", total - best),
                       size - len);
    }
    return len;
}
