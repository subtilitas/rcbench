/**
 * @file
 * @brief Programming for YGE ESCs: the session's state, its stages, its page
 *        set and the card's flow.  See yge_panel.h.
 *
 * The tabs, the rows, the draft and the editors are yge_panel_edit.c, the
 * words yge_panel_text.c, the presses yge_panel_touch.c and the pages drawn
 * yge_panel_draw.c, with yge_panel_int.h between them.
 *
 * SPDX-License-Identifier: MIT
 */
#include "yge_panel.h"
#include "yge_panel_test.h"

#include <stdio.h>
#include <string.h>

#include "esc_wire_node.h"
#include "link_pages_prog.h"
#include "link_pages_yge.h"
#include "openyge_session.h"
#include "port_name.h"
#include "port_order.h"
#include "port_view.h"
#include "supply_refusal.h"
#include "yge_panel_int.h"

ygp_state_t ygp_s;

/* ------------------------------------------------------------------ stages */

/**
 * @brief Where the page and the model are.
 * @return The stage.
 */
static esc_stage_t page_stage(void)
{
    const yge_prog_t *m = &ygp_s.prog;
    const yge_link_readout_t *rd = &m->f.rd;
    const yge_link_image_t *im = &m->f.image;

    return ef_stage_of(&(ef_page_t){
        .known = rd->known, .ours = rd->ours, .busy = prog_slot_busy(&m->s),
        .have = (rd->flags & LINK_YP_F_HAVE_READ) != 0u,
        .here = im->gen != 0u && im->reads == rd->reads
                && im->read_crc == rd->read_crc,
        .state = rd->state, .not_back = (uint8_t)LINK_YGE_NOT_BACK, .flags = rd->flags,
    });
}

esc_stage_t ygp_stage(void)
{
    return page_stage();
}

esc_stage_t yge_panel_stage(void)
{
    return page_stage();
}

void ygp_words_clear(void)
{
    if (ygp_s.t.note[0] != '\0' || ygp_s.says_hidden != ygp_s.prog.s.says) {
        ++ygp_s.t.rev;
    }
    ygp_s.t.note[0] = '\0';
    ygp_s.says_hidden = ygp_s.prog.s.says;
}

/* -------------------------------------------------------------------- card */

/**
 * @brief Hands the operator's request to the card's task.
 * @param op A yge_card_op_t, the rest of @c card filled in.
 */
static void card_ask(uint8_t op)
{
    ygp_s.card.op = op;
    if (++ygp_s.card_id == 0u) {
        ygp_s.card_id = 1u;
    }
    ygp_s.card.id = ygp_s.card_id;
    ygp_s.card_want = true;
    ygp_s.card_look = true;
}

bool ygp_card_busy(void)
{
    return ygp_s.card_want || ygp_s.card_out;
}

bool yge_panel_card_look(void)
{
    const bool look = ygp_s.card_look;

    ygp_s.card_look = false;
    return look;
}

/**
 * @brief The model's backup to the card, when it asks and the card is free.
 */
static void backup_follow(void)
{
    size_t len = 0u;
    uint32_t id = 0u;

    if (ygp_card_busy()) {
        return;
    }
    if (!yge_prog_card_take(&ygp_s.prog, ygp_s.card.text, sizeof(ygp_s.card.text),
                            &len, ygp_s.card.tag, sizeof(ygp_s.card.tag), &id)) {
        return;
    }
    ygp_s.card.op = (uint8_t)YGE_CARD_SAVE;
    ygp_s.card.id = id;
    ygp_s.card.len = len;
    ygp_s.backup_id = id;
    ygp_s.card_want = true;
    ygp_s.card_look = true;
}

bool yge_panel_card_take(yge_card_req_t *out)
{
    if (!ygp_s.card_want || ygp_s.card_out || out == NULL) {
        return false;
    }
    *out = ygp_s.card;
    ygp_s.card_want = false;
    ygp_s.card_out = true;
    return true;
}

/**
 * @brief Whether a list or a load has to stay out: a hold page or an editor
 *        is open, or the session is no longer on its rows.
 * @return true when a list or a load has to stay out.
 */
static bool under_page(void)
{
    return ef_covered(&ygp_s.t) || ygp_stage() != ESC_STAGE_SESSION;
}

/**
 * @brief A LIST answered: the choice list, with the next page's entry.
 * @param d The answer.
 */
