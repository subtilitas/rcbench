/**
 * @file
 * @brief The grid view's reasons, cells and drawing.  See outputs_screen.h;
 *        the state and the geometry are outputs_screen.c's
 *        (outputs_grid_int.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "outputs_grid_int.h"

#include <stdio.h>
#include <string.h>

#include "copy_pick.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "link_pages_rx.h"
#include "outputs_node.h"
#include "pin_take.h"
#include "port_name.h"
#include "rx_pass_map.h"
#include "rx_pick.h"
#include "ports_view.h"
#include "ui_pinlist.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/* ------------------------------------------------------------------ render */

/**
 * @brief Whether the word after the spaces at @p brk is digits alone.
 *
 * @param brk  A break: a space, and the rest of the text after it.
 * @return true when one or more digits follow the spaces and end at a
 *         space or at the end of the text.
 */
static bool number_follows(const char *brk)
{
    while (*brk == ' ') {
        ++brk;
    }
    const char *d = brk;
    while (*d >= '0' && *d <= '9') {
        ++d;
    }
    return d > brk && (*d == ' ' || *d == '\0');
}

int outputs_wrap(gfx_canvas_t *c, gfx_rect_t box, int pitch, const char *text,
                 int max_lines, const gfx_font_t *font, gfx_color_t ink,
                 bool center)
{
    const int cell = gfx_text_width(font, " ", 1);
    const int cells = (cell > 0) ? box.w / cell : 0;
    int lines = 0;
    const char *at = (text != NULL) ? text : "";
    while (*at == ' ') {
        ++at;
    }
    while (*at != '\0' && lines < max_lines) {
        size_t len = strlen(at);
        if (lines + 1 < max_lines && gfx_text_cells(at) > cells) {
            /* Up to the last space in the line, or the whole width where
             * none falls in it. */
            const size_t fit = gfx_text_prefix(at, cells);
            size_t cut = fit;
            while (cut > 0u && at[cut] != ' ') {
                --cut;
            }
            /* A number goes down with the word before it: "PORT" over "1"
             * would leave the number alone on the next line. */
            if (cut > 0u && number_follows(at + cut)) {
                size_t word = cut - 1u;
                while (word > 0u && at[word] != ' ') {
                    --word;
                }
                cut = (word > 0u) ? word : cut;
            }
            len = (cut > 0u) ? cut : fit;
        }
        if (c != NULL) {
            /* The line, cut to the buffer where it is longer. */
            char buf[96];
            snprintf(buf, sizeof(buf), "%.*s", (int)len, at);
            const int x = center
                              ? box.x + (box.w
                                         - gfx_text_width(font, buf, 1)) / 2
                              : box.x;
            gfx_text(c, x, box.y + lines * pitch, buf, font, ink, 1);
        }
        at += len;
        while (*at == ' ') {
            ++at;
        }
        ++lines;
    }
    return lines;
}

const char *outputs_result_word(outputs_result_t r)
{
    switch (r) {
    case OUTPUTS_OK:      return TR(OUT_WRITTEN);
    case OUTPUTS_NO_LINK: return TR(OUT_NO_LINK);
    case OUTPUTS_REFUSED: return TR(OUT_REFUSED);
    case OUTPUTS_IDLE:
    default:              return TR(OUT_NOT_WRITTEN);
    }
}

const char *outputs_result_text(void) { return outputs_result_word(s.result); }

outputs_result_t outputs_screen_result(void) { return s.result; }

gfx_color_t outputs_result_ink(outputs_result_t r)
{
    switch (r) {
    case OUTPUTS_OK:      return UI_OK;
    case OUTPUTS_REFUSED: return UI_DANGER;
    case OUTPUTS_NO_LINK:
    case OUTPUTS_IDLE:
    default:              return UI_TEXT_FAINT;
    }
}

gfx_color_t outputs_result_color(void) { return outputs_result_ink(s.result); }

/**
 * @brief The pins protocol @p p can hold on @p b's board: its own cap and
 *        the page's slots, and no more than the grid has cells (four on a
 *        board that solders its pins).
 * @param b the binding, for its board
 * @param p the protocol
 * @return the most pins @p p takes here
 */
static uint8_t pins_cap(const outbind_t *b, const outbind_proto_t *p)
{
    uint8_t cap = (p->max_pins < LINK_OUT_SLOTS) ? p->max_pins
                                                 : (uint8_t)LINK_OUT_SLOTS;
    const uint8_t cells = outbind_cell_count(b->board);
    if (outbind_roles(b->board) != NULL && cells < cap) {
        cap = cells;
    }
    return cap;
}

