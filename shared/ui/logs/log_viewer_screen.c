/**
 * @file
 * @brief The log viewer: browse the card, review the import, plot the file.
 *
 * The first screen of the LOGS tile's strip (logs_strip.h), which the file
 * browser draws.  Three views: a file browser, an import view that shows
 * what the CSV (comma-separated values) reader made of the file, and the
 * plot.  The reader detects the delimiter, the decimal convention and the
 * time column (see shared/logfile); the import view shows the detection and
 * its evidence before anything is plotted, and offers overrides.
 *
 * lv_compute_spans() turns the chosen columns into scaled traces when the
 * data changes, so the plot render walks prepared spans rather than
 * reparsing on every frame.
 *
 * This file holds the state, the card's listing and paging and the
 * screen's interface; log_viewer_load.c opens a file, log_viewer_draw.c
 * draws the four views, log_viewer_events.c takes their touch events, and
 * log_viewer_int.h is what the four share.
 *
 * DELETE in the browse view asks before it acts: a second panel names the
 * file and its size, and only its own DELETE, pressed and released on that
 * button, calls the I/O's remove().
 *
 * The browse view lists one folder at a time, chosen by three tabs in its
 * header row: ROOT, USER and BENCH, in that order (log_viewer_tab_t holds
 * the ids; the tabs' order on screen is lv_tab_at).
 *
 * A report, ATESTnnn.TXT or LIMITnnn.TXT, opens in the text viewer FILES
 * hosts (files_screen_open_text()), and the home tag returns from there.
 *
 * SPDX-License-Identifier: MIT
 */

#include "log_viewer_screen.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "card_tree.h"
#include "fm_rules.h"
#include "log_name.h"
#include "plane_file.h"
#include "settings.h"
#include "ui_screen.h"
#include "ui_tabs.h"
#include "ui_text.h"
#include "ui_widgets.h"

#include "log_compare_int.h"

const ui_color_id_t lv_series_color[LOG_MAX_SERIES] = {
    UI_C_VOLT, UI_C_CURR, UI_C_POWER, UI_C_RPM,
};

/* The screen's state; log_viewer_int.h names it s. */
lv_state_t lv_s;

/* Column spans, in screen y, one pair per pixel column per series.  Computed
 * when the data changes: recomputing them per redraw would make the cursor
 * lag, and recomputing them per band would make it crawl. */
lv_plot_t lv_plot;

log_viewer_view_t log_viewer_view(void)
{
    return (log_viewer_view_t)s.view;
}

log_preset_id_t log_viewer_preset(void)
{
    return s.preset;
}

const char *log_viewer_open_name(void)
{
    return s.name;
}

const log_analysis_t *log_viewer_analysis(void)
{
    return s.have_analysis ? &s.an : NULL;
}

const log_data_t *log_viewer_data(void)
{
    return s.have_data ? &s.data : NULL;
}

void log_viewer_window(int *first, int *count)
{
    const bool on = s.have_data && s.data.count > 0;
    if (first != NULL) {
        *first = on ? s.win0 : 0;
    }
    if (count != NULL) {
        *count = on ? s.win_n : 0;
    }
}

unsigned log_viewer_span_runs(void)
{
    return s.span_runs;
}

gfx_color_t log_viewer_series_color(int k)
{
    if (k < 0 || k >= LOG_MAX_SERIES) {
        return 0;
    }
    return ui_theme_color(lv_series_color[k]);
}

void log_viewer_range_text(char *out, size_t n, double lo, double hi,
                           const char *unit)
{
    if (!out || n == 0) {
        return;
    }
    /* Decided on the floats ui_fmt() prints: from 999.95 one decimal rounds
     * up to 1000.0, which is as wide as 1000 plus 2 glyphs. */
    const float lo_f = (float)lo;
    const float hi_f = (float)hi;
    const bool has_unit = unit && unit[0];
    /* One decimal below 1000, then the width decides: a text wider than
     * the box drops the decimal. */
    int decimals = (fabsf(lo_f) >= 999.95f || fabsf(hi_f) >= 999.95f) ? 0 : 1;
    for (;;) {
        char a[16];
        char b[16];
        ui_fmt(a, sizeof(a), lo_f, decimals);
        ui_fmt(b, sizeof(b), hi_f, decimals);
        snprintf(out, n, "%s..%s%s", a, b, has_unit ? unit : "");
        if (gfx_text_cells(out) <= (int)LOG_RANGE_CELLS || decimals == 0) {
            return;
        }
        decimals = 0;
    }
}