static void listed(const yge_card_done_t *d)
{
    if (d->result != (uint8_t)YGE_CARD_DONE_OK) {
        ef_note(&ygp_s.t, ygp_card_text(d->result), true);
        return;
    }
    if (under_page()) {
        ef_note(&ygp_s.t, TR(YG_CARD_LATE), true);
        return;
    }
    if (d->count == 0u) {
        ef_note(&ygp_s.t, TR(YG_FILES_NONE), false);
        return;
    }
    ygp_s.files_total = d->total;
    ygp_s.files_count = (uint8_t)(d->count < YGP_FILES_PAGE ? d->count
                                                            : YGP_FILES_PAGE);
    ef_editors_close(&ygp_s.t);
    ygp_s.t.ch_what = EF_CH_FILES;
    for (unsigned i = 0u; i < ygp_s.files_count; ++i) {
        memcpy(ygp_s.names[i], d->names[i], sizeof(ygp_s.names[i]));
        ef_choice_add(&ygp_s.t, ygp_s.names[i], (int)i);
    }
    if ((unsigned)ygp_s.files_first + ygp_s.files_count < ygp_s.files_total) {
        ef_choice_add(&ygp_s.t, TR(EW_FILES_NEXT), YGP_CHOICE_NEXT);
    }
}

/**
 * @brief A LOAD answered: its text against the read copy, and the draft it
 *        gives.
 * @param d The answer.
 */
static void loaded(const yge_card_done_t *d)
{
    yge_prog_t *m = &ygp_s.prog;

    if (d->result != (uint8_t)YGE_CARD_DONE_OK) {
        ef_note(&ygp_s.t, ygp_card_text(d->result), true);
        return;
    }
    if (under_page()) {
        ef_note(&ygp_s.t, TR(YG_CARD_LATE), true);
        return;
    }
    unsigned line = 0u;

    if (yge_prog_file_load(m, d->text, d->len, &line) == PROG_MSG_LOADED) {
        uint16_t n = 0u;
        uint16_t reads = 0u;
        uint16_t crc = 0u;
        const uint16_t *draft = yge_prog_file_draft(m, &n, &reads, &crc);

        if (draft != NULL && n <= YGE_LINK_VALUES_MAX) {
            memcpy(ygp_s.draft, draft, (size_t)n * sizeof(draft[0]));
            ygp_s.draft_reads = reads;
            ygp_s.draft_crc = crc;
        }
    }
}

void yge_panel_card_done(const yge_card_done_t *d)
{
    if (d == NULL) {
        return;
    }
    ygp_s.card_out = false;
    if (d->op == (uint8_t)YGE_CARD_SAVE) {
        if (d->id == ygp_s.backup_id && d->result == (uint8_t)YGE_CARD_DONE_OK) {
            char line[EF_LINE];

            /* Only a write that still waits goes on: an ABORT, a stop or the
             * card's 10s may have ended it. */
            snprintf(line, sizeof(line),
                     yge_prog_card_waits(&ygp_s.prog) ? TR(YG_BACKUP_SAVED)
                                                      : TR(EW_BACKUP_SAVED),
                     d->name);
            ef_note(&ygp_s.t, line, false);
        }
        ygp_s.backup_id = 0u;
        yge_prog_card_done(&ygp_s.prog, d->id, yge_card_prog_result(d->result));
    } else if (d->id == ygp_s.card_id) {
        if (d->op == (uint8_t)YGE_CARD_LIST) {
            listed(d);
        } else if (d->op == (uint8_t)YGE_CARD_LOAD) {
            loaded(d);
        }
    }
    ++ygp_s.t.rev;
}

void ygp_files_open(void)
{
    ygp_s.card.first = ygp_s.files_first;
    card_ask((uint8_t)YGE_CARD_LIST);
}

void ygp_file_chosen(int value)
{
    if (value == YGP_CHOICE_NEXT) {
        /* listed() offers it only with files past this page. */
        ygp_s.files_first = (uint16_t)(ygp_s.files_first + YGP_FILES_PAGE);
        ygp_files_open();
    } else if (value >= 0 && value < (int)ygp_s.files_count) {
        snprintf(ygp_s.card.name, sizeof(ygp_s.card.name), "%s",
                 ygp_s.names[value]);
        card_ask((uint8_t)YGE_CARD_LOAD);
    }
}

/* ---------------------------------------------------------------- the hold */

unsigned ygp_ports(void)
{
    const port_view_t *pv = port_view_get();

    return pv->count != PORT_VIEW_UNKNOWN && pv->count != 0u
                   && pv->count < YGE_PANEL_PORTS
               ? pv->count : YGE_PANEL_PORTS;
}

unsigned ygp_port(void)
{
    return ygp_s.port < LINK_PG_PORTS_MAX
               ? ygp_s.port : (unsigned)port_order_port(0u, ygp_ports()) - 1u;
}

