/**
 * @file
 * @brief The display node's boot splash and its own SETUP without
 *        hardware (node_setup.h): the screens' boxes, the taps, the
 *        timers, the edits and the texts.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_setup.h"

#include "node_board_vals.h"
#include "node_ui.h"

#include <stdio.h>
#include <string.h>

/** @brief The boxes, px, on the 320 x 240 screen.  Every box a tap acts
 *  on is NUI_MIN_H (48px) high or more. @{ */
#define SCR_W    320   /**< the screen's width */
#define ROW_Y     32   /**< SETUP's first row's top */
#define ROW_P     52   /**< the rows' pitch */
#define ROW_H     48   /**< a row's height */
#define OPT_Y     32   /**< a choice list's first value */
#define OPT_P     52   /**< its pitch */
#define OPT_H     48   /**< a value's height */
#define KB_Y      40   /**< the keyboard's first key row */
#define KB_P      48   /**< its rows' pitch */
#define KB_W      32   /**< a key's width */
#define KB_H      48   /**< a key's height */
#define KP_Y      44   /**< the keypad's first row */
#define KP_P      48   /**< its rows' pitch */
#define KP_H      48   /**< a key's height */
#define KP_CP     80   /**< its columns' pitch */
#define KP_W      76   /**< a key's width */
#define CHIP_W    50   /**< an address chip */
#define CHIP_P    52   /**< the chips' column pitch */
#define SCAN_Y    36   /**< the scan's first chip row */
#define SCAN_RP   30   /**< its rows' pitch */
#define SCAN_H    26   /**< a chip's height: a result, not a button */
#define AUTO_Y    32   /**< the address choice's AUTO */
#define AUTO_H    48   /**< its height */
#define ADDR_Y    84   /**< its first chip row */
#define ADDR_RP   50   /**< its rows' pitch */
#define ADDR_H    48   /**< a chip's height */
#define COLS       6   /**< chips a row */
#define OK_X     112   /**< the keypad's OK: its left edge */
#define OK_W     200   /**< and its width */
/** @} */

_Static_assert(NS_OPTS == INA228_BOARD_COUNT, "a choice list holds every board");
_Static_assert(NS_P2_BOARD == NS_ROW_BOARD - NS_ROW_SCREEN
               && NS_P2_DIR == NS_ROW_DIR - NS_ROW_SCREEN,
               "a row's choice list is its number");
_Static_assert(NS_SPLASH_MS == NUI_SPLASH_MS, "the splash lasts as node_ui.h says");

/** @brief The keyboard's 40 characters: the letters in the keyboard's
 *  rows, the digits, "-", "_", "." and, last, the backspace character DEL. */
static const char k_kb[NS_KB_CHARS + 1] =
    "QWERTYUIOPASDFGHJKLZXCVBNM1234567890-_.\b";

/** @brief The keypad's digit at each of its grid's 12 places, row by row;
 *  -1 marks DEL, -2 CLR. */
static const int8_t k_kp_grid[12] = { 1, 2, 3, -1, 4, 5, 6, -2, 7, 8, 9, 0 };

void ns_init(ns_t *s, const nst_vals_t *vals, uint8_t lang,
             const uint8_t fw[4], uint32_t now_ms)
{
    memset(s, 0, sizeof *s);
    s->mode = NS_SPLASH;
    s->from = NS_LIST;
    s->lang = lang == RCNODE_LANG_DE ? RCNODE_LANG_DE : RCNODE_LANG_EN;
    if (fw != NULL) {
        memcpy(s->fw, fw, sizeof s->fw);
    }
    s->t_start = now_ms;
    s->t_touch = now_ms;
    if (vals != NULL) {
        s->edit = *vals;
    } else {
        s->edit.shunt = RCNODE_SHUNT_DEF_UOHM;
        s->edit.factor = RCNODE_FACTOR_ONE;
    }
}

/**
 * @brief Whether the mode is one of SETUP's four list pages.
 * @param m ns_mode_t.
 * @return true for NS_LIST to NS_LIST4.
 */
static bool is_list(int m)
{
    return m == NS_LIST || m == NS_LIST2 || m == NS_LIST3 || m == NS_LIST4;
}

