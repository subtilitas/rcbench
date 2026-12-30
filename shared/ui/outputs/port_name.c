/**
 * @file
 * @brief A port of the bench by its connector and position; see
 *        port_name.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "port_name.h"

#include <stdio.h>
#include <string.h>

#include "carrier_rev.h"
#include "link_pages_prog.h"
#include "out_bind.h"
#include "port_ref.h"
#include "port_view.h"
#include "prog_choice.h"
#include "ui_board.h"
#include "ui_pinlist.h"
#include "ui_text.h"

/** @brief The bytes of a place: `J1-1`, `GPIO 63`. */
#define PLACE_SIZE 12u

/**
 * @brief The connector and position of a pin.
 * @param r    the board's roles, or NULL
 * @param gpio the pin
 * @param pos  receives the position, 0 for the first
 * @return the connector; NULL for a pin on none
 */
static const outbind_conn_t *conn_of(const outbind_roles_t *r, unsigned gpio,
                                     unsigned *pos)
{
    for (unsigned k = 0u; r != NULL && k < r->conn_count; ++k) {
        for (unsigned p = 0u; p < r->conns[k].count; ++p) {
            if (r->conns[k].gpio[p] == gpio) {
                *pos = p;
                return &r->conns[k];
            }
        }
    }
    return NULL;
}

/**
 * @brief Whether a position of connector @p c is said for its pin on
 *        @p board: J1 of the rbmod carrier only while the version is known.
 * @param board the board's identity
 * @param c     the connector
 * @return true when a position of connector @p c is said for its pin on @p
 *         board
 */
static bool said(uint16_t board, const outbind_conn_t *c)
{
    return c->kind != (uint8_t)OUTBIND_CONN_PROG
           || board != (uint16_t)OUTBIND_BOARD_RBMOD
           || (carrier_rev_known() && !prog_choice_old_order());
}

bool port_name_j1_known(void)
{
    return !prog_choice_rbmod()
           || (carrier_rev_known() && !prog_choice_old_order());
}

/**
 * @brief Writes connector and position.
 * @param c   the connector, NULL writes ""
 * @param pos the position, 0 for the first
 * @param buf takes it
 * @param cap its size
 * @return true with a connector
 */
static bool put_place(const outbind_conn_t *c, unsigned pos, char *buf,
                      size_t cap)
{
    if (buf == NULL || cap == 0u) {
        return false;
    }
    buf[0] = '\0';
    if (c == NULL) {
        return false;
    }
    if (c->count == 1u) {
        (void)snprintf(buf, cap, "%s", c->name);
    } else {
        (void)snprintf(buf, cap, "%s-%u", c->name, pos + 1u);
    }
    return true;
}

bool port_name_position(uint16_t board, uint8_t gpio, char *buf, size_t cap)
{
    unsigned pos = 0u;
    const outbind_conn_t *c = conn_of(outbind_roles(board), gpio, &pos);
    return put_place(c, pos, buf, cap);
}

bool port_name_place(uint16_t board, uint8_t gpio, char *buf, size_t cap)
{
    unsigned pos = 0u;
    const outbind_conn_t *c = conn_of(outbind_roles(board), gpio, &pos);
    return put_place((c != NULL && said(board, c)) ? c : NULL, pos, buf, cap);
}

size_t port_name_bench_pin(uint8_t gpio, char *buf, size_t cap)
{
    if (port_name_place(ui_board(), gpio, buf, cap)) {
        return strlen(buf);
    }
    return ui_pin_name(buf, cap, gpio);
}

/**
 * @brief What the names follow, as one number: the board, the carrier's
 *        version, whether it is known, and the IOmcu's port order.
 * @return it; another number when a name may have changed
 */
static unsigned port_name_state(void)
{
    const unsigned board = (unsigned)ui_board() << 4;
    if (!prog_choice_rbmod()) {
        return board;           /* the version names nothing there */
    }
    return board | ((unsigned)outbind_rbmod_rev() << 2)
           | (carrier_rev_known() ? 2u : 0u)
           | (prog_choice_old_order() ? 1u : 0u);
}

bool port_name_moved(unsigned *seen)
{
    const unsigned now = port_name_state();
    const bool moved = *seen != now;
    *seen = now;
    return moved;
}

