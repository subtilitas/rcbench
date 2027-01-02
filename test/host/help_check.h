/**
 * @file
 * @brief The screen guide's page check the help suites share: every page
 *        of a screen, as the bench is now, fits its dock and marks controls
 *        the dock leaves in view (check_pages()), and the same over every
 *        language, theme, SAFE and ARMED, link up and down
 *        (check_every_state()).
 *
 * Only static helpers.  Include after greatest.h.
 *
 * Used by:
 * - test_help_pages.c
 * - test_help_setup.c
 * - test_help_outputs.c
 * - test_help_logs.c
 * - test_help_files.c
 * - test_help_guides.c
 * - test_help_receiver.c
 * - test_help_srvn.c
 * - test_help_net.c
 * - test_plane_screen.c
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdio.h>
#include <string.h>

#include "ui_band.h"
#include "ui_help.h"
#include "ui_layout.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "../../shared/ui/frame/ui_help_test.h"

/**
 * @brief Whether @p a and @p b come closer than @p gap px.
 * @param a   A rect.
 * @param b   Another.
 * @param gap The distance, px; 0 for an overlap.
 * @return True when they do.
 */
static bool __attribute__((unused)) near(gfx_rect_t a, gfx_rect_t b, int gap)
{
    return a.x < b.x + b.w + gap && b.x < a.x + a.w + gap
           && a.y < b.y + b.h + gap && b.y < a.y + a.h + gap;
}

/** @brief An item row's cells (ui_help.c CELLS): 41. */
#define HELP_ITEM_CELLS 41

/**
 * @brief The first name of more than one word that a dock row of item text
 *        @p t splits at a row's end, or NULL: SD CARD, PD MINI, MOTOR & ESC,
 *        ESC STICK, LIMIT RUN, RUDDER AUTO, RUDER AUTO, PANEL UPDATE.
 * @param t The label, two spaces and the item's text.
 * @return The split name, or NULL.
 */
static const char *__attribute__((unused)) split_name(const char *t)
{
    static const char *const k_names[] = {
        "SD CARD", "PD MINI", "MOTOR & ESC", "ESC STICK", "LIMIT RUN",
        "RUDDER AUTO", "RUDER AUTO", "PANEL UPDATE",
    };
    const char *at = t;
    while (*at != '\0') {
        const size_t len = ui_help_row_len(at, HELP_ITEM_CELLS);
        if (len == 0u) {
            return NULL;
        }
        const size_t cut = (size_t)(at - t) + len;
        for (size_t k = 0; k < sizeof(k_names) / sizeof(k_names[0]); ++k) {
            const size_t n = strlen(k_names[k]);
            for (size_t st = (cut >= n) ? cut - n : 0u; st < cut; ++st) {
                if (st + n > cut && strncmp(t + st, k_names[k], n) == 0) {
                    return k_names[k];
                }
            }
        }
        at += len;
        while (*at == ' ') {
            ++at;
        }
    }
    return NULL;
}

/**
 * @brief Whether @p in lies inside @p out.
 * @param in  The inner rect.
 * @param out The outer rect.
 * @return True when it does.
 */
static bool __attribute__((unused)) inside(gfx_rect_t in, gfx_rect_t out)
{
    return in.x >= out.x && in.y >= out.y && in.x + in.w <= out.x + out.w
           && in.y + in.h <= out.y + out.h;
}

/**
 * @brief Whether @p a and @p b are the same rect.
 * @param a A rect.
 * @param b Another.
 * @return True when x, y, w and h match.
 */
static bool __attribute__((unused)) same(gfx_rect_t a, gfx_rect_t b)
{
    return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
}

/** @brief A guide's item under UI_TAP_MIN in height or width. */
typedef struct {
    int text;        /**< its TX_HG_ text                             */
    int least;       /**< the smaller side it has, px; less fails     */
    const char *why; /**< why it stays so                             */
} small_item_t;

/**
 * @brief What a guide marks on less than UI_TAP_MIN, 48px: a reading that
 *        takes no press, or a control its screen has no more room for
 *        (docs/Screens.md, "Touch targets").  A new one fails.
 */