/**
 * @brief The binding can arrive from outside -- read off the wire, or restored --
 * so the index is never trusted to be one this build knows.
 */
const outbind_proto_t *ou_chosen_proto(void)
{
    const uint8_t i = (s.bind.proto < OUTBIND_PROTOS) ? s.bind.proto : 0u;
    return &outbind_protos()[i];
}

/*
 * Why no pin can be ticked, when none can.
 *
 * The rules are in out_bind and they are right, but a board drawn entirely
 * in grey with no reason beside it is a screen that looks broken: PPM
 * carries eight channels on one pin, so a single servo pin already bound
 * leaves seven free and greys the whole board -- correct, and
 * indistinguishable from a fault without this line.
 *
 * A binding that is not confirmed comes first, because then no rule of the
 * protocol is what stops the tap.  OFF says what it is for.  Otherwise only
 * when the protocol takes pins and none can be added, so the line appears
 * when it explains something and not otherwise.
 */
bool outputs_screen_reason(char *buf, size_t cap)
{
    if (buf == NULL || cap == 0u) {
        return false;
    }
    buf[0] = '\0';
    if (outputs_screen_port_shown() >= 0) {
        return outputs_screen_port_reason(buf, cap);
    }
    if (s.read == BIND_READ_NONE) {
        snprintf(buf, cap, "%s", TR(OUT_NOT_READ));
        return true;
    }
    if (s.read == BIND_READ_ODD) {
        snprintf(buf, cap, "%s", TR(OUT_NOT_MAPPED));
        return true;
    }
    /* Why the pin tapped last is not one to ask about comes first: it
     * answers the tap. */
    outbind_take_ctx_t ctx;
    ou_take_ctx(&ctx);
    return pin_take_reason(PIN_TAKE_GRID, &s.bind, &ctx, buf, cap)
           || outputs_reason_of(&s.bind, buf, cap)
           || outputs_clash_reason(&s.bind, s.refused, outputs_port_pins(),
                                   LINK_PG_PORTS_MAX, buf, cap)
           || outputs_write_reason(buf, cap);
}

bool outputs_reason_of(const outbind_t *b, char *buf, size_t cap)
{
    if (buf == NULL || cap == 0u) {
        return false;
    }
    buf[0] = '\0';
    if (b == NULL) {
        return false;
    }
    const outbind_proto_t *p =
        &outbind_protos()[(b->proto < OUTBIND_PROTOS) ? b->proto : 0u];
    if (p->max_pins == 0u) {
        snprintf(buf, cap, "%s", TR(OUT_OFF_VIEW));
        return true;
    }
    if (b->proto == OUTBIND_PROTO_COPY && !outbind_has_sbus(b)) {
        snprintf(buf, cap, "%s", TR(OUT_COPY_NEEDS_BUS));
        return true;
    }
    const uint8_t n = outbind_chosen(b);
    const uint8_t lim = pins_cap(b, p);
    const uint8_t used_ch = outbind_channels_used(b);
    const uint8_t used_sl = outbind_chosen_total(b);
    if (n >= lim) {
        snprintf(buf, cap,
                 (lim == 1u) ? TR(OUT_TAKES_PIN) : TR(OUT_TAKES_PINS),
                 p->name, (unsigned)lim);
        return true;
    }
    if (used_sl >= (uint8_t)LINK_OUT_SLOTS) {
        snprintf(buf, cap, TR(OUT_ALL_SLOTS), (unsigned)LINK_OUT_SLOTS);
        return true;
    }
    if ((unsigned)used_ch + p->channels > (unsigned)LINK_OUT_CHANNELS) {
        snprintf(buf, cap,
                 (p->channels == 1u) ? TR(OUT_NEEDS_CHANNEL)
                                     : TR(OUT_NEEDS_CHANNELS),
                 (unsigned)p->channels,
                 (unsigned)(LINK_OUT_CHANNELS - used_ch));
        return true;
    }
    return false;
}

