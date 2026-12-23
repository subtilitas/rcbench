/**
 * @file
 * @brief The controls of a batch: which show in each step, where, their
 *        words, and what a tap does.  See plane_batch_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_batch_int.h"

#include <stdio.h>

#include "../servo_ready_int.h"
#include "ui_wrap.h"

/** @brief RUNS: a kind's card. */
#define RUN_H 96
/** @brief RUNS: the cards' pitch. */
#define RUN_P 106
/** @brief The card's inside: its left edge and its width. */
#define CX (PL_RX + 10)
#define CW (PL_RW - 20)       /**< see CX */
/** @brief The card's lowest button's top. */
#define LOW_Y (PL_Y + PL_CH - UI_BTN_H - 10)
/** @brief The button over it. */
#define LOW2_Y (LOW_Y - UI_BTN_H - 8)

/** @brief The list being filled. */
typedef struct {
    plane_part_t *out;  /**< where           */
    int           n;    /**< entries in it   */
    int           max;  /**< its room        */
} list_t;

/** @brief One control more. */
static void add(list_t *l, plane_ctl_id_t id, int arg, gfx_rect_t r)
{
    if (l->n < l->max) {
        l->out[l->n++] = (plane_part_t){ .id = (uint8_t)id,
                                         .arg = (int16_t)arg, .r = r };
    }
}

/** @brief Whether the plane's own batch has a file to go on from. */
static bool can_continue(void)
{
    return pb.file == (uint8_t)PB_FILE_READY
           || pb.file == (uint8_t)PB_FILE_MISSING;
}

/** @brief RUNS. */
static void runs_parts(list_t *l)
{
    for (int i = 0; i < 3; ++i) {
        add(l, PLANE_C_RUN, i + 1,
            gfx_rect_make(PL_X, PL_Y + i * RUN_P, PL_SET_W, RUN_H));
    }
    if (pb.run == (uint8_t)PLANE_RUN_LIMIT_RUN) {
        const int w = (PL_SET_W - 8) / 2, y = PL_Y + 3 * RUN_P + 26;
        add(l, PLANE_C_WRITES, 0, gfx_rect_make(PL_X, y, w, UI_BTN_H));
        add(l, PLANE_C_WRITES, 1,
            gfx_rect_make(PL_X + w + 8, y, w, UI_BTN_H));
    }
    if (can_continue()) {
        add(l, PLANE_C_CONTINUE, 0, ui_footer_rect(UI_FOOTER_HOLD));
    }
    add(l, PLANE_C_START, 0, ui_footer_rect(UI_FOOTER_SETTINGS));
}

gfx_rect_t pb_check_rect(int i)
{
    return gfx_rect_make(CX, PL_Y + 134 + i * READY_ROW_H, CW, READY_ROW_H);
}

/** @brief A button over the card's foot, or half of one. */
static gfx_rect_t low(int row, int half)
{
    const int y = (row == 0) ? LOW_Y : LOW2_Y, w = (CW - 8) / 2;
    return (half == 0) ? gfx_rect_make(CX, y, CW, UI_BTN_H)
                       : gfx_rect_make(CX + (half - 1) * (w + 8), y, w,
                                       UI_BTN_H);
}

/** @brief The rows of READY, and what goes with them. */
static void ready_parts(list_t *l)
{
    for (int i = 0; i < (int)pb.rows; ++i) {
        add(l, PLANE_C_CHECK, i, pb_check_rect(i));
    }
    const bool center = pb.b.step == (uint8_t)PLANE_STEP_CENTER;
    if (!center && pb_asks_maker()) {
        const int w = (CW - 8) / 3;
        for (int i = 0; i < 3; ++i) {
            add(l, PLANE_C_MAKER, i + 1,
                gfx_rect_make(CX + i * (w + 4), LOW2_Y, w, UI_BTN_H));
        }
    }
    const bool again = pb.failed != (uint8_t)PLANE_ST_OK;
    add(l, PLANE_C_SKIP, 0, low(0, again ? 1 : 0));
    if (again) {
        add(l, PLANE_C_SAVE_AGAIN, 0, low(0, 2));
    }
    add(l, PLANE_C_HOLD, 0, ui_footer_rect(UI_FOOTER_HOLD));
}

