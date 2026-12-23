/**
 * @file
 * @brief The batch's driver: the steps tied to servo_run.h and the card.
 *        See plane_batch_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_batch_int.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "prog_choice.h"
#include "../servo_ready_int.h"
#include "settings.h"
#include "ui_wrap.h"

pb_t pb;

/** @brief The rows of the batch before a new one, and the plane as it was:
 *         back in force when the new one's files are not written. */
static plane_batch_data_t s_old;
/** @brief See s_old. */
static plane_t s_was;

/** @brief The batch's step. */
static plane_step_t step(void) { return (plane_step_t)pb.b.step; }

/** @brief The rows held. */
static plane_batch_data_t *rows(void) { return plane_ctl_batch(); }

/** @brief The row of the position the step is about; the first one's for
 *         none. */
static plane_row_t *row_now(void)
{
    return &rows()->row[(pb.b.key < PLANE_KEYS) ? pb.b.key : 0u];
}

bool pb_driven(void)
{
    return step() == PLANE_STEP_CENTERING || step() == PLANE_STEP_RUNNING;
}

const char *pb_run_why(plane_run_t run)
{
    return (run == PLANE_RUN_TEST && prog_choice_carrier())
               ? TR(PB_NO_TEST) : NULL;
}

/* --------------------------------------------------------------- the card */

/** @brief The rows of every position brought to the plane's state. */
static void rows_follow(void)
{
    const plane_t *p = plane_ctl_plane();
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        plane_row_t *r = &rows()->row[k];
        const plane_pos_t *pos = &p->pos[k];
        if (strcmp(r->servo, pos->servo) != 0) {
            memset(r, 0, sizeof(*r));
            memcpy(r->servo, pos->servo, sizeof(r->servo));
        }
        r->state = pos->state;
    }
}

/** @brief A result, a skip or a choice is to be on the card. */
static void owe_save(void)
{
    rows_follow();
    plane_ctl_edited();
    pb.owed = true;
}

/** @brief The next of the two files, one at a time. */
static void save_tick(void)
{
    if (pb.owed && pb.saving == (uint8_t)PB_SAVE_NONE
        && pb.failed == (uint8_t)PLANE_ST_OK) {
        pb.owed = false;
        pb.saving = (uint8_t)PB_SAVE_ROWS;
        plane_ctl_save_batch(pb.starting);
    }
}

void pb_save_again(void)
{
    if (pb.failed == (uint8_t)PLANE_ST_CHANGED) {
        pl_pop_open(PLANE_POP_CHANGED);     /* its hold writes over it */
        pb.saving = (uint8_t)PB_SAVE_PLANE;
        return;
    }
    pb.failed = (uint8_t)PLANE_ST_OK;
    pb.owed = true;
}

/** @brief A new batch's number: the plane and the rows as the batch
 *         starts. */
static bool begin_new(unsigned number)
{
    plane_t *p = plane_ctl_edit();
    *p = s_was;
    if (plane_batch_start(&pb.b, p, (plane_run_t)pb.run, number,
                          pl_bench_ports()) != PLANE_OK) {
        *p = s_was;
        return false;
    }
    memset(rows(), 0, sizeof(*rows()));
    rows()->number = (uint16_t)number;
    rows()->run = pb.run;
    rows()->writes = pb.run == (uint8_t)PLANE_RUN_RUDDER_AUTO
                     || (pb.run == (uint8_t)PLANE_RUN_LIMIT_RUN && pb.writes);
    plane_batch_carry(rows(), &s_old, p);
    owe_save();
    return true;
}

void pb_start(void)
{
    const plane_t *p = plane_ctl_plane();
    const char *why = pb_run_why((plane_run_t)pb.run);
    if (pb.starting || pb.file == (uint8_t)PB_FILE_READING) {
        return;
    }
    if (why != NULL || !plane_ctl_mounted()) {
        ui_action_refused(why != NULL ? why : TR(PL_NO_CARD));
        return;
    }
    s_was = *p;
    s_old = *rows();
    pb.failed = (uint8_t)PLANE_ST_OK;
    pb.starting = true;
    if (!begin_new((p->run == (uint8_t)PLANE_RUN_NONE) ? 1u
                                                       : p->batch + 1u)) {
        pb.starting = false;
        ui_action_refused((p->batch >= PLANE_BATCH_LAST) ? TR(PB_NO_NUMBER)
                                                         : TR(PB_NO_ONE));
    }
}