outputs_cell_t outputs_screen_cell(uint8_t index, char *label, size_t cap)
{
    if (label != NULL && cap != 0u) {
        label[0] = '\0';
    }
    if (index >= outbind_pin_count(s.bind.board)) {
        return OUTPUTS_CELL_NONE;
    }
    const outbind_pin_t *pin = &outbind_pins(s.bind.board)[index];
    const uint8_t proto = (s.bind.proto < OUTBIND_PROTOS) ? s.bind.proto : 0u;
    const uint8_t held = outbind_group_of(&s.bind, index);
    /* What holds the pin, or the pad number printed on the board, so an
     * operator counting pads and one reading GPIOs both find it.  A pin
     * ticked in the selected protocol shows its pad: the protocol is the
     * one named in the list. */
    if (pin->reserved) {
        if (label != NULL) {
            snprintf(label, cap, "%s", outputs_holder_name(pin));
        }
        return OUTPUTS_CELL_RESERVED;
    }
    if (ou_prog_taken(index)) {
        if (label != NULL) {
            snprintf(label, cap, "%s", TR(OUT_PROG_PORT));
        }
        return OUTPUTS_CELL_RESERVED;
    }
    const outputs_iface_t iface = ou_iface_taken(index);
    if (iface != OUTPUTS_IFACE_NONE) {
        if (label != NULL) {
            snprintf(label, cap, "%s", outputs_iface_name(iface));
        }
        return OUTPUTS_CELL_RESERVED;
    }
    if (held != 0u && held != proto) {
        if (label != NULL) {
            outputs_held_name(&s.bind, index, label, cap);
        }
        return OUTPUTS_CELL_HELD;
    }
    /* Free, and the PWM generator cannot take it beside what it carries:
     * held by the pin it clashes with, which the line names. */
    if (ou_clashes(index)) {
        if (label != NULL) {
            (void)outputs_clash_label(&s.bind, index, outputs_port_pins(),
                                      LINK_PG_PORTS_MAX, label, cap);
        }
        return OUTPUTS_CELL_HELD;
    }
    if (label != NULL && held == OUTBIND_PROTO_COPY) {
        /* A copy says which channel it carries, where other pins say the
         * pad: the active output is always visible. */
        outputs_held_name(&s.bind, index, label, cap);
    } else if (label != NULL) {
        /* A soldered output is named by its role, so the line under it is
         * its GPIO, the pin the lead is on. */
        char role[8];
        if (port_name_place(s.bind.board, pin->gpio, role, sizeof(role))) {
            (void)ui_pin_name(label, cap, pin->gpio);
        } else {
            snprintf(label, cap, "PAD %u", (unsigned)pin->pad);
        }
    }
    return (held != 0u) ? OUTPUTS_CELL_TICKED : OUTPUTS_CELL_FREE;
}

void outputs_unbind_draw(gfx_canvas_t *c)
{
    /* The key goes once the binding it clears is written; its flash shows
     * where it was. */
    if (!ou_clear_offered() && !ui_hold_flashing(&s.clear)) {
        return;
    }
    /* Danger red as it is held, as the other held controls fade to the
     * colour of what they are about to do. */
    const gfx_rect_t k = ou_clear_rect();
    const gfx_color_t fill = ui_hold_button_fill(UI_PANEL, UI_DANGER,
                                                 &s.clear);
    gfx_fill_chamfer_rect_ex(c, k.x, k.y, k.w, k.h, 10, 0, 10, 0, fill);
    gfx_draw_chamfer_rect_ex(c, k.x, k.y, k.w, k.h, 10, 0, 10, 0, UI_DANGER);
    /* Centered, 10px in from either end: on the grid in the label face, two
     * lines at most; on the narrower board view's key in 8 x 16, four. */
    const char *label = TR(OUT_HOLD_UNBIND);
    const gfx_font_t *font = s.board_view ? OU_FONT_FINE : OU_FONT_LABEL;
    const int pitch = s.board_view ? OB_WHY_FINE : OU_LINE;
    const int most = s.board_view ? 4 : 2;
    const int h = gfx_text_height(font, 1);
    const gfx_rect_t in = gfx_rect_make(k.x + 10, k.y, k.w - 20, h);
    const gfx_color_t ink = !ui_hold_flashing(&s.clear) ? UI_TEXT
                            : ui_is_light(fill) ? GFX_BLACK : GFX_WHITE;
    const int lines = outputs_wrap(NULL, in, pitch, label, most, font, ink,
                                   true);
    (void)outputs_wrap(c,
                       gfx_rect_make(in.x, k.y + (k.h - h) / 2
                                               - (lines - 1) * pitch / 2,
                                     in.w, h),
                       pitch, label, most, font, ink, true);
}

/**
 * @brief Draws the left column.
 * @param c the canvas
 */
