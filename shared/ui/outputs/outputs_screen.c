/**
 * @file
 * @brief Protocol on the left, pins on the right.  See outputs_screen.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "outputs_screen.h"
#include "outputs_screen_test.h"

#include "outputs_screen_int.h"
#include "copy_pick.h"

#include <stdio.h>
#include <string.h>

#include "link_pages_prog.h"
#include "outputs_node.h"
#include "pin_take.h"
#include "port_order.h"
#include "rx_pass_map.h"
#include "rx_pick.h"
#include "ui_pinlist.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

#include "outputs_grid_int.h"

/** @brief The grid view's state (outputs_grid_int.h). */
ou_grid_t ou_s;

/** @brief Marks the picture changed. */
void ou_touched(void)
{
    ++s.gen;
}

/**
 * @brief Whether a programming port has pin @p index: it is a port's and no
 * protocol holds it.  A pin a stored slot holds is that slot's -- the
 * IOmcu gives the port no pin then -- and can be unticked.
 */
bool ou_prog_taken(uint8_t index)
{
    if (index >= outbind_pin_count(s.bind.board)
        || outbind_group_of(&s.bind, index) != 0u) {
        return false;
    }
    return outputs_port_holds(outbind_pins(s.bind.board)[index].gpio);
}

/**
 * @brief What SENSORS or PD MINI holds pin @p index for, or OUTPUTS_IFACE_NONE:
 * no protocol and no port holds it, and the IOmcu does not reserve it.  A
 * pin a protocol holds is that protocol's, as against a port: the IOmcu
 * refused the interface its pin then, and SETUP says so.
 */
outputs_iface_t ou_iface_taken(uint8_t index)
{
    if (index >= outbind_pin_count(s.bind.board)
        || outbind_pins(s.bind.board)[index].reserved
        || outbind_group_of(&s.bind, index) != 0u || ou_prog_taken(index)) {
        return OUTPUTS_IFACE_NONE;
    }
    return outputs_iface_at(outbind_pins(s.bind.board)[index].gpio);
}

/**
 * @brief The pin of the PROG PORT entry shown, or OUTPUTS_NO_PIN.
 */
uint8_t ou_shown_port_pin(void)
{
    const int port = outputs_screen_port_shown();
    return (port >= 0) ? outputs_screen_port_pin((uint8_t)port)
                       : OUTPUTS_NO_PIN;
}

/**
 * @brief Whether the IOmcu would refuse pin @p index to the protocol being
 * edited: the programming port's slice, or a bound PWM pin's compare
 * register.  The port's own pin is ou_prog_taken(), not this.
 */
bool ou_clashes(uint8_t index)
{
    return outbind_pwm_clash_ports(&s.bind, index, outputs_port_pins(),
                                   LINK_PG_PORTS_MAX, NULL)
           != OUTBIND_CLASH_NONE;
}

void outputs_screen_invalidate(void)
{
    memset(s.chrome_valid, 0, sizeof(s.chrome_valid));
}

const outbind_t *outputs_screen_binding(void) { return &s.bind; }

uint32_t outputs_screen_revision(void)
{
    return s.gen + outputs_port_revision() + pin_take_revision()
           + rx_pick_revision() + rxp_map_revision()
           + copy_pick_revision()
           + outputs_node_sw_revision();
}

/**
 * @brief The hold on UNBIND ALL PINS, and the press that began it, are over.
 */
static void drop_clear_hold(void)
{
    ui_hold_reset(&s.clear);
    if (s.press.hit == HIT_CLEAR) {
        ui_press_drop(&s.press);
    }
}

