/**
 * @file
 * @brief SETUP > WIRELESS > PRINTER: the Driver row and its list, the Roll
 *        row's list for a printer file of `roll source fixed`, and the
 *        driver's words (wireless_printer.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "wireless_printer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "settings.h"
#include "settings_screen.h"
#include "ui_screen.h"
#include "ui_setlist.h"
#include "ui_text.h"

/** @brief Bytes of a list row's text with its NUL. */
#define DRV_TEXT 48u
/** @brief Characters of a file's name a row shows: the list's 400px rows
 *         hold 23 characters of their smaller face. */
#define DRV_NAME_CUT 10u
/** @brief Characters of an outranked file's name a row shows. */
#define DRV_SHADOW_CUT 6u
/** @brief Characters of a refused file's id a row shows. */
#define DRV_ID_CUT 10u

/** @brief What a row of the driver list is. */
typedef enum {
    DRV_FILE = 0, /**< a file in force: a tap takes it */
    DRV_SHADOW,   /**< a card file the built-in file of its id outranks */
    DRV_REFUSED,  /**< a refused card file */
    DRV_MANY,     /**< the files past the 16th */
    DRV_RESCAN    /**< RESCAN FILES */
} drv_kind_t;

/** @brief The list as choices() built it last. */
static struct {
    uint8_t n;                               /**< rows */
    uint8_t kind[UI_SL_CHOICES_MAX];         /**< drv_kind_t */
    int16_t entry[UI_SL_CHOICES_MAX];        /**< the index entry, -1 */
    char    text[UI_SL_CHOICES_MAX][DRV_TEXT]; /**< the words */
} s_list; /**< the one instance */

/** @brief The rescan the panel runs; NULL none (the host's). */
static bool (*s_rescan)(void);

void wireless_printer_set_rescan(bool (*fn)(void))
{
    s_rescan = fn;
}

/**
 * @brief Copy @p src in upper case, cut to fit.
 * @param dst The text.  @param n Its size.  @param src The source.
 */
static void upper(char *dst, size_t n, const char *src)
{
    size_t i = 0u;
    for (; src[i] != '\0' && i + 1u < n; ++i) {
        const char ch = src[i];
        dst[i] = (ch >= 'a' && ch <= 'z') ? (char)(ch - 32) : ch;
    }
    dst[i] = '\0';
}

/**
 * @brief A file in force in words: `T50M PRO V1 BUILT IN`, `NIIMBOT B1 V2
 *        CARD`.
 * @param e   The entry.
 * @param out Takes it.
 * @param n   Its size, bytes.
 */
static void wireless_printer_file_word(const prn_entry_t *e, char *out, size_t n)
{
    char name[DRV_NAME_CUT + 1u];
    upper(name, sizeof(name), e->name);
    snprintf(out, n, e->builtin ? TR(PRN_DRV_BUILTIN) : TR(PRN_DRV_CARD),
             name, (unsigned)e->version);
}

/**
 * @brief A refusal in words: `FILE ERROR E07 LINE 12`, `FILE ERROR E31`.
 * @param e   The entry.
 * @param out Takes it.
 * @param n   Its size, bytes.
 */
static void wireless_printer_refusal_word(const prn_entry_t *e, char *out, size_t n)
{
    if (e->line != 0u) {
        snprintf(out, n, TR(PRN_DRV_ERROR_LINE), (unsigned)e->code,
                 (unsigned)e->line);
    } else {
        snprintf(out, n, TR(PRN_DRV_ERROR), (unsigned)e->code);
    }
}

/**
 * @brief Driver's value: the file that drives the bound printer's id
 *        (`prn_drv`) with its version and place, the card file's refusal
 *        when no file of that id loads, or NO PRINTER FILE.
 * @param out Takes it.
 * @param n   Its size, bytes.
 */