static void draw_left(gfx_canvas_t *c)
{
    if (outputs_screen_port_shown() >= 0) {
        outputs_port_draw(c, ou_dd_rect(), ui_press_on(&s.press, HIT_DD),
                          s.open);
        return;
    }
    const outbind_proto_t *p = ou_chosen_proto();

    gfx_text(c, COL_X, COL_Y, TR(OUT_PROTOCOL), OU_FONT_LABEL, UI_TEXT_FAINT,
             1);

    ui_choice_face(c, ou_dd_rect(),
                   outputs_proto_name((uint8_t)(p - outbind_protos())),
                   ui_press_on(&s.press, HIT_DD), s.open);

    char buf[96];
    /* OFF takes no pin, so a count of its pins says nothing. */
    if (p->max_pins != 0u) {
        const uint8_t n = outbind_chosen(&s.bind);
        const uint8_t cap = pins_cap(&s.bind, p);
        snprintf(buf, sizeof(buf), TR(OUT_PINS_OF), (unsigned)n,
                 (unsigned)cap);
        gfx_text(c, COL_X, COUNT_Y, buf, OU_FONT_LABEL, UI_TEXT_DIM, 1);
    }

    if (p->channels > 1u) {
        snprintf(buf, sizeof(buf), TR(OUT_CHANNELS_ON_PIN),
                 (unsigned)p->channels);
        gfx_text(c, COL_X, CHAN_Y, buf, OU_FONT_LABEL, UI_TEXT_FAINT, 1);
    }

    if (outputs_screen_reason(buf, sizeof(buf))) {
        (void)outputs_wrap(c, gfx_rect_make(COL_X, REASON_Y, COL_W, 20),
                           OU_LINE, buf, 2, OU_FONT_LABEL, UI_WARN, false);
    }

    outputs_unbind_draw(c);
    outputs_node_sw_draw(c, false);

    /* The result in the head face, on a second line where it is wider
     * than the column, its last line ending on the column's foot; LAST
     * WRITE right above its first. */
    const int lines = outputs_wrap(NULL, gfx_rect_make(COL_X, 0, COL_W, 36),
                                   RESULT_PITCH, outputs_result_text(), 2,
                                   OU_FONT_HEAD, outputs_result_color(), false);
    const int ry = RESULT_Y + (2 - lines) * RESULT_PITCH;
    gfx_text(c, COL_X, ry - LAST_ABOVE, TR(OUT_LAST_WRITE), OU_FONT_LABEL,
             UI_TEXT_FAINT, 1);
    (void)outputs_wrap(c, gfx_rect_make(COL_X, ry, COL_W, 36), RESULT_PITCH,
                       outputs_result_text(), 2, OU_FONT_HEAD, outputs_result_color(),
                       false);
}

/**
 * @brief Draws one pin's cell.
 * @param c the canvas
 * @param i the pin's catalogue entry, from 0
 */
