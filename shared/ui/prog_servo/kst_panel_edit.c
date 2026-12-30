/**
 * @file
 * @brief The editors of the programmer's overlay.
 *
 * The editors of the programmer's overlay for KST and Chaservo servos: what
 * the lists of choices, the keypad and the keyboard for a file's name hold
 * and what their results do (the frame, sprog.h, draws them and takes
 * their presses), the steppers, the actions of the SERVO page's rows and
 * the options kept; and whether a row takes input now.  The state and the
 * seam are kst_panel_int.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "kst_panel.h"
#include "kst_panel_test.h"

#include <math.h>
#include <stdio.h>

#include "kst_port.h"
#include "kst_reg.h"
#include "link_pages_kst.h"
#include "link_pages_prog.h"
#include "port_name.h"
#include "port_order.h"
#include "prog_choice.h"
#include "link_pages_power.h"
#include "prog_node.h"
#include "settings.h"
#include "supply_screen.h"
#include "ui_text.h"
#include "ui_textkey.h"
#include "ui_widgets.h"

/* Last: k names the state, which no header included after it may meet. */
#include "kst_panel_int.h"

/* ------------------------------------------------------------------ editors */

void kpn_supply_limits(kst_prog_t *p)
{
    if (prog_node_k() != 0u) {
        /* A node port runs from the node's rail: its set point range, not
         * the panel's SUPPLY limits, and no current limit of the panel. */
        kst_prog_supply_caps(p, (uint16_t)LINK_PW_MV_MAX, 0u);
        kst_prog_supply_floor(p, 0u);
        return;
    }
    if (prog_node_fixed_5v() >= 0) {
        kst_prog_supply_caps(p, 0u, 0u);
        kst_prog_supply_floor(p, 0u);
        return;
    }
    const supply_caps_t caps = supply_screen_caps();

    kst_prog_supply_caps(p, (uint16_t)lroundf(caps.v_max * 1000.0f),
                         (uint16_t)lroundf(caps.i_max * 1000.0f));
    kst_prog_supply_floor(p, (uint16_t)KST_PORT_SUPPLY_MIN_MV);
}

const char *kpn_connect_why(void)
{
    static char line[KST_PANEL_MSG_LINES][KST_PANEL_LINE];
    kst_prog_t *p = &k.prog;

    if (kst_prog_state(p) != KST_PROG_PWM) {
        return NULL;
    }
    if (prog_node_input_why() != NULL) {
        return prog_node_input_why();   /* M7 makes no 5V for the session */
    }
    if (prog_node_why() != NULL) {
        return prog_node_why();
    }
    if (!kpn_on_port() && prog_node_k() == 0u) {
        return prog_choice_no_session();
    }
    kpn_supply_limits(p);
    const kst_prog_msg_id_t m = kst_prog_connect_gate(p, kpn_port_no());

    if (m == KST_PROG_MSG_STOPPED) {
        /* No operation ran: the latch and its reset are the reason. */
        return TR(HP_STOP_LATCHED);
    }
    const kst_prog_msg_t msg = { .id = (uint8_t)m, .reg = 0xFFu };

    return kst_panel_message_lines(&msg, line) > 0 ? line[0] : NULL;
}

bool kpn_connect_waits(void)
{
    return kst_prog_state(&k.prog) == KST_PROG_PWM && !kpn_on_port()
           && kpn_connect_why() == NULL;
}

void kpn_close_editors(void)
{
    if (k.f.page.open && k.f.page.what == W_SOFT) {
        kst_prog_soft_cancel(&k.prog);
    }
    if (k.f.page.open
        && (k.f.page.what == W_CHECK || k.f.page.what == W_RESTORE)) {
        servo_orig_keep_unpick();       /* the page closed without its hold */
    }
    sprog_close_editors(&k.f);         /* a page's flash under way runs on */
    k.name_wait = false;
    k.files_wait = false;
    k.type_file[0] = '\0';
}

/**
 * @brief Opens the list of choices of kind @p kind with its title; the
 *        entries follow in choice_add().
 * @param kind  the list, C_*
 * @param title its title
 */
