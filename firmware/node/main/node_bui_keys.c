/**
 * @file node_bui_keys.c
 * @brief The keypad and the keyboard of the bench-style SETUP (node_bui.h):
 *        the panel's keys (ui_keypad.c, ui_textkey.c) on the round glass.
 *
 * The keypad: 7 8 9 DEL / 4 5 6 CLR / 1 2 3 CANCEL / 0 OK under the field,
 * the range under the keys, in amber after a refused OK.  The keyboard:
 * the field, then 14 characters a page in rows of 4, 5 and 5 (A to N; O to
 * Z, "-" and "_"; 0 to 9, "." and SPACE), then the page key, DEL, CANCEL
 * and OK.  The rows follow the circle: 4 keys where it is narrow, 5 where
 * it is wide, every key 56px (7.3mm) or more.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_bui_int.h"

#include <stdio.h>
#include <string.h>

#include "ui_theme.h"

/** @brief The keys' rows on the round glass: the field, 4 rows, the hint
 *         line, px. @{ */
#define FIELD_Y 34
#define FIELD_H 32  /**< the field's height */
#define KEY_Y   70  /**< the first row's top */
#define KEY_P   60  /**< the rows' pitch */
#define KEY_H   56  /**< a key's height */
#define HINT_Y  310 /**< the hint line's top */
#define HINT_H  16  /**< the hint line's height */
/** @} */

/** @brief A key's label for one character: the character, or SPACE.
 *  @param lang RCNODE_LANG_* @param ch the character @param buf receives
 *  it @return the label */
static const char *char_label(uint8_t lang, char ch, char buf[2])
{
    if (ch == ' ') {
        return lang == RCNODE_LANG_DE ? "LEER" : "SPACE";
    }
    buf[0] = ch;
    buf[1] = '\0';
    return buf;
}

/** @brief CANCEL on a key: the keypad's short German word.
 *  @param lang RCNODE_LANG_* @return the label */
static const char *cancel_label(uint8_t lang)
{
    return lang == RCNODE_LANG_DE ? "ABBRUCH" : "CANCEL";
}

/** @brief The keypad.  @param s the state @param l the readings @param p
 *  the page */
static void keypad(const nb_t *s, const nb_live_t *l, nui_page_t *p)
{
    const uint8_t lang = l->lang;
    const nui_frame_t *f = nui_frame(p->geo);
    int x0 = 0;
    int x1 = 0;
    (void)nui_span(f, FIELD_Y, FIELD_Y + FIELD_H, &x0, &x1);
    nui_item_t *it = nui_add(p, NUI_K_FIELD,
                             gfx_rect_make(x0 + 2, FIELD_Y, x1 - x0 - 4,
                                           FIELD_H), 0u);
    nui_copy(it->sub, sizeof it->sub, nb_row_name(lang, s->row));
    snprintf(it->text, sizeof it->text, "%s%s", s->buf, nb_pad_unit(s->row));
    it->font = NUI_FONT_10;
    static const char k_digits[3][3] = { { '7', '8', '9' },
                                         { '4', '5', '6' },
                                         { '1', '2', '3' } };
    const char *ends[3] = { "DEL", "CLR", cancel_label(lang) };
    const uint16_t end_act[3] = { NB_A_DEL, NB_A_CLR, NB_A_CANCEL };
    for (int r = 0; r < 3; ++r) {
        char d[3][2];
        nui_btn_t k[4];
        for (int c = 0; c < 3; ++c) {
            d[c][0] = k_digits[r][c];
            d[c][1] = '\0';
            k[c] = (nui_btn_t){ d[c], (uint16_t)(NB_A_CHAR + k_digits[r][c]),
                                0u, 0u };
        }
        k[3] = (nui_btn_t){ ends[r], end_act[r], 0u, 0u };
        nui_keys(p, KEY_Y + r * KEY_P, KEY_H, k, 4u);
    }
    const nui_btn_t last[2] = {
        { "0", (uint16_t)(NB_A_CHAR + '0'), 0u, 0u },
        { "OK", NB_A_OK, UI_C_ACCENT, 0u },
    };
    nui_keys(p, KEY_Y + 3 * KEY_P, KEY_H, last, 2u);
    char range[NUI_TXT * 2];
    nb_pad_range(lang, s->row, range, sizeof range);
    nui_line(p, HINT_Y, HINT_H, range, NUI_FONT_8,
             s->bad ? UI_C_WARN : UI_C_TEXT_DIM);
}

