/**
 * @file hitec_panel_text.c
 * @brief The texts of the Hitec programmer's overlay: the rows' labels, the
 *        values as read, the PORT row, the state line and the messages.
 *
 * Hitec is a name or trademark of its owner; it is used here only to say
 * which servos this overlay works with.  The state and the seam are
 * hitec_panel_int.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "hitec_panel.h"

#include <stdio.h>
#include <string.h>

#include "hitec_move.h"
#include "hitec_reg.h"
#include "link_pages.h"
#include "port_name.h"
#include "prog_choice.h"
#include "prog_node.h"
#include "supply_refusal.h"
#include "ui_text.h"

/* Last: its layout macros and hp, the state, which no header included
 * after it may meet. */
#include "hitec_panel_int.h"

/** @brief The classic model name row, as hitec_panel.c names it. */
#define W_NAME ((uint8_t)HITEC_P_COUNT)
/** @brief The degree sign, UTF-8. */
#define DEG "\xc2\xb0"

/* ----------------------------------------------------------------- labels */

/**
 * @brief The series' name.
 * @param series hitec_family_t
 * @return the text
 */
static const char *series_name(uint8_t series)
{
    return series == (uint8_t)HITEC_CLASSIC ? TR(HP_SERIES_C)
                                            : TR(HP_SERIES_D);
}

const char *hpn_servo_name(void)
{
    const hitec_model_t *m = hitec_prog_model(&hp.prog);
    /* Static: the caller copies it. */
    static char servo[24];
    const char *name;

    if (m == NULL) {
        return "";
    }
    name = hitec_model_name(m->model);
    if (name[0] != '\0') {
        snprintf(servo, sizeof(servo), "%s", name);
    } else if (m->name[0] != '\0') {
        snprintf(servo, sizeof(servo), "%.14s", m->name);
    } else {
        snprintf(servo, sizeof(servo), "SERVO %u", (unsigned)m->number);
    }
    return servo;
}

const char *hpn_label(const hpn_row_t *r)
{
    return r->label >= 0 ? ui_tr((ui_text_id_t)r->label) : r->name;
}

/* ------------------------------------------------------------------ values */

const char *hpn_choice_text(uint8_t id, int32_t value)
{
    switch (id) {
    case HITEC_P_D_DIRECTION:
    case HITEC_P_C_DIRECTION:
        return value == HITEC_CCW ? "CCW" : "CW";
    case HITEC_P_C_RESOLUTION:
        return value == HITEC_RES_HIGH ? TR(HP_RES_HIGH) : TR(HP_RES_NORMAL);
    case HITEC_P_C_CHECKSUM:
        return value == HITEC_SUM_OK ? "OK" : TR(HP_SUM_BAD_V);
    default:
        return value == HITEC_ON ? TR(ON) : TR(OFF);
    }
}

/**
 * @brief A decoded value in its unit, with the stored value beside it where
 *        the two differ and @p with_raw asks for it.
 * @param id       hitec_param_t
 * @param unit     hitec_unit_t
 * @param v        the value
 * @param with_raw the stored value in brackets
 * @param out      the text
 * @param n        bytes at @p out
 */
static void fmt_value(uint8_t id, uint8_t unit, const hitec_value_t *v,
                      bool with_raw, char *out, size_t n)
{
    const long val = (long)v->value;
    const unsigned long raw = (unsigned long)v->raw;
    char shown[40];
    bool beside = with_raw;

    switch (unit) {
    case HITEC_UNIT_COUNTS: {
        /* 220 degrees over 16383 counts, 8192 the center, in tenths. */
        const long d = (val - 8192L) * 2200L;
        const long tenths = (d >= 0 ? d + 8191L : d - 8191L) / 16383L;

        if (with_raw) {
            snprintf(shown, sizeof(shown), "%ld  %c%ld.%ld" DEG, val,
                     tenths < 0 ? '-' : '+',
                     (tenths < 0 ? -tenths : tenths) / 10,
                     (tenths < 0 ? -tenths : tenths) % 10);
        } else {
            snprintf(shown, sizeof(shown), "%ld", val);
        }
        beside = false;
        break;
    }
    case HITEC_UNIT_PERCENT:
        snprintf(shown, sizeof(shown), "%ld%%", val);
        break;
    case HITEC_UNIT_STEP:
        snprintf(shown, sizeof(shown), "%ld", val);
        break;
    case HITEC_UNIT_CHOICE:
        snprintf(shown, sizeof(shown), "%s", hpn_choice_text(id, v->value));
        break;
    case HITEC_UNIT_FS_US:
        if (val == HITEC_FS_LIMP) {
            snprintf(shown, sizeof(shown), "%s", TR(HP_FS_LIMP));
        } else if (val == HITEC_FS_OFF) {
            snprintf(shown, sizeof(shown), "%s", TR(OFF));
        } else {
            snprintf(shown, sizeof(shown), "%ldus", val);
        }
        break;
    case HITEC_UNIT_OVERLOAD:
        if (val == HITEC_OVERLOAD_OFF) {
            snprintf(shown, sizeof(shown), "%s", TR(OFF));
        } else {
            snprintf(shown, sizeof(shown), "%ld%%", val);
        }
        break;
    case HITEC_UNIT_QUARTER_US:
        snprintf(shown, sizeof(shown), "%ld.%02ldus", val / 4L,
                 (val % 4L) * 25L);
        break;
    case HITEC_UNIT_DATE:
        snprintf(shown, sizeof(shown), "%04ld-%02ld-%02ld", val / 10000L,
                 val / 100L % 100L, val % 100L);
        beside = false;
        break;
    case HITEC_UNIT_NUMBER:
        snprintf(shown, sizeof(shown), "%07ld", val);
        beside = false;
        break;
    default:
        /* RAW: the register as a number, a D series one in hexadecimal
         * too. */
        if (id == HITEC_P_C_VERSION) {
            snprintf(shown, sizeof(shown), "0x%02lX", raw & 0xFFul);
        } else if (id == HITEC_P_D_MODEL || id == HITEC_P_D_ID
                   || id == HITEC_P_C_LEFT_END || id == HITEC_P_C_RIGHT_END
                   || id == HITEC_P_C_FS_POSITION) {
            snprintf(shown, sizeof(shown), "%lu", raw);
        } else {
            snprintf(shown, sizeof(shown), "%lu  0x%04lX", raw,
                     raw & 0xFFFFul);
        }
        beside = false;
        break;
    }
    if (beside) {
        snprintf(out, n, "%s (%lu)", shown, raw);
    } else {
        snprintf(out, n, "%s", shown);
    }
}

