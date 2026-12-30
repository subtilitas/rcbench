/**
 * @file
 * @brief What covers a page of the PLANE screen drawn: the lists of ports,
 *        servos and targets, the two questions, the keyboard and the keypad.
 *        See plane_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_int.h"

#include <stdio.h>
#include <string.h>

#include "servo_ready_int.h"
#include "servo_run.h"
#include "settings.h"
#include "ui_theme.h"
#include "ui_wrap.h"

/**
 * @brief The list's title.
 * @param buf Receives the title where it is built from the position's name.
 * @param n   Size of @p buf, bytes.
 * @return The title: a table text for the target list, else @p buf
 */
static const char *title(char *buf, size_t n)
{
    if (pl_v.pop == (uint8_t)PLANE_POP_TARGET) {
        return TR(PL_TARGET);
    }
    char name[48];
    (void)pl_pos_name(plane_ctl_plane(), pl_v.chosen, name, sizeof(name));
    (void)snprintf(buf, n, (pl_v.pop == (uint8_t)PLANE_POP_PORTS)
                               ? TR(PL_PORTS_TITLE) : TR(PL_SERVOS_TITLE),
                   name);
    return buf;
}

const char *pl_port_refusal(unsigned port)
{
    return plane_ctl_plane()->target == (uint8_t)PLANE_ON_NODE
               ? NULL : servo_run_port_refusal(port);
}

const char *pl_row_text(int i, char *buf, size_t n, bool *chosen, bool *taken)
{
    const plane_t *p = plane_ctl_plane();
    const plane_pos_t *pos = plane_pos(p, pl_v.chosen);
    *chosen = false;
    *taken = false;
    if (pl_v.pop == (uint8_t)PLANE_POP_TARGET) {
        const bool node = p->target == (uint8_t)PLANE_ON_NODE;
        *chosen = !node ? i == 0
                        : i == ((pl_other_node() && pl_node_bound()) ? 2 : 1);
        return pl_target_row(i, buf, n);
    }
    if (pos == NULL) {
        return "";
    }
    if (pl_v.pop == (uint8_t)PLANE_POP_PORTS) {
        const unsigned at = pl_pop_port(i);
        *chosen = pos->port == at;
        if (at == (unsigned)PLANE_PORT_NONE) {
            return TR(PL_NO_PORT);
        }
        char port[12], name[48], cut[40];
        const plane_key_t who = plane_port_owner(p, at);
        *taken = who != PLANE_K_NONE && who != pl_v.chosen;
        (void)pl_port_text(p, at, port, sizeof(port));
        /* The whole name: a wide one is drawn small (pl_pop_small()). */
        ui_name_cut((who != PLANE_K_NONE)
                        ? pl_pos_name(p, who, name, sizeof(name)) : "",
                    PLANE_POS_NAME_SIZE, cut, sizeof(cut));
        (void)snprintf(buf, n, "%s  %s", port, cut);
        return buf;
    }
    const int at = pl_servo_row(i);
    if (at == PL_ROW_NONE) {
        *chosen = pos->servo[0] == '\0';
        return TR(PL_NO_SERVO);
    }
    if (at == PL_ROW_NEW) {
        (void)snprintf(buf, n, "%s: %.*s-...", TR(SVL_NEW_ID),
                       (int)SERVO_ID_PREFIX_MAX,
                       settings_text(SET_TEXT_SERVO_PREFIX));
        return buf;
    }
    const char *id = plane_ctl_servos(NULL, NULL)[at];
    *chosen = strcmp(pos->servo, id) == 0;
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t k = plane_list(p, keys);
    for (size_t j = 0u; j < k && !*chosen; ++j) {
        *taken = *taken || strcmp(plane_pos(p, keys[j])->servo, id) == 0;
    }
    return id;
}

/** @brief Lines under the rows of SELECT's list: the card being read, no id
 *         on it, or how many there are.
 *  @param c The canvas. @param b The list's box. */
