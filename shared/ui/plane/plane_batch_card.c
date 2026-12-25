/**
 * @file
 * @brief The batch and the card: its file and the plane's, one after the
 *        other after every result; RUNS' START and CONTINUE.  See
 *        plane_batch_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_batch_int.h"

#include <string.h>

/** @brief The rows of the batch before a new one, and the plane as it was:
 *         back in force when the new one's files are not written. */
static plane_batch_data_t s_old;
/** @brief See s_old. */
static plane_t s_was;


/** @brief A row takes along what s_old has of its servo.  One that s_old had
 *         nowhere comes without values to restore: whether the panel's record
 *         of it still holds is known only once the servo was read.
 *  @param k  The position.  @param id Its servo; "" for none. */
static void take_along(unsigned k, const char *id)
{
    (void)plane_batch_carry_one(&plane_ctl_batch()->row[k], &s_old, id);
}

/** @brief The rows of every position brought to the plane's state.  A servo
 *         that went to another position takes along what is its own. */
static void rows_follow(void)
{
    const plane_t *p = plane_ctl_plane();
    bool moved = false;
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        moved = moved || strcmp(plane_ctl_batch()->row[k].servo,
                                p->pos[k].servo) != 0;
    }
    if (moved) {    /* never while a new batch starts: its rows are new */
        s_old = *plane_ctl_batch();
    }
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        plane_row_t *r = &plane_ctl_batch()->row[k];
        const plane_pos_t *pos = &p->pos[k];
        if (strcmp(r->servo, pos->servo) != 0) {
            memset(r, 0, sizeof(*r));
            take_along(k, pos->servo);
        }
        r->state = pos->state;
    }
    plane_shape_t *s = &plane_ctl_batch()->shape;
    s->known = true;
    s->type = p->type;
    s->target = p->target;
    memcpy(s->count, p->count, sizeof(s->count));
}

/** @brief A result, a skip or a choice is to be on the card. */
void pb_owe_save(void)
{
    rows_follow();
    plane_ctl_edited();
    pb.owed = true;
    pb.owed_for = plane_ctl_held();
}

bool pb_unsaved(void)
{
    return pb.owed_for == plane_ctl_held()
           && (pb.owed || pb.failed != (uint8_t)PLANE_ST_OK);
}

/** @brief The next of the two files, one at a time. */
void pb_save_tick(void)
{
    if (pb.owed_for != plane_ctl_held()) {
        pb.owed = false;            /* another plane is held since */
        pb.saving = (uint8_t)PB_SAVE_NONE;
    }
    if (pb.owed && pb.saving == (uint8_t)PB_SAVE_NONE
        && pb.failed == (uint8_t)PLANE_ST_OK) {
        pb.owed = false;
        if (plane_ctl_batch()->number == 0u) {
            /* No batch yet, or none that reads: the plane alone. */
            pb.saving = (uint8_t)PB_SAVE_PLANE;
            plane_ctl_ask_save(pb.force);
        } else {
            pb.saving = (uint8_t)PB_SAVE_ROWS;
            plane_ctl_save_batch(pb.starting, pb.force);
        }
    }
}

void pb_save_again(void)
{
    if (pb.failed == (uint8_t)PLANE_ST_CHANGED) {
        pl_pop_open(PLANE_POP_CHANGED);     /* its hold writes over it */
        return;
    }
    (void)pb_save_plane(false);
}

bool pb_save_plane(bool force)
{
    if (!pb_unsaved()) {
        return false;
    }
    pb.failed = (uint8_t)PLANE_ST_OK;
    pb.owed = true;
    pb.force = force;
    pb.tell = true;
    return true;
}

void pb_leave(void)
{
    if (pb.failed != (uint8_t)PLANE_ST_OK) {
        pl_pop_open(PLANE_POP_UNSAVED);
        return;
    }
    pl_go(PLANE_PAGE_PLANE);
}

/**
 * @brief Why the card took no result, for a batch: what counts is that the
 *         last one is not kept.
 * @param st the card's answer
 * @return the text in the language in force
 */
static const char *lost_text(plane_st_t st)
{
    return (st == PLANE_ST_NO_CARD) ? TR(PB_LOST) : pl_store_text(st);
}

/** @brief The servos the bench cannot program, as a person said: skipped in
 *         a run that writes. */
