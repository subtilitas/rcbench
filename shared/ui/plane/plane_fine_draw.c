/**
 * @file
 * @brief FINE CENTER's pages: their controls, their words and the drawing.
 *        See plane_fine_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_batch_int.h"

#include <stdio.h>

#include "servo_ready_int.h"
#include "srvn_screen.h"
#include "ui_theme.h"

/** @brief The card's inside: its left edge and its width. */
#define CX (PL_RX + 10)
#define CW (PL_RW - 20)       /**< see CX */
/** @brief `-` and `+`: their top, their width and their height. */
#define KEY_Y (PL_Y + 166)
#define KEY_W 96              /**< see KEY_Y */
#define KEY_H 76              /**< see KEY_Y */
/** @brief ON: the first READY row's top. */
#define ROWS_Y (PL_Y + 172)

/** @brief Whether a key moves the pulse further.
 *  @param f What shows.  @param id `-` or `+`.
 *  @return true when a key moves the pulse further */
static bool moves(const plane_fine_view_t *f, plane_ctl_id_t id)
{
    return id == PLANE_C_FINE_UP ? f->us < (int)f->most_us
                                 : f->us > -(int)f->most_us;
}

/** @brief One control more.  @param all The list.  @param k Entries in it.
 *  @param id The control.  @param r Its place.  @return Entries now. */
static int add(plane_part_t *all, int k, plane_ctl_id_t id, gfx_rect_t r)
{
    all[k] = (plane_part_t){ .id = (uint8_t)id, .r = r };
    return k + 1;
}

int pf_parts(const plane_fine_view_t *f, plane_part_t *out, int n, int max)
{
    const gfx_rect_t right = ui_footer_rect(UI_FOOTER_SETTINGS);
    plane_part_t all[6];
    if (f->page == (uint8_t)PLANE_FINE_OVER) {
        return n;
    }
    int k = add(all, 0, PLANE_C_HOLD, ui_footer_rect(UI_FOOTER_HOLD));
    switch ((plane_fine_page_t)f->page) {
    case PLANE_FINE_ON:
        k = add(all, k, PLANE_C_FINE_OK, pb_low(0, 0));
        if (pb.failed != (uint8_t)PLANE_ST_OK) {
            k = add(all, k, PLANE_C_SAVE_AGAIN, pb_low(1, 0));
        } else if (pb_node_owes()) {
            k = add(all, k, PLANE_C_LEAVE_PORT, pb_low(1, 0));
        }
        break;
    case PLANE_FINE_LINKAGE:
        k = add(all, k, PLANE_C_FINE_DOWN,
                gfx_rect_make(CX, KEY_Y, KEY_W, KEY_H));
        k = add(all, k, PLANE_C_FINE_UP,
                gfx_rect_make(CX + CW - KEY_W, KEY_Y, KEY_W, KEY_H));
        k = add(all, k, PLANE_C_FINE_ZERO, pb_low(1, 0));
        k = add(all, k, PLANE_C_FINE_OK, pb_low(0, 0));
        k = add(all, k, PLANE_C_FINE_WRITE, right);
        break;
    case PLANE_FINE_CHECK:
        k = add(all, k, PLANE_C_FINE_ADJUST, pb_low(1, 0));
        k = add(all, k, PLANE_C_FINE_BACK, pb_low(0, 0));
        k = add(all, k, PLANE_C_FINE_OK, right);
        break;
    default:
        break;
    }
    for (int i = 0; i < k && n < max; ++i) {
        out[n++] = all[i];
    }
    return n;
}

const char *pf_label(plane_ctl_id_t id)
{
    switch (id) {
    case PLANE_C_FINE_DOWN:   return "-";
    case PLANE_C_FINE_UP:     return "+";
    case PLANE_C_FINE_ZERO:   return TR(PF_ZERO);
    case PLANE_C_FINE_OK:     return TR(PF_STRAIGHT);
    case PLANE_C_FINE_WRITE:  return TR(PF_HOLD_WRITE);
    case PLANE_C_FINE_ADJUST: return TR(PF_ADJUST);
    case PLANE_C_FINE_BACK:   return TR(PF_BACK);
    default:                  return "";
    }
}

uint32_t pf_signature(const plane_fine_view_t *f)
{
    const uint32_t part[] = {
        f->page, f->why, f->held, (uint32_t)(uint8_t)f->us, f->left_s, f->at,
        f->power,
        f->hold.down ? 1u + (uint32_t)(f->hold.held_s * 1000.0f) : 0u,
        (uint32_t)f->hold.flash_ms,
    };
    uint32_t h = 2166136261u;
    if (f->page == (uint8_t)PLANE_FINE_NONE) {
        return 0u;
    }
    for (size_t i = 0u; i < sizeof(part) / sizeof(part[0]); ++i) {
        h = (h ^ part[i]) * 16777619u;
    }
    return h;
}