bool ns_in_setup(const ns_t *s)
{
    return s != NULL && s->mode != NS_SPLASH && s->mode != NS_METER;
}

/**
 * @brief Show another screen.
 * @param s The state.  @param mode ns_mode_t.
 */
static void go(ns_t *s, int mode)
{
    s->mode = (uint8_t)mode;
    if (mode == NS_ADDR) {
        s->apage = 0u;
    }
    if (is_list(mode)) {
        s->from = (uint8_t)mode;
    }
    ++s->rev;
}

/**
 * @brief Back to the list page a screen was opened from.
 * @param s The state.
 */
static void to_list(ns_t *s)
{
    go(s, s->from);
}

ns_act_t ns_tick(ns_t *s, uint32_t now_ms)
{
    if (s == NULL) {
        return NS_ACT_NONE;
    }
    if (s->mode == NS_SPLASH) {
        if (now_ms - s->t_start >= NS_SPLASH_MS) {
            go(s, NS_METER);
        }
        return NS_ACT_NONE;
    }
    if (ns_in_setup(s) && now_ms - s->t_touch >= NS_IDLE_MS) {
        go(s, NS_METER);
        return NS_ACT_LEAVE;
    }
    return NS_ACT_NONE;
}

uint32_t ns_splash_left(const ns_t *s, uint32_t now_ms)
{
    if (s == NULL || s->mode != NS_SPLASH) {
        return 0u;
    }
    const uint32_t gone = now_ms - s->t_start;
    return gone >= NS_SPLASH_MS ? 0u : NS_SPLASH_MS - gone;
}

/**
 * @brief The chips of the address choice: the scan's INA228s, then the
 *        fixed address in force when the scan did not find it.
 * @param s The state.  @param i The chip.
 * @return The address; 0 past the last.
 */
static uint8_t addr_chip(const ns_t *s, int i)
{
    const unsigned n = s->scan.n_ina228;
    if (i < 0) {
        return 0u;
    }
    if ((unsigned)i < n) {
        return nscan_at(&s->scan, (unsigned)i, true);
    }
    const uint8_t f = s->edit.i228;
    if ((unsigned)i == n && f != RCNODE_I228_AUTO && f != NST_I228_UNREAD
        && !nscan_is_ina228(&s->scan, f)) {
        return f;
    }
    return 0u;
}

/**
 * @brief The choices of the address choice: the scan's INA228s and the
 *        fixed address in force that the scan did not find.
 * @param s The state.
 * @return The count.
 */
static int addr_total(const ns_t *s)
{
    int n = 0;
    while (n < 64 && addr_chip(s, n) != 0u) {
        ++n;
    }
    return n;
}

int ns_addr_pages(const ns_t *s)
{
    if (s == NULL || s->mode != NS_ADDR) {
        return 1;
    }
    const int n = addr_total(s);
    return n > NS_ADDR_CHIPS ? (n + NS_ADDR_CHIPS - 1) / NS_ADDR_CHIPS : 1;
}

int ns_chips(const ns_t *s)
{
    if (s == NULL) {
        return 0;
    }
    if (s->mode == NS_SCAN) {
        return s->scan.n > NS_SCAN_CHIPS ? NS_SCAN_CHIPS - 1 : (int)s->scan.n;
    }
    if (s->mode == NS_ADDR) {
        const int left = addr_total(s) - (int)s->apage * NS_ADDR_CHIPS;
        return left < 0 ? 0 : left > NS_ADDR_CHIPS ? NS_ADDR_CHIPS : left;
    }
    return 0;
}

uint8_t ns_chip_addr(const ns_t *s, int i)
{
    if (s == NULL || i < 0 || i >= ns_chips(s)) {
        return 0u;
    }
    return s->mode == NS_SCAN ? nscan_at(&s->scan, (unsigned)i, false)
                              : addr_chip(s, (int)s->apage * NS_ADDR_CHIPS + i);
}

/**
 * @brief A box.
 * @param out Receives it.
 * @param x Its left edge.
 * @param y Its top.
 * @param w Its width.
 * @param h Its height.
 * @return always true.
 */
