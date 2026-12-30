/**
 * @file
 * @brief The PLANE screen's guide: the list, a plane's set-up, the drawing
 *        with the chosen servo, the angles.  See plane_int.h and ui_help.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_batch_int.h"
#include "plane_int.h"
#include "plane_sum_int.h"

#include <string.h>

#include "ui_help.h"

/**
 * @brief A control of the screen as an item.
 * @param p the page being filled
 * @param label what the item is called
 * @param text what it says
 * @param id the control it marks
 * @param arg the control's argument
 */
static void item(ui_help_page_t *p, const char *label, ui_text_id_t text,
                 plane_ctl_id_t id, int arg)
{
    (void)ui_help_add(p, label, text, plane_screen_part(id, arg));
}

/**
 * @brief LIST's page: the dock over the rows' names, NEW PLANE and the
 *         rows' right ends in view.
 * @param p the page being filled
 */
static void page_list(ui_help_page_t *p)
{
    p->title = TX_HG_PL_T_LIST;
    uint8_t n = 0u;
    (void)plane_ctl_planes(&n);
    p->side = UI_HELP_DOCK_LEFT;
    if (n > 0u) {
        item(p, TR(HG_PL_FOOT_NAME), TX_HG_PL_ROW, PLANE_C_ROW, 0);
    }
    item(p, TR(PL_NEW), TX_HG_PL_WAY, PLANE_C_NEW, 0);
}

/**
 * @brief TYPE's page.
 * @param p the page being filled
 */
static void page_type(ui_help_page_t *p)
{
    p->title = TX_PL_CHOOSE_TYPE;
    p->side = UI_HELP_DOCK_LEFT;
    item(p, pl_type_name(PLANE_MOTOR), TX_HG_PL_NEW, PLANE_C_TYPE,
         (int)PLANE_MOTOR);
}

/**
 * @brief SETUP's page: the dock over the drawing.
 * @param p the page being filled
 */
static void page_setup(ui_help_page_t *p)
{
    p->title = TX_HG_PL_T_SETUP;
    p->side = UI_HELP_DOCK_RIGHT;
    item(p, TR(PL_NAME), TX_HG_PL_NAME, PLANE_C_NAME, 0);
    item(p, TR(PL_RENAME), TX_HG_PL_RENAME, PLANE_C_RENAME, 0);
    plane_part_t all[PL_PARTS_MAX];
    const int n = pl_parts(all);
    for (int i = 0; i < n; ++i) {
        if (all[i].id == (uint8_t)PLANE_C_COUNT) {
            item(p, pl_ask_name((plane_ask_t)(all[i].arg / 8)),
                 TX_HG_PL_COUNT, PLANE_C_COUNT, all[i].arg);
            break;
        }
    }
    item(p, TR(PL_TARGET), TX_HG_PL_TARGET, PLANE_C_TARGET, 0);
}

/**
 * @brief SETUP's second page: CREATE of a new plane, DELETE of a saved one;
 *         the dock over the rows.
 * @param p the page being filled
 */
static void page_create(ui_help_page_t *p)
{
    p->title = TX_HG_PL_T_SETUP;
    p->side = UI_HELP_DOCK_LEFT;
    if (plane_ctl_fresh()) {
        item(p, TR(PL_CREATE), TX_HG_PL_CREATE, PLANE_C_CREATE, 0);
    } else {
        item(p, TR(PL_DELETE), TX_HG_PL_DELETE, PLANE_C_DELETE, 0);
    }
}

/**
 * @brief PLANE's first page: the chosen servo's card.
 * @param p the page being filled
 */
static void page_servo(ui_help_page_t *p)
{
    p->title = TX_HG_PL_T_SERVO;
    p->side = UI_HELP_DOCK_LEFT;
    item(p, TR(PL_SCAN), TX_HG_PL_ID, PLANE_C_SCAN, 0);
    item(p, TR(PL_PORT), TX_HG_PL_PORT, PLANE_C_PORT, 0);
    item(p, TR(PL_ANGLES_ONE), TX_HG_PL_ANGLES, PLANE_C_ANGLES, 0);
    item(p, TR(PL_NEXT_WORD), TX_HG_PL_NEXT, PLANE_C_NEXT_OPEN, 0);
    item(p, TR(SET_SAVE), TX_HG_PL_SAVE, PLANE_C_SAVE, 0);
}

/**
 * @brief PLANE's second page: the drawing, its left half.
 * @param p the page being filled
 */
static void page_art(ui_help_page_t *p)
{
    p->title = TX_HG_PL_T_ART;
    p->side = UI_HELP_DOCK_RIGHT;
    plane_key_t keys[PLANE_SHOWN_MAX];
    if (plane_list(plane_ctl_plane(), keys) > 0u) {
        item(p, TR(HG_PL_DOT_NAME), TX_HG_PL_DOT, PLANE_C_DOT, (int)keys[0]);
    }
    (void)ui_help_add(p, TR(HG_PL_FOOT_NAME), TX_HG_PL_FOOT,
                      ui_footer_rect(UI_FOOTER_NAME));
    item(p, TR(PB_BATCH), TX_HG_PB_BATCH, PLANE_C_BATCH, 0);
}

