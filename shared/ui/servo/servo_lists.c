/**
 * @file
 * @brief The SERVO screens' SETTINGS lists (ui_setlist.h), opened by the
 * footer's SETTINGS.
 *
 * The hub's list is the servo profile every function reads: TYPE, FRAME
 * RATE, PULSE MIN, PULSE CENTER, PULSE MAX, TRIM, TRAVEL, REVERSE and HV
 * SERVO under OUTPUT, then the device under test's NAME and REPORT.  The
 * profile is for the session: STANDARD PWM at 50Hz at every restart, and a
 * type or a frame rate that can destroy a servo not made for it goes into
 * force only after its warning is held for 2s, as before.  Those rows are
 * custom rows over servo_settings_panel.c's editors: a tap on a pulse,
 * TRIM or TRAVEL opens the keypad over the left column, its keys step it.
 * The profile is one list wherever it opens: LIVE's SETTINGS opens it, and
 * a tap on the type pill of LIVE, SWEEP and RUDDER, on the RANGE row of
 * LIMIT RUN's and RUDDER AUTO's READY cards or on TEST's OUTPUT row opens
 * it in the function's list's place (svs_profile_open()), scrolled to the
 * row the tap names.
 *
 * A function's list holds how that screen runs its function: SWEEP's
 * CURVE, SPEED, RANGE and DWELL TIME; RUDDER's LENGTH, ENC CENTER (taken
 * from the AS5600's reading) and ANGLE SOURCE (read-only, a tap opens
 * SETUP > SENSORS on it); RUDDER AUTO's targets, MARGIN, TOLERANCE, SERVO,
 * SERVO PULSES, ANGLE SOURCE, CURRENT, PROG WAIT, DUT NAME, RUN NOTE and
 * USER LOGS; LIMIT RUN's MODE, SERVO, SERVO PULSES, CURRENT, PROG WAIT, DUT
 * NAME, RUN NOTE and USER LOGS.  CURRENT is SUPPLY's SET A, the limit a run takes where a PD
 * mini feeds the servo, locked where none does; a run programs at 5.0V
 * (servo_run_supply.c).  HITEC's SERIES and RECEIVE; TEST's rows of the
 * automatic test (servo_test_list.c).  RANGE, DWELL TIME, DUT NAME, RUN
 * NOTE, REPORT and USER LOGS are one setting each, whichever list sets them.  USER
 * LOGS is a list row on LIMIT RUN and RUDDER AUTO: their READY cards hold
 * READY_ROWS_MAX rows already.
 * The lists with DUT NAME end their device under test with SERVO LABEL, whose
 * tap opens one list for all of them: ID PREFIX, SERVO ID, NEW ID, DUT NAME and
 * PRINT (servo_label_rows.h).
 * LIMIT RUN's and RUDDER AUTO's SERVO is each screen's own (servo_pick.c);
 * with HITEC D SERIES, D RECEIVE follows it.
 * KST opens its EXPERT MODE page, which keeps its 2s hold; LIVE's list is
 * the profile.
 *
 * A function's list opens on a SAFE bench only, with no sweep and no run;
 * a bench that goes live under it closes it, the profile opened on a
 * function screen included, with the keypad, choice list, warning or
 * set point question a row opened over it, nothing in them taken.  A
 * change of the profile asked in the frame the bench goes live is refused
 * the same way (svs_profile_refused()).  The hub's opens at any time: the
 * hub drives nothing.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>

#include "hitec_panel.h"
#include "kst_panel.h"
#include "out_bind.h"
#include "servo_angle_pick.h"
#include "servo_label_rows.h"
#include "settings.h"
#include "ui_setlist.h"
#include "ui_text.h"
#include "ui_widgets.h"

/* Last: the layout macros of the headers it includes have short names
 * (W, H, PAD), which no header included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"
#include "servo_screen_test.h"

/* -------------------------------------------------- the profile's rows */

/**
 * @brief OUTPUT's heading line: whether the frame rate reached the pins,
 *        the note's first line, or its second where that is the warning
 *        (TARGET not active, PORT PWM off, PROG 5V off).
 * @param out takes the line
 * @param n   its size
 */
static void rate_line(char *out, size_t n)
{
    char l1[96], l2[96];
    const servo_note_t warn = svs_rate_note(l1, l2, sizeof(l1));
    snprintf(out, n, "%s", (warn == SERVO_NOTE_WARN_2) ? l2 : l1);
}

/** @brief The line's warning, as a heading reads it.
 *  @return non-NULL while the note takes the warning colour */
static const char *rate_warn(void)
{
    char l1[96], l2[96];
    return (svs_rate_note(l1, l2, sizeof(l1)) != SERVO_NOTE_NEWS) ? "" : NULL;
}

/** @brief A profile row's value, by its kind. */
#define VALUE_OF(fn_, kind_)                                                 \
    static void fn_(char *out, size_t n) { svs_profile_value(kind_, out, n); }
/** @brief One step of a profile row. */
#define STEP_OF(fn_, kind_)                                                  \
    static void fn_(int dir) { svs_profile_step(kind_, dir); }
/** @brief A tap on a profile row: its editor over the left column. */
#define TAP_OF(fn_, kind_)                                                   \
    static void fn_(void) { svs_profile_edit(kind_); }