static const small_item_t __attribute__((unused)) k_small_items[] = {
    /* The band, 60px with its controls drawn 44px tall. */
    { TX_HG_OV_ARM, 44, "a chip of the band" },
    { TX_HG_OV_GUIDE, 40, "the band's ?" },
    { TX_HG_OV_SHOT, -10, "the band's free part, as wide as the chips leave it" },
    /* Rows and chips of 40px and more. */
    { TX_HG_MO_TABS, 46, "LIVE and PROGRAM" },
    { TX_HG_MO_PLOT, 40, "the telemetry card's tabs" },
    { TX_HG_MO_LOG, 40, "RENAME LOG in the card's head" },
    { TX_HG_LOG_ROW, 44, "a file's row" },
    { TX_HG_FS_ROW, 44, "an entry's row" },
    { TX_HG_LOG_CHIP, 44, "a series' chip" },
    { TX_HG_LOG_GRAPH_CHIP, 44, "a series' chip" },
    { TX_HG_LOG_CMP_CHIP, 44, "a file's chip" },
    { TX_HG_SV_SPEED, 40, "the speed's row" },
    { TX_HG_SV_TYPE, 32, "the profile's line on the output card" },
    { TX_HG_SN_B_ROW, 27, "one of 9 rows that fill the table" },
    /* Readings: no press. */
    { TX_HG_OV_MARK, 32, "a mark on a tile" },
    { TX_HG_SU_RANGE, 40, "a reading" },
    { TX_HG_ES_COUNT, 20, "a reading" },
    { TX_HG_ES_NOTE, 40, "a reading" },
    { TX_HG_LOG_GRAPH_LEGEND, 44, "a reading" },
    { TX_HG_SV_ANGLE, 40, "a reading" },
    { TX_HG_SV_RDY_RAIL, 28, "a reading" },
    { TX_HG_LK_CARD, 38, "a reading" },
    { TX_HG_SV_DRV_RAIL, 24, "a reading" },
    { TX_HG_SV_PRG_RAIL, 28, "a reading" },
    { TX_HG_PRG_NOTES, 20, "the session's lines, a tap on paged ones turns them" },
};

/**
 * @brief Fail for an item on less than 48px that k_small_items does not
 *        list, or one that got smaller than its entry.
 * @param it   The item.
 * @param what The state, for a failure.
 */
static void __attribute__((unused))
check_tap(const ui_help_item_t *it, const char *what)
{
    const int side = it->rect.h < it->rect.w ? it->rect.h : it->rect.w;
    if (side >= UI_TAP_MIN) {
        return;
    }
    for (size_t i = 0; i < sizeof(k_small_items) / sizeof(k_small_items[0]);
         ++i) {
        if (k_small_items[i].text == (int)it->text
            && side >= k_small_items[i].least) {
            return;
        }
    }
    T_FAIL("%s: %s (text %d) takes its press on %d x %dpx, under %d", what,
           it->label, (int)it->text, it->rect.w, it->rect.h, UI_TAP_MIN);
}

/**
 * @brief Every page of @p sc, on top, as the bench is now: PREV and NEXT
 *        in one place over no chip, "?" or STOP; 1 to 5 items, each with a
 *        label and a text of 3 rows at most, in the live half or the band
 *        and under no dock or button; badges in the live half, 2px apart;
 *        no safe control under the dock, SAFE as well; while ARMED only
 *        pages for ARMED, and on those no must_show under the dock.  A
 *        finding fails the case with @p what.
 * @param sc   The screen.
 * @param what The state, for a failure.
 */
