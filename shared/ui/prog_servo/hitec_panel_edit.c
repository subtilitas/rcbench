/**
 * @file
 * @brief The actions and editors of the Hitec programmer's overlay: the
 *        SERVO tab's buttons, the lists (SERIES, MORE, RESTORE, a value's
 *        choices), the keypad of the supply and of a value, and the options
 *        kept in the settings.  The hold pages are hitec_panel_page.c's,
 *        FILES and its keyboard hitec_panel_file.c's.
 *
 * Hitec is a name or trademark of its owner; it is used here only to say
 * which servos this overlay works with.  The state and the seam are
 * hitec_panel_int.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "hitec_panel.h"

#include <math.h>
#include <stdio.h>

#include "hitec_move.h"
#include "hitec_prog_run.h"
#include "hitec_reg.h"
#include "hitec_rx_link.h"
#include "link_pages_hitec.h"
#include "link_pages_power.h"
#include "link_pages_prog.h"
#include "pdmini.h"
#include "port_name.h"
#include "port_order.h"
#include "prog_choice.h"
#include "prog_node.h"
#include "settings.h"
#include "supply_screen.h"
#include "ui_text.h"
#include "ui_widgets.h"

/* Last: its layout macros and hp, the state, which no header included
 * after it may meet. */
#include "hitec_panel_int.h"

/* ---------------------------------------------------------------- editors */

void hpn_page_dropped(int kind)
{
    if (kind == W_SOFT) {
        /* CHECK THIS CHANGE closed without its hold: the edit is dropped. */
        hitec_prog_cancel(&hp.prog);
    } else if (kind == W_LOAD || kind == W_LOAD_MORE) {
        /* CHECK THIS FILE closed without its hold: the file is dropped. */
        hitec_prog_load_cancel(&hp.prog);
    } else if (kind == W_RECORD) {
        /* RESTORE closed without its hold: the edits before it are back. */
        hitec_prog_draft_back(&hp.prog);
        servo_orig_keep_unpick();
    }
}

void hpn_close_editors(void)
{
    if (hp.f.page.open) {
        hpn_page_dropped(hp.f.page.what);
    }
    hp.kp_what = KP_NONE;
    sprog_close_editors(&hp.f);     /* a page hold's flash runs on */
}

/**
 * @brief Opens the list of @p kind with its title; hpn_choice_add() fills it.
 * @param kind  C_*
 * @param title the title
 */
void hpn_choice_open(int kind, const char *title)
{
    /* The frame's list: up to 5 one to a line, more two to a line. */
    sprog_list_open(&hp.f, (int16_t)kind, title, kind == C_FILES);
}

/**
 * @brief Adds an entry to the open list while it has room.
 * @param label the entry's label
 * @param value its value
 */
void hpn_choice_add(const char *label, int value)
{
    (void)sprog_list_add(&hp.f, label, NULL, value);
}

/* ---------------------------------------------------------------- options */

/**
 * @brief The options as the settings keep them: the voltage and current,
 *        which the KST programmer shares, and the series.
 */
static void options_keep(void)
{
    settings_set(SET_SERVO_PROG_V,
                 (float)hp.prog.supply_mv / 1000.0f);
    settings_set(SET_SERVO_PROG_I, (float)hp.prog.supply_ma / 1000.0f);
    settings_set(SET_HITEC_SERIES, (float)hitec_prog_series(&hp.prog));
    settings_request_save();
}

void hpn_options_load(void)
{
    const long mv = lroundf(settings_get(SET_SERVO_PROG_V) * 10.0f) * 100L;
    const long ma = lroundf(settings_get(SET_SERVO_PROG_I) * 1000.0f);
    const int series = settings_get_int(SET_HITEC_SERIES);

    hitec_prog_supply_set(&hp.prog, (uint16_t)(mv > 0 ? mv : 0),
                          (uint16_t)(ma > 0 ? ma : 0));
    (void)hitec_prog_series_set(&hp.prog, series == (int)HITEC_CLASSIC
                                             ? (uint8_t)HITEC_CLASSIC
                                             : (uint8_t)HITEC_D);
}

/* ------------------------------------------------------------ value edits */