void port_name_bench_port(unsigned port, uint8_t gpio, port_name_form_t form,
                    char *buf, size_t cap)
{
    char at[PLACE_SIZE];
    if (buf == NULL || cap == 0u) {
        return;
    }
    buf[0] = '\0';
    if (port < 1u || port > OUTBIND_FIXED_PROGS) {
        return;
    }
    const uint8_t own = prog_choice_gpio(port);
    if (port_name_place(ui_board(), own, at, sizeof(at))) {
        switch (form) {
        case PORT_NAME_SHORT:
        case PORT_NAME_LINE:
            (void)snprintf(buf, cap, "%s", at);
            break;
        case PORT_NAME_OFF:
            (void)snprintf(buf, cap, TR(PNM_PROG_OFF), at);
            break;
        case PORT_NAME_OFF_SHORT:
            (void)snprintf(buf, cap, TR(PNM_OFF), at);
            break;
        case PORT_NAME_PORT:
        case PORT_NAME_LONG:
        default:
            (void)snprintf(buf, cap, TR(PNM_PROG), at);
            break;
        }
        return;
    }
    if (own != PORT_NAME_NO_PIN) {
        /* The carrier, its version not known: the GPIO the wire is on. */
        gpio = (gpio < UI_PINLIST_PINS) ? gpio : own;
        (void)ui_pin_name(at, sizeof(at), gpio);
        if (form == PORT_NAME_SHORT || form == PORT_NAME_LINE) {
            (void)snprintf(buf, cap, "%s", at);
            return;
        }
        if (form == PORT_NAME_OFF_SHORT) {
            (void)snprintf(buf, cap, TR(PNM_OFF), at);
            return;
        }
        form = (form == PORT_NAME_PORT) ? PORT_NAME_LONG : form;
    }
    const bool pin = gpio < UI_PINLIST_PINS;
    form = (form == PORT_NAME_LINE) ? PORT_NAME_LONG : form;
    if (form == PORT_NAME_SHORT) {
        (void)snprintf(buf, cap, TR(OUT_TESTER_PORT), port);
    } else if (form == PORT_NAME_LONG && pin) {
        (void)snprintf(buf, cap, TR(SV_TARGET_PN_PIN), (unsigned)gpio, port);
    } else if (form == PORT_NAME_OFF && pin) {
        (void)snprintf(buf, cap, TR(SV_TARGET_PN_PIN_OFF), (unsigned)gpio,
                       port);
    } else if (form == PORT_NAME_OFF || form == PORT_NAME_OFF_SHORT) {
        (void)snprintf(buf, cap, TR(SV_TARGET_PN_OFF), port);
    } else {
        (void)snprintf(buf, cap, TR(SV_TARGET_PN), port);
    }
}

/**
 * @brief Whether a programming port on @p gpio cannot be this bench's: its
 *        board solders the ports to other pins.
 * @param gpio the pin
 * @return true then; false on a module, whose ports take any pin
 */
static bool other_board(uint8_t gpio)
{
    const outbind_roles_t *r = ui_board_roles();
    for (unsigned n = 0u; r != NULL && n < OUTBIND_FIXED_PROGS; ++n) {
        if (r->prog[n] == gpio) {
            return false;
        }
    }
    return r != NULL;
}

void port_name_session(port_place_t at, port_name_form_t form, char *buf,
                       size_t cap)
{
    port_ref_t r;
    if (buf == NULL || cap == 0u) {
        return;
    }
    buf[0] = '\0';
    if (at.node == PORT_NAME_NODE_OPEN) {
        /* The bench's or a node's, not said: only what holds for both. */
        if (at.gpio < UI_PINLIST_PINS) {
            char pin[PLACE_SIZE];
            (void)ui_pin_name(pin, sizeof(pin), at.gpio);
            if (other_board(at.gpio)) {
                (void)snprintf(buf, cap, TR(PNM_ON_NODE), pin);
            } else {
                (void)snprintf(buf, cap, "%s", pin);
            }
        } else {
            /* The link's number, as the record has it; beside it the plug
             * that port of the bench is. */
            const int n = snprintf(buf, cap, TR(OUT_TESTER_PORT),
                                   (unsigned)at.port);
            if (n > 0 && (size_t)n < cap
                && prog_choice_gpio(at.port) != PORT_NAME_NO_PIN) {
                char plug[PLACE_SIZE];
                port_name_bench_port(at.port, PORT_NAME_NO_PIN,
                                     PORT_NAME_SHORT, plug, sizeof(plug));
                (void)snprintf(buf + n, cap - (size_t)n, " (%s)", plug);
            }
        }
    } else if (at.node != 0u) {
        if (port_ref_node(at.node, &r)) {
            (void)port_ref_compact(&r, buf, cap);
        }
    } else if (at.port == 0u) {
        (void)port_name_bench_pin(at.gpio, buf, cap);
    } else {
        port_name_bench_port(at.port, at.gpio, form, buf, cap);
    }
}

void port_name_slot(unsigned slot, uint8_t gpio, char *buf, size_t cap)
{
    char at[PLACE_SIZE];
    if (buf == NULL || cap == 0u) {
        return;
    }
    if (port_name_place(ui_board(), gpio, buf, cap)) {
        return;         /* the plug alone: the slots count the other way */
    }
    if (ui_pin_name(at, sizeof(at), gpio) > 0u) {
        (void)snprintf(buf, cap, TR(EW_TARGET_SLOT), at, slot);
    } else {
        (void)snprintf(buf, cap, TR(EW_SLOT), slot);
    }
}

void port_name_listed(unsigned port, char *buf, size_t cap)
{
    const port_view_t *v = port_view_get();
    const bool read = v->count != PORT_VIEW_UNKNOWN && port >= 1u
                      && port <= v->count && port <= LINK_PG_PORTS_MAX;
    port_name_bench_port(port, read ? v->pin[port - 1u] : PORT_NAME_NO_PIN,
                   PORT_NAME_LONG, buf, cap);
}

