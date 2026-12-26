/**
 * @file node_temp.c
 * @brief The display node's 8 TMP1075 sensors (node_temp.h).
 *
 * The tile order (decision D9).  The order of the tiles follows the rpn2
 * schematic's temperature sheet, which is not read yet: the table below is
 * the mock-up's order (rpn-gui 2026-12-01) on the addresses in turn.  The
 * board check B5 compares each place with its tile; a change is this
 * table alone.
 *
 * | Tile | Name  | Address | Place on rpn2 |
 * |------|-------|---------|---------------|
 * | 0    | IN+   | 0x48    | unknown       |
 * | 1    | IN-   | 0x49    | unknown       |
 * | 2    | OUT+  | 0x4A    | unknown       |
 * | 3    | OUT-  | 0x4B    | unknown       |
 * | 4    | SHUNT | 0x4C    | unknown       |
 * | 5    | FET   | 0x4D    | unknown       |
 * | 6    | BAND  | 0x4E    | unknown       |
 * | 7    | BUCK  | 0x4F    | unknown       |
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_temp.h"

#include <string.h>

#include "node_text.h"
#include "tmp1075.h"

/** @brief A tile's name and address. */
typedef struct {
    ns_text_t   name;  /**< the tile's text */
    uint8_t     addr;  /**< the sensor's address */
} tile_t;

/** @brief Each tile's name and address, the table above. */
static const tile_t k_tile[NT_N] = {
    { NS_TX_T_IN_P,  0x48u }, { NS_TX_T_IN_N,  0x49u },
    { NS_TX_T_OUT_P, 0x4Au }, { NS_TX_T_OUT_N, 0x4Bu },
    { NS_TX_T_SHUNT, 0x4Cu }, { NS_TX_T_FET,   0x4Du },
    { NS_TX_T_BAND,  0x4Eu }, { NS_TX_T_BUCK,  0x4Fu },
};

uint8_t nt_addr(int tile)
{
    return tile >= 0 && tile < NT_N ? k_tile[tile].addr : 0u;
}

const char *nt_name(uint8_t lang, int tile)
{
    return tile >= 0 && tile < NT_N ? ns_text(lang, (int)k_tile[tile].name) : "";
}

void nt_init(nt_t *t, sense_bus_t *bus)
{
    if (t == NULL) {
        return;
    }
    memset(t, 0, sizeof *t);
    t->bus = bus;
}

/**
 * @brief A failed read: the reading holds until NT_LOST_READS in a row.
 * @param s The sensor.
 */
static void failed(nt_sensor_t *s)
{
    if (s->fails < UINT8_MAX) {
        ++s->fails;
    }
    if (s->fails >= NT_LOST_READS) {
        s->ok = false;
        s->known = false;
    }
}

int nt_step(nt_t *t)
{
    if (t == NULL || t->bus == NULL) {
        return -1;
    }
    const int k = t->next;
    t->next = (uint8_t)((t->next + 1u) % NT_N);
    nt_sensor_t *s = &t->s[k];
    if (t->bus->stuck && !t->bus->trial) {
        /* Nothing goes on the wire; the turn counts as a failed read, so
         * a reading does not outlive NT_LOST_READS turns. */
        failed(s);
        return k;
    }
    if (!s->known) {
        bool is = false;
        const sense_err_t e = tmp1075_check(t->bus, k_tile[k].addr, &is);
        if (e == SENSE_OK && is) {
            s->known = true;
        } else {
            failed(s);
        }
        return k;
    }
    int32_t m = 0;
    if (tmp1075_read(t->bus, k_tile[k].addr, &m) == SENSE_OK) {
        s->mdeg = m;
        s->ok = true;
        s->fails = 0u;
    } else {
        failed(s);
    }
    return k;
}

bool nt_max(const nt_t *t, int32_t *mdeg)
{
    bool have = false;
    int32_t hi = 0;
    for (int k = 0; t != NULL && k < NT_N; ++k) {
        if (t->s[k].ok && (!have || t->s[k].mdeg > hi)) {
            hi = t->s[k].mdeg;
            have = true;
        }
    }
    if (have && mdeg != NULL) {
        *mdeg = hi;
    }
    return have;
}