static bool box(gfx_rect_t *out, int x, int y, int w, int h)
{
    *out = gfx_rect_make(x, y, w, h);
    return true;
}

/**
 * @brief A keyboard key's box on the page shown.  The ABC page: Q to P,
 *        A to L and DEL, Z to M; the 123 page: 0 to 9, SPACE, CLR and DEL,
 *        "-", "_" and ".".  The foot row: BACK, the other page, OK.
 * @param s The state.  @param k The key.  @param out Receives it.
 * @return false when the key is not on the page shown.
 */
static bool kb_box(const ns_t *s, int k, gfx_rect_t *out)
{
    const int y0 = KB_Y;
    const int y1 = KB_Y + KB_P;
    const int y2 = KB_Y + 2 * KB_P;
    if (k == NS_KB_BACK) {
        *out = nui_foot_rect(0, NUI_FOOT_H);
        return true;
    }
    if (k == NS_KB_PAGE) {
        *out = nui_foot_rect(1, NUI_FOOT_H);
        return true;
    }
    if (k == NS_KB_OK) {
        *out = nui_foot_rect(2, NUI_FOOT_H);
        return true;
    }
    if (k == NS_KB_DEL) {
        return box(out, 9 * KB_W, y1, KB_W, KB_H);
    }
    if (s->kpage == 0u) {
        if (k >= 0 && k < 10) {
            return box(out, k * KB_W, y0, KB_W, KB_H);
        }
        if (k >= 10 && k < 19) {
            return box(out, (k - 10) * KB_W, y1, KB_W, KB_H);
        }
        if (k >= 19 && k < 26) {
            return box(out, (k - 19) * KB_W, y2, KB_W, KB_H);
        }
        return false;
    }
    if (k >= 26 && k < 36) {
        return box(out, (k - 26) * KB_W, y0, KB_W, KB_H);
    }
    if (k >= 36 && k < 39) {
        return box(out, (k - 36) * KB_W, y2, KB_W, KB_H);
    }
    if (k == NS_KB_SPACE) {
        return box(out, 0, y1, 6 * KB_W, KB_H);
    }
    if (k == NS_KB_CLR) {
        return box(out, 6 * KB_W, y1, 3 * KB_W, KB_H);
    }
    return false;
}

/**
 * @brief A keypad key's box.
 * @param k The key: a digit, NS_KP_DEL, NS_KP_CLR, NS_KP_BACK, NS_KP_OK.
 * @param out Receives it.
 * @return false out of range.
 */
static bool kp_box(int k, gfx_rect_t *out)
{
    if (k == NS_KP_BACK) {
        *out = nui_foot_rect(0, NUI_FOOT_H);
        return true;
    }
    if (k == NS_KP_OK) {
        return box(out, OK_X, NUI_FOOT_BOTTOM - NUI_FOOT_H, OK_W, NUI_FOOT_H);
    }
    for (int g = 0; g < 12; ++g) {
        const int v = k_kp_grid[g];
        if ((k >= 0 && k <= 9 && v == k) || (k == NS_KP_DEL && v == -1)
            || (k == NS_KP_CLR && v == -2)) {
            return box(out, 2 + (g % 4) * KP_CP, KP_Y + (g / 4) * KP_P, KP_W,
                       KP_H);
        }
    }
    return false;
}

int ns_opts(const ns_t *s)
{
    if (s == NULL) {
        return 0;
    }
    return s->pick == NS_P2_SCREEN ? (int)NST_SCREEN_N
           : s->pick == NS_P2_DIR  ? (int)NBV_DIRS : NS_OPTS;
}

/** @brief INA228 RANGE's labels, RCNODE_RANGE_*'s order. */
static const int k_range[NS_OPTS] = { NS_TX_AUTO, NS_TX_FINE, NS_TX_COARSE };

