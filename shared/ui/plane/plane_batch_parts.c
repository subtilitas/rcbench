/**
 * @file
 * @brief The controls of a batch: which show in each step, where, their
 *        words, and what a tap does.  See plane_batch_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_batch_int.h"
#include "plane_sum_int.h"

#include <stdio.h>

#include "servo_ready_int.h"
#include "ui_wrap.h"

/** @brief RUNS: a kind's card. */
#define RUN_H 78
/** @brief RUNS: the cards' pitch. */
#define RUN_P 84
/** @brief The card's inside: its left edge and its width. */
#define CX (PL_RX + 10)
#define CW (PL_RW - 20)       /**< see CX */
/** @brief The card's lowest button's top. */
#define LOW_Y (PL_Y + PL_CH - UI_BTN_H - 10)
/** @brief The button over it. */
#define LOW2_Y (LOW_Y - UI_BTN_H - 8)
/** @brief The makers' first row of 2. */
#define MAKER_Y (LOW2_Y - UI_BTN_H - 7)
/** @brief The END's REPEAT: its width and height. */
#define AGAIN_W 122
#define AGAIN_H 40            /**< see AGAIN_W */

/** @brief The list being filled. */
typedef struct {
    plane_part_t *out;  /**< where           */
    int           n;    /**< entries in it   */
    int           max;  /**< its room        */
} list_t;

/**
 * @brief One control more.
 * @param l the list; a full one takes none
 * @param id the control
 * @param arg its argument, 0 without
 * @param r its rectangle, body pixels
 */
static void add(list_t *l, plane_ctl_id_t id, int arg, gfx_rect_t r)
{
    if (l->n < l->max) {
        l->out[l->n++] = (plane_part_t){ .id = (uint8_t)id,
                                         .arg = (int16_t)arg, .r = r };
    }
}

/**
 * @brief Whether the plane's own batch has a file to go on from.
 * @return false while the file is read, when it is refused, and without a
 *         batch
 */
static bool can_continue(void)
{
    return pb.file == (uint8_t)PB_FILE_READY
           || pb.file == (uint8_t)PB_FILE_MISSING;
}

/**
 * @brief RUNS: the runs, what LIMIT RUN writes, the pulses, and the ways on.
 * @param l the list being filled
 */
static void runs_parts(list_t *l)
{
    for (int i = 0; i < 3; ++i) {
        add(l, PLANE_C_RUN, i + 1,
            gfx_rect_make(PL_X, PL_Y + i * RUN_P, PL_SET_W, RUN_H));
    }
    if (pb.run == (uint8_t)PLANE_RUN_LIMIT_RUN) {
        const int w = (PL_SET_W - 8) / 2, y = PL_Y + 3 * RUN_P + 22;
        add(l, PLANE_C_WRITES, 0, gfx_rect_make(PL_X, y, w, UI_BTN_H));
        add(l, PLANE_C_WRITES, 1,
            gfx_rect_make(PL_X + w + 8, y, w, UI_BTN_H));
    }
    for (int i = 0; i < (int)PLANE_PULSES_COUNT; ++i) {
        const int w = (PL_SET_W - 16) / 3;
        add(l, PLANE_C_PULSES, i,
            gfx_rect_make(PL_X + i * (w + 8), PL_Y + PL_CH - UI_BTN_H, w,
                          UI_BTN_H));
    }
    if (pb_node_offers()) {
        add(l, PLANE_C_USE_NODE, 0,
            gfx_rect_make(PL_X + PL_SET_W + 24, PL_Y + PL_CH - UI_BTN_H - 10,
                          UI_PANEL_W - PL_SET_W - 58, UI_BTN_H));
    }
    if (pb.file == (uint8_t)PB_FILE_READY
        || pb.file == (uint8_t)PB_FILE_BAD) {
        add(l, PLANE_C_SUMMARY, 0,
            gfx_rect_make(UI_PANEL_W - 170, PL_Y + 40, 150, UI_BTN_H));
    }
    if (can_continue()) {
        add(l, PLANE_C_CONTINUE, 0, ui_footer_rect(UI_FOOTER_HOLD));
    }
    add(l, PLANE_C_START, 0, ui_footer_rect(UI_FOOTER_SETTINGS));
}

