/**
 * @file
 * @brief The PLANE screen's state, its levels and the router's table.  See
 *        plane_screen.h and plane_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_screen.h"
#include "plane_screen_test.h"

#include <stdio.h>
#include <string.h>

#include "gfx_key.h"
#include "log_viewer_screen.h"
#include "mstime.h"
#include "plane_batch_int.h"
#include "plane_sum_int.h"
#include "plane_int.h"
#include "port_name.h"
#include "port_order.h"
#include "port_view.h"
#include "scanner_pane.h"
#include "servo_active.h"
#include "settings.h"
#include "ui_cats.h"

plane_view_t pl_v;

/** @brief Short name for the state in this file. */
#define v pl_v

const char *plane_screen_name(void) { return TR(PLANE_NAME); }

void plane_screen_invalidate(void) { ++v.rev; }

plane_page_t plane_screen_page(void) { return (plane_page_t)v.page; }

plane_pop_t plane_screen_pop(void) { return (plane_pop_t)v.pop; }

plane_key_t plane_screen_chosen(void) { return v.chosen; }

bool plane_screen_scanning(void) { return v.scan; }

unsigned pl_bench_ports(void)
{
    const port_view_t *p = port_view_get();
    return (p != NULL && p->count < PLANE_BENCH_PORTS) ? p->count
                                                       : PLANE_BENCH_PORTS;
}

unsigned pl_ports(void)
{
    const plane_t *p = plane_ctl_plane();
    return (p->target == (uint8_t)PLANE_ON_NODE) ? plane_ports(p)
                                                 : pl_bench_ports();
}

unsigned pl_port_at(unsigned row, unsigned count)
{
    return (plane_ctl_plane()->target == (uint8_t)PLANE_ON_NODE)
               ? row + 1u : port_order_port(row, count);
}

bool pl_node_bound(void)
{
    return settings_get_bool(SET_SNODE_EN)
           && settings_text(SET_TEXT_SNODE_ADDR)[0] != '\0';
}

bool pl_other_node(void)
{
    const plane_t *p = plane_ctl_plane();
    return p->target == (uint8_t)PLANE_ON_NODE
           && (!pl_node_bound()
               || strcmp(p->node_addr, settings_text(SET_TEXT_SNODE_ADDR))
                      != 0);
}

/* ------------------------------------------------------------ the levels */

/** @brief The press and the hold go. */
static void drop_press(void)
{
    v.press = false;
    v.down.id = (uint8_t)PLANE_C_NONE;
}

void pl_pop_close(void)
{
    ui_textkey_close(&v.tk);
    ui_keypad_close(&v.kp);
    ui_hold_reset(&v.hold);
    drop_press();
    v.pop = (uint8_t)PLANE_POP_NONE;
    v.pop_page = 0;
    ++v.rev;
}

void pl_pop_open(plane_pop_t pop)
{
    pl_pop_close();
    v.scan = false;             /* a label then would go to no one's eyes */
    v.pop = (uint8_t)pop;
}

bool pl_locked(void)
{
    return (plane_ctl_fresh() && plane_ctl_saving()) || plane_ctl_moving();
}

bool pl_asks_hold(void)
{
    return v.pop == (uint8_t)PLANE_POP_CHANGED
           || v.pop == (uint8_t)PLANE_POP_DELETE;
}

bool pl_question(void)
{
    return v.pop == (uint8_t)PLANE_POP_LEAVE
           || v.pop == (uint8_t)PLANE_POP_CHANGED
           || v.pop == (uint8_t)PLANE_POP_LOSE
           || v.pop == (uint8_t)PLANE_POP_DELETE
           || v.pop == (uint8_t)PLANE_POP_UNSAVED
           || v.pop == (uint8_t)PLANE_POP_UNPLUG;
}