void outputs_screen_set_binding(const outbind_t *b)
{
    if (b == NULL) {
        return;
    }
    /*
     * Which protocol is selected is this screen's, and the wire does not
     * carry it.
     *
     * A page carries pins, and outbind_from_slots() names a protocol from
     * them -- the lowest one holding a pin, or OFF when none does.  A
     * protocol with no pins yet is not on that page at all, and OFF never
     * is.  A reading that landed whole would move the selection off a
     * protocol whose first pin is about to be ticked: with nothing bound to
     * OFF, which takes no pins, and with one protocol bound to that one.
     *
     * So a protocol equal to what the pins already say is not a claim about
     * which one is selected, and the screen keeps its own: any protocol
     * other than OFF, and OFF when the operator picked it in the list.  Any
     * other protocol in @p b is somebody naming one -- how a caller poses
     * the screen -- and it lands.
     */
    const uint16_t had_board = s.bind.board;
    const uint8_t  chosen    = s.bind.proto;
    /*
     * Except across a change of board, where a protocol chosen for the
     * hardware that was there carries over no better than the pins do: a
     * pin index means a different pin in another catalogue, which is why
     * outbind_set_board() clears the selection.  The selection goes to OFF,
     * picked, whatever it was: a board that answers during a visit -- the
     * first link-up, a swapped IOmcu -- must not hand the next tap a
     * protocol nobody picked for it, the wire's or the one before.
     */
    const bool named = (b->proto != outbind_wire_proto(b));
    const bool keep = (chosen != 0u || s.off_picked)
                   && (b->board == had_board) && !named;
    const bool to_off = (b->board != had_board) && !named;

    s.bind = *b;
    /* Read off the wire or restored, so it is trimmed before it is drawn
     * rather than trusted to mean something on this board. */
    outbind_trim(&s.bind);
    if (keep) {
        outbind_set_proto(&s.bind, chosen);
    } else if (to_off) {
        outbind_set_proto(&s.bind, 0u);
        s.off_picked = true;
    } else {
        s.off_picked = false;
    }
    if (s.bind.board != had_board) {
        s.refused = -1;         /* an index into the catalogue before */
    }
    s.confirmed = s.bind;
    s.read      = BIND_READ_OK;
    /* A binding the IOmcu holds -- a replacement board, a restore, an edit it
     * did not take -- can count the outputs otherwise: the receiver map
     * follows each output. */
    (void)rxp_map_rekey(&s.bind, true);
    drop_clear_hold();
    pin_take_follow(PIN_TAKE_GRID, &s.bind, true);
    copy_pick_follow(COPY_PICK_GRID, &s.bind, true);
    ou_touched();
}

void outputs_screen_set_reading(const bind_reading_t *r)
{
    if (r == NULL) {
        return;
    }
    if (r->state == BIND_READ_OK) {
        outputs_screen_set_binding(&r->bind);
        rxp_map_confirm(r->number);     /* the map has followed it */
        return;
    }
    if (r->bind.board != s.bind.board || r->state == BIND_READ_NO_BOARD) {
        /* Another board, or one with no pin map: nothing read earlier is a
         * binding of it.  The reading names no protocol, and the selection
         * goes to OFF, picked, as in outputs_screen_set_binding(), so the next binding
         * read keeps it. */
        s.bind = r->bind;
        outbind_trim(&s.bind);
        outbind_set_proto(&s.bind, 0u);
        s.confirmed  = s.bind;
        s.off_picked = true;
    } else {
        /*
         * The pins go back to the last binding a read confirmed.  An edit
         * made since is a write whose outcome is not known, and drawing it
         * would show a binding nobody has read.  The selection stays.
         */
        const uint8_t chosen = s.bind.proto;
        s.bind = s.confirmed;
        outbind_set_proto(&s.bind, chosen);
    }
    s.read = r->state;
    /* A press begun while the binding could be edited does not act on its
     * release, and a hold on UNBIND ALL PINS ends where its state does. */
    if (s.press.hit == HIT_CELL) {
        ui_press_drop(&s.press);
    }
    if (s.read != BIND_READ_ODD) {
        drop_clear_hold();
    }
    pin_take_follow(PIN_TAKE_GRID, &s.bind, outputs_screen_editable());
    copy_pick_follow(COPY_PICK_GRID, &s.bind, outputs_screen_editable());
    ou_touched();
}