static void choice_open(int kind, const char *title)
{
    sprog_list_open(&k.f, (int16_t)kind, title, kind == C_FILES);
}

/* The FILES list is whole, with the entries around its files.  STRETCH's
 * list of every factor the hard limit leaves is held to SPROG_LIST_MAX by
 * test_kst_panel_layout. */
_Static_assert(KST_PROG_FILES_MAX + 2u <= SPROG_LIST_MAX,
               "the FILES list fits SPROG_LIST_MAX entries");

/**
 * @brief Adds an entry to the open list while it has room.
 * @param label the entry's label
 * @param value its value
 */
static void choice_add(const char *label, int value)
{
    (void)sprog_list_add(&k.f, label, NULL, value);
}

/**
 * @brief Opens the file-name keyboard for the reason @p why.
 * @param why the KST_PROG_MSG_* that asks again, any other value the first
 *            time
 */
static void name_open(unsigned why)
{
    sprog_name(&k.f,
               why == KST_PROG_MSG_NAME_EXISTS ? TR(KP_NAME_EXISTS)
               : why == KST_PROG_MSG_NAME_BAD  ? TR(KP_NAME_BAD)
                                               : TR(KP_NAME_TITLE),
               k.name);
}

/* The name is typed: the save, and the keyboard again for a name the card's
 * side does not take. */
void kpn_name_done(const char *name)
{
    snprintf(k.name, sizeof(k.name), "%.*s", (int)sizeof(k.name) - 1, name);
    if (kst_prog_save(&k.prog, k.name) == KST_PROG_MSG_NONE) {
        k.name_wait = true;
    } else if (kst_prog_message(&k.prog)->id == KST_PROG_MSG_NAME_BAD) {
        name_open(KST_PROG_MSG_NAME_BAD);
    }
}

/**
 * @brief The list of files as the card gave it, under the entry that saves.
 */
static void files_open(void)
{
    const kst_prog_t *p = &k.prog;
    unsigned total = 0;
    const unsigned n = kst_prog_file_count(p, &total);
    char title[KST_PANEL_LINE];

    const unsigned first = kst_prog_files_first(p);

    if (total > n && n != 0u) {
        snprintf(title, sizeof(title), TR(KP_FILES_TITLE_N), first + 1u,
                 first + n, total);
    } else {
        snprintf(title, sizeof(title), "%s", TR(KP_FILES_TITLE));
    }
    choice_open(C_FILES, title);
    choice_add(TR(KP_FILE_SAVE), FILES_SAVE);
    for (unsigned i = 0; i < n; ++i) {
        const unsigned type = kst_prog_file_type(p, i);
        char sub[8];

        /* The name in a column of SPROG_FILE_CELLS, its type beside it. */
        snprintf(sub, sizeof(sub), "V%u", type);
        (void)sprog_list_add(&k.f, kst_prog_file_name(p, i),
                             type != 0u ? sub : NULL, (int)i);
    }
    if (total > n) {
        choice_add(TR(KP_FILES_NEXT), FILES_NEXT);
    }
}

/**
 * @brief Opens the list of the servo types, V6 and V8, under @p title.
 *
 * @param title the list's title
 */
static void type_open(const char *title)
{
    choice_open(C_TYPE, title);
    choice_add("V6", 6);
    choice_add("V8", 8);
}

/**
 * @brief The load of file @p name, after the servo type where it is not set:
 *        the TYPE list opens and the load follows the choice.
 *
 * @param name the file's name
 */
static void load_typed(const char *name)
{
    if (kst_prog_type(&k.prog) == 0u && kst_prog_have_servo(&k.prog)) {
        snprintf(k.type_file, sizeof(k.type_file), "%s", name);
        type_open(TR(KP_TYPE_FIRST));
        return;
    }
    (void)kst_prog_load(&k.prog, name);
}

/**
 * @brief Ask for the list from file @p first on.
 * @param first the file's number, from 0
 */
static void files_ask(unsigned first)
{
    k.files_seq = kst_prog_files_seq(&k.prog);
    k.files_wait = kst_prog_files(&k.prog, first) == KST_PROG_MSG_NONE;
}

