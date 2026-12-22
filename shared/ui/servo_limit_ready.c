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
 * `START ARMS` in amber on a SAFE bench (lim_seq_fixes()): RUDDER AUTO's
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
    LK_PD_5V,       /**< the PD mini's caps leave out the run's 5.0V
                         (servo_run_supply.c)                           */
    LK_HINGE,       /**< the angle node's hinge too steep              */
    LK_COUNT        /**< the count                                     */
};

/** @brief LK_HITEC's text and the pulses it was built from. */
typedef struct {
    char     why[72]; /**< the text, with the model's pulses in it */
    unsigned us[2];   /**< those pulses, us: the lower, the upper   */
} lk_hitec_t;

/** @brief The one instance. */
static lk_hitec_t s_hitec;

/** @brief Whether the PD mini answers with its output on.
 *  @return true then */
static bool pd_output_on(void)
{
    return s.have_sup && s.sup.online && s.sup.output;
}

/**
 * @brief Check @p k: why a run cannot start now on its account.
 * @param k the check
 * @return the text; NULL when the check is met
 */
static const char *check(int k)
{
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
        return servo_test_running(&s.test)
                   ? ui_servo_str(SERVO_STR_START_TEST_RUNS) : NULL;
    case LK_AUTO:
        return servo_rauto_running(&s.ra.run)
                   ? ui_servo_str(SERVO_STR_START_AUTO_RUNS) : NULL;
    case LK_BUSY:
        return (!servo_test_drained(&s.test) || !servo_limrun_drained(&s.lim)
                || !servo_rauto_drained(&s.ra.run) || s.logger_busy)
                   ? ui_servo_str(SERVO_STR_START_BUSY) : NULL;
    case LK_TARGET:
        /* The bench's own outputs: a SERVO PWM output bound to carry the
         * pulse.  Before the meter: on the rbmod carrier the channel read
         * is the rail of that output, and no output is no channel
         * watching the target. */
        if (s.drive_target == 0u && (!s.pins_known || s.pins == 0u)) {
            return s.pins_known ? TR(SV_TARGET_NONE) : TR(SV_TARGET_UNREAD);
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
        return (!s.win.voltage || s.win.mean_mv < SERVO_LIMRUN_RAIL_MIN_MV)
                   ? TR(SV_LIM_RAIL_LOW) : NULL;
    case LK_PWM:
        /* A programmer holding the port before PORT PWM: its session is
         * why no pulse runs, whatever the setting says. */
        return (s.drive_target != 0u
                && (!s.drive_pwm || prog_reg_servo_holds()))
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
        return lim_reads() ? lim_prog_why() : NULL;
    case LK_PD_5V:
        return rsup_why();
    case LK_HINGE:
        /* ANGLE SOURCE NODE with the hinge of NODE AXIS too steep. */
        return angle_node_hold_why(false);
    default:
        return NULL;
    }
}