hitec_prog_edit_t hpn_edit_take(int32_t value)
{
    /* A position MOVE SERVO follows: the hold's consent, no CHECK. */
    const hitec_prog_edit_t r =
        hitec_prog_move_live(&hp.prog, hp.ed_id)
            ? hitec_prog_move_edit(&hp.prog, hp.ed_id, value)
            : hitec_prog_edit(&hp.prog, hp.ed_id, value);

    if (r == HITEC_PROG_EDIT_CHECK) {
        hpn_page_soft();
    }
    return r;
}

/**
 * @brief Opens the keypad for the value being edited.
 * @param title    its title
 * @param unit     the unit
 * @param value    the value as it is
 * @param min      the range's lower end
 * @param max      its upper end
 * @param decimals digits after the point
 */
static void value_keypad(const char *title, const char *unit, float value,
                         float min, float max, int decimals)
{
    hp.kp_what = KP_VALUE;
    sprog_keypad(&hp.f, KP_VALUE, title, unit, value, min, max, decimals);
}

/**
 * @brief The list of every value of a parameter with few of them.
 * @param title its title
 * @param info  the parameter's row
 * @param now   the draft's value; INT32_MIN not known
 */
static void value_list(const char *title, const hitec_param_info_t *info,
                       int32_t now)
{
    char label[HITEC_PANEL_LINE];

    hpn_choice_open(C_VALUE, title);
    hp.f.list.current = now;
    for (int32_t v = info->min; v <= info->max; v += info->step) {
        hpn_fmt_param(hp.ed_id, v, label, sizeof(label));
        hpn_choice_add(label, (int)v);
    }
}

/**
 * @brief The editor of row @p r: a list of a few values, the D series
 *        FAILSAFE's list, or the keypad.
 * @param r    the row
 * @param info its parameter
 * @param now  the draft's value; INT32_MIN where it fits no encoding
 */
static void editor_for(const hpn_row_t *r, const hitec_param_info_t *info,
                       int32_t now)
{
    const char *title = hpn_label(r);

    hp.ed_id = r->what;
    switch (info->unit) {
    case HITEC_UNIT_CHOICE:
    case HITEC_UNIT_STEP:
    case HITEC_UNIT_OVERLOAD:
    case HITEC_UNIT_PERCENT:
        if ((info->max - info->min) / info->step + 1 <= HP_CHOICE_MAX) {
            value_list(title, info, now);
        } else {
            value_keypad(title, "%",
                         now != INT32_MIN ? (float)now : (float)info->max,
                         (float)info->min, (float)info->max, 0);
        }
        break;
    case HITEC_UNIT_FS_US:
        hpn_choice_open(C_VALUE, title);
        hp.f.list.current = now == HITEC_FS_OFF || now == HITEC_FS_LIMP
                            ? (int)now
                        : now != INT32_MIN ? HP_FS_POSITION
                                           : SPROG_NO_VALUE;
        hpn_choice_add(TR(OFF), HITEC_FS_OFF);
        hpn_choice_add(TR(HP_FS_LIMP), HITEC_FS_LIMP);
        hpn_choice_add(TR(HP_POSITION), HP_FS_POSITION);
        break;
    case HITEC_UNIT_QUARTER_US:
        value_keypad(title, "us",
                     now != INT32_MIN ? (float)now / 4.0f : 1500.0f,
                     (float)info->min / 4.0f, (float)info->max / 4.0f, 2);
        break;
    default:
        value_keypad(title, "",
                     now != INT32_MIN ? (float)now : (float)info->min,
                     (float)info->min, (float)info->max, 0);
        break;
    }
}

void hpn_edit_open(const hpn_row_t *r)
{
    const uint8_t layout = hitec_prog_layout(&hp.prog);
    const hitec_param_info_t *info = hitec_param(layout, r->what);
    const hitec_image_t *draft = hitec_prog_draft(&hp.prog);
    hitec_value_t cur;

    /* A row is live only for a writable value of a servo read. */
    if (info != NULL && draft != NULL && info->step != 0u) {
        editor_for(r, info,
                   hitec_param_get(draft, layout, r->what, &cur)
                           == HITEC_GET_OK
                       ? cur.value : INT32_MIN);
    }
}

/**
 * @brief The D series FAILSAFE's POSITION on the keypad.
 */