/* What the card's side brought: the list, the name again, a file's
 * warnings. */
void kpn_card_moved(void)
{
    const kst_prog_t *p = &k.prog;
    const unsigned id = kst_prog_message(p)->id;

    if (kst_prog_card_busy(p)) {
        return;
    }
    if (k.files_wait) {
        k.files_wait = false;
        if (kst_prog_files_seq(p) != k.files_seq && kpn_programming()
            && kst_panel_editor() == 0) {
            files_open();
        }
    }
    if (k.name_wait) {
        k.name_wait = false;
        if ((id == KST_PROG_MSG_NAME_BAD || id == KST_PROG_MSG_NAME_EXISTS)
            && kpn_programming() && kst_panel_editor() == 0) {
            name_open(id);
        }
    }
    if (kst_prog_soft_is_load(p) && kst_prog_soft_rules(p) != 0u
        && !k.f.page.open) {
        kpn_warn_file();                /* the page takes over the editors */
    }
}

/**
 * @brief What an edit came to: a warning page for a soft limit.
 * @param r the row edited
 * @param e what the model made of the value
 */
static void edited(const row_t *r, kst_prog_edit_t e)
{
    if (e == KST_PROG_EDIT_SOFT) {
        kpn_warn_soft(r);
    }
}

void kpn_edit_field(const row_t *r)
{
    const kst_field_id_t id = (kst_field_id_t)r->what;
    const kst_unit_t unit = (kst_unit_t)kst_field(id)->unit;
    const uint16_t raw = kst_field_get(kst_prog_draft(&k.prog), id);
    uint16_t lo = 0, hi = 0;
    int32_t dlo = 0, dhi = 0, dv = 0;
    float scale;

    if (unit == KST_UNIT_BOOL) {
        edited(r, kst_prog_edit(&k.prog, id,
                                (uint16_t)(raw != 0u ? 0u : 1u)));
        return;
    }
    if (!kst_prog_editable(&k.prog)
        || !kst_prog_range(&k.prog, id, &lo, &hi)
        || !kst_field_display(id, lo, &dlo)
        || !kst_field_display(id, hi, &dhi)
        || !kst_field_display(id, raw, &dv)) {
        /* The model says why not. */
        (void)kst_prog_edit(&k.prog, id, raw);
        return;
    }
    if (unit == KST_UNIT_FACTOR) {
        choice_open(C_STRETCH, kpn_row_label(r));
        for (unsigned v = lo; v <= hi; ++v) {
            char label[16];

            kpn_fmt_field(id, (uint16_t)v, label, sizeof(label));
            choice_add(label, (int)v);
        }
        sprog_list_current(&k.f, (int32_t)raw);
        k.kp_row = (int)(r - kpn_rows);
        return;
    }
    scale = kpn_decimals_of(id) != 0 ? 10.0f : 1.0f;
    k.kp_row = (int)(r - kpn_rows);
    sprog_keypad(&k.f, (int16_t)k.kp_row, kpn_row_label(r), kpn_unit_of(id),
                 (float)dv / scale, (float)(dlo < dhi ? dlo : dhi) / scale,
                 (float)(dlo < dhi ? dhi : dlo) / scale, kpn_decimals_of(id));
}

/**
 * @brief The highest programming voltage the keypad takes: a standard servo's
 *        until HV SERVO is on, then the port's.
 * @return the voltage, mV
 */
static uint16_t supply_max_mv(void)
{
    return k.hv ? (uint16_t)KST_PORT_SUPPLY_MAX_MV
                : (uint16_t)KST_PANEL_STD_MV;
}

/**
 * @brief A voltage as the settings hold it: a standard servo's at most, and the
 *        port's lowest at least.
 * @param mv the voltage, mV
 * @return it, or the limit it passes, mV
 */
static uint16_t std_mv(long mv)
{
    if (mv < (long)KST_PORT_SUPPLY_MIN_MV) {
        return (uint16_t)KST_PORT_SUPPLY_MIN_MV;
    }
    return mv > (long)KST_PANEL_STD_MV ? (uint16_t)KST_PANEL_STD_MV
                                       : (uint16_t)mv;
}

