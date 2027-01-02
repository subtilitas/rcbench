/**
 * @file
 * @brief The batch's driver: the frame, the run's asks and its end tied to
 *        the steps, and what a person's taps do.  See plane_batch_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_end_ask.h"
#include "servo_limrun.h"
#include "plane_batch_int.h"
#include "plane_sum_int.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gfx_key.h"
#include "hinge.h"
#include "settings.h"


pb_t pb;

plane_step_t pb_step(void) { return (plane_step_t)pb.b.step; }

plane_row_t *pb_row_now(void)
{
    return &plane_ctl_batch()->row[(pb.b.key < PLANE_KEYS) ? pb.b.key : 0u];
}

bool pb_driven(void)
{
    return pb_step() == PLANE_STEP_CENTERING
           || pb_step() == PLANE_STEP_FINING
           || pb_step() == PLANE_STEP_RUNNING;
}

bool pb_center_one(void)
{
    return !pb.b.all || plane_batch_waiting(&pb.b) == 1u;
}

bool plane_screen_batch_driven(void) { return pb.on && pb_driven(); }

void pb_run_lost(void)
{
    memset(&pb.res, 0, sizeof(pb.res));
    pb.res.verdict = SERVO_RUN_V_ABORTED;
    pb.res.code = SERVO_RUN_C_LEFT;
    pb.have = true;
    pb.ask = false;
    pb.way_new = false;         /* no PASS: the answer goes with the run */
    if (pb_step() == PLANE_STEP_CENTERING) {
        (void)plane_batch_centered(&pb.b, PLANE_ENDED_ERROR);
    } else if (pb_step() == PLANE_STEP_FINING) {
        pb_fine_over(PLANE_ENDED_ERROR);
    } else {
        pb_row_now()->code = (uint16_t)SERVO_RUN_C_LEFT;
        (void)plane_batch_done(&pb.b, PLANE_ENDED_ERROR, "");
        pb_owe_save();
    }
}

/* ------------------------------------------------------------- the results */

/**
 * @brief Why the run ended, as the number the batch's file keeps.
 * @param r the run's result
 * @return a PLANE_WHY_*, or the run's own code
 */
static uint16_t why_of(const servo_run_result_t *r)
{
    switch (pb.move) {
    case PLANE_MOVE_OK:        break;
    case PLANE_MOVE_AXIS:      return PLANE_WHY_MOVE_AXIS;
    case PLANE_MOVE_DIRECTION: return PLANE_WHY_MOVE_WAY;
    case PLANE_MOVE_STEEP:     return PLANE_WHY_HINGE_STEEP;
    case PLANE_MOVE_ASKEW_NODE: return PLANE_WHY_NODE_ASKEW;
    case PB_MOVE_NO_LINE:      return PLANE_WHY_NO_LINE;
    default:                   return PLANE_WHY_MOVE_SMALL;
    }
    if (r->verdict == SERVO_RUN_V_FOUND
        && (r->values.at_center[0] || r->values.at_center[1])) {
        /* A search alone ends with its finding: this one is no end. */
        return (uint16_t)SERVO_RUN_C_AT_CENTER;
    }
    if (r->code == SERVO_RUN_C_ROOM) {
        return PLANE_WHY_HINGE_STEEP;
    }
    if (pb.steep_s > 0.0f
        && (r->code == SERVO_RUN_C_ANGLE_SILENT
            || r->code == SERVO_RUN_C_ANGLE_GAPS
            || r->code == SERVO_RUN_C_ANGLE_LOST)) {
        return PLANE_WHY_HINGE_STEEP;   /* the node answers, without one */
    }
    return (r->verdict == SERVO_RUN_V_UNSEEN) ? (uint16_t)PLANE_WHY_NO_MOVE
                                              : (uint16_t)r->code;
}

/** @brief The values still to be put back into the servo: those before the
 *         first failed run, until a run that sets the servo passes or a run
 *         finds them in it.  AUTOMATIC TEST and SEARCH ONLY set nothing.
 *  @param row The row, its @c restore from before.  @param r The run. */
