/**
 * @file
 * @brief The hold pages of the Hitec programmer's overlay: LEAVE, RELEASE
 *        PORT, CHECK THIS CHANGE, REPAIR CHECKSUM and RESTORE, what each
 *        says before it acts, and what its hold does, also for the pages
 *        of hitec_panel_file.c.  WRITE n VALUES has no page: its own 2s
 *        hold writes.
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
#include "hitec_prog_run.h"
#include "hitec_reg.h"
#include "port_name.h"
#include "prog_node.h"
#include "ui_text.h"
#include "ui_widgets.h"

/* Last: its layout macros and hp, the state, which no header included
 * after it may meet. */
#include "hitec_panel_int.h"

/**
 * @brief The frame's level of a page line's level.
 * @param level hitec_prog_level_t
 * @return the sprog_level_t
 */
static uint8_t page_level(unsigned level)
{
    return level == HITEC_PROG_DANGER ? (uint8_t)SPROG_LV_DANGER
         : level == HITEC_PROG_WARN   ? (uint8_t)SPROG_LV_WARN
                                      : (uint8_t)SPROG_LV_TEXT;
}

void hpn_page_open(int kind, bool danger, const char *title,
                   const char *apply, int hint)
{
    hpn_close_editors();
    sprog_page_open(&hp.f, (int16_t)kind, danger, title, apply,
                    kind == W_LEAVE ? TR(SET_STAY) : TR(CANCEL),
                    (int16_t)hint, false);
}

void hpn_page_add(unsigned level, const char *s)
{
    (void)sprog_page_line(&hp.f, s, page_level(level));
}

bool hpn_page_node(void)
{
    uint16_t set = 0u;
    char line[SPROG_LINE];
    if (!prog_node_ask("HITEC", hitec_prog_mv(&hp.prog), line, sizeof(line),
                       &set)) {
        return false;
    }
    hpn_page_open(W_NODE, false, TR(PNP_ASK_TITLE), TR(PNP_HOLD_CONNECT),
                  TX_HOLD_HINT_CONNECT);
    sprog_page_action(&hp.f);
    hpn_page_add(HITEC_PROG_WARN, line);
    if (set != 0u) {
        snprintf(line, sizeof(line), TR(PNP_ASK_SET), (unsigned)(set / 1000u),
                 (unsigned)(set % 1000u / 10u));
        hpn_page_add(HITEC_PROG_INFO, line);
    } else {
        hpn_page_add(HITEC_PROG_INFO, TR(PNP_ASK_UNSET));
    }
    hpn_page_add(HITEC_PROG_INFO, TR(PNP_ASK_STAY));
    return true;
}

/**
 * @brief The count of a draft's stored values that no value line names, a
 *        loaded classic cell outside the settings: WRITE n VALUES counts
 *        them, so the leave page says they are not written.
 * @param draft the draft
 */
static void leave_raw(const hitec_image_t *draft)
{
    const unsigned raw = hitec_prog_raw_cells(&hp.prog, draft);

    if (raw != 0u) {
        char line[HITEC_PANEL_LINE];

        snprintf(line, sizeof(line), TR(HP_LEAVE_RAW), raw);
        hpn_page_add(HITEC_PROG_WARN, line);
    }
}

void hpn_page_leave(void)
{
    const hitec_prog_t *p = &hp.prog;
    const hitec_image_t *draft = hitec_prog_draft(p);
    const bool drop = draft != NULL && hitec_prog_changes(p) != 0u;

    if (drop) {
        /* The edits listed: the hold leaves without writing them, STAY
         * keeps them. */
        hpn_close_editors();
        sprog_page_open(&hp.f, W_LEAVE, false, TR(KP_LEAVE_TITLE),
                        TR(KP_HOLD_LEAVE_DROP), TR(SET_STAY),
                        TX_HOLD_HINT_LEAVE_DROP, true);
        hpn_page_add(HITEC_PROG_WARN, TR(KP_LEAVE_CHANGES));
        hpn_page_values(draft, HP_PAGE_VALUES);
        leave_raw(draft);
    } else {
        hpn_page_open(W_LEAVE, false, TR(KP_LEAVE_TITLE), TR(KP_HOLD_LEAVE),
                      TX_HOLD_HINT_LEAVE);
    }
    /* A classic servo's way back switches the supply off. */
    if (drop || hitec_prog_series(p) == (uint8_t)HITEC_CLASSIC) {
        sprog_page_cuts(&hp.f);
    }
    if (hitec_prog_series(p) == (uint8_t)HITEC_CLASSIC) {
        hpn_page_add(HITEC_PROG_INFO, TR(HP_LEAVE_C));
    } else {
        hpn_page_add(HITEC_PROG_INFO, TR(KP_LEAVE_1));
        hpn_page_add(HITEC_PROG_INFO, TR(HP_LEAVE_D));
    }
    hpn_page_add(HITEC_PROG_INFO, TR(KP_LEAVE_2));
    (void)hpn_page_fit();
}