/** @brief The page of the steps. */
static void show_steps(void)
{
    pl_go(PLANE_PAGE_BATCH);
    pb.on = true;
}

void pb_continue(void)
{
    plane_t *p = plane_ctl_edit();
    const char *why = pb_run_why((plane_run_t)p->run);
    if (why != NULL || !plane_ctl_mounted()) {
        ui_action_refused(why != NULL ? why : TR(PL_NO_CARD));
        return;
    }
    const plane_err_t e = plane_batch_open(&pb.b, p, pl_bench_ports());
    if (e != PLANE_OK) {
        ui_action_refused(TR(PB_NO_ONE));
        return;
    }
    pb.run = p->run;
    if (pb.file == (uint8_t)PB_FILE_MISSING) {
        memset(rows(), 0, sizeof(*rows()));
        rows()->number = p->batch;
        rows()->run = p->run;
        rows()->writes = p->run == (uint8_t)PLANE_RUN_RUDDER_AUTO
                         || (p->run == (uint8_t)PLANE_RUN_LIMIT_RUN
                             && pb.writes);
        owe_save();
    } else if (plane_batch_catch_up(p, rows()) > 0u) {
        (void)plane_batch_open(&pb.b, p, pl_bench_ports());
        owe_save();
    }
    rows_follow();
    show_steps();
}

void pb_open_runs(void)
{
    const plane_t *p = plane_ctl_plane();
    memset(&pb, 0, sizeof(pb));
    plane_batch_close(&pb.b);
    memset(rows(), 0, sizeof(*rows()));
    pb.run = (p->run != (uint8_t)PLANE_RUN_NONE)
                 ? p->run : (uint8_t)PLANE_RUN_RUDDER_AUTO;
    if (p->run != (uint8_t)PLANE_RUN_NONE) {
        pb.file = (uint8_t)PB_FILE_READING;
        plane_ctl_ask_batch(p->batch);
    }
    pl_go(PLANE_PAGE_RUNS);
}

/** @brief The batch's file read. */
static void took_batch(plane_st_t st, const plane_file_res_t *file)
{
    const plane_t *p = plane_ctl_plane();
    pb.bad_st = (uint8_t)st;
    if (st == PLANE_ST_MISSING) {
        pb.file = (uint8_t)PB_FILE_MISSING;
        return;
    }
    if (st != PLANE_ST_OK || file == NULL) {
        pb.file = (uint8_t)PB_FILE_BAD;
        return;
    }
    pb.bad = *file;
    const bool same = file->err == PLANE_FILE_OK
                      && rows()->number == p->batch && rows()->run == p->run;
    pb.file = (uint8_t)(same ? PB_FILE_READY : PB_FILE_BAD);
    if (same) {
        pb.writes = rows()->writes;
    } else {
        memset(rows(), 0, sizeof(*rows()));
    }
}

/** @brief A save of a new batch failed: nothing of it stays. */
static void start_failed(plane_st_t st)
{
    const unsigned number = rows()->number;
    if (st == PLANE_ST_EXISTS && number < PLANE_BATCH_LAST
        && begin_new(number + 1u)) {
        return;
    }
    *plane_ctl_edit() = s_was;
    *rows() = s_old;
    plane_batch_close(&pb.b);
    pb.starting = false;
    pb.owed = false;
    ui_router_set_alert(pl_store_text(st));
}

/** @brief One of the two files answered. */
static void saved(plane_req_op_t op, plane_st_t st)
{
    pb.saving = (uint8_t)PB_SAVE_NONE;
    if (st != PLANE_ST_OK && pb.starting) {
        start_failed(st);
        return;
    }
    pb.failed = (uint8_t)st;
    if (st != PLANE_ST_OK) {
        pb.owed = true;
        ui_router_set_alert(pl_store_text(st));
        return;
    }
    if (op == PLANE_REQ_BATCH_SAVE) {
        pb.saving = (uint8_t)PB_SAVE_PLANE;
        plane_ctl_ask_save(false);
        return;
    }
    if (pb.starting) {
        pb.starting = false;
        show_steps();
    }
}

bool pb_answer(plane_req_op_t op, plane_st_t st, const plane_file_res_t *file)
{
    if (op == PLANE_REQ_BATCH_READ) {
        took_batch(st, file);
        return true;
    }
    if (op == PLANE_REQ_BATCH_SAVE
        || (op == PLANE_REQ_SAVE && pb.saving == (uint8_t)PB_SAVE_PLANE)) {
        saved(op, st);
        return true;
    }
    return false;
}