static void draw_cell(gfx_canvas_t *c, int i)
{
    const outbind_pin_t *pin = &outbind_pins(s.bind.board)[i];
    const gfx_rect_t r = ou_cell_rect(i);
    const uint8_t proto = (s.bind.proto < OUTBIND_PROTOS) ? s.bind.proto : 0u;
    const uint8_t held = outbind_group_of(&s.bind, (uint8_t)i);
    const bool on = (held != 0u && held == proto);
    /* Held by a protocol that is not the one being edited.  That is a choice
     * somebody made and can undo from the other protocol, so it is drawn
     * grey; the IOmcu's reserved pins stay red. */
    const bool elsewhere = (held != 0u && held != proto);
    const bool down = (ui_press_on(&s.press, HIT_CELL) && s.hit_index == i);
    /*
     * A binding no read has confirmed is drawn the way a pin that cannot be
     * ticked is: no accent, dim ink, and its ticks filled like the pins of
     * another protocol.  It is shown, and not offered.
     */
    const bool live = outputs_screen_editable();
    /* The pin of the PROG PORT entry shown: lit, as a ticked pin is, and
     * read-only. */
    const bool port_lit = ou_shown_port_pin() != OUTPUTS_NO_PIN
                          && pin->gpio == ou_shown_port_pin()
                          && ou_prog_taken((uint8_t)i);
    const bool reserved = pin->reserved
                          || (ou_prog_taken((uint8_t)i) && !port_lit)
                          || ou_iface_taken((uint8_t)i) != OUTPUTS_IFACE_NONE;
    const bool can = live && !reserved && !ou_clashes((uint8_t)i)
                     && outbind_can_add(&s.bind, (uint8_t)i);
    const bool lit = (live && on) || port_lit;
    /* The cell the card asks about keeps an accent edge while it is up. */
    const bool asked = pin_take_open_in(PIN_TAKE_GRID)
                       && pin_take_index() == i;

    gfx_fill_chamfer_rect_ex(c, r.x, r.y, r.w, r.h, 8, 0, 8, 0,
                             down ? UI_PANEL_HI : UI_PANEL);
    gfx_draw_chamfer_rect_ex(c, r.x, r.y, r.w, r.h, 8, 0, 8, 0,
                             (lit || asked) ? UI_ACCENT : UI_EDGE);

    /* The box: filled when chosen, hollow when free, and struck through when
     * the pin is spoken for.  It sits beside the name, above the line that
     * says what holds the pin. */
    const int bx = r.x + CELL_PAD, by = r.y + CELL_PAD;
    gfx_color_t edge = reserved ? UI_DANGER
                                     : ((lit || can) ? UI_ACCENT : UI_EDGE_HI);
    gfx_draw_chamfer_rect_ex(c, bx, by, BOX, BOX, 4, 0, 4, 0, edge);
    if (lit) {
        gfx_fill_chamfer_rect_ex(c, bx + 5, by + 5, BOX - 10, BOX - 10,
                                 3, 0, 3, 0, UI_ACCENT);
    } else if (elsewhere || on) {
        /* Filled, so it reads as taken rather than free, and dim, so it does
         * not read as this protocol's. */
        gfx_fill_chamfer_rect_ex(c, bx + 5, by + 5, BOX - 10, BOX - 10,
                                 3, 0, 3, 0, UI_EDGE_HI);
    } else if (reserved) {
        for (int k = 5; k < BOX - 5; ++k) {
            gfx_fill_rect(c, bx + k, by + k, 2, 2, UI_DANGER);
        }
    }

    char name[UI_PIN_NAME_SIZE];
    if (!port_name_place(s.bind.board, pin->gpio, name, sizeof(name))) {
        (void)ui_pin_name(name, sizeof(name), pin->gpio);
    }
    gfx_color_t ink = reserved ? UI_TEXT_FAINT
                                    : ((lit || can) ? UI_TEXT : UI_TEXT_DIM);
    gfx_text(c, bx + BOX + 10, r.y + 6, name, OU_FONT_PIN, ink, 1);

    /* Under the box and the name, from the box's left edge: 18 cells,
     * 144px of the cell's 167. */
    char label[32];
    gfx_color_t lc = UI_TEXT_FAINT;
    switch (outputs_screen_cell((uint8_t)i, label, sizeof(label))) {
    case OUTPUTS_CELL_RESERVED: lc = port_lit ? UI_TEXT : UI_DANGER; break;
    case OUTPUTS_CELL_HELD:
        /* What holds a pin another protocol has, in full ink in every
         * protocol's view and on the overview (OFF); a PWM clash's line
         * stays dim.  Dim again while the binding is not confirmed. */
        lc = (live && elsewhere) ? UI_TEXT : UI_TEXT_DIM;
        break;
    default:
        break;
    }
    gfx_text(c, r.x + CELL_PAD, r.y + CELL_LABEL_Y, label, OU_FONT_FINE, lc,
             1);

    /* A PWM output the receiver feeds says which channel, right of the line
     * when the line leaves room. */
    const int rx_k = rxp_cell_channel(&s.bind, (uint8_t)i);
    const uint16_t rx_e = (rx_k >= 0) ? rxp_map_get((unsigned)rx_k) : 0u;
    if ((rx_e & LINK_RP_MAP_CH) != 0u) {
        char tag[16];
        if ((rx_e & LINK_RP_MAP_REVERSE) != 0u) {
            snprintf(tag, sizeof(tag), TR(RXP_CELL_TAG_REV),
                     (unsigned)(rx_e & LINK_RP_MAP_CH));
        } else {
            snprintf(tag, sizeof(tag), TR(RXP_CELL_TAG),
                     (unsigned)(rx_e & LINK_RP_MAP_CH));
        }
        const int tw = gfx_text_width(OU_FONT_FINE, tag, 1);
        if (CELL_PAD + (int)strlen(label) * 8 + 8 + tw <= CELL_W - 12) {
            gfx_text(c, r.x + CELL_W - 12 - tw, r.y + CELL_LABEL_Y, tag,
                     OU_FONT_FINE, UI_ACCENT, 1);
        }
    }
}