static void __attribute__((unused))
check_pages(const ui_screen_t *sc, const char *what)
{
    /* PREV and NEXT where page 1 has them, on every page.  A state that
     * offers no page has the band show no "?": nothing to check (SERVO's
     * function screens while ARMED, whose DISARM either dock covers). */
    const bool armed = ui_router_status()->armed;
    if (ui_help_count(sc, armed) == 0) {
        return;
    }
    ui_help_page_t p0;
    if (!ui_help_page(sc, armed, 0, &p0)) {
        T_FAIL("%s: no page 1", what);
        return;
    }
    const gfx_rect_t prev0 = ui_help_button_rect(p0.side, UI_HELP_HIT_PREV);
    const gfx_rect_t next0 = ui_help_button_rect(p0.side, UI_HELP_HIT_NEXT);
    /* And clear of every chip the band shows now, "?" and STOP. */
    for (int chip = UI_BAND_CHIP_NONE + 1; chip < UI_BAND_CHIP_COUNT;
         ++chip) {
        gfx_rect_t r;
        if (ui_band_chip_rect(ui_router_status(), (ui_band_chip_t)chip, &r)
            && (near(r, prev0, 2) || near(r, next0, 2))) {
            T_FAIL("%s: chip %d at x %d is under PREV or NEXT", what, chip,
                   r.x);
        }
    }
    if (near(ui_band_guide_rect(), next0, 2)
        || near(ui_band_stop_rect(), next0, 2)) {
        T_FAIL("%s: NEXT covers \"?\" or STOP", what);
    }
    const int offered = ui_help_count(sc, armed);
    if (offered != sc->help_count() && !armed) {
        T_FAIL("%s: %d pages offered, %d given", what, offered,
               sc->help_count());
    }
    const bool note = ui_help_armed_note(sc, armed);
    const gfx_rect_t band = gfx_rect_make(0, 0, UI_PANEL_W, UI_BAND_H);
    for (int n = 0; n < offered; ++n) {
        ui_help_page_t p;
        if (!ui_help_page(sc, armed, n, &p)) {
            T_FAIL("%s: page %d missing", what, n + 1);
            continue;
        }
        const gfx_rect_t dock = ui_help_dock_rect(p.side);
        const gfx_rect_t live = ui_help_live_rect(p.side);
        const gfx_rect_t prev = ui_help_button_rect(p.side,
                                                    UI_HELP_HIT_PREV);
        const gfx_rect_t next = ui_help_button_rect(p.side,
                                                    UI_HELP_HIT_NEXT);
        if (!same(next, next0) || !same(prev, prev0)) {
            T_FAIL("%s: NEXT at x %d y %d on page %d, x %d y %d on page 1",
                   what, next.x, next.y, n + 1, next0.x, next0.y);
        }
        if (p.count < 1 || p.count > UI_HELP_ITEMS) {
            T_FAIL("%s: page %d has %d items", what, n + 1, p.count);
        }
        if (ui_tr(p.title)[0] == '\0') {
            T_FAIL("%s: page %d has no title", what, n + 1);
        }
        const int bottom = ui_help_text_bottom(&p, note && n == 0);
        if (bottom > ui_help_text_limit()) {
            T_FAIL("%s: page %d's text ends at y %d, past %d", what, n + 1,
                   bottom, ui_help_text_limit());
        }
        for (int i = 0; i < p.count; ++i) {
            const ui_help_item_t *it = &p.item[i];
            gfx_rect_t r = it->rect;
            r.y = (int16_t)(r.y + UI_BAND_H);
            if (it->label == NULL || it->label[0] == '\0'
                || ui_tr(it->text)[0] == '\0') {
                T_FAIL("%s: page %d item %d has no label or text", what,
                       n + 1, i + 1);
            }
            const int rows = ui_help_item_rows(&p, i);
            char dock_text[512];
            snprintf(dock_text, sizeof(dock_text), "%s  %s",
                     it->label != NULL ? it->label : "", ui_tr(it->text));
            check_tap(it, what);
            const char *split = split_name(dock_text);
            if (split != NULL) {
                T_FAIL("%s: page %d item %d (%s) breaks %s across rows",
                       what, n + 1, i + 1, it->label, split);
            }
            if (rows < 1 || rows > UI_HELP_ROWS) {
                T_FAIL("%s: page %d item %d (%s) takes %d rows", what, n + 1,
                       i + 1, it->label, rows);
            }
            if (!inside(r, live) && !inside(r, band)) {
                T_FAIL("%s: page %d item %d (%s) at x %d y %d w %d h %d is "
                       "not in the live half or the band", what, n + 1,
                       i + 1, it->label, r.x, r.y, r.w, r.h);
            }
            if (near(r, dock, 0)) {
                T_FAIL("%s: page %d item %d under the dock", what, n + 1,
                       i + 1);
            }
            if (near(r, next, 0) || near(r, prev, 0)) {
                T_FAIL("%s: page %d item %d (%s) under PREV or NEXT", what,
                       n + 1, i + 1, it->label);
            }
            const gfx_rect_t b = ui_help_badge_rect(&p, i);
            if (!inside(b, live)) {
                T_FAIL("%s: page %d badge %d not in the live half", what,
                       n + 1, i + 1);
            }
            for (int k = 0; k < i; ++k) {
                if (near(b, ui_help_badge_rect(&p, k), 2)) {
                    T_FAIL("%s: page %d badges %d and %d closer than 2px",
                           what, n + 1, k + 1, i + 1);
                }
            }
        }
        if (armed && !p.armed_ok) {
            T_FAIL("%s: page %d offered while ARMED", what, n + 1);
        }
        /* On every page, SAFE as well, the dock covers no control that
         * stops an output: OUTPUT OFF stops one while SAFE.  An OFF the
         * page names as known off is the one it may. */
        for (int y = dock.y; y < dock.y + dock.h && sc->safe_at; y += 8) {
            for (int x = dock.x; x < dock.x + dock.w; x += 8) {
                if (sc->safe_at(x, y - UI_BAND_H)
                    && !gfx_rect_contains(p.off_known, x, y - UI_BAND_H)) {
                    T_FAIL("%s: page %d's dock covers a safe control at "
                           "x %d y %d", what, n + 1, x, y);
                    y = dock.y + dock.h;
                    break;
                }
            }
        }
        if (!p.armed_ok) {
            continue;
        }
        /* On a page for ARMED, the dock covers no rect the screen must
         * keep in view. */
        if (p.must_show.w > 0) {
            gfx_rect_t m = p.must_show;
            m.y = (int16_t)(m.y + UI_BAND_H);
            if (near(m, dock, 0)) {
                T_FAIL("%s: page %d's dock covers its must_show", what,
                       n + 1);
            }
        }
    }
}


