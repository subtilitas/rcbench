/**
 * @file
 * @brief The ESC signal-wire session: its state, its stages, its page set and the
 *        card's flow.  See esc_wire_panel.h.
 *
 * The rows, the draft and the editors are esc_wire_edit.c, the words
 * esc_wire_text.c, the presses esc_wire_touch.c and the pages drawn
 * esc_wire_draw.c, with esc_wire_int.h between them.
 *
 * SPDX-License-Identifier: MIT
 */
#include "esc_wire_panel.h"
#include "esc_wire_panel_test.h"

#include <stdio.h>
#include <string.h>

#include "esc_wire_int.h"
#include "link_pages_esc.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "motor_screen.h"
#include "outputs.h"
#include "outputs_pages.h"
#include "esc_wire_node.h"
#include "port_view.h"
#include "settings.h"
#include "supply_refusal.h"
#include "ui_theme.h"

ewp_state_t ewp_s;

/* ------------------------------------------------------------------ stages */

/**
 * @brief Where the page and the model are, with no write waiting for the card in it.
 * @return The stage.
 */
static esc_stage_t page_stage(void)
{
    const esc_prog_t *m = &ewp_s.prog;
    const esc_link_readout_t *rd = &m->f.rd;
    const esc_link_image_t *im = &m->f.image;

    return ef_stage_of(&(ef_page_t){
        .known = rd->known, .ours = rd->ours, .busy = prog_slot_busy(&m->s),
        .have = (rd->flags & LINK_EW_F_HAVE_READ) != 0u,
        .here = im->gen != 0u && im->reads == rd->reads
                && im->read_crc == rd->read_crc,
        .state = rd->state, .not_back = (uint8_t)LINK_ESC_NOT_BACK, .flags = rd->flags,
    });
}

esc_stage_t ewp_stage(void)
{
    const esc_stage_t st = page_stage();

    /* From the hold to the write's outcome: ABORT and STOP, nothing else. */
    return st == ESC_STAGE_SESSION && ewp_s.w_step != EWP_W_NONE ? ESC_STAGE_RUNNING : st;
}

esc_stage_t esc_wire_panel_stage(void)
{
    return ewp_stage();
}

/* -------------------------------------------------------------------- card */

void ewp_card_ask(uint8_t op)
{
    ewp_s.card.op = op;
    ewp_s.card.id = ++ewp_s.card_id;
    ewp_s.card_want = true;
    ewp_s.card_look = true;
}

bool esc_wire_panel_card_look(void)
{
    const bool look = ewp_s.card_look;

    ewp_s.card_look = false;
    return look;
}

bool esc_wire_panel_card_take(esc_card_req_t *out)
{
    if (!ewp_s.card_want || ewp_s.card_out || out == NULL) {
        return false;
    }
    *out = ewp_s.card;
    ewp_s.card_want = false;
    ewp_s.card_out = true;
    return true;
}

/**
 * @brief The write itself, with its record on the card or the operator's word that
 *        none goes.
 */
static void write_now(void)
{
    (void)esc_prog_write(&ewp_s.prog, ewp_s.w_draft, ewp_s.prog.f.image.len);
    ewp_s.w_step = EWP_W_NONE;
    memset(ewp_s.w_draft, 0, sizeof(ewp_s.w_draft));
}

/**
 * @brief No write goes on: its step and snapshot go, and an answer still out finds
 *        another request's number and acts on nothing.
 */
static void write_give_up(void)
{
    ewp_s.w_step = EWP_W_NONE;
    memset(ewp_s.w_draft, 0, sizeof(ewp_s.w_draft));
    ewp_s.card_want = false;
    ++ewp_s.card_id;
}

void ewp_abort(void)
{
    if (ewp_s.w_step != EWP_W_NONE) {
        write_give_up();
        ef_note(&ewp_s.t, TR(EW_WRITE_GIVEN_UP), true);
        return;
    }
    esc_prog_abort(&ewp_s.prog);
}

void ewp_words_clear(void)
{
    if (ewp_s.prog.s.msg != PROG_MSG_NONE || ewp_s.t.note[0] != '\0') {
        ++ewp_s.t.rev;
    }
    esc_prog_word_clear(&ewp_s.prog);
    ewp_s.msg_seen = PROG_MSG_NONE;
    ewp_s.detail_seen = 0u;
    ewp_s.t.note[0] = '\0';
}

