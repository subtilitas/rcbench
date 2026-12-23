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

#include "ui_theme.h"
#include "ui_wrap.h"

/** @brief The list's title. */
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

/** @brief A row's text and whether it is the choice in force or another
 *         position's. */
static const char *row_text(int i, char *buf, size_t n, bool *chosen,
                            bool *taken)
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
        *chosen = pos->port == i;
        if (i == 0) {
            return TR(PL_NO_PORT);
        }
        char port[8], name[48], cut[40];
        const plane_key_t who = plane_port_owner(p, (unsigned)i);
        *taken = who != PLANE_K_NONE && who != pl_v.chosen;
        (void)pl_port_text(p, (unsigned)i, port, sizeof(port));
        ui_name_cut((who != PLANE_K_NONE)
                        ? pl_pos_name(p, who, name, sizeof(name)) : "", 24,
                    cut, sizeof(cut));
        (void)snprintf(buf, n, "%s  %s", port, cut);
        return buf;
    }
    if (i == 0) {
        *chosen = pos->servo[0] == '\0';
        return TR(PL_NO_SERVO);
    }
    const char *id = plane_ctl_servos(NULL, NULL)[i - 1];
    *chosen = strcmp(pos->servo, id) == 0;
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t k = plane_list(p, keys);
    for (size_t j = 0u; j < k && !*chosen; ++j) {
        *taken = *taken || strcmp(plane_pos(p, keys[j])->servo, id) == 0;
    }
    return id;
}

/** @brief A list. */
static void draw_list(gfx_canvas_t *c)
{
    const gfx_rect_t b = pl_pop_box();
    char buf[96];
    ui_choice_list(c, b);
    gfx_text_in(c, gfx_rect_make(b.x + 22, b.y + 10, b.w - 44, 20),
                title(buf, sizeof(buf)), UI_FONT_BAND, UI_ACCENT, 1,
                GFX_ALIGN_LEFT);
    const int n = pl_pop_count();
    if (pl_v.pop == (uint8_t)PLANE_POP_SERVOS) {
        uint8_t have = 0u;
        uint16_t total = 0u;
        (void)plane_ctl_servos(&have, &total);
        if (total > have) {
            char line[48];
            (void)snprintf(line, sizeof(line), TR(PL_NEWEST), (unsigned)have,
                           (unsigned)total);
            gfx_text_in(c, gfx_rect_make(b.x + b.w - 262, b.y, 250, 40), line,
                        UI_FONT_BAND, UI_WARN, 1, GFX_ALIGN_RIGHT);
        }
    }
    for (int i = 0; i < pl_pop_rows(); ++i) {
        const int at = pl_v.pop_page * PL_POP_ROWS + i;
        if (at >= n) {
            break;
        }
        bool chosen = false, taken = false;
        const char *t = row_text(at, buf, sizeof(buf), &chosen, &taken);
        const gfx_rect_t r = pl_rect(PLANE_C_POP_ROW, i);
        ui_choice_row(c, r, "", chosen, pl_pressed(PLANE_C_POP_ROW, i));
        gfx_text_in(c, gfx_rect_make(r.x + 12, r.y, r.w - 18, r.h), t,
                    UI_FONT_BAND, chosen  ? UI_TEXT_ON_LIGHT
                                  : taken ? UI_TEXT_FAINT
                                          : UI_TEXT, 1, GFX_ALIGN_LEFT);
    }
    pl_button(c, PLANE_C_POP_PREV, 0, TR(LOG_PREV), true, false);
    pl_button(c, PLANE_C_POP_NEXT, 0, TR(LOG_NEXT), true, false);
    pl_button(c, PLANE_C_POP_CLOSE, 0, TR(EW_CANCEL), true, false);
    if (pl_v.pop == (uint8_t)PLANE_POP_SERVOS && n <= PL_POP_ROWS) {
        const gfx_rect_t r = pl_rect(PLANE_C_POP_CLOSE, 0);
        const char *line = (plane_ctl_servos_state() != PLANE_LIST_READY)
                               ? TR(PL_READING)
                               : (n <= 1) ? TR(PL_NO_IDS) : "";
        const size_t len = ui_wrap_len(line, 42);
        char row[64];
        (void)snprintf(row, sizeof(row), "%.*s", (int)len, line);
        gfx_text(c, b.x + 22, r.y + 2, row, UI_FONT_BAND, UI_TEXT_DIM, 1);
        gfx_text(c, b.x + 22, r.y + 24, line + len, UI_FONT_BAND,
                 UI_TEXT_DIM, 1);
    }
}

/** @brief A question over the whole body, in SETUP's look. */
static void draw_question(gfx_canvas_t *c)
{
    const bool changed = pl_v.pop == (uint8_t)PLANE_POP_CHANGED;
    const gfx_rect_t r = gfx_rect_make(PL_X, PL_Y, UI_PANEL_W - 2 * PL_X,
                                       PL_CH);
    gfx_clear(c, UI_BG);
    gfx_fill_rect(c, r.x, r.y, r.w, r.h, UI_PANEL);
    for (int i = 0; i < 3; ++i) {
        gfx_draw_rect(c, r.x + i, r.y + i, r.w - 2 * i, r.h - 2 * i, UI_WARN);
    }
    gfx_text(c, r.x + 16, r.y + 14,
             changed ? TR(PL_CHANGED_TITLE) : TR(SET_LEAVE_TITLE),
             UI_FONT_TAG, UI_WARN, 1);
    char name[FM_NAME_BUF], buf[192];
    ui_name_cut(plane_ctl_name(), 40, name, sizeof(name));
    (void)snprintf(buf, sizeof(buf), changed ? TR(PL_CHANGED_WHY)
                                             : TR(PL_LEAVE_WHY), name);
    const char *t = buf;
    for (int n = 0; *t != '\0' && n < 4; ++n) {
        const size_t len = ui_wrap_len(t, (r.w - 32) / 12);
        char row[96];
        (void)snprintf(row, sizeof(row), "%.*s", (int)len, t);
        gfx_text(c, r.x + 16, r.y + 62 + n * 30, row, UI_FONT_BODY,
                 UI_TEXT_DIM, 1);
        t += len;
        t += (*t == ' ') ? 1 : 0;
    }
    pl_button(c, PLANE_C_STAY, 0, TR(SET_STAY), true, false);
    pl_button(c, PLANE_C_DISCARD, 0,
              changed ? TR(ED_READ_AGAIN) : TR(SET_DISCARD), true, false);
    if (changed) {
        ui_hold_button(c, pl_rect(PLANE_C_KEEP, 0),
                       TR(PL_HOLD_OVERWRITE), UI_PANEL_HI, UI_DANGER,
                       &pl_v.hold, pl_v.hold.down, true, UI_FONT_BAND);
    } else {
        pl_button(c, PLANE_C_KEEP, 0, TR(SET_SAVE), true, true);
    }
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