gfx_rect_t pb_check_rect(int i)
{
    const int y = PL_Y + (pb.b.step == (uint8_t)PLANE_STEP_READY ? 118 : 134);
    return gfx_rect_make(CX, y + i * READY_ROW_H, CW, READY_ROW_H);
}

/**
 * @brief Whether READY offers to forget the learned direction.
 * @return true when READY offers to forget the learned direction.
 */
static bool shows_way(void)
{
    return pb.b.step == (uint8_t)PLANE_STEP_READY && !pb_shows_maker()
           && pb.run == (uint8_t)PLANE_RUN_RUDDER_AUTO && pb_way_now()->known;
}

int pb_check_room(int lines)
{
    const int top = pb_check_rect(0).y;
    const bool two = pb_node_owes()
                     || (pb.failed != (uint8_t)PLANE_ST_OK && shows_way());
    return pb_shows_maker() ? (MAKER_Y - top) / READY_ROW_H
                            : ((two ? LOW2_Y : LOW_Y) - top - 6 - 22 * lines)
                                  / READY_ROW_H;
}

gfx_rect_t pb_low(int row, int half)
{
    const int y = (row == 0) ? LOW_Y : LOW2_Y, w = (CW - 8) / 2;
    return (half == 0) ? gfx_rect_make(CX, y, CW, UI_BTN_H)
                       : gfx_rect_make(CX + (half - 1) * (w + 8), y, w,
                                       UI_BTN_H);
}

/**
 * @brief The rows of READY, and what goes with them.
 * @param l the list being filled
 */
static void ready_parts(list_t *l)
{
    if (pb_node_accept()) {
        add(l, PLANE_C_ACCEPT, 0, pb_low(0, 0));
        return;
    }
    for (int i = 0; i < (int)pb.rows; ++i) {
        add(l, PLANE_C_CHECK, i, pb_check_rect(i));
    }
    const bool center = pb.b.step == (uint8_t)PLANE_STEP_CENTER;
    const bool maker = !center && pb_shows_maker();
    const bool again = pb.failed != (uint8_t)PLANE_ST_OK;
    for (int i = 0; maker && i < 4; ++i) {
        const int w = (CW - 8) / 2;
        add(l, PLANE_C_MAKER, i + 1,
            gfx_rect_make(CX + (i % 2) * (w + 8),
                          MAKER_Y + (i / 2) * (UI_BTN_H + 8), w, UI_BTN_H));
    }
    /* Before the first servo a tap on a dot leaves it out, and NONE OF THEM
     * is the maker's skip. */
    const bool way = shows_way();
    const bool skip = !pb.b.all && !maker;
    if (skip) {
        add(l, PLANE_C_SKIP, 0, pb_low(0, (again || way) ? 1 : 0));
    }
    if (way) {
        add(l, PLANE_C_FORGET, 0, pb_low(0, 2));
    }
    if (again) {
        add(l, PLANE_C_SAVE_AGAIN, 0, way ? pb_low(1, 0) : pb_low(0, skip ? 2 : 0));
    } else if (pb_node_owes()) {
        add(l, PLANE_C_LEAVE_PORT, 0, pb_low(center && pb.b.all ? 0 : 1, 0));
    } else if (center && pb.b.all && (pb.only || !pb_center_one())
               && !(pb_on_node() && servo_run_node_returns() != NULL)) {
        add(l, PLANE_C_ONLY, 0, pb_low(0, 0));
    }
    add(l, PLANE_C_HOLD, 0, ui_footer_rect(UI_FOOTER_HOLD));
}

/**
 * @brief A run's asks and its STOP RUN.
 * @param l the list being filled
 */
static void running_parts(list_t *l)
{
    if (pb.over && !pb_row_goes_on()) {
        return;                 /* as FINE CENTER: nothing is left to stop */
    }
    if (pb.ask && pb.asked.kind == SERVO_ASK_MOVE) {
        const int w = (CW - 8) / 2;
        for (int i = 0; i < 2; ++i) {
            add(l, PLANE_C_WAY, i,
                gfx_rect_make(CX + i * (w + 8), PL_Y + 250, w, 96));
        }
    } else if (pb.ask && pb.asked.kind == SERVO_ASK_SERVO) {
        add(l, PLANE_C_END_RUN, 0, pb_low(0, 0));
        add(l, PLANE_C_TAKE, 0, pb_low(1, 0));
    }
    add(l, PLANE_C_HOLD, 0, ui_footer_rect(UI_FOOTER_HOLD));
}