bool ewp_card_busy(void)
{
    return ewp_s.card_want || ewp_s.card_out;
}

const char *ewp_no_backup_text(void)
{
    switch (esc_prog_no_backup(&ewp_s.prog)) {
    case ESC_PROG_NO_BACKUP_ERASED:
        return TR(EW_ERASED_NO_BACKUP);
    case ESC_PROG_NO_BACKUP_MUSIC:
        return TR(EW_MUSIC_NO_BACKUP);
    case ESC_PROG_NO_BACKUP_FORMAT:
        return TR(EW_FORMAT_NO_BACKUP);
    default:
        return TR(EW_NOT_READ);
    }
}

void ewp_write_go(void)
{
    const esc_prog_t *m = &ewp_s.prog;

    ewp_s.card.len = esc_prog_record_text(m, ewp_s.w_draft, ewp_s.card.text,
                                          sizeof(ewp_s.card.text));
    if (ewp_s.card.len == 0u) {
        ewp_s.w_step = EWP_W_NONE;
        ef_note(&ewp_s.t, TR(EW_RECORD_FAILED), true);
        return;
    }
    ewp_s.w_step = EWP_W_RECORD;
    ewp_card_ask(ESC_CARD_RECORD);
}

/**
 * @brief The backup to the card, for a write or by hand.
 * @return false with no backup held.
 */
static bool backup_ask(void)
{
    ewp_s.card.len = esc_prog_backup_text(&ewp_s.prog, ewp_s.card.text,
                                          sizeof(ewp_s.card.text));
    if (ewp_s.card.len == 0u) {
        return false;
    }
    snprintf(ewp_s.card.tag, sizeof(ewp_s.card.tag), "%s",
             esc_card_fw_tag(ewp_s.prog.f.rd.fw));
    ewp_card_ask(ESC_CARD_SAVE);
    return true;
}

/**
 * @brief What a failed request says.
 * @param r An esc_card_result_t.
 * @return The text.
 */
static const char *card_words(uint8_t r)
{
    switch (r) {
    case ESC_CARD_DONE_NO_CARD:
        return TR(EW_CARD_NONE);
    case ESC_CARD_DONE_FULL:
        return TR(EW_CARD_FULL);
    case ESC_CARD_DONE_DENIED:
        return TR(EW_CARD_DENIED);
    case ESC_CARD_DONE_WRITE:
        return TR(EW_CARD_WRITE);
    case ESC_CARD_DONE_MISSING:
        return TR(EW_CARD_MISSING);
    case ESC_CARD_DONE_LARGE:
        return TR(EW_CARD_LARGE);
    case ESC_CARD_DONE_DELETE:
        return TR(EW_CARD_DELETE);
    case ESC_CARD_DONE_CHANGED:
        return TR(EW_CARD_CHANGED);
    default:
        return TR(EW_CARD_READ);
    }
}

/**
 * @brief The question a write asks when no backup or record reaches the card.
 * @param why What the card said.
 */
static void ask_no_backup(const char *why)
{
    ewp_s.w_step = EWP_W_NONE;
    ef_page_open(&ewp_s.t, EF_PAGE_NO_BACKUP);
    ef_page_add(&ewp_s.t, why);
    ef_page_add(&ewp_s.t, TR(EW_NO_BACKUP_1));
    ef_page_add(&ewp_s.t, TR(EW_NO_BACKUP_2));
}

/**
 * @brief A backup this session saved: no delete inside the session takes it.
 * @param name Its base name.
 */
static void own_add(const char *name)
{
    if (ewp_file_own(name)) {
        return;
    }
    if (ewp_s.own_count == EWP_OWN_MAX) {
        memmove(ewp_s.own[0], ewp_s.own[1], sizeof(ewp_s.own[0]) * (EWP_OWN_MAX - 1u));
        --ewp_s.own_count;
    }
    snprintf(ewp_s.own[ewp_s.own_count], sizeof(ewp_s.own[0]), "%s", name);
    ++ewp_s.own_count;
}

bool ewp_file_own(const char *name)
{
    for (unsigned i = 0u; i < ewp_s.own_count; ++i) {
        if (strcmp(ewp_s.own[i], name) == 0) {
            return true;
        }
    }
    return false;
}

/**
 * @brief A SAVE answered.
 * @param d The answer.
 */