static void left_behind(plane_row_t *row, const servo_run_result_t *r)
{
    /* Exactly: RUDDER AUTO may have given the servo more travel. */
    const bool back = r->read && r->found[0] == row->restore[0]
                      && r->found[1] == row->restore[1];
    /* LIMIT RUN passes with SEARCH+PROG alone, a search has a finding. */
    const bool sets = plane_ctl_plane()->run != (uint8_t)PLANE_RUN_TEST;
    if ((sets && r->verdict == SERVO_RUN_V_PASS) || back) {
        memset(row->restore, 0, sizeof(row->restore));
    }
    if (r->held.on && row->restore[0] == 0u && row->restore[1] == 0u) {
        memcpy(row->restore, r->held.was, sizeof(row->restore));
    }
}

bool pb_put_back(void)
{
    bool any = false;
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        plane_row_t *r = &plane_ctl_batch()->row[k];
        if ((r->restore[0] != 0u || r->restore[1] != 0u)
            && servo_run_put_back(r->servo, r->restore)) {
            memset(r->restore, 0, sizeof(r->restore));
            any = true;
        }
        const uint16_t was = r->center_was_dus;
        if (was != 0u && abs((int)servo_run_center_back(r->servo) - (int)was)
                             <= SERVO_FINE_SAME_DUS) {
            /* RESTORE brought back the center from before FINE CENTER. */
            r->center_was_dus = 0u;
            r->center = (uint8_t)PLANE_CENTER_NONE;
            r->ident.pulse_dus[SERVO_LIMRUN_P_NEUTRAL] = was;
            any = true;
        }
    }
    return any;
}

/** @brief The figures of the run into the position's row. */
static void fill_row(void)
{
    plane_row_t *row = pb_row_now();
    const servo_run_result_t *r = &pb.res;
    const plane_t *p = plane_ctl_plane();
    const uint8_t maker = row->maker;
    /* A search that found no answer is of no servo read before. */
    const bool unread = p->run == (uint8_t)PLANE_RUN_LIMIT_RUN && !r->read
                        && r->values.ends;
    const servo_ident_t ident = r->ident.known || unread ? r->ident
                                                         : row->ident;
    const uint16_t restore[2] = { row->restore[0], row->restore[1] };
    const uint8_t center = row->center;
    const uint16_t was = row->center_was_dus;
    memset(row, 0, sizeof(*row));
    /* RUDDER AUTO's new travel turned a servo whose NEUTRAL is off PULSE
     * CENTER away from straight: REPEAT opens FINE CENTER again. */
    row->center = r->code == SERVO_RUN_C_VERIFY
                          && center == (uint8_t)PLANE_CENTER_SET
                      ? (uint8_t)PLANE_CENTER_NONE : center;
    row->center_was_dus = was;
    memcpy(row->restore, restore, sizeof(row->restore));
    left_behind(row, r);
    memcpy(row->servo, p->pos[pb.b.key].servo, sizeof(row->servo));
    row->maker = maker;
    row->ident = ident;
    row->port = (uint8_t)plane_batch_port(&pb.b);
    row->code = why_of(r);
    row->goals_known = p->run == (uint8_t)PLANE_RUN_RUDDER_AUTO
                     && plane_goals(p, plane_group(pb.b.key), &row->goals);
    row->throws = r->values.throws;
    row->line = row->throws && pb.line;
    row->line_ddeg = (int16_t)(row->line ? lroundf(pb.off_deg * 10.0f) : 0);
    const unsigned low = pb_way_now()->at_1000us;
    row->way = (uint8_t)(pb_way_now()->known ? 1u + low : 0u);
    row->ends = r->values.ends;
    row->bound = (uint8_t)(row->ends ? 1u + (r->values.bound[0] ? 1u : 0u)
                                       + (r->values.bound[1] ? 2u : 0u)
                                 : 0u);
    for (unsigned k = 0u; k < 2u; ++k) {
        /* The run gives both as turns from the zero; up and left count
         * positive in the file. */
        const unsigned way = (k == 0u) ? low : 1u - low;
        const float deg = (way == (unsigned)PLANE_THROW_UP)
                              ? r->values.throw_deg[k]
                              : -r->values.throw_deg[k];
        row->throw_ddeg[k] = (int16_t)(row->throws ? lroundf(deg * 10.0f) : 0);
        row->end_us[k] = row->ends ? r->values.end_us[k] : 0u;
        row->bind_us[k] = row->ends ? r->values.bind_us[k] : 0u;
        row->free_ma[k] = row->ends ? r->values.free_ma[k] : 0u;
        row->left_pct[k] = r->values.left_pct[k];
    }
    row->no_angles = r->values.no_angles;
    if (r->values.linkage.known) {
        row->used_pct[0] = r->values.linkage.side_pct[0];
        row->used_pct[1] = r->values.linkage.side_pct[1];
        row->arm_x10 = (uint8_t)r->values.linkage.arm.x10;
        row->horn_x10 = (uint8_t)r->values.linkage.horn.x10;
    }
    if (p->run == (uint8_t)PLANE_RUN_TEST) {
        row->travel_ms = r->values.travel_ms;
        row->hold_ma = r->values.hold_ma;
        const plane_pos_t *pos = plane_pos(p, pb.b.key);
        row->supply_dv = pos != NULL ? pos->supply_dv : 0u;
    }
    row->own = pb_on_node();
    row->idle = r->values.quiet;
    row->idle_ma = r->values.quiet_ma;
    row->peak_ma = r->values.peak_ma;
    if (r->files == SERVO_RUN_F_WRITTEN) {
        (void)snprintf(row->run, sizeof(row->run), "%s", r->csv);
    }
}