uint16_t kst_panel_run_mv(void)
{
    return std_mv(lroundf(settings_get(SET_SERVO_PROG_V) * 10.0f) * 100L);
}

/* The programmer's options as the settings keep them.  A voltage above a
 * standard servo's is the session's alone: the settings keep
 * KST_PANEL_STD_MV for it. */
void kpn_options_keep(void)
{
    settings_set(SET_SERVO_PROG_V, (float)std_mv(kst_prog_supply_mv(&k.prog))
                                       / 1000.0f);
    settings_set(SET_SERVO_PROG_I,
                 (float)kst_prog_supply_ma(&k.prog) / 1000.0f);
    settings_set(SET_SERVO_PROG_WAIT, (float)kst_prog_wait_ms(&k.prog));
    settings_request_save();
}

/* The options from the settings.  A stored voltage above a standard
 * servo's is never used, with HV SERVO on or off: it is loaded as
 * KST_PANEL_STD_MV and stored as that.  A voltage above it comes from the
 * warning page and its hold alone (W_HV). */
void kpn_options_load(void)
{
    const long stored = lroundf(settings_get(SET_SERVO_PROG_V) * 10.0f) * 100L;
    const uint16_t mv = std_mv(stored);
    const long ma = lroundf(settings_get(SET_SERVO_PROG_I) * 1000.0f);
    const int wait = settings_get_int(SET_SERVO_PROG_WAIT);

    if (stored != (long)mv) {
        settings_set(SET_SERVO_PROG_V, (float)mv / 1000.0f);
        settings_request_save();
    }
    kst_prog_supply_set(&k.prog, mv, (uint16_t)ma);
    (void)kst_prog_wait_set(&k.prog, (uint32_t)wait);
}

void kpn_keypad_done(int32_t scaled)
{
    if (k.kp_row == KP_VOLTAGE) {
        /* Tenths of a volt. */
        const long mv = (long)scaled * 100L;

        if (mv < (long)KST_PORT_SUPPLY_MIN_MV || mv > (long)supply_max_mv()) {
            return;
        }
        if (mv > (long)KST_PANEL_STD_MV) {
            kpn_warn_hv((uint16_t)mv);
        } else {
            kst_prog_supply_set(&k.prog, (uint16_t)mv,
                                kst_prog_supply_ma(&k.prog));
            kpn_options_keep();
        }
        return;
    }
    if (k.kp_row == KP_CURRENT) {
        if (scaled >= (int32_t)PDMINI_I_MIN_MA
            && scaled <= (int32_t)PDMINI_I_MAX_MA) {
            kst_prog_supply_set(&k.prog, kst_prog_supply_mv(&k.prog),
                                (uint16_t)scaled);
            kpn_options_keep();
        }
        return;
    }
    if (k.kp_row == KP_WAIT) {
        if (scaled >= 0 && kst_prog_wait_set(&k.prog, (uint32_t)scaled)) {
            kpn_options_keep();
        }
        return;
    }
    if (k.kp_row >= 0 && k.kp_row < ROW_COUNT) {
        /* The field's displayed value, its digits after the point
         * included, as the keypad was opened with them. */
        const row_t *r = &kpn_rows[k.kp_row];
        const kst_field_id_t id = (kst_field_id_t)r->what;
        uint16_t raw = 0;

        if (!kst_field_raw_from_display(id, scaled, &raw)) {
            raw = 0xFFFFu;      /* outside the field: the model says so */
        }
        edited(r, kst_prog_edit(&k.prog, id, raw));
    }
}

/* One step of a plus or minus key, in the direction the shown value moves. */
void kpn_step(const row_t *r, bool up)
{
    const kst_field_id_t id = (kst_field_id_t)r->what;
    int32_t a = 0, b = 1;
    bool rising;

    (void)kst_field_display(id, 0, &a);
    (void)kst_field_display(id, 1, &b);
    rising = b >= a;
    edited(r, kst_prog_step(&k.prog, id, up == rising ? 1 : -1));
}