static void fs_position_keypad(void)
{
    const uint8_t layout = hitec_prog_layout(&hp.prog);
    const hitec_param_info_t *info = hitec_param(layout, hp.ed_id);
    const hitec_image_t *draft = hitec_prog_draft(&hp.prog);
    hitec_value_t cur;

    /* FAILSAFE's list opened on a servo read. */
    if (info != NULL && draft != NULL) {
        float now = 1500.0f;

        if (hitec_param_get(draft, layout, hp.ed_id, &cur) == HITEC_GET_OK
            && cur.value >= info->min) {
            now = (float)cur.value;
        }
        value_keypad(TR(HP_POSITION), "us", now, (float)info->min,
                     (float)info->max, 0);
    }
}

/* ---------------------------------------------------------------- actions */

/**
 * @brief MORE's entries while the port is held: DISCARD EDITS with an edit
 *        standing, REPAIR CHECKSUM with a classic sum that is wrong,
 *        FACTORY DEFAULT for a classic servo read.
 * @param add true to add them to the open list
 * @return the entries
 */
static int more_held(bool add)
{
    const hitec_prog_t *p = &hp.prog;
    hitec_image_t factory;
    int n = 0;

    if (hitec_prog_changes(p) != 0u) {
        if (add) {
            hpn_choice_add(TR(KP_DISCARD), MORE_DISCARD);
        }
        ++n;
    }
    if (hitec_prog_sum_bad(p)) {
        if (add) {
            hpn_choice_add(TR(HP_MORE_REPAIR), MORE_REPAIR);
        }
        ++n;
    }
    if (hitec_prog_factory_image(p, &factory)) {
        if (add) {
            hpn_choice_add(TR(HP_MORE_FACTORY), MORE_FACTORY);
        }
        ++n;
    }
    return n;
}

bool hpn_row_live(const hpn_row_t *r)
{
    const hitec_prog_t *p = &hp.prog;
    const hitec_prog_state_t st = hitec_prog_state(p);

    if (r->kind != K_ACT) {
        if (st == HITEC_PROG_MOVING) {
            return hitec_prog_move_live(p, r->what);
        }
        return hitec_prog_can_edit(p) && hitec_prog_editable(p, r->what);
    }
    switch (r->what) {
    case A_PORT:
        return st == HITEC_PROG_PWM || st == HITEC_PROG_HELD
               || st == HITEC_PROG_OTHER || st == HITEC_PROG_OPENING
               || st == HITEC_PROG_ENTERING || st == HITEC_PROG_READING
               || st == HITEC_PROG_RECORDING || st == HITEC_PROG_WRITING
               || st == HITEC_PROG_BACKUP;
    case A_SERIES:
        return st == HITEC_PROG_PWM;
    case A_MORE:
        return st == HITEC_PROG_PWM
               || (st == HITEC_PROG_HELD && p->have_servo
                   && more_held(false) > 0);
    case A_READ:
        return st == HITEC_PROG_HELD && hitec_prog_in_mode(p)
               && !hitec_prog_stopped(p);
    case A_RESTORE:
        return st == HITEC_PROG_HELD
               && (hitec_prog_record(p) || hitec_prog_backup_differs(p)
                   || servo_orig_keep_count(false) != 0u);
    case A_FILES: {
        /* Without a card the tap says so. */
        const hitec_prog_msg_id_t m = hitec_prog_files_gate(p);

        return m == HITEC_PROG_MSG_NONE || m == HITEC_PROG_MSG_CARD_NONE;
    }
    case A_WRITE:
        return st == HITEC_PROG_HELD && hitec_prog_changes(p) != 0u;
    case A_FIND:
        return hpn_find_live(false) || hpn_find_live(true);
    case A_MOVE:
        /* On: a tap ends it.  Held: a tap opens its page or says why
         * not. */
        return hitec_prog_move_on(p)
               || (st == HITEC_PROG_HELD && p->have_servo);
    default:
        /* Not with a STOP latched here: the IOmcu would refuse it. */
        return st == HITEC_PROG_HELD && hitec_prog_stopped(p) && !p->f.stopped;
    }
}

/**
 * @brief The write gate of @p kind as a hold takes it: the model's write
 *        switch left out, which the hold turns on (hpn_write_go()).
 * @param kind hitec_prog_wr_t
 * @return the gate's message; HITEC_PROG_MSG_NONE where the write may go
 */
