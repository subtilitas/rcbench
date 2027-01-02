/**
 * @file
 * @brief The programmer overlay's texts: a line for every message in English and
 * German, every state drawn in both, and the rows a wrapped text takes.
 *
 * Cases:
 * - every_message_refusal_result_and_rule_has_a_line_in_english
 * - every_message_refusal_result_and_rule_has_a_line_in_german
 * - every_state_is_drawn_in_both_languages
 * - a_message_goes_when_what_it_says_no_longer_holds
 * - every_wrapped_text_takes_two_rows_at_most
 * - no_german_text_writes_a_number_with_a_comma
 * - every_text_the_overlay_copies_fits_a_line_whole
 * - the_german_refusal_of_a_latched_failsafe_is_a_whole_line
 *
 * SPDX-License-Identifier: MIT
 */

#include "kst_panel_screen_rig.h"
#include "link_pages_kst.h"
#include "link_pages_status.h"
#include "../../shared/ui/frame/ui_text_test.h"

/* ---------------------------------------------------------------- the texts */

static bool lines_ok(unsigned id, unsigned arg, uint8_t reg)
{
    const kst_prog_msg_t m = { .id = (uint8_t)id, .level = KST_PROG_WARN,
                               .reg = reg, .arg = (uint16_t)arg, .seq = 1 };
    char t[KST_PANEL_MSG_LINES][KST_PANEL_LINE];
    const int n = kst_panel_message_lines(&m, t);
    bool ok = n >= 1 && n <= KST_PANEL_MSG_LINES;

    for (int i = 0; i < n; ++i) {
        /* A line wraps onto two rows of the card's 58 cells at most. */
        ok = ok && t[i][0] != '\0' && kst_panel_text_rows(t[i]) <= 2;
        ok = ok && strchr(t[i], '%') == NULL;
        /* Not cut: a line snprintf() cut fills its buffer to the brim. */
        ok = ok && strlen(t[i]) + 1u < KST_PANEL_LINE;
    }
    return ok;
}

/* Every id of @p from .. @p from + n - 1 has a text of its own kind. */
static bool family_ok(unsigned from, unsigned n)
{
    bool ok = true;

    for (unsigned i = 0; i < n; ++i) {
        char t[KST_PANEL_MSG_LINES][KST_PANEL_LINE];
        char unknown[KST_PANEL_LINE];
        const kst_prog_msg_t m = { .id = (uint8_t)(from + i), .reg = 0xFFu };

        snprintf(unknown, sizeof(unknown), TR(KP_M_UNKNOWN), from + i);
        ok = ok && lines_ok(from + i, 3, 0xFFu) && lines_ok(from + i, 3, 0x1Fu);
        (void)kst_panel_message_lines(&m, t);
        ok = ok && strcmp(t[0], unknown) != 0;
    }
    return ok;
}