void hpn_page_release(void)
{
    char line[HITEC_PANEL_LINE];
    char port[32];

    port_name_session(hpn_session_place(), PORT_NAME_SHORT, port, sizeof(port));
    hpn_page_open(W_RELEASE, false, TR(HP_RELEASE),  TR(HP_HOLD_RELEASE), TX_HOLD_HINT_RELEASE);
    sprog_page_cuts(&hp.f);     /* it ends the other session */
    snprintf(line, sizeof(line), TR(HP_RELEASE_1), port);
    hpn_page_add(HITEC_PROG_INFO, line);
    hpn_page_add(HITEC_PROG_INFO, TR(HP_RELEASE_2));
    hpn_page_add(HITEC_PROG_INFO, TR(KP_LEAVE_2));
    hpn_page_add(HITEC_PROG_INFO, TR(HP_RELEASE_3));
}

/* ------------------------------------------------------------- the pages */

void hpn_page_values(const hitec_image_t *to, int room)
{
    uint8_t ids[HP_ROW_COUNT];
    int n = 0;
    char line[HITEC_PANEL_LINE];

    for (int i = 0; i < HP_ROW_COUNT; ++i) {
        const hpn_row_t *r = &hpn_rows[i];

        if (r->kind == K_SHOW && r->what < (uint8_t)HITEC_P_COUNT
            && hpn_row_shown(r) && hitec_prog_differs(&hp.prog, to, r->what)) {
            ids[n++] = r->what;
        }
    }
    /* The values fold into "and n more" past @p room lines, and again
     * where the page does not fit (hpn_page_fit()). */
    sprog_page_group(&hp.f, n, room, SPROG_ALL, SPROG_FOLD_VALUES,
                     SPROG_LV_TEXT);
    for (int i = 0; i < n; ++i) {
        hitec_value_t v;
        unsigned level = HITEC_PROG_INFO;

        if (hitec_param_get(to, hitec_prog_layout(&hp.prog), ids[i], &v)
                == HITEC_GET_OK
            && hitec_prog_rules(&hp.prog, ids[i], v.value) != 0u) {
            level = HITEC_PROG_WARN;
        }
        hpn_change_line(ids[i], to, line, sizeof(line));
        if (!sprog_page_item(&hp.f, line, page_level(level))) {
            break;
        }
    }
}

bool hpn_page_fit(void)
{
    return sprog_page_fit(&hp.f);
}

int hpn_page_part(int from)
{
    return sprog_page_part(&hp.f, from);
}

/**
 * @brief The lines hpn_page_saves() adds.
 * @return 1 for the backup file to come, 3 for none without a card, 0
 *         where the backup is saved already
 */
static int saves_lines(void)
{
    const hitec_prog_t *p = &hp.prog;

    return hitec_prog_backup_due(p)                       ? 1
         : p->have_bk && !p->bk_saved && !p->f.card       ? 3
                                                          : 0;
}

/** @brief Where the values before a write are recorded: the card or RAM.
 *         The lines of no backup file without a card say RAM already. */
static void page_record(void)
{
    if (saves_lines() != 3) {
        hpn_page_add(HITEC_PROG_INFO, hp.prog.f.card ? TR(HP_WRITE_RECORD)
                                                     : TR(KP_WRITE_NO_CARD));
    }
}

/** @brief The warning of each soft rule, in hitec_prog_rule_t's order. */
static const ui_text_id_t k_rule[HITEC_RULE_COUNT] = {
    TX_KP_W_SPD_SLOW, TX_KP_W_DEAD_BAND_NARROWED, TX_HP_SOFT_OVERLOAD,
    TX_KP_W_END_MOVED, TX_KP_W_NEUTRAL_MOVED, TX_KP_W_REVERSION_CHANGED,
    TX_KP_W_UNCONT_POS_FAR,
};

void hpn_page_rules(uint16_t rules)
{
    for (unsigned r = 0; r < (unsigned)HITEC_RULE_COUNT; ++r) {
        if ((rules & HITEC_RULE_BIT(r)) != 0u) {
            hpn_page_add(HITEC_PROG_WARN, ui_tr(k_rule[r]));
        }
    }
}

void hpn_page_soft(void)
{
    const hitec_prog_t *p = &hp.prog;
    const hitec_image_t *draft = hitec_prog_draft(p);
    uint8_t id = 0;
    int32_t v = 0;
    const uint16_t rules = hitec_prog_pending(p, &id, &v);

    hpn_page_open(W_SOFT, false, TR(KP_SOFT_TITLE),  TR(SV_HOLD_TO_APPLY), TX_HOLD_HINT_APPLY);
    /* Opened for an edit that waits: a servo is read, so a draft stands. */
    if (draft != NULL) {
        hitec_image_t trial;
        char line[HITEC_PANEL_LINE];

        /* The edit as the draft would take it, from the servo's value:
         * not from an edit before this one. */
        trial = *draft;
        (void)hitec_param_set(&trial, hitec_prog_layout(p), id, v);
        hpn_change_line(id, &trial, line, sizeof(line));
        hpn_page_add(HITEC_PROG_INFO, line);
    }
    hpn_page_rules(rules);
}