/**
 * @brief RESULT: the ways on, SAVE AGAIN while a save failed, and SKIP while
 *        the position is open.
 * @param l the list being filled
 */
static void result_parts(list_t *l)
{
    const bool again = pb.failed != (uint8_t)PLANE_ST_OK;
    const bool open = plane_ctl_plane()->pos[pb.b.key].state
                      == (uint8_t)PLANE_OPEN;
    if (pb.run == (uint8_t)PLANE_RUN_RUDDER_AUTO && pb_way_now()->known) {
        add(l, PLANE_C_FORGET, 0, pb_low((open || again) ? 1 : 0, 0));
    }
    if (open) {
        add(l, PLANE_C_SKIP, 0, pb_low(0, again ? 1 : 0));
    }
    if (again) {
        add(l, PLANE_C_SAVE_AGAIN, 0, pb_low(0, open ? 2 : 0));
    }
    add(l, PLANE_C_REPEAT, 0, ui_footer_rect(UI_FOOTER_HOLD));
    add(l, PLANE_C_GO_ON, 0, ui_footer_rect(UI_FOOTER_SETTINGS));
}

gfx_rect_t pb_end_row(int i)
{
    const int w = (UI_PANEL_W - 3 * PL_X) / 2;
    return gfx_rect_make(PL_X + (i / PB_END_ROWS) * (w + PL_X),
                         PL_Y + 40 + (i % PB_END_ROWS) * 48, w, 46);
}

unsigned pb_still_open(void)
{
    const plane_t *p = plane_ctl_plane();
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    unsigned open = 0u;
    for (size_t i = 0u; i < n; ++i) {
        const plane_pos_t *pos = &p->pos[keys[i]];
        open += (pos->servo[0] != '\0' && pos->state == (uint8_t)PLANE_OPEN
                 && plane_batch_takes(p, keys[i], (plane_run_t)p->run))
                    ? 1u : 0u;
    }
    return open;
}

/**
 * @brief The END: REPEAT, or RUN where there is no result, on each row that
 *         takes part.  The row itself takes no tap.  CONTINUE while a
 *         position is open and the results are on the card.
 * @param l the list being filled
 */
static void end_parts(list_t *l)
{
    const plane_t *p = plane_ctl_plane();
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    l->n = ps_parts(l->out, l->n, l->max);
    if (ps_shows() && ps.view == (uint8_t)PS_VIEW_ONE) {
        return;                 /* one row: the way back alone */
    }
    for (size_t i = 0u; i < n && !ps_shows(); ++i) {
        if (p->pos[keys[i]].servo[0] != '\0'
            && plane_batch_takes(p, keys[i], (plane_run_t)p->run)) {
            const gfx_rect_t r = pb_end_row((int)i);
            add(l, PLANE_C_AGAIN, (int)keys[i],
                gfx_rect_make(r.x + r.w - AGAIN_W - 4, r.y + 3, AGAIN_W,
                              AGAIN_H));
        }
    }
    if (pb.failed != (uint8_t)PLANE_ST_OK) {
        add(l, PLANE_C_SAVE_AGAIN, 0, ui_footer_rect(UI_FOOTER_HOLD));
    } else if (pb_still_open() > 0u) {
        add(l, PLANE_C_DONE, 0, ui_footer_rect(UI_FOOTER_HOLD));
        add(l, PLANE_C_GO_ON, 0, ui_footer_rect(UI_FOOTER_SETTINGS));
        return;
    }
    add(l, PLANE_C_DONE, 0, ui_footer_rect(UI_FOOTER_SETTINGS));
}

/**
 * @brief BATCH: the dots, and what the step offers.
 * @param l the list being filled
 */