/** @brief A hold's button.  @param c The canvas.  @param h The hold.
 *  @param id The control.  @param on Whether the hold may begin. */
static void hold_button(gfx_canvas_t *c, ui_hold_t *h, plane_ctl_id_t id,
                        bool on)
{
    char buf[48];
    const char *t = pb_label(id, 0, buf, sizeof(buf));
    const gfx_rect_t r = pl_rect(id, 0);
    const bool back = id == PLANE_C_FINE_BACK;
    const gfx_font_t *f = ui_button_face(t, r.w, r.h, 6, UI_FONT_BODY,
                                         UI_FONT_BAND);
    if (back) {
        /* The way back stays neutral beside the action. */
        ui_hold_button(c, r, t, UI_PANEL_HI, UI_DANGER_FILL, h, h->down, on, f);
    } else {
        ui_action_hold(c, r, t, UI_ACTION_AVAILABLE, UI_ACTION_ACTIVE, h,
                       h->down, on, f);
    }
}

/** @brief A button that takes a tap.  @param c The canvas.
 *  @param id The control.  @param on It takes one.
 *  @param go The primary colour. */
static void tap_button(gfx_canvas_t *c, plane_ctl_id_t id, bool on, bool go)
{
    pl_button(c, id, 0, pf_label(id), on, go);
}

/** @brief The last minute without a touch.  @param c The canvas.
 *  @param f What shows.  @param y Its top. */
static void draw_left(gfx_canvas_t *c, const plane_fine_view_t *f, int y)
{
    if (f->left_s != 0u) {
        char buf[48];
        (void)snprintf(buf, sizeof(buf), TR(PF_LEFT), (unsigned)f->left_s);
        pb_line(c, CX, y, CW, buf, UI_FONT_BAND, UI_WARN);
    }
}

/** @brief The port and the servo.  @param c The canvas. */
static void draw_who(gfx_canvas_t *c)
{
    char buf[80], port[8];
    (void)snprintf(buf, sizeof(buf), "%s  %s",
                   pl_port_text(plane_ctl_plane(), plane_batch_port(&pb.b),
                                port, sizeof(port)),
                   plane_ctl_plane()->pos[pb.b.key].servo);
    pb_line(c, CX, PL_Y + 92, CW, buf, UI_FONT_BAND, UI_TEXT);
}

/** @brief ON's first lines: what the hold does, or why everything is off.
 *  @param f What shows.  @return The text. */
static const char *on_text(const plane_fine_view_t *f)
{
    switch ((plane_fine_why_t)f->why) {
    case PLANE_FINE_WHY_NO_TOUCH: return TR(PF_NO_TOUCH);
    case PLANE_FINE_WHY_PUSHED:   return TR(PF_PUSHED);
    case PLANE_FINE_WHY_ENDED:    return pb_why_what((uint16_t)pb.res.code);
    default:                      return TR(PF_ON_HOW);
    }
}

/** @brief ON after a session: which center the servo has.
 *  @param f What shows.  @return The text; "" without a session. */
static const char *held_text(const plane_fine_view_t *f)
{
    switch ((plane_fine_held_t)f->held) {
    case PLANE_FINE_HELD_OLD:     return TR(PF_HELD_OLD);
    case PLANE_FINE_HELD_NEW:     return TR(PF_HELD_NEW);
    case PLANE_FINE_HELD_UNKNOWN: return TR(PF_HELD_UNKNOWN);
    default:                      return "";
    }
}

/** @brief ON: what to do before the hold, and who gets power by it.  A node
 *         with a switch for each port (srv_node.h's fitted) feeds the run's
 *         alone; one that asks on its own screen too says that, and its RAIL
 *         ON names the port.
 *  @param buf Receives the line.  @param n Its size.  @return The text. */
static const char *before_text(char *buf, size_t n)
{
    const unsigned k = plane_batch_port(&pb.b);
    const uint16_t fitted = srvn_screen_view()->f.fitted;
    if (!pb_on_node() || k == 0u || (fitted & (1u << (k - 1u))) == 0u) {
        return TR(PF_ON_BEFORE);
    }
    if (servo_run_node_card()) {
        return TR(PB_NODE_CARD);
    }
    char port[8];
    (void)snprintf(buf, n, TR(PF_ON_BEFORE_N),
                   pl_port_text(plane_ctl_plane(), k, port, sizeof(port)));
    return buf;
}