void hpn_fmt_param(uint8_t id, int32_t value, char *out, size_t n)
{
    const hitec_param_info_t *info =
        hitec_param(hitec_prog_layout(&hp.prog), id);
    hitec_value_t v;

    v.value = value;
    v.raw = (uint32_t)value;
    fmt_value(id, info != NULL ? info->unit : (uint8_t)HITEC_UNIT_RAW, &v,
              false, out, n);
}

const char *hpn_param_label(uint8_t id)
{
    const char *label = "";

    for (int i = 0; i < HP_ROW_COUNT && label[0] == '\0'; ++i) {
        const hpn_row_t *r = &hpn_rows[i];

        if (r->kind == K_SHOW && r->what == id && hpn_row_shown(r)) {
            label = hpn_label(r);
        }
    }
    return label;
}

/**
 * @brief Parameter @p id of @p img as a line's value: decoded, or RAW.
 * @param id  hitec_param_t
 * @param img the image
 * @param out the text
 * @param n   bytes at @p out
 */
static void image_value(uint8_t id, const hitec_image_t *img, char *out,
                        size_t n)
{
    hitec_value_t v = { 0 };

    /* Both images come from a full read: a value is decoded or RAW. */
    if (hitec_param_get(img, hitec_prog_layout(&hp.prog), id, &v)
        == HITEC_GET_OK) {
        hpn_fmt_param(id, v.value, out, n);
    } else {
        snprintf(out, n, "RAW %lu", (unsigned long)v.raw);
    }
}

void hpn_change_line(uint8_t id, const hitec_image_t *img, char *out,
                     size_t n)
{
    char was[40];
    char now[40];

    image_value(id, hitec_prog_servo(&hp.prog), was, sizeof(was));
    image_value(id, img, now, sizeof(now));
    snprintf(out, n, "%s: %s -> %s", hpn_param_label(id), was, now);
}

bool hpn_row_edited(const hpn_row_t *r)
{
    return r->kind == K_SHOW && r->what < (uint8_t)HITEC_P_COUNT
           && hitec_prog_differs(&hp.prog, NULL, r->what);
}

/**
 * @brief The classic model's name: Hitec's, the name cells as read, or
 *        "--".
 * @param out the text
 * @param n   bytes at @p out
 */
static void name_value(char *out, size_t n)
{
    const hitec_model_t *m = hitec_prog_model(&hp.prog);
    const char *name = m != NULL ? hitec_model_name(m->model) : "";

    if (m == NULL) {
        snprintf(out, n, "--");
    } else if (name[0] != '\0') {
        snprintf(out, n, "%s", name);
    } else {
        snprintf(out, n, "%s", m->name[0] != '\0' ? m->name : "?");
    }
}

ui_text_id_t hitec_panel_port_text(void)
{
    const hitec_prog_state_t st = hitec_prog_state(&hp.prog);

    return st == HITEC_PROG_OTHER ? TX_HP_RELEASE
           : st == HITEC_PROG_HELD ? TX_KP_LEAVE
           : st == HITEC_PROG_OPENING || st == HITEC_PROG_ENTERING
                 || st == HITEC_PROG_READING
                 || st == HITEC_PROG_RECORDING
                 || st == HITEC_PROG_BACKUP
                 || st == HITEC_PROG_WRITING ? TX_KP_ABORT
           : st == HITEC_PROG_CLEARING || st == HITEC_PROG_LEAVING
                 || st == HITEC_PROG_RELEASING
                 || st == HITEC_PROG_MOVING ? TX_KP_WAIT
           /* Named as the press it takes: head_cell(). */
           : st == HITEC_PROG_PWM && hpn_switches_supply()
                 ? TX_PNP_HOLD_CONNECT : TX_KP_CONNECT;
}

/**
 * @brief The text on an action row's button.
 * @param r   the row
 * @param out the text
 * @param n   bytes at @p out
 */
static void act_value(const hpn_row_t *r, char *out, size_t n)
{
    const hitec_prog_t *p = &hp.prog;
    const hitec_prog_state_t st = hitec_prog_state(p);

    switch (r->what) {
    case A_PORT:
        snprintf(out, n, "%s", ui_tr(hitec_panel_port_text()));
        break;
    case A_SERIES:
        snprintf(out, n, "%s", series_name(hitec_prog_series(p)));
        break;
    case A_READ:
        snprintf(out, n, "%s", TR(KP_READ_ALL));
        break;
    case A_MORE:
    case A_RESTORE:
    case A_FILES:
        snprintf(out, n, "%s", TR(KP_CHOOSE));
        break;
    case A_FIND:
        /* Two keys, each with its own label (act_cell() of hitec_panel_draw.c). */
        snprintf(out, n, "%s", TR(HP_FIND));
        break;
    case A_MOVE:
        snprintf(out, n, "%s", hitec_prog_move_on(p) ? TR(ON)
                               : st == HITEC_PROG_MOVING ? TR(KP_WAIT)
                                                         : TR(OFF));
        break;
    case A_WRITE: {
        const unsigned c = hitec_prog_changes(p);

        if (c == 1u) {
            snprintf(out, n, "%s", TR(KP_WRITE_ONE));
        } else {
            snprintf(out, n, TR(KP_WRITE_N), c);
        }
        break;
    }
    default:
        snprintf(out, n, "%s", TR(HP_CLEAR));
        break;
    }
}

