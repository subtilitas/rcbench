/**
 * @file
 * @brief LIMIT RUN's gate and the rows of its READY card, one table for
 *        both: the checks lim_blocked() makes, in its order, and the row
 *        each check's text belongs to.
 *
 * The gate is a list of checks, each a part of what a run asks of the
 * bench (check()).  lim_blocked() is the first check's text that is not
 * NULL.  The card evaluates every check on its own and shows on a row the
 * first text that belongs to it (lim_row_of()), so every text of the gate
 * is on exactly one row, and a row turns green once its part is met.
 *
 * A text the ARM + START hold fixes itself reads `START SWITCHES IT ON` or
 * `START ARMS` behind the arrow on a SAFE bench (lim_seq_fixes()): RUDDER AUTO's
 * parts (rauto_seq_fixes()), and a servo rail under 3.0V that the supply
 * the hold switches on feeds -- the carrier's PROG 5V on its port, the PD
 * mini's output elsewhere.  Every other text is red and refuses the hold
 * (lim_hold_blocked()).  A PD mini whose output is off on a rail fed from
 * elsewhere stays the operator's: on a PROG PORT the gate names it, on
 * OUTPUTS the hold leaves it off.  On the carrier's port an input supply
 * the PD mini reads low (prog5v_box_input_why()) is the first check, red
 * on the supply row as `INPUT 5.1V < 15V`: M7 makes no 5V from it.
 * A red row shows its text's tag where the text is longer than the
 * row's 20 cells (ready_tag()): `NEEDS 850-2150us` for PULSE MIN and MAX
 * short of a Hitec model's travel.
 * Where a PD mini feeds the servo the supply row shows SUPPLY's SET A,
 * the run's current limit, after its voltage (`5.0V 2.00A`, `ON AT START
 * 2.00A`), and a tap there opens SET A's keypad (servo_run_supply.c).
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>

#include "kst_port.h"
#include "prog5v_box.h"
#include "prog_choice.h"
#include "prog_registry.h"
#include "sensors_rows.h"
#include "servo_angle_pick.h"
#include "servo_limrun.h"
#include "servo_node_target.h"
#include "settings.h"
#include "supply_screen.h"
#include "ui_setlist.h"
#include "ui_text.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_node_ready.h"
#include "servo_run_int.h"

/* ------------------------------------------------------------ the checks */

/** @brief The gate's checks, in lim_blocked()'s order. */
enum {
    LK_INPUT = 0,   /**< the carrier's port with its input supply low  */
    LK_SAFE_5V,     /**< not ARMED, on the carrier's port with 5V off   */
    LK_NOT_ARMED,   /**< not ARMED                                     */
    LK_TEST,        /**< the automatic test runs                       */
    LK_AUTO,        /**< RUDDER AUTO's run runs                        */
    LK_BUSY,        /**< a report still on its way to the card         */
    LK_TARGET,      /**< OUTPUTS with no SERVO PWM output bound        */
    LK_METER,       /**< the INA3221 channel watching the target       */
    LK_5V,          /**< the carrier's PROG 5V off                     */
    LK_RAIL,        /**< the servo rail under 3.0V or not read         */
    LK_PWM,         /**< the port's pulse off, or a session holding it */
    LK_CENTER,      /**< PULSE CENTER not between PULSE MIN and MAX    */
    LK_HITEC,       /**< a Hitec model's travel past PULSE MIN or MAX  */
    LK_PROG,        /**< the programmer, and the supply it switches    */
    LK_JOURNAL,     /**< CENTER, FINE CENTER: a write of the servo here cut
                         and not looked at since (servo_run_fine.c)     */
    LK_PD_5V,       /**< the PD mini's caps leave out the run's 5.0V
                         (servo_run_supply.c)                           */
    LK_WRITE,       /**< a configuration (servo_run.h) that programs, or
                         FINE CENTER, and no supply the bench switches
                         for it; the screen searches only and says so   */
    LK_HINGE,       /**< the angle node's hinge too steep              */
    LK_FIRST,       /**< a configuration's first move, and no angle    */
    LK_COUNT        /**< the count                                     */
};