/**
 * @brief How a verdict counts in the batch.
 * @param r the run's result
 * @return how the batch counts it
 */
static plane_ended_t ended_as(const servo_run_result_t *r)
{
    switch (r->verdict) {
    case SERVO_RUN_V_PASS:
        return PLANE_ENDED_PASS;
    case SERVO_RUN_V_FREE:
    case SERVO_RUN_V_FOUND:
        /* CENTER and SEARCH+PROG pass; a search alone has a finding. */
        if (pb_step() == PLANE_STEP_CENTERING
            || pb_step() == PLANE_STEP_FINING || plane_ctl_batch()->writes) {
            return PLANE_ENDED_PASS;
        }
        return (r->verdict == SERVO_RUN_V_FREE) ? PLANE_ENDED_FREE
                                                : PLANE_ENDED_BINDS;
    case SERVO_RUN_V_UNSEEN:
    case SERVO_RUN_V_FAIL:
        /* Kept back before a write, as by the first move itself. */
        return r->code == SERVO_RUN_C_ROOM ? PLANE_ENDED_MOVE
                                           : PLANE_ENDED_FAIL;
    case SERVO_RUN_V_STOPPED:
        return (pb.move != (uint8_t)PLANE_MOVE_OK) ? PLANE_ENDED_MOVE
                                                   : PLANE_ENDED_STOP;
    default:
        return PLANE_ENDED_ERROR;
    }
}

const plane_learned_t *pb_way_now(void)
{
    static const plane_learned_t none;
    return pb.way_new           ? &pb.way
           : pb.b.key < PLANE_KEYS ? &plane_ctl_plane()->pos[pb.b.key].learned
                                   : &none;
}

/**
 * @brief What a person said of the direction stays only with a PASS: a run
 *         that ended otherwise asks again.
 * @param passed whether the run ended with a PASS
 */
static void way_settles(bool passed)
{
    if (pb.way_new && passed) {
        (void)plane_set_learned(plane_ctl_edit(), pb.b.key, &pb.way);
    }
    pb.way_new = false;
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
    if (pb_step() == PLANE_STEP_CENTERING) {
        pb.chain = plane_batch_centered(&pb.b, e);
        pb.chain_s = 0.0f;
        pb_drop_cfg();
        return;
    }
    if (pb_step() == PLANE_STEP_FINING) {
        pb_fine_over(e);
        pb_drop_cfg();
        return;
    }
    fill_row();
    way_settles(e == PLANE_ENDED_PASS);
    (void)plane_batch_done(&pb.b, e, pb_row_now()->run);
    if (pb.res.return_cut) {
        plane_batch_adrift(&pb.b);
    }
    pb_drop_cfg();
    pb.tell = true;
    pb_owe_save();
}

/* ---------------------------------------------------------------- the asks */

/** @brief The run ends on its first move, nothing written.  @param why A
 *         plane_move_t. */
static void move_ends(uint8_t why)
{
    pb.move = why;
    pb.ask = false;
    (void)servo_run_answer(SERVO_ASK_MOVE, false);
}

