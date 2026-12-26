/**
 * @file
 * @brief What a configuration of servo_run.h asks before a write
 *        (servo_ask.h), the family read from the servo, and the servo as a
 *        run left it.
 *
 * The family.  With SERVO_RUN_FAMILY_READ a run connects as the first of
 * servo_ident_order(), and while no servo answers as the next.  Without a
 * supply the bench switches only a Hitec D series servo is among the next
 * ones: a KST servo takes a written value from its next power-up, and a
 * classic Hitec servo enters programming at power-up alone.
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "hinge.h"
#include "run_info.h"
#include "servo_id.h"
#include "servo_limrun.h"
#include "ui_text.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"

/**
 * @brief servo_ident_order() for the label as it is read: a person may type
 *        an id in lower case.
 * @param c the configuration, its id taken by servo_run_configure()
 * @param order receives the three families
 */
static void order_of(const servo_run_cfg_t *c, uint8_t order[3])
{
    servo_id_t id;
    servo_ident_order(servo_id_parse(c->servo_id, &id) ? id.text : "", order);
}

uint8_t svs_run_family_first(const servo_run_cfg_t *c)
{
    if (c->family != SERVO_RUN_FAMILY_READ) {
        return c->family;
    }
    uint8_t order[3];
    order_of(c, order);
    return order[0];
}

void svs_run_asks(const servo_run_cfg_t *c, servo_ask_cfg_t *a)
{
    memset(a, 0, sizeof(*a));
    if (c == NULL) {
        return;
    }
    a->move    = c->ask_move;
    a->compare = c->compare;
    a->want    = c->want;
    if (c->family != SERVO_RUN_FAMILY_READ) {
        return;
    }
    const bool switched = nr_on() || lim_fixed_supply() || lim_pd_feeds();
    uint8_t order[3];
    order_of(c, order);
    for (unsigned i = 1; i < 3u; ++i) {
        if (switched || order[i] == (uint8_t)SERVO_LIMRUN_FAM_HITEC_D) {
            a->more[a->more_n++] = order[i];
        }
    }
}

const char *svs_run_warn_family(void)
{
    static char text[176];
    const servo_run_cfg_t *c = svs_run_cfg();
    if (c == NULL || c->kind != SERVO_RUN_LIMIT
        || c->family != SERVO_RUN_FAMILY_READ) {
        return NULL;
    }
    servo_ask_cfg_t a;
    svs_run_asks(c, &a);
    unsigned need[2] = { 0u, 0u };
    for (unsigned i = 0; i < a.more_n; ++i) {
        uint16_t p[3];
        if (!servo_limrun_family_pulses(a.more[i], p)
            || (s.min_us * 10u <= p[SERVO_LIMRUN_P_LOWER]
                && s.max_us * 10u >= p[SERVO_LIMRUN_P_UPPER])) {
            continue;
        }
        const unsigned lo = p[SERVO_LIMRUN_P_LOWER] / 10u;
        const unsigned hi = p[SERVO_LIMRUN_P_UPPER] / 10u;
        need[0] = need[1] == 0u || lo < need[0] ? lo : need[0];
        need[1] = hi > need[1] ? hi : need[1];
    }
    if (need[1] == 0u) {
        return NULL;
    }
    (void)snprintf(text, sizeof(text), TR(SV_RUN_WARN_FAMILY), need[0],
                   need[1]);
    return text;
}

/**
 * @brief The ask that waits in the run of @p kind.
 * @param kind the run
 * @return its state; NULL for a run without asks and one not under way
 */
static const servo_ask_t *waiting(servo_run_kind_t kind)
{
    const servo_ask_t *a = kind == SERVO_RUN_RAUTO   ? &s.ra.run.ask
                           : kind == SERVO_RUN_LIMIT ? &s.lim.ask : NULL;
    return a != NULL && svs_run_going(kind)
                   && a->kind != (uint8_t)SERVO_ASK_NONE
               ? a : NULL;
}

bool svs_asks_servo(void)
{
    return (servo_limrun_running(&s.lim)
            && (s.lim.phase == SERVO_LIMRUN_PH_ASK_SERVO
                || s.lim.phase == SERVO_LIMRUN_PH_ASK_END))
           || (servo_rauto_running(&s.ra.run)
               && s.ra.run.phase == SERVO_RAUTO_PH_ASK_SERVO);
}

