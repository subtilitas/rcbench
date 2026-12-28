/**
 * @file
 * @brief The warning pages of the programmer's overlay.
 *
 * The warning pages of the programmer's overlay for KST and Chaservo
 * servos: what a restore, a soft limit, a file, a release, a leave, a
 * check and HV SERVO each say before they act, and APPLY's hold that
 * acts.  The frame (sprog.h) holds, draws and presses the page; this file
 * writes its lines and acts on its hold.  WRITE n VALUES has no page: its
 * own 2s hold writes.  The state and the seam are kst_panel_int.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "kst_panel.h"

#include <stdio.h>
#include <string.h>

#include "kst_limits.h"
#include "kst_port.h"
#include "kst_reg.h"
#include "prog_node.h"
#include "ui_card_text.h"
#include "ui_text.h"
#include "ui_widgets.h"

/* Last: k names the state, which no header included after it may meet. */
#include "kst_panel_int.h"

/**
 * @brief Opens the warning page of kind @p kind: its title, the label of
 *        its hold button and the hint a short release shows.  A drop page
 *        lists unwritten edits: its hold leaves without them and STAY
 *        keeps them.
 * @param kind   the page, W_*
 * @param danger true for a danger page
 * @param title  its title
 * @param apply  its hold button's label
 * @param hint   the hint, a hold hint's text id
 * @param drop   true for the drop page
 */
static void warn_open(int kind, bool danger, const char *title,
                      const char *apply, int hint, bool drop)
{
    sprog_page_open(&k.f, (int16_t)kind, danger, title, apply,
                    kind == W_LEAVE ? TR(SET_STAY) : TR(CANCEL),
                    (int16_t)hint, drop);
    k.pg.no_file = false;
}

/**
 * @brief The frame's level of a page line's level.
 * @param level the kst_prog_level_t
 * @return the sprog_level_t
 */
static uint8_t page_level(kst_prog_level_t level)
{
    return level == KST_PROG_DANGER ? SPROG_LV_DANGER
         : level == KST_PROG_WARN   ? SPROG_LV_WARN
                                    : SPROG_LV_TEXT;
}

/**
 * @brief Takes the next line of the page at @p level and returns its
 *        buffer, SPROG_LINE bytes; the page's last line again once it is
 *        full.
 * @param level the line's level
 * @return the line's buffer
 */
static char *warn_line(kst_prog_level_t level)
{
    sprog_t *f = &k.f;

    if (!sprog_page_line(f, "", page_level(level))) {
        f->page.level[SPROG_PAGE_LINES - 1] = page_level(level);
    }
    return f->page.line[f->page.count - 1];
}

/**
 * @brief Adds the line @p s to the page at @p level.
 * @param level the line's level
 * @param s     the text
 */
static void warn_text(kst_prog_level_t level, const char *s)
{
    snprintf(warn_line(level), SPROG_LINE, "%s", s);
}

/**
 * @brief Adds the horn warning: for every restore, and for a release that
 *        is the session's first write.
 * @param moves true where the write moves the horn
 */
static void warn_horn(bool moves)
{
    if (moves || kst_prog_first_write(&k.prog)) {
        warn_text(KST_PROG_DANGER, TR(KP_HORN_FREE));
        warn_text(KST_PROG_WARN, TR(KP_BENCH_FIRST));
    }
}

/**
 * @brief One value a write changes: the servo's, the new one, the unit once.  In
 *        the warning colour where the field is at fault for a soft limit, and
 *        where KST EXPERT MODE OFF hides it, marked so (KP_HIDDEN_VALUE).
 * @param id the field
 * @param to the registers the write leaves
 * @param soft the fields past a soft limit
 */
static void value_line(kst_field_id_t id, const kst_image_t *to,
                       kst_field_set_t soft)
{
    const char *name = kpn_field_name(id);
    const bool hidden = kpn_field_hidden(id);
    char was[24], now[24];

    kpn_fmt_value(id, kst_field_get(kst_prog_servo(&k.prog), id), was,
              sizeof(was), false);
    kpn_fmt_field(id, kst_field_get(to, id), now, sizeof(now));
    if (name == NULL) {
        name = id == KST_F_NODE_ADDR ? "Pairing" : kst_field(id)->name;
    }
    snprintf(warn_line(kpn_in_set(soft, id) || hidden ? KST_PROG_WARN
                                                       : KST_PROG_INFO),
             SPROG_LINE, hidden ? TR(KP_HIDDEN_VALUE) : "%s: %s -> %s",
             name, was, now);
}

