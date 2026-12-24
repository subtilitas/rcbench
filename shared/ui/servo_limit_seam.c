/**
 * @file servo_limit_seam.c
 * @brief The programmer a SERVO screen limit run's sessions go to: the KST
 *        and Chaservo programmer (kst_panel.h) or the Hitec programmer
 *        (hitec_panel_run.h), by the run's SERVO (servo_pick.c).
 *
 * A run -- the limit run (servo_limrun.h) or AUTO on RUDDER
 * (servo_rudder_auto.h) -- asks for CONNECT, a write of its two travel
 * values, KST's pulse write and LEAVE; servo_limit_panel.c and
 * servo_rudder_auto_panel.c do what it asks through the functions here,
 * which pick the seam by the run's family and hand back the servo read in
 * the limit run's terms.  A Hitec servo states no
 * pulses: its NEUTRAL and full-travel pulses are the family's model
 * (servo_limrun_family_pulses()), and its DIRECTION reading CCW stands in
 * the run's REVERSION.
 *
 * KST, Chaservo and Hitec are names or trademarks of their owners; they
 * are used here only to say which servos the run works with.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>

#include "hitec_panel.h"
#include "hitec_panel_run.h"
#include "hitec_reg.h"
#include "kst_panel.h"
#include "prog5v_box.h"
#include "servo_active.h"
#include "servo_limrun.h"
#include "servo_limrun_base.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_int.h"
#include "servo_run_int.h"

/** @brief The servo the last run started read, or read back, last. */
static servo_ident_t s_ident;

/** @brief The values before a failed run whose RESTORE is open. */
static servo_limrun_base_t s_base;
/** @brief The id of the servo they are of; "" where the run had none. */
static char s_base_id[SERVO_ID_SIZE];
/** @brief A run's values that are back in their servo. */
typedef struct {
    uint32_t count;             /**< which end it is, 0 none            */
    char     id[SERVO_ID_SIZE]; /**< whose                              */
    uint16_t value[2];          /**< what they were                     */
} back_t;
/** @brief The last ones closed: servo_run_put_back()'s. */
static back_t s_back;
/** @brief Ends so far. */
static uint32_t s_back_n;
/** @brief The run's first read, with what s_base gave it; ok false before. */
static servo_limrun_servo_t s_first;
/** @brief What the last run left in the servo. */
static servo_run_held_t s_held;

uint8_t lim_family_now(void)
{
    return servo_limrun_running(&s.lim) ? s.lim.cfg.family : lim_family();
}

/**
 * @brief The sessions of a run of @p fam go to the Hitec programmer.
 * @param fam servo_limrun_family_t
 * @return true for a Hitec family
 */
static bool hitec(uint8_t fam)
{
    return fam != SERVO_LIMRUN_FAM_KST;
}

/**
 * @brief The Hitec series of a run of @p fam.
 * @param fam servo_limrun_family_t, a Hitec one
 * @return hitec_family_t: HITEC_D or HITEC_CLASSIC
 */
static uint8_t series_of(uint8_t fam)
{
    return fam == SERVO_LIMRUN_FAM_HITEC_D ? (uint8_t)HITEC_D
                                           : (uint8_t)HITEC_CLASSIC;
}

bool lim_seam_ready(uint8_t fam)
{
    return hitec(fam) ? hitec_panel_run_ready() : kst_panel_run_ready();
}

void lim_seam_fresh(void)
{
    memset(&s_ident, 0, sizeof(s_ident));
}

void lim_seam_begin(uint8_t fam)
{
    memset(&s_first, 0, sizeof(s_first));
    memset(&s_held, 0, sizeof(s_held));
    if (hitec(fam)) {
        hitec_panel_run_begin();
    } else {
        kst_panel_run_begin();
    }
}

void lim_seam_turn(uint8_t *had, uint8_t fam)
{
    if (*had == fam) {
        return;
    }
    lim_seam_end(*had);
    lim_seam_begin(fam);
    *had = fam;
}

void lim_seam_ident(servo_ident_t *out)
{
    *out = s_ident;
}