void hpn_value_text(const hpn_row_t *r, char *out, size_t n, bool *warn)
{
    /* The draft: the servo read with the edits. */
    const hitec_image_t *img = hitec_prog_draft(&hp.prog);
    const char *mark = hpn_row_edited(r) ? "*" : "";
    const uint8_t layout = hitec_prog_layout(&hp.prog);
    const hitec_param_info_t *info;
    hitec_value_t v;
    hitec_get_t got;

    *warn = false;
    if (r->kind == K_ACT) {
        act_value(r, out, n);
        return;
    }
    if (r->what == W_NAME) {
        name_value(out, n);
        return;
    }
    info = hitec_param(layout, r->what);
    got = img != NULL && info != NULL
              ? hitec_param_get(img, layout, r->what, &v)
              : HITEC_GET_UNKNOWN;
    if (got == HITEC_GET_RAW) {
        /* Fits no encoding: the stored value, as it is. */
        *warn = true;
        snprintf(out, n, "%sRAW %lu", mark, (unsigned long)v.raw);
    } else if (got == HITEC_GET_OK) {
        char shown[HITEC_PANEL_LINE];

        fmt_value(r->what, info->unit, &v, true, shown, sizeof(shown));
        snprintf(out, n, "%s%s", mark, shown);
    } else {
        /* Not read, or a parameter the layout lacks. */
        snprintf(out, n, "--");
    }
}

/* -------------------------------------------------------------- PORT row */

bool hpn_port_unbound(void)
{
    const hitec_prog_t *p = &hp.prog;

    return hitec_prog_state(p) == HITEC_PROG_PWM
           && (!hitec_prog_on_port(p) || hitec_prog_pin(p) == HITEC_PROG_NO_PIN);
}

/**
 * @brief The supply a CONNECT asks, or the session's, into @p out.
 * @param out the text
 * @param n   bytes at @p out
 */
static void supply_text(char *out, size_t n)
{
    const hitec_prog_t *p = &hp.prog;
    const bool held = p->owned;
    const unsigned mv = held ? p->mv_open : hitec_prog_mv(p);
    const unsigned ma = held ? p->ma_open : hitec_prog_ma(p);

    if (prog_node_fixed_5v() >= 0) {
        /* The carrier's buck: 5V whatever is set. */
        snprintf(out, n, "%s", TR(HP_SUPPLY_5V_FIXED));
    } else if (!hitec_prog_rail(p)) {
        /* After the receive mode: 19 cells, as the head's line holds. */
        snprintf(out, n, "%s", TR(HP_SUPPLY_KEPT));
    } else {
        snprintf(out, n, "%u.%uV %umA", mv / 1000u, mv % 1000u / 100u, ma);
    }
}

port_place_t hpn_session_place(void)
{
    const uint8_t pin = hitec_prog_pin(&hp.prog);
    return (port_place_t){
        .node = (uint8_t)prog_node_k(),
        .port = (uint8_t)(hitec_prog_port(&hp.prog) + 1u),
        .gpio = (pin == HITEC_PROG_NO_PIN) ? PORT_NAME_NO_PIN : pin,
    };
}

bool hpn_port_line(int i, char *out, size_t n)
{
    const hitec_prog_t *p = &hp.prog;
    const hitec_prog_state_t st = hitec_prog_state(p);
    char at[40];

    if (i < 0 || i > 1) {
        return false;
    }
    if (prog_node_k() != 0u && i == 0) {
        /* A servo node port: its name, or why CONNECT is refused there. */
        const char *why = hpn_node_why();
        if (why != NULL) {
            snprintf(out, n, "%s", why);
        } else {
            (void)prog_node_name(at, sizeof(at));
            snprintf(out, n, "%s  %s", at, series_name(hitec_prog_series(p)));
        }
        return true;
    }
    if (st != HITEC_PROG_OTHER && !p->owned && !hitec_prog_on_port(p)) {
        if (i == 0 && prog_choice_wanted()) {
            port_name_bench_port(prog_choice_port(), PORT_NAME_NO_PIN,
                           PORT_NAME_LONG, at, sizeof(at));
            snprintf(out, n, "%s  %s", at, series_name(hitec_prog_series(p)));
        } else {
            snprintf(out, n, "%s", i == 0 ? TR(HP_PORT_NONE) : "");
        }
        return true;
    }
    port_name_session(hpn_session_place(), PORT_NAME_LONG, at, sizeof(at));
    if (i == 0) {
        snprintf(out, n, "%s  %s", at,
                 st == HITEC_PROG_OTHER ? TR(HP_HELD)
                                        : series_name(hitec_prog_series(p)));
        return true;
    }
    if (st == HITEC_PROG_OTHER) {
        snprintf(out, n, "%s", TR(HP_OTHER_LINE));
        return true;
    }
    {
        char supply[40];

        supply_text(supply, sizeof(supply));
        if (hitec_prog_series(p) == (uint8_t)HITEC_D) {
            snprintf(out, n, "%s  %s",
                     hitec_prog_precharge(p) ? "RX PRECHARGE" : "RX PULL-UP",
                     supply);
        } else {
            snprintf(out, n, "%s", supply);
        }
    }
    return true;
}

/* ------------------------------------------------------------ state line */

/**
 * @brief The session's port in the state line: `J1-1`, or on a module as the
 *        rest of the page names it, `GPIO 13 PROG PORT 1`.
 * @param out the name
 * @param n   bytes at @p out
 */
static void port_in_line(char *out, size_t n)
{
    port_name_session(hpn_session_place(), PORT_NAME_LINE, out, n);
}

/**
 * @brief The state line while the tester has the port.
 * @param out the text
 * @param n   bytes at @p out
 */
static void pwm_line(char *out, size_t n)
{
    const hitec_prog_t *p = &hp.prog;
    char port[PORT_NAME_SESSION_SIZE];
    const unsigned mv = hitec_prog_mv(p);

    port_in_line(port, sizeof(port));
    if (prog_choice_offered() && prog_choice_lock_line(out, n)) {
        /* The carrier's PORT row is locked: why. */
    } else if (!hitec_prog_on_port(p) && prog_choice_wanted()) {
        const char *why = prog_choice_no_session();
        snprintf(out, n, "%s", why != NULL ? why : TR(OUT_PORT_NOT_READ));
    } else if (!hitec_prog_on_port(p)) {
        snprintf(out, n, "%s", TR(KP_NEED_TARGET));
    } else if (prog_node_fixed_5v() >= 0) {
        snprintf(out, n, TR(KP_STATE_PWM_5V), port,
                 (unsigned)prog_node_fixed_5v());
    } else if (hitec_prog_rail(p)) {
        snprintf(out, n, TR(KP_STATE_PWM), port, mv / 1000u,
                 mv % 1000u / 100u, (unsigned)hitec_prog_ma(p));
    } else {
        snprintf(out, n, TR(KP_STATE_PWM_AS_IS), port);
    }
}