static hitec_prog_msg_id_t gate_held(uint8_t kind)
{
    const hitec_prog_msg_id_t m = hitec_prog_write_gate(&hp.prog, kind);

    return m == HITEC_PROG_MSG_WRITE_OFF ? HITEC_PROG_MSG_NONE : m;
}

/** @brief The caller's look at the card slot (hitec_panel_card_check());
 *         hitec_panel_init() leaves it. */
static bool (*s_card_fn)(void);

void hitec_panel_card_check(bool (*fn)(void)) { s_card_fn = fn; }

/**
 * @brief Whether a card is in the slot now: the caller's look, or the last
 *        feed's card without one.  Not inlined: tools/stack_check.py
 *        follows its call through the pointer by this name
 *        (UI_HOOK_CALLS).
 * @return true with a card mounted
 */
static __attribute__((noinline)) bool hpn_card_now(void)
{
    return s_card_fn != NULL ? s_card_fn() : hp.prog.fed && hp.prog.f.card;
}

bool hpn_write_refused(void)
{
    hp.wr_card = hpn_card_now();
    if (gate_held((uint8_t)HITEC_PROG_WR_EDITS) == HITEC_PROG_MSG_NONE) {
        return false;
    }
    (void)hitec_prog_write(&hp.prog);   /* says why not */
    return true;
}

/**
 * @brief The model's call for a write of @p kind.
 * @param p    the programmer
 * @param kind hitec_prog_wr_t
 * @return its message
 */
static hitec_prog_msg_id_t write_call(hitec_prog_t *p, uint8_t kind)
{
    switch (kind) {
    case HITEC_PROG_WR_EDITS:
        return hitec_prog_write(p);
    case HITEC_PROG_WR_REPAIR:
        return hitec_prog_repair(p);
    case HITEC_PROG_WR_FACTORY:
        return hitec_prog_factory(p);
    case HITEC_PROG_WR_BACKUP:
        /* The hold confirms the unit where the bench cannot tie the servo
         * to the backup; a classic servo of the backup's serial needs no
         * confirmation. */
        return hitec_prog_unit_told_apart(p) ? hitec_prog_restore_backup(p)
                                             : hitec_prog_restore_backup_unit(p);
    default:
        return hitec_prog_restore(p);
    }
}

bool hpn_write_go(uint8_t kind)
{
    hitec_prog_t *p = &hp.prog;
    const bool had_card = hp.wr_card;

    hp.wr_card = false;
    /* WRITE n VALUES with a card in the slot at its press and none now:
     * the write would go without the backup file and the record the
     * operator saw promised.  Nothing is sent; the next hold, its press
     * without a card, writes without them. */
    if (kind == (uint8_t)HITEC_PROG_WR_EDITS && had_card && !hpn_card_now()) {
        ui_action_refused(TR(KP_CARD_PULLED));
        return false;
    }

    /* The write saves a backup file and a record first: the card slot is
     * looked at, as for a tap on the write row. */
    hp.card_look = true;
    if (hitec_prog_write_enable(p, true) != HITEC_PROG_MSG_NONE) {
        return false;                   /* said why not */
    }
    if (write_call(p, kind) != HITEC_PROG_MSG_NONE) {
        (void)hitec_prog_write_enable(p, false);
        return false;
    }
    hp.wr_on = true;
    return true;
}

void hpn_gate_follow(void)
{
    const hitec_prog_state_t st = hitec_prog_state(&hp.prog);

    /* A write is in flight through its check read, its backup file, its
     * record, its steps and its read-back. */
    if (hp.wr_on && st != HITEC_PROG_READING && st != HITEC_PROG_BACKUP
        && st != HITEC_PROG_RECORDING && st != HITEC_PROG_WRITING) {
        (void)hitec_prog_write_enable(&hp.prog, false);
        hp.wr_on = false;
    }
}

/**
 * @brief A write of @p kind asked for from a list: its own page where the
 *        write is taken, else the write's refusal, said.  The page's hold
 *        opens the write gate for it (hpn_write_go()).
 * @param kind hitec_prog_wr_t
 */