bind_read_t outputs_screen_read_state(void) { return s.read; }

bool outputs_screen_editable(void) { return s.read == BIND_READ_OK; }

void outputs_screen_set_apply(outputs_apply_fn fn) { s.apply = fn; }

void outputs_screen_set_result(outputs_result_t r)
{
    if (s.result != r) {
        s.result = r;
        ou_touched();
    }
}

/* A pick says which set is shown and which the next tick joins.  It changes
 * no page, so nothing is written. */
void outputs_screen_select(uint8_t proto)
{
    if (proto >= OUTBIND_PROTOS) {
        return;
    }
    outbind_set_proto(&s.bind, proto);
    s.off_picked = (proto == 0u);
    s.refused = -1;
    pin_take_reset();           /* the card and the reason were the last's */
    copy_pick_close();
    outputs_port_hide();
    ou_touched();
}

/**
 * @brief Every change of the binding goes out at once.  There is no APPLY key: a
 * screen with an unapplied choice on it is a screen that disagrees with the
 * bench, and the operator has no way to see which of the two is driving.
 * Which protocol is selected is not part of the binding and calls nothing.
 */
static void changed(void)
{
    ou_touched();
    /* The receiver map follows its outputs before the binding goes out. */
    (void)rxp_map_rekey(&s.bind, false);
    if (s.apply != NULL) {
        s.apply(&s.bind);
    }
}

/* ---------------------------------------------------------------- geometry */

/** @brief Gives the protocol dropdown's face. */
gfx_rect_t ou_dd_rect(void)
{
    return gfx_rect_make(COL_X, DD_Y, COL_W, DD_H);
}

/**
 * @brief The list's rows: the protocols, then one PROG PORT entry a port.
 * @return how many, those not offered counted
 */
static int pop_rows(void)
{
    return (int)OUTBIND_PROTOS + (int)outputs_screen_port_entries();
}

/**
 * @brief The list: one column of POP_W for the protocols, a second with the
 * S.BUS entries, and one with PROG PORT entries.
 */
gfx_rect_t ou_pop_rect(void)
{
    const int cols = (int)outbind_list_cols()
                     + ((outputs_screen_port_entries() > 0u) ? 1 : 0);
    return gfx_rect_make(POP_X, POP_Y, cols * POP_W,
                         (int)OUTBIND_LIST_ROWS * POP_ROW + 8);
}

/**
 * @brief Row @p i: the protocols OUTBIND_LIST_ROWS to a column from the
 * first, then PROG PORT entry i - OUTBIND_PROTOS in a column of its own,
 * from the same top.  An entry that is not offered has an empty rectangle.
 */
gfx_rect_t ou_pop_row_rect(int i)
{
    const int rows = (int)OUTBIND_LIST_ROWS;
    if (i < (int)OUTBIND_PROTOS
        && !outbind_proto_offered_in(&s.bind, (uint8_t)i)) {
        return gfx_rect_make(0, 0, 0, 0);
    }
    const int col = (i < (int)OUTBIND_PROTOS)
                        ? i / rows : (int)outbind_list_cols();
    const int row = (i < (int)OUTBIND_PROTOS) ? i % rows
                                              : i - (int)OUTBIND_PROTOS;
    return gfx_rect_make(POP_X + col * POP_W + 4, POP_Y + 4 + row * POP_ROW,
                         POP_W - 8, POP_ROW);
}

/** @brief Gives UNBIND ALL PINS' button. */
gfx_rect_t ou_clear_rect(void)
{
    /* In the board view it stands on the IN USE column's foot, over the
     * board switch while that is shown. */
    return s.board_view
               ? gfx_rect_make(OB_CLR_X, outputs_node_board_foot() - OB_CLR_H,
                               OB_CLR_W, OB_CLR_H)
               : gfx_rect_make(COL_X, CLR_Y, COL_W, CLR_H);
}

