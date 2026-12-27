/**
 * @file
 * @brief The settings list's SAVE (ui_setlist.h): when it is offered, what a
 *        press asks for, and whether the button drawn is out of date.
 *
 * SPDX-License-Identifier: MIT
 */

/* ui_text.h first: ui_theme.h defines UI_TEXT as a colour, the table's
 * entry macro of the same name. */
#include "ui_text.h"
#include "ui_setlist.h"

#include "link_pages_status.h"
#include "settings.h"
#include "ui_screen.h"

#include "ui_setlist_int.h"

/** @brief SAVE pressed while the IOmcu's save had failed. */
static bool s_store_again;

bool sl_edits_unsaved(void)
{
    return settings_dirty() && !settings_save_asked();
}

bool sl_store_failed(void)
{
    const ui_bench_status_t *st = ui_router_status();
    return st->link_up
           && (st->faults & (uint16_t)LINK_FAULT_STORE_OFF) != 0u;
}

bool ui_setlist_save_offered(void)
{
    return sl_edits_unsaved() || (sl_store_failed() && !settings_save_asked());
}

void sl_ask_save(void)
{
    s_store_again = s_store_again || sl_store_failed();
    settings_request_save();
}

bool ui_setlist_take_store_again(void)
{
    const bool was = s_store_again;
    s_store_again = false;
    return was;
}

bool ui_setlist_save_moved(const ui_setlist_t *sl)
{
    return sl->drawn_dirty != settings_dirty()
           || sl->drawn_asked != settings_save_asked()
           || sl->drawn_failed != settings_save_failed()
           || sl->drawn_store != sl_store_failed();
}