/**
 * @brief RUNS' page: the dock over the drawing.
 * @param p the page being filled
 */
static void page_runs(ui_help_page_t *p)
{
    p->title = TX_HG_PB_T_RUNS;
    p->side = UI_HELP_DOCK_RIGHT;
    static char buf[48];        /* the page keeps the label's place */
    item(p, pb_label(PLANE_C_RUN, pb.run, buf, sizeof(buf)), TX_HG_PB_RUN,
         PLANE_C_RUN, pb.run);
    item(p, TR(PB_L_PULSE), TX_HG_PB_PULSES, PLANE_C_PULSES,
         (int)PLANE_PULSES_WIDE);   /* its label leaves the badge room */
    if (!gfx_rect_empty(plane_screen_part(PLANE_C_CONTINUE, 0))) {
        item(p, pb_label(PLANE_C_CONTINUE, 0, buf, sizeof(buf)),
             TX_HG_PB_CONTINUE, PLANE_C_CONTINUE, 0);
    }
}

/** @brief SUMMARY's page: a row, and what is beside it; or one row's.
 *  @param p Receives it. */
static void page_summary(ui_help_page_t *p)
{
    p->title = TX_HG_PS_T;
    p->side = UI_HELP_DOCK_RIGHT;
    if (ps.view == (uint8_t)PS_VIEW_ONE) {
        const plane_sum_t *s = ps_sum();
        const int key = ps.row < s->rows ? (int)s->row[ps.row].side[0].key
                                         : (int)PLANE_K_NONE;
        item(p, TR(PB_REPEAT), TX_HG_PB_REPEAT, PLANE_C_AGAIN, key);
        item(p, TR(PS_OPEN_RUN), TX_HG_PS_RUN, PLANE_C_OPEN_RUN, key);
        if (p->count == 0u) {
            p->side = UI_HELP_DOCK_LEFT;
        }
        item(p, TR(PS_SUMMARY), TX_HG_PS_DONE, PLANE_C_SUM_BACK, 0);
        return;
    }
    const gfx_rect_t r = plane_screen_part(PLANE_C_SUM_ROW, 0);
    if (!gfx_rect_empty(r)) {
        (void)ui_help_add(p, TR(PL_LEFT), TX_HG_PS_ROW,
                          gfx_rect_make(r.x, r.y, PS_RIGHT_X - r.x, r.h));
        return;
    }
    p->side = UI_HELP_DOCK_LEFT;
    item(p, TR(PL_DONE), TX_HG_PS_DONE, PLANE_C_DONE, 0);
}

/**
 * @brief A page of BATCH, by its step: the hold, or what a person does by
 *         hand; the dock over the drawing, whose dots are the second page.
 * @param p the page being filled
 */
static void page_step(ui_help_page_t *p)
{
    const plane_step_t s = (plane_step_t)pb.b.step;
    p->title = TX_HG_PB_T_STEP;
    p->side = UI_HELP_DOCK_LEFT;
    switch (s) {
    case PLANE_STEP_CENTER:
        item(p, TR(PB_ACC_AGAIN), TX_HG_PB_ACCEPT, PLANE_C_ACCEPT, 0);
        item(p, TR(PL_PORT), TX_HG_PB_ROW, PLANE_C_CHECK, 0);
        item(p, TR(PB_ONLY), TX_HG_PB_ONLY, PLANE_C_ONLY, 0);
        break;
    case PLANE_STEP_FINE:
        item(p, TR(PF_STRAIGHT), TX_HG_PF_OK, PLANE_C_FINE_OK, 0);
        break;
    case PLANE_STEP_READY:
        item(p, TR(PB_ACC_AGAIN), TX_HG_PB_ACCEPT, PLANE_C_ACCEPT, 0);
        item(p, TR(PL_PORT), pb.run == (uint8_t)PLANE_RUN_RUDDER_AUTO
                                 ? TX_HG_PB_ROW_NODE : TX_HG_PB_ROW,
             PLANE_C_CHECK, 0);
        item(p, TR(PB_SKIP), TX_HG_PB_SKIP, PLANE_C_SKIP, 0);
        item(p, TR(PB_ASK_WAY), TX_HG_PB_FORGET, PLANE_C_FORGET, 0);
        break;
    case PLANE_STEP_RESULT:
        item(p, TR(PB_FORGET), TX_HG_PB_FORGET, PLANE_C_FORGET, 0);
        break;
    case PLANE_STEP_PLUG:
        item(p, TR(PL_PORT), TX_HG_PB_PLUG, PLANE_C_PLUG,
             (int)pl_port_at(0u, pb.b.ports));
        break;
    case PLANE_STEP_END:
        if (ps_shows()) {
            page_summary(p);
            return;
        }
        p->side = UI_HELP_DOCK_RIGHT;
        /* The lowest one beside the dock: under it is room for its number. */
        int low = -1, y = -1;
        for (int k = 0; k < (int)PLANE_KEYS; ++k) {
            const gfx_rect_t r = plane_screen_part(PLANE_C_AGAIN, k);
            if (!gfx_rect_empty(r) && r.x < UI_PANEL_W / 2 && r.y > y) {
                low = k;
                y = r.y;
            }
        }
        if (low >= 0) {
            char buf[32];
            item(p, pb_label(PLANE_C_AGAIN, low, buf, sizeof(buf)),
                 TX_HG_PB_END, PLANE_C_AGAIN, low);
        }
        return;
    default:
        break;
    }
    item(p, TR(HG_PB_ON_NAME), TX_HG_PB_ON, PLANE_C_GO_ON, 0);
}