void pl_go(plane_page_t page)
{
    pl_pop_close();
    pb_close();
    v.scan = false;
    v.page = (uint8_t)page;
    if (page == PLANE_PAGE_LIST) {
        plane_ctl_ask_list();
    } else if (page == PLANE_PAGE_PLANE
               && plane_pos(plane_ctl_plane(), v.chosen) == NULL) {
        plane_key_t keys[PLANE_SHOWN_MAX];
        v.chosen = (plane_list(plane_ctl_plane(), keys) > 0u) ? keys[0]
                                                              : PLANE_K_NONE;
    }
}

void pl_leave_plane(void)
{
    v.scan = false;
    if (plane_ctl_dirty()) {
        pl_pop_open(PLANE_POP_LEAVE);
        return;
    }
    plane_ctl_drop();
    pl_go(PLANE_PAGE_LIST);
}

void pl_go_on_list(void)
{
    plane_ctl_drop();
    pl_go(PLANE_PAGE_LIST);
    if (v.want[0] != '\0') {
        plane_ctl_ask_open(v.want);
    }
}

void plane_screen_show(const char *name, int batch)
{
    if (name == NULL || name[0] == '\0') {
        return;
    }
    v.want_batch = (int16_t)batch;
    if (!plane_ctl_fresh() && strcmp(plane_ctl_name(), name) == 0) {
        v.want[0] = '\0';
        if (batch >= 0) {
            ps_open((unsigned)batch);
        } else {
            pl_go(PLANE_PAGE_PLANE);
        }
        return;
    }
    (void)snprintf(v.want, sizeof(v.want), "%s", name);
    if (plane_ctl_dirty() && !plane_ctl_fresh()) {
        pl_go(PLANE_PAGE_PLANE);
        pl_pop_open(PLANE_POP_LEAVE);
        return;
    }
    pl_go_on_list();
}

/**
 * @brief The home tag: one level up, or what covers the page closes.
 * @return false when the screen is to be left
 */
static bool back(void)
{
    if (v.pop != (uint8_t)PLANE_POP_NONE) {
        v.leave_after = false;
        v.creating = false;
        v.want[0] = '\0';
        pb.leave_after = false;
        pl_pop_close();
        return true;
    }
    switch ((plane_page_t)v.page) {
    case PLANE_PAGE_TYPE:
        plane_ctl_drop();
        pl_go(PLANE_PAGE_LIST);
        return true;
    case PLANE_PAGE_SETUP:
        if (pl_locked()) {
            ui_action_refused(TR(PL_CREATING));
            return true;
        }
        pl_go(plane_ctl_fresh() ? PLANE_PAGE_TYPE : PLANE_PAGE_PLANE);
        return true;
    case PLANE_PAGE_PLANE:
        pl_leave_plane();
        return true;
    case PLANE_PAGE_BATCH:
        if (pb_stop()) {
            return true;        /* what ran ends; the step says how */
        }
        if (ps_back()) {
            return true;
        }
        pb_leave();
        return true;
    case PLANE_PAGE_RUNS:
        if (pb.starting) {
            ui_action_refused(TR(PB_WRITING));
            return true;
        }
        pl_go(PLANE_PAGE_PLANE);
        return true;
    case PLANE_PAGE_SUMMARY:
        if (ps_back()) {
            return true;
        }
        pl_go(PLANE_PAGE_PLANE);
        return true;
    case PLANE_PAGE_ANGLES:
        pl_go(PLANE_PAGE_PLANE);
        return true;
    case PLANE_PAGE_LIST:
    default:
        return false;
    }
}

void plane_screen_card_changed(void)
{
    if (ui_router_current() == SCREEN_PLANE
        && v.page == (uint8_t)PLANE_PAGE_LIST) {
        plane_ctl_ask_list();
    }
    if (v.pop == (uint8_t)PLANE_POP_SERVOS) {
        pl_pop_close();             /* its rows were the old card's */
    }
    ++v.rev;
}