static void draw_hint(gfx_canvas_t *c, gfx_rect_t b)
{
    char line[48];
    const char *t = "";
    gfx_color_t ink = UI_TEXT_DIM;
    uint8_t have = 0u;
    uint16_t total = 0u;
    (void)plane_ctl_servos(&have, &total);
    if (plane_ctl_servos_state() != PLANE_LIST_READY) {
        t = TR(PL_READING);
    } else if (have == 0u) {
        t = TR(PL_NO_IDS);
    } else if (total > have) {
        (void)snprintf(line, sizeof(line), TR(PL_NEWEST), (unsigned)have,
                       (unsigned)total);
        t = line;
        ink = UI_WARN;
    }
    int y = b.y + 45 + pl_pop_rows() * UI_BTN_H;
    while (*t != '\0') {
        const size_t len = ui_wrap_len(t, (b.w - 34) / 10);
        char row[48];
        (void)snprintf(row, sizeof(row), "%.*s", (int)len, t);
        gfx_text(c, b.x + 22, y, row, UI_FONT_BAND, ink, 1);
        t += len;
        y += 22;
    }
}

int pl_pop_lines(const char *who, bool beside, char *top, char *low, size_t n)
{
    top[0] = '\0';
    if (beside) {
        const size_t len = ui_wrap_len(who, PL_POP_BESIDE);
        if (who[len] == '\0' || who[len] == ' ') {
            (void)snprintf(top, n, "%.*s", (int)len, who);
            ui_name_cut(who + len + (who[len] == ' ' ? 1 : 0), PL_POP_CELLS,
                        low, n);
            return 2;
        }
    }
    ui_name_cut(who, PL_POP_CELLS, low, n);
    return 1;
}

bool pl_pop_small(void)
{
    const bool two = pl_pop_cols() > 1;
    const int n = pl_v.pop == (uint8_t)PLANE_POP_PORTS ? pl_pop_count() : 0;
    for (int i = 1; i < n; ++i) {
        char name[48], port[12];
        const plane_key_t who = plane_port_owner(plane_ctl_plane(), (unsigned)i);
        (void)pl_port_text(plane_ctl_plane(), (unsigned)i, port, sizeof(port));
        const int left = PL_POP_ROW_CELLS - 2 - gfx_text_cells(port);
        const int most = two                        ? PL_POP_CELLS
                         : left < PL_POP_WIDE_CELLS ? left
                                                    : PL_POP_WIDE_CELLS;
        if (who != PLANE_K_NONE
            && gfx_text_cells(pl_pos_name(plane_ctl_plane(), who, name,
                                          sizeof(name))) > most) {
            return true;
        }
    }
    return false;
}

/**
 * @brief A port's name and its servo's, in the lines a node's two columns
 *        take, or whole beside the port in the one column of the bench.
 * @param c    The canvas.
 * @param t    The row's text: the port, two spaces, the name.
 * @param who  The name in it.
 * @param top  The line of the port.
 * @param low  The line under it; not drawn on in one column.
 * @param ink  The colour.
 */
static void draw_port_name(gfx_canvas_t *c, const char *t, const char *who,
                           gfx_rect_t top, gfx_rect_t low, gfx_color_t ink)
{
    const bool wide = pl_pop_cols() == 1;
    char port[12], first[40], cut[40] = "";
    (void)snprintf(port, sizeof(port), "%.*s", (int)(who - 2 - t), t);
    const gfx_font_t *f = gfx_text_width(UI_FONT_BAND, port, 1) > PL_POP_PORT_W
                              ? UI_FONT_LABEL : UI_FONT_BAND;
    const int dx = gfx_text_width(f, port, 1) + PL_POP_NAME_GAP;
    if (wide) {
        ui_name_cut(who, (top.w - dx) / UI_FONT_LABEL->width, first,
                    sizeof(first));
    } else {
        (void)pl_pop_lines(who, pl_pop_small(), first, cut, sizeof(cut));
    }
    gfx_text_in(c, top, port, f, ink, 1, GFX_ALIGN_LEFT);
    gfx_text_in(c, gfx_rect_make(top.x + dx, top.y, top.w - dx, top.h), first,
                UI_FONT_LABEL, ink, 1, GFX_ALIGN_LEFT);
    if (!wide) {
        gfx_text_in(c, low, cut, UI_FONT_LABEL, ink, 1, GFX_ALIGN_LEFT);
    }
}

/** @brief A row of the list: its text, a port's name small where the list
 *         has a wide one or two columns, and why its port gives no pulse.
 *  @param c The canvas. @param i The row on the page. */