/**
 * @brief BATCH's second page: the hold and the dots.
 * @param p the page being filled
 */
static void page_batch_art(ui_help_page_t *p)
{
    p->title = TX_HG_PB_T_STEP;
    p->side = UI_HELP_DOCK_RIGHT;
    plane_key_t keys[PLANE_SHOWN_MAX];
    if (plane_list(plane_ctl_plane(), keys) > 0u) {
        item(p, TR(HG_PL_DOT_NAME), TX_HG_PB_DOT, PLANE_C_DOT, (int)keys[0]);
    }
    if (pb.b.step == (uint8_t)PLANE_STEP_RESULT
        || pb.b.step == (uint8_t)PLANE_STEP_LOOK) {
        item(p, TR(PB_REPEAT), TX_HG_PB_REPEAT, PLANE_C_REPEAT, 0);
    } else {
        item(p, TR(HG_PB_HOLD_NAME), TX_HG_PB_HOLD, PLANE_C_HOLD, 0);
    }
}

/**
 * @brief ANGLES' page.
 * @param p the page being filled; empty for a plane without a group
 */
static void page_angles(ui_help_page_t *p)
{
    p->title = TX_HG_PL_T_ANGLES;
    p->side = UI_HELP_DOCK_RIGHT;
    plane_group_t g[PLANE_GROUPS_MAX];
    if (plane_groups(plane_ctl_plane(), g) == 0u) {
        return;
    }
    /* Both throws as one item: a badge on DOWN's cell would cover its text. */
    const gfx_rect_t up =
        plane_screen_part(PLANE_C_GOAL, plane_goal_arg(g[0], PLANE_CELL_UP));
    const gfx_rect_t down =
        plane_screen_part(PLANE_C_GOAL, plane_goal_arg(g[0], PLANE_CELL_DOWN));
    (void)ui_help_add(p, TR(PL_ANGLES_ONE), TX_HG_PL_UP,
                      gfx_rect_make(up.x, up.y, down.x + down.w - up.x, up.h));
}

int pl_help_count(void)
{
    if (pl_v.pop != (uint8_t)PLANE_POP_NONE || pl_v.scan) {
        return 0;
    }
    if (pl_v.page == (uint8_t)PLANE_PAGE_BATCH) {
        /* Nothing covers STOP RUN. */
        return pb_driven() ? 0
               : (pb.b.step == (uint8_t)PLANE_STEP_END) ? 1 : 2;
    }
    return (pl_v.page == (uint8_t)PLANE_PAGE_SETUP || pl_v.page == (uint8_t)PLANE_PAGE_PLANE) ? 2 : 1;
}

bool pl_help_page(int i, ui_help_page_t *out)
{
    if (out == NULL || i < 0 || i >= pl_help_count()) {
        return false;
    }
    memset(out, 0, sizeof(*out));
    out->armed_ok = true;       /* nothing here stops an output */
    switch ((plane_page_t)pl_v.page) {
    case PLANE_PAGE_TYPE:   page_type(out);   break;
    case PLANE_PAGE_SETUP:
        if (i == 0) {
            page_setup(out);
        } else {
            page_create(out);
        }
        break;
    case PLANE_PAGE_ANGLES: page_angles(out); break;
    case PLANE_PAGE_RUNS:   page_runs(out);   break;
    case PLANE_PAGE_SUMMARY: page_summary(out); break;
    case PLANE_PAGE_BATCH:
        out->armed_ok = false;
        if (i == 0) {
            page_step(out);
        } else {
            page_batch_art(out);
        }
        break;
    case PLANE_PAGE_PLANE:
        if (i == 0) {
            page_servo(out);
        } else {
            page_art(out);
        }
        break;
    case PLANE_PAGE_LIST:
    default:
        page_list(out);
        break;
    }
    return true;
}