VALUE_OF(type_value, R_TYPE)
VALUE_OF(rate_value, R_RATE)
VALUE_OF(min_value, R_MIN)
VALUE_OF(center_value, R_CENTER)
VALUE_OF(max_value, R_MAX)
VALUE_OF(trim_value, R_TRIM)
VALUE_OF(travel_value, R_TRAVEL)
VALUE_OF(reverse_value, R_REVERSE)
VALUE_OF(hv_value, R_HV)
STEP_OF(min_step, R_MIN)
STEP_OF(center_step, R_CENTER)
STEP_OF(max_step, R_MAX)
STEP_OF(trim_step, R_TRIM)
STEP_OF(travel_step, R_TRAVEL)
STEP_OF(reverse_step, R_REVERSE)
STEP_OF(hv_step, R_HV)
TAP_OF(type_tap, R_TYPE)
TAP_OF(rate_tap, R_RATE)
TAP_OF(min_tap, R_MIN)
TAP_OF(center_tap, R_CENTER)
TAP_OF(max_tap, R_MAX)
TAP_OF(trim_tap, R_TRIM)
TAP_OF(travel_tap, R_TRAVEL)

/** @brief The OUTPUT heading: the rate line, warning while a fast rate is unconfirmed. */
static const ui_setlist_custom_t k_out_line = {
    .label = TX_SV_PG_OUTPUT, .help = TX_COUNT, .value_text = rate_line,
    .locked = rate_warn,
};
bool svs_dangerous(void) { return in_force_dangerous(); }

/** @brief The TYPE row. */
static const ui_setlist_custom_t k_type = {
    .label = TX_SV_ROW_TYPE, .help = TX_SVL_TYPE_HELP,
    .value_text = type_value, .tap = type_tap, .danger = svs_dangerous,
};
/** @brief The RATE row. */
static const ui_setlist_custom_t k_rate = {
    .label = TX_SV_ROW_RATE, .help = TX_SVL_RATE_HELP,
    .value_text = rate_value, .tap = rate_tap, .danger = svs_dangerous,
};
/** @brief The PULSE MIN row. */
static const ui_setlist_custom_t k_min = {
    .label = TX_SV_ROW_MIN, .help = TX_SVL_PULSE_HELP,
    .value_text = min_value, .step = min_step, .tap = min_tap,
};
/** @brief The PULSE CENTER row. */
static const ui_setlist_custom_t k_center = {
    .label = TX_SV_ROW_CENTER, .help = TX_SVL_PULSE_HELP,
    .value_text = center_value, .step = center_step, .tap = center_tap,
};
/** @brief The PULSE MAX row. */
static const ui_setlist_custom_t k_max = {
    .label = TX_SV_ROW_MAX, .help = TX_SVL_PULSE_HELP,
    .value_text = max_value, .step = max_step, .tap = max_tap,
};
/** @brief The TRIM row. */
static const ui_setlist_custom_t k_trim = {
    .label = TX_SV_ROW_TRIM, .help = TX_SVL_TRIM_HELP,
    .value_text = trim_value, .step = trim_step, .tap = trim_tap,
};
/** @brief The TRAVEL row. */
static const ui_setlist_custom_t k_travel = {
    .label = TX_SV_ROW_TRAVEL, .help = TX_SVL_TRAVEL_HELP,
    .value_text = travel_value, .step = travel_step, .tap = travel_tap,
};
/** @brief The REVERSE switch. */
static const ui_setlist_custom_t k_reverse = {
    .label = TX_SV_ROW_REVERSE, .help = TX_SVL_REVERSE_HELP, .cycles = true,
    .value_text = reverse_value, .step = reverse_step,
};
/** @brief The HV SERVO switch. */
static const ui_setlist_custom_t k_hv = {
    .label = TX_SV_ROW_HV, .help = TX_SVL_HV_HELP, .cycles = true,
    .value_text = hv_value, .step = hv_step,
};

/* ------------------------------------------------- the SERVO LABEL list */

/**
 * @brief SERVO LABEL's value: the active servo's id, or NONE.
 * @param out receives the text
 * @param n its size, bytes
 */
static void label_value(char *out, size_t n)
{
    svl_id_row.value_text(out, n);
}

static void label_open(void);

const ui_setlist_custom_t svs_label_row = {
    .label = TX_SVL_LABEL, .help = TX_SVL_LABEL_HELP,
    .value_text = label_value, .tap = label_open,
};

/** @brief The DUT NAME row: the device under test's name, typed on the
 *         name keyboard. */
#define ROW_DUT_NAME                                                         \
    { (uint8_t)UI_SL_TEXT, (int8_t)SET_TEXT_DUT_NAME, (setting_id_t)0,       \
      TX_COUNT, NULL }
/** @brief The RUN NOTE row under DUT NAME: the run's condition, typed on
 *         the name keyboard and written into every run's file (log_info.h)
 *         until it is changed. */
#define ROW_RUN_NOTE                                                         \
    { (uint8_t)UI_SL_TEXT, (int8_t)SET_TEXT_RUN_NOTE, (setting_id_t)0,       \
      TX_COUNT, NULL }

/** @brief The profile's rows, then the device under test's: the hub's
 *         list, and LIVE's first rows. */