/* ------------------------------------------------------ the configuration */

bool pb_asks_maker(void)
{
    const plane_row_t *r = row_now();
    return rows()->writes && r->maker == (uint8_t)PLANE_MAKER_NONE
           && !r->ident.known && !servo_ident_named(r->servo);
}

/** @brief The axis a position without one starts with: the last one learned
 *         on this plane, else the setting's. */
static uint8_t axis_guess(const plane_t *p)
{
    uint8_t axis = (uint8_t)settings_get_int(SET_NOD_AXIS);
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        axis = p->pos[k].learned.known ? p->pos[k].learned.axis : axis;
    }
    return axis;
}

/** @brief The family a run asks for: the one a person chose, else read. */
static uint8_t family_of(const plane_row_t *r)
{
    return (r->maker != (uint8_t)PLANE_MAKER_NONE && !r->ident.known)
               ? (uint8_t)(r->maker - 1u) : SERVO_RUN_FAMILY_READ;
}

/** @brief RUDDER AUTO's part: the goals, the axis and the first move. */
static bool cfg_rauto(servo_run_cfg_t *c, const plane_t *p, plane_key_t key)
{
    plane_goals_t g;
    const plane_learned_t *l = &p->pos[key].learned;
    if (!plane_goals(p, plane_group(key), &g)) {
        return false;
    }
    if (!plane_rauto_targets(p, key, c->goal_deg)) {
        /* Which end is up is known after the first move alone:
         * servo_run_answer_move() puts them in their order. */
        c->goal_deg[0] = (float)g.throw_ddeg[PLANE_THROW_UP] / 10.0f;
        c->goal_deg[1] = (float)g.throw_ddeg[PLANE_THROW_DOWN] / 10.0f;
    }
    uint8_t order[3];
    servo_ident_order(p->pos[key].servo, order);
    const plane_row_t *r = &rows()->row[key];
    const uint8_t fam = r->ident.known ? r->ident.family
                        : (r->maker != (uint8_t)PLANE_MAKER_NONE)
                            ? (uint8_t)(r->maker - 1u) : order[0];
    /* A Hitec servo has no pulse registers to hold a reserve. */
    c->reserve_pct = (fam == 0u) ? g.reserve_pct : 0u;
    c->tol_deg = (float)g.tol_ddeg / 10.0f;
    c->length_mm = (float)g.length_mm;
    c->angle = (servo_run_angle_t){
        .own = true, .src = (uint8_t)SERVO_ANGLE_NODE,
        .axis = l->known ? l->axis : axis_guess(p),
        .neg = l->known && l->neg,
    };
    c->ask_move = true;
    return true;
}

/** @brief The configuration of the step's run.  @return false for one it
 *         cannot be made for: a READY row says why. */
static bool make_cfg(servo_run_cfg_t *c, bool center)
{
    const plane_t *p = plane_ctl_plane();
    const plane_key_t key = pb.b.key;
    const plane_row_t *r = row_now();
    memset(c, 0, sizeof(*c));
    c->port = (uint8_t)plane_batch_port(&pb.b);
    memcpy(c->servo_id, p->pos[key].servo, sizeof(c->servo_id));
    if (center) {
        c->kind = SERVO_RUN_CENTER;
        return true;
    }
    if (pb_asks_maker()) {
        return false;
    }
    if (p->run == (uint8_t)PLANE_RUN_TEST) {
        c->kind = SERVO_RUN_TEST;
        c->supply_mv = (uint16_t)(p->pos[key].supply_dv * 100u);
        c->hv = c->supply_mv > 6000u;
        return true;
    }
    c->family = family_of(r);
    c->compare = rows()->writes;
    if (c->compare && r->ident.known) {
        c->want = r->ident;
    }
    if (p->run == (uint8_t)PLANE_RUN_LIMIT_RUN) {
        c->kind = SERVO_RUN_LIMIT;
        c->program = rows()->writes;
        return true;
    }
    c->kind = SERVO_RUN_RAUTO;
    return cfg_rauto(c, p, key);
}

/** @brief The configuration goes; what it stands in for comes back in the
 *         next frames. */
static void drop_cfg(void)
{
    if (pb.set) {
        servo_run_release();
        pb.set = false;
    }
    ui_hold_reset(&pb.hold);
}