static void saved(const esc_card_done_t *d)
{
    if (d->result == ESC_CARD_DONE_OK) {
        char line[EF_LINE];

        esc_prog_backup_settled(&ewp_s.prog);
        ewp_s.backup_unsaved = false;
        snprintf(line, sizeof(line), TR(EW_BACKUP_SAVED), d->name);
        ef_note(&ewp_s.t, line, false);
        if (ewp_s.w_step == EWP_W_BACKUP) {
            ewp_write_go();
        }
    } else if (ewp_s.w_step == EWP_W_BACKUP) {
        ask_no_backup(card_words(d->result));
    } else {
        ef_note(&ewp_s.t, card_words(d->result), true);
    }
}

/**
 * @brief A RECORD answered: a card that refuses it stops the write and says so, as
 *        no record means no way to see afterwards what it changed.
 * @param d The answer.
 */
static void recorded(const esc_card_done_t *d)
{
    if (ewp_s.w_step != EWP_W_RECORD) {
        return;
    }
    if (d->result == ESC_CARD_DONE_OK) {
        write_now();
    } else {
        ask_no_backup(card_words(d->result));
    }
}

/**
 * @brief Whether a list or a load has to stay out: a hold page or an editor is open,
 *        or the session is no longer on its rows.
 * @return true when a list or a load has to stay out.
 */
static bool under_page(void)
{
    return ef_covered(&ewp_s.t) || ewp_stage() != ESC_STAGE_SESSION;
}

/**
 * @brief A LIST answered: the choice list, one entry to save and the next page's.
 * @param d The answer.
 */
static void listed(const esc_card_done_t *d)
{
    if (d->result != ESC_CARD_DONE_OK) {
        ef_note(&ewp_s.t, card_words(d->result), true);
        return;
    }
    if (under_page()) {
        ef_note(&ewp_s.t, TR(EW_CARD_LATE), true);
        return;
    }
    if (d->count == 0u && ewp_s.files_first != 0u && d->total != 0u) {
        /* The page's files went, a delete's last: the first page. */
        ewp_s.files_first = 0u;
        ewp_files_open(ewp_s.files_for_restore);
        return;
    }
    ewp_s.files_total = d->total;
    ewp_s.files_mount = d->mount;
    ewp_s.files_count = (uint8_t)(d->count < EWP_FILES_PAGE ? d->count : EWP_FILES_PAGE);
    for (unsigned i = 0u; i < ewp_s.files_count; ++i) {
        memcpy(ewp_s.names[i], d->names[i], sizeof(ewp_s.names[i]));
    }
    ewp_files_show();
}

void ewp_files_show(void)
{
    ef_editors_close(&ewp_s.t);
    ewp_s.t.ch_what = EF_CH_FILES;
    if (!ewp_s.files_for_restore && !ewp_s.files_delete) {
        ef_choice_add(&ewp_s.t, TR(EW_FILE_SAVE), -1);
        if (ewp_s.files_count != 0u) {
            ef_choice_add(&ewp_s.t, TR(EW_FILE_DELETE), EWP_CHOICE_DELETE);
        }
    }
    for (unsigned i = 0u; i < ewp_s.files_count; ++i) {
        ef_choice_add(&ewp_s.t, ewp_s.names[i], (int)i);
    }
    if ((unsigned)ewp_s.files_first + ewp_s.files_count < ewp_s.files_total) {
        ef_choice_add(&ewp_s.t, TR(EW_FILES_NEXT), EWP_CHOICE_NEXT);
    }
}

/**
 * @brief A DELETE answered: the list read again, or why the file stays.
 * @param d The answer.
 */
static void deleted(const esc_card_done_t *d)
{
    char line[EF_LINE];

    if (d->result != ESC_CARD_DONE_OK) {
        snprintf(line, sizeof(line), TR(EW_DELETE_FAILED), d->name, card_words(d->result));
        ef_note(&ewp_s.t, line, true);
        return;
    }
    snprintf(line, sizeof(line), TR(EW_DELETED), d->name);
    ef_note(&ewp_s.t, line, false);
    if (!under_page()) {
        ewp_files_open(false);
    }
}

/**
 * @brief A LOAD answered: its text against the ESC, a draft from it, or the restore's
 *        hold.
 * @param d The answer.
 */