/**
 * @brief The state line while the port is this panel's and nothing runs.
 * @param out the text
 * @param n   bytes at @p out
 */
static void held_line(char *out, size_t n)
{
    const hitec_prog_t *p = &hp.prog;
    char port[PORT_NAME_SESSION_SIZE];

    port_in_line(port, sizeof(port));
    if (hitec_prog_stopped(p)) {
        snprintf(out, n, "%s", p->f.stopped ? TR(HP_ST_STOP_LATCHED)
                                            : TR(HP_ST_STOPPED));
    } else if (!hitec_prog_in_mode(p)) {
        snprintf(out, n, TR(HP_ST_NOT_IN_MODE), port);
    } else if (p->f.supply_read) {
        snprintf(out, n, TR(KP_STATE_PROG_V), port,
                 (unsigned)(p->f.out_mv / 1000u),
                 (unsigned)(p->f.out_mv % 1000u / 10u),
                 (unsigned)p->f.out_ma);
    } else {
        snprintf(out, n, TR(KP_STATE_PROGRAMMING), port);
    }
}

/**
 * @brief The state line while a write runs: the step, the save, the check.
 * @param out the text
 * @param n   bytes at @p out
 */
static void writing_line(char *out, size_t n)
{
    const hitec_prog_t *p = &hp.prog;
    unsigned done = 0;
    unsigned total = 0;
    uint8_t kind = 0;

    (void)hitec_prog_write_progress(p, &done, &total, &kind);
    if (kind == (uint8_t)HITEC_STEP_D_SAVE
        || kind == (uint8_t)HITEC_STEP_D_REBOOT) {
        snprintf(out, n, "%s", TR(HP_ST_SAVE));
    } else if (kind == 0xFFu) {
        snprintf(out, n, TR(HP_ST_CHECK),
                 p->ses.done < p->ses.total ? p->ses.done + 1u : p->ses.done,
                 (unsigned)p->ses.total);
    } else {
        snprintf(out, n, TR(HP_ST_WRITE), done + 1u, total);
    }
}

void hpn_state_line(char *out, size_t n)
{
    const hitec_prog_t *p = &hp.prog;
    const bool classic = hitec_prog_series(p) == (uint8_t)HITEC_CLASSIC;
    unsigned done = 0;
    unsigned total = 0;
    char port[PORT_NAME_SESSION_SIZE];

    switch (hitec_prog_state(p)) {
    case HITEC_PROG_DOWN:
        snprintf(out, n, "%s", TR(KP_ST_DOWN));
        break;
    case HITEC_PROG_NO_PAGE:
        snprintf(out, n, "%s", TR(HP_NO_PAGE));
        break;
    case HITEC_PROG_SYNC:
        snprintf(out, n, "%s", TR(KP_STATE_SYNC));
        break;
    case HITEC_PROG_PWM:
        pwm_line(out, n);
        break;
    case HITEC_PROG_OTHER:
        snprintf(out, n, "%s", TR(HP_HELD_OTHER));
        break;
    case HITEC_PROG_OPENING:
        port_in_line(port, sizeof(port));
        snprintf(out, n, TR(KP_STATE_ENTERING), port);
        break;
    case HITEC_PROG_ENTERING:
        snprintf(out, n, "%s",
                 classic ? TR(HP_ST_ENTRY_C)
                 : hitec_prog_rail(p) ? TR(HP_ST_ENTRY_D) : TR(HP_ST_MODEL));
        break;
    case HITEC_PROG_HELD:
        held_line(out, n);
        break;
    case HITEC_PROG_READING:
        if (hitec_prog_retry_code(p) != 0u) {
            snprintf(out, n, TR(HP_BAD_ANSWER), hitec_prog_retry_code(p));
        } else {
            (void)hitec_prog_progress(p, &done, &total);
            snprintf(out, n,
                     hitec_prog_rereading(p) ? TR(HP_ST_REREAD)
                                             : TR(HP_ST_READ),
                     done < total ? done + 1u : done, total);
        }
        break;
    case HITEC_PROG_CLEARING:
        snprintf(out, n, "%s", TR(HP_ST_CLEARING));
        break;
    case HITEC_PROG_LEAVING:
        snprintf(out, n, "%s", classic ? TR(HP_ST_LEAVE_C)
                                       : TR(HP_ST_LEAVE_D));
        break;
    case HITEC_PROG_RECORDING:
        snprintf(out, n, "%s", TR(HP_ST_RECORD));
        break;
    case HITEC_PROG_BACKUP:
        snprintf(out, n, "%s", TR(HP_ST_BACKUP));
        break;
    case HITEC_PROG_WRITING:
        writing_line(out, n);
        break;
    case HITEC_PROG_MOVING:
        /* Off the TRAVEL tab the loop is at its end. */
        snprintf(out, n, "%s", TR(HP_LIVE_ENDING));
        break;
    default:
        snprintf(out, n, "%s", TR(HP_ST_RELEASING));
        break;
    }
}

/* -------------------------------------------------------------- messages */

