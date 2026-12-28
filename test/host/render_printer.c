/**
 * @file
 * @brief The label printer's views for tools/render_ui.py
 *        (render_printer.h).
 *
 * Each view but printer-none has the T50M Pro bound at A4:93:40:30:FA:71.
 *
 * - printer-none: SETUP > WIRELESS on PRINTER, nothing bound.
 * - printer-idle: the 40x30mm roll read, 293 labels left, the link ended.
 * - printer-search: SEARCH from Bound printer while a scan runs, 6s
 *   from its end, two printers found, the first bound, each with the
 *   printer file it matched.
 * - printer-nomatch: SEARCH after a scan that heard 3 devices and matched
 *   no printer file.
 * - printer-driver: the Driver list open: the built-in T50M Pro file in
 *   force, a Niimbot B1 card file, a refused card file, RESCAN FILES.
 * - printer-printing: a servo's label in SENDING, 3 of 5 frames sent.
 * - printer-done: the label printed, 292 labels left.
 * - printer-error: the label ended with COVER OPEN.
 *
 * SPDX-License-Identifier: MIT
 */
#include "render_printer.h"

#include <stdio.h>
#include <string.h>

#include "print_ctl.h"
#include "settings.h"
#include "settings_screen.h"
#include "ui_layout.h"
#include "ui_screen.h"
#include "wireless_pane.h"
#include "wireless_printer.h"
#include "../../shared/ui/label/print_ctl_test.h"
#include "../../shared/ui/setup/settings_screen_test.h"

/** @brief The bound printer. @{ */
#define ADDR "A4:93:40:30:FA:71 P"
#define NAME "T0205C2608247368"
/** @} */

/**
 * @brief One entry in force or refused, as the card read gives it.
 * @param x       The index.
 * @param file    Its file name.
 * @param name    Its name; "" refused.
 * @param version Its version.
 * @param builtin In the firmware.
 * @param code    Its refusal, 0 none.
 * @param line    The refusal's line.
 */
static void entry(prn_index_t *x, const char *file, const char *name,
                  unsigned version, bool builtin, uint8_t code, uint16_t line)
{
    prn_entry_t *e = &x->e[x->n++];
    memset(e, 0, sizeof(*e));
    snprintf(e->file, sizeof(e->file), "%s", file);
    snprintf(e->id, sizeof(e->id), "%.*s", (int)(strlen(file) - 4u), file);
    snprintf(e->name, sizeof(e->name), "%s", name);
    e->version = (uint16_t)version;
    e->builtin = builtin;
    e->code = code;
    e->line = line;
    if (!builtin) {
        ++x->card;
    }
}

/** @brief The index the views show: the built-in T50M Pro file, a
 *         Niimbot B1 card file, a card file refused at line 12. */
static void index_pose(void)
{
    static prn_index_t x;
    memset(&x, 0, sizeof(x));
    x.card_read = true;
    entry(&x, "supvan-t50m-pro.prn", "T50M PRO", 1u, true, 0u, 0u);
    entry(&x, "niimbot-b1.prn", "NIIMBOT B1", 2u, false, 0u, 0u);
    entry(&x, "phomemo-m110.prn", "", 0u, false, 7u, 12u);
    prn_index_show(&x);
    settings_set_text(SET_TEXT_PRN_DRV, "supvan-t50m-pro");
}

/**
 * @brief A tap of contact 1 at the middle of SETUP's row @p row, through
 *        the router.
 * @param row The row of the open list.
 */
static void tap_row(int row)
{
    const gfx_rect_t r = settings_screen_row_rect(row);
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 1, .x = (int16_t)(r.x + r.w / 3),
                                   .y = (int16_t)(r.y + r.h / 2 + UI_BAND_H),
                                   .strength = 40 } };
    ui_router_event(&e);
    e.type = TOUCH_EVENT_UP;
    ui_router_event(&e);
}