static void batch_parts(list_t *l)
{
    const plane_step_t step = (plane_step_t)pb.b.step;
    if (step == PLANE_STEP_END) {
        end_parts(l);
        return;
    }
    if (pb.fine.page != (uint8_t)PLANE_FINE_NONE && !pb_node_accept()) {
        l->n = pf_parts(&pb.fine, l->out, l->n, l->max);
        return;
    }
    switch (step) {
    case PLANE_STEP_CENTER:
    case PLANE_STEP_READY:
        ready_parts(l);
        break;
    case PLANE_STEP_FINE:               /* its page's, but for the node's ask */
        if (pb_node_accept()) {
            ready_parts(l);
        }
        break;
    case PLANE_STEP_CENTERING:
    case PLANE_STEP_FINING:
    case PLANE_STEP_RUNNING:
        running_parts(l);
        break;
    case PLANE_STEP_LOOK:
        add(l, PLANE_C_SKIP, 0, pb_low(0, 0));
        add(l, PLANE_C_REPEAT, 0, ui_footer_rect(UI_FOOTER_HOLD));
        add(l, PLANE_C_GO_ON, 0, ui_footer_rect(UI_FOOTER_SETTINGS));
        break;
    case PLANE_STEP_PLUG: {
        /* A node's 9 in two rows. */
        const int n = (int)pb.b.ports, m = (n > 4) ? 5 : n;
        const int w = (CW - (m - 1) * 6) / m, h = (n > 4) ? 46 : 60;
        for (int i = 0; i < n; ++i) {
            add(l, PLANE_C_PLUG, (int)pl_port_at((unsigned)i, (unsigned)n),
                gfx_rect_make(CX + i % m * (w + 6),
                              PL_Y + 230 + i / m * (h + 6), w, h));
        }
        add(l, PLANE_C_SKIP, 0, pb_low(0, 0));
        add(l, PLANE_C_GO_ON, 0, ui_footer_rect(UI_FOOTER_SETTINGS));
        break;
    }
    case PLANE_STEP_WIRE:
        add(l, PLANE_C_GO_ON, 0, ui_footer_rect(UI_FOOTER_SETTINGS));
        break;
    case PLANE_STEP_SIDE:
        add(l, PLANE_C_SKIP, 0, pb_low(0, 0));
        add(l, PLANE_C_GO_ON, 0, ui_footer_rect(UI_FOOTER_SETTINGS));
        break;
    case PLANE_STEP_RESULT:
        result_parts(l);
        break;
    default:
        break;
    }
}

int pb_parts(plane_part_t *out, int n, int max)
{
    list_t l = { out, n, max };
    if (pl_v.page == (uint8_t)PLANE_PAGE_RUNS) {
        runs_parts(&l);
    } else if (pl_v.page == (uint8_t)PLANE_PAGE_SUMMARY) {
        return ps_parts(out, n, max);
    } else {
        batch_parts(&l);
    }
    return l.n;
}

/* ------------------------------------------------------------- the words */

/**
 * @brief RESULT's way on by the next surface's name.
 * @param buf room for the text
 * @param n its size, bytes
 * @return the text; the way to the list when no position is open
 */
static const char *next_text(char *buf, size_t n)
{
    const plane_key_t key = plane_batch_after(&pb.b);
    char name[48], cut[40];
    if (key == PLANE_K_NONE) {
        return TR(PB_TO_LIST);
    }
    ui_name_cut(pl_pos_name(plane_ctl_plane(), key, name, sizeof(name)), 21,
                cut, sizeof(cut));
    (void)snprintf(buf, n, TR(PL_NEXT_OPEN), cut);
    return buf;
}

/**
 * @brief The step's one way on.
 * @param buf room for a formatted text
 * @param n its size, bytes
 * @return the text in the language in force
 */
static const char *go_on_text(char *buf, size_t n)
{
    switch ((plane_step_t)pb.b.step) {
    case PLANE_STEP_PLUG: return TR(PB_PLUGGED);
    case PLANE_STEP_SIDE: return pb.b.side ? TR(PB_UPRIGHT) : TR(PB_LIES);
    case PLANE_STEP_LOOK: return TR(PB_LOOKED);
    case PLANE_STEP_END:  return TR(PB_CONTINUE_ON);
    case PLANE_STEP_WIRE: return TR(PB_WIRED);
    default:              return next_text(buf, n);
    }
}

/**
 * @brief The words that go with an argument.
 * @param id the control
 * @param arg its argument
 * @param buf room for a formatted text
 * @param n its size, bytes
 * @return the words; "" for a control without any
 */