/** @brief A pose: the screen in the state its pages are checked in. */
typedef void (*help_pose_fn)(void);

/**
 * @brief check_pages() over each language and theme, SAFE and ARMED, with
 *        the link up and every capability and with it down; @p pose puts
 *        the screen in its state first, each time.
 * @param sc   The screen.
 * @param pose The pose.
 * @param name The state's name for a failure.
 * @return The pages the state offers while SAFE, in the last language.
 */
static int __attribute__((unused))
check_every_state(const ui_screen_t *sc, help_pose_fn pose,
                  const char *name)
{
    int pages = 0;
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        for (int th = 0; th < (int)UI_THEME_COUNT; ++th) {
            for (int armed = 0; armed < 2; ++armed) {
                for (int up = 0; up < 2; ++up) {
                    pose();
                    ui_theme_set((ui_theme_id_t)th);
                    ui_text_set_language((ui_lang_t)lang);
                    ui_bench_status_t st;
                    memset(&st, 0, sizeof(st));
                    st.link_up = up != 0;
                    st.mode = ui_band_mode(up != 0);
                    st.armed = armed != 0;
                    st.armed_roles = armed ? UI_ARMED_MOTOR : 0u;
                    st.faults = up ? 0x7Fu : 0u;
                    st.run_seconds = 10u * 3600u;
                    st.capabilities = up ? 0xFFFFu : 0u;
                    ui_router_set_status(&st);
                    char what[96];
                    snprintf(what, sizeof(what),
                             "%s lang %d theme %d armed %d up %d", name,
                             lang, th, armed, up);
                    check_pages(sc, what);
                    if (!armed) {
                        pages = ui_help_count(sc, false);
                    }
                }
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
    ui_theme_set(UI_THEME_DARK);
    return pages;
}