const char *lim_seam_supply_why(void)
{
    /* The carrier's input low: the session's PROG 5V would not come.  On
     * a node port the node's rail feeds the session: its 5.00V instead. */
    return nr_on() ? nr_rail_5v_why() : prog5v_box_input_why();
}

bool lim_seam_connect(uint8_t fam, uint16_t mv, uint16_t ma, bool probe)
{
    if (lim_seam_supply_why() != NULL) {
        return false;
    }
    /* The session's supply is the run's, with or without a PD mini: the
     * programmer's own, loaded from SET_SERVO_PROG_V when its page opened,
     * never reaches a run. */
    bool taken;
    if (hitec(fam)) {
        hitec_panel_run_probe(probe);
        taken = hitec_panel_run_connect(series_of(fam), true, mv, ma)
                == HITEC_PROG_MSG_NONE;
        hitec_panel_run_probe(false);
    } else {
        kst_panel_run_probe(probe);
        taken = kst_panel_run_connect(true, mv, ma) == KST_PROG_MSG_NONE;
        kst_panel_run_probe(false);
    }
    return taken;
}

bool lim_seam_write(uint8_t fam, const uint16_t v[2])
{
    s_ident.range = false;          /* until the read-back */
    return hitec(fam) ? hitec_panel_run_write(v[0], v[1]) == HITEC_PROG_MSG_NONE
                   : kst_panel_run_write(v[0], v[1]) == KST_PROG_MSG_NONE;
}

bool lim_seam_pulses(uint8_t fam, const uint16_t p[2])
{
    s_ident.range = false;
    /* A Hitec servo has no pulse registers; the run never asks for them
     * with a Hitec family (servo_limrun_start()). */
    return !hitec(fam) && kst_panel_run_pulses(p[0], p[1]) == KST_PROG_MSG_NONE;
}

bool lim_seam_leave(uint8_t fam)
{
    return hitec(fam) ? hitec_panel_run_leave() == HITEC_PROG_MSG_NONE
                   : kst_panel_run_leave() == KST_PROG_MSG_NONE;
}

bool lim_seam_leaving(uint8_t fam)
{
    if (hitec(fam)) {
        const hitec_prog_state_t st = hitec_prog_state(hitec_panel_model());
        return st == HITEC_PROG_LEAVING || st == HITEC_PROG_RELEASING;
    }
    return kst_prog_state(kst_panel_model()) == KST_PROG_LEAVING;
}

bool lim_seam_holds(uint8_t fam)
{
    /* On a servo node port the guard of the run names what cut the session:
     * the link, the tunnel or the node (snr_watch()). */
    return nr_on() || (hitec(fam) ? hitec_panel_holds_port()
                                  : kst_panel_holds_port());
}

bool lim_seam_poll(uint8_t fam, bool *ok)
{
    if (hitec(fam)) {
        const hitec_panel_run_t r = hitec_panel_run_poll();
        *ok = r == HITEC_PANEL_RUN_OK;
        return r == HITEC_PANEL_RUN_OK || r == HITEC_PANEL_RUN_FAILED;
    }
    const kst_panel_run_t r = kst_panel_run_poll();
    *ok = r == KST_PANEL_RUN_OK;
    return r == KST_PANEL_RUN_OK || r == KST_PANEL_RUN_FAILED;
}

bool lim_seam_no_servo(uint8_t fam)
{
    return hitec(fam) ? hitec_panel_run_no_servo() : kst_panel_run_no_servo();
}

/**
 * @brief The model and the serial number a Hitec servo tells: the model's
 *        name, a D series one not known by name its number; the serial
 *        number of a classic one.
 * @param id receives both
 */