/** @brief LK_HITEC's text and the pulses it was built from. */
typedef struct {
    char     why[72]; /**< the text, with the model's pulses in it */
    unsigned us[2];   /**< those pulses, us: the lower, the upper   */
} lk_hitec_t;

/** @brief The one instance. */
static lk_hitec_t s_hitec;

_Static_assert(LK_COUNT < (int)SERVO_RUN_WHY_MAX,
               "servo_run_blocked() holds every check and the target's");

/**
 * @brief Whether the angle source gives the angle a run reads (lim_step()).
 * @return true when the angle source gives the angle a run reads (lim_step())
 */
static bool lim_angle_read(void)
{
    return enc_on_now() && enc_shown()
           && (enc_wireless() || svs_told()->enc_held);
}

int lim_checks(void)
{
    return LK_COUNT;
}

const char *lim_check(int k)
{
    const svs_told_t *told = svs_told();
    if (nr_on()) {
        /* A node port: no carrier, PD mini or PORT PWM; the port, the
         * stream and the rail are the node's (servo_node_runs.c). */
        switch (k) {
        case LK_INPUT: case LK_SAFE_5V: case LK_5V: case LK_PWM:
        case LK_PD_5V:
            return NULL;
        case LK_TARGET:
            return nr_port_why();
        case LK_RAIL:
            return nr_rail_why();
        default:
            break;
        }
    }
    switch (k) {
    case LK_INPUT:
        return lim_fixed_supply() ? prog5v_box_input_why() : NULL;
    case LK_SAFE_5V:
        /* The rbmod carrier's port: the PROG 5V before ARM, as the port's
         * pulse comes on only with it and only in SAFE (lim_pwm_why()). */
        return (!value_live() && prog_choice_needs_5v())
                   ? ui_servo_str(SERVO_STR_START_PROG_5V) : NULL;
    case LK_NOT_ARMED:
        return !value_live() ? ui_servo_str(SERVO_STR_START_NOT_ARMED)
                             : NULL;
    case LK_TEST:
        return svs_test_running()
                   ? ui_servo_str(SERVO_STR_START_TEST_RUNS) : NULL;
    case LK_AUTO:
        return svs_rauto_running()
                   ? ui_servo_str(SERVO_STR_START_AUTO_RUNS) : NULL;
    case LK_BUSY:
        return svs_run_files_busy()
                   ? ui_servo_str(SERVO_STR_START_BUSY) : NULL;
    case LK_TARGET:
        /* The bench's own outputs: a SERVO PWM output bound to carry the
         * pulse.  Before the meter: on the rbmod carrier the channel read
         * is the rail of that output, and no output is no channel
         * watching the target. */
        if (told->drive_target == 0u
            && (!told->pins_known || told->pins == 0u)) {
            return told->pins_known ? TR(SV_TARGET_NONE) : TR(SV_TARGET_UNREAD);
        }
        return NULL;
    case LK_METER:
        return lim_meter_why();
    case LK_5V:
        /* The carrier's programming port: its pulse needs the PROG 5V,
         * which is also the rail the run reads. */
        return prog_choice_needs_5v() ? ui_servo_str(SERVO_STR_START_PROG_5V)
                                      : NULL;
    case LK_RAIL:
        /* A powered rail: the window's voltage read, and at least
         * SERVO_LIMRUN_RAIL_MIN_MV. */
        return (!told->win.voltage
                || told->win.mean_mv < SERVO_LIMRUN_RAIL_MIN_MV)
                   ? TR(SV_LIM_RAIL_LOW) : NULL;
    case LK_PWM:
        /* A programmer holding the port before PORT PWM: its session is
         * why no pulse runs, whatever the setting says. */
        return (told->drive_target != 0u
                && (!told->drive_pwm || prog_reg_servo_holds()))
                   ? lim_pwm_why() : NULL;
    case LK_CENTER:
        return !(s.min_us < s.center_us && s.center_us < s.max_us)
                   ? TR(SV_LIM_REFUSED) : NULL;
    case LK_HITEC: {
        /* A Hitec servo is searched out to its model's full travel: PULSE
         * MIN and MAX must take it, or the read ends the run as RANGE. */
        uint16_t p[3];
        if (lim_reads() && servo_limrun_family_pulses(lim_family(), p)
            && (s.min_us * 10u > p[SERVO_LIMRUN_P_LOWER]
                || s.max_us * 10u < p[SERVO_LIMRUN_P_UPPER])) {
            s_hitec.us[0] = (unsigned)(p[SERVO_LIMRUN_P_LOWER] / 10u);
            s_hitec.us[1] = (unsigned)(p[SERVO_LIMRUN_P_UPPER] / 10u);
            snprintf(s_hitec.why, sizeof(s_hitec.why), TR(SV_LIM_HITEC_RANGE),
                     s_hitec.us[0], s_hitec.us[1]);
            return s_hitec.why;
        }
        return NULL;
    }
    case LK_PROG:
        /* On the programming port every run reads the servo first: the
         * programmer must be free to. */
        return lim_reads() || lim_fine() ? lim_prog_why() : NULL;
    case LK_JOURNAL:
        return lim_journal_why();
    case LK_PD_5V:
        return rsup_why();
    case LK_WRITE:
        if (lim_fine()) {
            return lim_fine_supply_why();
        }
        return (servo_run_own() && (lim_mode_prog() || lim_mode_pulses()))
                   ? lim_write_why() : NULL;
    case LK_HINGE:
        /* ANGLE SOURCE NODE with the hinge of NODE AXIS too steep. */
        return lim_center_only() ? NULL : angle_node_hold_why(false);
    case LK_FIRST: {
        const servo_run_cfg_t *c = svs_run_cfg();
        return (c != NULL && c->ask_move && !lim_angle_read())
                   ? TR(RA_NO_ANGLE) : NULL;
    }
    default:
        return NULL;
    }
}