static void texts_in(ui_lang_t lang)
{
    char t[KST_PANEL_MSG_LINES][KST_PANEL_LINE];
    kst_prog_msg_t m = { .id = KST_PROG_MSG_NONE };

    ui_text_set_language(lang);
    CHECK_EQ(kst_panel_message_lines(&m, t), 0);
    /* The fixed messages, the answers of start, the outcome kinds, the
     * port's refusals and the session's results. */
    CHECK(family_ok(1u, (unsigned)KST_PROG_MSG_NEED_DISARM));
    CHECK(family_ok(KST_PROG_MSG_START, (unsigned)KST_LINK_START_NO_OP + 1u));
    CHECK(family_ok(KST_PROG_MSG_OUT, (unsigned)KST_LINK_OUT_DROPPED + 1u));
    CHECK(family_ok(KST_PROG_MSG_REF, (unsigned)LINK_KST_REF_PORT + 1u));
    CHECK(family_ok(KST_PROG_MSG_REF + LINK_KST_REF_UNSAFE,
                    (unsigned)LINK_KST_REF_SUPPLY_LOW + 1u
                        - (unsigned)LINK_KST_REF_UNSAFE));
    m.id = (uint16_t)(KST_PROG_MSG_REF + LINK_KST_REF_SUPPLY_LOW);
    CHECK_EQ(kst_panel_message_lines(&m, t), 1);
    CHECK_STR_EQ(t[0], TR(KP_R_SUPPLY_LOW));
    /* A leave the port refuses for a servo in doubt names the way out. */
    m.id = (uint16_t)(KST_PROG_MSG_REF + LINK_KST_REF_LOCKED);
    m.reg = 0xFFu;
    CHECK_EQ(kst_panel_message_lines(&m, t), 2);
    CHECK_STR_EQ(t[0], TR(KP_R_LOCKED));
    CHECK_STR_EQ(t[1], TR(KP_M_LEAVE_SUPPLY_2));
    m.id = (uint16_t)(KST_PROG_MSG_REF + LINK_KST_REF_LEAVE_MS);
    CHECK_EQ(kst_panel_message_lines(&m, t), 1);
    CHECK_STR_EQ(t[0], TR(KP_R_LEAVE_MS));
    m.id = (uint16_t)(KST_PROG_MSG_START + KST_LINK_START_NO_OP);
    CHECK_EQ(kst_panel_message_lines(&m, t), 1);
    CHECK_STR_EQ(t[0], TR(KP_ST_NO_OP));
    /* 3 and 4 are refusals no port gives: they are a line all the same. */
    for (unsigned gap = 3u; gap < (unsigned)LINK_KST_REF_UNSAFE; ++gap) {
        m.id = (uint8_t)(KST_PROG_MSG_REF + gap);
        CHECK_EQ(kst_panel_message_lines(&m, t), 1);
        CHECK(t[0][0] != '\0');
    }
    /* The supply's result and the planner's two. */
    CHECK(family_ok(KST_PROG_MSG_SES + LINK_KST_RESULT_SUPPLY, 3u));
    m.id = (uint16_t)(KST_PROG_MSG_SES + LINK_KST_RESULT_NO_PATH);
    m.reg = 0xFFu;
    CHECK_EQ(kst_panel_message_lines(&m, t), 1);
    CHECK_STR_EQ(t[0], TR(KP_R_PLAN_NO_PATH));
    m.id = (uint16_t)(KST_PROG_MSG_SES + LINK_KST_RESULT_TOO_COMPLEX);
    CHECK_EQ(kst_panel_message_lines(&m, t), 2);
    CHECK_STR_EQ(t[0], TR(KP_S_TOO_COMPLEX));
    CHECK_STR_EQ(t[1], TR(KP_S_TOO_COMPLEX_2));
    CHECK(family_ok(KST_PROG_MSG_SES, (unsigned)KST_SES_ERR_ABORTED + 1u));
    /* A hard limit's message is the rule's line. */
    for (unsigned rule = 0; rule < (unsigned)KST_RULE_COUNT; ++rule) {
        m.id = KST_PROG_MSG_EDIT_HARD;
        m.arg = (uint16_t)rule;
        CHECK(kst_panel_rule_text(rule)[0] != '\0');
        CHECK(kst_panel_text_rows(kst_panel_rule_text(rule)) <= 2);
        CHECK_EQ(kst_panel_message_lines(&m, t), 1);
        CHECK_STR_EQ(t[0], kst_panel_rule_text(rule));
        m.id = KST_PROG_MSG_RESTORE_REFUSED;
        CHECK_EQ(kst_panel_message_lines(&m, t), 2);
        CHECK_STR_EQ(t[1], kst_panel_rule_text(rule));
    }
    CHECK_STR_EQ(kst_panel_rule_text((unsigned)KST_RULE_COUNT),
                 TR(KP_M_OUTSIDE));
    /* A session the port ended says what to do next. */
    m.id = KST_PROG_MSG_SESSION_ENDED;
    CHECK_EQ(kst_panel_message_lines(&m, t), 2);
    CHECK_STR_EQ(t[0], TR(KP_M_SESSION_ENDED));
    CHECK_STR_EQ(t[1], TR(KP_M_SESSION_ENDED_2));
    /* An IOmcu that started again: the servo is in its mode still. */
    m.id = KST_PROG_MSG_OUT + KST_LINK_OUT_RESTARTED;
    CHECK_EQ(kst_panel_message_lines(&m, t), 2);
    CHECK_STR_EQ(t[0], TR(KP_O_RESTARTED));
    CHECK_STR_EQ(t[1], TR(KP_O_RESTARTED_2));
    /* A code of the wire this panel has no text for, with its number. */
    m.id = KST_PROG_MSG_UNKNOWN;
    m.arg = 255;
    CHECK_EQ(kst_panel_message_lines(&m, t), 1);
    CHECK(strstr(t[0], "255") != NULL);
    CHECK(strchr(t[0], '%') == NULL);
    /* An id nobody gave a text is still a line. */
    m.id = 0x3Fu;
    m.arg = 0;
    CHECK_EQ(kst_panel_message_lines(&m, t), 1);
    CHECK(strstr(t[0], "63") != NULL);
    m.id = KST_PROG_MSG_END + 5u;
    CHECK_EQ(kst_panel_message_lines(&m, t), 1);
    /* A servo nobody should use is said with the result. */
    m.id = KST_PROG_MSG_SES + KST_SES_ERR_TORN;
    m.reg = 0x03u;
    m.arg = 2;
    CHECK_EQ(kst_panel_message_lines(&m, t), 3);
    CHECK_STR_EQ(t[1], TR(KP_M_DO_NOT_USE));
    CHECK(strstr(t[2], "03") != NULL);
    m.id = KST_PROG_MSG_SES + KST_SES_ERR_LOCKED;
    m.reg = 0xFFu;
    CHECK_EQ(kst_panel_message_lines(&m, t), 2);
    CHECK_STR_EQ(t[1], TR(KP_S_LOCKED_2));
    /* Locked values that differ from a backup are counted. */
    m.id = KST_PROG_MSG_NO_RESTORE;
    m.arg = 2;
    CHECK_EQ(kst_panel_message_lines(&m, t), 2);
    CHECK(strstr(t[1], "2") != NULL);
    m.arg = 0;
    CHECK_EQ(kst_panel_message_lines(&m, t), 1);
}