const char *ns_pick_title(const ns_t *s)
{
    static const int k_title[NS_P2_ROWS] = {
        [NS_P2_SCREEN] = NS_TX_SCREEN, [NS_P2_LIGHT] = NS_TX_LIGHT,
        [NS_P2_RANGE] = NS_TX_INA_RANGE, [NS_P2_BOARD] = NS_TX_BOARD,
        [NS_P2_DIR] = NS_TX_DIR,
    };
    return s != NULL && s->pick < NS_P2_ROWS
               ? ns_text(s->lang, k_title[s->pick]) : "";
}

const char *ns_opt_label(const ns_t *s, int i)
{
    static const int k_screen[NST_SCREEN_N] = { NS_TX_VALUES, NS_TX_GRAPH };
    static const int k_light[NST_LIGHT_N] = { NS_TX_OFF, NS_TX_POWER,
                                              NS_TX_TEMP };
    if (s == NULL || i < 0 || i >= ns_opts(s)) {
        return "";
    }
    if (s->pick == NS_P2_BOARD) {
        return nbv_board_name(s->lang, (unsigned)i);
    }
    if (s->pick == NS_P2_DIR) {
        return nbv_dir_name(s->lang, i == 1);
    }
    return ns_text(s->lang, s->pick == NS_P2_LIGHT   ? k_light[i]
                            : s->pick == NS_P2_RANGE ? k_range[i]
                                                     : k_screen[i]);
}

int ns_opt_now(const ns_t *s)
{
    if (s == NULL) {
        return 0;
    }
    return s->pick == NS_P2_LIGHT   ? s->edit.light
           : s->pick == NS_P2_RANGE ? s->edit.range
           : s->pick == NS_P2_BOARD ? (int)nbv_board(&s->edit)
           : s->pick == NS_P2_DIR   ? (s->edit.reversed ? 1 : 0)
                                    : s->edit.screen;
}

/** @brief The rows of the four list pages, by slot; -1 for none. */
static const int8_t k_page_row[4][3] = {
    { 0, NS_ROW_SCREEN, NS_ROW_LIGHT },
    { NS_ROW_BOARD, NS_ROW_SHUNT, NS_ROW_FACTOR },
    { NS_ROW_DIR, 2, NS_ROW_RANGE },
    { 1, -1, -1 },
};

int ns_list_row(const ns_t *s, int slot)
{
    if (s == NULL || !is_list(s->mode) || slot < 0 || slot > 2) {
        return -1;
    }
    const int page = s->mode == NS_LIST    ? 0
                     : s->mode == NS_LIST2 ? 1
                     : s->mode == NS_LIST3 ? 2 : 3;
    return k_page_row[page][slot];
}

bool ns_box(const ns_t *s, int t, gfx_rect_t *out)
{
    if (s == NULL || out == NULL) {
        return false;
    }
    const int m = s->mode;
    if (t == NS_T_SETUP) {
        if (m != NS_SPLASH) {
            return false;
        }
        *out = nui_splash_rect();
        return true;
    }
    if (t >= NS_T_ROW0 && t <= NS_T_ROW2) {
        const int slot = t - NS_T_ROW0;
        return ns_list_row(s, slot) >= 0
               && box(out, 0, ROW_Y + slot * ROW_P, SCR_W, ROW_H);
    }
    if (t == NS_T_PAGE && m == NS_ADDR) {
        *out = nui_foot_rect(1, NUI_FOOT_H);
        return ns_addr_pages(s) > 1;
    }
    if (is_list(m) && (t == NS_T_LEFT || t == NS_T_PAGE || t == NS_T_RIGHT)) {
        const int k = t == NS_T_LEFT ? 0 : t == NS_T_PAGE ? 1 : 2;
        *out = nui_foot_rect(k, NUI_FOOT_H);
        return true;
    }
    if (t == NS_T_LEFT || t == NS_T_RIGHT) {
        if (m == NS_PICK && t == NS_T_LEFT) {
            *out = nui_foot_rect(0, NUI_FOOT_H);
            return true;
        }
        if ((m == NS_SCAN || m == NS_ADDR)) {
            *out = nui_foot_rect(t == NS_T_LEFT ? 0 : 2, NUI_FOOT_H);
            return true;
        }
        return false;
    }
    if (t >= NS_T_OPT0 && t <= NS_T_OPT_LAST) {
        const int i = t - NS_T_OPT0;
        return m == NS_PICK && i < ns_opts(s)
               && box(out, 4, OPT_Y + i * OPT_P, SCR_W - 8, OPT_H);
    }
    if (t >= NS_T_KEY0 && t <= NS_T_KEY_LAST) {
        if (m == NS_NAME) {
            return kb_box(s, t - NS_T_KEY0, out);
        }
        return m == NS_SHUNT && t - NS_T_KEY0 < NS_KP_KEYS
               && kp_box(t - NS_T_KEY0, out);
    }
    if (t == NS_T_AUTO) {
        return m == NS_ADDR && box(out, 4, AUTO_Y, SCR_W - 8, AUTO_H);
    }
    if (t >= NS_T_CHIP0 && t <= NS_T_CHIP_LAST) {
        const int i = t - NS_T_CHIP0;
        if (m == NS_SCAN && i < NS_SCAN_CHIPS) {
            return box(out, 4 + (i % COLS) * CHIP_P, SCAN_Y + (i / COLS) * SCAN_RP,
                       CHIP_W, SCAN_H);
        }
        if (m == NS_ADDR && i < NS_ADDR_CHIPS) {
            return box(out, 4 + (i % COLS) * CHIP_P, ADDR_Y + (i / COLS) * ADDR_RP,
                       CHIP_W, ADDR_H);
        }
    }
    return false;
}

