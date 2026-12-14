/**
 * @file
 * @brief LAYOUT on the rbmod carrier.  See layout_wall.h.
 *
 * The carrier's signal connectors as the bottom wall of the bench case
 * shows them, the operator facing the display: J2, then J1, each position
 * a card, positions 4 to 1 left to right.  A card is 115 x 120px: its
 * number in 10 x 20, its role in 12 x 24, the GPIO in 8 x 16 and what it
 * carries now in 8 x 16, or 6 x 12 where that is too wide.  Under each run
 * of positions on one + net a bracket names the net.  Under them the other
 * connectors in two rows of three, one line that a rev 1 board needs work
 * by hand (the help page lists it), and the bottom wall to scale at
 * 5.6px/mm (ports_view.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "layout_wall.h"

#include <stdio.h>
#include <string.h>

#include "layout_screen.h"
#include "outputs_screen.h"
#include "ports_view.h"
#include "ui_layout.h"
#include "ui_text.h"
#include "ui_theme.h"

/** @brief The body's width, 1024px. */
#define SCREEN_W UI_PANEL_W

#define LY_FONT_ROLE  (&gfx_font_16x28)  /**< a connector's name: 16 x 28 */
#define LY_FONT_POS   (&gfx_font_12x24)  /**< a position's role: 12 x 24 */
#define LY_FONT_LABEL (&gfx_font_10x20)  /**< headings, states: 10 x 20 */
#define LY_FONT_FINE  (&gfx_font_8x16)   /**< GPIO and net: 8 x 16 */
#define LY_FONT_BODY  (&gfx_font_12x24)  /**< the note: 12 x 24 */

#define MARGIN  16    /**< the left and right edges, px */
#define CARD_W  115   /**< a position's card */
#define CARD_H  120   /**< its height */
#define CARD_G  8     /**< between cards */
#define CONN_G  24    /**< between J2 and J1 */
#define HEAD_Y  8     /**< the connectors' headings */
#define CARDS_Y 44    /**< the cards' top */
#define NET_Y   (CARDS_Y + CARD_H + 8) /**< the + nets' brackets */
#define PAD     6     /**< a card's inner margin */
#define OTHER_W 325   /**< another connector's card */
#define OTHER_H 48    /**< its height */
#define OTHER_Y 236   /**< the other connectors' first row */
#define OTHER_P 56    /**< their row pitch */
#define NOTE_Y  (OTHER_Y + OTHER_P + OTHER_H + 16) /**< the rev 1 line */
#define BAND_S  560   /**< the wall's scale: 5.6px/mm */
#define BAND_Y  (NOTE_Y + 36) /**< the wall's top */

/**
 * @brief A card's state line at @p x: 8 x 16, or 6 x 12 where 8 x 16 is
 *        wider than @p room.
 * @param c the canvas
 * @param x its left edge
 * @param y its top
 * @param room the width it may take
 * @param text the text
 * @param color its colour
 */
static void text_fit(gfx_canvas_t *c, int x, int y, int room,
                     const char *text, gfx_color_t color)
{
    const gfx_font_t *f = LY_FONT_FINE;
    if (gfx_text_width(f, text, 1) > room) {
        f = &gfx_font_6x12;
        y += 2;
    }
    (void)gfx_text(c, x, y, text, f, color, 1);
}

/**
 * @brief A heading: the connector's name and what it carries.
 * @param c the canvas
 * @param x its left edge
 * @param y its top
 * @param name "J1", or "" for none
 * @param what the heading
 */
static void heading(gfx_canvas_t *c, int x, int y, const char *name,
                    const char *what)
{
    int tx = x;
    if (name[0] != '\0') {
        tx += gfx_text(c, tx, y, name, LY_FONT_ROLE, UI_ACCENT, 1) + 12;
    }
    (void)gfx_text(c, tx, y + 6, what, LY_FONT_LABEL, UI_TEXT_FAINT, 1);
}

/**
 * @brief One position's card.
 * @param c the canvas
 * @param x its left edge
 * @param n the position, from 1
 * @param p the position as layout_screen_pos() gave it
 */
static void draw_pos(gfx_canvas_t *c, int x, int n, const layout_pos_t *p)
{
    const int y = CARDS_Y;
    gfx_fill_chamfer_rect_ex(c, x, y, CARD_W, CARD_H, 8, 0, 8, 0, UI_PANEL);
    gfx_draw_chamfer_rect_ex(c, x, y, CARD_W, CARD_H, 8, 0, 8, 0, UI_EDGE);
    char line[16];
    (void)snprintf(line, sizeof(line), "%d", n);
    (void)gfx_text(c, x + PAD, y + 6, line, LY_FONT_LABEL, UI_TEXT_FAINT, 1);
    (void)gfx_text(c, x + PAD, y + 30, p->role, LY_FONT_POS, UI_TEXT, 1);
    (void)snprintf(line, sizeof(line), "GPIO %u", (unsigned)p->gpio);
    (void)gfx_text(c, x + PAD, y + 60, line, LY_FONT_FINE, UI_TEXT_FAINT, 1);
    const gfx_color_t col = (strcmp(p->state, outputs_proto_name(0u)) == 0)
                                ? UI_TEXT_FAINT : UI_ACCENT;
    text_fit(c, x + PAD, y + 90, CARD_W - 2 * PAD, p->state, col);
}