static void skip_others(void)
{
    plane_t *p = plane_ctl_edit();
    bool any = false;
    for (unsigned k = 0u; k < PLANE_KEYS && plane_ctl_batch()->writes; ++k) {
        plane_row_t *r = &plane_ctl_batch()->row[k];
        if (r->maker == (uint8_t)PLANE_MAKER_OTHER
            && p->pos[k].state == (uint8_t)PLANE_OPEN
            && plane_set_result(p, (plane_key_t)k, PLANE_SKIPPED, NULL)
                   == PLANE_OK) {
            r->code = (uint16_t)PLANE_WHY_NO_PROG;
            any = true;
        }
    }
    if (any) {
        (void)plane_batch_open(&pb.b, p, pl_ports());
    }
}

/**
 * @brief The ports a person has to look at before anything is driven, kept in
 *         the batch until then: every one when the file that knew them is
 *         gone.
 * @param last the batch before: the ports its servos were plugged in at
 */
static void ask_wiring(const plane_batch_data_t *last)
{
    const bool lost = pb.file == (uint8_t)PB_FILE_MISSING
                      || pb.file == (uint8_t)PB_FILE_BAD;
    const uint16_t check = lost ? (uint16_t)((1u << pl_ports()) - 1u)
                                : plane_batch_replugged(plane_ctl_plane(),
                                                        last);
    plane_ctl_batch()->check = check;
    plane_batch_rewire(&pb.b, check);
}

/**
 * @brief Why the pulses hold START and CONTINUE back; NULL when they do
 *         not.
 * @param run the run, a plane_run_t
 * @return the reason in the language in force
 */
static const char *pulses_why(uint8_t run)
{
    return (pb.pulses >= (uint8_t)PLANE_PULSES_COUNT)
               ? TR(PB_PULSE_LOST) : pb_pulse_why(run, pb.pulses);
}

/**
 * @brief A new batch's number: the plane and the rows as the batch
 *         starts.
 * @param number the batch's number, 1 to PLANE_BATCH_LAST
 * @return false when the batch does not start; the plane is as it was
 */
static bool begin_new(unsigned number)
{
    plane_t *p = plane_ctl_edit();
    *p = s_was;
    if (plane_batch_start(&pb.b, p, (plane_run_t)pb.run, number,
                          pl_ports()) != PLANE_OK) {
        *p = s_was;
        return false;
    }
    memset(plane_ctl_batch(), 0, sizeof(*plane_ctl_batch()));
    plane_ctl_batch()->number = (uint16_t)number;
    plane_ctl_batch()->run = pb.run;
    plane_ctl_batch()->writes = pb.run == (uint8_t)PLANE_RUN_RUDDER_AUTO
                     || (pb.run == (uint8_t)PLANE_RUN_LIMIT_RUN && pb.writes);
    plane_ctl_batch()->pulses = pb.pulses;
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        take_along(k, p->pos[k].servo);
    }
    skip_others();
    ask_wiring(&s_old);
    pb_owe_save();
    return true;
}

void pb_start(void)
{
    const plane_t *p = plane_ctl_plane();
    const char *why = pb_run_why((plane_run_t)pb.run);
    if (pb.starting || pb.file == (uint8_t)PB_FILE_READING) {
        ui_action_refused(pb.starting ? TR(PB_WRITING) : TR(PL_READING));
        return;
    }
    if (why == NULL) {
        why = pulses_why(pb.run);
    }
    why = (why == NULL) ? pb_node_why() : why;
    if (why != NULL || !plane_ctl_mounted()) {
        ui_action_refused(why != NULL ? why : TR(PL_NO_CARD));
        return;
    }
    s_was = *p;
    s_old = *plane_ctl_batch();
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
    const char *why = pb.starting ? TR(PB_WRITING)
                                  : pb_run_why((plane_run_t)p->run);
    if (why == NULL && pb.file == (uint8_t)PB_FILE_MISSING) {
        why = pulses_why(p->run);   /* the file knew them */
    }
    why = (why == NULL) ? pb_node_why() : why;
    if (why != NULL || !plane_ctl_mounted()) {
        ui_action_refused(why != NULL ? why : TR(PL_NO_CARD));
        return;
    }
    const plane_err_t e = plane_batch_open(&pb.b, p, pl_ports());
    if (e != PLANE_OK) {
        ui_action_refused(TR(PB_NO_ONE));
        return;
    }
    pb.run = p->run;
    if (pb.file == (uint8_t)PB_FILE_MISSING) {
        memset(plane_ctl_batch(), 0, sizeof(*plane_ctl_batch()));
        plane_ctl_batch()->number = p->batch;
        plane_ctl_batch()->run = p->run;
        plane_ctl_batch()->writes = p->run == (uint8_t)PLANE_RUN_RUDDER_AUTO
                         || (p->run == (uint8_t)PLANE_RUN_LIMIT_RUN
                             && pb.writes);
        plane_ctl_batch()->pulses = pb.pulses;
        pb_owe_save();
    } else if (plane_batch_catch_up(p, plane_ctl_batch()) > 0u) {
        (void)plane_batch_open(&pb.b, p, pl_ports());
        pb_owe_save();
    }
    pb.pulses = plane_ctl_batch()->pulses;
    ask_wiring(plane_ctl_batch());
    rows_follow();
    show_steps();
}