static const char *arg_label(plane_ctl_id_t id, int arg, char *buf, size_t n)
{
    switch (id) {
    case PLANE_C_RUN:
        return (arg == (int)PLANE_RUN_RUDDER_AUTO) ? TR(LOG_KIND_RUDDR)
               : (arg == (int)PLANE_RUN_LIMIT_RUN) ? "LIMIT RUN"
                                                   : TR(LOG_KIND_ATEST);
    case PLANE_C_WRITES:
        return arg == 0 ? TR(PB_SEARCH) : TR(PB_SEARCH_PROG);
    case PLANE_C_PULSES:
        return (arg == (int)PLANE_PULSES_NARROW) ? TR(PB_PU_NARROW)
               : (arg == (int)PLANE_PULSES_WIDE) ? TR(PB_PU_WIDE)
                                                 : TR(PB_PU_STANDARD);
    case PLANE_C_CONTINUE:
        (void)snprintf(buf, n, TR(PB_CONTINUE),
                       (unsigned)plane_ctl_plane()->batch);
        return buf;
    case PLANE_C_PLUG:
        return pl_port_text(plane_ctl_plane(), (unsigned)arg, buf, n);
    case PLANE_C_WAY: {
        const bool side = plane_group(pb.b.key) == PLANE_G_RUDDERS;
        return (arg == (int)PLANE_THROW_UP) ? (side ? TR(PL_LEFT) : TR(PL_UP))
                                            : (side ? TR(PL_RIGHT)
                                                    : TR(PL_DOWN));
    }
    case PLANE_C_MAKER:
        return (arg == (int)PLANE_MAKER_KST)       ? TR(PB_MK_KST)
               : (arg == (int)PLANE_MAKER_HITEC_D) ? TR(PB_MK_HITEC_D)
               : (arg == (int)PLANE_MAKER_HITEC_C) ? TR(PB_MK_HITEC)
                                                   : TR(PB_MK_NONE);
    case PLANE_C_CHECK:
        return (arg < (int)pb.rows) ? pb.row[arg].label : "";
    default:
        return "";
    }
}

/**
 * @brief Whether the batch has run a position.
 * @param key the position; one out of range gives false
 * @return false for an open one and for one left out
 */
static bool has_result(plane_key_t key)
{
    if (key >= PLANE_KEYS) {
        return false;
    }
    const uint8_t s = plane_ctl_plane()->pos[key].state;
    return s != (uint8_t)PLANE_OPEN && s != (uint8_t)PLANE_SKIPPED;
}

const char *pb_label(plane_ctl_id_t id, int arg, char *buf, size_t n)
{
    switch (id) {
    case PLANE_C_BATCH:      return TR(PB_BATCH);
    case PLANE_C_START:      return pb.starting ? TR(PB_WRITING)
                                                : TR(PB_START);
    case PLANE_C_HOLD:
        if (pb.fine.page != (uint8_t)PLANE_FINE_NONE) {
            return (pb.fine.page == (uint8_t)PLANE_FINE_ON) ? TR(PF_HOLD_ON) : TR(PB_STOP_RUN);
        }
        return pb_driven() ? TR(PB_STOP_RUN)
               : (pb.b.step == (uint8_t)PLANE_STEP_READY) ? TR(PB_HOLD_GO)
               : pb_center_one() ? TR(PB_HOLD_ONE) : TR(PB_HOLD_CENTER);
    case PLANE_C_REPEAT:     return TR(PB_REPEAT);
    case PLANE_C_SKIP:       return TR(PB_SKIP);
    case PLANE_C_ACCEPT:     return TR(PB_ACC_AGAIN);
    case PLANE_C_USE_NODE:   return TR(PB_NODE_USE);
    case PLANE_C_LEAVE_PORT: return TR(PB_NODE_LEAVE);
    case PLANE_C_ONLY:       return pb.only ? TR(PB_ONLY_BACK) : TR(PB_ONLY);
    case PLANE_C_AGAIN:
        return has_result((plane_key_t)arg) ? TR(PB_REPEAT) : TR(PB_RUN_IT);
    case PLANE_C_GO_ON:      return go_on_text(buf, n);
    case PLANE_C_TAKE:       return TR(PB_TAKE);
    case PLANE_C_END_RUN:    return TR(PB_END_RUN);
    case PLANE_C_FORGET:
        return (pb.b.step == (uint8_t)PLANE_STEP_READY) ? TR(PB_ASK_WAY)
                                                        : TR(PB_FORGET);
    case PLANE_C_SAVE_AGAIN: return TR(PB_SAVE_AGAIN);
    case PLANE_C_SUMMARY:
    case PLANE_C_VIEW:
    case PLANE_C_SUM_ROW:
    case PLANE_C_SUM_BACK:
    case PLANE_C_OPEN_RUN:   return ps_label(id, arg, buf, n);
    case PLANE_C_FINE_DOWN:
    case PLANE_C_FINE_UP:
    case PLANE_C_FINE_OK:
    case PLANE_C_FINE_WRITE:
    case PLANE_C_FINE_ADJUST:
    case PLANE_C_FINE_ZERO:
    case PLANE_C_FINE_BACK:  return pf_label(id);
    default:                 return arg_label(id, arg, buf, n);
    }
}