/** @brief A run's asks and its STOP RUN. */
static void running_parts(list_t *l)
{
    if (pb.ask && pb.asked.kind == SERVO_ASK_MOVE) {
        const int w = (CW - 8) / 2;
        for (int i = 0; i < 2; ++i) {
            add(l, PLANE_C_WAY, i,
                gfx_rect_make(CX + i * (w + 8), PL_Y + 250, w, 96));
        }
    } else if (pb.ask) {
        add(l, PLANE_C_END_RUN, 0, low(0, 0));
        add(l, PLANE_C_TAKE, 0, low(1, 0));
    }
    add(l, PLANE_C_HOLD, 0, ui_footer_rect(UI_FOOTER_HOLD));
}

/** @brief RESULT. */
static void result_parts(list_t *l)
{
    const bool again = pb.failed != (uint8_t)PLANE_ST_OK;
    const bool way = pb.move == (uint8_t)PLANE_MOVE_DIRECTION
                     || pb.move == (uint8_t)PLANE_MOVE_AXIS;
    if (way || again) {
        add(l, again ? PLANE_C_SAVE_AGAIN : PLANE_C_FORGET, 0, low(1, 0));
    }
    if (plane_ctl_plane()->pos[pb.b.key].state == (uint8_t)PLANE_OPEN) {
        add(l, PLANE_C_SKIP, 0, low(0, 0));
    }
    add(l, PLANE_C_REPEAT, 0, ui_footer_rect(UI_FOOTER_HOLD));
    add(l, PLANE_C_GO_ON, 0, ui_footer_rect(UI_FOOTER_SETTINGS));
}

/** @brief BATCH: the dots, and what the step offers. */
static void batch_parts(list_t *l)
{
    const plane_step_t step = (plane_step_t)pb.b.step;
    if (step == PLANE_STEP_END) {
        if (pb.failed != (uint8_t)PLANE_ST_OK) {
            add(l, PLANE_C_SAVE_AGAIN, 0, ui_footer_rect(UI_FOOTER_HOLD));
        }
        add(l, PLANE_C_DONE, 0, ui_footer_rect(UI_FOOTER_SETTINGS));
        return;
    }
    switch (step) {
    case PLANE_STEP_CENTER:
    case PLANE_STEP_READY:
        ready_parts(l);
        break;
    case PLANE_STEP_CENTERING:
    case PLANE_STEP_RUNNING:
        running_parts(l);
        break;
    case PLANE_STEP_LOOK:
        add(l, PLANE_C_SKIP, 0, low(0, 0));
        add(l, PLANE_C_REPEAT, 0, ui_footer_rect(UI_FOOTER_HOLD));
        add(l, PLANE_C_GO_ON, 0, ui_footer_rect(UI_FOOTER_SETTINGS));
        break;
    case PLANE_STEP_PLUG: {
        const int n = (int)pb.b.ports, w = (CW - (n - 1) * 6) / n;
        for (int i = 0; i < n; ++i) {
            add(l, PLANE_C_PLUG, i + 1,
                gfx_rect_make(CX + i * (w + 6), PL_Y + 230, w, 60));
        }
        add(l, PLANE_C_SKIP, 0, low(0, 0));
        add(l, PLANE_C_GO_ON, 0, ui_footer_rect(UI_FOOTER_SETTINGS));
        break;
    }
    case PLANE_STEP_SIDE:
        add(l, PLANE_C_SKIP, 0, low(0, 0));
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
    } else {
        batch_parts(&l);
    }
    return l.n;
}

/* ------------------------------------------------------------- the words */

/** @brief The step's one way on. */
static const char *go_on_text(void)
{
    switch ((plane_step_t)pb.b.step) {
    case PLANE_STEP_PLUG: return TR(PB_PLUGGED);
    case PLANE_STEP_SIDE: return pb.b.side ? TR(PB_UPRIGHT) : TR(PB_LIES);
    case PLANE_STEP_LOOK: return TR(PB_LOOKED);
    default:              return TR(PL_NEXT_WORD);
    }
}