/**
 * @brief Line @p i of @p n, of @p rows rows, is shown with @p used rows taken by
 *        the lines before it, on at most @p room lines and @p room_rows rows: a
 *        line that is not the last leaves a row for the count of the rest.
 * @param i the line, from 0
 * @param n how many lines there are
 * @param rows the rows line @p i takes
 * @param used the rows taken so far
 * @param room the most lines
 * @param room_rows the most rows
 * @return true when the line has room
 */
static bool warn_room(int i, int n, int rows, int used, int room,
                      int room_rows)
{
    const int after = i == n - 1 ? 0 : 1;

    return i + 1 + after <= room && used + rows + after <= room_rows;
}

/**
 * @brief The values in which @p to differs from the servo, in the order of the
 *        tabs, on at most @p room lines and @p room_rows rows.  More than fit
 *        leave the last line to their count.  With KST EXPERT MODE OFF the
 *        hidden ones come first, each on its line (kpn_field_hidden()): the
 *        count is of values a tab shows.  A draft and a file differ from the
 *        servo in the editable fields only, of which 3 are hidden, and the
 *        least room, a file's FILE_VALUES, holds them and the count.
 * @param to the registers the write leaves
 * @param room the most lines
 * @param room_rows the most rows
 */
static void warn_values(const kst_image_t *to, int room, int room_rows)
{
    const kst_field_set_t soft = kst_prog_soft_fields(&k.prog, to);
    uint8_t ids[ROW_COUNT];
    int n = 0;

    for (int pass = 0; pass < 2; ++pass) {
        for (int i = 0; i < ROW_COUNT; ++i) {
            const kst_field_id_t id = (kst_field_id_t)kpn_rows[i].what;

            if (kpn_rows[i].kind != K_ACT
                && kpn_field_hidden(id) == (pass == 0)
                && kst_field_get(to, id)
                       != kst_field_get(kst_prog_servo(&k.prog), id)) {
                ids[n++] = (uint8_t)id;
            }
        }
    }
    for (int i = 0, used = 0; i < n; ++i) {
        if (!warn_room(i, n, 1, used, room, room_rows)) {
            snprintf(warn_line(KST_PROG_INFO), SPROG_LINE,
                     TR(KP_VALUES_MORE), (unsigned)(n - i));
            break;
        }
        value_line((kst_field_id_t)ids[i], to, soft);
        used += kst_panel_text_rows(k.f.page.line[k.f.page.count - 1]);
    }
}

/**
 * @brief The warnings of @p rules, one line each, on at most @p room lines and
 *        @p room_rows rows.  More than fit leave the last line to their count.
 * @param rules the rules broken, a bit each
 * @param room the most lines
 * @param room_rows the most rows
 */
static void warn_rules(kst_rules_t rules, int room, int room_rows)
{
    int16_t lines[KST_RULE_COUNT];
    int n = 0;

    for (unsigned rule = 0; rule < (unsigned)KST_RULE_COUNT; ++rule) {
        bool twice = false;

        if ((rules & KST_RULE_BIT(rule)) == 0u) {
            continue;
        }
        /* Two rules share a line where the line says the same of both. */
        for (int i = 0; i < n; ++i) {
            twice = twice || lines[i] == kpn_rule[rule];
        }
        if (!twice) {
            lines[n++] = kpn_rule[rule];
        }
    }
    for (int i = 0, used = 0; i < n; ++i) {
        const char *t = ui_tr((ui_text_id_t)lines[i]);
        const int rows = kst_panel_text_rows(t);

        if (!warn_room(i, n, rows, used, room, room_rows)) {
            if (n - i == 1) {
                warn_text(KST_PROG_WARN, TR(KP_CHECK_MORE_ONE));
            } else {
                snprintf(warn_line(KST_PROG_WARN), SPROG_LINE,
                         TR(KP_CHECK_MORE), (unsigned)(n - i));
            }
            break;
        }
        warn_text(KST_PROG_WARN, t);
        used += rows;
    }
}