/* Why a limit run cannot start now, before any hold, or NULL. */
const char *lim_blocked(void)
{
    return svs_gate_first(SERVO_RUN_LIMIT);
}

bool lim_hitec_nums(const char *why, unsigned v[2])
{
    if (why == NULL || why != s_hitec.why) {
        return false;
    }
    v[0] = s_hitec.us[0];
    v[1] = s_hitec.us[1];
    return true;
}

/* -------------------------------------------------------------- the rows */

limrun_row_t lim_row_of(const char *why)
{
    if (why == NULL) {
        return LRR_COUNT;
    }
    if (prog5v_box_input_is(why)) {
        return LRR_SUPPLY;
    }
    if (why == lim_journal_why()) {
        return LRR_PROG;
    }
    /* A node port's texts, by their rows. */
    switch (nr_row(why)) {
    case NR_ROW_PORT:  return LRR_PORT;
    case NR_ROW_METER: return LRR_METER;
    case NR_ROW_RAIL:  return LRR_RAIL;
    case NR_ROW_PROG:  return LRR_PROG;
    default:           break;
    }
    /* Each text of the gate, by the row it belongs to.  A text is the
     * table's own string, so the pointers compare. */
    const char *const port[] = { TR(SV_TARGET_NONE), TR(SV_TARGET_UNREAD),
                                 TR(SV_LIM_PROG_PORT) };
    const char *const meter[] = { TR(SV_LIM_INA_SETUP), TR(SV_LIM_INA_OFFLINE),
                                  TR(SV_LIM_INA_NO_WIN), TR(SV_LIM_INA_SETTLES) };
    const char *const rail[] = { TR(SV_LIM_RAIL_LOW), TR(SV_LIM_PROG_RAIL) };
    const char *const range[] = { TR(SV_LIM_REFUSED), s_hitec.why };
    const char *const prog[] = { TR(OUT_PORT_HELD), TR(SV_LIM_PROG_BUSY) };
    const char *const supply[] = {
        ui_servo_str(SERVO_STR_START_PROG_5V), TR(HP_NEED_PD_C),
        TR(SV_LIM_PROG_PD_OFF), TR(SV_LIM_PROG_NO_PD), TR(SV_RUN_PD_5V),
    };
    const char *const pwm[] = { TR(SV_LIM_PWM_SAFE), TR(SV_LIM_PWM_OFF),
                                TR(SV_LIM_PWM_OFF_ARMED) };
    const char *const arm[] = {
        ui_servo_str(SERVO_STR_START_NOT_ARMED),
        ui_servo_str(SERVO_STR_START_TEST_RUNS),
        ui_servo_str(SERVO_STR_START_AUTO_RUNS),
        ui_servo_str(SERVO_STR_START_BUSY),
    };
    const struct {
        const char *const *t;
        size_t n;
        limrun_row_t row;
    } k_own[] = {
        { port, sizeof(port) / sizeof(port[0]), LRR_PORT },
        { meter, sizeof(meter) / sizeof(meter[0]), LRR_METER },
        { rail, sizeof(rail) / sizeof(rail[0]), LRR_RAIL },
        { range, sizeof(range) / sizeof(range[0]), LRR_RANGE },
        { prog, sizeof(prog) / sizeof(prog[0]), LRR_PROG },
        { supply, sizeof(supply) / sizeof(supply[0]), LRR_SUPPLY },
        { pwm, sizeof(pwm) / sizeof(pwm[0]), LRR_PWM },
        { arm, sizeof(arm) / sizeof(arm[0]), LRR_ARM },
    };
    for (size_t g = 0; g < sizeof(k_own) / sizeof(k_own[0]); ++g) {
        for (size_t i = 0; i < k_own[g].n; ++i) {
            if (why == k_own[g].t[i]) {
                return k_own[g].row;
            }
        }
    }
    if (why == TR(RA_NODE_STEEP) || why == TR(RA_NO_ANGLE)) {
        return LRR_ANGLE;
    }
    return LRR_COUNT;
}