/** @brief Whether the step has a run, and that run is a CENTER. */
static bool wants(bool *center)
{
    const plane_step_t s = step();
    *center = s == PLANE_STEP_CENTER || s == PLANE_STEP_CENTERING;
    return *center || s == PLANE_STEP_READY || s == PLANE_STEP_RUNNING;
}

/** @brief The configuration went under the run: an error's end. */
static void run_lost(void)
{
    memset(&pb.res, 0, sizeof(pb.res));
    pb.res.verdict = SERVO_RUN_V_ABORTED;
    pb.res.code = SERVO_RUN_C_LEFT;
    pb.have = true;
    pb.ask = false;
    if (step() == PLANE_STEP_CENTERING) {
        (void)plane_batch_centered(&pb.b, PLANE_ENDED_ERROR);
    } else {
        (void)plane_batch_done(&pb.b, PLANE_ENDED_ERROR, "");
        owe_save();
    }
}

/** @brief The step's configuration in force; another one's goes first. */
static void cfg_tick(void)
{
    bool center = false;
    const bool want = pb.on && wants(&center);
    if (pb.set && (!want || pb.set_key != pb.b.key || !servo_run_own()
                   || (pb.set_kind == (uint8_t)SERVO_RUN_CENTER) != center)) {
        drop_cfg();
    }
    if (pb_driven() && !pb.set && !pb.chain) {
        run_lost();
        return;
    }
    if (!want || pb.set || servo_run_own()) {
        return;
    }
    servo_run_cfg_t c;
    pb.set_err = (uint8_t)SERVO_RUN_CFG_OK;
    if (!make_cfg(&c, center)) {
        return;
    }
    pb.set_err = (uint8_t)servo_run_configure(&c);
    if (pb.set_err == (uint8_t)SERVO_RUN_CFG_OK) {
        pb.set = true;
        pb.ran = false;
        pb.set_key = pb.b.key;
        pb.set_kind = (uint8_t)c.kind;
    }
}

/* ---------------------------------------------------------- the READY rows */

/** @brief A row more. */
static pb_check_t *check(const char *label, const char *why, bool bad)
{
    static pb_check_t past;
    pb_check_t *r = (pb.rows < PB_ROWS) ? &pb.row[pb.rows++] : &past;
    memset(r, 0, sizeof(*r));
    r->label = label;
    (void)snprintf(r->why, sizeof(r->why), "%s", (why != NULL) ? why : "");
    r->bad = bad;
    return r;
}

/** @brief The goals of the position's group as "20.0° / 12.0°". */
static void goals_row(void)
{
    const plane_t *p = plane_ctl_plane();
    plane_goals_t g;
    if (plane_goals(p, plane_group(pb.b.key), &g)) {
        pb_check_t *r = check(TR(PL_ANGLES_ONE), NULL, false);
        (void)snprintf(r->value, sizeof(r->value), "%.1f° / %.1f°",
                       (double)g.throw_ddeg[0] / 10.0,
                       (double)g.throw_ddeg[1] / 10.0);
    } else {
        pb_check_t *r = check(TR(PL_ANGLES_ONE), TR(PB_NO_GOALS), true);
        (void)snprintf(r->value, sizeof(r->value), "%s", TR(PB_T_NOT_SET));
    }
}

/** @brief The card's row: a result that is not on it keeps the next hold
 *         back. */
static void card_row(void)
{
    const char *why = !plane_ctl_mounted()                  ? TR(PL_NO_CARD)
                      : pb.failed != (uint8_t)PLANE_ST_OK
                          ? pl_store_text((plane_st_t)pb.failed)
                          : NULL;
    const bool busy = pb.owed || pb.saving != (uint8_t)PB_SAVE_NONE;
    pb_check_t *r = check(TR(PB_L_CARD), why != NULL ? why
                                         : busy ? TR(PB_WRITING) : NULL,
                          why != NULL || busy);
    (void)snprintf(r->value, sizeof(r->value), "%s",
                   !plane_ctl_mounted() ? TR(PB_T_NO_CARD)
                   : why != NULL        ? TR(PB_T_NOT_SAVED)
                   : busy               ? TR(PB_T_WRITING)
                                        : TR(SET_SAVED));
}