int log_viewer_cursor(void)
{
    return s.have_data ? s.cursor : -1;
}

const char *log_viewer_message(void)
{
    static char line[LV_MSG_MAX];
    return lv_message(line, sizeof(line));
}

void log_viewer_invalidate(void)
{
    ui_cache_forget(&s.drawn);
}

void log_viewer_set_io(const log_viewer_io_t *io)
{
    if (io != NULL) {
        s.io = *io;
    } else {
        memset(&s.io, 0, sizeof(s.io));
    }
    s.listed = 0;
    log_viewer_invalidate();
}

const char *log_viewer_tab_dir(log_viewer_tab_t tab)
{
    static char dirs[2][CARD_DIR_MAX];
    switch (tab) {
    case LOG_TAB_USER:
        return card_folder_use(settings_text(SET_TEXT_LOG_USER_DIR),
                               CARD_USER_LOGS, dirs[0], sizeof(dirs[0]));
    case LOG_TAB_BENCH:
        return card_folder_use(settings_text(SET_TEXT_LOG_AUTO_DIR),
                               CARD_AUTO_LOGS, dirs[1], sizeof(dirs[1]));
    case LOG_TAB_PLANES:
        return s.plane[0] != '\0' ? s.plane : CARD_PLANES;
    case LOG_TAB_ROOT:
    default:
        return CARD_ROOT;
    }
}

log_viewer_tab_t log_viewer_tab(void)
{
    return s.tab;
}

const char *lv_dir(log_viewer_tab_t tab)
{
    return (s.pin != NULL && tab == s.tab) ? s.pin : log_viewer_tab_dir(tab);
}

/* Point the I/O at @p tab's folder, for the call that follows. */
void lv_point(log_viewer_tab_t tab)
{
    if (s.io.folder != NULL) {
        s.io.folder(lv_dir(tab), s.io.ctx);
    }
}

void lv_point_open(void)
{
    if (s.open_dir[0] == '\0') {
        lv_point(s.open_tab);
    } else if (s.io.folder != NULL) {
        s.io.folder(s.open_dir, s.io.ctx);
    }
}

/* The card's name as the I/O reports it now, or "". */
const char *lv_volume_now(void)
{
    const char *vol = (s.io.volume != NULL) ? s.io.volume(s.io.ctx) : NULL;
    return (vol != NULL) ? vol : "";
}

/* The I/O's mount number now, 0 without one. */
unsigned lv_mounts_now(void)
{
    return (s.io.mounts != NULL) ? s.io.mounts(s.io.ctx) : 0u;
}

/**
 * @brief Whether the volume is another than the one the page was read from.
 * @return true when the volume is another than the one the page was read from
 */
static bool volume_changed(void)
{
    return strcmp(s.volume, lv_volume_now()) != 0 || s.mounts != lv_mounts_now();
}

static void select_name(const char *name);

/*
 * The entry on the page that log_name_rank() puts first (@p sign 1) or last
 * (-1), or "" with an empty page: the edges PREV, NEXT and RESCAN name.
 */
const char *lv_page_edge(int sign)
{
    int best = -1;
    for (int i = 0; i < s.n_files; ++i) {
        if (best < 0
            || sign * log_name_rank(s.files[i].name, s.files[best].name) < 0) {
            best = i;
        }
    }
    return (best >= 0) ? s.files[best].name : "";
}

/**
 * @brief One walk of the directory for the page @p dir and @p key name, of at most
 * @p cap entries.
 * @param dir which side of @p key the page is on
 * @param key the name at the page's edge; "" or NULL for the top
 * @param cap the most entries
 * @return the entries the folder holds, under 0 for no volume
 */
static int list_once(log_page_dir_t dir, const char *key, int cap)
{
    log_viewer_page_t q;
    memset(&q, 0, sizeof(q));
    q.dir = dir;
    snprintf(q.key, sizeof(q.key), "%s", (key != NULL) ? key : "");
    lv_point(s.tab);
    const int n = s.io.list(s.files, cap, &q, s.io.ctx);
    if (n < 0) {
        return n;
    }
    /*
     * The count is what the volume holds, which can be more than was
     * written: a card takes up to 999 runs and this screen holds a page of
     * LOG_VIEWER_MAX_FILES of them.  Rows are clamped to what is in the
     * array -- every list index below runs off the end otherwise -- and the
     * place to what the count leaves room for, so the tab never names a row
     * past the card's last.
     */
    int held = q.held;
    if (held > n) {
        held = n;
    }
    if (held > cap) {
        held = cap;
    }
    if (held < 0) {
        held = 0;
    }
    int ahead = q.ahead;
    if (ahead > n - held) {
        ahead = n - held;
    }
    if (ahead < 0) {
        ahead = 0;
    }
    s.n_card = n;
    s.n_files = held;
    s.first = ahead;
    return n;
}