static void loaded(const esc_card_done_t *d)
{
    esc_prog_t *m = &ewp_s.prog;

    if (d->result != ESC_CARD_DONE_OK) {
        ef_note(&ewp_s.t, card_words(d->result), true);
        return;
    }
    if (under_page()) {
        ef_note(&ewp_s.t, TR(EW_CARD_LATE), true);
        return;
    }
    memcpy(ewp_s.file_text, d->text, d->len + 1u);
    ewp_s.file_len = d->len;
    if (ewp_s.files_for_restore) {
        char line[EF_LINE];

        ef_page_open(&ewp_s.t, EF_PAGE_RESTORE);
        snprintf(line, sizeof(line), TR(EW_RESTORE_1), ewp_s.file_name);
        ef_page_add(&ewp_s.t, line);
        ef_page_add(&ewp_s.t, TR(EW_RESTORE_2));
        ef_page_add(&ewp_s.t, TR(EW_RESTORE_3));
        return;
    }
    unsigned line = 0u;

    if (esc_prog_file_load(m, ewp_s.file_text, ewp_s.file_len, &line)
        == PROG_MSG_LOADED) {
        uint16_t len = 0u;
        const uint8_t *draft = esc_prog_file_draft(m, &len);

        if (draft != NULL) {
            memcpy(ewp_s.draft, draft, len);
        }
    }
}

void esc_wire_panel_card_done(const esc_card_done_t *d)
{
    if (d == NULL) {
        return;
    }
    ewp_s.card_out = false;
    /* A backup this session saved is its own, also when a later request took
     * the answer's place: ABORT, or a list asked meanwhile. */
    if (d->op == (uint8_t)ESC_CARD_SAVE && d->result == ESC_CARD_DONE_OK
        && d->id > ewp_s.own_from) {
        own_add(d->name);
    }
    if (d->id == ewp_s.card_id) {
        switch (d->op) {
        case ESC_CARD_SAVE:
            saved(d);
            break;
        case ESC_CARD_RECORD:
            recorded(d);
            break;
        case ESC_CARD_LIST:
            listed(d);
            break;
        case ESC_CARD_LOAD:
            loaded(d);
            break;
        case ESC_CARD_DELETE:
            deleted(d);
            break;
        default:
            break;
        }
    } else if (ewp_s.w_step != EWP_W_NONE && !ewp_s.card_want) {
        /* The request of this write has no answer to come: it does not wait on. */
        write_give_up();
        ef_note(&ewp_s.t, TR(EW_WRITE_GIVEN_UP), true);
    }
    ++ewp_s.t.rev;
}

void ewp_files_open(bool restore)
{
    ewp_s.files_for_restore = restore;
    ewp_s.files_delete = false;
    ewp_s.card.first = ewp_s.files_first;
    ewp_card_ask(ESC_CARD_LIST);
}

/**
 * @brief A file chosen to delete: its hold, or why this session keeps it.
 */
static void delete_ask(void)
{
    char line[EF_LINE];

    ewp_s.files_delete = false;
    if (ewp_file_own(ewp_s.file_name)) {
        snprintf(line, sizeof(line), TR(EW_DELETE_OWN), ewp_s.file_name);
        ef_note(&ewp_s.t, line, true);
        return;
    }
    ef_page_open(&ewp_s.t, EF_PAGE_DELETE);
    snprintf(line, sizeof(line), TR(EW_DELETE_1), ewp_s.file_name);
    ef_page_add(&ewp_s.t, line);
    ef_page_add(&ewp_s.t, TR(EW_DELETE_2));
}

void ewp_file_chosen(int value)
{
    if (value == EWP_CHOICE_NEXT) {
        const bool del = ewp_s.files_delete;

        /* ewp_files_show() offers it only with files past this page. */
        ewp_s.files_first = (uint16_t)(ewp_s.files_first + EWP_FILES_PAGE);
        ewp_files_open(ewp_s.files_for_restore);
        ewp_s.files_delete = del;
    } else if (value == EWP_CHOICE_DELETE) {
        ewp_s.files_delete = true;
        ewp_files_show();
    } else if (value < 0) {
        if (!backup_ask()) {
            ef_note(&ewp_s.t, ewp_no_backup_text(), true);
        }
    } else if (value < (int)ewp_s.files_count) {
        snprintf(ewp_s.file_name, sizeof(ewp_s.file_name), "%s", ewp_s.names[value]);
        if (ewp_s.files_delete) {
            delete_ask();
            return;
        }
        snprintf(ewp_s.card.name, sizeof(ewp_s.card.name), "%s", ewp_s.file_name);
        ewp_card_ask(ESC_CARD_LOAD);
    }
}

/* ---------------------------------------------------------------- the hold */