/* --------------------------------------------------------------- the taps */

/**
 * @brief A control of RUNS.
 * @param p the control tapped
 * @return false for one that is none of RUNS'
 */
static bool act_runs(const plane_part_t *p)
{
    if (pb.starting) {
        ui_action_refused(TR(PB_WRITING));
        return true;
    }
    switch ((plane_ctl_id_t)p->id) {
    case PLANE_C_RUN: {
        const char *why = pb_run_why((plane_run_t)p->arg);
        if (why == NULL) {
            why = pb_pulse_why((uint8_t)p->arg, pb.pulses);
        }
        if (why != NULL) {
            ui_action_refused(why);
        } else {
            pb.run = (uint8_t)p->arg;
        }
        return true;
    }
    case PLANE_C_WRITES:
        pb.writes = p->arg != 0;
        return true;
    case PLANE_C_PULSES: {
        const char *why = pb_pulse_why(pb.run, (uint8_t)p->arg);
        if (why != NULL) {
            ui_action_refused(why);
        } else {
            pb.pulses = (uint8_t)p->arg;
        }
        return true;
    }
    case PLANE_C_USE_NODE:
        pb_node_use();
        return true;
    case PLANE_C_START:
        pb_start();
        return true;
    case PLANE_C_CONTINUE:
        pb_continue();
        return true;
    case PLANE_C_SUMMARY:
        ps_open(plane_ctl_plane()->batch);
        return true;
    default:
        return false;
    }
}

bool pb_act(const plane_part_t *p)
{
    if (pl_v.page == (uint8_t)PLANE_PAGE_RUNS) {
        return act_runs(p);
    }
    if (ps_act(p)) {
        return true;
    }
    if (pl_v.page != (uint8_t)PLANE_PAGE_BATCH) {
        return false;
    }
    if (pb_fine_act(p->id)) {
        return true;
    }
    switch ((plane_ctl_id_t)p->id) {
    case PLANE_C_DOT:
    case PLANE_C_AGAIN:      pb_to((plane_key_t)p->arg); return true;
    case PLANE_C_REPEAT:     pb_repeat(); return true;
    case PLANE_C_SKIP:       pb_skip(); return true;
    case PLANE_C_ONLY:       pb_only(); return true;
    case PLANE_C_ACCEPT:     servo_run_node_again(); return true;
    case PLANE_C_LEAVE_PORT: servo_run_node_leave(); return true;
    case PLANE_C_GO_ON:      pb_go_on(); return true;
    case PLANE_C_PLUG:       pb_plug_choose((unsigned)p->arg); return true;
    case PLANE_C_WAY:        pb_way((unsigned)p->arg); return true;
    case PLANE_C_MAKER:      pb_maker((uint8_t)p->arg); return true;
    case PLANE_C_TAKE:       pb_other(true); return true;
    case PLANE_C_END_RUN:    pb_other(false); return true;
    case PLANE_C_FORGET:     pb_forget(); return true;
    case PLANE_C_SAVE_AGAIN: pb_save_again(); return true;
    case PLANE_C_DONE:       pb_leave(); return true;
    case PLANE_C_CHECK:
        if (p->arg < (int)pb.rows && pb.row[p->arg].why[0] != '\0') {
            ui_action_refused(pb.row[p->arg].why);
        }
        return true;
    default:
        return false;
    }
}