/** @brief What servo_run.h says keeps the start back, and its warnings. */
static void run_rows(void)
{
    servo_run_why_t w[SERVO_RUN_WHY_MAX];
    const size_t all = servo_run_blocked(w, SERVO_RUN_WHY_MAX);
    const size_t n = (all < SERVO_RUN_WHY_MAX) ? all : SERVO_RUN_WHY_MAX;
    for (size_t i = 0u; i < n; ++i) {
        if (w[i].by_start
            || (w[i].why == TR(RA_NO_ZERO) && servo_run_zero())) {
            continue;           /* the run takes its own at PULSE CENTER */
        }
        pb_check_t *r = check(w[i].part[0] != '\0' ? w[i].part : "RUN",
                              w[i].why, !w[i].warn);
        r->warn = w[i].warn;
        (void)ready_tag(w[i].why, r->value, sizeof(r->value));
    }
}

/** @brief READY's rows for the step now. */
static void rows_tick(void)
{
    bool center = false;
    pb.rows = 0u;
    if (!wants(&center) || pb_driven()) {
        return;
    }
    char buf[8];
    pb_check_t *r = check(TR(PL_PORT), NULL, false);
    (void)snprintf(r->value, sizeof(r->value), "%s",
                   pl_port_text(plane_ctl_plane(), plane_batch_port(&pb.b),
                                buf, sizeof(buf)));
    card_row();
    if (!center && pb.run == (uint8_t)PLANE_RUN_RUDDER_AUTO) {
        goals_row();
    }
    if (!center && pb_asks_maker()) {
        r = check(TR(PB_L_MAKER), TR(PB_MAKER_WHY), true);
        (void)snprintf(r->value, sizeof(r->value), "%s", TR(PB_T_CHOOSE));
    }
    if (pb.set) {
        run_rows();
        if (!center && pb.st.angle) {
            r = check(TR(RDY_ANGLE), NULL, false);
            (void)snprintf(r->value, sizeof(r->value), "%.1f°",
                           (double)pb.st.angle_deg);
        }
    } else if (pb.set_err != (uint8_t)SERVO_RUN_CFG_OK) {
        r = check("RUN", (pb.set_err == (uint8_t)SERVO_RUN_CFG_ARMED
                          || pb.set_err == (uint8_t)SERVO_RUN_CFG_BUSY)
                             ? TR(PB_BUSY) : TR(PB_HELD), true);
        (void)snprintf(r->value, sizeof(r->value), TR(PB_T_REFUSED),
                       (unsigned)pb.set_err);
    }
}

bool pb_ready(void)
{
    if (!pb.set || pb.rows == 0u || pb_driven()) {
        return false;
    }
    for (uint8_t i = 0u; i < pb.rows; ++i) {
        if (pb.row[i].bad) {
            return false;
        }
    }
    return true;
}

/* ------------------------------------------------------------- the results */

/** @brief The figures of the run into the position's row. */
static void fill_row(void)
{
    plane_row_t *w = row_now();
    const servo_run_result_t *r = &pb.res;
    const plane_t *p = plane_ctl_plane();
    const uint8_t maker = w->maker;
    const servo_ident_t ident = r->ident.known ? r->ident : w->ident;
    memset(w, 0, sizeof(*w));
    memcpy(w->servo, p->pos[pb.b.key].servo, sizeof(w->servo));
    w->maker = maker;
    w->ident = ident;
    w->port = (uint8_t)plane_batch_port(&pb.b);
    w->code = (uint16_t)r->code;
    w->goals_known = p->run == (uint8_t)PLANE_RUN_RUDDER_AUTO
                     && plane_goals(p, plane_group(pb.b.key), &w->goals);
    w->throws = r->values.throws;
    w->ends = r->values.ends;
    for (unsigned k = 0u; k < 2u; ++k) {
        const float deg = pb.up_neg ? -r->values.throw_deg[k]
                                    : r->values.throw_deg[k];
        w->throw_ddeg[k] = (int16_t)(w->throws ? lroundf(deg * 10.0f) : 0);
        w->end_us[k] = w->ends ? r->values.end_us[k] : 0u;
    }
    w->idle = r->values.quiet;
    w->idle_ma = r->values.quiet_ma;
    w->peak_ma = r->values.peak_ma;
    if (r->files == SERVO_RUN_F_WRITTEN) {
        (void)snprintf(w->run, sizeof(w->run), "%s", r->csv);
    }
}

/** @brief How a verdict counts in the batch. */
static plane_ended_t ended_as(const servo_run_result_t *r)
{
    switch (r->verdict) {
    case SERVO_RUN_V_PASS:
    case SERVO_RUN_V_FREE:
    case SERVO_RUN_V_FOUND:
        return PLANE_ENDED_PASS;
    case SERVO_RUN_V_UNSEEN:
    case SERVO_RUN_V_FAIL:
        return PLANE_ENDED_FAIL;
    case SERVO_RUN_V_STOPPED:
        return (pb.move != (uint8_t)PLANE_MOVE_OK) ? PLANE_ENDED_MOVE
                                                   : PLANE_ENDED_STOP;
    default:
        return PLANE_ENDED_ERROR;
    }
}