static void ask_write(uint8_t kind)
{
    hitec_prog_t *p = &hp.prog;
    const hitec_prog_msg_id_t m = gate_held(kind);
    const bool go = m == HITEC_PROG_MSG_NONE;

    if (kind == (uint8_t)HITEC_PROG_WR_REPAIR) {
        if (go) {
            hpn_page_repair();
        } else {
            (void)hitec_prog_repair(p);
        }
    } else if (kind == (uint8_t)HITEC_PROG_WR_FACTORY) {
        if (go) {
            hpn_page_factory();
        } else {
            (void)hitec_prog_factory(p);
        }
    } else if (kind == (uint8_t)HITEC_PROG_WR_BACKUP) {
        /* A unit the bench does not tie to the backup: the page asks the
         * operator to confirm it (hpn_page_backup()). */
        if (go || m == HITEC_PROG_MSG_BACKUP_UNIT) {
            hpn_page_backup();
        } else {
            (void)hitec_prog_restore_backup(p);
        }
    } else if (go) {
        hpn_page_restore();
    } else {
        (void)hitec_prog_restore(p);
    }
}

const char *hpn_node_why(void)
{
    const char *why = prog_node_why();
    /* A classic entry on a node port needs the node's IOmcu to take both
     * `+` in one step (4.47). */
    if (why == NULL && prog_node_k() != 0u
        && hitec_prog_series(&hp.prog) == (uint8_t)HITEC_CLASSIC
        && !hitec_prog_joint_entry(&hp.prog)) {
        why = prog_node_classic_why();
    }
    return why;
}

void hpn_supply_caps(void)
{
    if (prog_node_k() != 0u) {
        /* A node port runs from the node's rail: its set point range, not
         * the panel's SUPPLY limits, and no current limit of the panel. */
        hitec_prog_supply_caps(&hp.prog, (uint16_t)LINK_PW_MV_MAX, 0u);
    } else if (prog_node_fixed_5v() >= 0) {
        /* The carrier's ports run from their own fixed 5V, which the PD
         * mini's limits do not bound. */
        hitec_prog_supply_caps(&hp.prog, 0u, 0u);
    } else {
        /* Against the SUPPLY screen's limits as they are now. */
        const supply_caps_t caps = supply_screen_caps();

        hitec_prog_supply_caps(&hp.prog,
                               (uint16_t)lroundf(caps.v_max * 1000.0f),
                               (uint16_t)lroundf(caps.i_max * 1000.0f));
    }
}

const char *hpn_connect_why(void)
{
    static char line[HITEC_PANEL_MSG_LINES][HITEC_PANEL_LINE];
    const hitec_prog_t *p = &hp.prog;

    if (hitec_prog_state(p) != HITEC_PROG_PWM) {
        return NULL;
    }
    if (prog_node_input_why() != NULL) {
        return prog_node_input_why();   /* M7 makes no 5V for the session */
    }
    if (hpn_node_why() != NULL) {
        return hpn_node_why();
    }
    if (!hitec_prog_on_port(p) && prog_node_k() == 0u) {
        return prog_choice_no_session();
    }
    hpn_supply_caps();
    const hitec_prog_msg_t msg = { .id = (uint8_t)hitec_prog_connect_gate(p) };

    return hitec_panel_message_lines(&msg, line) > 0 ? line[0] : NULL;
}

bool hpn_connect_waits(void)
{
    return hitec_prog_state(&hp.prog) == HITEC_PROG_PWM
           && !hitec_prog_on_port(&hp.prog) && hpn_connect_why() == NULL;
}

/**
 * @brief The action of the PORT row.
 * @param p the programmer
 */
static void port_act(hitec_prog_t *p)
{
    const hitec_prog_state_t st = hitec_prog_state(p);

    if (st == HITEC_PROG_PWM && hpn_connect_why() != NULL) {
        ui_action_refused(hpn_connect_why());
    } else if (hpn_connect_waits()) {
        ui_action_refused(TR(OUT_PORT_NOT_READ));
    } else if (st == HITEC_PROG_PWM) {
        hpn_supply_caps();
        if (!hpn_page_node()) {
            (void)hitec_prog_connect(p);
        }
    } else if (st == HITEC_PROG_HELD) {
        hpn_page_leave();
    } else if (st == HITEC_PROG_OTHER) {
        hpn_page_release();
    } else {
        hitec_prog_abort(p);
    }
}

/**
 * @brief Hitec D receive (SET_HITEC_RX), as MORE's entry names it.
 * @param label takes the entry's words
 * @param n its size
 */