void pb_open_runs(void)
{
    const plane_t *p = plane_ctl_plane();
    memset(&pb, 0, sizeof(pb));
    plane_batch_close(&pb.b);
    memset(plane_ctl_batch(), 0, sizeof(*plane_ctl_batch()));
    pb.run = (p->run != (uint8_t)PLANE_RUN_NONE)
                 ? p->run : (uint8_t)PLANE_RUN_RUDDER_AUTO;
    if (p->run != (uint8_t)PLANE_RUN_NONE) {
        pb.file = (uint8_t)PB_FILE_READING;
        plane_ctl_ask_batch(p->batch);
    }
    pl_go(PLANE_PAGE_RUNS);
}

/**
 * @brief The batch's file read.
 * @param st the card's answer
 * @param file how the file reads; NULL when it was not read
 */
static void took_batch(plane_st_t st, const plane_file_res_t *file)
{
    const plane_t *p = plane_ctl_plane();
    const uint8_t pulses = pb.pulses;
    pb.bad_st = (uint8_t)st;
    pb.pulses = (uint8_t)PLANE_PULSES_COUNT;    /* not known without it */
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
                      && plane_ctl_batch()->number == p->batch && plane_ctl_batch()->run == p->run;
    pb.file = (uint8_t)(same ? PB_FILE_READY : PB_FILE_BAD);
    if (same) {
        pb.writes = plane_ctl_batch()->writes;
        pb.pulses = pulses;
        if (pb_put_back()) {        /* on the SERVO screen since */
            (void)plane_batch_catch_up(plane_ctl_edit(), plane_ctl_batch());
            pb_owe_save();
        }
    } else {
        memset(plane_ctl_batch(), 0, sizeof(*plane_ctl_batch()));
    }
}

/**
 * @brief A save of a new batch failed: nothing of it stays.
 * @param st why; PLANE_ST_EXISTS takes the next number instead
 */
static void start_failed(plane_st_t st)
{
    const unsigned number = plane_ctl_batch()->number;
    if (st == PLANE_ST_EXISTS && number < PLANE_BATCH_LAST
        && begin_new(number + 1u)) {
        return;
    }
    plane_ctl_restore(&s_was);
    *plane_ctl_batch() = s_old;
    plane_batch_close(&pb.b);
    pb.starting = false;
    pb.owed = false;
    ui_router_set_alert(pl_store_text(st));
}

/**
 * @brief One of the two files answered.
 * @param op PLANE_REQ_BATCH_SAVE for the batch's file, which the plane's save
 *           follows; else the plane's
 * @param st the card's answer
 */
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
        pb.force = false;
        pb.leave_after = false;
        if (pb.on) {
            ui_router_set_alert(lost_text(st));
            pb.alert = ui_router_alert_number();
        }
        return;
    }
    if (op == PLANE_REQ_BATCH_SAVE) {
        pb.saving = (uint8_t)PB_SAVE_PLANE;
        plane_ctl_ask_save(pb.force);
        return;
    }
    pb.force = false;
    /* The refusal of the save before is over. */
    (void)ui_router_withdraw_alert(pb.alert);
    pb.alert = 0u;
    if (pb.starting) {
        pb.starting = false;
        show_steps();
    } else if (pb.on && pb.tell) {
        ui_router_set_success(TR(PB_RESULT_KEPT));
    }
    pb.tell = false;
    if (pb.leave_after) {
        pb.leave_after = false;
        pl_go(PLANE_PAGE_PLANE);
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
        /* Off the page the end of both is the plane's save. */
        const bool mine = pb.on || pb.starting
                          || (op == PLANE_REQ_BATCH_SAVE && st == PLANE_ST_OK);
        saved(op, st);
        return mine;
    }
    return false;
}