static void wireless_printer_driver_word(char *out, size_t n)
{
    const prn_index_t *x = prn_index_now();
    const char *id = settings_text(SET_TEXT_PRN_DRV);
    const int d = prn_index_driver(x, id);
    const int r = prn_index_refused(x, id);
    if (d >= 0) {
        wireless_printer_file_word(&x->e[d], out, n);
    } else if (r >= 0) {
        wireless_printer_refusal_word(&x->e[r], out, n);
    } else {
        snprintf(out, n, "%s", TR(PRINT_ERR_NO_FILE));
    }
}

/**
 * @brief Add a row to the list while it has room for it and RESCAN FILES.
 * @param kind  drv_kind_t.
 * @param entry The entry, -1 none.
 * @return The row's text to fill, NULL when the list is full.
 */
static char *add(uint8_t kind, int entry)
{
    if (s_list.n + 1u >= UI_SL_CHOICES_MAX && kind != DRV_RESCAN) {
        return NULL;
    }
    const uint8_t i = s_list.n++;
    s_list.kind[i] = kind;
    s_list.entry[i] = (int16_t)entry;
    s_list.text[i][0] = '\0';
    return s_list.text[i];
}

/**
 * @brief Add a file in force to the list.
 * @param x The index.  @param i Its entry.
 */
static void add_file(const prn_index_t *x, int i)
{
    char *t = add(DRV_FILE, i);
    if (t != NULL) {
        wireless_printer_file_word(&x->e[i], t, DRV_TEXT);
    }
}

/**
 * @brief Add a refused card file: its id cut to DRV_ID_CUT, its code and
 *        line.
 * @param x The index.  @param i Its entry.
 */
static void add_refused(const prn_index_t *x, int i)
{
    const prn_entry_t *e = &x->e[i];
    char *t = add(DRV_REFUSED, i);
    if (t == NULL) {
        return;
    }
    char id[DRV_ID_CUT + 1u];
    snprintf(id, sizeof(id), "%.10s", e->id);
    if (e->line != 0u) {
        snprintf(t, DRV_TEXT, TR(PRN_DRV_REFUSED_LINE), id, (unsigned)e->code,
                 (unsigned)e->line);
    } else {
        snprintf(t, DRV_TEXT, TR(PRN_DRV_REFUSED), id, (unsigned)e->code);
    }
}

/**
 * @brief Add a card file a built-in file outranks.
 * @param x The index.  @param i Its entry.
 */
static void add_shadow(const prn_index_t *x, int i)
{
    char *t = add(DRV_SHADOW, i);
    if (t != NULL) {
        char name[DRV_SHADOW_CUT + 1u];
        upper(name, sizeof(name), x->e[i].name);
        snprintf(t, DRV_TEXT, TR(PRN_DRV_SHADOW), name,
                 (unsigned)x->e[i].version);
    }
}

/**
 * @brief The list: the files in force that match the bound printer, best
 *        first; the other files in force; the refused card files; the card
 *        files a built-in outranks; the files not read; RESCAN FILES.
 */
static void build(void)
{
    const prn_index_t *x = prn_index_now();
    memset(&s_list, 0, sizeof(s_list));
    uint8_t order[PRN_INDEX_MAX];
    const unsigned n = prn_index_order(x, order, PRN_INDEX_MAX);
    const int best = prn_index_best_for(x, settings_text(SET_TEXT_PRN_ADDR),
                                        settings_text(SET_TEXT_PRN_NAME));
    if (best >= 0) {
        add_file(x, best);
    }
    for (unsigned k = 0u; k < n; ++k) {
        if ((int)order[k] != best) {
            add_file(x, (int)order[k]);
        }
    }
    for (unsigned i = 0u; i < x->n; ++i) {
        if (x->e[i].code != 0u) {
            add_refused(x, (int)i);
        }
    }
    for (unsigned i = 0u; i < x->n; ++i) {
        if (x->e[i].code == 0u && !prn_index_in_force(x, (int)i)) {
            add_shadow(x, (int)i);
        }
    }
    if (x->over > 0u) {
        char *t = add(DRV_MANY, -1);
        if (t != NULL) {
            snprintf(t, DRV_TEXT, TR(PRN_DRV_MANY), (unsigned)x->over);
        }
    }
    char *t = add(DRV_RESCAN, -1);
    snprintf(t, DRV_TEXT, "%s", TR(PRN_DRV_RESCAN));
}