rdy_kind_t lim_kind_of(const char *why)
{
    switch (lim_row_of(why)) {
    case LRR_SUPPLY:
    case LRR_RAIL:
        /* A rail still dead once the supply reads ON: the supply's. */
        return RDY_K_SUPPLY;
    case LRR_PWM:
        return RDY_K_PWM;
    case LRR_ARM:
        return RDY_K_ARM;
    default:
        return RDY_K_OTHER;
    }
}

bool lim_seq_fixes(const char *why)
{
    if (rauto_seq_fixes(why)) {
        return true;
    }
    if (why == NULL || why != TR(SV_LIM_RAIL_LOW) || !svs_bench_safe()) {
        return false;
    }
    /* A dead rail the hold's supply feeds: the read-back waits for a
     * window begun after it reads ON. */
    if (lim_fixed_supply()) {
        return !prog5v_box_on() && prog5v_box_live();
    }
    /* START sets the PD mini to 5.0V before the steps switch it on. */
    return lim_pd_feeds() && !svs_pd_output_on();
}

const char *lim_hold_blocked(limrun_row_t *row)
{
    int r = (int)LRR_COUNT;
    const char *why = svs_gate_hold(SERVO_RUN_LIMIT, &r);
    if (why != NULL && row != NULL) {
        *row = (limrun_row_t)r;
    }
    return why;
}

const char *lim_write_why_held(void)
{
    const char *w = lim_write_why();
    /* The carrier's PROG 5V off is the hold's to switch. */
    if (w == ui_servo_str(SERVO_STR_START_PROG_5V) && prog5v_box_live()) {
        return NULL;
    }
    return w;
}

const char *lim_write_note(void)
{
    const char *w = lim_write_why_held();
    return (w == TR(SV_LIM_PROG_NO_PD) && !servo_run_own())
               ? TR(SV_LIM_SEARCH_RUNS) : w;
}

/** @brief Each row's label; the supply's and ARM's are set apart. */
static const ui_text_id_t k_label[LRR_COUNT] = {
    TX_SVH_PORT,  TX_SVH_SERVO, TX_RDY_METER, TX_RDY_ANGLE, TX_RDY_RAIL,
    TX_RDY_RANGE, TX_RDY_PROG,  TX_RDY_SUPPLY, TX_RDY_PWM,  TX_COUNT,
};

/** @brief Whether the run under way or one started now reads the servo on
 *         a PROG PORT.
 *  @return true when the run under way or one started now reads the servo on a
 *          PROG PORT */