/** @brief The words that go with an argument. */
static const char *arg_label(plane_ctl_id_t id, int arg, char *buf, size_t n)
{
    switch (id) {
    case PLANE_C_RUN:
        return (arg == (int)PLANE_RUN_RUDDER_AUTO) ? "RUDDER AUTO"
               : (arg == (int)PLANE_RUN_LIMIT_RUN) ? "LIMIT RUN"
                                                   : TR(LOG_KIND_ATEST);
    case PLANE_C_WRITES:
        return arg == 0 ? TR(PB_SEARCH) : TR(PB_SEARCH_PROG);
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
        return (arg == (int)PLANE_MAKER_KST)       ? "KST"
               : (arg == (int)PLANE_MAKER_HITEC_D) ? "HITEC D"
                                                   : TR(PB_HITEC_OLD);
    case PLANE_C_CHECK:
        return (arg < (int)pb.rows) ? pb.row[arg].label : "";
    default:
        return "";
    }
}

const char *pb_label(plane_ctl_id_t id, int arg, char *buf, size_t n)
{
    switch (id) {
    case PLANE_C_BATCH:      return TR(PB_BATCH);
    case PLANE_C_START:      return pb.starting ? TR(PB_WRITING)
                                                : TR(PB_START);
    case PLANE_C_HOLD:
        return pb_driven() ? TR(PB_STOP_RUN)
               : (pb.b.step == (uint8_t)PLANE_STEP_READY) ? TR(PB_HOLD_GO)
               : pb.b.all ? TR(PB_HOLD_CENTER) : TR(PB_HOLD_ONE);
    case PLANE_C_REPEAT:     return TR(PB_REPEAT);
    case PLANE_C_SKIP: {
        char name[48], cut[40];
        if (!pb.b.all) {
            return TR(PB_SKIP);
        }
        ui_name_cut(pl_pos_name(plane_ctl_plane(), pb.b.key, name,
                                sizeof(name)), 23, cut, sizeof(cut));
        (void)snprintf(buf, n, TR(PB_SKIP_ONE), cut);
        return buf;
    }
    case PLANE_C_GO_ON:      return go_on_text();
    case PLANE_C_TAKE:       return TR(PB_TAKE);
    case PLANE_C_END_RUN:    return TR(PB_END_RUN);
    case PLANE_C_FORGET:     return TR(PB_FORGET);
    case PLANE_C_SAVE_AGAIN: return TR(PB_SAVE_AGAIN);
    default:                 return arg_label(id, arg, buf, n);
    }
}

/* --------------------------------------------------------------- the taps */

/** @brief A control of RUNS. */
static bool act_runs(const plane_part_t *p)
{
    switch ((plane_ctl_id_t)p->id) {
    case PLANE_C_RUN: {
        const char *why = pb_run_why((plane_run_t)p->arg);
        if (why != NULL) {
            ui_action_refused(why);
        } else if (!pb.starting) {
            pb.run = (uint8_t)p->arg;
        }
        return true;
    }
    case PLANE_C_WRITES:
        pb.writes = p->arg != 0;
        return true;
    case PLANE_C_START:
        pb_start();
        return true;
    case PLANE_C_CONTINUE:
        pb_continue();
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
    if (pl_v.page != (uint8_t)PLANE_PAGE_BATCH) {
        return false;
    }
    switch ((plane_ctl_id_t)p->id) {
    case PLANE_C_DOT:        pb_to((plane_key_t)p->arg); return true;
    case PLANE_C_REPEAT:     pb_repeat(); return true;
    case PLANE_C_SKIP:       pb_skip(); return true;
    case PLANE_C_GO_ON:      pb_go_on(); return true;
    case PLANE_C_PLUG:       pb.plug = (uint8_t)p->arg; return true;
    case PLANE_C_WAY:        pb_way((unsigned)p->arg); return true;
    case PLANE_C_MAKER:      pb_maker((uint8_t)p->arg); return true;
    case PLANE_C_TAKE:       pb_other(true); return true;
    case PLANE_C_END_RUN:    pb_other(false); return true;
    case PLANE_C_FORGET:     pb_forget(); return true;
    case PLANE_C_SAVE_AGAIN: pb_save_again(); return true;
    case PLANE_C_DONE:       pl_go(PLANE_PAGE_PLANE); return true;
    case PLANE_C_CHECK:
        if (p->arg < (int)pb.rows && pb.row[p->arg].why[0] != '\0') {
            ui_action_refused(pb.row[p->arg].why);
        }
        return true;
    default:
        return false;
    }
}