/**
 * @brief Read the page @p dir and @p key name, and select its newest run.
 *
 * Pages are cut from the top, LOG_VIEWER_MAX_FILES at a time.  A page
 * before the key that starts less than a page from the top is the first
 * page, read again from the top: a run recorded since the key was read
 * stands ahead of it, and so does nothing when everything ahead of the key
 * has gone.  A page that comes back empty from a card that is not, is a
 * page past the end: the card has fewer entries than when the key was
 * read, after a DELETE or behind the screen's back.  The last page is read
 * instead, as the pages from the first one cut it: what is left of the
 * count after whole pages.  The newest is the highest number on the page,
 * a report included.
 *
 * @param dir  Which side of @p key the page is on.
 * @param key  The name at the page's edge; "" or NULL for the top.
 */
void lv_read_page(log_page_dir_t dir, const char *key)
{
    /* A re-read can be of another card, and a name on it is another file. */
    s.doomed[0] = '\0';
    s.n_files = 0;
    s.n_card = 0;
    s.first = 0;
    s.sel = -1;
    s.scroll = 0;
    s.bar_drag = false;
    /* Copied: @p key may point into the array the listing overwrites. */
    char k[LOG_VIEWER_NAME_MAX];
    snprintf(k, sizeof(k), "%s", (key != NULL) ? key : "");
    snprintf(s.volume, sizeof(s.volume), "%s", lv_volume_now());
    s.mounts = lv_mounts_now();
    if (s.io.list == NULL) {
        s.listed = -1;
        s.card = CARD_STATE_NONE;
        log_viewer_invalidate();
        return;
    }
    int n = list_once(dir, k, LOG_VIEWER_MAX_FILES);
    /* The list looks at the slot, and it or another task can mount
     * another card: what was read may be the old one's, so the new one's
     * top is read again. */
    if (volume_changed()) {
        snprintf(s.volume, sizeof(s.volume), "%s", lv_volume_now());
        s.mounts = lv_mounts_now();
        if (n >= 0) {
            dir = LOG_PAGE_FROM;
            n = list_once(LOG_PAGE_FROM, "", LOG_VIEWER_MAX_FILES);
        }
    }
    if (n > 0 && dir == LOG_PAGE_BEFORE && s.first < LOG_VIEWER_MAX_FILES
        && (s.first > 0 || s.n_files < LOG_VIEWER_MAX_FILES)
        && s.n_files < n) {
        n = list_once(LOG_PAGE_FROM, "", LOG_VIEWER_MAX_FILES);
    } else if (n > 0 && s.n_files == 0) {
        n = list_once(LOG_PAGE_BEFORE, "",
                      n - (n - 1) / LOG_VIEWER_MAX_FILES * LOG_VIEWER_MAX_FILES);
    }
    if (n < 0) {
        s.n_files = 0;
        s.n_card = 0;
        s.first = 0;
        s.listed = -1;
        /* After the list: it is what tries the mount again. */
        s.card = (s.io.card != NULL) ? s.io.card(s.io.ctx) : CARD_STATE_NONE;
        log_viewer_invalidate();
        return;
    }
    s.listed = 1;
    /*
     * The run just recorded is the one an operator re-reads the card for, so
     * the list opens on it: the highest run number on the page, a limit
     * run's report included.  Runs rank ahead of everything the panel lists,
     * so it is the top row and the scroll stays at 0.  A page with no
     * numbered run keeps no selection.
     */
    int best = -1;
    for (int i = 0; i < s.n_files; ++i) {
        if (!s.files[i].is_dir &&
            log_name_number(s.files[i].name) >= 0 &&
            (best < 0 || log_name_rank(s.files[i].name,
                                       s.files[best].name) < 0)) {
            best = i;
        }
    }
    /* A plane's latest batch, as the newest run elsewhere. */
    const bool plane = s.tab == LOG_TAB_PLANES && s.plane[0] != '\0';
    s.sel = (best < 0 && plane && s.n_files > 0) ? 0 : best;
    log_viewer_invalidate();
}