#define PROFILE_ROWS                                                         \
    UI_SL_ROW_HEADING(TX_SV_PG_OUTPUT, &k_out_line),                         \
    UI_SL_ROW_CUSTOM(&k_type),                                               \
    UI_SL_ROW_CUSTOM(&k_rate),                                               \
    UI_SL_ROW_CUSTOM(&k_min),                                                \
    UI_SL_ROW_CUSTOM(&k_center),                                             \
    UI_SL_ROW_CUSTOM(&k_max),                                                \
    UI_SL_ROW_CUSTOM(&k_trim),                                               \
    UI_SL_ROW_CUSTOM(&k_travel),                                             \
    UI_SL_ROW_CUSTOM(&k_reverse),                                            \
    UI_SL_ROW_CUSTOM(&k_hv),                                                 \
    UI_SL_ROW_HEADING(TX_SV_PG_DUT, NULL),                                   \
    ROW_DUT_NAME,                                                            \
    ROW_RUN_NOTE,                                                            \
    UI_SL_ROW_SETTING(SET_SERVO_REPORT),                                     \
    UI_SL_ROW_CUSTOM(&svs_label_row)

/** @brief The SERVO LABEL list's rows: what a label print needs, whichever
 *         list opened it. */
static const ui_setlist_row_t k_label_rows[] = {
    { (uint8_t)UI_SL_TEXT, (int8_t)SET_TEXT_SERVO_PREFIX, (setting_id_t)0,
      TX_COUNT, NULL },
    UI_SL_ROW_CUSTOM(&svl_id_row),
    UI_SL_ROW_CUSTOM(&svl_new_row),
    ROW_DUT_NAME,
    UI_SL_ROW_CUSTOM(&svl_print_row),
};

_Static_assert(sizeof(k_label_rows) / sizeof(k_label_rows[0]) == SVL_ROWS,
               "SVL_ROWS counts the SERVO LABEL list's rows");

/** @brief The hub's rows: the profile, then the device under test. */
static const ui_setlist_row_t k_hub_rows[] = {
    PROFILE_ROWS,
};

_Static_assert(sizeof(k_hub_rows) / sizeof(k_hub_rows[0]) == SVS_PROF_ROWS,
               "SVS_PROF_ROWS counts the hub's rows");

/* ------------------------------------------- the functions' own rows */

/**
 * @brief ENC CENTER's value: the count the AS5600 reads at neutral.
 * @param out receives the text
 * @param n its size, bytes
 */
static void enc_value(char *out, size_t n)
{
    snprintf(out, n, "%d", settings_get_int(SET_ENC_CENTER));
}

/** @brief A tap on ENC CENTER: the live count is the center.  An IMU's
 *         zero is taken in SETUP > WIRELESS > IMU or by LIVE's ZERO, not
 *         here. */
static void enc_tap(void)
{
    if (drive_enc_center_take()) {
        ++s.sl_rev;
    }
}

/** @brief Why ENC CENTER takes no tap: no AS5600 reading on show.
 *  @return the reason, NULL while it takes one */
static const char *enc_locked(void)
{
    return (enc_shown() && enc_src() == SERVO_ANGLE_AS5600)
               ? NULL : TR(SVL_ENC_NO_READING);
}

/**
 * @brief ANGLE SOURCE's value: the source in force, read-only.
 * @param out receives the text
 * @param n its size, bytes
 */
static void src_value(char *out, size_t n)
{
    char name[40];
    snprintf(out, n, "%s", enc_name(name, sizeof(name)));
}

/** @brief A tap on ANGLE SOURCE: the ANGLE SOURCE list, in the SETTINGS
 *         list's place (servo_angle_pick.c). */
static void src_tap(void)
{
    svs_list_close();
    angle_pick_open();
}

/**
 * @brief SERVO PULSES' value, as LIMIT RUN's row.
 * @param out receives the text
 * @param n its size, bytes
 */
static void pulses_value(char *out, size_t n)
{
    snprintf(out, n, "%s",
             lim_mode_pulses() ? TR(SV_LIM_PULSES_STD)
                               : TR(SV_LIM_PULSES_KEEP));
}

/**
 * @brief SERVO PULSES stepped, for a run started after it.
 * @param dir -1 or +1; both switch between the two values
 */
static void pulses_step(int dir)
{
    (void)dir;
    if (lim_reads() && !lim_hitec_now() && lim_write_why_held() == NULL) {
        lim_modes_set(lim_mode_prog(), !lim_mode_pulses());
        ++s.ctrl_rev;
    }
}

/** @brief Why SERVO PULSES takes no press.  @return the reason or NULL */
static const char *pulses_locked(void)
{
    if (!lim_reads()) {
        return TR(SVL_PORT_ONLY);
    }
    if (lim_hitec_now()) {
        return TR(SVL_KST_ONLY);
    }
    /* The carrier's PROG 5V off takes nothing away: ARM + START switches
     * it on before the run. */
    return lim_write_why_held();
}

/**
 * @brief RUDDER AUTO's MARGIN on a Hitec servo: 0%, the run's.
 * @param out receives the text
 * @param n its size, bytes
 */
static void margin_value(char *out, size_t n)
{
    snprintf(out, n, "%u%%", (unsigned)rauto_margin_now());
}

/** @brief Why MARGIN takes no press on a Hitec servo: no pulse registers.
 *  The stored MARGIN stays for KST.  @return the reason */
static const char *margin_locked(void)
{
    return TR(SVL_KST_ONLY);
}

/**
 * @brief LIMIT RUN's MODE: SEARCH ONLY or SEARCH + PROGRAM, as chosen.
 * @param out receives the text
 * @param n its size, bytes
 */
static void mode_value(char *out, size_t n)
{
    snprintf(out, n, "%s",
             (lim_reads() && lim_mode_prog()) ? TR(SV_LIM_PROGRAM)
                                         : TR(SV_LIM_SEARCH));
}