TEST_CASE(every_message_refusal_result_and_rule_has_a_line_in_english)
{
    fresh();
    texts_in(UI_LANG_EN);
}

TEST_CASE(every_message_refusal_result_and_rule_has_a_line_in_german)
{
    fresh();
    texts_in(UI_LANG_DE);
    /* And it is German. */
    CHECK(strcmp(ui_tr_in(UI_LANG_DE, TX_KP_M_READ),
                 ui_tr_in(UI_LANG_EN, TX_KP_M_READ)) != 0);
    CHECK(strcmp(ui_tr_in(UI_LANG_DE, TX_KP_HORN_FREE),
                 ui_tr_in(UI_LANG_EN, TX_KP_HORN_FREE)) != 0);
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(every_state_is_drawn_in_both_languages)
{
    for (int lang = UI_LANG_EN; lang <= UI_LANG_DE; ++lang) {
        fresh();
        ui_text_set_language((ui_lang_t)lang);
        g_rig.card = true;
        cut_write();
        come_back();
        for (int page = PG_SERVO; page <= PG_LOCKED; ++page) {
            tap(kst_panel_tab_rect(page));
        }
        tap(kst_panel_tab_rect(PG_SERVO));
        tap(val(PG_SERVO, 1, 0));
        settle();
        tap(val(PG_SERVO, 1, 0));
        settle();
        CHECK_EQ(msg(), KST_PROG_MSG_SES + KST_SES_ERR_LOCKED);
        rig_stop(true);
        rig_frames(5);
        show();
        rig_stop(false);
        rig_frames(5);
        tap(val(PG_SERVO, 3, 0));
        show();
        tap(kst_panel_choice_cancel_rect());
    }
    ui_text_set_language(UI_LANG_EN);
}

/* What the last message says goes when it no longer holds: with an edit
 * after a write, with DISCARD EDITS. */
TEST_CASE(a_message_goes_when_what_it_says_no_longer_holds)
{
    fresh();
    connected();
    /* "written and verified" does not stand beside a new edit. */
    edit(KST_F_BOOST, (uint16_t)(servo(KST_F_BOOST) - 1u));
    hold_write();
    settle();
    CHECK_STR_EQ(said(), TR(KP_M_WRITTEN_ONE));
    tap(kst_panel_tab_rect(PG_TUNE));
    tap(val(PG_TUNE, 2, 1));
    if (kst_panel_editor() == 3) {
        hold(2.1f);
    }
    CHECK_EQ(kst_prog_changes(M), 1);
    CHECK_STR_EQ(said(), "");
    /* DISCARD EDITS leaves no line of the edits behind. */
    tap(kst_panel_tab_rect(PG_SERVO));
    tap(val(PG_SERVO, 2, 1));
    tap(kst_panel_choice_rect(choice(TR(KP_DISCARD))));
    CHECK_EQ(kst_prog_changes(M), 0);
    CHECK_STR_EQ(said(), "");
}

/* A note, a message's line or a warning page's line is wrapped onto two
 * rows of the card: ui_text.def gives it 116 cells, the two rows' 58, and
 * every language's text takes no more than the two rows at a space. */
TEST_CASE(every_wrapped_text_takes_two_rows_at_most)
{
    fresh();
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        for (unsigned id = 0; id < (unsigned)TX_COUNT; ++id) {
            const char *t = ui_tr_in((ui_lang_t)lang, (ui_text_id_t)id);

            if (strncmp(ui_text_name((ui_text_id_t)id), "KP_", 3) != 0
                || ui_text_cells((ui_text_id_t)id) != 116) {
                continue;
            }
            if (kst_panel_text_rows(t) > 2) {
                T_FAIL("%s in language %d takes %d rows: \"%s\"",
                       ui_text_name((ui_text_id_t)id), lang,
                       kst_panel_text_rows(t), t);
            }
        }
    }
}