/** @brief A message's first line and, where it has one, its second. */
static const int16_t k_lines[HITEC_PROG_MSG_COUNT][2] = {
    [HITEC_PROG_MSG_NONE]          = { -1, -1 },
    [HITEC_PROG_MSG_READ]          = { -1, -1 },
    [HITEC_PROG_MSG_DOWN]          = { TX_KP_ST_DOWN, -1 },
    [HITEC_PROG_MSG_NO_PAGE]       = { TX_HP_NO_PAGE, TX_HP_NO_PAGE_2 },
    [HITEC_PROG_MSG_BUSY]          = { TX_KP_ST_BUSY, -1 },
    [HITEC_PROG_MSG_NEED_DISARM]   = { TX_KP_M_NEED_DISARM, -1 },
    [HITEC_PROG_MSG_STOP_LATCHED]  = { TX_HP_STOP_LATCHED, -1 },
    [HITEC_PROG_MSG_NEED_TARGET]   = { TX_KP_NEED_TARGET, TX_KP_NEED_TARGET_2 },
    [HITEC_PROG_MSG_NO_PIN]        = { TX_KP_R_NO_PIN, -1 },
    [HITEC_PROG_MSG_RX_PENDING]    = { TX_HP_RX_PENDING, -1 },
    [HITEC_PROG_MSG_NEED_PD_C]     = { TX_HP_NEED_PD_C, -1 },
    [HITEC_PROG_MSG_SUPPLY_CAPS]   = { TX_KP_M_SUPPLY_CAPS,
                                       TX_KP_M_SUPPLY_CAPS_2 },
    [HITEC_PROG_MSG_HELD_KST]      = { TX_HP_HELD_KST, -1 },
    [HITEC_PROG_MSG_HELD_OTHER]    = { TX_HP_HELD_OTHER, TX_HP_RELEASE_HINT },
    [HITEC_PROG_MSG_NO_C]          = { TX_HP_NO_C, -1 },
    [HITEC_PROG_MSG_NO_D]          = { TX_HP_NO_D, -1 },
    [HITEC_PROG_MSG_ENTRY_BAD]     = { TX_HP_ENTRY_BAD, -1 },
    [HITEC_PROG_MSG_READ_FAIL]     = { -1, -1 },
    [HITEC_PROG_MSG_NOT_IN_MODE]   = { TX_HP_NOT_IN_MODE, -1 },
    [HITEC_PROG_MSG_STOPPED]       = { TX_HP_ST_STOPPED, -1 },
    [HITEC_PROG_MSG_ERROR]         = { TX_PROG_ST_ERROR, -1 },
    [HITEC_PROG_MSG_OFF_ASKED]     = { TX_PROG_ST_OFF, -1 },
    [HITEC_PROG_MSG_MOVED]         = { TX_PROG_ST_MOVED, -1 },
    [HITEC_PROG_MSG_ABORTED]       = { TX_HP_ABORTED, -1 },
    [HITEC_PROG_MSG_CLEARED]       = { TX_HP_CLEARED, -1 },
    [HITEC_PROG_MSG_UNSAFE]        = { TX_HP_UNSAFE, TX_HP_UNSAFE_2 },
    [HITEC_PROG_MSG_LEFT]          = { TX_KP_M_LEFT, -1 },
    [HITEC_PROG_MSG_RELEASED]      = { -1, -1 },
    [HITEC_PROG_MSG_SESSION_ENDED] = { TX_HP_SESSION_ENDED, -1 },
    [HITEC_PROG_MSG_TIMEOUT]       = { TX_HP_TIMEOUT, -1 },
    [HITEC_PROG_MSG_NO_ANSWER]     = { TX_HP_NO_ANSWER, -1 },
    [HITEC_PROG_MSG_RESTARTED]     = { TX_HP_RESTARTED, -1 },
    [HITEC_PROG_MSG_NACK]          = { -1, -1 },
    [HITEC_PROG_MSG_REFUSED]       = { -1, -1 },
    [HITEC_PROG_MSG_NO_LINE]       = { TX_HP_NO_LINE, -1 },
    [HITEC_PROG_MSG_SUPPLY]        = { TX_HP_SUPPLY, -1 },
    [HITEC_PROG_MSG_UNKNOWN]       = { -1, -1 },
    [HITEC_PROG_MSG_WRITTEN]       = { -1, -1 },
    [HITEC_PROG_MSG_REPAIRED]      = { TX_HP_REPAIRED, -1 },
    [HITEC_PROG_MSG_RESTORED]      = { TX_HP_RESTORED, -1 },
    [HITEC_PROG_MSG_WRITE_OFF]     = { TX_HP_WRITE_OFF, -1 },
    [HITEC_PROG_MSG_NOT_READ]      = { TX_HP_M_NOT_READ, -1 },
    [HITEC_PROG_MSG_MUST_READ]     = { TX_HP_MUST_READ, -1 },
    [HITEC_PROG_MSG_NO_CHANGES]    = { TX_HP_NO_CHANGES, -1 },
    [HITEC_PROG_MSG_EDITS_PENDING] = { TX_HP_EDITS_PENDING, -1 },
    [HITEC_PROG_MSG_EDIT_REFUSED]  = { -1, -1 },
    [HITEC_PROG_MSG_RECORD_FAILED] = { TX_KP_M_STORE_FAILED, -1 },
    [HITEC_PROG_MSG_WRITE_CUT]     = { -1, -1 },
    [HITEC_PROG_MSG_VERIFY_FAIL]   = { TX_HP_VERIFY_FAIL, -1 },
    [HITEC_PROG_MSG_RECORD]        = { -1, -1 },
    [HITEC_PROG_MSG_REC_SAME]      = { -1, -1 },
    [HITEC_PROG_MSG_REC_DONE]      = { -1, -1 },
    [HITEC_PROG_MSG_REC_MIX]       = { TX_KP_M_INCONSISTENT, TX_HP_REC_MIX_2 },
    [HITEC_PROG_MSG_REC_OTHER]     = { -1, -1 },
    [HITEC_PROG_MSG_RECORD_HELD]   = { TX_HP_RECORD_HELD, -1 },
    [HITEC_PROG_MSG_FORGOTTEN]     = { TX_KP_M_FORGOTTEN, -1 },
    [HITEC_PROG_MSG_RECORD_BAD]    = { TX_HP_RECORD_BAD, -1 },
    [HITEC_PROG_MSG_SUM_OK]        = { TX_HP_SUM_OK, -1 },
    [HITEC_PROG_MSG_SAVED]         = { -1, -1 },
    [HITEC_PROG_MSG_CARD_NONE]     = { -1, -1 },
    [HITEC_PROG_MSG_CARD_FULL]     = { TX_KP_M_CARD_FULL, -1 },
    [HITEC_PROG_MSG_CARD_WRITE]    = { TX_KP_M_CARD_WRITE, -1 },
    [HITEC_PROG_MSG_CARD_READ]     = { TX_KP_M_CARD_READ, -1 },
    [HITEC_PROG_MSG_CARD_DENIED]   = { TX_HP_FILE_DENIED, -1 },
    [HITEC_PROG_MSG_NO_FILES]      = { TX_KP_M_NO_FILES, -1 },
    [HITEC_PROG_MSG_NAME_BAD]      = { TX_KP_M_NAME_BAD, -1 },
    [HITEC_PROG_MSG_NAME_EXISTS]   = { TX_KP_M_NAME_EXISTS, -1 },
    [HITEC_PROG_MSG_LOAD_BAD]      = { TX_KP_M_LOAD_BAD, -1 },
    [HITEC_PROG_MSG_LOAD_DAMAGED]  = { -1, -1 },
    [HITEC_PROG_MSG_LOAD_LINE]     = { -1, -1 },
    [HITEC_PROG_MSG_LOAD_SERIES]   = { -1, -1 },
    [HITEC_PROG_MSG_LOAD_LAYOUT]   = { -1, -1 },
    [HITEC_PROG_MSG_LOAD_SAME]     = { -1, -1 },
    [HITEC_PROG_MSG_LOAD_CHECK]    = { TX_KP_M_LOAD_SOFT, -1 },
    [HITEC_PROG_MSG_LOADED]        = { -1, -1 },
    [HITEC_PROG_MSG_BACKUP_RESTORED] = { TX_KP_M_RESTORED, -1 },
    [HITEC_PROG_MSG_BACKUP_UNIT]   = { TX_HP_BACKUP_UNIT,
                                       TX_HP_BACKUP_UNIT_2 },
    [HITEC_PROG_MSG_FACTORY_DONE]  = { TX_HP_FACTORY_DONE, -1 },
    [HITEC_PROG_MSG_LOADED_RAW]    = { -1, -1 },
    [HITEC_PROG_MSG_OTHER_SERVO]   = { TX_HP_OTHER_SERVO,
                                       TX_HP_OTHER_SERVO_2 },
    [HITEC_PROG_MSG_READS_DIFFER]  = { -1, -1 },
    [HITEC_PROG_MSG_MOVE_NEED_PD]  = { TX_HP_MOVE_NEED_PD, -1 },
    [HITEC_PROG_MSG_MOVE_NEED_DIR] = { TX_HP_MOVE_NEED_DIR, -1 },
    [HITEC_PROG_MSG_MOVE_NO_MAP]   = { TX_HP_MOVE_NO_MAP, -1 },
    [HITEC_PROG_MSG_MOVE_OUTSIDE]  = { -1, -1 },
    [HITEC_PROG_MSG_MOVE_SWAPPED]  = { TX_HP_MOVE_SWAPPED, -1 },
    [HITEC_PROG_MSG_MOVE_BLOCKED]  = { -1, -1 },
    [HITEC_PROG_MSG_MOVE_CURRENT]  = { -1, -1 },
    [HITEC_PROG_MSG_MOVE_ENC]      = { -1, -1 },
    [HITEC_PROG_MSG_MOVE_CHANGED]  = { TX_HP_LIVE_CHANGED, -1 },
    [HITEC_PROG_MSG_MOVE_DONE]     = { TX_HP_MOVE_DONE, -1 },
    [HITEC_PROG_MSG_MOVE_SUPPLY]   = { TX_HP_LIVE_SUPPLY, -1 },
    [HITEC_PROG_MSG_MOVE_ENC_LOST] = { TX_HP_LIVE_ENC_LOST, -1 },
    [HITEC_PROG_MSG_FIND_FOUND_L]  = { -1, -1 },
    [HITEC_PROG_MSG_FIND_FOUND_R]  = { -1, -1 },
    [HITEC_PROG_MSG_FIND_FREE]     = { -1, -1 },
    [HITEC_PROG_MSG_FIND_TIME]     = { -1, -1 },
    [HITEC_PROG_MSG_FIND_HALT]     = { TX_HP_FIND_HALT, -1 },
    [HITEC_PROG_MSG_FIND_NEAR]     = { -1, -1 },
};
_Static_assert(HITEC_PROG_MSG_MOVED + 1 == HITEC_PROG_MSG_COUNT,
               "k_lines has a row for every message");