gfx_rect_t outputs_unbind_rect(void) { return ou_clear_rect(); }

/**
 * @brief UNBIND ALL PINS is drawn, and so takes a hold: a binding read that is
 * not one, and a protocol's column, not a PROG PORT entry's.
 */
bool ou_clear_offered(void)
{
    return s.read == BIND_READ_ODD && outputs_screen_port_shown() < 0;
}

bool outputs_unbind_offered(void) { return ou_clear_offered(); }

/**
 * @brief The grid position of catalogue pin @p i: its index, or on a board
 *        that solders its pins its servo output's place on the connectors
 *        (port_order_cell()).
 * @param i catalogue index
 * @return the grid position; @p i itself for a pin with no cell, which
 *         no caller hands in (they walk the cells)
 */
static int cell_pos(int i)
{
    const uint8_t n = outbind_cell_count(s.bind.board);
    for (uint8_t k = 0; k < n; ++k) {
        if ((int)port_order_cell(s.bind.board, k) == i) {
            return (int)k;
        }
    }
    return i;
}

/** @brief Gives the rectangle of cell @p i. */
gfx_rect_t ou_cell_rect(int i)
{
    const int pos = cell_pos(i);
    const int col = pos / GRID_ROWS, row = pos % GRID_ROWS;
    return gfx_rect_make(GRID_X + col * (CELL_W + CELL_GAP),
                         GRID_Y + row * (CELL_H + ROW_GAP),
                         CELL_W, CELL_H);
}

/**
 * @brief Where a COPY S.BUS pin's channel list may stand: the body above
 *        the alert band.
 * @return the box, body pixels
 */
static gfx_rect_t copy_bounds(void)
{
    return gfx_rect_make(0, 0, SCREEN_W, OU_FOOT);
}

/**
 * @brief Whether (@p x, @p y) lies in @p r.
 * @param r the rectangle; its right and bottom edges are outside
 * @param x the column
 * @param y the line
 * @return true when (@p x, @p y) lies in @p r
 */