/* Why a limit run cannot start now, before any hold, or NULL. */
const char *lim_blocked(void)
{
    for (int k = 0; k < LK_COUNT; ++k) {
        const char *why = check(k);
        if (why != NULL) {
            return why;
        }
    }
    return NULL;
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
                                  TR(SV_LIM_INA_NO_WIN) };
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
    if (why == TR(RA_NODE_STEEP)) {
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

/** @brief Whether the bench is SAFE and nothing arms it: the steps the
 *         hold switches are taken only then. */
static bool safe_now(void)
{
    return !s.gate.armed && !s.gate.arm_asked && !bench_arming();
}

bool lim_seq_fixes(const char *why)
{
    if (rauto_seq_fixes(why)) {
        return true;
    }
    if (why == NULL || why != TR(SV_LIM_RAIL_LOW) || !safe_now()) {
        return false;
    }
    /* A dead rail the hold's supply feeds: the read-back waits for a
     * window begun after it reads ON. */
    if (lim_fixed_supply()) {
        return !prog5v_box_on() && prog5v_box_live();
    }
    /* START sets the PD mini to 5.0V before the steps switch it on. */
    return lim_pd_feeds() && !pd_output_on();
}

const char *lim_hold_blocked(limrun_row_t *row)
{
    /* A node target: refused, never a local output instead. */
    const char *node = servo_arm_refusal();
    if (node != NULL) {
        if (row != NULL) {
            *row = LRR_PORT;
        }
        return node;
    }
    for (int k = 0; k < LK_COUNT; ++k) {
        const char *why = check(k);
        if (why != NULL && !lim_seq_fixes(why)) {
            if (row != NULL) {
                *row = lim_row_of(why);
            }
            return why;
        }
    }
    return NULL;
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

/** @brief Each row's label; the supply's and ARM's are set apart. */
static const ui_text_id_t k_label[LRR_COUNT] = {
    TX_SVH_PORT,  TX_SVH_SERVO, TX_RDY_METER, TX_RDY_ANGLE, TX_RDY_RAIL,
    TX_RDY_RANGE, TX_RDY_PROG,  TX_RDY_SUPPLY, TX_RDY_PWM,  TX_COUNT,
};

/**
 * @brief The supply row's label: PROG 5V on the carrier's port, PD MINI
 *        where it feeds the servo, SUPPLY otherwise.
 * @return the label
 */
static const char *supply_label(void)
{
    if (nr_on()) {
        return TR(SND_RAIL);        /* the node's rail feeds the port */
    }
    if (lim_fixed_supply()) {
        return "PROG 5V";
    }
    return lim_pd_feeds() ? "PD MINI" : TR(RDY_SUPPLY);
}

/**
 * @brief The rail's voltage as the INA3221's last window read it.
 * @param b where it goes
 * @param n its size
 */
static void rail_text(char *b, size_t n)
{
    if (s.win.voltage) {
        snprintf(b, n, "%u.%02uV", (unsigned)(s.win.mean_mv / 1000u),
                 (unsigned)((s.win.mean_mv % 1000u) / 10u));
    } else {
        snprintf(b, n, "--");
    }
}

/** @brief Whether the run under way or one started now reads the servo on
 *         a PROG PORT.  @return true then */
static bool reads_now(void)
{
    return servo_limrun_running(&s.lim) ? s.lim.cfg.read : lim_reads();
}

/**
 * @brief A met row's value: what it holds now.
 * @param i the row
 * @param b where it goes
 * @param n its size
 * @param st receives RDY_LIVE where an output is live through it, RDY_IDLE
 *        where the row means nothing for this target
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
                        : i == LRR_SUPPLY ? nr_rail_dot() : RDY_OK);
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
        rail_text(b, n);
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
    case LRR_SUPPLY: {
        /* The run's 5.0V where the bench sets the supply: the carrier's
         * PROG 5V, or the PD mini START sets; the rail as read else.  SET A
         * after it where the PD mini feeds the servo. */
        char head[16];
        if (lim_fixed_supply() || rsup_pd_used()) {
            rsup_text(head, sizeof(head));
            if (lim_fixed_supply() || pd_output_on()) {
                *st = (uint8_t)RDY_LIVE;
            }
        } else {
            rail_text(head, sizeof(head));
        }
        rcur_join(b, n, head, rcur_set_a());
        break;
    }
    case LRR_PWM:
        if (s.drive_target == 0u) {
            /* OUTPUTS: the pulse comes with ARM, no PORT PWM to switch. */
            snprintf(b, n, "--");
            *st = (uint8_t)RDY_IDLE;
            break;
        }
        snprintf(b, n, "%s", ui_on_off(1));
        if (value_live()) {
            *st = (uint8_t)RDY_LIVE;
        }
        break;
    case LRR_ARM:
        /* The bench as it is: a run under way goes SAFE for each
         * session of the programmer, and the band reads SAFE with it. */
        if (value_live()) {
            snprintf(b, n, "ARMED");
            *st = (uint8_t)RDY_LIVE;
        } else {
            snprintf(b, n, "%s", TR(BAND_SAFE));
        }
        break;
    default:
        break;
    }
}