/* A LEAVE whose wait runs: an abort keeps the session. */
bool kpn_leave_waits(const kst_prog_t *p)
{
    /* A LEAVE after a write goes as the supply cycle, REBOOT. */
    return kst_prog_state(p) == KST_PROG_LEAVING
        && (kst_prog_op(p) == LINK_KST_OP_LEAVE
            || kst_prog_op(p) == LINK_KST_OP_REBOOT);
}

void kpn_act(const row_t *r)
{
    kst_prog_t *p = &k.prog;
    const kst_prog_state_t st = kst_prog_state(p);

    /* A card put in, taken out or swapped since the last look is found
     * before the next tap. */
    k.card_look = k.card_look || p->fed;
    switch (r->what) {
    case A_PORT:
        if (st == KST_PROG_PWM && kpn_connect_why() != NULL) {
            ui_action_refused(kpn_connect_why());
        } else if (kpn_connect_waits()) {
            ui_action_refused(TR(OUT_PORT_NOT_READ));
        } else if (st == KST_PROG_PWM) {
            kpn_supply_limits(p);
            if (!kpn_warn_node()) {
                (void)kst_prog_connect(p, kpn_port_no());
            }
        } else if (st == KST_PROG_PROGRAMMING) {
            kpn_warn_leave();
        } else if (st == KST_PROG_ENTERING || st == KST_PROG_WORKING
                   || kpn_leave_waits(p)) {
            kst_prog_abort(p);
        }
        break;
    case A_READ:
        (void)kst_prog_read(p);
        break;
    case A_FILES:
        files_ask(0);
        break;
    case A_RESTORE: {
        const unsigned n = servo_orig_keep_count(true);

        servo_orig_keep_unpick();
        choice_open(C_RESTORE, TR(KP_RESTORE_TITLE));
        for (unsigned from = KST_PROG_FROM_SESSION;
             from < (unsigned)KST_PROG_FROM_COUNT; ++from) {
            if (kst_prog_restore_offered(p, (kst_prog_from_t)from)) {
                choice_add(ui_tr(kpn_from_text(from)), (int)from);
            }
        }
        if (n != 0u && !p->journal_other) {
            char label[SPROG_LIST_LABEL];

            snprintf(label, sizeof(label), TR(SOR_LIST), n);
            choice_add(label, RESTORE_RECORDS);
        }
        if (p->journal) {
            choice_add(TR(KP_FORGET), RESTORE_FORGET);
        }
        break;
    }
    case A_MORE:
        choice_open(C_MORE, TR(KP_MORE));
        if (st == KST_PROG_PWM) {
            char label[KST_PANEL_LINE];
            const unsigned mv = kst_prog_supply_mv(p);
            const int fixed = prog_node_fixed_5v();

            if (fixed >= 0) {
                /* The carrier's buck: 5V, nothing to set. */
                snprintf(label, sizeof(label), TR(KP_SUPPLY_5V_FIXED),
                         (unsigned)fixed);
                choice_add(label, MORE_FIXED);
            } else {
                snprintf(label, sizeof(label), TR(KP_SUPPLY_V), mv / 1000u,
                         mv % 1000u / 100u);
                choice_add(label, MORE_VOLTAGE);
                snprintf(label, sizeof(label), TR(KP_SUPPLY_A),
                         (unsigned)kst_prog_supply_ma(p));
                choice_add(label, MORE_CURRENT);
            }
            snprintf(label, sizeof(label), TR(KP_PWM_WAIT),
                     (unsigned)kst_prog_wait_ms(p));
            choice_add(label, MORE_WAIT);
        } else {
            choice_add(TR(KP_VERIFY), MORE_VERIFY);
            choice_add(TR(KP_DISCARD), MORE_DISCARD);
            /* Only with KST EXPERT MODE ON; a change of the mode closes
             * the list (kpn_mode_sync()). */
            if (kpn_expert()) {
                choice_add(TR(KP_RELEASE_TITLE), MORE_RELEASE);
            }
        }
        break;
    case A_TYPE:
        k.type_file[0] = '\0';
        type_open(TR(KP_TYPE_TITLE));
        break;
    default:
        /* WRITE n VALUES takes no tap: its 2s hold writes
         * (kpn_write_go()). */
        break;
    }
}