void ewp_connect_values(esc_prog_connect_t *c)
{
    const bool hand = ewp_s.t.power == (uint8_t)LINK_ESC_BY_HAND;

    memset(c, 0, sizeof(*c));
    if (esc_wire_node_k(false) != 0u) {
        c->target = (uint16_t)(ESC_PROG_TARGET_NODE | esc_wire_node_k(false));
    } else if (ewp_target() < ewp_s.target_count) {
        c->target = ewp_s.targets[ewp_target()].target;
    }
    c->power.power = ewp_s.t.power;
    c->power.mv = hand ? 0u : ewp_s.t.mv;
    c->power.ma = hand ? 0u : ewp_s.t.ma;
    c->power.hold_ms = ewp_s.hold_ms;
    c->power.off_ms = ewp_s.off_ms;
}

const char *ewp_hold_why(void)
{
    const esc_stage_t st = ewp_stage();
    esc_prog_connect_t c;

    if (ewp_s.t.page != EF_PAGE_NONE
        || (st != ESC_STAGE_CONNECT && st != ESC_STAGE_PIN_HELD)) {
        return NULL;
    }
    ewp_connect_values(&c);
    if (st == ESC_STAGE_CONNECT) {
        if (esc_wire_node_k(false) == 0u && ewp_target() >= ewp_s.target_count) {
            return TR(EW_NO_TARGET);
        }
        /* A servo node port: nothing is sent while a reason holds. */
        const char *why = esc_wire_node_refusal(
            false, c.power.power != (uint8_t)LINK_ESC_BY_HAND, c.power.mv);
        if (why != NULL) {
            return why;
        }
    }
    const prog_msg_t m = st == ESC_STAGE_CONNECT
                                 ? esc_prog_connect_why(&ewp_s.prog, &c)
                                 : esc_prog_again_why(&ewp_s.prog, &c);

    return m == PROG_MSG_NONE ? NULL : ewp_msg_text(m, 0u);
}

/**
 * @brief CONNECT: the target, the power and the values on the page.
 */
static void connect_now(void)
{
    const char *why = ewp_hold_why();
    esc_prog_connect_t c;

    if (why != NULL) {
        ef_note(&ewp_s.t, why, true);
        return;
    }
    ewp_connect_values(&c);
    ewp_s.t.note[0] = '\0';
    ewp_s.backup_unsaved = false;
    ewp_s.own_count = 0u;
    ewp_s.own_from = ewp_s.card_id;
    write_give_up();
    (void)esc_prog_connect(&ewp_s.prog, &c);
}

/**
 * @brief ENTER AGAIN: the values on the page, the pin it holds.
 */
static void enter_again_now(void)
{
    esc_prog_connect_t c;

    ewp_connect_values(&c);
    ewp_s.t.note[0] = '\0';
    ewp_s.backup_unsaved = false;
    write_give_up();
    (void)esc_prog_enter_again(&ewp_s.prog, &c);
}

void ewp_hold_apply(void)
{
    esc_prog_t *m = &ewp_s.prog;
    const int page = ewp_s.t.page;

    ewp_s.t.page = EF_PAGE_NONE;
    ewp_s.t.note[0] = '\0';
    switch (page) {
    case EF_PAGE_NONE:
        if (ewp_stage() == ESC_STAGE_PIN_HELD) {
            if (!ewp_s.t.no_again) {
                enter_again_now();
            }
        } else if (ewp_stage() == ESC_STAGE_CONNECT) {
            connect_now();
        }
        break;
    case EF_PAGE_WRITE:
        if (esc_prog_backup_state(m) == ESC_PROG_BACKUP_NONE) {
            ef_note(&ewp_s.t, ewp_no_backup_text(), true);
        } else if (esc_prog_backup_state(m) == ESC_PROG_BACKUP_OWED
                   || ewp_s.backup_unsaved) {
            /* Owed, or a write went without it: the card is asked again. */
            if (backup_ask()) {
                ewp_s.w_step = EWP_W_BACKUP;
            } else {
                ef_note(&ewp_s.t, ewp_no_backup_text(), true);
            }
        } else {
            ewp_write_go();
        }
        break;
    case EF_PAGE_NO_BACKUP:
        /* The hold stands for this write alone: it goes without the card,
         * and the next write asks the card again. */
        if (esc_prog_backup_state(m) == ESC_PROG_BACKUP_OWED) {
            ewp_s.backup_unsaved = true;
        }
        esc_prog_backup_settled(m);
        write_now();
        break;
    case EF_PAGE_READ:
        (void)esc_prog_read(m);
        break;
    case EF_PAGE_LEAVE:
        write_give_up();
        (void)esc_prog_leave(m);
        break;
    case EF_PAGE_RELEASE:
        (void)esc_prog_close(m);
        break;
    case EF_PAGE_RESTORE:
        (void)esc_prog_file_restore(m, ewp_s.file_text, ewp_s.file_len);
        break;
    case EF_PAGE_DELETE:
        snprintf(ewp_s.card.name, sizeof(ewp_s.card.name), "%s", ewp_s.file_name);
        ewp_s.card.mount = ewp_s.files_mount;
        ewp_card_ask(ESC_CARD_DELETE);
        break;
    default:
        break;
    }
    ++ewp_s.t.rev;
}

