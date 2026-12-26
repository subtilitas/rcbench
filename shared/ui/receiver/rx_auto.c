/**
 * @file
 * @brief The control task's side of the RECEIVER screen's ask.
 *        See rx_auto.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_auto.h"

#include <string.h>

void rx_auto_init(rx_auto_t *a)
{
    if (a != NULL) {
        memset(a, 0, sizeof(*a));
    }
}

void rx_auto_choice(rx_auto_t *a, rx_link_t *l)
{
    if (a != NULL) {
        a->on = false;    /* the next pass begins the search afresh */
    }
    rx_link_resume(l);
}

uint8_t rx_auto_state(const rx_auto_t *a)
{
    return (a != NULL && a->on) ? a->m.state : (uint8_t)RXBUS_AUTO_OFF;
}

/**
 * @brief The decoder of a bus, or S.BUS's when the panel has none.
 * @param set The decoders.
 * @param id  The bus.
 * @return A decoder.
 */
static rxbus_t *decoder(rxbus_set_t *set, rxbus_id_t id)
{
    rxbus_t *b = rxbus_set_get(set, id);

    return b != NULL ? b : rxbus_set_get(set, RXBUS_SBUS);
}

void rx_auto_pass(rx_auto_t *a, rx_link_t *l, rxbus_set_t *set, bool open,
                  uint8_t port, uint8_t bus, uint32_t now_ms)
{
    rx_link_feed_t f;
    rxbus_auto_in_t in;
    rxbus_id_t ask;
    rxbus_id_t next;

    if (a == NULL || l == NULL || set == NULL) {
        return;
    }
    if (bus != RXBUS_AUTO_ASK || !open) {
        a->on = false;
        rx_link_want(l, open, port,
                     decoder(set, bus == RXBUS_AUTO_ASK ? RXBUS_SBUS
                                                        : (rxbus_id_t)bus));
        return;
    }
    if (!a->on || port != a->port) {
        /* The screen opened with AUTO, the user chose it, or the port
         * changed: an ask of the user, which gives the line its token. */
        rxbus_auto_reset(&a->m);
        a->on = true;
        a->port = port;
        rx_link_want(l, true, port, decoder(set, rxbus_auto_bus(&a->m)));
        return;
    }
    ask = rxbus_auto_bus(&a->m);
    if (rx_link_parked(l)) {
        /* A STOP, an abort, a safety stop or a silent link parked the line:
         * the search stands still on the bus asked until the user asks. */
        rxbus_auto_hold(&a->m);
        return;
    }
    rx_link_feed(l, now_ms, &f);
    in.now_ms = now_ms;
    in.running = f.status == RX_LINK_S_RUN && f.bus == (uint8_t)ask
                 && f.open_bus == (uint8_t)ask;
    in.frames = f.stats.frames;
    in.bad = f.stats.bad_tail;
    in.silent = f.silent;
    in.ppm = rx_link_has_ppm(l);
    next = rxbus_auto_step(&a->m, &in);
    if (next != ask) {
        rx_link_step(l, decoder(set, next));
    }
}

void rx_auto_pass_on(rx_auto_t *a, rx_link_t *l, rxbus_set_t *set, uint8_t ask,
                     uint8_t port, uint8_t bus)
{
    if (a == NULL || l == NULL || set == NULL) {
        return;
    }
    a->on = a->on && ask == RXBUS_AUTO_ASK && port == a->port
            && a->m.state == RXBUS_AUTO_FOUND
            && (uint8_t)rxbus_auto_bus(&a->m) == bus;
    if (a->on) {
        rxbus_auto_hold(&a->m);
    }
    rx_link_want(l, true, port, decoder(set, (rxbus_id_t)bus));
}