/** @brief A tap on MODE: the other mode, for a run started after it.
 *  The row takes a tap, as ANGLE SOURCE does: SEARCH + PROGRAM in German
 *  is 22 cells, more than the 16 between a stepped row's keys. */
static void mode_tap(void)
{
    if (lim_reads() && lim_write_why_held() == NULL
        && !svs_lim_running()) {
        lim_modes_set(!lim_mode_prog(), lim_mode_pulses());
        ++s.ctrl_rev;
    }
}

/** @brief Why MODE takes no press: no PROG PORT, or nothing the run could
 *         write with.  @return the reason, NULL while it takes one */
static const char *mode_locked(void)
{
    return lim_reads() ? lim_write_why_held() : TR(SVL_PORT_ONLY);
}

/** @brief LIVE's and RUDDER's ENC CENTER row: a tap takes the live
 *         count. */
static const ui_setlist_custom_t k_enc = {
    .label = TX_SV_ROW_ENC_CENTER, .help = TX_SVL_ENC_HELP,
    .value_text = enc_value, .tap = enc_tap, .locked = enc_locked,
};
/** @brief The ANGLE SOURCE row. */
static const ui_setlist_custom_t k_src = {
    .label = TX_SVL_ANGLE_SOURCE, .help = TX_SVL_ANGLE_HELP,
    .value_text = src_value, .tap = src_tap,
};
/** @brief RUDDER AUTO's SERVO PULSES row. */
static const ui_setlist_custom_t k_pulses = {
    .label = TX_SV_ROW_LIM_PULSES, .help = TX_SVL_PULSES_HELP,
    .cycles = true, .value_text = pulses_value, .step = pulses_step,
    .locked = pulses_locked,
};

/** @brief RUDDER AUTO's MARGIN row with SERVO at a Hitec entry: 0%,
 *         locked. */
static const ui_setlist_custom_t k_margin_hitec = {
    .label = TX_SVL_RA_MARGIN, .help = TX_SVL_RA_MARGIN_HELP,
    .value_text = margin_value, .locked = margin_locked,
};

/** @brief LIMIT RUN's MODE row: SEARCH ONLY or SEARCH + PROGRAM. */
static const ui_setlist_custom_t k_mode = {
    .label = TX_SUP_MODE, .help = TX_SVL_MODE_HELP,
    .value_text = mode_value, .tap = mode_tap, .locked = mode_locked,
};

/** @brief SWEEP's list: CURVE, SPEED, RANGE and DWELL TIME, the last two
 *         TEST's too. */
static const ui_setlist_row_t k_sweep_rows[] = {
    UI_SL_ROW_SETTING(SET_SERVO_CURVE),
    UI_SL_ROW_SETTING(SET_SERVO_TEST_HZ),
    UI_SL_ROW_SETTING(SET_SERVO_TEST_RANGE),
    UI_SL_ROW_SETTING(SET_SERVO_DWELL_MS),
};
/** @brief LIVE's list: the profile, the hub's rows, then ANGLE with ENC
 *         CENTER under them, so the profile's rows keep their places. */
static const ui_setlist_row_t k_live_rows[] = {
    PROFILE_ROWS,
    UI_SL_ROW_HEADING(TX_RDY_ANGLE, NULL),
    UI_SL_ROW_CUSTOM(&k_enc),
};

_Static_assert(sizeof(k_live_rows) / sizeof(k_live_rows[0])
                   == SVS_PROF_ROWS + 2,
               "LIVE's list is the hub's and ANGLE's two rows");

/**
 * @brief The S.BUS heading's line: the line's rate and the frames the IOmcu
 *        has sent.
 * @param out takes it
 * @param n its size
 */
static void sbus_line(char *out, size_t n)
{
    const svs_told_t *told = svs_told();
    const unsigned hz = (told->pin_proto < OUTBIND_PROTOS)
                            ? (unsigned)outbind_protos()[told->pin_proto].rate
                            : 0u;
    if (told->sbus_scale_old) {
        /* The IOmcu sends FUTABA whatever the row says: that comes first. */
        snprintf(out, n, "%s", TR(SV_SBUS_OLD));
    } else if (told->sbus_known) {
        snprintf(out, n, TR(SV_SBUS_LINE), hz, (unsigned)told->sbus_frames,
                 (unsigned)told->sbus_not_sent);
    } else {
        snprintf(out, n, TR(SV_SBUS_LINE_NONE), hz);
    }
}
/** @brief The S.BUS heading's line. */
static const ui_setlist_custom_t k_sbus_line = {
    .label = TX_SV_PG_SBUS, .help = TX_COUNT, .value_text = sbus_line,
    .live = true,
};
/** @brief The S.BUS rows: the servo's channel, the output's scale and the two
 *         flag channels. */
#define SBUS_ROWS                                                            \
    UI_SL_ROW_HEADING(TX_SV_PG_SBUS, &k_sbus_line),                          \
    UI_SL_ROW_SETTING(SET_SBUS_ID),                                          \
    UI_SL_ROW_SETTING(SET_SBUS_OUT_SCALE),                                   \
    UI_SL_ROW_SETTING(SET_SBUS_CH17),                                        \
    UI_SL_ROW_SETTING(SET_SBUS_CH18)