/**
 * @brief The connector all servo outputs of the bench's board are on.
 * @return its name, `J2`; NULL on a module, and on a board with a connector
 *         for each output
 */
static const char *out_conn(void)
{
    const outbind_roles_t *r = ui_board_roles();
    const char *name = NULL;
    for (unsigned k = 0u; r != NULL && k < r->conn_count; ++k) {
        if (r->conns[k].kind != (uint8_t)OUTBIND_CONN_OUT) {
            continue;
        }
        if (name != NULL) {
            return NULL;
        }
        name = r->conns[k].name;
    }
    return name;
}

void port_name_outputs(char *buf, size_t cap)
{
    const char *name = out_conn();
    if (buf == NULL || cap == 0u) {
        return;
    }
    if (name != NULL) {
        (void)snprintf(buf, cap, "%s %s", name, TR(LAYOUT_OUT));
    } else {
        (void)snprintf(buf, cap, "%s", TR(OUT_TESTER_OUTPUTS));
    }
}

void port_name_outputs_short(char *buf, size_t cap)
{
    const char *name = out_conn();
    if (buf != NULL && cap > 0u) {
        (void)snprintf(buf, cap, "%s",
                       (name != NULL) ? name : TR(OUT_TESTER_OUTPUTS));
    }
}

/**
 * @brief The next place of a list of pins on a board with connectors, in the
 *        connectors' order; a pin on none after them.
 * @param r    the board's roles
 * @param left the pins still to name; the one named is taken off
 * @param last the connector named last, NULL for none; follows
 * @param buf  takes it: ` J2-1`, or `,2` for one more position of @p last
 * @param cap  its size
 */
static void next_place(const outbind_roles_t *r, uint64_t *left,
                       const outbind_conn_t **last, char *buf, size_t cap)
{
    for (unsigned k = 0u; k < r->conn_count; ++k) {
        const outbind_conn_t *c = &r->conns[k];
        for (unsigned p = 0u; p < c->count && said(ui_board(), c); ++p) {
            const uint64_t bit = (uint64_t)1u << (c->gpio[p] & 63u);
            if ((*left & bit) == 0u) {
                continue;
            }
            *left &= ~bit;
            if (c->count == 1u) {
                (void)snprintf(buf, cap, " %s", c->name);
            } else if (c == *last) {
                (void)snprintf(buf, cap, ",%u", p + 1u);
            } else {
                (void)snprintf(buf, cap, " %s-%u", c->name, p + 1u);
            }
            *last = c;
            return;
        }
    }
    unsigned g = 0u;
    while (((*left >> g) & 1u) == 0u) {
        ++g;
    }
    *left &= *left - 1u;
    *last = NULL;
    (void)snprintf(buf, cap, " %s %u", UI_PIN_WORD, g);
}

/**
 * @brief The characters of all places of @p pins on a board with connectors.
 * @param r    the board's roles
 * @param pins the pins
 * @return the length of the whole list
 */
static size_t places_width(const outbind_roles_t *r, uint64_t pins)
{
    const outbind_conn_t *last = NULL;
    size_t len = 0u;
    while (pins != 0u) {
        char item[PLACE_SIZE];
        next_place(r, &pins, &last, item, sizeof(item));
        len += strlen(item);
    }
    return (len > 0u) ? len - 1u : 0u;      /* no space before the first */
}

size_t port_name_pins(char *out, size_t size, uint64_t pins, unsigned cells)
{
    const outbind_roles_t *r = ui_board_roles();
    if (r == NULL || r->conn_count == 0u) {
        return ui_pinlist(out, size, pins, cells);
    }
    if (out == NULL || size == 0u) {
        return 0u;
    }
    out[0] = '\0';
    const size_t limit = (cells < size - 1u) ? cells : size - 1u;
    const bool whole = places_width(r, pins) <= limit;
    const outbind_conn_t *last = NULL;
    size_t len = 0u;
    while (pins != 0u) {
        uint64_t rest = pins;
        char item[PLACE_SIZE];
        char more[PLACE_SIZE];
        next_place(r, &rest, &last, item, sizeof(item));
        const char *add = item + ((len == 0u) ? 1u : 0u);
        (void)snprintf(more, sizeof(more), " +%u", ui_pinlist_count(rest));
        if (!whole && len + strlen(add) + strlen(more) > limit) {
            /* The room for "+N" was kept free by the places before. */
            (void)snprintf(more, sizeof(more), " +%u", ui_pinlist_count(pins));
            const char *tail = more + ((len == 0u) ? 1u : 0u);
            if (len + strlen(tail) <= limit) {
                len += (size_t)snprintf(out + len, size - len, "%s", tail);
            }
            return len;
        }
        len += (size_t)snprintf(out + len, size - len, "%s", add);
        pins = rest;
    }
    return len;
}