bool ns_is_control(const ns_t *s, int t)
{
    if (s == NULL || t <= NS_T_NONE || t >= NS_T_END) {
        return false;
    }
    return !(s->mode == NS_SCAN && t >= NS_T_CHIP0 && t <= NS_T_CHIP_LAST);
}

int ns_hit(const ns_t *s, int x, int y)
{
    if (s == NULL) {
        return NS_T_NONE;
    }
    const int chips = ns_chips(s);
    for (int t = NS_T_SETUP; t < NS_T_END; ++t) {
        gfx_rect_t r;
        if (t >= NS_T_CHIP0 && t <= NS_T_CHIP_LAST && t - NS_T_CHIP0 >= chips) {
            continue;
        }
        if (!ns_is_control(s, t)) {
            continue;
        }
        if (ns_box(s, t, &r) && x >= r.x && x < r.x + r.w && y >= r.y
            && y < r.y + r.h) {
            return t;
        }
    }
    return NS_T_NONE;
}

const char *ns_kb_label(const ns_t *s, int key)
{
    static char ch[2];
    const uint8_t lang = s != NULL ? s->lang : RCNODE_LANG_EN;
    if (key == NS_KB_DEL) {
        return "DEL";
    }
    if (key >= 0 && key < NS_KB_CHARS) {
        ch[0] = k_kb[key];
        ch[1] = '\0';
        return ch;
    }
    switch (key) {
    case NS_KB_SPACE:  return ns_text(lang, NS_TX_SPACE);
    case NS_KB_CLR:    return "CLR";
    case NS_KB_BACK:   return ns_text(lang, NS_TX_BACK);
    case NS_KB_PAGE:   return s != NULL && s->kpage != 0u ? "ABC" : "123";
    case NS_KB_OK:     return "OK";
    default:           return "";
    }
}

const char *ns_kp_label(const ns_t *s, int key)
{
    static const char *const k_digit[10] = { "0", "1", "2", "3", "4",
                                             "5", "6", "7", "8", "9" };
    const uint8_t lang = s != NULL ? s->lang : RCNODE_LANG_EN;
    if (key >= 0 && key <= 9) {
        return k_digit[key];
    }
    switch (key) {
    case NS_KP_DEL:    return "DEL";
    case NS_KP_CLR:    return "CLR";
    case NS_KP_BACK:   return ns_text(lang, NS_TX_BACK);
    case NS_KP_OK:     return "OK";
    default:           return "";
    }
}