void plane_screen_listed(void)
{
    const uint8_t id = v.down.id;
    if (v.press
        && (id == (uint8_t)PLANE_C_ROW
            || (id == (uint8_t)PLANE_C_POP_ROW
                && v.pop == (uint8_t)PLANE_POP_SERVOS))) {
        drop_press();
    }
    ++v.rev;
}

/** @brief A read failed: LIST reads its rows anew, any other page stays. */
static void relist(void)
{
    v.want[0] = '\0';
    if (v.page == (uint8_t)PLANE_PAGE_LIST) {
        plane_ctl_ask_list();
    }
}

/**
 * @brief A plane read: PLANE opens on it, or the band says why not.  After
 *         READ AGAIN the plane held stays with its changes then.
 * @param st the card's answer
 * @param file how the file reads; NULL when it was not read
 */
static void opened(plane_st_t st, const plane_file_res_t *file)
{
    if (st != PLANE_ST_OK || file == NULL) {
        ui_router_set_alert((st == PLANE_ST_NO_CARD) ? TR(PL_NO_CARD)
                                                     : pl_store_text(st));
        relist();
        return;
    }
    if (file->err != PLANE_FILE_OK) {
        char buf[UI_ALERT_MAX];
        ui_router_set_alert((file->err == PLANE_FILE_ERR_NEWER)
                                ? pl_refused_text(file->err)
                                : pl_file_text(file->err, file->line, buf,
                                               sizeof(buf)));
        relist();
        return;
    }
    v.chosen = PLANE_K_NONE;
    pl_go(PLANE_PAGE_PLANE);
    if (v.want[0] != '\0' && v.want_batch >= 0) {
        ps_open((unsigned)v.want_batch);
    }
    v.want[0] = '\0';
}

/**
 * @brief A save ended: said in the band; CREATE goes on to the drawing, a
 *         save out of the question leaves the plane.
 * @param st the card's answer
 */
static void saved(plane_st_t st)
{
    const bool leave = v.leave_after, created = v.creating;
    v.leave_after = false;
    v.creating = false;
    if (st != PLANE_ST_OK) {
        v.want[0] = '\0';
    }
    if (st == PLANE_ST_CHANGED) {
        pl_pop_open(PLANE_POP_CHANGED);
        return;
    }
    if (st != PLANE_ST_OK) {
        ui_router_set_alert(pl_store_text(st));
        v.save_alert = ui_router_alert_number();
        return;
    }
    /* The refusal of the save before is over: it does not hold this back. */
    (void)ui_router_withdraw_alert(v.save_alert);
    v.save_alert = 0u;
    char buf[UI_ALERT_MAX];
    (void)snprintf(buf, sizeof(buf), TR(PL_SAVED), plane_ctl_name());
    ui_router_set_success(buf);
    if (leave && !plane_ctl_dirty()) {
        pl_go_on_list();
    } else if (created && v.page == (uint8_t)PLANE_PAGE_SETUP) {
        v.chosen = PLANE_K_NONE;
        pl_go(PLANE_PAGE_PLANE);
    }
}

/** @brief Why a RENAME or a DELETE did not go through.  pl_store_text() says
 *         "not saved", which fits neither. @param st How it ended.
 *  @return The words. */
static const char *kept_text(plane_st_t st)
{
    switch (st) {
    case PLANE_ST_ARG:
    case PLANE_ST_WRITE:  return TR(PL_E_KEPT);
    case PLANE_ST_FULL:   return TR(PL_E_KEPT_FULL);
    case PLANE_ST_DENIED: return TR(PL_E_KEPT_LOCKED);
    case PLANE_ST_READ:   return TR(PL_E_KEPT_READ);
    default:              return pl_store_text(st);
    }
}

/** @brief A rename or a deletion ended: said in the band.  A deleted plane is
 *         held no longer, nor one whose name on the card is not known.
 *  @param op The request, a sweep too. @param st How it ended. */