static void rx_label(char *label, size_t n)
{
    char v[24];

    (void)ui_setting_value(SET_HITEC_RX, v, sizeof(v));
    snprintf(label, n, "%s: %s", ui_setting_label(SET_HITEC_RX), v);
}

/**
 * @brief Hitec D receive's list: the two modes, the one set lit, and what the
 *        IOmcu does not hold of it (hitec_rx_link_mark_t), a line to read.
 * @param p the programmer
 */
static void rx_open(const hitec_prog_t *p)
{
    const uint8_t mark = p->f.rx_mark;

    hpn_choice_open(C_RX, ui_setting_label(SET_HITEC_RX));
    hp.f.list.current = settings_get_int(SET_HITEC_RX);
    hpn_choice_add(ui_setting_help(SET_HITEC_RX), (int)LINK_HITEC_RX_PULL_UP);
    hpn_choice_add(TR(SET_HITEC_RX_PRE), (int)LINK_HITEC_RX_PRECHARGE);
    if (mark == (uint8_t)HITEC_RX_LINK_OLD) {
        hpn_choice_add(TR(SET_HITEC_RX_OLD), HP_RX_LINE);
    } else if (mark == (uint8_t)HITEC_RX_LINK_NO_LINE) {
        hpn_choice_add(TR(SET_HITEC_RX_NO_LINE), HP_RX_LINE);
    } else if (mark != (uint8_t)HITEC_RX_LINK_HELD) {
        hpn_choice_add(TR(SET_UNHELD), HP_RX_LINE);
    }
}

/**
 * @brief MORE opened: the supply's entries and Hitec D receive in PWM, the
 *        session's while held.  The receive mode is no entry of a session:
 *        the IOmcu takes it at its next OPEN, so a change would do nothing
 *        until the next CONNECT.  LEAVE, then set it, as the series.
 * @param p the programmer
 */
static void more_open(const hitec_prog_t *p)
{
    char label[HITEC_PANEL_LINE];

    hpn_choice_open(C_MORE, TR(KP_MORE));
    if (hitec_prog_state(p) == HITEC_PROG_HELD) {
        (void)more_held(true);
        return;
    }
    if (prog_node_fixed_5v() >= 0) {
        /* The carrier's buck: 5V, nothing to set. */
        snprintf(label, sizeof(label), TR(KP_SUPPLY_5V_FIXED),
                 (unsigned)prog_node_fixed_5v());
        hpn_choice_add(label, MORE_FIXED);
        rx_label(label, sizeof(label));
        hpn_choice_add(label, MORE_RX);
        return;
    }
    snprintf(label, sizeof(label), TR(KP_SUPPLY_V), hitec_prog_mv(p) / 1000u,
             hitec_prog_mv(p) % 1000u / 100u);
    hpn_choice_add(label, MORE_VOLTAGE);
    snprintf(label, sizeof(label), TR(KP_SUPPLY_A),
             (unsigned)hitec_prog_ma(p));
    hpn_choice_add(label, MORE_CURRENT);
    rx_label(label, sizeof(label));
    hpn_choice_add(label, MORE_RX);
}