/* ---------------------------------------------------------------- the feed */

/**
 * @brief A render is due when what the page shows changed: a count in a stage
 *        that shows one does so 10 times a second, and nothing at rest.
 */
static void show_changes(void)
{
    const esc_prog_t *m = &ewp_s.prog;
    const esc_link_readout_t *rd = &m->f.rd;
    const esc_stage_t st = ewp_stage();
    const uint32_t ticks = ef_stage_aborts(st) ? rd->t_ms / 100u : 0u;
    const uint32_t v[] = {
        (uint32_t)st, rd->known, rd->state, rd->flags, rd->line, rd->gpio, rd->fw,
        rd->layout, rd->why, rd->result, rd->ses, rd->target, m->f.image.gen,
        (uint32_t)m->s.msg, m->s.detail, m->backup_state, ticks, m->f.stopped,
        m->f.armed, ewp_s.t.mv, ewp_s.t.ma, ewp_s.target_count, ewp_s.t.no_again,
        ewp_s.t.held_stop, supply_refusal_no_beat(), ewp_hold_why() != NULL,
    };

    ef_shows(&ewp_s.t, v, sizeof(v) / sizeof(v[0]));
}

void esc_wire_panel_gate(esc_prog_gate_t *g)
{
    ewp_s.gate = g;
    esc_prog_init(&ewp_s.prog);
    esc_prog_gate_set(&ewp_s.prog, g);
}

void esc_wire_panel_feed(const esc_prog_feed_t *f)
{
    esc_prog_t *m = &ewp_s.prog;

    uint16_t lim_mv, lim_ma;

    esc_wire_node_limits(false, &lim_mv, &lim_ma);
    prog_slot_limits(&m->s, lim_mv, lim_ma);
    esc_prog_feed(m, f);
    /* What the model says newer than the note is what shows. */
    if (m->s.msg != ewp_s.msg_seen || m->s.detail != ewp_s.detail_seen) {
        ewp_s.msg_seen = m->s.msg;
        ewp_s.detail_seen = m->s.detail;
        ewp_s.t.note[0] = '\0';
    }
    if (m->f.image.gen != ewp_s.draft_gen) {
        ewp_s.draft_gen = m->f.image.gen;
        memcpy(ewp_s.draft, m->f.image.page, sizeof(ewp_s.draft));
        ++ewp_s.t.rev;
    }
    if (esc_prog_backup_state(m) == ESC_PROG_BACKUP_NONE) {
        ewp_s.backup_unsaved = false;
    }
    ef_supply_follow(&ewp_s.t);
    ewp_tabs_follow();
    const esc_stage_t now = page_stage();
    const bool arrived = now != ewp_s.t.stage_seen;
    const bool link_up = m->f.rd.phase != PAGE_REQ_DOWN
                         && m->f.rd.phase != PAGE_REQ_NO_PAGE;

    if (ef_stage_follow(&ewp_s.t, now, link_up)) {
        if (ewp_s.w_step != EWP_W_NONE) {
            write_give_up();
        }
        /* On CONNECT with the pin free: nothing of the last session stands, but
         * what ended it. */
        if (arrived && now == ESC_STAGE_CONNECT && m->f.rd.known && !m->f.rd.held
            && !prog_slot_busy(&m->s)) {
            esc_prog_word_on_free(m);
            ewp_s.msg_seen = m->s.msg;
            ewp_s.detail_seen = m->s.detail;
            ewp_s.t.note[0] = '\0';
        }
    }
    ef_held_follow(&ewp_s.t, m->f.rd.known && !m->f.rd.held,
                   m->f.stopped
                       || (m->f.rd.flags & (LINK_EW_F_STOPPED | LINK_EW_F_FAULT)) != 0u,
                   m->s.msg == PROG_MSG_REFUSED
                       && m->s.detail == (uint16_t)LINK_ESC_REF_SUPPLY_OFF);
    show_changes();
}

