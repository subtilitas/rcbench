/**
 * @file
 * @brief The PLANE page drawn: the plane with a dot and a label per servo,
 *        and the card of the chosen one.  See plane_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_int.h"

#include <stdio.h>
#include <string.h>

#include "plane_art.h"
#include "plane_batch_int.h"
#include "ready_sign.h"
#include "scanner_pane.h"
#include "ui_theme.h"
#include "ui_wrap.h"

/**
 * @brief Text in one line of a box, cut at its width.
 * @param c the canvas
 * @param x its left edge, body pixels
 * @param y its top line, body pixels
 * @param w the width it is cut to, px
 * @param t the text
 * @param f the font
 * @param ink its colour
 */
static void line_at(gfx_canvas_t *c, int x, int y, int w, const char *t,
                    const gfx_font_t *f, gfx_color_t ink)
{
    gfx_text_in(c, gfx_rect_make(x, y, w, gfx_text_height(f, 1)), t, f, ink,
                1, GFX_ALIGN_LEFT);
}

/**
 * @brief Text broken at spaces, 22px a row.
 * @param c the canvas
 * @param x its left edge, body pixels
 * @param y its first row's top, body pixels
 * @param w its width, px: 10 a character
 * @param rows the most rows; the rest is not drawn
 * @param t the text
 * @param ink its colour
 */
static void text_block(gfx_canvas_t *c, int x, int y, int w, int rows,
                       const char *t, gfx_color_t ink)
{
    for (int n = 0; *t != '\0' && n < rows; ++n) {
        const size_t len = ui_wrap_len(t, w / 10);
        char row[64];
        (void)snprintf(row, sizeof(row), "%.*s", (int)len, t);
        gfx_text(c, x, y + n * 22, row, UI_FONT_BAND, ink, 1);
        t += len;
        t += (*t == ' ') ? 1 : 0;
    }
}

bool pl_state_ink(uint8_t state, gfx_color_t *ink)
{
    switch ((plane_state_t)state) {
    case PLANE_PASSED:
    case PLANE_FREE:   *ink = UI_OK;     return true;
    case PLANE_FAILED: *ink = UI_DANGER; return true;
    case PLANE_BINDS:  *ink = UI_WARN;   return true;
    default:           return false;
    }
}

void pl_state_sign(gfx_canvas_t *c, int cx, int cy, gfx_color_t ink)
{
    ready_sign_draw(c, cx, cy, (uint8_t)(ink == UI_OK       ? RDY_OK
                                         : ink == UI_DANGER ? RDY_BAD
                                         : ink == UI_WARN   ? RDY_WARN
                                                            : RDY_IDLE));
}

/**
 * @brief The face of a dot's text: the largest that fits across it.
 * @param text   the text
 * @param radius the dot's radius, px
 * @return NULL where none fits: the dot's colour stands alone
 */
static const gfx_font_t *dot_face(const char *text, int radius)
{
    const gfx_font_t *const face[] = { UI_FONT_BODY, UI_FONT_BAND,
                                       &gfx_font_8x16, &gfx_font_6x12 };
    for (size_t i = 0u; i < sizeof(face) / sizeof(face[0]); ++i) {
        if (gfx_text_width(face[i], text, 1) <= 2 * radius) {
            return face[i];
        }
    }
    return NULL;
}

/** @brief The smallest dot with a result's sign on its edge, px of radius;
 *         a smaller one, among near neighbours, is the sign alone. */
#define DOT_SIGN_MIN 20

/**
 * @brief A position's dot at @p x, @p y: its result's colour and sign
 *        where it has one; else
 *        filled with a servo and a port, a ring with "--" with a servo only,
 *        a faint ring with "+" while it has none.  In a batch the port is
 *        the one the servo is plugged in at now.  The chosen one stands in a
 *        second ring.
 * @param c the canvas
 * @param p the plane
 * @param key the position; the plane has it
 * @param x the center's column, body pixels
 * @param y the center's line, body pixels
 * @param radius its radius, px: PLANE_ART_DOT, less in a small drawing
 * @param chosen the chosen position
 */