void ygp_connect_values(yge_prog_connect_t *c)
{
    const bool hand = ygp_s.t.power == (uint8_t)LINK_YGE_BY_HAND;

    memset(c, 0, sizeof(*c));
    c->port = esc_wire_node_k(true) != 0u
                  ? (uint8_t)(YGE_PROG_PORT_NODE + esc_wire_node_k(true))
                  : (uint8_t)ygp_port();
    c->power.power = ygp_s.t.power;
    c->power.mv = hand ? 0u : ygp_s.t.mv;
    c->power.ma = hand ? 0u : ygp_s.t.ma;
    c->power.boot_ms = ygp_s.boot_ms;
}

/**
 * @brief WRITE n VALUES: the draft and the read copy it was made from.
 */
static void write_now(void)
{
    const yge_prog_t *m = &ygp_s.prog;

    (void)yge_prog_write(&ygp_s.prog, ygp_s.draft, m->f.image.entries,
                         ygp_s.draft_reads, ygp_s.draft_crc);
}

const char *ygp_hold_why(void)
{
    const esc_stage_t st = ygp_stage();
    yge_prog_connect_t c;

    if (ygp_s.t.page != EF_PAGE_NONE
        || (st != ESC_STAGE_CONNECT && st != ESC_STAGE_PIN_HELD)) {
        return NULL;
    }
    ygp_connect_values(&c);
    if (st == ESC_STAGE_CONNECT) {
        /* A servo node port: nothing is sent while a reason holds. */
        const char *why = esc_wire_node_refusal(
            true, c.power.power != (uint8_t)LINK_YGE_BY_HAND, c.power.mv);
        if (why != NULL) {
            return why;
        }
    }
    const prog_msg_t m = st == ESC_STAGE_CONNECT
                                 ? yge_prog_connect_why(&ygp_s.prog, &c)
                                 : yge_prog_again_why(&ygp_s.prog, &c);

    return m == PROG_MSG_NONE ? NULL : ygp_msg_text(m);
}

/**
 * @brief CONNECT, but nothing goes while ygp_hold_why() has a reason: the
 *        reason is the note.
 * @param m The model.
 * @param c The values.
 */
static void ygp_connect_node(yge_prog_t *m, const yge_prog_connect_t *c)
{
    const char *why = ygp_hold_why();

    if (why != NULL) {
        ef_note(&ygp_s.t, why, true);
        return;
    }
    (void)yge_prog_connect(m, c);
}

void ygp_hold_apply(void)
{
    yge_prog_t *m = &ygp_s.prog;
    const int page = ygp_s.t.page;
    yge_prog_connect_t c;

    ygp_s.t.page = EF_PAGE_NONE;
    ygp_s.t.note[0] = '\0';
    switch (page) {
    case EF_PAGE_LEAVE:
        (void)yge_prog_leave(m);
        break;
    case EF_PAGE_READ:
        (void)yge_prog_read(m);
        break;
    case EF_PAGE_RELEASE:
        (void)yge_prog_close(m);
        break;
    default:
        switch (ygp_stage()) {
        case ESC_STAGE_CONNECT:
            ygp_connect_values(&c);
            ygp_connect_node(m, &c);
            break;
        case ESC_STAGE_PIN_HELD:
            if (!ygp_s.t.no_again) {
                ygp_connect_values(&c);
                (void)yge_prog_enter_again(m, &c);
            }
            break;
        case ESC_STAGE_SESSION:
            if (yge_panel_hold_live()) {
                write_now();
            }
            break;
        default:
            break;
        }
        break;
    }
    ++ygp_s.t.rev;
}

/* ---------------------------------------------------------------- the feed */

/**
 * @brief A render is due when what the page shows changed: a count in a stage
 *        that shows one does so 10 times a second, and nothing at rest.
 */
static void show_changes(void)
{
    const yge_prog_t *m = &ygp_s.prog;
    const yge_link_readout_t *rd = &m->f.rd;
    const esc_stage_t st = ygp_stage();
    const uint32_t ticks = ef_stage_aborts(st) ? rd->t_ms / 100u : 0u;
    const port_view_t *pv = port_view_get();
    const uint32_t v[] = {
        (uint32_t)st, rd->known, rd->state, rd->flags, rd->line, rd->gpio,
        rd->port, rd->result, rd->ses, rd->ses_state, rd->seen, rd->writing,
        rd->ro_why, m->f.image.gen, m->s.says, m->backup_state, ticks,
        m->f.stopped, m->f.armed, ygp_s.t.mv, ygp_s.t.ma, ygp_s.t.no_again,
        ygp_s.t.held_stop, pv->count, pv->pin[ygp_port()],
        supply_refusal_no_beat(), ygp_hold_why() != NULL,
    };

    ef_shows(&ygp_s.t, v, sizeof(v) / sizeof(v[0]));
}