static bool inside(gfx_rect_t r, int x, int y)
{
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

/**
 * @brief Finds the cell at (@p x, @p y).
 * @param x the column, body pixels
 * @param y the line, body pixels
 * @return the pin's catalogue entry, -1 for no cell
 */
static int cell_at(int x, int y)
{
    /* Once, not per pin: the count is a board-table lookup and this runs on
     * every touch event. */
    const int n = (int)outbind_cell_count(s.bind.board);
    for (int k = 0; k < n; ++k) {
        const int i = (int)outbind_cell_index(s.bind.board, (uint8_t)k);
        if (inside(ou_cell_rect(i), x, y)) {
            return i;
        }
    }
    return -1;
}

gfx_rect_t outputs_grid_rect(outputs_grid_part_t part)
{
    if (part == OUTPUTS_GRID_FACE) {
        return ou_dd_rect();
    }
    if (part == OUTPUTS_GRID_CELL) {
        return (outbind_cell_count(s.bind.board) > 0u)
                   ? ou_cell_rect((int)port_order_cell(s.bind.board, 0u))
                   : gfx_rect_make(0, 0, 0, 0);
    }
    /* LAST WRITE and the result under it, as draw_left() lays them out. */
    const int lines = outputs_wrap(NULL, gfx_rect_make(COL_X, 0, COL_W, 36),
                                   RESULT_PITCH, outputs_result_text(), 2,
                                   OU_FONT_HEAD, outputs_result_color(),
                                   false);
    const int top = RESULT_Y + (2 - lines) * RESULT_PITCH - LAST_ABOVE;
    return gfx_rect_make(COL_X, top, COL_W, OU_FOOT - top);
}

/* ------------------------------------------------------------------- input */

void outputs_screen_set_board_view(bool board)
{
    if (board != s.board_view) {
        s.board_view = board;
        drop_clear_hold();
        pin_take_close();       /* the card is the view's it opened in */
        rx_pick_close();
        copy_pick_close();
        s.open = false;
        ui_press_drop(&s.press);
        outputs_port_set_view(board);
        outputs_screen_invalidate();
        ou_touched();
    }
}

/** @brief Returns the screen to its initial state. */
static void reset(void)
{
    memset(&s, 0, sizeof(s));
    ui_press_drop(&s.press);
    outbind_init(&s.bind);
    s.confirmed = s.bind;
    s.read = BIND_READ_OK;
    s.refused = -1;
    pin_take_reset();
    rx_pick_reset();
    copy_pick_reset();
    outputs_port_reset();
    ui_hold_reset(&s.clear);
    outputs_port_forget_open();
    ou_touched();
}

/**
 * @brief A visit from SETUP opens on the overview: OFF selected, so every bound
 * pin names its protocol and no tap edits.  The operator picks the
 * protocol to edit, and picking OFF again goes back to the overview.  A
 * visit from a workbench's TARGET row opens on the entry that workbench
 * drives (outputs_screen_open_on()), once.  Selecting writes nothing, so
 * opening the screen sends no page.  The pin picker opens on OFF.
 */
static void enter(void)
{
    s.open = false;
    ui_press_drop(&s.press);
    ui_hold_reset(&s.clear);
    outputs_port_open();
}

/** @brief Leaves the screen: the list closes and the holds drop. */
static void leave(void)
{
    s.open = false;
    drop_clear_hold();
    ui_press_drop(&s.press);
    outputs_port_cancel();
    pin_take_close();
    rx_pick_close();
    copy_pick_close();
}

/**
 * @brief The home tag closes an open protocol list without choosing; with none
 * open it leaves the screen.
 * @return true when it closed a list or a card, false to leave the screen
 */
static bool back(void)
{
    if (pin_take_open_in(PIN_TAKE_GRID)) {
        pin_take_close();
        return true;
    }
    if (rx_pick_is_open()) {
        rx_pick_close();
        ou_touched();
        return true;
    }
    if (copy_pick_open_in(COPY_PICK_GRID)) {
        copy_pick_close();
        ou_touched();
        return true;
    }
    if (!s.open) {
        return outputs_port_back();   /* the entry's FUNCTION list */
    }
    s.open = false;
    ui_press_drop(&s.press);
    ou_touched();
    return true;
}

/**
 * @brief UNBIND ALL PINS, held for UI_HOLD_S: the one write the screen asks for
 * while the pages read describe no binding, because it is the way out of
 * that state.  It binds nothing, so it cannot drive a pin.
 */
static void unbind_all(void)
{
    const uint8_t chosen = s.bind.proto;
    const uint16_t board = s.bind.board;
    outbind_init(&s.bind);
    outbind_set_board(&s.bind, board);
    outbind_set_proto(&s.bind, chosen);
    changed();
}

/**
 * @brief Runs the screen for one frame.
 * @param dt_s the frame's time, s
 */
static void tick(float dt_s)
{
    outputs_port_tick();
    pin_take_tick(dt_s);
    rx_pick_tick(dt_s);
    copy_pick_tick(dt_s);
    if (ui_hold_flashing(&s.clear)) {
        ui_hold_flash_step(&s.clear, dt_s);
        ou_touched();      /* the flash's frames */
    }
    if (s.press.hit != HIT_CLEAR) {
        return;
    }
    if (!ou_clear_offered()) {
        /* The key went: the press with it, a flash under way runs on. */
        ui_hold_spend(&s.clear);
        ui_press_drop(&s.press);
        ou_touched();
        return;
    }
    if (ui_hold_tick(&s.clear, dt_s)) {
        unbind_all();
    }
    ou_touched();      /* the fill follows the hold */
}

/**
 * @brief What stands beside the grid's binding for a move (pin_take.h).
 * @param ctx takes it; its arrays hold until the next call
 */
void ou_take_ctx(outbind_take_ctx_t *ctx)
{
    static uint8_t ports[LINK_PG_PORTS_MAX];
    static uint64_t iface[OUTPUTS_IFACE_COUNT];
    for (uint8_t n = 0; n < LINK_PG_PORTS_MAX; ++n) {
        ports[n] = (n < outputs_screen_port_entries())
                       ? outputs_screen_port_pin(n) : OUTBIND_NO_GPIO;
    }
    outputs_iface_read(iface);
    *ctx = (outbind_take_ctx_t){
        .read = outputs_screen_editable(), .ports = ports,
        .pwm_ports = outputs_port_pins(), .port_count = LINK_PG_PORTS_MAX,
        .ifaces = iface, .iface_count = OUTPUTS_IFACE_COUNT,
    };
}

/**
 * @brief A tap on cell @p index another protocol, a port or an interface
 *        holds: the card over the two columns away from the cell, which it
 *        never covers, or the reason line.
 * @param index the cell's catalogue entry
 * @return true when the tap was the card's
 */
static bool take_tap(int index)
{
    outbind_take_ctx_t ctx;
    ou_take_ctx(&ctx);
    const int far = (cell_pos(index) / GRID_ROWS < 2) ? 2 : 0;
    const gfx_rect_t card = gfx_rect_make(
        GRID_X + far * (CELL_W + CELL_GAP), GRID_Y, 2 * CELL_W + CELL_GAP,
        GRID_ROWS * CELL_H + (GRID_ROWS - 1) * ROW_GAP - 4);
    return pin_take_tap(PIN_TAKE_GRID, &s.bind, (uint8_t)index, &ctx, card);
}

/**
 * @brief Whether a port, an interface or another protocol holds pin
 *        @p index: OFF takes a press on it, to say why it moves nothing.
 * @param index the pin's catalogue entry
 * @return true when one does
 */
static bool spoken_for(uint8_t index)
{
    return outbind_group_of(&s.bind, index) != 0u || ou_prog_taken(index)
           || ou_iface_taken(index) != OUTPUTS_IFACE_NONE;
}

/**
 * @brief Takes a touch event of the screen.
 * @param evt the event; NULL is ignored
 */
static void event(const touch_event_t *evt)
{
    if (evt == NULL) {
        return;
    }
    const int x = evt->point.x, y = evt->point.y;

    /* PORT PWM OFF is a stop and acts on its press under every modal: the
     * card, the receiver list, the COPY S.BUS channel list and the protocol
     * list close, and the press goes on to the segment. */
    if ((s.open || pin_take_open_in(PIN_TAKE_GRID) || rx_pick_is_open()
         || copy_pick_open_in(COPY_PICK_GRID))
        && outputs_port_stop_press(evt)) {
        s.open = false;
        ui_press_drop(&s.press);
        pin_take_close();
        rx_pick_close();
        copy_pick_close();
        ou_touched();
    }

    /* The card takes every press while it is up. */
    if (pin_take_open_in(PIN_TAKE_GRID)) {
        outbind_take_ctx_t ctx;
        outbind_t after;
        ou_take_ctx(&ctx);
        if (pin_take_event(evt, &s.bind, &ctx, &after) == PIN_TAKE_MOVE) {
            s.bind = after;
            s.refused = -1;
            changed();
        }
        ou_touched();
        return;
    }
    /* The receiver list of a PWM output takes every press while it is up. */
    if (rx_pick_is_open()) {
        (void)rx_pick_event(evt);
        ou_touched();
        return;
    }
    /* The channel list of a COPY S.BUS pin takes every press while it is up. */
    if (copy_pick_open_in(COPY_PICK_GRID)) {
        outbind_t after;
        if (copy_pick_event(evt, &s.bind, &after) == COPY_PICK_WRITE) {
            s.bind = after;
            s.refused = -1;
            changed();
        }
        ou_touched();
        return;
    }
    /* The second tap of a double tap on the card or the list is spent.  A
     * press that stops an output is not: PORT PWM OFF acts in the box as
     * outside. */
    if ((pin_take_spends(PIN_TAKE_GRID, evt)
         || copy_pick_spends(COPY_PICK_GRID, evt) || rx_pick_spends(evt))
        && !outputs_port_stop_press(evt)) {
        return;
    }

    if (!s.open && (outputs_port_event(evt) || outputs_unbind_event(evt))) {
        return;
    }

    if (evt->type == TOUCH_EVENT_DOWN) {
        if (ui_press_taken(&s.press, evt)) {
            return;             /* one press at a time */
        }
        if (s.open) {
            for (int i = 0; i < pop_rows(); ++i) {
                if (inside(ou_pop_row_rect(i), x, y)) {
                    if (ui_press_down(&s.press, evt, HIT_POP)) {
                        s.hit_index = i;
                        ou_touched();
                    }
                    return;
                }
            }
            /* A press anywhere else closes it without choosing: an open list
             * must not be a trap. */
            s.open = false; ui_press_drop(&s.press); ou_touched(); return;
        }
        if (inside(ou_dd_rect(), x, y)) {
            if (ui_press_down(&s.press, evt, HIT_DD)) {
                ou_touched();
            }
            return;
        }
        /* A binding that is not confirmed takes no press on a pin, and
         * OFF, which edits none, only on a pin something holds, to say
         * why: the reason is under the protocol. */
        const int c = outputs_screen_editable() ? cell_at(x, y) : -1;
        if (c >= 0 && (ou_chosen_proto()->max_pins != 0u
                       || spoken_for((uint8_t)c))
            && ui_press_down(&s.press, evt, HIT_CELL)) {
            s.hit_index = c;
            ou_touched();
        }
        return;
    }

    if (evt->type != TOUCH_EVENT_UP || !ui_press_mine(&s.press, evt)) {
        return;
    }
    const int kind = ui_press_up(&s.press), index = s.hit_index;

    /* A release the finger did not make ends the press and picks
     * nothing. */
    const bool tap = touch_event_is_tap_up(evt);

    if (tap && kind == HIT_DD && inside(ou_dd_rect(), x, y)) {
        s.open = true; ou_touched();
    } else if (tap && kind == HIT_POP
               && inside(ou_pop_row_rect(index), x, y)) {
        s.open = false;
        if (index < (int)OUTBIND_PROTOS) {
            outputs_screen_select((uint8_t)index);
        } else {
            outputs_screen_select_port((uint8_t)(port_order_port(
                (unsigned)(index - (int)OUTBIND_PROTOS),
                outputs_screen_port_entries()) - 1u));
        }
    } else if (tap && kind == HIT_CELL
               && inside(ou_cell_rect(index), x, y)) {
        /* A refused tick is not silent: the cell flashes nothing, but the
         * count under the protocol does not move and the reason is printed
         * in the cell or under the protocol.  A PWM clash names the pin
         * tapped there.  The reason line names this tap or nothing: a
         * refusal the tap before left goes first. */
        pin_take_forget_why();
        const int rx_ch = rxp_cell_channel(&s.bind, (uint8_t)index);
        if (!outputs_screen_editable()) {
            ou_touched();
        } else if (s.bind.proto == OUTBIND_PROTO_COPY
                   && outbind_copy_ch(&s.bind, (uint8_t)index) != 0u) {
            /* A pin that copies a channel: its channels, or REMOVE. */
            s.refused = -1;
            (void)copy_pick_open(COPY_PICK_GRID, &s.bind, (uint8_t)index,
                                 ou_cell_rect(index), copy_bounds());
            ou_touched();
        } else if (s.bind.proto == 0u && rx_ch >= 0) {
            /* The overview: a PWM output takes a channel of the receiver. */
            s.refused = -1;
            (void)rx_pick_open((unsigned)rx_ch, (uint8_t)index,
                               ou_cell_rect(index),
                               gfx_rect_make(0, 0, SCREEN_W, OU_FOOT));
            ou_touched();
        } else if (take_tap(index)) {
            s.refused = -1;     /* the card asks, or the line says why */
            ou_touched();
        } else if (ou_clashes((uint8_t)index)) {
            s.refused = index;
            ou_touched();
        } else if (!ou_prog_taken((uint8_t)index)
                   && ou_iface_taken((uint8_t)index) == OUTPUTS_IFACE_NONE
                   && outbind_toggle(&s.bind, (uint8_t)index)) {
            s.refused = -1;
            changed();
            /* A pin ticked as a copy asks which channel it copies. */
            if (outbind_copy_ch(&s.bind, (uint8_t)index) != 0u) {
                (void)copy_pick_open(COPY_PICK_GRID, &s.bind, (uint8_t)index,
                                     ou_cell_rect(index), copy_bounds());
            }
        }
    } else {
        ou_touched();
    }
}

bool outputs_unbind_event(const touch_event_t *evt)
{
    const int x = evt->point.x, y = evt->point.y;
    if (evt->type == TOUCH_EVENT_DOWN) {
        if (ui_press_mine(&s.press, evt)) {
            drop_clear_hold();  /* its release was lost */
        }
        if (!ou_clear_offered() || !inside(ou_clear_rect(), x, y)) {
            return false;
        }
        if (!ui_press_down(&s.press, evt, HIT_CLEAR)) {
            return true;        /* another finger has the press */
        }
        ui_hold_begin(&s.clear, TX_HOLD_HINT_UNBIND);
        ou_touched();
        return true;
    }
    if (s.press.hit != HIT_CLEAR || !ui_press_mine(&s.press, evt)) {
        return false;
    }
    if (evt->type == TOUCH_EVENT_MOVE) {
        /* A finger that slides off the key abandons the hold, as on every
         * held control (ui_hold_leave()). */
        if (ui_press_slid(&s.press, &s.clear, evt, ou_clear_rect())) {
            ou_touched();
        }
    } else if (evt->type == TOUCH_EVENT_UP) {
        ui_press_drop(&s.press);
        /* The hold acts when it completes, not on the release. */
        (void)ui_hold_end(&s.clear, evt, ou_clear_rect());
        ou_touched();
    }
    return true;
}

/**
 * @brief Touch events were lost between two frames, so this screen's record of what
 * is on the glass cannot be trusted.  A hit held open acts on its release,
 * and the GT911 reuses track ids: a later contact that began somewhere else
 * would be taken for this one's release and apply a change nobody asked for.
 */
static void cancel(void)
{
    ui_press_drop(&s.press);
    s.hit_index = -1;
    pin_take_cancel();          /* a press on the card's buttons, too */
    rx_pick_cancel();
    copy_pick_cancel();
    /* And a segment acts on its release, as a pin does. */
    outputs_port_cancel();
    /* And a hold completes on a timer: one whose release went missing would
     * finish with nothing on the glass. */
    ui_hold_reset(&s.clear);
    outputs_screen_invalidate();
}

/**
 * @brief ui_screen_t's covered: the protocol list, the FUNCTION list or
 *        the card.
 * @return true while one is up
 */
static bool covered(void)
{
    return s.open || outputs_port_fn_open()
           || pin_take_open_in(PIN_TAKE_GRID) || rx_pick_is_open()
           || copy_pick_open_in(COPY_PICK_GRID);
}

/** @brief The screen's table. */
static const ui_screen_t s_screen = {
    .covered = covered,
    .title  = "OUTPUTS",
    .reset  = reset,
    .enter  = enter,
    .leave  = leave,
    .tick   = tick,
    .event  = event,
    .cancel = cancel,
    .render = ou_render,
    .back   = back,
    .invalidate = outputs_screen_invalidate,
};

const ui_screen_t *outputs_screen(void) { return &s_screen; }