/** @brief The run goes on with the throws in their order. */
static void move_goes_on(void)
{
    plane_goals_t g;
    const plane_learned_t *l = pb_way_now();
    bool ok = l->known
              && plane_goals(plane_ctl_plane(), plane_group(pb.b.key), &g);
    pb.ask = false;
    if (ok) {
        const float deg[2] = { (float)g.throw_ddeg[l->at_1000us] / 10.0f,
                               (float)g.throw_ddeg[1u - l->at_1000us] / 10.0f };
        ok = servo_run_answer_move(deg);
    }
    if (!ok) {
        move_ends((uint8_t)PLANE_MOVE_UNKNOWN);
        return;
    }
}

/** @brief The node's face off level.  @param g gravity  @return 0° to 90° */
static float tilt_of(const servo_grav_t *g)
{
    const float up = fabsf(g->g[2]);
    return g->state == (uint8_t)SERVO_GRAV_OK
               ? acosf(up < 1.0f ? up : 1.0f) * 180.0f / 3.14159265f : 90.0f;
}

/** @brief The first move as gravity shows it, with the way the run has before
 *         it: the throws asked for with 5° to spare, or as far as the whole
 *         pulse range turns the surface at the first move's rate.  The run
 *         writes a pulse range of its own, which gives another rate: held
 *         against servo_run_about_line()'s room once the servo is read.
 *  @param m the move  @param out receives it  @return false without gravity */
static bool move_turn(const servo_move_seen_t *m, plane_turn_t *out)
{
    memset(out, 0, sizeof(*out));
    const servo_grav_t *g = m->grav;
    plane_goals_t goals;
    if (g[0].state == (uint8_t)SERVO_GRAV_NONE
        || g[1].state == (uint8_t)SERVO_GRAV_NONE
        || !plane_goals(plane_ctl_plane(), plane_group(pb.b.key), &goals)) {
        return false;
    }
    const float tilt[2] = { tilt_of(&g[0]), tilt_of(&g[1]) };
    out->tilt_deg = tilt[0] > tilt[1] ? tilt[0] : tilt[1];
    if (g[0].state != (uint8_t)SERVO_GRAV_OK
        || g[1].state != (uint8_t)SERVO_GRAV_OK) {
        return true;
    }
    hinge_line_t h;
    hinge_line(g[0].g, g[0].n, g[1].g, g[1].n, &h);
    out->line      = h.known;
    out->off_deg   = h.off_deg;
    out->up_deg    = h.up_deg;
    out->turn_deg  = h.turn_deg;
    out->chord_deg = h.chord_deg;
    const servo_run_profile_t p = pb_profile(plane_ctl_batch()->pulses);
    const uint16_t up = (uint16_t)(p.max_us - p.center_us);
    const uint16_t down = (uint16_t)(p.center_us - p.min_us);
    const uint16_t went = (uint16_t)(m->to_us - m->from_us);
    out->reach_deg = fabsf(h.turn_deg) * (float)(up > down ? up : down)
                     / (float)(went > 0u ? went : 1u);
    for (unsigned k = 0u; k < 2u; ++k) {
        const float goal = (float)goals.throw_ddeg[k] / 10.0f;
        if (goal + 5.0f > out->reach_deg) {
            out->reach_deg = goal + 5.0f;
        }
        const float miss = hinge_line_miss(&h, goal);
        const float pct = goal > 0.0f ? 100.0f * miss / goal : 0.0f;
        out->miss_pct = pct > out->miss_pct ? pct : out->miss_pct;
    }
    return true;
}

/** @brief The first move is measured: the run reads the angle about the hinge
 *         line it showed from here on, whether or not the position has a pair.
 *         The pair is held against it, or a person is asked. */
static void move_seen(void)
{
    plane_turn_t t;
    uint8_t axis = 0u;
    plane_move_t c = move_turn(&pb.asked.move, &t)
                         ? plane_move_axis(&t, &axis) : PLANE_MOVE_SMALL;
    if (c == PLANE_MOVE_OK) {
        c = plane_move_check(plane_ctl_plane(), pb.b.key, axis, t.turn_deg,
                             false);
    }
    if (c != PLANE_MOVE_OK && c != PLANE_MOVE_UNKNOWN) {
        move_ends((uint8_t)c);
        return;
    }
    float room[2];
    plane_turn_room(&t, room);
    if (!servo_run_about_line(axis, t.off_deg, room)) {
        move_ends(PB_MOVE_NO_LINE);
        return;
    }
    pb.set_axis = axis;
    pb.line = true;
    pb.off_deg = t.off_deg - 90.0f * (float)axis;
    pb.turn_deg = t.turn_deg;
    if (c == PLANE_MOVE_OK) {
        move_goes_on();
    } else {
        pb.ask = true;
    }
}