void log_viewer_refresh(void)
{
    lv_read_page(LOG_PAGE_FROM, "");
}

/*
 * Read the page on screen again.  The first page is read from the top, so a
 * run recorded since shows; any other from its first entry, and an entry
 * deleted since still names its place.  Another card's name in the header
 * is another card, read from its first page.
 */
void lv_rescan(void)
{
    if (s.first == 0 || s.listed != 1 || volume_changed()) {
        lv_read_page(LOG_PAGE_FROM, "");
    } else {
        lv_read_page(LOG_PAGE_FROM, lv_page_edge(1));
    }
}

/* Whether the card holds more than the page shows, either side of it. */
bool lv_paged(void)
{
    return s.listed == 1 && s.n_files > 0
           && (s.first > 0 || s.first + s.n_files < s.n_card);
}

bool lv_can_prev(void)
{
    return lv_paged() && s.first > 0;
}

bool lv_can_next(void)
{
    return lv_paged() && s.first + s.n_files < s.n_card;
}

bool lv_plane_up(void)
{
    if (s.tab != LOG_TAB_PLANES || s.plane[0] == '\0') {
        return false;
    }
    char name[LOG_VIEWER_NAME_MAX];
    snprintf(name, sizeof(name), "%.*s", (int)sizeof(name) - 1,
             s.plane + sizeof(CARD_PLANES));
    s.plane[0] = '\0';
    lv_quiet();
    log_viewer_refresh();
    select_name(name);
    return true;
}

void log_viewer_browse_title(char *out, size_t n)
{
    if (out == NULL || n == 0) {
        return;
    }
    /* Every list with a file in it names its part of the folder, on one
     * page as on several; an empty one, or one not read, the word alone. */
    if (s.listed == 1 && s.n_files > 0) {
        snprintf(out, n, TR(LOG_N_OF_FILES), s.first + 1,
                 s.first + s.n_files, s.n_card);
    } else {
        snprintf(out, n, "%s", TR(LOG_FILES));
    }
}

void lv_drop_data(void)
{
    if (s.have_data) {
        log_data_free(&s.data);
        s.have_data = false;
    }
    s.cursor = -1;
    lv_cursors_reset();
    s.win0 = 0;
    s.win_n = 0;
    s.pinch = false;
    s.panning = false;
    lg_drop();
}

/* The write gate of FILES (fm_gate()), asked for DELETE: shut while the
 * bench is ARMED and while the logger has a file open. */
bool lv_delete_shut(ui_text_id_t *why)
{
    const ui_bench_status_t *st = ui_router_status();
    ui_text_id_t id = TX_FM_GATE_ARMED;
    bool shut = (st != NULL && st->armed);
    if (!shut && s.io.logging != NULL && s.io.logging(s.io.ctx)) {
        id = TX_FM_GATE_LOGGING;
        shut = true;
    }
    if (shut && why != NULL) {
        *why = id;
    }
    return shut;
}

/* A file the list has selected, and an I/O that can delete at all. */
bool lv_delete_target(void)
{
    return s.io.remove != NULL && s.sel >= 0 && s.sel < s.n_files
           && !s.files[s.sel].is_dir
           /* A plane goes on PLANE's own page, never without its batches. */
           && !(s.tab == LOG_TAB_PLANES
                && log_name_case_cmp(s.files[s.sel].name, PLANE_FILE_NAME)
                       == 0);
}

/* DELETE is offered for that file while the write gate is open. */
bool lv_can_delete(void)
{
    return lv_delete_target() && !lv_delete_shut(NULL);
}

/**
 * @brief ui_screen_t's tick: DELETE is drawn again when the write gate
 *        opens or shuts; a held key of the plot repeats.
 * @param dt_s  the frame's time, s
 */
static void tick(float dt_s)
{
    lv_keys_tick(dt_s);
    const bool shut = lv_delete_shut(NULL);
    if (shut != s.gate_shut) {
        s.gate_shut = shut;
        log_viewer_invalidate();
    }
}