/** @brief The caller's look at the card slot (kst_panel_card_check());
 *         kst_panel_init() leaves it. */
static bool (*s_card_fn)(void);

void kst_panel_card_check(bool (*fn)(void)) { s_card_fn = fn; }

/**
 * @brief Whether a card is in the slot now: the caller's look, or the last
 *        feed's card without one.  Not inlined: tools/stack_check.py
 *        follows its call through the pointer by this name
 *        (UI_HOOK_CALLS).
 * @return true with a card mounted
 */
static __attribute__((noinline)) bool kpn_card_now(void)
{
    return s_card_fn != NULL ? s_card_fn() : k.prog.fed && k.prog.f.card;
}

/* A write the session refuses whatever the gate: said at the press, and
 * no hold starts. */
bool kpn_write_refused(void)
{
    kst_prog_t *p = &k.prog;
    const kst_prog_msg_id_t m = kst_prog_write_check(p);

    /* The press looks at a mounted card (kst_panel_card_check()); with
     * none mounted, the slot is looked at once on the frame after, where a
     * card put in is mounted. */
    k.wr_card = kpn_card_now();
    k.card_look = k.card_look || (p->fed && !k.wr_card);
    if (m == KST_PROG_MSG_NONE) {
        return false;
    }
    if (m != KST_PROG_MSG_NEED_ENABLE) {
        (void)kst_prog_write(p);        /* says why not */
        return true;
    }
    if (kst_prog_enable_check(p) != KST_PROG_MSG_NONE) {
        (void)kst_prog_enable(p, true); /* says why not */
        return true;
    }
    return false;
}

/* The model's write gate opened for one operation a hold asked for: a
 * refusal of the gate or of the operation says why and closes it again. */
bool kpn_write_go(void)
{
    kst_prog_t *p = &k.prog;
    const bool had_card = k.wr_card;

    k.wr_card = false;
    /* A card in the slot at the press and gone now: the write would go
     * without the backup file the operator saw promised.  Nothing is sent;
     * the next hold, its press without a card, writes without one. */
    if (had_card && !kpn_card_now()) {
        ui_action_refused(TR(KP_CARD_PULLED));
        return false;
    }
    if (kst_prog_enable(p, true) != KST_PROG_MSG_NONE) {
        return false;                   /* said why not */
    }
    if (kst_prog_write(p) != KST_PROG_MSG_NONE) {
        (void)kst_prog_enable(p, false);
        return false;
    }
    k.wr_on = true;
    return true;
}

void kpn_gated(bool release, const kst_prog_restore_t *plan)
{
    kst_prog_t *p = &k.prog;
    kst_prog_msg_id_t m;

    if (kst_prog_enable(p, true) != KST_PROG_MSG_NONE) {
        return;                         /* said why not */
    }
    m = release ? kst_prog_release(p) : kst_prog_restore(p, plan);
    if (m != KST_PROG_MSG_NONE) {
        (void)kst_prog_enable(p, false);
        return;
    }
    if (!release && plan->from == (uint8_t)KST_PROG_FROM_RUN) {
        servo_orig_keep_restoring();
    }
    k.wr_on = true;
}

void kpn_gate_follow(void)
{
    /* A write, restore or release is in flight while the state is
     * WORKING: its card save, its commands and its read-back. */
    if (k.wr_on && kst_prog_state(&k.prog) != KST_PROG_WORKING) {
        (void)kst_prog_enable(&k.prog, false);
        k.wr_on = false;
    }
}

const row_t *kpn_port_pick_row(void)
{
    if (!prog_choice_offered() || kst_prog_state(&k.prog) != KST_PROG_PWM) {
        return NULL;
    }
    for (int i = 0; i < ROW_COUNT; ++i) {
        const row_t *r = &kpn_rows[i];

        if (r->kind == K_ACT && r->what == A_PORT
            && r->page == kpn_page()) {
            return r;
        }
    }
    return NULL;
}