void ns_row_value(const ns_t *s, int row, char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return;
    }
    buf[0] = '\0';
    if (s == NULL) {
        return;
    }
    switch (row) {
    case 0:
        (void)snprintf(buf, n, "%s", s->edit.name[0] != '\0'
                       ? s->edit.name : ns_text(s->lang, NS_TX_NONE));
        break;
    case 1:
        if (s->scan.done) {
            (void)snprintf(buf, n, ns_text(s->lang, NS_TX_FOUND),
                           (unsigned)s->scan.n);
        } else {
            (void)snprintf(buf, n, "%s", ns_text(s->lang, NS_TX_TAP_SCAN));
        }
        break;
    case 2:
        if (s->edit.i228 == NST_I228_UNREAD) {
            (void)snprintf(buf, n, "%s", ns_text(s->lang, NS_TX_NOT_READ));
        } else if (s->edit.i228 == RCNODE_I228_AUTO) {
            (void)snprintf(buf, n, "%s", ns_text(s->lang, NS_TX_AUTO));
        } else {
            (void)snprintf(buf, n, "0x%02X", (unsigned)s->edit.i228);
        }
        break;
    case NS_ROW_SHUNT:
        if (s->edit.shunt == NST_SHUNT_UNREAD) {
            (void)snprintf(buf, n, "%s", ns_text(s->lang, NS_TX_NOT_READ));
        } else {
            (void)snprintf(buf, n, "%uuΩ", (unsigned)s->edit.shunt);
        }
        break;
    case NS_ROW_BOARD:
        (void)snprintf(buf, n, "%s", nbv_board_name(s->lang,
                                                   nbv_board(&s->edit)));
        break;
    case NS_ROW_FACTOR:
        nbv_factor(s->lang, s->edit.factor, buf, n);
        break;
    case NS_ROW_DIR:
        (void)snprintf(buf, n, "%s", nbv_dir_name(s->lang, s->edit.reversed));
        break;
    case NS_ROW_SCREEN:
        (void)snprintf(buf, n, "%s", ns_text(s->lang, s->edit.screen == NST_SCREEN_GRAPH
                                         ? NS_TX_GRAPH : NS_TX_VALUES));
        break;
    case NS_ROW_LIGHT:
        (void)snprintf(buf, n, "%s", ns_text(s->lang, s->edit.light == NST_LIGHT_POWER
                                         ? NS_TX_POWER
                                         : s->edit.light == NST_LIGHT_TEMP
                                         ? NS_TX_TEMP : NS_TX_OFF));
        break;
    case NS_ROW_RANGE:
        (void)snprintf(buf, n, "%s", ns_text(s->lang, rcnode_range_ok(s->edit.range)
                                         ? k_range[s->edit.range] : NS_TX_AUTO));
        break;
    default:
        break;
    }
}

/**
 * @brief NAME's keyboard: a key typed.
 * @param s The state.  @param k The key.
 */
static void kb_key(ns_t *s, int k)
{
    const size_t len = strlen(s->text);
    if (k == NS_KB_DEL) {
        if (len > 0u) {
            s->text[len - 1u] = '\0';
        }
    } else if (k == NS_KB_CLR) {
        s->text[0] = '\0';
    } else if (k == NS_KB_PAGE) {
        s->kpage = s->kpage == 0u ? 1u : 0u;
    } else if (k == NS_KB_BACK) {
        to_list(s);
        return;
    } else if (k == NS_KB_OK) {
        /* The spaces at either end are dropped; the rest is the name. */
        const char *a = s->text;
        while (*a == ' ') {
            ++a;
        }
        size_t m = strlen(a);
        while (m > 0u && a[m - 1u] == ' ') {
            --m;
        }
        char name[RCNODE_UNAME_MAX + 1u];
        memcpy(name, a, m);
        name[m] = '\0';
        if (rcnode_uname_ok(name)) {
            memcpy(s->edit.name, name, sizeof s->edit.name);
        }
        to_list(s);
        return;
    } else if (len < RCNODE_UNAME_MAX) {
        s->text[len] = k == NS_KB_SPACE ? ' ' : k_kb[k];
        s->text[len + 1u] = '\0';
    }
    ++s->rev;
}

/**
 * @brief A digit string's value.  @param s The state.  @return Its digits'
 *        number, 99,999 at most.
 */