static void draw_pop_row(gfx_canvas_t *c, int i)
{
    char buf[96];
    bool chosen = false, taken = false;
    const int at = pl_v.pop_page * pl_pop_page() + i;
    const char *t = pl_row_text(at, buf, sizeof(buf), &chosen, &taken);
    const gfx_rect_t r = pl_rect(PLANE_C_POP_ROW, i);
    const gfx_color_t ink = chosen  ? ui_fill_ink(UI_ACCENT)
                            : taken ? UI_TEXT_FAINT : UI_TEXT;
    ui_choice_row(c, r, "", chosen, pl_pressed(PLANE_C_POP_ROW, i));
    /* A port that gives no pulse now, under whose it is: the plane is
     * stored for a bench that does, so the row takes a tap. */
    const char *why = pl_v.pop == (uint8_t)PLANE_POP_PORTS
                          ? pl_port_refusal(pl_pop_port(at)) : NULL;
    const bool two = pl_pop_cols() > 1;
    const char *who = (two || pl_pop_small()) ? strstr(t, "  ") : NULL;
    who = (who != NULL && who[2] != '\0') ? who + 2 : NULL;
    const int h = (why != NULL || (two && who != NULL)) ? r.h / 2 : r.h;
    const gfx_rect_t top = gfx_rect_make(r.x + 12, r.y, r.w - 18, h);
    const gfx_rect_t low = gfx_rect_make(r.x + 12, r.y + h, r.w - 18, h);
    if (who != NULL) {
        draw_port_name(c, t, who, top, low, ink);
    } else {
        gfx_text_in(c, top, t, UI_FONT_BAND, ink, 1, GFX_ALIGN_LEFT);
    }
    /* A node's port has no reason: its second line is the name's. */
    if (why != NULL) {
        char tag[32];
        gfx_text_in(c, low, ready_tag(why, tag, sizeof(tag)), UI_FONT_BAND,
                    chosen ? ink : UI_WARN, 1, GFX_ALIGN_LEFT);
    }
}

/**
 * @brief A list.
 * @param c The canvas.
 */
static void draw_list(gfx_canvas_t *c)
{
    const gfx_rect_t b = pl_pop_box();
    char buf[96];
    ui_choice_list(c, b);
    const char *head = title(buf, sizeof(buf));
    ui_panel_header(c, b, head, UI_ACCENT);
    const int n = pl_pop_count();
    for (int i = 0; i < pl_pop_rows()
                    && pl_v.pop_page * pl_pop_page() + i < n; ++i) {
        draw_pop_row(c, i);
    }
    pl_button(c, PLANE_C_POP_PREV, 0, TR(LOG_PREV), true, false);
    pl_button(c, PLANE_C_POP_NEXT, 0, TR(LOG_NEXT), true, false);
    pl_button(c, PLANE_C_POP_CLOSE, 0, TR(EW_CANCEL), true, false);
    if (pl_v.pop == (uint8_t)PLANE_POP_SERVOS) {
        draw_hint(c, b);
    }
}

/** @brief A question's words. */
typedef struct {
    ui_text_id_t title;    /**< its title              */
    ui_text_id_t stay;     /**< the left button        */
    ui_text_id_t discard;  /**< the middle one, or TX_COUNT for none */
    ui_text_id_t keep;     /**< the right one          */
} ask_t;

/**
 * @brief The words of the question that shows; @p why its sentence.
 * @param why Receives the question's sentence.
 * @param n   Size of @p why, bytes.
 * @return The title and the buttons' words
 */
static ask_t question(char *why, size_t n)
{
    const plane_t *p = plane_ctl_plane();
    char name[FM_NAME_BUF], buf[48];
    ui_name_cut(plane_ctl_name(), 40, name, sizeof(name));
    if (pl_v.pop == (uint8_t)PLANE_POP_CHANGED) {
        (void)snprintf(why, n, TR(PL_CHANGED_WHY), name);
        return (ask_t){ TX_PL_CHANGED_TITLE, TX_CANCEL, TX_ED_READ_AGAIN,
                        TX_PL_HOLD_OVERWRITE };
    }
    if (pl_v.pop == (uint8_t)PLANE_POP_DELETE) {
        (void)snprintf(why, n, TR(PL_DELETE_WHY), name);
        return (ask_t){ TX_PL_DELETE_TITLE, TX_CANCEL, TX_COUNT,
                        TX_PL_HOLD_DELETE };
    }
    if (pl_v.pop == (uint8_t)PLANE_POP_UNSAVED) {
        (void)snprintf(why, n, "%s", TR(PB_UNSAVED_WHY));
        return (ask_t){ TX_PB_UNSAVED_TITLE, TX_SET_STAY, TX_PB_LEAVE_IT,
                        TX_PB_SAVE_AGAIN };
    }
    if (pl_v.pop == (uint8_t)PLANE_POP_LOSE) {
        unsigned places = 0u, groups = 0u;
        (void)plane_hidden(p, &places, &groups);
        (void)snprintf(why, n, TR(PL_LOSE_WHY), places, groups);
        return (ask_t){ TX_PL_LOSE_TITLE, TX_CANCEL, TX_COUNT,
                        TX_PL_LOSE_KEEP };
    }
    if (pl_v.pop == (uint8_t)PLANE_POP_UNPLUG) {
        (void)snprintf(why, n, TR(PL_UNPLUG_WHY),
                       pl_target_row(pl_v.target, buf, sizeof(buf)));
        return (ask_t){ TX_PL_UNPLUG_TITLE, TX_CANCEL, TX_COUNT,
                        TX_PL_UNPLUG_KEEP };
    }
    (void)snprintf(why, n, TR(PL_LEAVE_WHY), name);
    return (ask_t){ TX_SET_LEAVE_TITLE, TX_SET_STAY, TX_SET_DISCARD,
                    TX_SET_SAVE };
}