static void dot(gfx_canvas_t *c, const plane_t *p, plane_key_t key, int x,
                int y, int radius, plane_key_t chosen)
{
    const plane_pos_t *pos = plane_pos(p, key);
    const bool servo = pos->servo[0] != '\0';
    const bool batch = pl_v.page == (uint8_t)PLANE_PAGE_BATCH;
    const unsigned at = !batch ? pos->port
                        : servo ? plane_batch_port_of(&pb.b, key)
                                : PLANE_PORT_NONE;
    const bool out = batch && pos->state == (uint8_t)PLANE_SKIPPED;
    const bool ready = servo && at != PLANE_PORT_NONE && !out;
    if (key == chosen) {
        gfx_fill_circle_aa(c, x, y, radius + 5, UI_ACCENT);
        gfx_fill_circle_aa(c, x, y, radius + 2, UI_PANEL_SUNK);
    }
    gfx_color_t fill = ready ? UI_ACCENT : UI_PANEL;
    gfx_color_t ring = (servo && !out) ? UI_ACCENT : UI_TEXT_FAINT;
    const bool result = pl_state_ink(pos->state, &fill);
    if (result) {
        ring = fill;
        if (radius < DOT_SIGN_MIN) {
            /* No room beside its port: the sign stands for the dot. */
            gfx_fill_circle_aa(c, x, y, READY_SIGN_R + 3, UI_PANEL_SUNK);
            pl_state_sign(c, x, y, fill);
            return;
        }
    }
    gfx_fill_circle_aa(c, x, y, radius, ring);
    if (fill != ring) {
        gfx_fill_circle_aa(c, x, y, radius - 3, fill);
    }
    char port[12];
    const char *text = (at != PLANE_PORT_NONE)
                           ? pl_port_text(p, at, port, sizeof(port))
                           : servo ? "--" : "+";
    const gfx_font_t *face = dot_face(text, radius);
    if (face == NULL) {
        return;
    }
    gfx_text_in(c, gfx_rect_make(x - radius, y - 12, 2 * radius, 24), text,
                face,
                out ? UI_TEXT_DIM
                : ui_fill_ink(fill), 1, GFX_ALIGN_CENTER);
    if (result) {
        /* The sign on the dot's upper right edge, clear of its port. */
        const int in = PLANE_DOT_SIGN;
        gfx_fill_circle_aa(c, x + in, y - in, READY_SIGN_R + 3, UI_PANEL_SUNK);
        pl_state_sign(c, x + in, y - in, fill);
    }
}

void pl_draw_small(gfx_canvas_t *c, gfx_rect_t box)
{
    const plane_t *p = plane_ctl_plane();
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    plane_art_draw(c, p, box, PLANE_K_NONE);
    int x[PLANE_SHOWN_MAX], y[PLANE_SHOWN_MAX];
    bool at[PLANE_SHOWN_MAX];
    int radius = PLANE_ART_DOT;
    for (size_t i = 0u; i < n; ++i) {
        plane_spot_t s;
        at[i] = plane_art_spot(p, keys[i], &s);
        if (!at[i]) {
            continue;
        }
        x[i] = s.x;
        y[i] = s.y;
        plane_art_map(box, &x[i], &y[i]);
        /* The dots shrink until the two nearest stand 2px apart. */
        for (size_t j = 0u; j < i; ++j) {
            const int dx = x[i] - x[j], dy = y[i] - y[j];
            while (at[j] && radius > PLANE_ART_DOT_MIN
                   && dx * dx + dy * dy < 4 * (radius + 1) * (radius + 1)) {
                --radius;
            }
        }
    }
    for (size_t i = 0u; i < n; ++i) {
        if (at[i]) {
            dot(c, p, keys[i], x[i], y[i], radius, PLANE_K_NONE);
        }
    }
}

void pl_draw_art(gfx_canvas_t *c, plane_key_t chosen)
{
    const plane_t *p = plane_ctl_plane();
    ui_card(c, gfx_rect_make(PL_X, PL_Y, PL_LW, PL_CH), UI_PANEL_SUNK);
    plane_art_draw(c, p, pl_art_box(), chosen);
    char buf[64];
    line_at(c, PL_X + 14, PL_Y + 12, 280, pl_target_text(p, buf, sizeof(buf)),
            UI_FONT_BODY, UI_TEXT);
    line_at(c, PL_X + 14, PL_Y + 40, 280, pl_type_name((plane_type_t)p->type),
            UI_FONT_BAND, UI_TEXT_DIM);
    const char *warn = pl_target_warn(p, buf, sizeof(buf));
    if (warn != NULL) {
        line_at(c, PL_X + 14, PL_Y + 62, 290, warn, UI_FONT_BAND, UI_WARN);
    }
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    for (size_t i = 0u; i < n; ++i) {
        plane_spot_t s;
        if (!plane_art_spot(p, keys[i], &s)) {
            continue;
        }
        dot(c, p, keys[i], PL_ART_X + s.x, PL_ART_Y + s.y, PLANE_ART_DOT, chosen);
        gfx_text_in(c, gfx_rect_make(PL_ART_X + s.label.x,
                                     PL_ART_Y + s.label.y, s.label.w,
                                     s.label.h),
                    pl_pos_label(p, keys[i], buf, sizeof(buf)), UI_FONT_BAND,
                    (keys[i] == chosen) ? UI_ACCENT : UI_TEXT_DIM, 1,
                    (gfx_align_t)s.align);
    }
    if (pl_v.page == (uint8_t)PLANE_PAGE_PLANE) {
        pl_button(c, PLANE_C_SURFACES, 0, TR(PL_SURFACES), true, false);
    }
}

