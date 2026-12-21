/**
 * @file
 * @brief What every receiver bus shares.  See rxbus.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rxbus.h"

/** @brief One bus's timing and name. */
typedef struct {
    const char *name;   /**< shown on the screen                         */
    uint32_t silent_ms; /**< no frame for this long is silence           */
    uint32_t bits;      /**< bits of one character on the line           */
    uint32_t baud;      /**< bits a second                               */
    uint32_t gap_us;    /**< silence inside a frame that ends it, 0: none */
    bool     crc;       /**< the decoder's last counter counts wrong CRCs */
    bool     decoded;   /**< the panel has a decoder                      */
    bool     digital;   /**< frames carry channels 17 and 18              */
    bool     link;      /**< the bus reports its radio link               */
} rxbus_row_t;

/** @brief The table, in rxbus_id_t's order. */
static const rxbus_row_t k_rows[RXBUS_COUNT] = {
    [RXBUS_SBUS]       = { "S.BUS",  100u, 12u, 100000u, 2000u, false, true,  true,  false },
    [RXBUS_IBUS]       = { "IBUS",   100u, 10u, 115200u, 0u,    false, false, false, false },
    [RXBUS_SUMD]       = { "SUMD",   100u, 10u, 115200u, 1000u, true,  true,  false, false },
    [RXBUS_CRSF]       = { "CRSF",   250u, 10u, 416666u, 0u,    true,  true,  false, true  },
    [RXBUS_SRXL2]      = { "SRXL2",  100u, 10u, 115200u, 0u,    true,  false, false, false },
    [RXBUS_EXBUS]      = { "EX125", 200u, 10u, 125000u, 0u,    true,  true,  false, false },
    [RXBUS_EXBUS_FAST] = { "EX250", 200u, 10u, 250000u, 0u,    true,  true,  false, false },
    /* PPM: no characters (0 bits, no baud); 100ms is 2.5 frames of 40ms. */
    [RXBUS_PPM]        = { "PPM",    100u, 0u,  0u,      0u,    false, true,  false, false },
};

uint32_t rxbus_silent_ms(rxbus_id_t id)
{
    return (unsigned)id < RXBUS_COUNT ? k_rows[id].silent_ms : 100u;
}

uint32_t rxbus_char_us(rxbus_id_t id)
{
    if ((unsigned)id >= RXBUS_COUNT || k_rows[id].baud == 0u) {
        return 0u;
    }
    return (k_rows[id].bits * 1000000u + k_rows[id].baud - 1u)
           / k_rows[id].baud;
}

const char *rxbus_name(rxbus_id_t id)
{
    return (unsigned)id < RXBUS_COUNT ? k_rows[id].name : "?";
}

uint32_t rxbus_gap_us(rxbus_id_t id)
{
    return (unsigned)id < RXBUS_COUNT ? k_rows[id].gap_us : 0u;
}

bool rxbus_tail_is_crc(rxbus_id_t id)
{
    return (unsigned)id < RXBUS_COUNT && k_rows[id].crc;
}

bool rxbus_raw_widths(rxbus_id_t id)
{
    return id == RXBUS_PPM;
}

bool rxbus_has_link(rxbus_id_t id)
{
    return (unsigned)id < RXBUS_COUNT && k_rows[id].link;
}

bool rxbus_digital(rxbus_id_t id)
{
    return (unsigned)id < RXBUS_COUNT && k_rows[id].digital;
}

bool rxbus_decoded(rxbus_id_t id)
{
    return (unsigned)id < RXBUS_COUNT && k_rows[id].decoded;
}

rxbus_id_t rxbus_resolve(unsigned choice)
{
    if (choice > RXBUS_CHOICE_AUTO && choice - 1u < RXBUS_COUNT
        && rxbus_decoded((rxbus_id_t)(choice - 1u))) {
        return (rxbus_id_t)(choice - 1u);
    }
    return RXBUS_SBUS;
}
