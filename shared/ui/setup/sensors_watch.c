/**
 * @file
 * @brief The WATCHES rows by place; see sensors_watch.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "sensors_watch.h"

#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "out_bind.h"
#include "outputs_screen.h"
#include "port_name.h"
#include "port_order.h"
#include "prog_choice.h"
#include "settings_sensors.h"
#include "ui_board.h"

/** @brief The output channels a row offers, OUT 1 to OUT 8. */
#define OUTS ((unsigned)(SENS_W_PORT_1 - SENS_W_OUT_1))

/**
 * @brief The pin output channel @p ch is alone on, by the binding read.
 * @param ch the channel, from 0
 * @return the GPIO; PORT_NAME_NO_PIN for none, for a pin that carries several
 *         channels and while no binding is read
 */
static uint8_t channel_pin(unsigned ch)
{
    const outbind_t *b = outputs_screen_binding();
    uint16_t regs[LINK_OS_COUNT];
    if (b == NULL || b->board != ui_board()
        || outputs_screen_read_state() != BIND_READ_OK) {
        return PORT_NAME_NO_PIN;
    }
    (void)outbind_to_slots(b, regs);
    for (unsigned s = 0u; s < LINK_OUT_SLOTS; ++s) {
        const uint16_t *r = &regs[(size_t)s * LINK_OS_STRIDE];
        if (r[LINK_OS_DRIVER] != (uint16_t)LINK_DRIVER_NONE
            && LINK_OS_CHANNELS(r[LINK_OS_RANGE]) == 1u
            && LINK_OS_FIRST(r[LINK_OS_RANGE]) == ch) {
            return (uint8_t)r[LINK_OS_PIN];
        }
    }
    return PORT_NAME_NO_PIN;
}

bool sensors_watch_place(int option, char *out, size_t n)
{
    if (out == NULL || n == 0u) {
        return false;
    }
    out[0] = '\0';
    if (!prog_choice_rbmod()) {
        return false;
    }
    if (option >= SENS_W_PORT_1
        && option < SENS_W_PORT_1 + (int)OUTBIND_FIXED_PROGS) {
        port_name_bench_port((unsigned)(option - SENS_W_PORT_1) + 1u,
                             PORT_NAME_NO_PIN, PORT_NAME_SHORT, out, n);
        return true;
    }
    if (option >= SENS_W_OUT_1 && option < SENS_W_PORT_1) {
        return port_name_place(ui_board(),
                               channel_pin((unsigned)(option - SENS_W_OUT_1)),
                               out, n);
    }
    return false;
}

/**
 * @brief Whether @p id is a channel's WATCHES row.
 * @param id the setting
 * @return true for SET_INA_W(0) to its last
 */
static bool watch_row(setting_id_t id)
{
    for (int c = 0; c < SET_INA_CHANNELS; ++c) {
        if (id == SET_INA_W(c)) {
            return true;
        }
    }
    return false;
}

bool sensors_watch_value(setting_id_t id, char *out, size_t n)
{
    return watch_row(id) && sensors_watch_place(settings_get_int(id), out, n);
}

/**
 * @brief The options offered in the order the keys step through them.
 * @param seq takes them, SENS_W_OFFERED
 */
static void sequence(uint8_t seq[SENS_W_OFFERED])
{
    unsigned k = 0u;
    uint8_t ranks[OUTS];
    for (unsigned ch = 0u; ch < OUTS; ++ch) {
        ranks[ch] = port_order_rank(ui_board(), channel_pin(ch));
    }
    seq[k++] = (uint8_t)SENS_W_NONE;
    for (unsigned place = 0u; place < OUTS; ++place) {
        /* The channel with this many before it: a lower rank, or the same
         * one and a lower number. */
        for (unsigned ch = 0u; ch < OUTS; ++ch) {
            unsigned before = 0u;
            for (unsigned o = 0u; o < OUTS; ++o) {
                before += (ranks[o] < ranks[ch]
                           || (o < ch && ranks[o] == ranks[ch])) ? 1u : 0u;
            }
            if (before == place) {
                seq[k++] = (uint8_t)((unsigned)SENS_W_OUT_1 + ch);
                break;
            }
        }
    }
    for (unsigned row = 0u; row < LINK_PG_PORTS_MAX; ++row) {
        seq[k++] = (uint8_t)((unsigned)SENS_W_PORT_1 - 1u
                             + port_order_port(row, LINK_PG_PORTS_MAX));
    }
    while (k < (unsigned)SENS_W_OFFERED) {
        seq[k] = (uint8_t)k;
        ++k;
    }
}

bool sensors_watch_step(setting_id_t id, int steps)
{
    const int n = (int)SENS_W_OFFERED;
    uint8_t seq[SENS_W_OFFERED];
    if (!watch_row(id) || !prog_choice_rbmod()) {
        return false;
    }
    sequence(seq);
    int at = 0;
    while (at < n && (int)seq[at] != settings_get_int(id)) {
        ++at;
    }
    if (at < n) {
        settings_set(id, (float)seq[(((at + steps % n) % n) + n) % n]);
    }
    return at < n;
}