/** @brief The title of ON and OVER: off only where it was read off.
 *  @param c The canvas.  @param f What shows. */
static void draw_power(gfx_canvas_t *c, const plane_fine_view_t *f)
{
    switch ((servo_run_power_t)f->power) {
    case SERVO_RUN_PW_GOING:
        pb_draw_head(c, TR(PF_GOES_OFF), UI_WARN);
        break;
    case SERVO_RUN_PW_ON:
        pb_draw_head(c, "", UI_DANGER);
        ui_text_on_in(c, gfx_rect_make(CX, PL_Y + 66, CW, UI_FONT_BAND->height),
                      TR(PF_IS_ON), UI_FONT_BAND, GFX_ALIGN_LEFT);
        break;
    case SERVO_RUN_PW_UNREAD:
        pb_draw_head(c, TR(PF_NOT_READ), UI_WARN);
        break;
    default:
        pb_draw_head(c, TR(PF_OFF), UI_OK);
        break;
    }
}

/** @brief What an unread power means: a node without its panel goes off by
 *         itself.  @return The text. */
static const char *unread_text(void)
{
    return pb_on_node() ? TR(PB_NODE_UNSEEN) : TR(SRP_IS_UNREAD);
}

/** @brief ON.  @param c The canvas.  @param f What shows. */
static void draw_on(gfx_canvas_t *c, const plane_fine_view_t *f)
{
    const pb_check_t *bad = NULL;
    char who[96];
    for (uint8_t i = 0u; i < pb.rows && bad == NULL; ++i) {
        bad = pb.row[i].bad ? &pb.row[i] : NULL;
    }
    draw_power(c, f);
    /* A lost link is why it ended too: one text for both. */
    const bool unread = f->power == (uint8_t)SERVO_RUN_PW_UNREAD
                        && f->why == (uint8_t)PLANE_FINE_WHY_ENDED;
    int y = pb_para(c, CX, PL_Y + 96, CW, 3, unread ? unread_text() : on_text(f),
                    f->why == (uint8_t)PLANE_FINE_WHY_NONE ? UI_TEXT
                                                           : UI_WARN);
    y = pb_para(c, CX, y, CW, 2, held_text(f), UI_WARN) + 6;
    y = y > ROWS_Y ? y : ROWS_Y;
    pb_draw_checks(c, y);
    y += (int)pb.rows * READY_ROW_H + 10;
    (void)pb_para(c, CX, y, CW, (pb_low(1, 0).y - y) / 22 + 2,
                  bad != NULL ? bad->why : before_text(who, sizeof(who)),
                  bad != NULL ? UI_DANGER : UI_WARN);
    pl_button(c, PLANE_C_SAVE_AGAIN, 0, TR(PB_SAVE_AGAIN), true, false);
    pl_button(c, PLANE_C_LEAVE_PORT, 0, TR(PB_NODE_LEAVE), true, false);
    tap_button(c, PLANE_C_FINE_OK, true, false);
}

/** @brief LINKAGE.  @param c The canvas.  @param f What shows. */
static void draw_linkage(gfx_canvas_t *c, const plane_fine_view_t *f)
{
    static const plane_ctl_id_t k_key[2] = { PLANE_C_FINE_DOWN,
                                             PLANE_C_FINE_UP };
    const bool most = !moves(f, PLANE_C_FINE_DOWN)
                      || !moves(f, PLANE_C_FINE_UP);
    char buf[96];
    pb_draw_head(c, TR(PF_HOLDS), UI_WARN);
    draw_who(c);
    (void)pb_para(c, CX, PL_Y + 120, CW, 2, TR(PF_HOW), UI_TEXT);
    for (int i = 0; i < 2; ++i) {
        ui_button_font(c, pl_rect(k_key[i], 0), pf_label(k_key[i]),
                       UI_PANEL_HI, pl_pressed(k_key[i], 0),
                       moves(f, k_key[i]), UI_FONT_HEAD);
    }
    (void)snprintf(buf, sizeof(buf), f->us != 0 ? "%+dus" : "%dus",
                   (int)f->us);
    gfx_text_in(c, gfx_rect_make(CX + KEY_W, KEY_Y, CW - 2 * KEY_W, KEY_H),
                buf, UI_FONT_HEAD, UI_ACCENT, 1, GFX_ALIGN_CENTER);
    if (most) {
        (void)snprintf(buf, sizeof(buf), TR(PF_LIMIT), (unsigned)f->most_us);
    } else {
        (void)snprintf(buf, sizeof(buf), TR(PF_STEP), (unsigned)f->step_us,
                       (unsigned)f->most_us);
    }
    (void)pb_para(c, CX, KEY_Y + KEY_H + 4, CW, 2, buf,
                  most ? UI_WARN : UI_TEXT_DIM);
    draw_left(c, f, KEY_Y + KEY_H + 50);
    tap_button(c, PLANE_C_FINE_ZERO, f->us != 0, false);
    tap_button(c, PLANE_C_FINE_OK, f->us == 0, false);
    hold_button(c, &pb.fine.hold, PLANE_C_FINE_WRITE, f->us != 0);
}