void kpn_warn_soft(const row_t *r)
{
    const kst_field_id_t id = (kst_field_id_t)r->what;

    warn_open(W_SOFT, false, TR(KP_SOFT_TITLE), TR(SV_HOLD_TO_APPLY),
              TX_HOLD_HINT_APPLY, false);
    /* From the servo's value, not from an edit before this one. */
    value_line(id, kst_prog_soft_image(&k.prog), 0u);
    warn_rules(kst_prog_soft_rules(&k.prog), WARN_RULES - 1,
               sprog_page_room(&k.f));
}

/**
 * @brief Whether a write that saves the servo to a file first has no card to
 *        take one: it goes without, and its page says so.
 * @return true when it has none
 */
static bool no_card(void)
{
    return kst_prog_save_none(&k.prog);
}

/**
 * @brief What a write with no card leaves out, on the page whose hold sends it.
 * @return true when the page got the lines
 */
static bool warn_no_file(void)
{
    if (!no_card()) {
        return false;
    }
    k.pg.no_file = true;
    warn_text(KST_PROG_WARN, kpn_card_tr(UI_CARD_AT_KP_NO_FILE));
    warn_text(KST_PROG_WARN, TR(KP_NO_FILE_2));
    warn_text(KST_PROG_WARN, TR(KP_NO_FILE_3));
    return true;
}

/**
 * @brief Adds the line that says where the write's backup goes, or that the
 *        card is missing.
 */
static void warn_card(void)
{
    if (warn_no_file()) {
        return;
    }
    if (kst_prog_save_first(&k.prog)) {
        warn_text(KST_PROG_INFO, TR(KP_WRITE_BACKUP));
    } else {
        warn_text(KST_PROG_INFO, k.prog.f.card
                                     ? TR(KP_WRITE_CARD)
                                     : kpn_card_tr(UI_CARD_AT_KP_WRITE));
    }
}

/**
 * @brief The fields in which @p a differs from the servo, register 01's copy of
 *        Max. Duty left out.
 * @param a the registers to compare
 * @return how many fields
 */
static unsigned differing(const kst_image_t *a)
{
    unsigned n = 0;

    for (unsigned id = 0; id < KST_F_COUNT; ++id) {
        if (id != KST_F_DUTY_COPY
            && kst_field_get(a, (kst_field_id_t)id)
                   != kst_field_get(kst_prog_servo(&k.prog),
                                    (kst_field_id_t)id)) {
            ++n;
        }
    }
    return n;
}

/**
 * @brief Returns the text id of a file's kind, -1 for any other.
 * @param kind the file's kind
 * @return a ui_text_id_t
 */
static int kind_text(kst_prog_file_kind_t kind)
{
    return kind == KST_PROG_FILE_EDITED    ? TX_KP_FILE_EDITED
         : kind == KST_PROG_FILE_UNTYPED   ? TX_KP_FILE_UNTYPED
                                           : -1;
}

/* A file whose values pass soft limits: its warnings, and the draft takes
 * it after the hold. */
void kpn_warn_file(void)
{
    const kst_prog_t *p = &k.prog;
    const int kind = kind_text(kst_prog_load_kind(p));

    warn_open(W_SOFT, false, TR(KP_FILE_TITLE), TR(KP_HOLD_LOAD),
              TX_HOLD_HINT_LOAD, false);
    if (differing(kst_prog_soft_image(p)) == 1u) {
        snprintf(warn_line(KST_PROG_INFO), SPROG_LINE,
                 TR(KP_FILE_DIFF_ONE), kpn_shown(kst_prog_card_name(p)));
    } else {
        snprintf(warn_line(KST_PROG_INFO), SPROG_LINE, TR(KP_FILE_DIFF),
                 kpn_shown(kst_prog_card_name(p)),
                 differing(kst_prog_soft_image(p)));
    }
    if (kind >= 0) {
        kpn_kind_line(warn_line(KST_PROG_INFO), kind);
    }
    warn_values(kst_prog_soft_image(p), FILE_VALUES, FILE_VALUES);
    warn_rules(kst_prog_soft_rules(p), SPROG_PAGE_LINES - k.f.page.count,
               sprog_page_room(&k.f));
}