static unsigned pad_value(const ns_t *s)
{
    unsigned v = 0u;
    for (size_t i = 0u; s->num[i] != '\0'; ++i) {
        v = v * 10u + (unsigned)(s->num[i] - '0');
    }
    return v;
}

/**
 * @brief The keypad's OK: the value into its row when the row takes it.
 * @param s The state.
 * @return false when it is refused.
 */
static bool pad_take(ns_t *s)
{
    const unsigned v = pad_value(s);
    if (s->pad == NS_ROW_FACTOR) {
        if (!rcnode_factor_ok((uint16_t)(v > UINT16_MAX ? 0u : v))) {
            return false;
        }
        s->edit.factor = (uint16_t)v;
        return true;
    }
    if (v < RCNODE_SHUNT_MIN_UOHM || v > RCNODE_SHUNT_MAX_UOHM) {
        return false;
    }
    s->edit.shunt = (uint16_t)v;
    return true;
}

const char *ns_pad_text(const ns_t *s, char *buf, size_t n)
{
    if (s->pad == NS_ROW_FACTOR) {
        nbv_typed(s->num, buf, n);
        return ns_text(s->lang, NS_TX_FACTOR_RANGE);
    }
    (void)snprintf(buf, n, "%suΩ", s->num);
    return ns_text(s->lang, NS_TX_RANGE);
}

/**
 * @brief The keypad of SHUNT or VOLTAGE FACTOR: a key typed.
 * @param s The state.  @param k The key.
 */
static void kp_key(ns_t *s, int k)
{
    const size_t len = strlen(s->num);
    s->refused = false;
    if (k >= 0 && k <= 9) {
        if (len == 1u && s->num[0] == '0') {
            s->num[0] = (char)('0' + k);       /* no leading zero */
        } else if (len < sizeof s->num - 1u) {
            s->num[len] = (char)('0' + k);
            s->num[len + 1u] = '\0';
        }
    } else if (k == NS_KP_DEL) {
        if (len > 0u) {
            s->num[len - 1u] = '\0';
        }
    } else if (k == NS_KP_CLR) {
        s->num[0] = '\0';
    } else if (k == NS_KP_BACK) {
        to_list(s);
        return;
    } else if (k == NS_KP_OK) {
        if (len > 0u && pad_take(s)) {
            to_list(s);
            return;
        }
        s->refused = true;
    }
    ++s->rev;
}

/**
 * @brief A list's three buttons: BACK, the next page, SAVE.
 * @param s The state.  @param t The target.
 * @return What the caller does.
 */
static ns_act_t list_end(ns_t *s, int t)
{
    switch (t) {
    case NS_T_LEFT:
        go(s, NS_METER);
        return NS_ACT_LEAVE;
    case NS_T_RIGHT:
        go(s, NS_METER);
        return NS_ACT_SAVE;
    case NS_T_PAGE:
        go(s, s->mode == NS_LIST    ? NS_LIST2
              : s->mode == NS_LIST2 ? NS_LIST3
              : s->mode == NS_LIST3 ? NS_LIST4 : NS_LIST);
        return NS_ACT_NONE;
    default:
        return NS_ACT_NONE;
    }
}

/**
 * @brief SETUP's list: a row or a button tapped.
 * @param s The state.  @param t The target.
 * @return What the caller does.
 */
static ns_act_t list_tap(ns_t *s, int t)
{
    const int row = t >= NS_T_ROW0 && t <= NS_T_ROW2
                    ? ns_list_row(s, t - NS_T_ROW0) : -1;
    switch (row) {
    case 0:
        memcpy(s->text, s->edit.name, sizeof s->text);
        s->kpage = 0u;
        go(s, NS_NAME);
        return NS_ACT_NONE;
    case 1:
        go(s, NS_SCAN);
        return NS_ACT_SCAN;
    case 2:
        go(s, NS_ADDR);
        return s->scan.done ? NS_ACT_NONE : NS_ACT_SCAN;
    case NS_ROW_SHUNT:
    case NS_ROW_FACTOR: {
        /* A value that cannot be read: no digits. */
        const unsigned v = row == NS_ROW_SHUNT ? s->edit.shunt : s->edit.factor;
        s->pad = (uint8_t)row;
        s->num[0] = '\0';
        if (v != 0u) {
            (void)snprintf(s->num, sizeof s->num, "%u", v);
        }
        s->refused = false;
        go(s, NS_SHUNT);
        return NS_ACT_NONE;
    }
    case NS_ROW_SCREEN:
    case NS_ROW_LIGHT:
    case NS_ROW_RANGE:
    case NS_ROW_BOARD:
    case NS_ROW_DIR:
        s->pick = (uint8_t)(row - NS_ROW_SCREEN);
        go(s, NS_PICK);
        return NS_ACT_NONE;
    default:
        return list_end(s, t);
    }
}