/** @brief WRITE.  @param c The canvas.  @param f What shows. */
static void draw_write(gfx_canvas_t *c, const plane_fine_view_t *f)
{
    pb_draw_head(c, TR(PF_WRITES), UI_DANGER);
    draw_who(c);
    (void)pb_para(c, CX, PL_Y + 126, CW, 2, f->phase != NULL ? f->phase : "",
                  UI_TEXT);
    if (f->of != 0u) {
        char buf[48];
        (void)snprintf(buf, sizeof(buf), TR(PB_STEP_OF), (unsigned)f->at,
                       (unsigned)f->of);
        pb_line(c, CX, PL_Y + 172, CW, buf, UI_FONT_BAND, UI_TEXT_DIM);
    }
    svs_power_view(c, gfx_rect_make(CX, PL_Y + 236, CW, 176));
}

/** @brief CHECK.  @param c The canvas.  @param f What shows. */
static void draw_check(gfx_canvas_t *c, const plane_fine_view_t *f)
{
    char buf[64];
    pb_draw_head(c, TR(PF_STANDS), UI_WARN);
    draw_who(c);
    const gfx_rect_t r = gfx_rect_make(CX, PL_Y + 122, CW, 44);
    gfx_fill_rect(c, r.x, r.y, r.w, r.h, UI_OK);
    gfx_text_in(c, r, f->us != 0 ? TR(PF_WRITTEN) : TR(PF_BACK_IN),
                UI_FONT_BODY,
                ui_fill_ink(UI_OK), 1,
                GFX_ALIGN_CENTER);
    (void)snprintf(buf, sizeof(buf), TR(PF_READ_BACK), (int)f->us);
    if (f->us == 0) {
        (void)snprintf(buf, sizeof(buf), "%s", TR(PF_READ_OLD));
    }
    (void)pb_para(c, CX, PL_Y + 176, CW, 2, buf, UI_TEXT);
    pb_line(c, CX, PL_Y + 236, CW, TR(PF_QUESTION), UI_FONT_BODY, UI_ACCENT);
    draw_left(c, f, PL_Y + 276);
    tap_button(c, PLANE_C_FINE_ADJUST, true, false);
    hold_button(c, &pb.fine.hold, PLANE_C_FINE_BACK, f->us != 0);
    tap_button(c, PLANE_C_FINE_OK, true, true);
}

void pf_draw_over(gfx_canvas_t *c, const plane_fine_view_t *f)
{
    const char *say;
    switch ((servo_run_power_t)f->power) {
    case SERVO_RUN_PW_GOING:  say = TR(SRP_IS_GOING); break;
    case SERVO_RUN_PW_ON:
        say = pb_on_node() ? TR(PF_NODE_STAYS) : TR(SRP_IS_ON);
        break;
    case SERVO_RUN_PW_UNREAD: say = unread_text(); break;
    default:
        say = f->why != (uint8_t)PLANE_FINE_WHY_NONE ? on_text(f) : "";
        break;
    }
    draw_power(c, f);
    draw_who(c);
    (void)pb_para(c, CX, PL_Y + 126, CW, 4, say, UI_WARN);
}

void pf_draw(gfx_canvas_t *c, const plane_fine_view_t *f)
{
    switch ((plane_fine_page_t)f->page) {
    case PLANE_FINE_ON:
        draw_on(c, f);
        hold_button(c, &pb.hold, PLANE_C_HOLD, pb_ready());
        return;
    case PLANE_FINE_OVER:
        pf_draw_over(c, f);
        return;
    case PLANE_FINE_LINKAGE: draw_linkage(c, f); break;
    case PLANE_FINE_WRITE:
        draw_write(c, f);
        ui_hold_ghost(c, &pb.fine.hold);    /* the hold that began it */
        break;
    default:                 draw_check(c, f);   break;
    }
    char buf[48];
    ui_button_font(c, pl_rect(PLANE_C_HOLD, 0),
                   pb_label(PLANE_C_HOLD, 0, buf, sizeof(buf)),
                   ui_action_fill(UI_ACTION_ACTIVE),
                   pl_pressed(PLANE_C_HOLD, 0), true, UI_FONT_BODY);
}