void lv_bar_thumb_of(int total, int visible, int scroll, int *y, int *h)
{
    const gfx_rect_t t = BR_BAR;
    if (total <= visible) {
        *y = t.y;
        *h = t.h;
        return;
    }
    int th = t.h * visible / total;
    if (th < BR_BAR_MIN) {
        th = BR_BAR_MIN;
    }
    const int max = total - visible;
    *y = t.y + (t.h - th) * scroll / max;
    *h = th;
}

/**
 * @brief The browse list's thumb (lv_bar_thumb_of()).
 *
 * @param y  Takes the thumb's top.
 * @param h  Takes its height.
 */
void lv_bar_thumb(int *y, int *h)
{
    lv_bar_thumb_of(s.n_files, BR_ROWS, s.scroll, y, h);
}

int lv_bar_scroll_of(int total, int visible, int top)
{
    int ty;
    int th;
    lv_bar_thumb_of(total, visible, 0, &ty, &th);
    const int travel = BR_BAR.h - th;
    const int max = total - visible;
    if (travel <= 0 || max <= 0) {
        return 0;
    }
    int off = top - BR_BAR.y;
    if (off < 0) {
        off = 0;
    }
    if (off > travel) {
        off = travel;
    }
    return (off * max + travel / 2) / travel;
}

/**
 * @brief The browse list's scroll for a thumb at @p top (lv_bar_scroll_of()).
 *
 * @param top  The thumb's top the finger asks for.
 * @return The first row on screen.
 */
int lv_bar_scroll_at(int top)
{
    return lv_bar_scroll_of(s.n_files, BR_ROWS, top);
}

/* The tabs as the header row shows them, left to right: the id of each. */
const log_viewer_tab_t lv_tab_at[LOG_TAB_COUNT] = {
    LOG_TAB_ROOT, LOG_TAB_USER, LOG_TAB_BENCH, LOG_TAB_PLANES,
};

/** @brief The tabs' labels, in that order. */
static const ui_text_id_t k_tab_text[LOG_TAB_COUNT] = {
    TX_LOG_TAB_ROOT, TX_LOG_TAB_USER, TX_LOG_TAB_BENCH, TX_LOG_TAB_PLANES,
};

/**
 * @brief The position in the header row of the tab with id @p tab.
 * @param tab the tab's id
 * @return the position from the left, from 0; 0 for an id the row does not
 *         have
 */
static int tab_pos(log_viewer_tab_t tab)
{
    for (int i = 0; i < (int)LOG_TAB_COUNT; ++i) {
        if (lv_tab_at[i] == tab) {
            return i;
        }
    }
    return 0;
}

/* ---------------------------------------------------------------- screen -- */

/**
 * @brief The panel could not hand over every touch event, so this screen's record
 *        of the glass is stale.  Every view here acts on the release -- a button
 *        refreshes the card, opens a file or changes an import setting, a row
 *        selects or opens -- so a press left standing would let a later contact's
 *        release do any of those without a press of its own.
 *
 * The DELETE question's press goes with them, and that one matters most: the
 * contact it is bound to may be among the events lost, and the controller
 * reuses track ids, so a later finger lifting off DELETE could carry it.  The
 * question itself stays open; it needs a fresh press to answer it.
 */
static void cancel(void)
{
    s.pressing  = false;
    s.press_btn = -1;
    s.press_row = -1;
    s.dragged   = false;
    s.tap_have  = false;
    s.q_down    = false;
    s.pinch     = false;
    s.panning   = false;
    s.bar_drag  = false;
    s.more_hold = false;
    ui_tabs_cancel(&s.tabs);
    lg_cancel();
    lc_cancel();
    logs_strip_cancel();
    log_viewer_invalidate();
}

void log_viewer_set_tab(log_viewer_tab_t tab)
{
    if ((unsigned)tab >= (unsigned)LOG_TAB_COUNT) {
        return;
    }
    s.tab = tab;
    s.plane[0] = '\0';
    s.tabs.selected = tab_pos(tab);
    lv_quiet();
    lv_read_page(LOG_PAGE_FROM, "");
}

void log_viewer_plane_moved(void)
{
    if (s.tab != LOG_TAB_PLANES) {
        return;
    }
    /* No row of a folder that is gone; the way in reads the card anew. */
    s.plane[0] = '\0';
    s.n_files = 0;
    s.n_card = 0;
    s.first = 0;
    s.sel = -1;
    s.scroll = 0;
    log_viewer_invalidate();
}