ui_text_id_t kpn_from_text(unsigned from)
{
    return from == KST_PROG_FROM_SESSION ? TX_KP_FROM_SESSION
         : from == KST_PROG_FROM_RUN     ? TX_KP_FROM_RUN
                                         : TX_KP_FROM_JOURNAL;
}

/**
 * @brief The values KST EXPERT MODE OFF hides that a restore by @p plan
 *        changes, each on its line in the tabs' order with the pairing
 *        value last.  A restore from a record or a run writes the editable
 *        fields alone, 3 of them hidden; the session's backup every
 *        register, of which the session changed at most those 3 and the
 *        pairing value (a backup of another servo is none,
 *        kst_prog_restore_source()).  The page leaves 4 lines at the least
 *        for them.  Where the servo's values are not known, one line names
 *        them all.  Nothing with the mode ON.
 * @param plan the restore
 */
static void warn_hidden_restore(const kst_prog_restore_t *plan)
{
    const kst_prog_from_t from = (kst_prog_from_t)plan->from;
    const kst_image_t *src = kst_prog_restore_source(&k.prog, from);
    uint8_t ids[ROW_COUNT + 1];
    int n = 0;

    if (kpn_expert() || src == NULL) {
        return;
    }
    if (plan->writes == 0xFFu) {
        warn_text(KST_PROG_WARN, TR(KP_HIDDEN_UNKNOWN));
        return;
    }
    for (int i = 0; i <= ROW_COUNT; ++i) {
        const kst_field_id_t id = i < ROW_COUNT
                                ? (kst_field_id_t)kpn_rows[i].what
                                : KST_F_NODE_ADDR;

        if ((i == ROW_COUNT || kpn_rows[i].kind != K_ACT)
            && kpn_field_hidden(id)
            && (from == KST_PROG_FROM_SESSION
                || kst_field(id)->access == KST_ACCESS_EDITABLE)
            && kst_field_get(src, id)
                   != kst_field_get(kst_prog_servo(&k.prog), id)) {
            ids[n++] = (uint8_t)id;
        }
    }
    for (int i = 0; i < n; ++i) {
        value_line((kst_field_id_t)ids[i], src, 0u);
    }
}

/**
 * @brief Where the values of a restore are from: the text of its source, or
 *        for a failed run its record by name and whose it may be.
 * @param plan the restore
 */
static void warn_from(const kst_prog_restore_t *plan)
{
    char t[SPROG_LINE];

    if (plan->from != (uint8_t)KST_PROG_FROM_RUN
        || !servo_orig_keep_said(0u, t, sizeof(t))) {
        warn_text(KST_PROG_INFO, ui_tr(kpn_from_text(plan->from)));
        return;
    }
    warn_text(KST_PROG_INFO, t);
    if (servo_orig_keep_said(1u, t, sizeof(t))) {
        warn_text(KST_PROG_WARN, t);
    }
}

void kpn_warn_restore(const kst_prog_restore_t *plan)
{
    warn_open(W_RESTORE, true, TR(KP_RESTORE_TITLE), TR(KP_HOLD_RESTORE),
              TX_HOLD_HINT_RESTORE, false);
    k.pg.plan = *plan;
    warn_from(plan);
    if (plan->writes == 0xFFu) {
        warn_text(KST_PROG_INFO, TR(KP_RESTORE_ALL));
    } else if (plan->writes == 1u) {
        warn_text(KST_PROG_INFO, TR(KP_RESTORE_ONE));
    } else {
        snprintf(warn_line(KST_PROG_INFO), SPROG_LINE, TR(KP_RESTORE_N),
                 (unsigned)plan->writes);
    }
    if (plan->stay != 0u) {
        kpn_stay_line(warn_line(KST_PROG_WARN), (unsigned)plan->stay);
    }
    if (plan->unchecked) {
        warn_text(KST_PROG_WARN, TR(KP_RESTORE_UNCHECKED));
    }
    if (plan->from == (uint8_t)KST_PROG_FROM_RUN) {
        /* The two ends and the two pulses, the old and the new. */
        warn_values(kst_prog_restore_source(&k.prog, KST_PROG_FROM_RUN), 4, 4);
    } else {
        warn_hidden_restore(plan);
    }
    warn_horn(true);
    if (plan->from != KST_PROG_FROM_SESSION) {
        warn_card();
    } else {
        (void)warn_no_file();
    }
}