/**
 * @brief A question over the whole body, in SETUP's look.
 * @param c The canvas.
 */
static void draw_question(gfx_canvas_t *c)
{
    const gfx_rect_t r = gfx_rect_make(PL_X, PL_Y, UI_PANEL_W - 2 * PL_X,
                                       PL_CH);
    char why[256];
    const ask_t q = question(why, sizeof(why));
    gfx_clear(c, UI_BG);
    ui_page(c, r, UI_WARN, 3);
    gfx_text(c, r.x + 16, r.y + 14, ui_tr(q.title), UI_FONT_TAG, UI_WARN, 1);
    const char *t = why;
    for (int n = 0; *t != '\0' && n < 5; ++n) {
        const size_t len = ui_wrap_len(t, (r.w - 32) / 12);
        char row[96];
        (void)snprintf(row, sizeof(row), "%.*s", (int)len, t);
        gfx_text(c, r.x + 16, r.y + 62 + n * 30, row, UI_FONT_BODY,
                 UI_TEXT_DIM, 1);
        t += len;
        t += (*t == ' ') ? 1 : 0;
    }
    pl_button(c, PLANE_C_STAY, 0, ui_tr(q.stay), true, false);
    if (q.discard != TX_COUNT) {
        pl_button(c, PLANE_C_DISCARD, 0, ui_tr(q.discard), true, false);
    }
    if (pl_asks_hold()) {
        /* Neutral, DELETE too: the red comes with the hold. */
        ui_hold_button(c, pl_rect(PLANE_C_KEEP, 0), ui_tr(q.keep),
                       UI_PANEL_HI, UI_DANGER_FILL,
                       &pl_v.hold, pl_v.hold.down, true, UI_FONT_BAND);
    } else {
        pl_button(c, PLANE_C_KEEP, 0, ui_tr(q.keep), true,
                  pl_v.pop == (uint8_t)PLANE_POP_LEAVE
                      || pl_v.pop == (uint8_t)PLANE_POP_UNSAVED);
    }
}

void pl_draw_delete(gfx_canvas_t *c)
{
    ui_button_ink(c, pl_rect(PLANE_C_DELETE, 0),
                  pl_locked() ? TR(PL_CREATING) : TR(PL_DELETE), UI_PANEL_HI,
                  UI_DANGER, pl_pressed(PLANE_C_DELETE, 0), !pl_locked(),
                  UI_FONT_BODY);
}

void pl_draw_pop(gfx_canvas_t *c)
{
    switch ((plane_pop_t)pl_v.pop) {
    case PLANE_POP_PORTS:
    case PLANE_POP_SERVOS:
    case PLANE_POP_TARGET:
        draw_list(c);
        break;
    case PLANE_POP_LEAVE:
    case PLANE_POP_CHANGED:
    case PLANE_POP_LOSE:
    case PLANE_POP_DELETE:
    case PLANE_POP_UNPLUG:
    case PLANE_POP_UNSAVED:
        draw_question(c);
        break;
    case PLANE_POP_KEYS:
        gfx_clear(c, UI_BG);
        ui_textkey_render(&pl_v.tk, c);
        break;
    case PLANE_POP_PAD:
        ui_keypad_render(&pl_v.kp, c);
        break;
    case PLANE_POP_NONE:
    default:
        break;
    }
}