/** @brief LIVE's list with an S.BUS line bound. */
static const ui_setlist_row_t k_live_sbus_rows[] = {
    PROFILE_ROWS,
    UI_SL_ROW_HEADING(TX_RDY_ANGLE, NULL),
    UI_SL_ROW_CUSTOM(&k_enc),
    SBUS_ROWS,
};
/** @brief SWEEP's list with an S.BUS line bound. */
static const ui_setlist_row_t k_sweep_sbus_rows[] = {
    UI_SL_ROW_SETTING(SET_SERVO_CURVE),
    UI_SL_ROW_SETTING(SET_SERVO_TEST_HZ),
    UI_SL_ROW_SETTING(SET_SERVO_TEST_RANGE),
    UI_SL_ROW_SETTING(SET_SERVO_DWELL_MS),
    SBUS_ROWS,
};

/** @brief RUDDER's list: LENGTH, ENC CENTER and ANGLE SOURCE. */
static const ui_setlist_row_t k_rudder_rows[] = {
    UI_SL_ROW_SETTING(SET_RUDDER_LEN_MM),
    UI_SL_ROW_CUSTOM(&k_enc),
    UI_SL_ROW_CUSTOM(&k_src),
};
/** @brief RUDDER AUTO's list: the targets, MARGIN, TOLERANCE, the servo,
 *         its pulses, ANGLE SOURCE, CURRENT (SET A), PROG WAIT, DUT NAME,
 *         RUN NOTE and USER LOGS. */
static const ui_setlist_row_t k_rauto_rows[] = {
    UI_SL_ROW_SETTING(SET_RUDDER_DEFL_LO),
    UI_SL_ROW_SETTING(SET_RUDDER_DEFL_HI),
    UI_SL_ROW_SETTING(SET_RUDDER_MARGIN),
    UI_SL_ROW_SETTING(SET_RUDDER_TOL),
    UI_SL_ROW_CUSTOM(&svs_family_row),
    UI_SL_ROW_CUSTOM(&k_pulses),
    UI_SL_ROW_CUSTOM(&k_src),
    UI_SL_ROW_CUSTOM(&rcur_row),
    UI_SL_ROW_SETTING(SET_SERVO_PROG_WAIT),
    ROW_DUT_NAME,
    ROW_RUN_NOTE,
    UI_SL_ROW_SETTING(SET_LOG_USER),
    UI_SL_ROW_CUSTOM(&svs_label_row),
};
/** @brief RUDDER AUTO's list with its SERVO at HITEC CLASSIC: MARGIN at
 *         0% and locked. */
static const ui_setlist_row_t k_rauto_c_rows[] = {
    UI_SL_ROW_SETTING(SET_RUDDER_DEFL_LO),
    UI_SL_ROW_SETTING(SET_RUDDER_DEFL_HI),
    UI_SL_ROW_CUSTOM(&k_margin_hitec),
    UI_SL_ROW_SETTING(SET_RUDDER_TOL),
    UI_SL_ROW_CUSTOM(&svs_family_row),
    UI_SL_ROW_CUSTOM(&k_pulses),
    UI_SL_ROW_CUSTOM(&k_src),
    UI_SL_ROW_CUSTOM(&rcur_row),
    UI_SL_ROW_SETTING(SET_SERVO_PROG_WAIT),
    ROW_DUT_NAME,
    ROW_RUN_NOTE,
    UI_SL_ROW_SETTING(SET_LOG_USER),
    UI_SL_ROW_CUSTOM(&svs_label_row),
};
/** @brief RUDDER AUTO's list with its SERVO at HITEC D SERIES: MARGIN at
 *         0% and locked, D RECEIVE under SERVO. */
static const ui_setlist_row_t k_rauto_d_rows[] = {
    UI_SL_ROW_SETTING(SET_RUDDER_DEFL_LO),
    UI_SL_ROW_SETTING(SET_RUDDER_DEFL_HI),
    UI_SL_ROW_CUSTOM(&k_margin_hitec),
    UI_SL_ROW_SETTING(SET_RUDDER_TOL),
    UI_SL_ROW_CUSTOM(&svs_family_row),
    UI_SL_ROW_SETTING(SET_HITEC_RX),
    UI_SL_ROW_CUSTOM(&k_pulses),
    UI_SL_ROW_CUSTOM(&k_src),
    UI_SL_ROW_CUSTOM(&rcur_row),
    UI_SL_ROW_SETTING(SET_SERVO_PROG_WAIT),
    ROW_DUT_NAME,
    ROW_RUN_NOTE,
    UI_SL_ROW_SETTING(SET_LOG_USER),
    UI_SL_ROW_CUSTOM(&svs_label_row),
};
/** @brief LIMIT RUN's list: MODE, the servo, its pulses, CURRENT (SET A),
 *         the programmer's wait, DUT NAME, RUN NOTE and USER LOGS. */
static const ui_setlist_row_t k_limrun_rows[] = {
    UI_SL_ROW_CUSTOM(&k_mode),
    UI_SL_ROW_CUSTOM(&svs_family_row),
    UI_SL_ROW_CUSTOM(&k_pulses),
    UI_SL_ROW_CUSTOM(&rcur_row),
    UI_SL_ROW_SETTING(SET_SERVO_PROG_WAIT),
    ROW_DUT_NAME,
    ROW_RUN_NOTE,
    UI_SL_ROW_SETTING(SET_LOG_USER),
    UI_SL_ROW_CUSTOM(&svs_label_row),
};
/** @brief LIMIT RUN's list with its SERVO at HITEC D SERIES: D RECEIVE
 *         under SERVO. */