/**
 * @brief Whether a row with @p why reads amber: a part the hold switches,
 *        or the rail the steps' supply still raises (svs_seq_rail_waits()).
 * @param why a gate text
 * @return true then
 */
static bool row_amber(const char *why)
{
    return lim_seq_fixes(why) || svs_seq_rail_waits(why);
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
         * later is not the run's), else as a run started now would.  No
         * check of the gate belongs to it. */
        char name[24];
        const bool running = servo_limrun_running(&s.lim);
        angle_pick_run_row(r, running ? s.lim.cfg.source
                                      : enc_name(name, sizeof(name)),
                           running ? s.lim.cfg.enc_on : enc_on_now());
        if (!running) {
            /* The angle node's state: its hinge too steep red (LK_HINGE),
             * the rest amber. */
            angle_node_row(r, false);
        }
        return true;
    }
    r->label = (i == LRR_SUPPLY) ? supply_label()
               : (i == LRR_ARM)    ? "ARM"
                                   : ui_tr(k_label[i]);
    bool port_bad = false;
    /* The row's first text that refuses the hold, else its first the hold
     * does: an amber text never hides a red one of the same row. */
    const char *bad = NULL, *seq = NULL;
    for (int k = 0; k < LK_COUNT; ++k) {
        const char *why = check(k);
        if (why == NULL) {
            continue;
        }
        const limrun_row_t row = lim_row_of(why);
        if (row == LRR_PORT) {
            port_bad = true;
        }
        if (row != (limrun_row_t)i) {
            continue;
        }
        if (!row_amber(why)) {
            if (bad == NULL) {
                bad = why;
            }
        } else if (seq == NULL) {
            seq = why;
        }
    }
    const char *mine = (bad != NULL) ? bad : seq;
    /* A run under way: its rows as it started, the ARM row its own. */
    if (servo_limrun_running(&s.lim)) {
        mine = NULL;
    }
    if (port_bad && i != LRR_PORT && i != LRR_ARM) {
        /* Without an output to drive the row means nothing yet; its text
         * stays for a tap. */
        r->st  = (uint8_t)RDY_IDLE;
        r->why = mine;
        snprintf(r->value, sizeof(r->value), "--");
    } else if (mine != NULL && row_amber(mine)) {
        r->st  = (uint8_t)RDY_SEQ;
        r->why = mine;
        const bool arm = (i == LRR_ARM);
        snprintf(r->value, sizeof(r->value), "%s",
                 arm ? (s.gate.arm_asked ? TR(RDY_ARMING) : TR(RDY_SEQ_ARM))
                     : TR(RDY_SEQ_ON));
        if (i == LRR_SUPPLY) {
            rcur_seq(r->value, sizeof(r->value), rcur_set_a());
        }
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
    r->fix = (i == LRR_PORT || i == LRR_SERVO || i == LRR_RANGE)
             || (i == LRR_METER && r->st == (uint8_t)RDY_BAD)
             || (i == LRR_SUPPLY && r->st == (uint8_t)RDY_BAD
                 && r->why == TR(SV_RUN_PD_5V))
             || (i == LRR_SUPPLY && r->st != (uint8_t)RDY_BAD
                 && r->st != (uint8_t)RDY_IDLE && rcur_set_a());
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
    if (servo_limrun_running(&s.lim) || svs_seq_busy()) {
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
        if (r.st == (uint8_t)RDY_BAD) {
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
    if (r.why != NULL) {
        char line[128];
        snprintf(line, sizeof(line), TR(RDY_BAND), r.label, r.why);
        ui_router_set_alert(line);
    }
}