/**
 * @brief A choice list: a value is taken and the page shows again; BACK
 *        keeps the value in force.
 * @param s The state.  @param t The target.
 */
static void pick_tap(ns_t *s, int t)
{
    if (t >= NS_T_OPT0 && t <= NS_T_OPT_LAST && t - NS_T_OPT0 < ns_opts(s)) {
        const uint8_t v = (uint8_t)(t - NS_T_OPT0);
        if (s->pick == NS_P2_LIGHT) {
            s->edit.light = v;
        } else if (s->pick == NS_P2_RANGE) {
            s->edit.range = v;
        } else if (s->pick == NS_P2_BOARD) {
            nbv_board_take(&s->edit, v);
        } else if (s->pick == NS_P2_DIR) {
            s->edit.reversed = v == 1u;
        } else {
            s->edit.screen = v;
        }
        to_list(s);
    } else if (t == NS_T_LEFT) {
        to_list(s);
    }
}

ns_act_t ns_tap(ns_t *s, int x, int y, uint32_t now_ms)
{
    if (s == NULL) {
        return NS_ACT_NONE;
    }
    const int t = ns_hit(s, x, y);
    if (s->mode == NS_SPLASH) {
        if (t == NS_T_SETUP) {
            s->t_touch = now_ms;
            go(s, NS_LIST);
        }
        return NS_ACT_NONE;
    }
    if (!ns_in_setup(s)) {
        return NS_ACT_NONE;
    }
    s->t_touch = now_ms;
    switch (s->mode) {
    case NS_LIST:
    case NS_LIST2:
    case NS_LIST3:
    case NS_LIST4:
        return list_tap(s, t);
    case NS_PICK:
        pick_tap(s, t);
        return NS_ACT_NONE;
    case NS_NAME:
        if (t >= NS_T_KEY0 && t < NS_T_KEY0 + NS_KB_KEYS) {
            kb_key(s, t - NS_T_KEY0);
        }
        return NS_ACT_NONE;
    case NS_SHUNT:
        if (t >= NS_T_KEY0 && t < NS_T_KEY0 + NS_KP_KEYS) {
            kp_key(s, t - NS_T_KEY0);
        }
        return NS_ACT_NONE;
    case NS_SCAN:
        if (t == NS_T_RIGHT) {
            return NS_ACT_SCAN;
        }
        if (t == NS_T_LEFT) {
            to_list(s);
        }
        return NS_ACT_NONE;
    default:    /* NS_ADDR */
        if (t == NS_T_AUTO) {
            s->edit.i228 = RCNODE_I228_AUTO;
            to_list(s);
        } else if (t >= NS_T_CHIP0 && t <= NS_T_CHIP_LAST) {
            s->edit.i228 = ns_chip_addr(s, t - NS_T_CHIP0);
            to_list(s);
        } else if (t == NS_T_PAGE) {
            s->apage = (uint8_t)((s->apage + 1) % ns_addr_pages(s));
            ++s->rev;
        } else if (t == NS_T_RIGHT) {
            return NS_ACT_SCAN;
        } else if (t == NS_T_LEFT) {
            to_list(s);
        }
        return NS_ACT_NONE;
    }
}

void ns_scan_done(ns_t *s, const nscan_t *r)
{
    if (s == NULL || r == NULL) {
        return;
    }
    s->scan = *r;
    if (s->apage >= ns_addr_pages(s)) {
        s->apage = 0u;
    }
    ++s->rev;
}