bool esc_wire_panel_next_cmd(esc_prog_cmd_t *out)
{
    return esc_prog_next_cmd(&ewp_s.prog, out);
}

bool esc_wire_panel_holds_port(void)
{
    return esc_prog_holds_port(&ewp_s.prog);
}

bool esc_wire_panel_idle(void)
{
    return esc_prog_idle(&ewp_s.prog);
}

void esc_wire_panel_set_targets(const esc_wire_target_t *t, unsigned n, bool known)
{
    const unsigned count = n < ESC_WIRE_TARGETS ? n : ESC_WIRE_TARGETS;

    bool same = count == ewp_s.target_count && known == ewp_s.targets_known;

    /* By field: the struct's padding is not part of what the page shows. */
    for (unsigned i = 0u; same && t != NULL && i < count; ++i) {
        same = t[i].target == ewp_s.targets[i].target
               && t[i].gpio == ewp_s.targets[i].gpio;
    }
    if (!same) {
        if (t != NULL && count != 0u) {
            memcpy(ewp_s.targets, t, count * sizeof(*t));
        }
        ewp_s.target_count = (uint8_t)count;
        ewp_s.targets_known = known;
        /* The choice stays with its pin; one that left is none. */
        bool there = false;
        for (unsigned i = 0u; i < count; ++i) {
            there = there || ewp_s.targets[i].gpio == ewp_s.target_gpio;
        }
        if (!there) {
            ewp_s.target_gpio = EWP_GPIO_NONE;
        }
        ++ewp_s.t.rev;
    }
}

void esc_wire_panel_read_binding(const uint16_t *slots, const uint16_t *cfg,
                                 bool known)
{
    esc_wire_target_t t[ESC_WIRE_TARGETS];
    unsigned n = 0u;

    for (uint8_t sl = 0u; known && slots != NULL && cfg != NULL && sl < LINK_OUT_SLOTS
                          && n < ESC_WIRE_TARGETS; ++sl) {
        const uint16_t *r = &slots[(size_t)sl * LINK_OS_STRIDE];
        uint16_t only[LINK_OS_COUNT] = { 0 };

        if (r[LINK_OS_DRIVER] == (uint16_t)LINK_DRIVER_NONE || r[LINK_OS_PIN] >= 64u) {
            continue;
        }
        memcpy(only, r, (size_t)LINK_OS_STRIDE * sizeof(only[0]));
        if (outputs_role_channels(only, cfg, OUT_ROLE_THROTTLE) != 0u) {
            t[n].target = sl;
            t[n].gpio = (uint8_t)r[LINK_OS_PIN];
            ++n;
        }
    }
    const port_view_t *v = port_view_get();
    const uint8_t ports = motor_dshot_ports();

    for (uint8_t p = 0u; p < LINK_PG_PORTS_MAX && n < ESC_WIRE_TARGETS; ++p) {
        if ((ports & (1u << p)) != 0u) {
            t[n].target = (uint16_t)(LINK_EW_TARGET_PORT | p);
            t[n].gpio = v->pin[p];
            ++n;
        }
    }
    esc_wire_panel_set_targets(t, n, known);
}

/* ------------------------------------------------------------ the page set */

/**
 * @brief Start over: closed, nothing held, laid out in @p area.
 * @param area The area.
 */
static void esc_wire_ps_init(gfx_rect_t area)
{
    esc_prog_gate_t *const gate = ewp_s.gate;

    memset(&ewp_s, 0, sizeof(ewp_s));
    ewp_s.gate = gate;
    ef_init(&ewp_s.t, area, false);
    ewp_s.hold_ms = ESC_WIRE_HOLD_DEFAULT_MS;
    ewp_s.off_ms = ESC_WIRE_OFF_DEFAULT_MS;
    ewp_s.tab_set = -1;
    ewp_s.target_gpio = EWP_GPIO_NONE;
    esc_prog_init(&ewp_s.prog);
    esc_prog_gate_set(&ewp_s.prog, ewp_s.gate);
}