static bool reads_now(void)
{
    return svs_lim_running() ? svs_lim()->cfg.read : lim_reads();
}

/**
 * @brief A met row's value: what it holds now.
 * @param i the row
 * @param b where it goes
 * @param n its size
 * @param st receives RDY_LIVE where an output is live through it, RDY_IDLE
 *        where the row means nothing for this target or the meter is silent
 */
static void met_value(int i, char *b, size_t n, uint8_t *st)
{
    b[0] = '\0';
    if (nr_on() && (i == LRR_METER || i == LRR_RAIL || i == LRR_SUPPLY
                    || i == LRR_PWM)) {
        /* A node port: the port's windows, the node's rail; no PORT PWM. */
        (void)nr_value(i == LRR_METER ? NR_ROW_METER
                       : i == LRR_PWM ? NR_ROW_NONE : NR_ROW_RAIL, b, n);
        *st = (uint8_t)(i == LRR_PWM ? RDY_IDLE
                        : i == LRR_SUPPLY ? RDY_IDLE : RDY_OK);
        return;
    }
    switch ((limrun_row_t)i) {
    case LRR_PORT:
        (void)ready_port_line(b, n);
        break;
    case LRR_SERVO: {
        if (!reads_now()) {
            /* OUTPUTS: the run searches and reads no servo. */
            snprintf(b, n, "%s", TR(SV_LIM_SEARCH));
            *st = (uint8_t)RDY_IDLE;
            break;
        }
        snprintf(b, n, "%s", svs_family_name(lim_family_now()));
        break;
    }
    case LRR_METER:
        (void)sensors_rows_meter(b, n);
        break;
    case LRR_RAIL:
        svs_row_rail_text(b, n, st);
        break;
    case LRR_RANGE:
        snprintf(b, n, "%u-%uus", (unsigned)s.min_us, (unsigned)s.max_us);
        break;
    case LRR_PROG:
        if (reads_now()) {
            snprintf(b, n, "%s", TR(RDY_FREE));
        } else {
            snprintf(b, n, "--");
            *st = (uint8_t)RDY_IDLE;
        }
        break;
    case LRR_SUPPLY:
        svs_row_supply_value(b, n, st);
        break;
    case LRR_PWM:
        if (svs_told()->drive_target == 0u) {
            /* OUTPUTS: the pulse comes with ARM, no PORT PWM to switch. */
            snprintf(b, n, "--");
            *st = (uint8_t)RDY_IDLE;
            break;
        }
        snprintf(b, n, "%s", ui_on_off(1));
        break;
    case LRR_ARM:
        svs_row_arm_value(b, n, st);
        break;
    default:
        break;
    }
}