void kpn_port_list(void)
{
    char label[KST_PANEL_LINE];

    if (prog_choice_locked()) {
        return;                 /* the state line says why */
    }
    choice_open(C_PORT, TR(PC_TITLE));
    for (unsigned i = 0u; i < LINK_PG_PORTS_MAX; ++i) {
        const uint8_t port = port_order_port(i, LINK_PG_PORTS_MAX);
        /* A port an output's slice holds says so in its entry. */
        if (!prog_choice_refusal(port, label, sizeof(label))) {
            port_name_bench_port(port, PORT_NAME_NO_PIN, PORT_NAME_LONG, label,
                           sizeof(label));
        }
        choice_add(label, (int)port);
    }
    sprog_list_ports(&k.f);
    sprog_list_current(&k.f, (int32_t)prog_choice_port());
}

/**
 * @brief The page of a restore from @p from, or why there is none.
 * @param from the source
 */
static void restore_ask(kst_prog_from_t from)
{
    kst_prog_t *p = &k.prog;
    kst_prog_restore_t plan;

    bool ok = kst_prog_restore_plan(p, from, &plan) == KST_PROG_MSG_NONE;
    /* The page's hold opens the write gate (kpn_gated()). */
    if (ok && kst_prog_enable_check(p) != KST_PROG_MSG_NONE) {
        (void)kst_prog_enable(p, true);
        ok = false;
    }
    if (!ok) {
        servo_orig_keep_unpick();       /* said why not, and no page opens */
    } else if (plan.soft != 0u) {
        kpn_warn_check(&plan);
    } else {
        kpn_warn_restore(&plan);
    }
}

void kpn_record_drop(int value)
{
    servo_orig_keep_drop((uint32_t)value);
    if (servo_orig_keep_count(true) != 0u) {
        servo_orig_keep_list(&k.f, C_RECORDS, true, false);
    }
}

void kpn_choice_done(int kind, int value)
{
    kst_prog_t *p = &k.prog;

    if (kind == C_PORT) {
        (void)prog_choice_pick((uint8_t)value);
    } else if (kind == C_STRETCH) {
        const row_t *r = &kpn_rows[k.kp_row];

        edited(r, kst_prog_edit(p, (kst_field_id_t)r->what, (uint16_t)value));
    } else if (kind == C_RESTORE) {
        if (value == RESTORE_FORGET) {
            kst_prog_forget(p);
        } else if (value == RESTORE_RECORDS) {
            servo_orig_keep_list(&k.f, C_RECORDS, true, false);
        } else {
            if (value == (int)KST_PROG_FROM_RUN) {
                (void)servo_orig_keep_pick(0u);
            }
            restore_ask((kst_prog_from_t)value);
        }
    } else if (kind == C_RECORDS) {
        if (value == SERVO_ORIG_LIST_MORE) {
            servo_orig_keep_list(&k.f, C_RECORDS, true, true);
        } else if (servo_orig_keep_pick((uint32_t)value)) {
            restore_ask(KST_PROG_FROM_RUN);
        }
    } else if (kind == C_FILES) {
        if (value == FILES_SAVE) {
            snprintf(k.name, sizeof(k.name), "%s", kst_prog_preset_name(p));
            name_open(KST_PROG_MSG_NONE);
        } else if (value == FILES_NEXT) {
            unsigned total = 0;
            const unsigned next = kst_prog_files_first(p)
                                + kst_prog_file_count(p, &total);

            /* Behind the last file the list starts again. */
            files_ask(next < total ? next : 0u);
        } else {
            load_typed(kst_prog_file_name(p, (unsigned)value));
        }
    } else if (kind == C_TYPE) {
        char name[sizeof(k.type_file)];

        snprintf(name, sizeof(name), "%s", k.type_file);
        k.type_file[0] = '\0';
        if (kst_prog_type_set(p, (unsigned)value) == KST_PROG_MSG_NONE
            && name[0] != '\0') {
            (void)kst_prog_load(p, name);
        }
    } else if (value == MORE_VOLTAGE) {
        k.kp_row = KP_VOLTAGE;
        sprog_keypad(&k.f, KP_VOLTAGE, TR(KP_PROG_VOLTAGE), "V",
                     (float)kst_prog_supply_mv(p) / 1000.0f,
                     (float)KST_PORT_SUPPLY_MIN_MV / 1000.0f,
                     (float)supply_max_mv() / 1000.0f, 1);
    } else if (value == MORE_CURRENT) {
        k.kp_row = KP_CURRENT;
        sprog_keypad(&k.f, KP_CURRENT, TR(KP_PROG_CURRENT), "mA",
                     (float)kst_prog_supply_ma(p), (float)PDMINI_I_MIN_MA,
                     (float)PDMINI_I_MAX_MA, 0);
    } else if (value == MORE_WAIT) {
        k.kp_row = KP_WAIT;
        sprog_keypad(&k.f, KP_WAIT, TR(KP_PWM_WAIT_TITLE), "ms",
                     (float)kst_prog_wait_ms(p), 0.0f,
                     (float)KST_PROG_WAIT_MAX_MS, 0);
    } else if (value == MORE_VERIFY) {
        (void)kst_prog_verify(p);
    } else if (value == MORE_DISCARD) {
        kst_prog_discard(p);
    } else if (value == MORE_FIXED) {
        /* The carrier's 5V: a line to read, nothing to set. */
    } else if (kst_prog_release_check(p) == KST_PROG_MSG_NONE
               || (kst_prog_release_check(p) == KST_PROG_MSG_NEED_ENABLE
                   && kst_prog_enable_check(p) == KST_PROG_MSG_NONE)) {
        /* The write gate is what the hold of the page opens. */
        kpn_warn_release();
    } else {
        (void)kst_prog_release(p);      /* says why not */
    }
}