/** @brief The host screen was entered. */
static void esc_wire_ps_entry(void)
{
    ++ewp_s.t.rev;
}

/** @brief The row was tapped. */
static void esc_wire_ps_open(void)
{
    /* SWITCHED or BY HAND as the operator last chose it, over a restart. */
    ewp_s.t.power = settings_get_bool(SET_ESCW_BY_HAND) ? (uint8_t)LINK_ESC_BY_HAND
                                                      : (uint8_t)LINK_ESC_SWITCHED;
    ef_open(&ewp_s.t);
}

/**
 * @brief Whether the session shows.
 * @return true while open or while a pin is held: a session is not left behind.
 */
static bool esc_wire_ps_is_open(void)
{
    return ewp_s.t.open;
}

/** @brief Home tag or BACK: see ewp_back(). */
static void esc_wire_ps_back(void)
{
    ewp_back();
}

/**
 * @brief Whether the session holds a pin.
 * @return true when the session holds a pin.
 */
static bool esc_wire_ps_holds(void)
{
    return esc_wire_panel_holds_port();
}

/**
 * @brief The bench's arm.
 * @param armed Armed, or asked to arm.
 */
static void esc_wire_ps_armed(bool armed)
{
    ewp_s.armed = armed;
}

/**
 * @brief A hold's time.
 * @param dt_s Seconds since the last.
 */
static void esc_wire_ps_tick(float dt_s)
{
    ewp_tick(dt_s);
}

/**
 * @brief Whether a press of this finger is the session's.
 * @param id The finger.
 * @return true when a press of this finger is the session's.
 */
static bool esc_wire_ps_has_press(uint8_t id)
{
    return ewp_s.t.have && ewp_s.t.id == id;
}

/**
 * @brief Changes when a render would show something else.
 * @return The count.
 */
static uint32_t esc_wire_ps_revision(void)
{
    return ewp_s.t.rev + ewp_s.t.kp.revision;
}

/**
 * @brief Changes while a hold fills, and when a button is pressed or let go.
 * @return The count.
 */
static uint32_t esc_wire_ps_hold_revision(void)
{
    return ewp_s.t.hold_rev;
}

/**
 * @brief Where hold_revision shows.
 * @return The hold's button, or the button a press is on or last was.
 */
static gfx_rect_t esc_wire_ps_hold_rect(void)
{
    return ewp_s.t.touched;
}

/** @brief Touch events were lost: the press goes. */
static void esc_wire_ps_cancel(void)
{
    ef_cancel(&ewp_s.t);
}

/** @brief The host is left: presses and editors go, a held pin stays. */
static void esc_wire_ps_leave(void)
{
    ef_leave(&ewp_s.t, esc_wire_panel_holds_port());
}

/**
 * @brief The GPIO the session's port drives.
 * @return It, or PROG_REG_NO_PIN.
 */
static uint8_t esc_wire_ps_pin(void)
{
    const esc_link_readout_t *rd = &ewp_s.prog.f.rd;

    /* A servo node port's GPIO is the node's, not one of this bench. */
    return rd->known && rd->held && rd->gpio != 0xFFu && esc_wire_node_k(false) == 0u
               ? rd->gpio
               : (uint8_t)PROG_REG_NO_PIN;
}

const prog_page_set_t esc_wire_pages = {
    .init          = esc_wire_ps_init,
    .entry         = esc_wire_ps_entry,
    .open          = esc_wire_ps_open,
    .is_open       = esc_wire_ps_is_open,
    .back          = esc_wire_ps_back,
    .holds_port    = esc_wire_ps_holds,
    .armed         = esc_wire_ps_armed,
    .tick          = esc_wire_ps_tick,
    .has_press     = esc_wire_ps_has_press,
    .event         = ewp_event,
    .render        = ewp_render,
    .revision      = esc_wire_ps_revision,
    .hold_revision = esc_wire_ps_hold_revision,
    .hold_rect     = esc_wire_ps_hold_rect,
    .leave         = esc_wire_ps_leave,
    .cancel        = esc_wire_ps_cancel,
    .pin           = esc_wire_ps_pin,
    .safe_at       = ewp_safe_at,
};

/* ---------------------------------------------------------- for the tests */

esc_prog_t *esc_wire_panel_model(void)
{
    return &ewp_s.prog;
}

const char *esc_wire_panel_message(void)
{
    return ewp_s.t.note[0] != '\0' ? ewp_s.t.note : ewp_message_text();
}
