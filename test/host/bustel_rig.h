/**
 * @file
 * @brief A telemetry sensor's page (shared/outputs/bustel_port.c) with a line
 *        and a simulated S.Port sensor behind it.  Include it after
 *        greatest.h, once per suite.
 *
 * The sensor answers a poll of its ID one pass later with the next of its
 * values in turn; rig.* says what it does wrong.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef BUSTEL_RIG_H
#define BUSTEL_RIG_H

#include <string.h>

#include "bustel_port.h"
#include "link_msg.h"
#include "link_pages_bustel.h"

#define RIG_PORT 1u
#define RIG_PIN 13u
#define RIG_ID 19u

static struct {
    /* the sensor */
    uint32_t ids;            /* bit n: a sensor with ID n answers */
    unsigned n_val;
    sport_value_t val[4];    /* sent in turn */
    unsigned turn;
    bool     mute, empty, flip, cut, framing, lost, noise;
    unsigned raw;            /* answer with this many 0x10 characters */
    /* the wire */
    btl_char_t in[BTL_RX_MAX];
    unsigned n_in, at_in;
    uint16_t last[2];        /* the last poll */
    unsigned sends;
    /* the pin */
    unsigned takes, gives, parks;
    bool     open, no_pin, no_room, not_back;
    bool     mask_at_take;   /* the page held the pin when the line opened */
    btl_form_id_t form;
} rig;

static bustel_port_t pg;
static uint32_t now;
static uint16_t rig_seq;

static uint8_t rig_pin(void *ctx, uint8_t port)
{
    (void)ctx;
    return rig.no_pin ? BUSTEL_PORT_NO_PIN : (uint8_t)(RIG_PIN + port - 1u);
}
static bool rig_take(void *ctx, uint8_t pin, btl_form_id_t form)
{
    (void)ctx;
    (void)pin;
    ++rig.takes;
    rig.form = form;
    rig.mask_at_take = bustel_port_pin_mask(&pg) != 0u;
    rig.open = !rig.no_room;
    return rig.open;
}
static bool rig_give(void *ctx, uint8_t port)
{
    (void)ctx;
    (void)port;
    ++rig.gives;
    rig.open = false;
    return !rig.not_back;
}
static void rig_char(uint16_t v)
{
    rig.in[rig.n_in++] = (btl_char_t){ .value = v };
}
static bool rig_send(void *ctx, const uint16_t *c, unsigned n)
{
    uint8_t id = 0xFFu;
    uint8_t out[SPORT_ANSWER_MAX];

    (void)ctx;
    CHECK(rig.open);
    CHECK_EQ(n, 2u);
    ++rig.sends;
    rig.last[0] = c[0];
    rig.last[1] = c[1];
    rig.n_in = 0u;
    rig.at_in = 0u;
    if (rig.noise) {
        rig_char(0x55u);
    }
    if (rig.raw != 0u) {
        for (unsigned i = 0u; i < rig.raw; ++i) {
            rig_char(0x10u);
        }
        return true;
    }
    if (rig.mute || !sport_id_of((uint8_t)c[1], &id)
        || (rig.ids & (1u << id)) == 0u) {
        return true;
    }
    const sport_value_t *v = &rig.val[rig.turn % rig.n_val];
    size_t len = rig.empty ? sport_answer(SPORT_TYPE_EMPTY, 0u, 0u, out)
                           : sport_answer(SPORT_TYPE_VALUE, v->id, v->value,
                                          out);

    ++rig.turn;
    len -= rig.cut ? 1u : 0u;
    for (size_t i = 0u; i < len; ++i) {
        rig_char(out[i] ^ (rig.flip && i == 4u ? 1u : 0u));
    }
    rig.in[0].framing = rig.framing;
    return true;
}
static unsigned rig_recv(void *ctx, btl_char_t *out, unsigned max, bool *lost)
{
    unsigned n = 0u;

    (void)ctx;
    for (; n < max && rig.at_in < rig.n_in; ++n) {
        out[n] = rig.in[rig.at_in++];
    }
    *lost = *lost || rig.lost;
    return n;
}
static void rig_park(void *ctx)
{
    (void)ctx;
    ++rig.parks;
    rig.n_in = 0u;
}
static uint32_t rig_ppm(void *ctx)
{
    (void)ctx;
    return 2u;
}

static const bustel_port_hw_t k_rig_hw = {
    NULL, 4u, rig_pin, rig_take, rig_give, rig_send, rig_recv, rig_park,
    rig_ppm,
};

/* One pass, 1ms on. */
static void pass(void)
{
    ++now;
    bustel_port_step(&pg, true, false, now);
}
static inline void run(uint32_t ms)
{
    while (ms-- != 0u) {
        pass();
    }
}

/* A free page, and a sensor with ID 19 that sends 23.28V and 36.0A. */
static void rig_fresh(uint32_t start)
{
    memset(&rig, 0, sizeof(rig));
    rig.ids = 1u << RIG_ID;
    rig.n_val = 2u;
    rig.val[0] = (sport_value_t){ 0x0210u, 2328u };
    rig.val[1] = (sport_value_t){ 0x0200u, 360u };
    now = start;
    rig_seq = 0u;
    CHECK(bustel_port_init(&pg, &k_rig_hw));
    pass();
}

static inline uint8_t rig_cmd(link_bt_op_t op, uint16_t port, uint16_t bus,
                              uint16_t id)
{
    const uint16_t in[LINK_BTC_W_COUNT] = { (uint16_t)op, ++rig_seq, port,
                                            (uint16_t)((bus << 8) | id) };

    return bustel_port_write(&pg, 0u, LINK_BTC_W_COUNT, in, now);
}
static inline uint16_t ctl(unsigned r)
{
    uint16_t v = 0xEEEEu;

    bustel_port_read(&pg, (uint8_t)r, 1u, &v);
    return v;
}
static inline uint16_t data(unsigned r)
{
    uint16_t v = 0xEEEEu;

    bustel_port_data(&pg, (uint8_t)r, 1u, &v, now);
    return v;
}
static inline unsigned refusal(void) { return ctl(LINK_BTC_RESULT) >> 8; }
static inline unsigned result(void) { return ctl(LINK_BTC_RESULT) & 0xFFu; }

#endif /* BUSTEL_RIG_H */