static void moved(plane_req_op_t op, plane_st_t st)
{
    const bool gone = op == PLANE_REQ_DELETE
                      && (st == PLANE_ST_OK || st == PLANE_ST_LEFT);
    char buf[UI_ALERT_MAX];
    (void)snprintf(buf, sizeof(buf), gone ? TR(PL_DELETED) : TR(PL_RENAMED),
                   plane_ctl_name());
    if (gone || st == PLANE_ST_UNSURE) {
        plane_ctl_drop();
        pl_go(PLANE_PAGE_LIST);
    }
    if (gone || st == PLANE_ST_UNSURE || st == PLANE_ST_OK) {
        log_viewer_plane_moved();
    }
    if (st == PLANE_ST_OK) {
        ui_router_set_success(buf);
    } else {
        ui_router_set_alert(kept_text(st));
    }
}

void plane_screen_answer(plane_req_op_t op, plane_st_t st,
                         const plane_file_res_t *file)
{
    if (pb_answer(op, st, file)) {
        ++v.rev;
        return;
    }
    if (op == PLANE_REQ_READ) {
        opened(st, file);
    } else if (op == PLANE_REQ_RENAME || op == PLANE_REQ_DELETE
               || op == PLANE_REQ_SWEEP) {
        moved(op, st);
    } else {
        saved(st);
    }
    ++v.rev;
}

/* -------------------------------------------------------------- the scan */

bool plane_screen_scan(const char *line, bool too_long, uint32_t now_ms)
{
    if (!v.scan || line == NULL || ui_router_current() != SCREEN_PLANE) {
        return false;
    }
    servo_id_t id;
    if (too_long) {
        ui_router_set_notice(TR(PL_LONG_LABEL));
        return true;
    }
    if (!servo_id_parse(line, &id)) {
        char notice[UI_ALERT_MAX];
        (void)snprintf(notice, sizeof(notice), TR(PL_BAD_LABEL), line);
        ui_router_set_notice(notice);
        return true;
    }
    /* A scanner held on a label reads it again and again. */
    if (v.scan_have && strcmp(id.text, v.scan_line) == 0
        && !mstime_elapsed(now_ms, v.scan_at, SERVO_SCAN_REPEAT_MS)) {
        v.scan_at = now_ms;
        return true;
    }
    v.scan_have = true;
    v.scan_at = now_ms;
    memcpy(v.scan_line, id.text, sizeof(v.scan_line));
    if (pl_set_servo(id.text)) {
        /* Its folder now: NEW ID for another plane passes it over. */
        plane_ctl_add_id(id.text);
        const plane_key_t next = pl_next_open(true);
        if (next == PLANE_K_NONE) {
            v.scan = false;
            ui_router_set_success(TR(PL_SCAN_ALL));
        } else {
            v.chosen = next;
        }
    }
    ++v.rev;
    return true;
}

/* ------------------------------------------------------ the router's side */

/** @brief The state at start. */
static void reset(void)
{
    memset(&v, 0, sizeof(v));
    memset(&pb, 0, sizeof(pb));
    memset(&ps, 0, sizeof(ps));
    v.chosen = PLANE_K_NONE;
    plane_ctl_init();
}

/** @brief Shown: the list anew, or the plane as it was left. */
static void enter(void)
{
    v.cat_roll = ui_cats_roll();
    drop_press();
    if (v.page == (uint8_t)PLANE_PAGE_LIST) {
        plane_ctl_ask_list();
    }
    ++v.rev;
}

/** @brief Left: a scan ends and what covers the page goes; the plane held
 *         stays with its changes. */
static void leave(void)
{
    v.scan = false;
    pl_pop_close();
    if (v.page == (uint8_t)PLANE_PAGE_BATCH) {
        pl_go(PLANE_PAGE_PLANE);    /* every servo is centered anew */
    }
}