/** @brief The run is over: its end to the steps, the rows and the card. */
static void take_result(void)
{
    if (!servo_run_result(&pb.res)) {
        return;
    }
    pb.have = true;
    pb.ran = false;
    pb.ask = false;
    const plane_ended_t e = ended_as(&pb.res);
    if (step() == PLANE_STEP_CENTERING) {
        pb.chain = plane_batch_centered(&pb.b, e);
        pb.chain_s = 0.0f;
        drop_cfg();
        return;
    }
    fill_row();
    ui_name_cut((e == PLANE_ENDED_MOVE) ? pb_move_text(pb.move) : pb.res.why,
                45, pb.said[pb.b.key], PB_SAID);
    (void)plane_batch_done(&pb.b, e, row_now()->run);
    drop_cfg();
    owe_save();
}

/* ---------------------------------------------------------------- the asks */

/** @brief The axis a first move went about: the one that moved more. */
static uint8_t moved_axis(const servo_move_seen_t *m)
{
    return (fabsf(m->raw_deg[1]) > fabsf(m->raw_deg[0])) ? 1u : 0u;
}

/** @brief The run ends on its first move, nothing written.  @param why A
 *         plane_move_t or PB_MOVE_TURNED. */
static void move_ends(uint8_t why)
{
    pb.move = why;
    pb.ask = false;
    (void)servo_run_answer(SERVO_ASK_MOVE, false);
}

/** @brief The run goes on with the throws in their order. */
static void move_goes_on(void)
{
    const plane_t *p = plane_ctl_plane();
    float deg[2] = { 0.0f, 0.0f };
    pb.ask = false;
    if (!plane_rauto_targets(p, pb.b.key, deg)
        || !servo_run_answer_move(deg)) {
        move_ends((uint8_t)PLANE_MOVE_UNKNOWN);
        return;
    }
    /* The move went toward 2000us: up there where 1000us gives down. */
    const bool up = p->pos[pb.b.key].learned.at_1000us
                    == (uint8_t)PLANE_THROW_DOWN;
    pb.up_neg = (pb.asked.move.deg > 0.0f) != up;
}

/** @brief The first move is measured: held against the pair, or a person is
 *         asked. */
static void move_seen(void)
{
    const servo_move_seen_t *m = &pb.asked.move;
    const uint8_t axis = moved_axis(m);
    if (!m->axes || !(fabsf(m->raw_deg[axis]) >= PLANE_MOVE_MIN_DEG)) {
        move_ends((uint8_t)PLANE_MOVE_SMALL);
        return;
    }
    const plane_move_t c = plane_move_check(plane_ctl_plane(), pb.b.key, axis,
                                            m->raw_deg[axis], false);
    if (c == PLANE_MOVE_OK) {
        move_goes_on();
    } else if (c == PLANE_MOVE_UNKNOWN) {
        pb.ask = true;
    } else {
        move_ends((uint8_t)c);
    }
}

void pb_way(unsigned went)
{
    if (!pb.ask || pb.asked.kind != SERVO_ASK_MOVE) {
        return;
    }
    const uint8_t axis = moved_axis(&pb.asked.move);
    plane_learned_t l;
    if (!plane_learn(axis, pb.asked.move.raw_deg[axis], false, went, &l)
        || plane_set_learned(plane_ctl_edit(), pb.b.key, &l) != PLANE_OK) {
        move_ends((uint8_t)PLANE_MOVE_SMALL);
        return;
    }
    plane_ctl_edited();
    if (axis != (uint8_t)settings_get_int(SET_NOD_AXIS)) {
        move_ends(PB_MOVE_TURNED);      /* the run reads the other axis */
        return;
    }
    move_goes_on();
}

void pb_other(bool take)
{
    if (pb.ask && pb.asked.kind == SERVO_ASK_SERVO) {
        pb.ask = false;
        (void)servo_run_answer(SERVO_ASK_SERVO, take);
    }
}