/** @brief The Driver list's rows. @return Their count. */
static int drv_choices(void)
{
    build();
    return (int)s_list.n;
}

/** @brief Row @p i's text. @param i The row. @return The row's text. */
static const char *drv_choice(int i)
{
    return (i >= 0 && i < (int)s_list.n) ? s_list.text[i] : "";
}

/** @brief The row of the file that drives the printer now. @return It, -1
 *         none. */
static int drv_chosen(void)
{
    const int d = prn_index_driver(prn_index_now(),
                                   settings_text(SET_TEXT_PRN_DRV));
    for (int i = 0; i < (int)s_list.n; ++i) {
        if (s_list.kind[i] == DRV_FILE && s_list.entry[i] == d) {
            return i;
        }
    }
    return -1;
}

/**
 * @brief Why the driver may not change now: a job, a scan or an update
 *        runs.
 * @return The band's text, NULL when it may.
 */
static const char *drv_refused(void)
{
    const print_view_t *v = print_ctl_view();
    if (print_view_busy(v) || v->scanning) {
        return TR(PRN_DRV_BUSY);
    }
    if (v->update) {
        return TR(PRN_BIND_UPD);
    }
    return NULL;
}

/** @brief A tap on row @p i of the Driver list. @param i The row. */
static void drv_pick(int i)
{
    if (i < 0 || i >= (int)s_list.n) {
        return;
    }
    const prn_index_t *x = prn_index_now();
    const int e = s_list.entry[i];
    const char *why = drv_refused();
    switch (s_list.kind[i]) {
    case DRV_FILE:
        if (why != NULL) {
            ui_router_set_alert(why);
        } else if (e >= 0 && (unsigned)e < x->n) {
            settings_set_text(SET_TEXT_PRN_DRV, x->e[e].id);
            settings_request_save();
        }
        break;
    case DRV_REFUSED:
        if (e >= 0 && (unsigned)e < x->n) {
            char why_e[DRV_TEXT];
            char line[96];
            wireless_printer_refusal_word(&x->e[e], why_e, sizeof(why_e));
            snprintf(line, sizeof(line), "%s: %s", x->e[e].file, why_e);
            ui_router_set_alert(line);
        }
        break;
    case DRV_SHADOW:
        ui_router_set_alert(TR(PRN_DRV_SHADOWED));
        break;
    case DRV_MANY:
        ui_router_set_alert(TR(PRN_DRV_MANY_NOTE));
        break;
    case DRV_RESCAN:
    default:
        if (why != NULL) {
            ui_router_set_alert(why);
        } else if (s_rescan == NULL || !s_rescan()) {
            ui_router_set_alert(TR(PRN_DRV_RESCAN_BUSY));
        }
        break;
    }
    settings_screen_invalidate();
}

/** @brief Driver's value. @param out The text. @param n Its size. */
static void drv_value(char *out, size_t n)
{
    wireless_printer_driver_word(out, n);
}

const ui_setlist_custom_t wireless_printer_drv_row = {
    .label = TX_PRN_ROW_DRV, .help = TX_PRN_ROW_DRV_HELP,
    .value_text = drv_value, .choices = drv_choices, .choice = drv_choice,
    .chosen = drv_chosen, .pick = drv_pick,
};

/* ------------------------------------------------------------- Roll */

/** @brief Bytes of a roll's text with its NUL. */
#define ROLL_TEXT 32u