static const ui_setlist_row_t k_limrun_d_rows[] = {
    UI_SL_ROW_CUSTOM(&k_mode),
    UI_SL_ROW_CUSTOM(&svs_family_row),
    UI_SL_ROW_SETTING(SET_HITEC_RX),
    UI_SL_ROW_CUSTOM(&k_pulses),
    UI_SL_ROW_CUSTOM(&rcur_row),
    UI_SL_ROW_SETTING(SET_SERVO_PROG_WAIT),
    ROW_DUT_NAME,
    ROW_RUN_NOTE,
    UI_SL_ROW_SETTING(SET_LOG_USER),
    UI_SL_ROW_CUSTOM(&svs_label_row),
};
/** @brief HITEC's list: SERIES and D receive. */
static const ui_setlist_row_t k_hitec_rows[] = {
    UI_SL_ROW_SETTING(SET_HITEC_SERIES),
    UI_SL_ROW_SETTING(SET_HITEC_RX),
};

/** @brief A function's list: its rows and their count. */
typedef struct {
    const ui_setlist_row_t *rows; /**< the rows */
    int n;                        /**< their count */
} fn_rows_t;

/** @brief A fn_rows_t of table @p a. */
#define ROWS(a) { (a), (int)(sizeof(a) / sizeof((a)[0])) }

/** @brief Each function's rows: LIVE's are the profile, the pages'
 *         functions have none. */
static const fn_rows_t k_rows_of[SERVO_FN_COUNT] = {
    [SERVO_FN_HUB]    = ROWS(k_hub_rows),
    [SERVO_FN_LIVE]   = ROWS(k_live_rows),
    [SERVO_FN_SWEEP]  = ROWS(k_sweep_rows),
    [SERVO_FN_TEST]   = { svs_test_rows, SVS_TEST_ROWS },
    [SERVO_FN_RUDDER] = ROWS(k_rudder_rows),
    [SERVO_FN_LIMRUN] = ROWS(k_limrun_rows),
    [SERVO_FN_RAUTO]  = ROWS(k_rauto_rows),
    [SERVO_FN_HITEC]  = ROWS(k_hitec_rows),
};

/* ------------------------------------------------------------ the host */

/** @brief LIVE's rows with the S.BUS rows. */
static const fn_rows_t k_live_sbus = ROWS(k_live_sbus_rows);
/** @brief SWEEP's rows with the S.BUS rows. */
static const fn_rows_t k_sweep_sbus = ROWS(k_sweep_sbus_rows);

/** @brief LIMIT RUN's rows with D RECEIVE. */
static const fn_rows_t k_limrun_d = ROWS(k_limrun_d_rows);
/** @brief RUDDER AUTO's rows with D RECEIVE. */
static const fn_rows_t k_rauto_d = ROWS(k_rauto_d_rows);
/** @brief RUDDER AUTO's rows on a classic Hitec servo. */
static const fn_rows_t k_rauto_c = ROWS(k_rauto_c_rows);

/** @brief The SERVO LABEL list's rows. */
static const fn_rows_t k_label = ROWS(k_label_rows);

/** @brief Whether the SERVO LABEL list shows in the place of the list that
 *         opened it: label_open() sets it; the home tag, svs_list_open(),
 *         svs_profile_open() and svs_list_close() clear it. */
static bool s_label;
/** @brief The scroll of the list under the SERVO LABEL list, px. */
static int s_label_from;

/** @brief Whether a function screen shows the profile in its list's place:
 *         svs_profile_open() sets it, svs_list_open() and svs_list_close()
 *         clear it. */
static bool s_profile;

/** @brief Whether the open list is the profile: the hub's, LIVE's, or the
 *         one svs_profile_open() opened.
 *  @return true when the open list is the profile */
static bool profile_shown(void)
{
    return !s_label && (s.fn == SERVO_FN_HUB || s.fn == SERVO_FN_LIVE
                        || s_profile);
}

/** @brief The function the list is open for, its rows: the SERVO LABEL
 *         list's while it shows, the profile where it shows, LIMIT RUN's and RUDDER AUTO's with D RECEIVE while
 *         their SERVO is HITEC D SERIES.  @return the rows */
static const fn_rows_t *rows_now(void)
{
    if (s_label) {
        return &k_label;
    }
    if (s.fn == SERVO_FN_LIVE) {
        return svs_sbus_bound() ? &k_live_sbus : &k_rows_of[SERVO_FN_LIVE];
    }
    if (s.fn == SERVO_FN_SWEEP && !profile_shown() && svs_sbus_bound()) {
        return &k_sweep_sbus;
    }
    if (profile_shown()) {
        return &k_rows_of[SERVO_FN_HUB];
    }
    if (svs_family_d_receive()) {
        return s.fn == SERVO_FN_RAUTO ? &k_rauto_d : &k_limrun_d;
    }
    if (s.fn == SERVO_FN_RAUTO
        && svs_family_of(SERVO_FN_RAUTO) == SERVO_RAUTO_FAM_HITEC_C) {
        return &k_rauto_c;
    }
    return &k_rows_of[(s.fn < SERVO_FN_COUNT) ? s.fn : SERVO_FN_HUB];
}

/** @brief The open list's row count. @return the count */
static int list_count(void) { return rows_now()->n; }

/** @brief The open list's row @p i. @param i the row @return the row */
static ui_setlist_row_t list_row(int i)
{
    return ui_setlist_table_row(rows_now()->rows, rows_now()->n, i);
}

/**
 * @brief The strip's name: the function's; SERVO's over the profile,
 *         wherever it opened; SERVO LABEL over its list.
 * @return the name in the language in force
 */