log_viewer_show_t log_viewer_show(log_viewer_tab_t tab, const char *name,
                                  unsigned mount)
{
    if ((unsigned)tab >= (unsigned)LOG_TAB_COUNT || name == NULL
        || name[0] == '\0') {
        return LOG_SHOW_NOT_LISTED;
    }
    s.tab = tab;
    s.tabs.selected = tab_pos(tab);
    lv_quiet();
    /* The list, not a view left open before: an OPEN that refuses the
     * file leaves the list with the reason, never another file's data. */
    s.view = VIEW_BROWSE;
    /* The page that starts at the name: the file is its first row when
     * the list holds it. */
    lv_read_page(LOG_PAGE_FROM, name);
    if (s.mounts != mount) {
        /* The same name on the card put in since FILES listed it is
         * another file: it is not opened. */
        return LOG_SHOW_OTHER_CARD;
    }
    for (int i = 0; i < s.n_files; ++i) {
        if (strcmp(s.files[i].name, name) == 0) {
            s.sel = i;
            s.scroll = (i < BR_ROWS) ? 0 : i - BR_ROWS + 1;
            lv_open_selected();
            return LOG_SHOW_OPEN;
        }
    }
    return LOG_SHOW_NOT_LISTED;
}

log_viewer_show_t log_viewer_show_in(log_viewer_tab_t tab, const char *dir,
                                     const char *name, unsigned mount)
{
    if (dir == NULL || dir[0] == '\0') {
        return LOG_SHOW_NOT_LISTED;
    }
    if (strlen(dir) >= CARD_RUN_DIR_MAX) {
        return LOG_SHOW_DIR_LONG;
    }
    s.pin = dir;
    const log_viewer_show_t r = log_viewer_show(tab, name, mount);
    s.pin = NULL;
    return r;
}

unsigned log_viewer_mount_now(void)
{
    return lv_mounts_now();
}

void log_viewer_back_leaves(void)
{
    s.back_leaves = s.view == VIEW_PLOT;
}

bool log_viewer_tab_of(const char *dir, log_viewer_tab_t *tab)
{
    static const log_viewer_tab_t tabs[] = { LOG_TAB_USER, LOG_TAB_BENCH,
                                             LOG_TAB_ROOT };
    if (dir == NULL || tab == NULL) {
        return false;
    }
    for (size_t k = 0; k < sizeof(tabs) / sizeof(tabs[0]); ++k) {
        if (fm_same_path(dir, log_viewer_tab_dir(tabs[k]))) {
            *tab = tabs[k];
            return true;
        }
    }
    return false;
}

/**
 * @brief The screen as a start leaves it: the BENCH tab, nothing open,
 *        nothing selected.
 *
 * The I/O stays; the data and the analysis are freed.
 */
static void reset(void)
{
    log_viewer_io_t io = s.io;
    lv_drop_data();
    lc_clear();
    memset(&s, 0, sizeof(s));
    s.io = io;
    ui_tabs_init_text(&s.tabs, k_tab_text, LOG_TAB_COUNT, BR_TABS);
    ui_tabs_reach(&s.tabs, BR_TABS_HIT.y, BR_TABS_HIT.h);
    s.tab = LOG_TAB_BENCH;
    s.tabs.selected = tab_pos(LOG_TAB_BENCH);
    s.open_tab = LOG_TAB_BENCH;
    s.sel = -1;
    s.cursor = -1;
    lv_cursors_reset();
    s.press_btn = -1;
    s.delim_index = -1;
    s.conv = LOG_CONV_AUTO;
}

/**
 * @brief Choose @p name on the page read, scrolled into sight.
 * @param name  the file's name
 * @return false when the page does not hold it
 */
static bool choose(const char *name)
{
    for (int i = 0; i < s.n_files; ++i) {
        if (strcmp(s.files[i].name, name) == 0) {
            s.sel = i;
            s.scroll = (i < BR_ROWS) ? 0 : i - BR_ROWS + 1;
            return true;
        }
    }
    return false;
}

/**
 * @brief Choose @p name on the list's first page, else on the page that
 *        starts at it.  A name the list no longer holds leaves the first
 *        page with its own choice.
 * @param name  the file's name
 */
static void select_name(const char *name)
{
    char key[LOG_VIEWER_NAME_MAX];
    snprintf(key, sizeof(key), "%s", name);
    if (key[0] == '\0' || choose(key)) {
        return;
    }
    lv_read_page(LOG_PAGE_FROM, key);
    if (!choose(key)) {
        log_viewer_refresh();
    }
}