/* Whether a row's control takes a tap now. */
bool kpn_row_live(const row_t *r)
{
    const kst_prog_t *p = &k.prog;
    const kst_prog_state_t st = kst_prog_state(p);

    if (r->kind == K_LOCKED || !kpn_row_shown(r)) {
        return false;
    }
    if (kst_prog_card_busy(p) && st == KST_PROG_PROGRAMMING) {
        /* A list or a load is on its way: it finds the servo as it is. */
        return false;
    }
    if (r->kind != K_ACT) {
        return kst_prog_editable(p) && st == KST_PROG_PROGRAMMING;
    }
    switch (r->what) {
    case A_PORT:
        /* In PWM always: a press on the grey CONNECT names why. */
        return st == KST_PROG_PWM || st == KST_PROG_PROGRAMMING
            || st == KST_PROG_ENTERING || st == KST_PROG_WORKING
            || kpn_leave_waits(p);
    case A_READ:
        return st == KST_PROG_PROGRAMMING;
    case A_FILES:
        /* A file is saved from and loaded over a servo that is read. */
        return st == KST_PROG_PROGRAMMING && !kst_prog_in_doubt(p);
    case A_RESTORE:
        /* Not under an operation: its record is no interrupted write. */
        return (st == KST_PROG_PWM || st == KST_PROG_PROGRAMMING)
            && (p->journal
                || (st == KST_PROG_PROGRAMMING
                    && servo_orig_keep_count(true) != 0u)
                || kst_prog_restore_offered(p, KST_PROG_FROM_SESSION)
                || kst_prog_restore_offered(p, KST_PROG_FROM_JOURNAL)
                || kst_prog_restore_offered(p, KST_PROG_FROM_RUN));
    case A_MORE:
        return (st == KST_PROG_PROGRAMMING && kst_prog_have_servo(p))
            || (st == KST_PROG_PWM && kpn_on_port());
    case A_TYPE:
        /* The type of a servo read; never written to it. */
        return st == KST_PROG_PROGRAMMING && kst_prog_have_servo(p);
    default:
        return st == KST_PROG_PROGRAMMING && kst_prog_changes(p) != 0u;
    }
}

bool kst_panel_row_live(int page, int row, int col)
{
    const row_t *r = kpn_row_at(page, row, col);

    return r != NULL && kpn_row_live(r);
}