bool lim_ready_row(int i, rdy_row_t *r)
{
    if (r == NULL || i < 0 || i >= (int)LRR_COUNT) {
        return false;
    }
    memset(r, 0, sizeof(*r));
    if (i == LRR_ANGLE) {
        /* The source the run names, and whether it reads angles: as the
         * run under way took it at its start (a reading that arrives
         * later is not the run's), else as a run started now would. */
        char name[24];
        const bool running = svs_lim_running();
        angle_pick_run_row(r, running ? svs_lim()->cfg.source
                                      : enc_name(name, sizeof(name)),
                           running ? svs_lim()->cfg.enc_on : enc_on_now());
        if (!running) {
            /* The angle node's state: its hinge too steep red (LK_HINGE),
             * the rest amber. */
            angle_node_row(r, false);
            /* A configuration's first move without an angle (LK_FIRST). */
            svs_gate_row_t g;
            svs_gate_row(SERVO_RUN_LIMIT, i, &g);
            if (g.why != NULL && r->st != (uint8_t)RDY_BAD) {
                r->st = (uint8_t)RDY_BAD;
                ready_set_why(r, g.why);
            }
            r->fix = r->st != (uint8_t)RDY_BAD || angle_fixable(r->why);
        }
        return true;
    }
    r->label = (i == LRR_SUPPLY) ? svs_row_supply_label()
               : (i == LRR_ARM)    ? TR(RDY_L_ARM)
                                   : ui_tr(k_label[i]);
    svs_gate_row_t g;
    svs_gate_row(SERVO_RUN_LIMIT, i, &g);
    const char *mine = g.why;
    if (g.waits || (g.port_bad && i != LRR_PORT && i != LRR_ARM)) {
        /* Without an output to drive the row means nothing yet, and ARM
         * waits on any reason that refuses the hold; the text stays for a
         * tap. */
        r->st  = (uint8_t)RDY_IDLE;
        r->why = mine;
        snprintf(r->value, sizeof(r->value), "--");
    } else if (g.amber) {
        r->st  = (uint8_t)RDY_SEQ;
        r->why = mine;
        svs_row_amber_value(r->value, sizeof(r->value), i == LRR_ARM,
                            i == LRR_SUPPLY);
    } else if (mine != NULL) {
        /* The whole text for the band, its tag on the row. */
        r->st = (uint8_t)RDY_BAD;
        ready_set_why(r, mine);
    } else {
        r->st = (uint8_t)RDY_OK;
        met_value(i, r->value, sizeof(r->value), &r->st);
    }
    /* The rows a tap fixes: PORT, SERVO and RANGE always, METER on SETUP,
     * the PD mini's caps on SUPPLY's LIMITS, the supply's current limit on
     * its keypad while the row is not red and shows one. */
    r->fix = (i == LRR_PORT && (r->st != (uint8_t)RDY_BAD
                                || ready_port_fix(r->why)))
             || i == LRR_SERVO || i == LRR_RANGE
             || (i == LRR_METER && r->st == (uint8_t)RDY_BAD && !nr_on()
                 && !lim_meter_settles(r->why))
             || (i == LRR_SUPPLY && svs_row_supply_fix(r->st, r->why));
    if (i == LRR_SUPPLY) {
        svs_row_supply_on(r);
    } else if (i == LRR_PWM || i == LRR_ARM) {
        svs_row_bench_on(r, i == LRR_ARM);
    }
    return true;
}

void lim_ready_tap(int i)
{
    rdy_row_t r;
    if (!lim_ready_row(i, &r)) {
        return;
    }
    /* Nothing changes under a run or a sequence: the rows as they
     * started. */
    if (svs_lim_running() || svs_seq_busy()) {
        return;
    }
    /* SET A, the limit the run takes: amber row or met. */
    if (i == LRR_SUPPLY && r.fix && r.st != (uint8_t)RDY_BAD) {
        rcur_edit();
        return;
    }
    if (r.st == (uint8_t)RDY_SEQ) {
        return;
    }
    switch ((limrun_row_t)i) {
    case LRR_PORT:
        if (!node_ready_port_tap()) {   /* SOURCE BENCH, where it is not */
            port_list_open();
        }
        return;
    case LRR_ANGLE:
        angle_pick_open();
        return;
    case LRR_RANGE:
        /* The pulses are the profile's: its list, on PULSE MIN. */
        svs_profile_open(SVS_PROF_MIN);
        return;
    case LRR_SERVO:
        if (!lim_reads()) {
            /* SERVO is a PROG PORT's: the band says so. */
            r.why = TR(SVL_PORT_ONLY);
            break;
        }
        /* The three families over the left column (servo_pick.c). */
        svs_family_open();
        return;
    case LRR_METER:
        if (r.st == (uint8_t)RDY_BAD && !nr_on()) {
            wb_open_meter();
            return;
        }
        break;
    case LRR_SUPPLY:
        /* The PD mini's caps leave out 5.0V: SUPPLY's LIMITS. */
        if (r.st == (uint8_t)RDY_BAD && r.why == TR(SV_RUN_PD_5V)) {
            wb_open_caps();
            return;
        }
        break;
    default:
        break;
    }
    /* ARM behind its dash waits on another row, which names the reason. */
    if (r.why != NULL
        && !(i == (int)LRR_ARM && r.st == (uint8_t)RDY_IDLE)) {
        char line[128];
        snprintf(line, sizeof(line), TR(RDY_BAND), r.label, r.why);
        ui_router_set_alert(line);
    }
}