/* A backup whose values pass soft limits the servo's own keep: its
 * warnings first, and the restore's page after the hold. */
void kpn_warn_check(const kst_prog_restore_t *plan)
{
    warn_open(W_CHECK, false, TR(KP_CHECK_TITLE), TR(KP_HOLD_NEXT),
              TX_HOLD_HINT_CONTINUE, false);
    k.pg.plan = *plan;
    warn_from(plan);
    warn_text(KST_PROG_INFO, TR(KP_CHECK_1));
    warn_rules(plan->soft, WARN_RULES - k.f.page.count,
               sprog_page_room(&k.f));
}

void kpn_warn_release(void)
{
    warn_open(W_RELEASE, true, TR(KP_RELEASE_TITLE), TR(KP_HOLD_WRITE),
              TX_HOLD_HINT_WRITE, false);
    warn_text(KST_PROG_WARN, TR(KP_RELEASE_1));
    warn_text(KST_PROG_INFO, TR(KP_RELEASE_2));
    warn_text(KST_PROG_INFO, TR(KP_RELEASE_3));
    warn_horn(false);
    (void)warn_no_file();
}

/* The way back to PWM: the edits it drops unwritten, then through a
 * supply cycle after a write with a switchable supply (PD mini or the
 * carrier's fixed 5V), with a note of the cycle the values wait for
 * without one. */
void kpn_warn_leave(void)
{
    const kst_prog_t *p = &k.prog;
    const bool doubt = kst_prog_in_doubt(p);
    /* A servo in doubt has no image to list edits against: its page names
     * the doubt and the restore, with STAY. */
    const bool drop = !doubt && kst_prog_have_servo(p)
                      && kst_prog_changes(p) != 0u;
    const bool cycles = kst_prog_leave_cycles(p);
    const bool owed = !cycles && kst_prog_cycle_owed(p);
    /* The lines under the edits: the cycle's one or two and the tester's
     * signal. */
    const int tail = (owed ? 2 : 1) + 1;
    const int tail_rows =
        (cycles ? kst_panel_text_rows(TR(KP_LEAVE_CYCLE))
                : kst_panel_text_rows(TR(KP_LEAVE_1))
                      + (owed ? kst_panel_text_rows(TR(KP_M_LEFT_NOTE)) : 0))
        + kst_panel_text_rows(TR(KP_LEAVE_2));

    if (drop) {
        /* The edits listed: the hold leaves without writing them, STAY
         * keeps them. */
        warn_open(W_LEAVE, false, TR(KP_LEAVE_TITLE), TR(KP_HOLD_LEAVE_DROP),
                  TX_HOLD_HINT_LEAVE_DROP, true);
    } else {
        warn_open(W_LEAVE, false, TR(KP_LEAVE_TITLE), TR(KP_HOLD_LEAVE),
                  TX_HOLD_HINT_LEAVE, false);
    }
    if (drop || cycles) {
        sprog_page_cuts(&k.f);
    }
    if (doubt) {
        warn_text(KST_PROG_DANGER, TR(KP_LEAVE_DOUBT_1));
        warn_text(KST_PROG_DANGER, TR(KP_LEAVE_DOUBT_2));
    }
    if (kst_prog_changes(p) != 0u) {
        warn_text(KST_PROG_WARN, TR(KP_LEAVE_CHANGES));
    }
    if (drop) {
        warn_values(kst_prog_draft(p),
                    SPROG_PAGE_LINES - k.f.page.count - tail,
                    sprog_page_room(&k.f) - tail_rows);
    }
    if (cycles) {
        /* The written values act after this power-up. */
        warn_text(KST_PROG_INFO, TR(KP_LEAVE_CYCLE));
    } else {
        warn_text(KST_PROG_INFO, TR(KP_LEAVE_1));
        if (owed) {
            warn_text(KST_PROG_WARN, TR(KP_M_LEFT_NOTE));
        }
    }
    warn_text(KST_PROG_WARN, TR(KP_LEAVE_2));
}