static const char *list_name(void)
{
    if (s_label) {
        return TR(SVL_LABEL);
    }
    return svs_fn_name(profile_shown() ? SERVO_FN_HUB : (servo_fn_t)s.fn);
}

/**
 * @brief The line under the name: the port the screen drives.
 * @param out receives the line
 * @param n its size, bytes
 * @param warn receives true for the warning colour: a port, no pin, no link
 * @return true: the strip always has the line
 */
static bool list_line(char *out, size_t n, bool *warn)
{
    *warn = svs_port_line(out, n);
    return true;
}

/**
 * @brief A row changed by a step, the keypad, RESET or DISCARD: HITEC's
 *        SERIES reaches the programmer before its next CONNECT.
 * @param id The setting that changed; SETTING_COUNT for several.
 */
static void list_changed(setting_id_t id)
{
    if (id == SET_HITEC_SERIES || (int)id == SETTING_COUNT) {
        hitec_panel_settings_changed();
    }
}

/**
 * @brief RESET: the list's own settings to their defaults.
 *
 * On the hub also the profile to STANDARD PWM at 50Hz, TRIM 0, TRAVEL 90°,
 * REVERSE and HV SERVO off, as at a restart; on TEST HV SERVO off; on the
 * SERVO LABEL list ID PREFIX to its default, DUT NAME and the active servo
 * stay.
 */
static void list_reset(void)
{
    /* Nothing on a bench gone live under the list in the frame of the
     * hold: the list's rule, the profile's included. */
    if (svs_profile_refused()) {
        return;
    }
    if (s_label) {
        settings_set_text(SET_TEXT_SERVO_PREFIX,
                          settings_text_default(SET_TEXT_SERVO_PREFIX));
        ++s.sl_rev;
        return;
    }
    const fn_rows_t *r = rows_now();
    setting_id_t ids[24] = { 0 };
    int k = 0;
    for (int i = 0; i < r->n && k < 24; ++i) {
        if (r->rows[i].kind == UI_SL_SETTING) {
            ids[k++] = r->rows[i].id;
        }
    }
    settings_reset_rows(ids, k);
    if (s.fn == SERVO_FN_TEST && !s_profile) {
        s.test_hv = false;      /* TEST's HV SERVO row, off as at a restart */
    }
    if (profile_shown()) {
        s.trim_us = 0;
        s.travel_deg = 90.0f;
        s.reverse = false;
        s.test_hv = false;
        s.type = -1;            /* the pulses go back with the type */
        apply_profile(0, k_types[0].default_hz);
    }
    list_changed((setting_id_t)SETTING_COUNT);
    ++s.sl_rev;
}

/** @brief Why a setting's row takes no press now: TEST's length and HV
 *         steps.  @param id the setting @return the reason, or NULL */
static const char *list_locked(setting_id_t id)
{
    if (settings_safe_only(id) && settings_held(id)) {
        return TR(MO_SET_SAFE_ONLY);    /* S.BUS SCALE while ARMED */
    }
    return (s.fn == SERVO_FN_TEST && !s_profile) ? svs_test_locked(id)
                                                 : NULL;
}

/** @brief A change the list shows: its count moves. */
static void list_invalidate(void)
{
    ++s.sl_rev;
}


/** @brief The leave warning's SAVE and DISCARD: the list closes. */
static void list_way_out(void) { svs_list_close(); }

/** @brief The SERVO lists' host (ui_setlist.h). */
static const ui_setlist_host_t k_host = {
    .count      = list_count,
    .row        = list_row,
    .headings   = true,
    .name       = list_name,
    .name_line  = list_line,
    .reset      = list_reset,
    .locked     = list_locked,
    .changed    = list_changed,
    .invalidate = list_invalidate,
    .way_out    = list_way_out,
};

/** @brief A tap on SERVO LABEL: its list in the place of the list shown. */
static void label_open(void)
{
    if (s_label) {
        return;
    }
    s_label_from = s.sl.scroll;
    s_label = true;
    ui_setlist_init(&s.sl, &k_host);
    ui_setlist_open(&s.sl);
}

/** @brief The home tag over the SERVO LABEL list: the list that opened it,
 *         at the scroll it had.  A change stays unsaved there, and that
 *         list's leave warning holds it. */
static void label_back(void)
{
    s_label = false;
    ui_setlist_init(&s.sl, &k_host);
    ui_setlist_open(&s.sl);
    s.sl.scroll = s_label_from;
    ui_setlist_clamp(&s.sl);
}

void svs_lists_init(void)
{
    s_profile = false;
    s_label = false;
    ui_setlist_init(&s.sl, &k_host);
}

bool svs_list_offered(void)
{
    switch ((servo_fn_t)s.fn) {
    case SERVO_FN_KST:
        return true;
    default:
        return k_rows_of[(s.fn < SERVO_FN_COUNT) ? s.fn : 0].n > 0;
    }
}

/*
 * A press held anywhere on the screen keeps its finger: a list or the PORT
 * list would take every event, the press's release among them.  A hold
 * would then fire without its finger, a tap's control would stay latched,
 * and a later contact that reuses the id would act on it.  A press on a
 * programmer's session is one too: its holds write, restore and leave,
 * and CONNECT takes the port the tester names.
 */
bool svs_press_held(void)
{
    return svs_hold_down() || kx_is_down() || rauto_pressed()
           || rudder_pressed() || s.ov_have || svs_dragging()
           || s.speed.dragging || kst_panel_pressed() || hitec_panel_pressed()
           || ready_pressed() || prog_write_pressed() || lk_pressed()
           || lkr_pressed();
}