/**
 * @brief A value's face that opens something: its text and the chevron.
 * @param c the canvas
 * @param id the control; its rectangle is the face
 * @param text the value
 * @param dim drawn in the dimmed colour: a value not set
 */
static void face(gfx_canvas_t *c, plane_ctl_id_t id, const char *text,
                 bool dim)
{
    const gfx_rect_t r = pl_rect(id, 0);
    ui_choice_face(c, r, NULL, pl_pressed(id, 0), false);
    const gfx_font_t *f = ui_text_fits(UI_FONT_BODY, text, r.w - 46, r.h, 0)
                              ? UI_FONT_BODY : UI_FONT_BAND;
    gfx_text_in(c, gfx_rect_make(r.x + 10, r.y, r.w - 46, r.h), text, f,
                dim ? UI_TEXT_DIM : UI_TEXT, 1, GFX_ALIGN_LEFT);
}

/**
 * @brief The angles of the chosen servo's group, or a name for one
 *         without a surface.
 * @param c the canvas
 * @param i what the position is
 * @param x the card's inner left edge, body pixels
 * @param w its inner width, px
 */
static void draw_angles_part(gfx_canvas_t *c, const plane_pos_info_t *i,
                             int x, int w)
{
    const plane_t *p = plane_ctl_plane();
    char buf[80], group[32], up[24], down[24];
    if (!i->hinge) {
        const plane_pos_t *pos = plane_pos(p, pl_v.chosen);
        const bool named = pos->name[0] != '\0';
        line_at(c, x, PL_Y + 248, w, TR(PL_OWN_NAME), UI_FONT_BAND,
                UI_TEXT_DIM);
        face(c, PLANE_C_POS_NAME, named ? pos->name : TR(PL_OWN_NONE),
             !named);
        text_block(c, x, PL_Y + 324, w, 2, TR(PL_NO_HINGE), UI_TEXT_DIM);
        return;
    }
    int same = 0;
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    for (size_t k = 0u; k < n; ++k) {
        same += plane_group(keys[k]) == i->group ? 1 : 0;
    }
    if (same < 2) {
        (void)snprintf(buf, sizeof(buf), "%s", TR(PL_ANGLES_ONE));
    } else {
        (void)snprintf(buf, sizeof(buf), TR(PL_ANGLES_OF),
                       pl_group_name(i->group, group, sizeof(group)));
    }
    line_at(c, x, PL_Y + 248, w, buf, UI_FONT_BAND, UI_TEXT_DIM);
    if (plane_goals(p, i->group, NULL)) {
        (void)snprintf(buf, sizeof(buf), "%s %s",
                       pl_cell_text(i->group, PLANE_CELL_UP, up, sizeof(up)),
                       pl_cell_text(i->group, PLANE_CELL_DOWN, down,
                                    sizeof(down)));
        face(c, PLANE_C_ANGLES, buf, false);
    } else {
        face(c, PLANE_C_ANGLES, TR(PL_NO_ANGLES), true);
    }
    if (i->vertical) {
        text_block(c, x, PL_Y + 324, w, 2, TR(PL_ON_SIDE), UI_TEXT_DIM);
    }
}

/**
 * @brief SCAN's card: what to scan now, the last label, the scanner.
 * @param c the canvas
 * @param x the card's inner left edge, body pixels
 * @param w its inner width, px
 */