/** @brief The keyboard.  @param s the state @param l the readings
 *  @param p the page */
static void keyboard(const nb_t *s, const nb_live_t *l, nui_page_t *p)
{
    static const unsigned k_row_n[3] = { 4u, 5u, 5u };
    static const char *const k_next[NB_KPAGES] = { "OPQ", "123", "ABC" };
    const uint8_t lang = l->lang;
    const nui_frame_t *f = nui_frame(p->geo);
    int x0 = 0;
    int x1 = 0;
    (void)nui_span(f, FIELD_Y, FIELD_Y + FIELD_H, &x0, &x1);
    nui_item_t *it = nui_add(p, NUI_K_FIELD,
                             gfx_rect_make(x0 + 2, FIELD_Y, x1 - x0 - 4,
                                           FIELD_H), 0u);
    snprintf(it->sub, sizeof it->sub, nb_tx(lang, DIAL_N_NAME_COUNT),
             (unsigned)strlen(s->buf), (unsigned)RCNODE_UNAME_MAX);
    snprintf(it->text, sizeof it->text, "%s_", s->buf);
    it->font = NUI_FONT_10;
    it->flags = NUI_F_LEFT | NUI_F_RIGHT;
    const char *page = nb_kpage(s->kpage);
    const size_t len = strlen(page);
    size_t at = 0u;
    for (int r = 0; r < 3; ++r) {
        char d[5][2];
        nui_btn_t k[5];
        for (unsigned c = 0u; c < k_row_n[r]; ++c, ++at) {
            const char ch = at < len ? page[at] : '\0';
            k[c] = (nui_btn_t){ ch != '\0' ? char_label(lang, ch, d[c]) : "",
                                (uint16_t)(NB_A_CHAR + (uint8_t)ch), 0u, 0u };
        }
        nui_keys(p, KEY_Y + r * KEY_P, KEY_H, k, k_row_n[r]);
    }
    const nui_btn_t last[4] = {
        { k_next[s->kpage < NB_KPAGES ? s->kpage : 0u], NB_A_PAGE,
          UI_C_PANEL_HI, 0u },
        { "DEL", NB_A_DEL, 0u, 0u },
        { cancel_label(lang), NB_A_CANCEL, 0u, 0u },
        { "OK", NB_A_OK, UI_C_ACCENT, 0u },
    };
    nui_keys(p, KEY_Y + 3 * KEY_P, KEY_H, last, 4u);
}

/** @brief The C6-1.47's rows: the field, two rows of keys, the hint;
 *  the strip is the frame's. @{ */
#define C6_FIELD_Y 24  /**< the field's top */
#define C6_FIELD_H 40  /**< the field's height */
#define C6_KEY_Y   72  /**< the first row of keys */
#define C6_KEY_P   76  /**< the rows' pitch */
#define C6_HINT_Y  204 /**< under the stepper's one row */
/** @} */

/**
 * @brief The C6-1.47's field: a setting's name over its value.
 * @param p    the page
 * @param name the setting
 * @return the field, its text for the caller
 */
static nui_item_t *c6_field(nui_page_t *p, const char *name)
{
    const nui_frame_t *f = nui_frame(p->geo);
    int x0 = 0;
    int x1 = 0;
    (void)nui_span(f, C6_FIELD_Y, C6_FIELD_Y + C6_FIELD_H, &x0, &x1);
    nui_item_t *it = nui_add(p, NUI_K_FIELD,
                             gfx_rect_make(x0 + 2, C6_FIELD_Y, x1 - x0 - 4,
                                           C6_FIELD_H), 0u);
    nui_copy(it->sub, sizeof it->sub, name);
    it->font = NUI_FONT_10;
    return it;
}