bool servo_run_ask(servo_run_ask_t *out)
{
    const servo_ask_t *a = waiting(servo_run_kind());
    if (out != NULL) {
        memset(out, 0, sizeof(*out));
        if (a != NULL) {
            const uint32_t gone = test_now() - a->from_ms;
            out->kind    = (servo_ask_kind_t)a->kind;
            out->left_ms = out->kind == SERVO_ASK_END
                               ? servo_limrun_ask_left(&s.lim, test_now())
                           : gone < SERVO_ASK_MS ? SERVO_ASK_MS - gone : 0u;
            out->move    = a->seen;
            out->diff    = a->diff;
            out->is      = a->is;
        }
    }
    return a != NULL;
}

bool servo_run_answer(servo_ask_kind_t kind, bool go_on)
{
    const servo_run_kind_t run = servo_run_kind();
    if (waiting(run) == NULL) {
        return false;
    }
    return run == SERVO_RUN_RAUTO ? rauto_answer(kind, go_on)
                                  : lim_answer(kind, go_on);
}

bool servo_run_answer_move(const float goal_deg[2])
{
    const servo_run_kind_t run = servo_run_kind();
    const servo_ask_t *a = waiting(run);
    if (a == NULL || a->kind != (uint8_t)SERVO_ASK_MOVE) {
        return false;
    }
    if (run == SERVO_RUN_RAUTO) {
        const float center = a->deg0;
        if (!servo_rauto_retarget(&s.ra.run, goal_deg)) {
            return false;
        }
        rudder_zero_by(center);
    }
    return servo_run_answer(SERVO_ASK_MOVE, true);
}

float servo_run_node_tilt(void)
{
    const servo_grav_t g = svs_grav_now();
    if (g.state != (uint8_t)SERVO_GRAV_OK) {
        return g.state == (uint8_t)SERVO_GRAV_NONE ? -1.0f : 90.0f;
    }
    const float up = fabsf(g.g[2]);
    return acosf(up < 1.0f ? up : 1.0f) * 180.0f / 3.14159265f;
}

bool servo_run_about_line(uint8_t axis, float off_deg, const float room[2])
{
    const servo_run_cfg_t *c = svs_run_cfg();
    servo_ask_t *a = &s.ra.run.ask;
    const servo_grav_t *g = a->seen.grav;
    float turn[2];
    if (waiting(SERVO_RUN_RAUTO) == NULL || c == NULL || !c->angle.own
        || c->angle.src != (uint8_t)SERVO_ANGLE_NODE || axis > 1u
        || s.ra.run.phase != SERVO_RAUTO_PH_ASK_MOVE || s.ra.lined
        || g[0].state != (uint8_t)SERVO_GRAV_OK
        || g[1].state != (uint8_t)SERVO_GRAV_OK
        || !hinge_about(g[0].g, off_deg, &turn[0])
        || !hinge_about(g[1].g, off_deg, &turn[1])
        || !servo_line_set(&s.nod_line, off_deg, g[0].g, s.nod_neg)) {
        return false;
    }
    s.ra.lined = true;
    const float deg = hinge_wrap_deg(turn[1] - turn[0]);
    (void)servo_ask_line(a, s.nod_neg ? -deg : deg);
    const float as_read[2] = { s.nod_neg ? -room[1] : room[0],
                               s.nod_neg ? -room[0] : room[1] };
    (void)servo_rauto_room(&s.ra.run, as_read);
    /* The angle on show is the axis' until the next reading. */
    s.enc_valid = false;
    rudder_zero_at(0.0f);
    servo_rauto_cfg_t *r = &s.ra.run.cfg;
    (void)servo_angle_name(SERVO_ANGLE_NODE, axis, s.nod_neg, r->source,
                           sizeof(r->source));
    (void)snprintf(r->line, sizeof(r->line), "%.1f",
                   (double)(off_deg - 90.0f * (float)axis));
    run_info_line(r->info, sizeof(r->info), r->source, r->line);
    return true;
}