/* One decimal convention in the German texts: the point the values on the
 * screens have. */
TEST_CASE(no_german_text_writes_a_number_with_a_comma)
{
    ui_text_set_language(UI_LANG_DE);
    for (unsigned id = 0; id < (unsigned)TX_COUNT; ++id) {
        const char *t = ui_tr((ui_text_id_t)id);

        for (size_t i = 1; t[i] != '\0' && t[i + 1] != '\0'; ++i) {
            /* A digit or a number's place on each side of the comma. */
            const bool before = (t[i - 1] >= '0' && t[i - 1] <= '9')
                             || (i >= 2 && t[i - 2] == '%'
                                 && (t[i - 1] == 'u' || t[i - 1] == 'd'));
            const bool after = (t[i + 1] >= '0' && t[i + 1] <= '9')
                            || t[i + 1] == '%';

            if (t[i] == ',' && before && after) {
                T_FAIL("text %u: %s", id, t);
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

/* ---------------------------------------------------- the lines' bytes */

/*
 * The texts the overlay copies into a line, a title or a label that are not
 * KP_ or PC_ texts.  test/tools/test_kst_panel_bytes.py holds this list to
 * every TR() and TX_ name of shared/ui/prog_servo/kst_panel*.c, so a text the overlay
 * takes up later is either here, a KP_ or PC_ text, or a failing test.
 */
static const ui_text_id_t k_routed[] = {
    TX_HP_STOP_LATCHED,      /* CONNECT grey while STOP is latched */
    TX_OUT_PORT_NOT_READ,    /* the ports not read, the state line */
    TX_CANCEL,          TX_SET_STAY,
    TX_HOLD_HINT_APPLY, TX_HOLD_HINT_CONNECT,
    TX_HOLD_HINT_CONTINUE,
    TX_HOLD_HINT_LEAVE, TX_HOLD_HINT_LEAVE_DROP, TX_HOLD_HINT_LOAD,
    TX_HOLD_HINT_RESTORE, TX_HOLD_HINT_WRITE, TX_HP_PORT_NONE,
    TX_HP_SUPPLY_5V_FIXED, TX_HP_SUPPLY_AS_IS, TX_OFF,  TX_ON,
    TX_SPROG_EDIT_NOTE, TX_SV_HOLD_TO_APPLY,  TX_SV_HV_1,  TX_SV_HV_2,
    TX_SV_HV_3,         TX_SV_HV_4,           TX_SV_HV_5,
    TX_PNP_ASK_SET,     TX_PNP_ASK_STAY,      TX_PNP_ASK_TITLE,
    TX_PNP_ASK_UNSET,    TX_PNP_HOLD_CONNECT, TX_PNP_RAIL_V,
    TX_PROG_ST_ERROR,    TX_PROG_ST_OFF,      TX_PROG_ST_MOVED,
    TX_SOR_LIST,
};

/* Whether the overlay copies text @p id into one of its buffers. */
static bool routed(ui_text_id_t id)
{
    const char *name = ui_text_name(id);

    if (strncmp(name, "KP_", 3) == 0 || strncmp(name, "PC_", 3) == 0) {
        return true;
    }
    for (size_t i = 0; i < sizeof(k_routed) / sizeof(k_routed[0]); ++i) {
        if (k_routed[i] == id) {
            return true;
        }
    }
    return false;
}

/*
 * Every buffer the overlay copies a text into is KST_PANEL_LINE bytes: two
 * rows of 58 cells, 2 bytes a cell, and the terminator.  Every text it
 * copies, in every language, has a declared width of no more than those
 * cells, takes no more and has fewer bytes than the buffer, so none is cut.
 */
TEST_CASE(every_text_the_overlay_copies_fits_a_line_whole)
{
    int seen = 0;

    CHECK_EQ(KST_PANEL_LINE, 2 * KST_PANEL_LINE_CELLS + 1);
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        for (unsigned id = 0; id < (unsigned)TX_COUNT; ++id) {
            const ui_text_id_t t = (ui_text_id_t)id;
            const char *s = ui_tr_in((ui_lang_t)lang, t);

            if (!routed(t)) {
                continue;
            }
            ++seen;
            if (ui_text_cells(t) > KST_PANEL_LINE_CELLS
                || gfx_text_cells(s) > KST_PANEL_LINE_CELLS) {
                T_FAIL("%s in language %d: %d cells, declared %d, a line %d",
                       ui_text_name(t), lang, gfx_text_cells(s),
                       ui_text_cells(t), KST_PANEL_LINE_CELLS);
            }
            if (strlen(s) + 1u > (size_t)KST_PANEL_LINE) {
                T_FAIL("%s in language %d: %zu bytes, a line %d",
                       ui_text_name(t), lang, strlen(s), KST_PANEL_LINE);
            }
        }
    }
    /* Both languages' KP_ and PC_ texts and the list above. */
    CHECK(seen > 2 * 300);
    /* The line's cells are the widest KP_ text's: two rows of 58. */
    int widest = 0;
    for (unsigned id = 0; id < (unsigned)TX_COUNT; ++id) {
        if (strncmp(ui_text_name((ui_text_id_t)id), "KP_", 3) == 0
            && ui_text_cells((ui_text_id_t)id) > widest) {
            widest = ui_text_cells((ui_text_id_t)id);
        }
    }
    CHECK_EQ(widest, KST_PANEL_LINE_CELLS);
    CHECK_EQ(KST_PANEL_LINE_CELLS, 2 * 58);
}

/*
 * The 0.23.9 walk's cut: the German refusal of a latched failsafe is 103
 * bytes, and the SERVO tab shows it whole.
 */
TEST_CASE(the_german_refusal_of_a_latched_failsafe_is_a_whole_line)
{
    char t[KST_PANEL_MSG_LINES][KST_PANEL_LINE];
    const kst_prog_msg_t m = {
        .id = (uint8_t)(KST_PROG_MSG_REF + LINK_KST_REF_UNSAFE),
        .level = KST_PROG_WARN, .reg = 0xFFu, .seq = 1 };

    fresh();
    ui_text_set_language(UI_LANG_DE);
    CHECK(kst_panel_message_lines(&m, t) >= 1);
    CHECK_STR_EQ(t[0], TR(KP_R_UNSAFE));
    /* With FAULT 10 in the band, which no CLEAR lifts: the wire. */
    ui_bench_status_t b = *ui_router_status();
    b.faults = (uint16_t)(LINK_FAULT_HEARTBEAT | LINK_FAULT_LINK_SILENT);
    ui_router_set_status(&b);
    CHECK(kst_panel_message_lines(&m, t) >= 1);
    CHECK_STR_EQ(t[0], TR(KP_R_NO_BEAT));
    /* HWSTOP in the band: the same word. */
    settings_set(SET_HW_STOP, 1.0f);
    CHECK_EQ(kst_panel_message_lines(&m, t), 1);
    CHECK_STR_EQ(t[0], TR(KP_R_HWSTOP));
    settings_set(SET_HW_STOP, 0.0f);
    b.faults = (uint16_t)LINK_FAULT_LINK_SILENT;
    ui_router_set_status(&b);
    CHECK(kst_panel_message_lines(&m, t) >= 1);
    CHECK_STR_EQ(t[0], TR(KP_R_UNSAFE));
    b.faults = 0u;
    ui_router_set_status(&b);
    ui_text_set_language(UI_LANG_EN);
}

int main(void)
{
    RUN(every_message_refusal_result_and_rule_has_a_line_in_english);
    RUN(every_message_refusal_result_and_rule_has_a_line_in_german);
    RUN(every_state_is_drawn_in_both_languages);
    RUN(a_message_goes_when_what_it_says_no_longer_holds);
    RUN(every_wrapped_text_takes_two_rows_at_most);
    RUN(no_german_text_writes_a_number_with_a_comma);
    RUN(every_text_the_overlay_copies_fits_a_line_whole);
    RUN(the_german_refusal_of_a_latched_failsafe_is_a_whole_line);
    return test_summary("kst_panel_texts");
}