/* A programming voltage above what a standard servo is rated for. */
void kpn_warn_hv(uint16_t mv)
{
    warn_open(W_HV, true, TR(KP_PROG_VOLTAGE), TR(SV_HOLD_TO_APPLY),
              TX_HOLD_HINT_APPLY, false);
    k.pg.mv = mv;
    snprintf(warn_line(KST_PROG_INFO), SPROG_LINE, TR(KP_SUPPLY_V),
             (unsigned)(mv / 1000u), (unsigned)(mv % 1000u / 100u));
    warn_text(KST_PROG_WARN, TR(SV_HV_1));
    warn_text(KST_PROG_WARN, TR(SV_HV_2));
    warn_text(KST_PROG_WARN, TR(SV_HV_3));
    warn_text(KST_PROG_DANGER, TR(SV_HV_4));
    warn_text(KST_PROG_INFO, TR(SV_HV_5));
}

bool kpn_warn_node(void)
{
    uint16_t set = 0u;
    char line[SPROG_LINE];
    if (!prog_node_ask("KST", kst_prog_supply_mv(&k.prog), line,
                       sizeof(line), &set)) {
        return false;
    }
    warn_open(W_NODE, false, TR(PNP_ASK_TITLE), TR(PNP_HOLD_CONNECT),
              TX_HOLD_HINT_CONNECT, false);
    sprog_page_action(&k.f);
    warn_text(KST_PROG_WARN, line);
    if (set != 0u) {
        snprintf(warn_line(KST_PROG_INFO), SPROG_LINE, TR(PNP_ASK_SET),
                 (unsigned)(set / 1000u), (unsigned)(set % 1000u / 10u));
    } else {
        warn_text(KST_PROG_INFO, TR(PNP_ASK_UNSET));
    }
    warn_text(KST_PROG_INFO, TR(PNP_ASK_STAY));
    return true;
}

/* The hold completed: what the page asked for.  The frame has closed the
 * page; its flash runs on. */
void kpn_warn_apply(int what)
{
    const int kind = what;
    const kst_prog_restore_t plan = k.pg.plan;
    const uint16_t mv = k.pg.mv;
    const bool drop = k.f.page.drop;
    /* The card left the slot under a page that promised a file: the page
     * comes back with what a write without one leaves out, and nothing is
     * sent before its own hold. */
    const bool unsaid = no_card() && !k.pg.no_file;

    switch (kind) {
    case W_SOFT:
        kst_prog_soft_confirm(&k.prog);
        break;
    case W_RESTORE:
        if (unsaid) {
            kpn_warn_restore(&plan);
        } else {
            kpn_gated(false, &plan);
        }
        break;
    case W_CHECK:
        kpn_warn_restore(&plan);
        break;
    case W_RELEASE:
        if (unsaid) {
            kpn_warn_release();
        } else {
            kpn_gated(true, NULL);
        }
        break;
    case W_NODE:
        /* The CONNECT the page asked about, if the port still takes it. */
        if (kst_prog_state(&k.prog) == KST_PROG_PWM) {
            if (prog_node_why() != NULL) {
                ui_action_refused(prog_node_why());
            } else {
                (void)kst_prog_connect(&k.prog, kpn_port_no());
            }
        }
        break;
    case W_HV:
        if (k.hv) {
            kst_prog_supply_set(&k.prog, mv, kst_prog_supply_ma(&k.prog));
            kpn_options_keep();
        }
        break;
    default:
        /* The edits the page listed go unwritten.  Dropped first, while
         * the session takes the LEAVE: a session busy keeps them, and the
         * LEAVE says why it waits. */
        if (drop && kst_prog_state(&k.prog) == KST_PROG_PROGRAMMING
            && !kst_prog_card_busy(&k.prog)) {
            kst_prog_discard(&k.prog);
        }
        (void)kst_prog_leave(&k.prog);
        break;
    }
}