/**
 * @brief Whether a record message names the record's pin: it names its
 *        port where the pin is not known.
 * @param m the message: arg the pin, reg the port
 * @return true for the pin
 */
static bool rec_by_pin(const hitec_prog_msg_t *m)
{
    return m->arg <= HITEC_PROG_PIN_LAST;
}

/**
 * @brief The place a record line names: the GPIO, or the port's number.  The
 *        record does not say whether it is the bench's or a servo node's.
 * @param m   the message
 * @param out takes it
 * @param n   bytes at @p out
 */
static void rec_place(const hitec_prog_msg_t *m, char *out, size_t n)
{
    const port_place_t at = {
        .node = PORT_NAME_NODE_OPEN,
        .port = (uint8_t)(m->reg + 1u),
        .gpio = rec_by_pin(m) ? (uint8_t)m->arg : PORT_NAME_NO_PIN,
    };
    port_name_session(at, PORT_NAME_SHORT, out, n);
}

/**
 * @brief The line of a write cut at step kind @p kind.
 * @param out  the line
 * @param kind hitec_step_kind_t, or HITEC_PROG_CUT_CHECK for the read-back
 * @param addr the register or cell
 */
static void cut_line(char *out, unsigned kind, unsigned addr)
{
    switch (kind) {
    case HITEC_STEP_C_CELL:
        snprintf(out, HITEC_PANEL_LINE, TR(HP_CUT_CELL), addr);
        break;
    case HITEC_STEP_C_SUM:
        snprintf(out, HITEC_PANEL_LINE, TR(HP_CUT_SUM), addr);
        break;
    case HITEC_STEP_D_WRITE:
        snprintf(out, HITEC_PANEL_LINE, TR(HP_CUT_REG), addr);
        break;
    case HITEC_STEP_D_SAVE:
        snprintf(out, HITEC_PANEL_LINE, "%s", TR(HP_CUT_SAVE));
        break;
    case HITEC_STEP_D_REBOOT:
        snprintf(out, HITEC_PANEL_LINE, "%s", TR(HP_CUT_REBOOT));
        break;
    default:
        snprintf(out, HITEC_PANEL_LINE, "%s", TR(HP_CUT_CHECK));
        break;
    }
}

/**
 * @brief The lines of a write's message: what it wrote, where it was cut,
 *        what an edit refused.
 * @param m   the message
 * @param out the lines
 * @return the lines used; 0 for a message of another kind
 */