static void hitec_ident(servo_ident_t *id)
{
    const hitec_prog_t *p = hitec_panel_model();
    const hitec_model_t *m = hitec_prog_model(p);
    const hitec_image_t *img = hitec_prog_servo(p);
    if (m == NULL || img == NULL) {
        return;
    }
    const char *name = hitec_model_name(m->model);
    if (name[0] != '\0') {
        snprintf(id->model, sizeof(id->model), "%s", name);
    } else if (m->number != 0u) {
        snprintf(id->model, sizeof(id->model), "D %u", (unsigned)m->number);
    } else {
        snprintf(id->model, sizeof(id->model), "%s", m->name);
    }
    hitec_value_t v;
    if (hitec_param_get(img, m->layout, HITEC_P_C_SERIAL, &v)
        == HITEC_GET_OK) {
        snprintf(id->unit, sizeof(id->unit), "%07lu",
                 (unsigned long)v.value % 10000000uL);
    }
}

/**
 * @brief The Hitec half of lim_seam_servo().
 * @param fam servo_limrun_family_t, a Hitec one
 * @param sv receives the servo
 * @return sv->ok: a servo of the run's series whose end points edit
 */
static bool hitec_servo(uint8_t fam, servo_limrun_servo_t *sv)
{
    hitec_run_servo_t h;
    const uint8_t series = series_of(fam);
    const bool read = hitec_panel_run_servo(&h);
    sv->angle[0] = h.value[0];
    sv->angle[1] = h.value[1];
    sv->lo_raw = h.lo;
    sv->hi_raw = h.hi;
    /* DIRECTION CCW in REVERSION's place: every session reads it the
     * same, and the report names the classic cells by it. */
    sv->reversion = !h.cw;
    sv->type = h.series;
    sv->mid = h.mid;
    (void)servo_limrun_family_pulses(fam, sv->pulse_dus);
    sv->ok = read && h.series == series;
    hitec_ident(&sv->ident);
    return sv->ok;
}

/** @brief The values kept are closed: a run on the servo passed, or it holds
 *         them again.  One that holds more travel than them is not told:
 *         RUDDER AUTO may have given it that.
 *  @param sv The servo as read; NULL after a pass. */
static void put_back(const servo_limrun_servo_t *sv)
{
    if (sv != NULL && (sv->angle[0] != s_base.value[0]
                       || sv->angle[1] != s_base.value[1])) {
        return;
    }
    s_back.count = ++s_back_n;
    memcpy(s_back.id, s_base_id, sizeof(s_back.id));
    memcpy(s_back.value, s_base.value, sizeof(s_back.value));
}

/**
 * @brief The servo the programmer holds now.
 * @param fam its family  @param sv receives it
 * @return whether it is there and reads
 */
static bool held_now(uint8_t fam, servo_limrun_servo_t *sv)
{
    memset(sv, 0, sizeof(*sv));
    if (hitec(fam)) {
        (void)hitec_servo(fam, sv);
    } else {
        unsigned type_no = 0u;
        sv->ok = kst_panel_run_servo(sv->angle, &sv->lo_raw, &sv->hi_raw,
                                     &sv->reversion, &type_no, sv->pulse_dus);
        sv->type = type_no;
    }
    if (sv->ok) {
        sv->ident.family = fam;
    }
    return sv->ok;
}

bool lim_seam_servo(uint8_t fam, servo_limrun_servo_t *sv)
{
    (void)held_now(fam, sv);
    if (sv->ok) {
        servo_ident_t *id = &sv->ident;
        id->known     = true;
        id->family    = fam;
        id->range     = true;
        id->value[0]  = sv->angle[0];
        id->value[1]  = sv->angle[1];
        id->reversion = sv->reversion;
        if (!hitec(fam)) {
            memcpy(id->pulse_dus, sv->pulse_dus, sizeof(id->pulse_dus));
            id->drive = sv->type != 0u ? 2u : 1u;
        }
        s_ident = *id;
        if (!s_first.ok) {
            /* Before the run's first write: the programmer still holds the
             * servo of the last one. */
            const bool on = s_base.on;
            servo_limrun_base_give(&s_base, sv,
                                   kst_prog_run_matches(kst_panel_model()));
            if (on && !s_base.on) {
                put_back(sv);
            }
            s_first = *sv;
        }
    }
    return sv->ok;
}

/** @brief Whether the programmer says that RESTORE is done.
 *  @param fam the servo's family  @return true then */
