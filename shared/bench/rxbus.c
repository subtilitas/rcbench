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
} rxbus_row_t;

/** @brief The table, in rxbus_id_t's order. */
static const rxbus_row_t k_rows[RXBUS_COUNT] = {
    [RXBUS_SBUS]       = { "S.BUS",    100u, 12u, 100000u },
    [RXBUS_IBUS]       = { "IBUS",     100u, 10u, 115200u },
    [RXBUS_SUMD]       = { "SUMD",     100u, 10u, 115200u },
    [RXBUS_CRSF]       = { "CRSF",     250u, 10u, 416666u },
    [RXBUS_SRXL2]      = { "SRXL2",    100u, 10u, 115200u },
    [RXBUS_EXBUS]      = { "EX BUS",   200u, 10u, 125000u },
    [RXBUS_EXBUS_FAST] = { "EX BUS",   200u, 10u, 250000u },
};

uint32_t rxbus_silent_ms(rxbus_id_t id)
{
    return (unsigned)id < RXBUS_COUNT ? k_rows[id].silent_ms : 100u;
}

uint32_t rxbus_char_us(rxbus_id_t id)
{
    if ((unsigned)id >= RXBUS_COUNT) {
        return 0u;
    }
    return (k_rows[id].bits * 1000000u + k_rows[id].baud - 1u)
           / k_rows[id].baud;
}

const char *rxbus_name(rxbus_id_t id)
{
    return (unsigned)id < RXBUS_COUNT ? k_rows[id].name : "?";
}

bool rxbus_decoded(rxbus_id_t id)
{
    return id == RXBUS_SBUS;
}

rxbus_id_t rxbus_resolve(unsigned choice)
{
    if (choice > RXBUS_CHOICE_AUTO && choice - 1u < RXBUS_COUNT
        && rxbus_decoded((rxbus_id_t)(choice - 1u))) {
        return (rxbus_id_t)(choice - 1u);
    }
    return RXBUS_SBUS;
}