/**
 * @brief On the way in: no question and no press left from the last visit,
 *        the tab of a file written since, and the list read again.
 */
static void enter(void)
{
    /* A question left open by leaving the screen is not asked again on the
     * way back in: the operator has moved on from it. */
    s.doomed[0] = '\0';
    /* A press held when the screen was left has no release coming. */
    s.tap_have  = false;
    s.pressing  = false;
    s.press_btn = -1;
    s.q_down    = false;
    s.bar_drag  = false;
    s.more_open = false;
    s.more_hold = false;
    /* A way in is no GRAPH key's until the key says so, after it. */
    s.back_leaves = false;
    ui_tabs_cancel(&s.tabs);
    lg_cancel();
    lc_cancel();
    logs_strip_cancel();
    /*
     * The tab of the file the logger created last, when it has created one
     * since the screen last looked: the run just recorded is what the
     * operator comes here for.  Otherwise the tab stays as it was left,
     * BENCH after a start.
     */
    bool written = false;
    if (s.io.written != NULL) {
        log_viewer_tab_t tab = s.tab;
        const unsigned n = s.io.written(&tab, s.io.ctx);
        if (n != s.written_seen) {
            s.written_seen = n;
            written = true;
            if ((unsigned)tab < (unsigned)LOG_TAB_COUNT) {
                s.tab = tab;
                s.tabs.selected = tab_pos(tab);
            }
        }
    }
    /*
     * The card is read on every way in, not only the first after a start:
     * a run recorded while the screen was closed is the one the operator
     * comes here for, and a list kept from the last visit does not hold it.
     * The first page, as the empty card says to expect, with the newest run
     * at its top and chosen.  A view of a file stays where it was left; the
     * list behind it is the new one.  One walk of the card per way in, the
     * cost of one page.  Back from the text viewer with no file created
     * since, the report it showed is chosen again, on the page that holds
     * it.
     */
    const bool from_viewer = s.to_viewer && !written && s.tab == s.open_tab;
    s.to_viewer = false;
    log_viewer_refresh();
    if (from_viewer) {
        select_name(s.name);
    }
    log_viewer_invalidate();
}

/**
 * @brief The home tag: one level up, as each view's BACK.
 *
 * The plot to where it came from: the import view after the import's
 * PLOT, the file list after OPEN on a file a preset matched, and out of the
 * screen to the result card whose GRAPH opened it.  The import
 * to the file list.  Over MORE's list it closes the list, over the
 * comparison's choice list that list, over its panel the panel, and over
 * the DELETE question it is CANCEL: the file stays.  On the file list it
 * leaves the screen.  A press held, a drag, a pan and a pinch end with the
 * view they were made on.
 *
 * @return True when it climbed inside the screen, false to leave it.
 */
static bool back(void)
{
    cancel();
    if (s.doomed[0] != '\0') {
        s.doomed[0] = '\0';
        return true;
    }
    if (s.view == VIEW_PLOT && s.more_open) {
        s.more_open = false;
        return true;
    }
    if (s.view == VIEW_PLOT && lc_back()) {
        /* The comparison's choice list, else its panel. */
        return true;
    }
    if (s.view == VIEW_PLOT && s.back_leaves) {
        /* Opened by a result card's GRAPH: back to the card, and LOGS
         * entered later shows its list. */
        s.back_leaves = false;
        s.view = VIEW_BROWSE;
        return false;
    }
    if (s.view == VIEW_PLOT) {
        s.view = s.plot_from_import ? VIEW_IMPORT : VIEW_BROWSE;
        return true;
    }
    if (s.view == VIEW_IMPORT) {
        s.view = VIEW_BROWSE;
        return true;
    }
    return lv_plane_up();
}

/**
 * @brief ui_screen_t's covered: the delete question.
 * @return true while one is up
 */
static bool covered(void) { return s.doomed[0] != '\0'; }

/** @brief The screen's table. */
static const ui_screen_t s_screen = {
    .covered = covered,
    .title = "LOGS",
    .reset = reset,
    .enter = enter,
    .leave = NULL,
    .tick = tick,
    .event = lv_event,
    .cancel = cancel,
    .render = lv_render,
    .back = back,
    .help_count = lv_help_count,
    .help_page = lv_help_page,
    .invalidate = log_viewer_invalidate,
    .la_ok = true,
};

const ui_screen_t *log_viewer_screen(void)
{
    return &s_screen;
}