void yge_panel_gate(yge_prog_gate_t *g)
{
    ygp_s.gate = g;
    yge_prog_init(&ygp_s.prog);
    yge_prog_gate_set(&ygp_s.prog, g);
}

/** @brief The frame follows the page's stage, the link and the hold. */
static void stage_follow(void)
{
    yge_prog_t *m = &ygp_s.prog;
    const bool link_up = m->f.rd.phase != PAGE_REQ_DOWN
                         && m->f.rd.phase != PAGE_REQ_NO_PAGE;

    (void)ef_stage_follow(&ygp_s.t, page_stage(), link_up);
    ef_held_follow(&ygp_s.t, m->f.rd.known && !m->f.rd.held,
                   m->f.stopped
                       || (m->f.rd.flags & (LINK_YP_F_STOPPED | LINK_YP_F_FAULT)) != 0u,
                   m->s.msg == PROG_MSG_REFUSED
                       && m->s.detail == (uint16_t)LINK_YGE_REF_SUPPLY_OFF);
}

void yge_panel_feed(const yge_prog_feed_t *f)
{
    yge_prog_t *m = &ygp_s.prog;
    uint16_t lim_mv, lim_ma;

    esc_wire_node_limits(true, &lim_mv, &lim_ma);
    prog_slot_limits(&m->s, lim_mv, lim_ma);
    yge_prog_feed(m, f);
    /* What the model says newer than the note is what shows. */
    if (m->s.says != ygp_s.says_seen) {
        ygp_s.says_seen = m->s.says;
        ygp_s.t.note[0] = '\0';
    }
    ygp_draft_follow();
    ef_supply_follow(&ygp_s.t);
    ygp_tabs_follow();
    stage_follow();
    backup_follow();
    show_changes();
}

bool yge_panel_next_cmd(yge_prog_cmd_t *out)
{
    return yge_prog_next_cmd(&ygp_s.prog, out);
}

bool yge_panel_holds_port(void)
{
    return yge_prog_holds_port(&ygp_s.prog);
}

bool yge_panel_idle(void)
{
    return yge_prog_idle(&ygp_s.prog);
}

bool yge_panel_by_hand(void)
{
    const yge_link_readout_t *rd = &ygp_s.prog.f.rd;

    if (rd->known && rd->held && rd->ours) {
        return (rd->flags & LINK_YP_F_BY_HAND) != 0u
               || (rd->state == (uint8_t)LINK_YGE_OPEN
                   && ygp_s.t.power == (uint8_t)LINK_YGE_BY_HAND);
    }
    return ygp_s.t.power == (uint8_t)LINK_YGE_BY_HAND;
}

bool yge_panel_target_text(char *out, size_t size)
{
    const yge_link_readout_t *rd = &ygp_s.prog.f.rd;
    const port_view_t *pv = port_view_get();
    unsigned port = ygp_port();
    unsigned gpio = 0xFFu;
    bool warn = false;

    if (esc_wire_node_target_text(true, out, size, &warn)) {
        return warn;
    }
    if (rd->known && rd->held && rd->port < YGE_PANEL_PORTS) {
        port = rd->port;
        gpio = rd->gpio;
    } else if (pv->count != PORT_VIEW_UNKNOWN && port < pv->count
               && port < LINK_PG_PORTS_MAX) {
        gpio = pv->pin[port];
    }
    port_name_session((port_place_t){
                          .port = (uint8_t)(port + 1u),
                          .gpio = (gpio < 64u) ? (uint8_t)gpio
                                               : PORT_NAME_NO_PIN },
                      PORT_NAME_LONG, out, size);
    return gpio >= 64u;
}

/* ------------------------------------------------------------ the page set */

/**
 * @brief Start over: closed, nothing held, laid out in @p area.
 * @param area The area.
 */
static void ygp_ps_init(gfx_rect_t area)
{
    yge_prog_gate_t *const gate = ygp_s.gate;

    memset(&ygp_s, 0, sizeof(ygp_s));
    ygp_s.gate = gate;
    ef_init(&ygp_s.t, area, true);
    ygp_s.t.power = (uint8_t)LINK_YGE_SWITCHED;
    ygp_s.boot_ms = (uint16_t)OY_BOOT_MS;
    ygp_s.port = YGP_PORT_NONE;
    yge_prog_init(&ygp_s.prog);
    yge_prog_gate_set(&ygp_s.prog, ygp_s.gate);
}