static int write_lines(const hitec_prog_msg_t *m,
                       char out[HITEC_PANEL_MSG_LINES][HITEC_PANEL_LINE])
{
    char at[PORT_NAME_SESSION_SIZE];

    static const int16_t k_edit[] = {
        [HITEC_SET_ERR_RO] = TX_HP_E_RO,
        [HITEC_SET_ERR_RANGE] = TX_HP_E_RANGE,
        [HITEC_SET_ERR_RAW] = TX_HP_E_RAW,
        [HITEC_SET_ERR_UNKNOWN] = TX_HP_E_UNKNOWN,
        [HITEC_SET_ERR_MIRROR] = TX_HP_E_MIRROR,
        [HITEC_SET_ERR_ORDER] = TX_HP_E_ORDER,
    };

    switch (m->id) {
    case HITEC_PROG_MSG_WRITTEN:
        if (m->arg == 1u) {
            snprintf(out[0], HITEC_PANEL_LINE, "%s", TR(KP_M_WRITTEN_ONE));
        } else {
            snprintf(out[0], HITEC_PANEL_LINE, TR(KP_M_WRITTEN),
                     (unsigned)m->arg);
        }
        return 1;
    case HITEC_PROG_MSG_EDIT_REFUSED:
        snprintf(out[0], HITEC_PANEL_LINE, "%s",
                 m->arg < sizeof(k_edit) / sizeof(k_edit[0])
                         && k_edit[m->arg] > 0
                     ? ui_tr((ui_text_id_t)k_edit[m->arg])
                     : TR(KP_M_OUTSIDE));
        return 1;
    case HITEC_PROG_MSG_WRITE_CUT:
        cut_line(out[0], m->reg, (unsigned)(m->arg & 0xFFu));
        if (m->reg == HITEC_STEP_C_CELL || m->reg == HITEC_STEP_C_SUM) {
            snprintf(out[1], HITEC_PANEL_LINE, "%s", TR(HP_CUT_SUM_2));
            return 2;
        }
        return 1;
    case HITEC_PROG_MSG_RECORD:
        snprintf(out[0], HITEC_PANEL_LINE, "%s", TR(KP_M_JOURNAL));
        rec_place(m, at, sizeof(at));
        snprintf(out[1], HITEC_PANEL_LINE, TR(KP_M_JOURNAL_2), at);
        return 2;
    case HITEC_PROG_MSG_REC_SAME:
    case HITEC_PROG_MSG_REC_DONE:
        rec_place(m, at, sizeof(at));
        snprintf(out[0], HITEC_PANEL_LINE, TR(KP_M_JOURNAL_ASK), at);
        snprintf(out[1], HITEC_PANEL_LINE, "%s",
                 m->id == HITEC_PROG_MSG_REC_SAME ? TR(KP_M_JOURNAL_SAME)
                                                  : TR(KP_M_JOURNAL_DONE));
        return 2;
    case HITEC_PROG_MSG_REC_OTHER:
        snprintf(out[0], HITEC_PANEL_LINE, "%s", TR(KP_M_JOURNAL_OTHER));
        rec_place(m, at, sizeof(at));
        snprintf(out[1], HITEC_PANEL_LINE, TR(KP_M_JOURNAL_OTHER_2), at);
        return 2;
    default:
        return 0;
    }
}

/**
 * @brief The lines of a message whose text takes its arguments.
 * @param m   the message
 * @param out the lines
 * @return the lines used
 */
static int formatted(const hitec_prog_msg_t *m,
                     char out[HITEC_PANEL_MSG_LINES][HITEC_PANEL_LINE])
{
    char port[32];
    int w = write_lines(m, out);

    if (w == 0) {
        w = hpn_file_lines(m, out);
    }
    if (w == 0) {
        w = hpn_move_lines(m, out);
    }
    if (w > 0) {
        return w;
    }
    switch (m->id) {
    case HITEC_PROG_MSG_READ:
        if (hitec_prog_series(&hp.prog) == (uint8_t)HITEC_D) {
            snprintf(out[0], HITEC_PANEL_LINE, TR(HP_READ_D),
                     (unsigned)m->arg, (unsigned)m->reg);
        } else {
            char name[24];

            name_value(name, sizeof(name));
            snprintf(out[0], HITEC_PANEL_LINE, TR(HP_READ_C), name,
                     (unsigned)(m->reg & 0xFFu));
        }
        return 1;
    case HITEC_PROG_MSG_READ_FAIL:
        snprintf(out[0], HITEC_PANEL_LINE, TR(HP_READ_FAIL),
                 (unsigned)(m->arg & 0xFFu));
        return 1;
    case HITEC_PROG_MSG_READS_DIFFER:
        snprintf(out[0], HITEC_PANEL_LINE, TR(HP_READS_DIFFER),
                 (unsigned)(m->arg & 0xFFu));
        return 1;
    case HITEC_PROG_MSG_RELEASED:
        port_name_session((port_place_t){ .node = hp.sess_node,
                                          .port = (uint8_t)(m->arg + 1u),
                                          .gpio = PORT_NAME_NO_PIN },
                          PORT_NAME_SHORT, port, sizeof(port));
        snprintf(out[0], HITEC_PANEL_LINE, TR(HP_RELEASED), port);
        snprintf(out[1], HITEC_PANEL_LINE, "%s", TR(HP_RELEASED_2));
        return 2;
    case HITEC_PROG_MSG_NACK:
        snprintf(out[0], HITEC_PANEL_LINE, TR(KP_O_NACK), (unsigned)m->arg);
        return 1;
    case HITEC_PROG_MSG_REFUSED:
        snprintf(out[0], HITEC_PANEL_LINE, TR(HP_REFUSED), (unsigned)m->arg);
        return 1;
    default:
        snprintf(out[0], HITEC_PANEL_LINE, TR(KP_M_UNKNOWN_CODE),
                 (unsigned)m->arg);
        return 1;
    }
}