void pb_way(unsigned went)
{
    if (!pb.ask || pb.asked.kind != SERVO_ASK_MOVE) {
        return;
    }
    pb.way_new = plane_learn(pb.set_axis, pb.turn_deg, false, went, &pb.way);
    if (!pb.way_new) {
        move_ends((uint8_t)PLANE_MOVE_SMALL);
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
    if (pb.asked.kind == SERVO_ASK_SERVO
        || pb.asked.kind == SERVO_ASK_END) {
        pb.ask = true;              /* the end's: servo_end_ask.h */
    } else if (had != SERVO_ASK_MOVE) {
        move_seen();
    }
}

/* --------------------------------------------------------------- the frame */

/**
 * @brief CENTERING's next port: started once it is ready, on the hold of
 *         the first; not in time, it waits for a hold of its own.
 * @param dt_s the frame's time, s
 */
static void chain_tick(float dt_s)
{
    if (!pb.chain) {
        return;
    }
    /* A node's port goes back first; that ends by itself or by a STOP. */
    pb.chain_s = (pb_on_node() && !pb.set && servo_run_own())
                     ? 0.0f : pb.chain_s + dt_s;
    if (pb.set) {
        bool ready = true;
        servo_run_why_t w[SERVO_RUN_WHY_MAX];
        const size_t n = servo_run_blocked(w, SERVO_RUN_WHY_MAX);
        for (size_t i = 0u; i < n && i < SERVO_RUN_WHY_MAX; ++i) {
            ready = ready && (w[i].by_start || w[i].warn);
        }
        const servo_run_start_t r = ready ? servo_run_center_next()
                                          : SERVO_RUN_BUSY;
        if (r == SERVO_RUN_GO) {
            pb.chain = false;
            pb.ran = true;
            return;
        }
        if (r == SERVO_RUN_BUSY && pb.chain_s * 1000.0f < (float)PB_NEXT_MS) {
            return;
        }
    } else if (pb.chain_s * 1000.0f < (float)PB_NEXT_MS) {
        return;
    }
    pb.chain = false;
    memset(&pb.res, 0, sizeof(pb.res));
    pb.res.code = servo_run_row_cut();
    pb.have = pb.res.code != SERVO_RUN_C_NONE;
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
    pb.way_new = false;
    pb.have = false;
    pb.steep_s = 0.0f;
    pb.line = false;
    pb.ran = true;
    if (pb_step() == PLANE_STEP_CENTER) {
        pb.row_n = (uint8_t)plane_batch_waiting(&pb.b);
        (void)plane_batch_center(&pb.b);
        return;
    }
    if (pb_step() == PLANE_STEP_FINE) {
        pb_fine_began();
        (void)plane_batch_fining(&pb.b);
        return;
    }
    const uint8_t was = plane_ctl_plane()->pos[pb.b.key].state;
    (void)plane_batch_go(&pb.b);
    if (was != (uint8_t)PLANE_OPEN) {
        pb_owe_save();             /* the result it had is gone */
    }
}

/**
 * @brief A text into it.
 * @param h the hash so far
 * @param t the text
 * @return the hash over its bytes and a 0 behind them
 */
static uint32_t mix_text(uint32_t h, const char *t)
{
    return gfx_key_bytes(h, t, strlen(t) + 1u);
}

uint32_t pb_signature(void)
{
    const uint32_t part[] = {
        pb.b.step, (uint32_t)pb.b.key, pb.run, pb.writes ? 1u : 0u, pb.file,
        pb.starting ? 1u : 0u, pb.beat, pb.st.step, pb.st.steps,
        (uint32_t)pb.st.state, pb.ask ? 1u + (uint32_t)pb.asked.kind : 0u,
        pb.ask ? pb.asked.left_ms / 1000u : 0u, pb.plug, pb.failed,
        pb.saving, pb.have ? 1u : 0u, pb.b.node_off ? 1u : 0u, pb.move,
        pb_ready() ? 1u : 0u, plane_batch_waiting(&pb.b), pb.pulses,
        pb.only ? 1u : 0u, ps.view, ps.row, ea_signature(),
        pb.over ? 1u + (uint32_t)pb.fine.power : 0u,
    };
    uint32_t h = mix_text(GFX_KEY_SEED, pb.st.phase);
    h = gfx_key_words(h, part, sizeof(part) / sizeof(part[0]));
    for (uint8_t i = 0u; i < pb.rows; ++i) {
        h = mix_text(mix_text(h, pb.row[i].value), pb.row[i].why);
    }
    /* The hold's fade and its flash move with every frame. */
    h = gfx_key_word(h, pb.hold.down ? 1u + (uint32_t)(pb.hold.held_s * 1000.0f) : 0u);
    h = gfx_key_word(h, (uint32_t)pb.hold.flash_ms);
    return gfx_key_word(h, pf_signature(&pb.fine));
}

void pb_tick(float dt_s)
{
    pb_save_tick();
    if (!pb.on) {
        return;
    }
    if (pb_step() != PLANE_STEP_END) {
        ps_reset();                 /* the next END opens on SUMMARY */
    }
    pb.beat_s += dt_s;
    if (pb.beat_s >= 0.2f) {
        pb.beat_s = 0.0f;
        pb.beat += pb_driven() ? 1u : 0u;
    }
    if (pb_put_back()) {
        pb_owe_save();
    }
    pb_cfg_tick();
    servo_run_tick(dt_s);
    servo_run_status(&pb.st);
    if (pb_step() == PLANE_STEP_PLUG && pb.plug == 0u) {
        const unsigned own = plane_ctl_plane()->pos[pb.b.key].port;
        /* A servo without a port: the first one shown, as the guide says. */
        pb_plug_choose((own != 0u && own <= pb.b.ports)
                           ? own : pl_port_at(0u, pb.b.ports));
    }
    chain_tick(dt_s);
    pb_rows_tick();
    if (pb.ran && pb_driven()) {
        pb.steep_s = (pb_steep() && !pb.st.angle) ? 1.0f
                                                    : pb.steep_s - dt_s;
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
    pb_fine_tick(dt_s);
    /* A hold is for the voltages that stood there as it began. */
    if (pb.hold.down && (!pb_ready() || strcmp(pb.feed, pb.held) != 0)) {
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
    if (pb.only && pb_step() == PLANE_STEP_CENTER) {
        ui_action_refused(TR(PB_ONLY_WHICH));
        return false;
    }
    if (!pb_ready()) {
        for (uint8_t i = 0u; i < pb.rows; ++i) {
            if (pb.row[i].bad) {
                ui_action_refused(pb.row[i].why);
                break;
            }
        }
        return false;
    }
    const bool center = pb_step() == PLANE_STEP_CENTER;
    /* READY's warning names the voltage of a servo past 6.0V.  Another
     * voltage drops the configuration and with it the hold; that the press
     * stood on the warning is servo_run.h's own lock beside that. */
    memcpy(pb.held, pb.feed, sizeof(pb.held));
    servo_run_press(&pb.hold,
                    pb_step() == PLANE_STEP_FINE ? TX_PF_HINT_ON
                    : !center ? TX_PB_HINT_GO
                    : pb_center_one() ? TX_PF_HINT_ON : TX_PB_HINT_CENTER,
                    plane_ctl_plane()->pos[pb.b.key].supply_dv > PB_STD_DV);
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
    (void)ui_hold_left(&pb.fine.hold);
    ea_cancel();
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
    if (pb.ran && pb_step() == PLANE_STEP_RUNNING) {
        take_result();              /* on its way back it has a verdict */
    }
    if (pb_step() == PLANE_STEP_FINING) {
        pb_fine_over(PLANE_ENDED_STOP);
    }
    pb_drop_cfg();
    pb.on = false;
    pb.ask = false;
    pb.way_new = false;
    pb.fine.page = (uint8_t)PLANE_FINE_NONE;
    plane_batch_close(&pb.b);
    pb_save_tick();
}

void pb_plug_choose(unsigned port)
{
    pb.plug = (uint8_t)port;
    if (plane_batch_plug_opens(plane_ctl_batch(), plane_ctl_plane(), pb.b.key,
                               port)) {
        pb_owe_save();
    }
}

/** @brief A new step: what the last one showed goes. */
static void moved_on(void)
{
    pb.have = false;
    pb.move = (uint8_t)PLANE_MOVE_OK;
    ui_hold_reset(&pb.hold);
    pb_fine_began();
    pb.plug = 0u;
    pb.only = false;
}

void pb_repeat(void)
{
    const bool ok = (pb_step() == PLANE_STEP_LOOK)
                        ? plane_batch_look_again(&pb.b)
                        : plane_batch_to(&pb.b, pb.b.key);
    if (ok) {
        moved_on();
    }
}

void pb_skip(void)
{
    if (plane_batch_skip(&pb.b)) {
        pb_owe_save();
        moved_on();
    }
}

void pb_go_on(void)
{
    bool ok = false;
    uint16_t wired;
    switch (pb_step()) {
    case PLANE_STEP_LOOK:   ok = plane_batch_look_on(&pb.b); break;
    case PLANE_STEP_WIRE:
        wired = pb.b.due;
        ok = plane_batch_wired(&pb.b);
        if (ok) {                   /* and it is not asked again */
            plane_batch_as_drawn(plane_ctl_batch(), plane_ctl_plane(), wired);
            pb_owe_save();
        }
        break;
    case PLANE_STEP_PLUG:
        ok = plane_batch_plugged(&pb.b, pb.plug);
        if (ok) {                   /* known after a power loss too */
            plane_batch_plug_at(plane_ctl_batch(), plane_ctl_plane(),
                                pb.b.key, pb.plug);
            pb_owe_save();
        }
        break;
    case PLANE_STEP_SIDE:   ok = plane_batch_laid(&pb.b); break;
    case PLANE_STEP_RESULT:
    case PLANE_STEP_END:    ok = plane_batch_next(&pb.b); break;
    default:                break;
    }
    if (ok) {
        moved_on();
    }
}

void pb_only(void)
{
    pb.only = !pb.only;
}

void pb_to(plane_key_t key)
{
    if (pb_driven()) {
        ui_action_refused(TR(PB_BUSY));
    } else if (pb.only && pb_step() == PLANE_STEP_CENTER) {
        if (plane_batch_only(&pb.b, key)) {
            pb_owe_save();
            moved_on();
        } else {
            ui_action_refused(TR(PB_NOT_IN));
        }
    } else if (plane_batch_leave_out(&pb.b, key)) {
        pb_owe_save();
        moved_on();
    } else if (plane_batch_to(&pb.b, key)) {
        moved_on();
    } else {
        ui_action_refused(pb_step() == PLANE_STEP_WIRE ? TR(PB_WIRE_FIRST)
                          : pb.b.all                   ? TR(PB_CENTER_FIRST)
                                                       : TR(PB_NOT_IN));
    }
}

void pb_maker(uint8_t maker)
{
    if (pb_step() != PLANE_STEP_READY || maker >= (uint8_t)PLANE_MAKERS) {
        return;
    }
    pb_row_now()->maker = maker;
    pb_row_now()->code = 0u;
    pb_owe_save();
    if (maker == (uint8_t)PLANE_MAKER_OTHER) {
        pb_row_now()->code = (uint16_t)PLANE_WHY_NO_PROG;
        pb_skip();
        return;
    }
    pb_fine_want();             /* its FINE CENTER, now that it has one */
    if (pb.b.fine[pb.b.key] && plane_batch_to(&pb.b, pb.b.key)) {
        moved_on();
    }
}

void pb_forget(void)
{
    const bool ready = pb_step() == PLANE_STEP_READY;
    if ((ready || pb_step() == PLANE_STEP_RESULT)
        && plane_set_learned(plane_ctl_edit(), pb.b.key, NULL) == PLANE_OK) {
        /* A PASS by a direction nobody stands by is none. */
        if (plane_ctl_plane()->pos[pb.b.key].state == (uint8_t)PLANE_PASSED) {
            (void)plane_set_result(plane_ctl_edit(), pb.b.key, PLANE_OPEN,
                                   NULL);
            pb_row_now()->throws = false;
        }
        pb_owe_save();
        pb_drop_cfg();              /* its throws were in the old order */
        if (!ready) {
            pb_repeat();
        }
    }
}