void hpn_act(const hpn_row_t *r)
{
    hitec_prog_t *p = &hp.prog;
    char label[HITEC_PANEL_LINE];

    if (r->kind != K_ACT) {
        hpn_edit_open(r);
        hpn_moved();
        return;
    }
    /* The taps that look at the card slot, as KST's do. */
    hp.card_look = hp.card_look || r->what == A_PORT || r->what == A_FILES
                   || r->what == A_RESTORE || r->what == A_MORE;
    switch (r->what) {
    case A_PORT:
        port_act(p);
        break;
    case A_SERIES:
        hpn_choice_open(C_SERIES, TR(HP_SERIES));
        hp.f.list.current = (int)hitec_prog_series(p);
        hpn_choice_add(TR(HP_SERIES_D), (int)HITEC_D);
        snprintf(label, sizeof(label), "%s  %s", TR(HP_SERIES_C),
                 TR(HP_SERIES_C_HELP));
        hpn_choice_add(label, (int)HITEC_CLASSIC);
        break;
    case A_READ:
        (void)hitec_prog_read(p);
        break;
    case A_MORE:
        more_open(p);
        break;
    case A_RESTORE: {
        const hitec_prog_msg_id_t m =
            hitec_prog_write_gate(p, (uint8_t)HITEC_PROG_WR_RESTORE);
        const unsigned n = servo_orig_keep_count(false);

        hpn_choice_open(C_RESTORE, TR(KP_RESTORE));
        if (hitec_prog_backup_differs(p)) {
            hpn_choice_add(TR(KP_FROM_SESSION), RS_BACKUP);
        }
        if (servo_orig_keep_pick(0u)) {     /* it knows the servo */
            hpn_choice_add(TR(KP_FROM_RUN), RS_RUN);
        }
        servo_orig_keep_unpick();
        if (n != 0u) {
            snprintf(label, sizeof(label), TR(SOR_LIST), n);
            hpn_choice_add(label, RS_RECORDS);
        }
        if (hitec_prog_record(p)) {
            if (m != HITEC_PROG_MSG_REC_OTHER
                && m != HITEC_PROG_MSG_MUST_READ) {
                hpn_choice_add(TR(KP_FROM_JOURNAL), RS_RESTORE);
            }
            hpn_choice_add(TR(KP_FORGET), RS_FORGET);
        }
        break;
    }
    case A_FILES:
        hpn_files_ask();
        break;
    case A_WRITE:
        /* No tap: its 2s hold writes (hpn_write_go()). */
        break;
    case A_MOVE:
        hpn_move_act();
        break;
    default:
        (void)hitec_prog_clear(p);
        break;
    }
    hpn_moved();
}

/**
 * @brief An entry of MORE or RESTORE.
 * @param p     the programmer
 * @param kind  C_MORE or C_RESTORE
 * @param value the entry's value
 */
static void list_done(hitec_prog_t *p, int kind, int value)
{
    if (kind == C_RESTORE) {
        if (value == RS_RESTORE) {
            ask_write((uint8_t)HITEC_PROG_WR_RESTORE);
        } else if (value == RS_BACKUP) {
            ask_write((uint8_t)HITEC_PROG_WR_BACKUP);
        } else if (value == RS_RUN) {
            if (servo_orig_keep_pick(0u)) {
                hpn_page_record();
            }
        } else if (value == RS_RECORDS) {
            servo_orig_keep_list(&hp.f, C_RECORDS, false, false);
        } else {
            (void)hitec_prog_forget(p);
        }
    } else if (value == MORE_DISCARD) {
        hitec_prog_discard(p);
    } else if (value == MORE_REPAIR) {
        ask_write((uint8_t)HITEC_PROG_WR_REPAIR);
    } else if (value == MORE_FACTORY) {
        ask_write((uint8_t)HITEC_PROG_WR_FACTORY);
    } else if (value == MORE_FIXED) {
        /* The carrier's 5V: a line to read, nothing to set. */
    } else if (value == MORE_RX) {
        rx_open(p);
    } else if (value == MORE_VOLTAGE) {
        hp.kp_what = KP_VOLTAGE;
        sprog_keypad(&hp.f, KP_VOLTAGE, TR(KP_PROG_VOLTAGE), "V",
                     (float)hitec_prog_mv(p) / 1000.0f,
                     (float)HITEC_PROG_MV_MIN / 1000.0f,
                     (float)HITEC_PROG_MV_MAX / 1000.0f, 1);
    } else {
        hp.kp_what = KP_CURRENT;
        sprog_keypad(&hp.f, KP_CURRENT, TR(KP_PROG_CURRENT), "mA",
                     (float)hitec_prog_ma(p), (float)PDMINI_I_MIN_MA,
                     (float)PDMINI_I_MAX_MA, 0);
    }
}

const hpn_row_t *hpn_port_pick_row(void)
{
    if (!prog_choice_offered()
        || hitec_prog_state(&hp.prog) != HITEC_PROG_PWM) {
        return NULL;
    }
    for (int i = 0; i < HP_ROW_COUNT; ++i) {
        const hpn_row_t *r = &hpn_rows[i];

        if (r->kind == K_ACT && r->what == A_PORT
            && r->page == hp.f.tabs.selected && hpn_row_shown(r)) {
            return r;
        }
    }
    return NULL;
}