int hitec_panel_message_lines(const hitec_prog_msg_t *m,
                              char out[HITEC_PANEL_MSG_LINES]
                                      [HITEC_PANEL_LINE])
{
    int n = 0;

    if (m == NULL || m->id == HITEC_PROG_MSG_NONE
        || m->id >= HITEC_PROG_MSG_COUNT) {
        return 0;
    }
    if (m->id == HITEC_PROG_MSG_STOPPED && hp.prog.f.stopped) {
        /* With the STOP latched at this end CLEAR is refused: the latched
         * path is the one said, and no line offers CLEAR. */
        snprintf(out[0], HITEC_PANEL_LINE, "%s", TR(HP_ST_STOP_LATCHED));
        return 1;
    }
    if (m->id == HITEC_PROG_MSG_MUST_READ && hp.prog.mv.owed) {
        /* No write is owed its check: MOVE SERVO's end is. */
        snprintf(out[0], HITEC_PANEL_LINE, "%s", TR(HP_LIVE_OWED));
        return 1;
    }
    if (k_lines[m->id][0] < 0) {
        return formatted(m, out);
    }
    if (m->id == HITEC_PROG_MSG_UNSAFE && prog_node_k() != 0u) {
        /* The node's IOmcu: the band's faults are not its own, STOP's reset
         * does not reach it, ARM's CLEAR does. */
        snprintf(out[0], HITEC_PANEL_LINE, "%s", TR(HP_UNSAFE));
        snprintf(out[1], HITEC_PANEL_LINE, "%s", TR(HP_UNSAFE_2_NODE));
        return 2;
    }
    if (m->id == HITEC_PROG_MSG_UNSAFE && supply_refusal_no_beat()) {
        /* No CLEAR lifts that: the button and the wire, not STOP. */
        snprintf(out[0], HITEC_PANEL_LINE, "%s", TR(KP_R_NO_BEAT));
        return 1;
    }
    for (int i = 0; i < 2; ++i) {
        if (k_lines[m->id][i] >= 0) {
            snprintf(out[n++], HITEC_PANEL_LINE, "%s",
                     ui_tr((ui_text_id_t)prog_choice_text(
                         k_lines[m->id][i])));
        }
    }
    return n;
}

/* ------------------------------------------------------------ the screen */

bool hpn_switches_supply(void)
{
    const hitec_prog_t *p = &hp.prog;

    return prog_node_fixed_5v() >= 0
           || hitec_prog_series(p) == (uint8_t)HITEC_CLASSIC
           || hitec_prog_rail(p);
}

/**
 * @brief Why CONNECT starts nothing, by the READY row it belongs to.  With
 *        no port state from the IOmcu the choice and the node are looked at
 *        too: each names a second row.
 * @param p   the programmer
 * @param st  its state
 * @param out receives the reason and its part
 */
static void refusal(const hitec_prog_t *p, hitec_prog_state_t st,
                    prog_session_t *out)
{
    switch (st) {
    case HITEC_PROG_DOWN:
        out->servo_why = TR(KP_ST_DOWN);
        break;
    case HITEC_PROG_NO_PAGE:
        out->servo_why = TR(HP_NO_PAGE);
        break;
    case HITEC_PROG_SYNC:
        out->servo_why = TR(KP_STATE_SYNC);
        break;
    case HITEC_PROG_OTHER:
        out->servo_why = TR(HP_HELD_OTHER);
        break;
    case HITEC_PROG_PWM: {
        const char *why = hpn_connect_why();
        const hitec_prog_msg_id_t m = hitec_prog_connect_gate(p);
        const bool input = why == prog_node_input_why();
        const bool choice = hpn_node_why() != NULL
                            || (!hitec_prog_on_port(p) && prog_node_k() == 0u);
        if (hpn_connect_waits()) {
            out->port_why = TR(OUT_PORT_NOT_READ);
        } else if (why == NULL) {
            break;
        } else if (!input
                   && (choice || m == HITEC_PROG_MSG_NO_PIN
                       || m == HITEC_PROG_MSG_NEED_TARGET)) {
            out->port_why = !choice && m == HITEC_PROG_MSG_NO_PIN
                                ? TR(KP_R_NO_PIN) : why;
        } else if (input || m == HITEC_PROG_MSG_NEED_PD_C
                   || m == HITEC_PROG_MSG_SUPPLY_CAPS) {
            out->supply_why = m == HITEC_PROG_MSG_NEED_PD_C && !input
                                  ? TR(HP_NEED_PD_C) : why;
        } else {
            out->servo_why = why;
        }
        break;
    }
    default:
        break;
    }
    if (out->servo_why != NULL && out->port_why == NULL) {
        out->port_why = prog_node_k() != 0u        ? hpn_node_why()
                        : !prog_choice_wanted() ? prog_choice_no_session()
                                                : NULL;
    }
    if (prog_node_k() != 0u && out->port_why != NULL) {
        out->servo_why = NULL;      /* the node's: one cause, PORT's row */
    }
    out->why = out->port_why != NULL     ? out->port_why
               : out->supply_why != NULL ? out->supply_why
                                         : out->servo_why;
}

void hitec_panel_session(prog_session_t *out)
{
    const hitec_prog_t *p = &hp.prog;
    const hitec_prog_state_t st = hitec_prog_state(p);
    const hpn_row_t *w = hpn_row_at(HITEC_PANEL_SERVO, 3, 1);

    memset(out, 0, sizeof(*out));
    /* The supply the state line names before CONNECT (pwm_line()). */
    if (!hpn_switches_supply()) {
        out->supply = (uint8_t)PROG_SES_AS_IS;
    } else if (prog_node_fixed_5v() >= 0) {
        out->supply = (uint8_t)PROG_SES_5V;
    } else {
        out->supply = (uint8_t)PROG_SES_PD_MINI;
        out->mv = hitec_prog_mv(p);
        out->ma = hitec_prog_ma(p);
    }
    refusal(p, st, out);
    out->held = hitec_panel_holds_port();
    out->busy = st == HITEC_PROG_OPENING || st == HITEC_PROG_ENTERING
                || st == HITEC_PROG_READING || st == HITEC_PROG_CLEARING
                || st == HITEC_PROG_LEAVING || st == HITEC_PROG_RELEASING
                || st == HITEC_PROG_RECORDING || st == HITEC_PROG_WRITING
                || st == HITEC_PROG_BACKUP || st == HITEC_PROG_MOVING;
    out->read = hitec_prog_model(p) != NULL;
    if (out->read) {
        snprintf(out->servo, sizeof(out->servo), "%s", hpn_servo_name());
    }
    if (w != NULL) {
        char v[HITEC_PANEL_LINE];
        bool warn = false;

        hpn_value_text(w, v, sizeof(v), &warn);
        snprintf(out->write, sizeof(out->write), "%.*s",
                 (int)(sizeof(out->write) - 1u), v);
        out->write_live = hpn_row_live(w);
    }
}