/**
 * @brief The C6-1.47's CANCEL and OK on the strip.
 * @param p    the page
 * @param lang RCNODE_LANG_*
 */
static void c6_strip(nui_page_t *p, uint8_t lang)
{
    const nui_btn_t b[2] = {
        { nb_tx(lang, DIAL_N_CANCEL), NB_A_CANCEL, 0u, 0u },
        { "OK", NB_A_OK, UI_C_ACCENT, 0u },
    };
    nui_buttons(p, nui_frame(p->geo)->strip_y, b, 2u);
}

/** @brief The C6-1.47's stepper: the panel's - and + with hold-repeat.
 *  @param s the state @param l the readings @param p the page */
static void c6_stepper(const nb_t *s, const nb_live_t *l, nui_page_t *p)
{
    const uint8_t lang = l->lang;
    nui_item_t *it = c6_field(p, nb_row_name(lang, s->row));
    snprintf(it->text, sizeof it->text, "%s%s", s->buf, nb_pad_unit(s->row));
    const nui_btn_t k[2] = {
        { "-", NB_A_MINUS, 0u, NUI_F_REPEAT },
        { "+", NB_A_PLUS, 0u, NUI_F_REPEAT },
    };
    const int key_h = nui_frame(p->geo)->tap;
    nui_keys(p, C6_KEY_Y + C6_KEY_P / 2, key_h, k, 2u);
    char range[NUI_TXT * 2];
    nb_pad_range(lang, s->row, range, sizeof range);
    nui_line(p, C6_HINT_Y, 16, range, NUI_FONT_8,
             s->bad ? UI_C_WARN : UI_C_TEXT_DIM);
    c6_strip(p, lang);
}

/** @brief The C6-1.47's NAME: < and > move the cursor, - and + change the
 *  character under it, with hold-repeat.  @param s the state @param l the
 *  readings @param p the page */
static void c6_name(const nb_t *s, const nb_live_t *l, nui_page_t *p)
{
    const uint8_t lang = l->lang;
    nui_item_t *it = c6_field(p, nb_row_name(lang, s->row));
    /* The character under the cursor in brackets; past the end "[_]". */
    const size_t len = strlen(s->buf);
    /* The name, 2 brackets and a '_' past its end: 16 + 3 and the NUL. */
    char t[RCNODE_UNAME_MAX + 4u];
    size_t o = 0u;
    for (size_t i = 0u; i <= len && i <= RCNODE_UNAME_MAX; ++i) {
        if (i == s->cur && o + 3u < sizeof t) {
            t[o++] = '[';
            t[o++] = i < len ? s->buf[i] : '_';
            t[o++] = ']';
        } else if (i < len && o + 1u < sizeof t) {
            t[o++] = s->buf[i];
        }
    }
    t[o] = '\0';
    nui_copy(it->text, sizeof it->text, t);
    const nui_btn_t move[2] = {
        { "<", NB_A_LEFT, 0u, NUI_F_REPEAT },
        { ">", NB_A_RIGHT, 0u, NUI_F_REPEAT },
    };
    const nui_btn_t step[2] = {
        { "-", NB_A_MINUS, 0u, NUI_F_REPEAT },
        { "+", NB_A_PLUS, 0u, NUI_F_REPEAT },
    };
    const int key_h = nui_frame(p->geo)->tap;
    nui_keys(p, C6_KEY_Y, key_h, move, 2u);
    nui_keys(p, C6_KEY_Y + C6_KEY_P, key_h, step, 2u);
    c6_strip(p, lang);
}

void nb_page_keys(const nb_t *s, const nb_live_t *l, nui_page_t *p)
{
    if (p->geo != NUI_GEO_ROUND) {
        if (s->scr == NB_PAD) {
            c6_stepper(s, l, p);
        } else {
            c6_name(s, l, p);
        }
        return;
    }
    if (s->scr == NB_PAD) {
        keypad(s, l, p);
    } else {
        keyboard(s, l, p);
    }
}