const char *svs_list_bench_why(void)
{
    /* A run's own profile stands until the person's is back. */
    if (svs_run_giving()) {
        return ui_servo_str(SERVO_STR_START_BUSY);
    }
    /* A session that holds its port owns its settings: HITEC's SERIES and
     * KST's EXPERT MODE are the programmer's until LEAVE. */
    if (prog_holds()) {
        return TR(OUT_PORT_HELD);
    }
    if (s.fn == SERVO_FN_HUB) {
        return NULL;
    }
    if (svs_arm_stops() || svs_sweeping() || svs_seq_busy()
        || svs_test_running() || svs_lim_running()
        || svs_rauto_running()) {
        return TR(FOOT_SETTINGS_SAFE);
    }
    return NULL;
}

bool svs_profile_refused(void)
{
    const char *why = svs_list_bench_why();
    if (why == NULL) {
        return false;
    }
    ui_action_refused(why);
    return true;
}

const char *svs_list_refused(void)
{
    if (svs_press_held()) {
        return TR(FOOT_PRESS_HELD);
    }
    return svs_list_bench_why();
}

void svs_list_open(void)
{
    if (!svs_list_offered() || svs_list_refused() != NULL) {
        return;
    }
    s_profile = false;
    s_label = false;
    close_panels();
    switch ((servo_fn_t)s.fn) {
    case SERVO_FN_KST:
        s.run_list = RL_KST;
        break;
    default:
        ui_setlist_init(&s.sl, &k_host);
        ui_setlist_open(&s.sl);
        break;
    }
    ++s.sl_rev;
    ++s.ctrl_rev;
    servo_invalidate();
}

void svs_list_close(void)
{
    s_profile = false;
    s_label = false;
    if (s.sl.open || ui_setlist_covered(&s.sl)) {
        ui_setlist_close(&s.sl);
        ++s.sl_rev;
        servo_invalidate();
    }
}

bool svs_list_shown(void) { return s.sl.open; }

void svs_profile_open(int row)
{
    const char *why = svs_list_refused();
    if (why != NULL) {
        ui_action_refused(why);
        return;
    }
    close_panels();
    s_label = false;
    s_profile = s.fn != SERVO_FN_HUB && s.fn != SERVO_FN_LIVE;
    ui_setlist_init(&s.sl, &k_host);
    ui_setlist_open(&s.sl);
    ui_setlist_scroll_to(&s.sl, (row > 0 && row < SVS_PROF_ROWS) ? row : 0);
    ++s.sl_rev;
    ++s.ctrl_rev;
    servo_invalidate();
}

bool svs_profile_shown(void) { return s.sl.open && profile_shown(); }

bool svs_list_back(void)
{
    if (!s.sl.open) {
        return false;
    }
    if (ui_setlist_back(&s.sl)) {
        ++s.sl_rev;
        return true;
    }
    if (s_label) {
        label_back();
        return true;
    }
    if (ui_setlist_warn(&s.sl)) {
        ++s.sl_rev;
        return true;
    }
    svs_list_close();
    return true;
}

/**
 * @brief The editors a row of the list opened over it, shut without
 *        applying: the screen's keypad (the profile's pulses, TRIM, TRAVEL,
 *        a custom RATE; CURRENT's SET A), its keyboard, its choice list
 *        (TYPE, RATE), the profile's warning and a typed set point's
 *        question.  A question the list did not open -- OUTPUT ON's HV
 *        warning, a restore, TEST's -- stays, and so does its press.
 */
static void close_list_editors(void)
{
    const bool keep_ask = s.ask.open && s.ask.purpose != ASK_SET;
    if (s.ov_have
        && !(keep_ask && (s.ov_pressed == OP_ASK_APPLY
                          || s.ov_pressed == OP_ASK_CANCEL))) {
        ov_let_go();
    }
    ui_keypad_close(&s.kp);
    ui_textkey_close(&s.tk);
    s.kp_target = KT_NONE;
    s.ch.open   = false;
    s.warn.open = false;
    s.warn.down = false;
    ui_hold_reset(&s.warn.hold);
    if (!keep_ask) {
        s.ask.open = false;
        s.ask.down = false;
        ui_hold_reset(&s.ask.hold);
    }
    ++s.ctrl_rev;
}

void svs_list_tick(float dt_s)
{
    /* A list or a page of rows closes as the bench goes live under it, a
     * run starts or a session takes its port: the screen's output shows
     * again, and a press on a row is dropped with its page.  The editors
     * a row opened over the list close with it, nothing typed or picked
     * in them taken: the profile opened on a function screen is SAFE-only
     * through its keypad, its choice list and its warning too. */
    if ((s.sl.open || ui_setlist_covered(&s.sl) || s.run_list != RL_NONE)
        && svs_list_bench_why() != NULL) {
        if (s.sl.open || ui_setlist_covered(&s.sl)) {
            close_list_editors();
        }
        svs_list_close();
        if (s.run_list != RL_NONE) {
            s.run_list = RL_NONE;
            close_panels();
            ov_let_go();
            ++s.test_rev;
            servo_invalidate();
        }
        return;
    }
    if (s.sl.open) {
        ui_setlist_tick(&s.sl, dt_s);
        servo_label_tick();
    }
}

/* ------------------------------------------------------------ for tests */

const ui_setlist_t *servo_screen_list(void) { return &s.sl; }