/** @brief The Roll list's texts as choices() built them last. */
static char s_rolls[PRN_ROLLS][ROLL_TEXT];

/** @brief The Roll list's rows: the file's rolls for `roll source fixed`,
 *         else none.  @return Their count. */
static int roll_choices(void)
{
    const print_view_t *v = print_ctl_view();
    if (!v->roll_fixed) {
        return 0;
    }
    const unsigned n = v->nroll < PRN_ROLLS ? v->nroll : PRN_ROLLS;
    for (unsigned i = 0u; i < n; ++i) {
        snprintf(s_rolls[i], ROLL_TEXT, TR(PRN_ROLL),
                 (unsigned)v->rolls[i].w, (unsigned)v->rolls[i].h,
                 (unsigned)v->rolls[i].gap);
    }
    return (int)n;
}

/** @brief Roll @p i's text. @param i The row. @return The roll's text. */
static const char *roll_choice(int i)
{
    return (i >= 0 && i < (int)PRN_ROLLS) ? s_rolls[i] : "";
}

/** @brief The roll in use. @return Its row. */
static int roll_chosen(void)
{
    return (int)print_ctl_view()->roll_pick;
}

/** @brief A tap on roll @p i: kept in `prn_roll`. @param i The row. */
static void roll_pick(int i)
{
    const print_view_t *v = print_ctl_view();
    if (i < 0 || i >= (int)v->nroll || i >= (int)PRN_ROLLS) {
        return;
    }
    if (print_view_busy(v)) {
        ui_router_set_alert(TR(PRN_DRV_BUSY));
        return;
    }
    char text[SETTINGS_TEXT_MAX];
    snprintf(text, sizeof(text), "%ux%u", (unsigned)v->rolls[i].w,
             (unsigned)v->rolls[i].h);
    settings_set_text(SET_TEXT_PRN_ROLL, text);
    settings_request_save();
    settings_screen_invalidate();
}

void wireless_printer_roll_of(uint8_t *w_mm, uint8_t *h_mm)
{
    const char *s = settings_text(SET_TEXT_PRN_ROLL);
    char *end = NULL;
    const unsigned long w = strtoul(s, &end, 10);
    unsigned long h = 0u;
    bool ok = end != s && *end == 'x' && w <= 255u;
    if (ok) {
        const char *hs = end + 1;
        h = strtoul(hs, &end, 10);
        ok = end != hs && *end == '\0' && h <= 255u;
    }
    *w_mm = ok ? (uint8_t)w : 0u;
    *h_mm = ok ? (uint8_t)h : 0u;
}

/** @brief Roll's value: the roll picked of a file of fixed rolls, the
 *         roll read, NO LABEL, or --.
 *  @param out The text. @param n Its size. */
static void roll_value(char *out, size_t n)
{
    const print_view_t *v = print_ctl_view();
    if (v->roll_fixed && v->roll_pick < v->nroll) {
        const prn_roll_t *r = &v->rolls[v->roll_pick];
        snprintf(out, n, TR(PRN_ROLL), (unsigned)r->w, (unsigned)r->h,
                 (unsigned)r->gap);
    } else if (v->w_mm != 0u && v->h_mm != 0u) {
        snprintf(out, n, TR(PRN_ROLL), (unsigned)v->w_mm, (unsigned)v->h_mm,
                 (unsigned)v->gap_mm);
    } else if (v->phase == PRINT_FAILED && v->err == PRINT_ERR_NO_LABEL) {
        snprintf(out, n, "%s", TR(PRINT_ERR_NO_LABEL));
    } else {
        snprintf(out, n, "--");
    }
}

const ui_setlist_custom_t wireless_printer_roll_row = {
    .label = TX_PRN_ROW_ROLL, .help = TX_PRN_ROW_ROLL_HELP,
    .value_text = roll_value, .choices = roll_choices, .choice = roll_choice,
    .chosen = roll_chosen, .pick = roll_pick,
};