/**
 * @brief Draws the open protocol list.
 * @param c the canvas
 */
static void draw_popup(gfx_canvas_t *c)
{
    ui_choice_list(c, ou_pop_rect());
    const outbind_proto_t *p = outbind_protos();
    for (int i = 0; i < (int)OUTBIND_PROTOS; ++i) {
        if (!outbind_proto_offered_in(&s.bind, (uint8_t)i)) {
            continue;
        }
        ui_choice_row(c, ou_pop_row_rect(i), outputs_proto_name((uint8_t)i),
                      outputs_screen_port_shown() < 0
                          && &p[i] == ou_chosen_proto(),
                      ui_press_on(&s.press, HIT_POP)
                          && s.hit_index == i);
    }
    for (int n = 0; n < (int)outputs_screen_port_entries(); ++n) {
        const int i = (int)OUTBIND_PROTOS + n;
        char name[24];
        outputs_port_name((uint8_t)n, name, sizeof(name));
        ui_choice_row(c, ou_pop_row_rect(i), name,
                      outputs_screen_port_shown() == n,
                      ui_press_on(&s.press, HIT_POP)
                          && s.hit_index == i);
    }
}

/**
 * @brief The carrier's ports right of the grid: the PROG PORT shown lit, or
 *        the outputs the selected protocol holds.
 * @param c the canvas
 */
static void draw_ports(gfx_canvas_t *c)
{
    if (!ports_view_on()) {
        return;
    }
    uint8_t lit = 0u;
    const int port = outputs_screen_port_shown();
    if (port >= 0 && port < 4) {
        lit = PORTS_J1(port + 1);
    } else {
        const outbind_proto_t *p = ou_chosen_proto();
        const outbind_proto_t *all = outbind_protos();
        const outbind_pin_t *pins = outbind_pins(s.bind.board);
        uint64_t gpios = 0u;
        const int cells = (int)outbind_cell_count(s.bind.board);
        for (int k = 0; p != NULL && all != NULL && pins != NULL && k < cells;
             ++k) {
            const uint8_t i = outbind_cell_index(s.bind.board, (uint8_t)k);
            const uint8_t g = outbind_group_of(&s.bind, i);
            if (g != 0u && &all[g] == p && pins[i].gpio < 64u) {
                gpios |= (uint64_t)1u << pins[i].gpio;
            }
        }
        lit = ports_view_lit_gpios(gpios);
    }
    const int x = GRID_X + CELL_W + 12;
    ports_view_card(c, gfx_rect_make(x, GRID_Y, SCREEN_W - 8 - x,
                                     PORTS_CARD_H), lit);
}

/** @brief Draws the screen. */
void ou_render(gfx_canvas_t *c, int buffer_index)
{
    /* A row stepped on SETUP moves an interface's pin without a touch
     * here. */
    uint64_t iface[OUTPUTS_IFACE_COUNT];
    outputs_iface_read(iface);
    if (memcmp(iface, s.iface, sizeof(iface)) != 0) {
        memcpy(s.iface, iface, sizeof(iface));
        ou_touched();
    }
    bool stale = true;
    if (buffer_index >= 0 && buffer_index < MAX_FBS) {
        stale = !s.chrome_valid[buffer_index]
                || s.drawn_gen != outputs_screen_revision();
    }
    if (!stale) {
        return;
    }

    gfx_fill_rect(c, 0, 0, c->width, c->height, UI_BG);
    draw_left(c);
    const int cells = (int)outbind_cell_count(s.bind.board);
    for (int k = 0; k < cells; ++k) {
        draw_cell(c, (int)outbind_cell_index(s.bind.board, (uint8_t)k));
    }
    draw_ports(c);
    if (s.open) {
        draw_popup(c);
    }
    if (pin_take_open_in(PIN_TAKE_GRID)) {
        pin_take_draw(c);
    }
    rx_pick_draw(c);
    if (copy_pick_open_in(COPY_PICK_GRID)) {
        copy_pick_draw(c, &s.bind);
    }

    if (buffer_index >= 0 && buffer_index < MAX_FBS) {
        s.chrome_valid[buffer_index] = true;
        s.drawn_gen = outputs_screen_revision();
        /* One framebuffer is now current and the others are not; the next
         * pass into each of them repaints. */
        for (int i = 0; i < MAX_FBS; ++i) {
            if (i != buffer_index) {
                s.chrome_valid[i] = false;
            }
        }
    }
}