bool pl_stops_at(int x, int y)
{
    return v.page == (uint8_t)PLANE_PAGE_BATCH && pb_driven()
           && v.pop == (uint8_t)PLANE_POP_NONE
           && gfx_rect_contains(plane_screen_part(PLANE_C_HOLD, 0), x, y);
}

/**
 * @brief A frame: the batch, the hold on OVERWRITE or DELETE and its
 *         flash.
 * @param dt_s the frame's time, s
 */
static void tick(float dt_s)
{
    pb_tick(dt_s);
    if (port_name_moved(&v.names)) {
        if (v.pop == (uint8_t)PLANE_POP_PORTS) {
            pl_pop_close();     /* its rows name other ports now */
        }
        ++v.rev;
    }
    if (v.hold.down || ui_hold_flashing(&v.hold)) {
        ++v.rev;
    }
    ui_hold_flash_step(&v.hold, dt_s);
    if (pl_asks_hold() && ui_hold_tick(&v.hold, dt_s)) {
        const bool gone = v.pop == (uint8_t)PLANE_POP_DELETE;
        pl_pop_close();
        if (gone) {
            pl_delete();
        } else {
            pl_ask_save(true);
        }
    }
}

/**
 * @brief Whether something covers the page.
 * @return true while one does
 */
static bool covered(void) { return v.pop != (uint8_t)PLANE_POP_NONE; }

/**
 * @brief What the screen shows, as one number: a change repaints it.
 * @return the number, never 0: a framebuffer that holds 0 is not drawn yet
 */
static uint32_t signature(void)
{
    uint32_t h = GFX_KEY_SEED;
    h = gfx_key_word(h, v.rev);
    h = gfx_key_word(h, plane_ctl_revision());
    h = gfx_key_word(h, v.tk.revision);
    h = gfx_key_word(h, v.kp.revision);
    h = gfx_key_word(h, (plane_ctl_mounted() ? 1u : 0u)
                            ^ (pl_bench_ports() << 1));
    h = gfx_key_word(h, scanner_pane_view()->state);
    h = gfx_key_word(h, pb_signature());
    h = gfx_key_text(h, settings_text(SET_TEXT_SNODE_NAME));
    h = gfx_key_text(h, pl_node_bound() ? settings_text(SET_TEXT_SNODE_ADDR) : "");
    return (h != 0u) ? h : 1u;
}

/**
 * @brief Whether a question or the keyboard takes the whole body, so the
 *         page under it need not be drawn.
 * @return true while one does
 */
static bool page_hidden(void)
{
    return pl_question() || v.pop == (uint8_t)PLANE_POP_KEYS;
}

/**
 * @brief The page, whole, once per framebuffer after each change.
 * @param c the canvas
 * @param buffer_index the framebuffer drawn into; a negative one counts as 0
 */
static void render(gfx_canvas_t *c, int buffer_index)
{
    const unsigned n = sizeof(v.drawn) / sizeof(v.drawn[0]);
    const unsigned at = (buffer_index >= 0) ? (unsigned)buffer_index % n : 0u;
    const uint32_t sig = signature();
    if (v.drawn[at] == sig) {
        return;
    }
    v.drawn[at] = sig;
    if (!page_hidden()) {
        pl_draw_page(c);
    }
    if (covered()) {
        pl_draw_pop(c);
    }
}

/** @brief The screen, for the router. */
static const ui_screen_t k_screen = {
    .title     = "PLANE",
    .title_now = plane_screen_name,
    .covered   = covered,
    .reset     = reset,
    .enter     = enter,
    .leave     = leave,
    .tick      = tick,
    .event     = pl_event,
    .cancel    = pl_cancel,
    .render    = render,
    .back      = back,
    .safe_at   = pl_stops_at,
    .help_count = pl_help_count,
    .help_page  = pl_help_page,
    .invalidate = plane_screen_invalidate,
    .parent = SCREEN_SERVO,
    .la_ok = true,
};

const ui_screen_t *plane_screen(void) { return &k_screen; }