static void draw_scan(gfx_canvas_t *c, int x, int w)
{
    char name[48], buf[96], state[48];
    line_at(c, x, PL_Y + 14, w, TR(PL_SCAN_NOW), UI_FONT_BAND, UI_TEXT);
    line_at(c, x, PL_Y + 42, w,
            pl_pos_name(plane_ctl_plane(), pl_v.chosen, name, sizeof(name)),
            UI_FONT_BODY, UI_TEXT);
    text_block(c, x, PL_Y + 84, w, 5, TR(PL_SCAN_HOW), UI_TEXT_DIM);
    if (pl_v.scan_have) {
        (void)snprintf(buf, sizeof(buf), TR(PL_SCAN_LAST), pl_v.scan_line);
        text_block(c, x, PL_Y + 220, w, 2, buf, UI_TEXT);
    }
    gfx_color_t ink = UI_TEXT_DIM;
    (void)snprintf(buf, sizeof(buf), TR(PL_SCANNER),
                   scanner_pane_state(state, sizeof(state), &ink));
    text_block(c, x, PL_Y + 300, w, 2, buf, ink);
    pl_button(c, PLANE_C_SCAN_END, 0, TR(PL_SCAN_END), true, false);
}

/**
 * @brief The chosen servo's card.
 * @param c the canvas
 */
static void draw_servo(gfx_canvas_t *c)
{
    const plane_t *p = plane_ctl_plane();
    const int x = PL_RX + 10, w = PL_RW - 20;
    ui_card(c, gfx_rect_make(PL_RX, PL_Y, PL_RW, PL_CH), UI_PANEL);
    plane_pos_info_t i;
    const plane_pos_t *pos = plane_pos(p, pl_v.chosen);
    if (pos == NULL || !plane_pos_info(p, pl_v.chosen, &i)) {
        return;
    }
    if (pl_v.scan) {
        draw_scan(c, x, w);
        return;
    }
    char buf[96], name[48];
    line_at(c, x, PL_Y + 12, w, pl_pos_name(p, pl_v.chosen, name,
                                            sizeof(name)), UI_FONT_BODY,
            UI_TEXT);
    const bool servo = pos->servo[0] != '\0';
    line_at(c, x, PL_Y + 58, w, servo ? pos->servo : TR(PL_NO_SERVO),
            UI_FONT_BODY, servo ? UI_TEXT : UI_TEXT_DIM);
    pl_button(c, PLANE_C_SCAN, 0, TR(PL_SCAN), true, false);
    pl_button(c, PLANE_C_SELECT, 0, TR(PL_SELECT), true, false);
    pl_button(c, PLANE_C_TYPE_ID, 0, TR(PL_TYPE_ID), true, false);
    line_at(c, x, PL_Y + 160, w, TR(PL_PORT), UI_FONT_BAND, UI_TEXT_DIM);
    char port[12];
    const bool have = pos->port != PLANE_PORT_NONE;
    if (have) {
        char target[48];
        (void)snprintf(buf, sizeof(buf), "%s  %s",
                       pl_port_text(p, pos->port, port, sizeof(port)),
                       pl_target_text(p, target, sizeof(target)));
    }
    face(c, PLANE_C_PORT, have ? buf : TR(PL_NO_PORT), !have);
    draw_angles_part(c, &i, x, w);
    const plane_key_t next = pl_next_open(false);
    if (next == PLANE_K_NONE) {
        pl_button(c, PLANE_C_NEXT_OPEN, 0, TR(PL_ALL_SET), false, false);
    } else if (next == pl_v.chosen) {
        pl_button(c, PLANE_C_NEXT_OPEN, 0, TR(PL_ONLY_THIS), false, false);
    } else {
        (void)snprintf(buf, sizeof(buf), TR(PL_NEXT_OPEN),
                       pl_pos_name(p, next, name, sizeof(name)));
        const bool fits = gfx_text_cells(buf) * 10 <= w - 12;
        if (!fits) {                /* a name of a person's own, cut */
            char cut[48];
            ui_name_cut(name, 21, cut, sizeof(cut));
            (void)snprintf(buf, sizeof(buf), TR(PL_NEXT_OPEN), cut);
        }
        pl_button(c, PLANE_C_NEXT_OPEN, 0, buf, true, false);
    }
}

void pl_draw_plane(gfx_canvas_t *c)
{
    pl_draw_art(c, pl_v.chosen);
    draw_servo(c);
    pl_footer_name(c);
    pl_button(c, PLANE_C_BATCH, 0, TR(PB_BATCH),
              !plane_ctl_dirty() && !pl_v.scan && !plane_ctl_new_id_busy(),
              false);
    pl_draw_save(c);
}