/**
 * @brief The + nets under a connector's cards: a red bracket under each
 *        run of positions on one net and the net's name.
 * @param c the canvas
 * @param x the connector's left edge
 * @param cn the connector
 */
static void draw_nets(gfx_canvas_t *c, int x, const outbind_conn_t *cn)
{
    int i = 0;
    while (i < 4) {
        const char *net = cn->rail[3 - i];
        int k = i + 1;
        while (k < 4 && strcmp(cn->rail[3 - k], net) == 0) {
            ++k;
        }
        const int bx = x + i * (CARD_W + CARD_G) + 4;
        const int bw = (k - i) * (CARD_W + CARD_G) - CARD_G - 8;
        gfx_fill_rect(c, bx, NET_Y, bw, 2, UI_DANGER);
        (void)gfx_text(c, bx + (bw - gfx_text_width(LY_FONT_FINE, net, 1)) / 2,
                       NET_Y + 6, net, LY_FONT_FINE, UI_TEXT_FAINT, 1);
        i = k;
    }
}

/**
 * @brief Another connector's card: its name, what it carries, its pins.
 * @param c the canvas
 * @param r the board's roles
 * @param o the connector
 * @param x the card's left edge
 * @param y its top
 */
static void draw_other(gfx_canvas_t *c, const outbind_roles_t *r,
                       const outbind_other_t *o, int x, int y)
{
    gfx_fill_chamfer_rect_ex(c, x, y, OTHER_W, OTHER_H, 8, 0, 8, 0, UI_PANEL);
    gfx_draw_chamfer_rect_ex(c, x, y, OTHER_W, OTHER_H, 8, 0, 8, 0, UI_EDGE);
    (void)gfx_text(c, x + 12, y + 4, (o->name[0] != '\0') ? o->name : "-",
                   LY_FONT_LABEL, UI_ACCENT, 1);
    (void)gfx_text(c, x + 48, y + 4, o->what, LY_FONT_LABEL, UI_TEXT, 1);
    char line[24];
    if (o->gpio[1] != OUTBIND_NO_GPIO) {
        (void)snprintf(line, sizeof(line), "GPIO %u, %u",
                       (unsigned)o->gpio[0], (unsigned)o->gpio[1]);
    } else {
        (void)snprintf(line, sizeof(line), "GPIO %u", (unsigned)o->gpio[0]);
    }
    (void)gfx_text(c, x + 48, y + 28, line, LY_FONT_FINE, UI_TEXT_FAINT, 1);
    if (o->gpio[0] == r->sda2) {
        const char *t = TR(LAYOUT_NOT_DRIVEN);
        (void)gfx_text(c, x + OTHER_W - 12 - gfx_text_width(LY_FONT_FINE, t, 1),
                       y + 28, t, LY_FONT_FINE, UI_TEXT_FAINT, 1);
    }
}

void layout_wall_draw(gfx_canvas_t *c, const outbind_roles_t *r)
{
    if (r == NULL) {
        return;
    }
    /* J2, then J1: the bottom wall's order, the operator facing the
     * display.  Each position card in its connector's order 4 to 1. */
    int x = MARGIN;
    static const uint8_t k_kinds[2] = { (uint8_t)OUTBIND_CONN_OUT,
                                        (uint8_t)OUTBIND_CONN_PROG };
    for (int q = 0; q < 2; ++q) {
        for (int k = 0; k < (int)r->conn_count; ++k) {
            const outbind_conn_t *cn = &r->conns[k];
            if (cn->kind != k_kinds[q] || cn->count != 4u) {
                continue;
            }
            heading(c, x, HEAD_Y, cn->name,
                    (cn->kind == (uint8_t)OUTBIND_CONN_PROG)
                        ? TR(LAYOUT_PROG) : TR(LAYOUT_OUT));
            for (int i = 0; i < 4; ++i) {
                layout_pos_t pos;
                if (layout_screen_pos(k, 3 - i, &pos)) {
                    draw_pos(c, x + i * (CARD_W + CARD_G), 4 - i, &pos);
                }
            }
            draw_nets(c, x, cn);
            x += 4 * (CARD_W + CARD_G) - CARD_G + CONN_G;
        }
    }
    heading(c, MARGIN, OTHER_Y - 26, "", TR(LAYOUT_OTHER));
    for (int i = 0; i < (int)r->other_count && i < 6; ++i) {
        draw_other(c, r, &r->others[i],
                   MARGIN + (i % 3) * (OTHER_W + 8),
                   OTHER_Y + (i / 3) * OTHER_P);
    }
    (void)gfx_text(c, MARGIN, NOTE_Y, TR(LAYOUT_REWORK), LY_FONT_BODY,
                   UI_TEXT_FAINT, 1);
    int bw = 0;
    ports_view_band_size(BAND_S, &bw, NULL);
    ports_view_band(c, (SCREEN_W - bw) / 2, BAND_Y, BAND_S, true, 0u);
}