/** @brief An ask of the run's. */
static void ask_tick(void)
{
    const servo_ask_kind_t had = pb.ask ? pb.asked.kind : SERVO_ASK_NONE;
    if (!servo_run_ask(&pb.asked)) {
        pb.ask = false;
        return;
    }
    if (pb.asked.kind == SERVO_ASK_SERVO) {
        pb.ask = true;
    } else if (had != SERVO_ASK_MOVE) {
        move_seen();
    }
}

/* --------------------------------------------------------------- the frame */

/** @brief CENTERING's next port: started once it is ready, on the hold of
 *         the first; not in time, it waits for a hold of its own. */
static void chain_tick(float dt_s)
{
    if (!pb.chain) {
        return;
    }
    pb.chain_s += dt_s;
    if (pb.set) {
        bool ready = true;
        servo_run_why_t w[SERVO_RUN_WHY_MAX];
        const size_t n = servo_run_blocked(w, SERVO_RUN_WHY_MAX);
        for (size_t i = 0u; i < n && i < SERVO_RUN_WHY_MAX; ++i) {
            ready = ready && (w[i].by_start || w[i].warn);
        }
        if (ready && servo_run_center_next() == SERVO_RUN_GO) {
            pb.chain = false;
            pb.ran = true;
            return;
        }
        if (!ready && pb.chain_s * 1000.0f < (float)PB_NEXT_MS) {
            return;
        }
    } else if (pb.chain_s * 1000.0f < (float)PB_NEXT_MS) {
        return;
    }
    pb.chain = false;
    pb.have = false;
    (void)plane_batch_centered(&pb.b, PLANE_ENDED_STOP);
}

/** @brief The hold's 2s are complete: the step's run starts. */
static void fire(void)
{
    const servo_run_start_t r = servo_run_start(&pb.hold);
    if (r != SERVO_RUN_GO) {
        servo_run_result_t res;
        const bool have = servo_run_result(&res);
        ui_action_refused((have && res.why[0] != '\0') ? res.why
                                                       : TR(PB_BUSY));
        return;
    }
    pb.move = (uint8_t)PLANE_MOVE_OK;
    pb.have = false;
    pb.ran = true;
    if (step() == PLANE_STEP_CENTER) {
        (void)plane_batch_center(&pb.b);
        return;
    }
    const uint8_t was = plane_ctl_plane()->pos[pb.b.key].state;
    (void)plane_batch_go(&pb.b);
    if (was != (uint8_t)PLANE_OPEN) {
        owe_save();             /* the result it had is gone */
    }
}

/** @brief FNV-1a over @p n bytes. */
static uint32_t mix(uint32_t h, const void *p, size_t n)
{
    const uint8_t *b = (const uint8_t *)p;
    for (size_t i = 0u; i < n; ++i) {
        h = (h ^ b[i]) * 16777619u;
    }
    return h;
}

uint32_t pb_signature(void)
{
    const uint32_t part[] = {
        pb.b.step, (uint32_t)pb.b.key, pb.run, pb.writes ? 1u : 0u, pb.file,
        pb.starting ? 1u : 0u, pb.beat, pb.st.step, pb.st.steps,
        (uint32_t)pb.st.state, pb.ask ? 1u + (uint32_t)pb.asked.kind : 0u,
        pb.ask ? pb.asked.left_ms / 1000u : 0u, pb.plug, pb.failed,
        pb.saving, pb.have ? 1u : 0u, pb.b.node_off ? 1u : 0u, pb.move,
        pb_ready() ? 1u : 0u, plane_batch_waiting(&pb.b),
    };
    uint32_t h = mix(2166136261u, part, sizeof(part));
    h = mix(h, pb.st.phase, strlen(pb.st.phase));
    for (uint8_t i = 0u; i < pb.rows; ++i) {
        h = mix(h, pb.row[i].value, strlen(pb.row[i].value));
        h = mix(h, pb.row[i].why, strlen(pb.row[i].why));
    }
    /* The hold's fade and its flash move with every frame. */
    const float held = pb.hold.down ? pb.hold.held_s : -1.0f;
    h = mix(h, &held, sizeof(held));
    return mix(h, &pb.hold.flash_ms, sizeof(pb.hold.flash_ms));
}