static bool said_restored(uint8_t fam)
{
    if (!hitec(fam)) {
        return kst_prog_message(kst_panel_model())->id
               == (uint8_t)KST_PROG_MSG_RESTORED;
    }
    const uint8_t id = hitec_prog_message(hitec_panel_model())->id;
    return id == (uint8_t)HITEC_PROG_MSG_RESTORED
           || id == (uint8_t)HITEC_PROG_MSG_BACKUP_RESTORED;
}

void lim_seam_follow(void)
{
    servo_limrun_servo_t sv;
    if (s_base.on && said_restored(s_base.family)
        && held_now(s_base.family, &sv)
        && servo_limrun_base_back(&s_base, &sv,
                                  kst_prog_run_matches(kst_panel_model()))) {
        put_back(&sv);
    }
}

uint32_t servo_run_put_back(char id[SERVO_ID_SIZE], uint16_t value[2])
{
    memcpy(id, s_back.id, sizeof(s_back.id));
    memcpy(value, s_back.value, sizeof(s_back.value));
    return s_back.count;
}

bool lim_seam_found(uint16_t value[2])
{
    value[0] = s_first.angle[0];
    value[1] = s_first.angle[1];
    return s_first.ok;
}

void lim_seam_result(const servo_limrun_base_run_t *e)
{
    if (!s_first.ok) {
        return;
    }
    const bool on = s_base.on;
    servo_limrun_base_end(&s_base, &s_first, e);
    if (on && !s_base.on) {
        put_back(NULL);
    } else if (e->restore && s_first.base[0] == 0u) {
        /* The values kept are of this run from now on. */
        snprintf(s_base_id, sizeof(s_base_id), "%s", servo_active_id());
        s_back.count = 0u;
    }
    s_held.on = s_base.on && (e->restore || s_first.base[0] != 0u);
    s_held.family = s_base.family;
    for (unsigned k = 0u; k < 2u; ++k) {
        s_held.was[k] = s_base.value[k];
        s_held.now[k] = e->left[k];
    }
    snprintf(s_held.backup, sizeof(s_held.backup), "%s", s_base.backup);
}

void svs_held_pulses(servo_run_held_t *h, bool changed, const uint16_t was[3],
                     const uint16_t now[3])
{
    h->pulses = changed;
    h->pulse_was[0] = was[SERVO_LIMRUN_P_LOWER] / 10u;
    h->pulse_was[1] = was[SERVO_LIMRUN_P_UPPER] / 10u;
    h->pulse_now[0] = now[SERVO_LIMRUN_P_LOWER] / 10u;
    h->pulse_now[1] = now[SERVO_LIMRUN_P_UPPER] / 10u;
}

void lim_seam_held(servo_run_held_t *out)
{
    *out = s_held;
}

const char *lim_seam_backup(uint8_t fam)
{
    return hitec(fam) ? hitec_panel_run_backup() : kst_panel_run_backup();
}

const char *lim_seam_backup_kept(uint8_t fam)
{
    if (hitec(fam)) {
        /* The Hitec seam keeps the model's file as soon as one is saved. */
        return hitec_panel_run_backup();
    }
    const char *f = kst_panel_run_backup();
    const kst_prog_t *m = kst_panel_model();
    if ((f == NULL || f[0] == '\0') && kst_prog_backed_up(m)) {
        f = kst_prog_backup_name(m);
    }
    return f;
}

void lim_seam_end(uint8_t fam)
{
    if (hitec(fam)) {
        hitec_panel_run_end();
    } else {
        kst_panel_run_end();
    }
}

void lim_seam_close_pages(void)
{
    if (kst_panel_is_open() && !kst_panel_holds_port()) {
        kst_panel_close();
    }
    if (hitec_panel_is_open() && !hitec_panel_holds_port()) {
        hitec_panel_close();
    }
}

bool servo_screen_limit_pulses(void)
{
    return s.lim_pulses;
}

const char *servo_screen_limit_blocked(void)
{
    return lim_blocked();
}

bool servo_screen_limit_prog(void)
{
    return s.lim_prog;
}