void hpn_page_repair(void)
{
    const hitec_image_t *s = hitec_prog_servo(&hp.prog);

    hpn_page_open(W_REPAIR, true, TR(HP_REPAIR),  TR(HP_HOLD_REPAIR), TX_HOLD_HINT_REPAIR);
    /* The write gate has passed: a servo is read. */
    if (s != NULL) {
        char line[HITEC_PANEL_LINE];

        snprintf(line, sizeof(line), TR(HP_REPAIR_1),
                 (unsigned)hitec_image_cell(s, HITEC_C_SUM_LAST),
                 (unsigned)hitec_c_balance(s));
        hpn_page_add(HITEC_PROG_INFO, line);
    }
    hpn_page_add(HITEC_PROG_INFO, TR(KP_WRITE_2));
    hpn_page_saves();
    page_record();
    (void)hpn_page_fit();
}

void hpn_page_restore(void)
{
    hitec_image_t to;

    hpn_page_open(W_RESTORE, true, TR(KP_RESTORE_TITLE),  TR(KP_HOLD_RESTORE), TX_HOLD_HINT_RESTORE);
    hpn_page_add(HITEC_PROG_INFO, TR(KP_FROM_JOURNAL));
    /* The write gate has passed: a record of this servo stands. */
    if (hitec_prog_restore_image(&hp.prog, &to)) {
        hpn_page_values(&to, HP_PAGE_VALUES);
    }
    hpn_page_add(HITEC_PROG_INFO, TR(KP_WRITE_2));
    hpn_page_saves();
    (void)hpn_page_fit();
}

void hpn_page_record(void)
{
    hitec_prog_t *p = &hp.prog;
    char line[HITEC_PANEL_LINE];
    uint16_t reg[2];
    uint16_t rules = 0u;

    if (!servo_orig_keep_ends(reg) || !hitec_prog_draft_ends(p, reg, &rules)) {
        servo_orig_keep_unpick();
        return;                         /* the edit said why not */
    }
    if (hitec_prog_changes(p) == 0u || hpn_write_refused()) {
        if (hitec_prog_changes(p) == 0u) {
            (void)hitec_prog_write(p);  /* nothing to write: says so */
        }
        hitec_prog_draft_back(p);
        servo_orig_keep_unpick();
        return;
    }
    hpn_page_open(W_RECORD, true, TR(KP_RESTORE_TITLE), TR(KP_HOLD_RESTORE),
                  TX_HOLD_HINT_RESTORE);
    if (servo_orig_keep_said(0u, line, sizeof(line))) {
        hpn_page_add(HITEC_PROG_INFO, line);
    }
    if (servo_orig_keep_said(1u, line, sizeof(line))) {
        hpn_page_add(HITEC_PROG_WARN, line);
    }
    hpn_page_values(hitec_prog_draft(p), 2);
    hpn_page_rules(rules);
    hpn_page_add(HITEC_PROG_INFO, TR(KP_WRITE_2));
    hpn_page_saves();
    (void)hpn_page_fit();
}

void hpn_page_apply(int kind, bool drop)
{
    hitec_prog_t *p = &hp.prog;

    /* The frame has shut the page, and not as a CANCEL: the edit CHECK
     * THIS CHANGE asked for is taken below, not dropped. */
    hpn_close_editors();
    switch (kind) {
    case W_LEAVE:
        /* The edits the page listed go unwritten: dropped while the
         * session takes the LEAVE, kept while it is busy and the LEAVE
         * says why it waits. */
        if (drop && hitec_prog_state(p) == HITEC_PROG_HELD) {
            hitec_prog_discard(p);
        }
        (void)hitec_prog_leave(p);
        break;
    case W_RELEASE:
        (void)hitec_prog_release(p);
        break;
    case W_SOFT:
        (void)hitec_prog_confirm(p);
        break;
    case W_REPAIR:
        (void)hpn_write_go((uint8_t)HITEC_PROG_WR_REPAIR);
        break;
    case W_LOAD:
        (void)hitec_prog_load_confirm(p);
        break;
    case W_LOAD_MORE:
        /* The next part of CHECK THIS FILE; the load waits for its hold. */
        hpn_page_load_at(hp.page_next);
        break;
    case W_FACTORY:
        (void)hpn_write_go((uint8_t)HITEC_PROG_WR_FACTORY);
        break;
    case W_BACKUP:
        (void)hpn_write_go((uint8_t)HITEC_PROG_WR_BACKUP);
        break;
    case W_RECORD:
        if (hpn_write_go((uint8_t)HITEC_PROG_WR_EDITS)) {
            servo_orig_keep_restoring();
        } else {
            hitec_prog_draft_back(p);
            servo_orig_keep_unpick();
        }
        break;
    case W_MOVE:
        (void)hitec_prog_move_start(p);
        break;
    case W_NODE:
        /* The CONNECT the page asked about, if the port still takes it. */
        if (hitec_prog_state(p) == HITEC_PROG_PWM) {
            if (hpn_node_why() != NULL) {
                ui_action_refused(hpn_node_why());
            } else {
                (void)hitec_prog_connect(p);
            }
        }
        break;
    default:
        (void)hpn_write_go((uint8_t)HITEC_PROG_WR_RESTORE);
        break;
    }
    hpn_moved();
}
