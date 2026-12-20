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
    if (a != NULL && a->refused) {
        return (uint8_t)RXBUS_AUTO_REFUSED;
    }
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

    if (a == NULL || l == NULL || set == NULL) {
        return;
    }
    if (bus != RXBUS_AUTO_ASK || !open) {
        a->on = false;
        a->refused = false;
        rx_link_want(l, open, port,
                     decoder(set, bus == RXBUS_AUTO_ASK ? RXBUS_SBUS
                                                        : (rxbus_id_t)bus));
        return;
    }
    if (!rx_link_keeps_pin(l)) {
        /* Before 4.54 every step of the search would give the pin back to the
         * port between two buses: no search; the line is closed and the
         * screen says why. */
        uint8_t hp;
        uint8_t hb;

        a->on = false;
        a->refused = true;
        /* A line held stays as it is; none is opened. */
        if (rx_link_pin_held(l, &hp, &hb) && hp == (uint8_t)(port & 3u)) {
            rx_link_want(l, true, port, decoder(set, (rxbus_id_t)hb));
        } else {
            rx_link_want(l, false, port, decoder(set, RXBUS_SBUS));
        }
        return;
    }
    a->refused = false;
    if (!a->on || port != a->port) {
        rxbus_auto_reset(&a->m);
        a->on = true;
        a->port = port;
    }
    ask = rxbus_auto_bus(&a->m);
    if (rx_link_parked(l)) {
        /* A STOP, an abort, a safety stop or a silent link parked the line:
         * the search stands still on the bus asked until the user asks. */
        rxbus_auto_hold(&a->m);
        rx_link_want(l, true, port, decoder(set, ask));
        return;
    }
    rx_link_feed(l, now_ms, &f);
    in.now_ms = now_ms;
    in.running = f.status == RX_LINK_S_RUN && f.bus == (uint8_t)ask
                 && f.open_bus == (uint8_t)ask;
    in.frames = f.stats.frames;
    in.bad = f.stats.bad_tail;
    in.silent = f.silent;
    ask = rxbus_auto_step(&a->m, &in);
    rx_link_want(l, true, port, decoder(set, ask));
}