bool render_printer_view(const char *view)
{
    return strncmp(view, "printer-", 8) == 0;
}

void render_printer_pose(const char *view)
{
    if (!render_printer_view(view)) {
        return;
    }
    const bool none = strcmp(view, "printer-none") == 0;
    index_pose();
    settings_set_text(SET_TEXT_PRN_ADDR, none ? "" : ADDR);
    settings_set_text(SET_TEXT_PRN_NAME, none ? "" : NAME);
    print_view_t v;
    memset(&v, 0, sizeof(v));
    v.left = -1;
    if (!none) {
        v.bound = true;
        snprintf(v.addr, sizeof(v.addr), "%s", ADDR);
        snprintf(v.name, sizeof(v.name), "%s", NAME);
        snprintf(v.printer, sizeof(v.printer), "%s", NAME);
        v.kind = PRINT_REQ_QUERY;
        v.phase = PRINT_DONE;
        v.w_mm = 40u;
        v.h_mm = 30u;
        v.gap_mm = 3u;
        v.left = 293;
        v.jobs = 1u;
    }
    if (strcmp(view, "printer-search") == 0) {
        v.scanning = true;
        v.scan_left_s = 6u;
        v.found_n = 2u;
        snprintf(v.found[0].addr, sizeof(v.found[0].addr), "%s", ADDR);
        snprintf(v.found[0].name, sizeof(v.found[0].name), "%s", NAME);
        v.found[0].rssi = -55;
        snprintf(v.found[0].drv, sizeof(v.found[0].drv), "supvan-t50m-pro");
        snprintf(v.found[0].drv_name, sizeof(v.found[0].drv_name),
                 "T50M PRO");
        snprintf(v.found[1].addr, sizeof(v.found[1].addr),
                 "A4:93:40:12:0B:3C P");
        snprintf(v.found[1].name, sizeof(v.found[1].name),
                 "T0205C2611350912");
        v.found[1].rssi = -71;
        snprintf(v.found[1].drv, sizeof(v.found[1].drv), "supvan-t50m-pro");
        snprintf(v.found[1].drv_name, sizeof(v.found[1].drv_name),
                 "T50M PRO");
    } else if (strcmp(view, "printer-nomatch") == 0) {
        v.scan_done = true;
        v.heard = 3u;
    } else if (strcmp(view, "printer-printing") == 0
               || strcmp(view, "printer-done") == 0
               || strcmp(view, "printer-error") == 0) {
        v.kind = PRINT_REQ_LABEL;
        v.linked = true;
        v.jobs = 2u;
        snprintf(v.id, sizeof(v.id), "KST_X10-00005");
        v.phase = PRINT_SENDING;
        v.frame = 3u;
        v.frames = 5u;
        if (strcmp(view, "printer-done") == 0) {
            v.phase = PRINT_DONE;
            v.left = 292;
        } else if (strcmp(view, "printer-error") == 0) {
            v.phase = PRINT_FAILED;
            v.err = PRINT_ERR_COVER;
        }
    }
    v.rev = 1u;
    print_ctl_show(&v);
    settings_screen_open_on(SET_CAT_WIRELESS, WL_ENTRY_PRINTER);
    print_ctl_reset();
    print_ctl_show(&v);
    if (strcmp(view, "printer-search") == 0
        || strcmp(view, "printer-nomatch") == 0) {
        wireless_printer_bind_row.tap();
        print_ctl_reset();
        print_ctl_show(&v);
    } else if (strcmp(view, "printer-driver") == 0) {
        wl_row_t rows[WL_ENTRY_ROWS_MAX];
        const int n = wireless_pane_rows(WL_ENTRY_PRINTER, rows,
                                         WL_ENTRY_ROWS_MAX);
        for (int i = 0; i < n; ++i) {
            if (rows[i].custom == &wireless_printer_drv_row) {
                tap_row(i);
            }
        }
        print_ctl_reset();
        print_ctl_show(&v);
    }
}