void pb_tick(float dt_s)
{
    save_tick();
    if (!pb.on) {
        return;
    }
    pb.beat_s += dt_s;
    if (pb.beat_s >= 0.2f) {
        pb.beat_s = 0.0f;
        pb.beat += pb_driven() ? 1u : 0u;
    }
    cfg_tick();
    servo_run_tick(dt_s);
    servo_run_status(&pb.st);
    if (step() == PLANE_STEP_PLUG && pb.plug == 0u) {
        const unsigned own = plane_ctl_plane()->pos[pb.b.key].port;
        pb.plug = (uint8_t)((own != 0u && own <= pb.b.ports) ? own : 1u);
    }
    chain_tick(dt_s);
    rows_tick();
    if (pb.ran && pb_driven()) {
        if (pb.st.state == SERVO_RUN_ST_ASKING) {
            ask_tick();
        } else {
            pb.ask = false;
        }
        const bool none = pb.st.state == SERVO_RUN_ST_IDLE;
        if (pb.st.state == SERVO_RUN_ST_DONE || none) {
            take_result();
        }
    }
    if (pb.hold.down && !pb_ready()) {
        (void)ui_hold_left(&pb.hold);
    }
    ui_hold_flash_step(&pb.hold, dt_s);
    if (ui_hold_tick(&pb.hold, dt_s)) {
        fire();
    }
}

/* --------------------------------------------------------------- the person */

bool pb_press(void)
{
    if (!pb_ready()) {
        for (uint8_t i = 0u; i < pb.rows; ++i) {
            if (pb.row[i].bad) {
                ui_action_refused(pb.row[i].why);
                break;
            }
        }
        return false;
    }
    const bool center = step() == PLANE_STEP_CENTER;
    /* READY's warning names the voltage of a servo past 6.0V. */
    servo_run_press(&pb.hold, center ? TX_PB_HINT_CENTER : TX_PB_HINT_GO,
                    plane_ctl_plane()->pos[pb.b.key].supply_dv > 60u);
    return true;
}

bool pb_stop(void)
{
    if (!pb_driven()) {
        return false;
    }
    if (pb.chain) {             /* between two ports: nothing is driven */
        pb.chain = false;
        pb.have = false;
        (void)plane_batch_centered(&pb.b, PLANE_ENDED_STOP);
    }
    (void)servo_run_stop();
    return true;
}

void pb_cancel(void)
{
    (void)ui_hold_left(&pb.hold);
    if (pb.on) {
        servo_run_cancel();
    }
}

void pb_close(void)
{
    if (!pb.on) {
        return;
    }
    (void)pb_stop();
    drop_cfg();
    pb.on = false;
    pb.ask = false;
    plane_batch_close(&pb.b);
    if (plane_ctl_dirty()) {        /* a direction learned in the run */
        owe_save();
    }
    save_tick();
}

/** @brief A new step: what the last one showed goes. */
static void moved_on(void)
{
    pb.have = false;
    pb.move = (uint8_t)PLANE_MOVE_OK;
    ui_hold_reset(&pb.hold);
    pb.plug = 0u;
}

void pb_repeat(void)
{
    const bool ok = (step() == PLANE_STEP_LOOK)
                        ? plane_batch_look_again(&pb.b)
                        : plane_batch_to(&pb.b, pb.b.key);
    if (ok) {
        moved_on();
    }
}

void pb_skip(void)
{
    if (plane_batch_skip(&pb.b)) {
        owe_save();
        moved_on();
    }
}

void pb_go_on(void)
{
    bool ok = false;
    switch (step()) {
    case PLANE_STEP_LOOK:   ok = plane_batch_look_on(&pb.b); break;
    case PLANE_STEP_PLUG:   ok = plane_batch_plugged(&pb.b, pb.plug); break;
    case PLANE_STEP_SIDE:   ok = plane_batch_laid(&pb.b); break;
    case PLANE_STEP_RESULT: ok = plane_batch_next(&pb.b); break;
    default:                break;
    }
    if (ok) {
        moved_on();
    }
}

void pb_to(plane_key_t key)
{
    if (pb_driven()) {
        ui_action_refused(TR(PB_BUSY));
    } else if (plane_batch_to(&pb.b, key)) {
        moved_on();
    } else {
        ui_action_refused(pb.b.all ? TR(PB_CENTER_FIRST) : TR(PB_NOT_IN));
    }
}

void pb_maker(uint8_t maker)
{
    if (step() == PLANE_STEP_READY && maker < (uint8_t)PLANE_MAKERS) {
        row_now()->maker = maker;
        owe_save();
    }
}

void pb_forget(void)
{
    if (step() == PLANE_STEP_RESULT
        && plane_set_learned(plane_ctl_edit(), pb.b.key, NULL) == PLANE_OK) {
        owe_save();
        pb_repeat();
    }
}