void hpn_port_list(void)
{
    char label[HITEC_PANEL_LINE];

    if (prog_choice_locked()) {
        return;                 /* the state line says why */
    }
    hpn_choice_open(C_PORT, TR(PC_TITLE));
    hp.f.list.current = (int)prog_choice_port();
    for (unsigned i = 0u; i < LINK_PG_PORTS_MAX; ++i) {
        const uint8_t port = port_order_port(i, LINK_PG_PORTS_MAX);
        /* A port an output's slice holds says so in its entry. */
        if (!prog_choice_refusal(port, label, sizeof(label))) {
            port_name_bench_port(port, PORT_NAME_NO_PIN, PORT_NAME_LONG, label,
                           sizeof(label));
        }
        hpn_choice_add(label, (int)port);
    }
    sprog_list_ports(&hp.f);
}

void hpn_record_drop(int value)
{
    servo_orig_keep_drop((uint32_t)value);
    if (servo_orig_keep_count(false) != 0u) {
        servo_orig_keep_list(&hp.f, C_RECORDS, false, false);
    }
}

void hpn_choice_done(int value)
{
    hitec_prog_t *p = &hp.prog;
    const int kind = hp.f.list.what;

    hp.f.list.open = false;
    if (kind == C_PORT) {
        (void)prog_choice_pick((uint8_t)value);
    } else if (kind == C_SERIES) {
        if (hitec_prog_series_set(p, (uint8_t)value)) {
            options_keep();
        }
    } else if (kind == C_RX) {
        /* A change of state closes the list (hpn_moved()): a session opens
         * with what it had. */
        if (value != HP_RX_LINE) {
            settings_set(SET_HITEC_RX, (float)value);
            settings_request_save();
        }
    } else if (kind == C_FILES) {
        hpn_files_choice(value);
    } else if (kind == C_RECORDS) {
        if (value == SERVO_ORIG_LIST_MORE) {
            servo_orig_keep_list(&hp.f, C_RECORDS, false, true);
        } else if (servo_orig_keep_pick((uint32_t)value)) {
            hpn_page_record();
        }
    } else if (kind == C_VALUE) {
        if (value == HP_FS_POSITION) {
            fs_position_keypad();
        } else {
            (void)hpn_edit_take((int32_t)value);
        }
    } else {
        list_done(p, kind, value);
    }
    hpn_moved();
    ++hp.rev;
}

/**
 * @brief The keypad's value of a parameter: the edit, or the reason it is
 *        refused with the keypad open again.
 * @param v the value typed
 */
static void value_done(float v)
{
    const hitec_param_info_t *info =
        hitec_param(hitec_prog_layout(&hp.prog), hp.ed_id);
    const bool quarter =
        info != NULL && info->unit == (uint8_t)HITEC_UNIT_QUARTER_US;
    const long value = quarter ? lroundf(v * 4.0f) : lroundf(v);

    if (hpn_edit_take((int32_t)value) == HITEC_PROG_EDIT_REFUSED) {
        char lines[HITEC_PANEL_MSG_LINES][HITEC_PANEL_LINE];

        const int n =
            hitec_panel_message_lines(hitec_prog_message(&hp.prog), lines);

        /* A refusal always says why; NULL keeps the keypad's own line. */
        ui_keypad_refuse_why(&hp.f.kp, n > 0 ? lines[0] : NULL);
        return;
    }
    hp.kp_what = KP_NONE;
}

void hpn_keypad_done(float v)
{
    hitec_prog_t *p = &hp.prog;

    if (hp.kp_what == KP_VALUE) {
        value_done(v);
        hpn_moved();
        return;
    }
    if (hp.kp_what == KP_VOLTAGE) {
        const long mv = lroundf(v * 10.0f) * 100L;

        if (mv >= (long)HITEC_PROG_MV_MIN && mv <= (long)HITEC_PROG_MV_MAX) {
            hitec_prog_supply_set(p, (uint16_t)mv, p->supply_ma);
            options_keep();
        }
    } else if (hp.kp_what == KP_CURRENT) {
        const long ma = lroundf(v);

        if (ma >= (long)PDMINI_I_MIN_MA && ma <= (long)PDMINI_I_MAX_MA) {
            hitec_prog_supply_set(p, p->supply_mv, (uint16_t)ma);
            options_keep();
        }
    }
    hp.kp_what = KP_NONE;
    hpn_moved();
}