/** @brief The host screen was entered. */
static void ygp_ps_entry(void)
{
    ++ygp_s.t.rev;
}

/** @brief The row was tapped. */
static void ygp_ps_open(void)
{
    ef_open(&ygp_s.t);
}

/**
 * @brief Whether the session shows.
 * @return true while open.
 */
static bool ygp_ps_is_open(void)
{
    return ygp_s.t.open;
}

/**
 * @brief Whether the session holds a pin.
 * @return true when the session holds a pin.
 */
static bool ygp_ps_holds(void)
{
    return yge_panel_holds_port();
}

/**
 * @brief The bench's arm.
 * @param armed Armed, or asked to arm.
 */
static void ygp_ps_armed(bool armed)
{
    ygp_s.armed = armed;
}

/**
 * @brief Whether a press of this finger is the session's.
 * @param id The finger.
 * @return true when a press of this finger is the session's.
 */
static bool ygp_ps_has_press(uint8_t id)
{
    return ygp_s.t.have && ygp_s.t.id == id;
}

uint32_t yge_panel_revision(void)
{
    return ygp_s.t.rev + ygp_s.t.kp.revision;
}

/**
 * @brief Changes while a hold fills, and when a button is pressed or let go.
 * @return The count.
 */
static uint32_t ygp_ps_hold_revision(void)
{
    return ygp_s.t.hold_rev;
}

/**
 * @brief Where hold_revision shows.
 * @return The button a press is on or last was.
 */
static gfx_rect_t ygp_ps_hold_rect(void)
{
    return ygp_s.t.touched;
}

/** @brief Touch events were lost: the press goes. */
static void ygp_ps_cancel(void)
{
    ef_cancel(&ygp_s.t);
}

/** @brief The host is left: presses and editors go, a held pin stays. */
static void ygp_ps_leave(void)
{
    ef_leave(&ygp_s.t, yge_panel_holds_port());
}

/**
 * @brief The GPIO the session's port drives.
 * @return It, or PROG_REG_NO_PIN.
 */
static uint8_t ygp_ps_pin(void)
{
    const yge_link_readout_t *rd = &ygp_s.prog.f.rd;

    /* A servo node port's GPIO is the node's, not one of this bench. */
    return rd->known && rd->held && rd->gpio != 0xFFu && esc_wire_node_k(true) == 0u
               ? rd->gpio
               : (uint8_t)PROG_REG_NO_PIN;
}

const prog_page_set_t yge_pages = {
    .init          = ygp_ps_init,
    .entry         = ygp_ps_entry,
    .open          = ygp_ps_open,
    .is_open       = ygp_ps_is_open,
    .back          = ygp_back,
    .holds_port    = ygp_ps_holds,
    .armed         = ygp_ps_armed,
    .tick          = ygp_tick,
    .has_press     = ygp_ps_has_press,
    .event         = ygp_event,
    .render        = ygp_render,
    .revision      = yge_panel_revision,
    .hold_revision = ygp_ps_hold_revision,
    .hold_rect     = ygp_ps_hold_rect,
    .leave         = ygp_ps_leave,
    .cancel        = ygp_ps_cancel,
    .pin           = ygp_ps_pin,
    .safe_at       = ygp_safe_at,
};

/* ---------------------------------------------------------- for the tests */

yge_prog_t *yge_panel_model(void)
{
    return &ygp_s.prog;
}

const char *yge_panel_message(void)
{
    if (ygp_s.t.note[0] != '\0') {
        return ygp_s.t.note;
    }
    return ygp_s.says_hidden != ygp_s.prog.s.says ? ygp_message_text() : "";
}

int yge_panel_changed(void)
{
    return ygp_changed_count();
}

int yge_panel_page(void)
{
    return ygp_s.t.page;
}

const char *yge_panel_page_line(int i)
{
    return i >= 0 && i < ygp_s.t.page_lines ? ygp_s.t.lines[i] : NULL;
}

ui_keypad_t *yge_panel_keypad(void)
{
    return &ygp_s.t.kp;
}

const char *yge_panel_choice_label(int i)
{
    return i >= 0 && i < ygp_s.t.ch_count ? ygp_s.t.ch_labels[i] : NULL;
}

const char *yge_panel_check_line(void)
{
    static char s_text[EF_LINE];

    ygp_check_line(s_text, sizeof(s_text));
    return s_text;
}
