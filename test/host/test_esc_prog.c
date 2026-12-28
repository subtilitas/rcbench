/**
 * @file
 * @brief The ESC programmer's model on the panel's half of the pages: the
 *         flows, the gates, the messages, the session's backup, a load and a
 *         restore; and the word ARM and the runs read (esc_wire_panel.c).
 *
 * SPDX-License-Identifier: MIT
 */
#include "esc_wire_panel.h"
#include "esc_link_rig.h"
#include "esc_prog.h"
#include "ew_session.h"
#include "ew_file.h"
#include "ew_id.h"
#include "shot_gate.h"
#include "link_pages_esc.h"
#include "../../shared/ui/prog_esc/esc_wire_panel_test.h"

static esc_prog_t g_m;
static esc_prog_gate_t g_gate;
static esc_prog_feed_t g_f;
static uint32_t g_answer_id;
static uint8_t g_answer;
static uint32_t g_outcomes;
static page_req_outcome_t g_out;
static bool g_stopped;
static bool g_moved;           /* the OPEN's port is another one by now */
static uint32_t g_errors;     /* the panel's errors, counted */
static uint32_t g_offs;       /* supplies asked off, counted */
static bool g_armed;
static char g_text[EW_FILE_MAX];

static void carry_out(const esc_prog_cmd_t *c)
{
    page_req_start_t a;

    if (!prog_gate_claim(&g_gate, c->h.id)) {
        return;
    }
    if (prog_cmd_late(&c->h, g_errors, g_offs)) {
        g_answer = (uint8_t)PAGE_REQ_START_ERROR;
        g_answer_id = c->h.id;
        return;
    }
    a = g_moved && c->h.kind == (uint8_t)PROG_CMD_OPEN ? PAGE_REQ_START_MOVED
                                                       : esc_prog_cmd_send(c, &g_l);
    if (c->h.kind == (uint8_t)PROG_CMD_ABORT) {
        return;
    }
    g_answer = (uint8_t)a;
    g_answer_id = c->h.id;
}

/* @p ms of the bench: the link's task and the frame every 5ms. */
static void model_run(uint32_t ms)
{
    static esc_prog_cmd_t c;

    for (uint32_t i = 0u; i < ms; i += 5u) {
        if (esc_prog_next_cmd(&g_m, &c)) {
            carry_out(&c);
        }
        link_run(5u);
        page_req_outcome_t o;

        if (page_req_outcome(&g_l.req, &o)) {
            g_out = o;
            ++g_outcomes;
        }
        g_f.now_ms = esc.now / 1000u;
        esc_link_readout(&g_l, &g_f.rd);
        g_f.image = *esc_link_image(&g_l);
        g_f.answer_id = g_answer_id;
        g_f.answer = g_answer;
        g_f.outcomes = g_outcomes;
        g_f.outcome = g_out;
        g_f.stopped = g_stopped;
        g_f.errors = g_errors;
        g_f.offs = g_offs;
        g_f.armed = g_armed;
        esc_prog_feed(&g_m, &g_f);
    }
}

static void model_up(void)
{
    link_up();
    esc_prog_init(&g_m);
    esc_prog_gate_init(&g_gate);
    esc_prog_gate_set(&g_m, &g_gate);
    memset(&g_f, 0, sizeof(g_f));
    g_answer_id = 0u;
    g_answer = 0u;
    g_outcomes = 0u;
    g_stopped = false;
    g_errors = 0u;
    g_offs = 0u;
    g_armed = false;
    model_run(10u);
}

static const esc_prog_connect_t k_conn = {
    2u, { LINK_ESC_SWITCHED, 7400u, 1000u, 3000u, 1000u }
};

static void connected(void)
{
    CHECK_EQ(esc_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
    model_run(30000u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_READ_DONE);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_READY);
    CHECK(g_f.image.gen != 0u);
}

TEST_CASE(connect_is_open_enter_read)
{
    up_am_rig();
    model_up();
    CHECK(!esc_prog_holds_port(&g_m));
    CHECK_EQ(esc_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
    /* From the ask on, ARM and the runs wait. */
    CHECK(esc_prog_holds_port(&g_m));
    CHECK_EQ(esc_prog_connect(&g_m, &k_conn), PROG_MSG_BUSY);
    model_run(30000u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_READ_DONE);
    CHECK_EQ(g.on_mv, 7400u);
    CHECK_EQ(g.on_ma, 1000u);
    CHECK_EQ(reg(LINK_EW_OP), LINK_ESC_OP_READ);
    CHECK(memcmp(g_f.image.page, esc.am, EW_MAP_LEN_AM) == 0);
    CHECK(esc_prog_holds_port(&g_m));
}

TEST_CASE(what_a_connect_refuses_with_nothing_sent)
{
    esc_prog_connect_t c = k_conn;

    up_am_rig();
    model_up();
    g_armed = true;
    model_run(5u);
    CHECK_EQ(esc_prog_connect(&g_m, &c), PROG_MSG_ARMED);
    g_armed = false;
    g_stopped = true;
    model_run(5u);
    CHECK_EQ(esc_prog_connect(&g_m, &c), PROG_MSG_STOPPED);
    g_stopped = false;
    model_run(5u);
    /* No voltage or limit of its own: a value out of range does not go. */
    c.power.mv = 0u;
    CHECK_EQ(esc_prog_connect(&g_m, &c), PROG_MSG_RANGE);
    c.power.mv = LINK_ESC_SUPPLY_MIN_MV - 1u;
    CHECK_EQ(esc_prog_connect(&g_m, &c), PROG_MSG_RANGE);
    c.power.mv = 20001u;
    CHECK_EQ(esc_prog_connect(&g_m, &c), PROG_MSG_RANGE);
    c.power.mv = 7400u;
    c.power.ma = 49u;
    CHECK_EQ(esc_prog_connect(&g_m, &c), PROG_MSG_RANGE);
    c.power.ma = 3001u;
    CHECK_EQ(esc_prog_connect(&g_m, &c), PROG_MSG_RANGE);
    /* BY HAND switches none. */
    c.power.power = LINK_ESC_BY_HAND;
    c.power.mv = 0u;
    c.power.ma = 0u;
    CHECK_EQ(reg(LINK_EW_SEQ), 0u);
    /* A pin another writer holds. */
    open_target(2u);
    model_run(600u);
    CHECK_EQ(esc_prog_connect(&g_m, &c), PROG_MSG_HELD);
    CHECK(esc_prog_holds_port(&g_m));
    /* The link. */
    esc_link_lost(&g_l);
    model_run(5u);
    CHECK_EQ(esc_prog_connect(&g_m, &c), PROG_MSG_NO_LINK);
    esc_link_came_up(&g_l, LINK_MINOR_ESC_WIRE - 1u);
    model_run(5u);
    CHECK_EQ(esc_prog_connect(&g_m, &c), PROG_MSG_NO_PAGE);
    /* NULLs. */
    esc_prog_init(NULL);
    esc_prog_gate_set(NULL, NULL);
    esc_prog_feed(NULL, &g_f);
    esc_prog_feed(&g_m, NULL);
    CHECK_EQ(esc_prog_connect(NULL, &c), PROG_MSG_RANGE);
    CHECK_EQ(esc_prog_connect(&g_m, NULL), PROG_MSG_RANGE);
    CHECK_EQ(esc_prog_hand_done(NULL), PROG_MSG_BUSY);
    CHECK_EQ(esc_prog_read(NULL), PROG_MSG_BUSY);
    CHECK_EQ(esc_prog_write(NULL, g_f.image.page, 1u), PROG_MSG_BUSY);
    CHECK_EQ(esc_prog_leave(NULL), PROG_MSG_BUSY);
    CHECK_EQ(esc_prog_clear(NULL), PROG_MSG_BUSY);
    CHECK_EQ(esc_prog_close(NULL), PROG_MSG_BUSY);
    esc_prog_abort(NULL);
    CHECK_EQ(prog_slot_message(NULL, NULL), PROG_MSG_NONE);
    CHECK(!esc_prog_holds_port(NULL));
    CHECK(!esc_prog_port_taken(NULL));
    CHECK(!esc_prog_next_cmd(NULL, NULL));
}

TEST_CASE(a_failure_on_the_way_says_what_failed)
{
    uint16_t detail = 0xFFFFu;

    up_am_rig();
    model_up();
    /* The output's pin: none there. */
    esc_prog_connect_t c = k_conn;

    c.target = 3u;
    CHECK_EQ(esc_prog_connect(&g_m, &c), PROG_MSG_NONE);
    model_run(100u);
    CHECK_EQ(prog_slot_message(&g_m.s, &detail), PROG_MSG_REFUSED);
    CHECK_EQ(detail, LINK_ESC_REF_NO_PIN);
    CHECK(!esc_prog_holds_port(&g_m));
    /* No line. */
    g.take_ok = false;
    CHECK_EQ(esc_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
    model_run(200u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_NO_LINE);
    g.take_ok = true;
    /* The supply refuses ON. */
    g.refuse_on = true;
    CHECK_EQ(esc_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
    model_run(30000u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_SUPPLY);
    CHECK_EQ(page_req_faults(&g_l.req), 1u);
    g.refuse_on = false;
    /* CLEAR moves no result, and comes back well. */
    CHECK_EQ(esc_prog_clear(&g_m), PROG_MSG_NONE);
    model_run(50u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_CLEARED);
    CHECK(!flag(LINK_EW_F_FAULT));
    /* The session: no answer. */
    sim_script(&esc, F_DEAD, 0, 1, 0u);
    esc_prog_connect_t again = k_conn;

    CHECK_EQ(esc_prog_close(&g_m), PROG_MSG_NONE);
    model_run(50u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_LEFT);
    CHECK_EQ(esc_prog_connect(&g_m, &again), PROG_MSG_NONE);
    model_run(30000u);
    CHECK_EQ(prog_slot_message(&g_m.s, &detail), PROG_MSG_SESSION);
    CHECK(detail != 0u);
}

TEST_CASE(by_hand_stops_for_the_operator)
{
    esc_prog_connect_t c = k_conn;

    up_am_rig();
    model_up();
    c.power.power = LINK_ESC_BY_HAND;
    c.power.mv = 0u;
    c.power.ma = 0u;
    c.power.hold_ms = 500u;
    CHECK_EQ(esc_prog_hand_done(&g_m), PROG_MSG_NOT_READY);
    CHECK_EQ(esc_prog_connect(&g_m, &c), PROG_MSG_NONE);
    model_run(500u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_HAND_WAIT);
    CHECK_EQ(g.ons, 0);
    CHECK_EQ(esc_prog_hand_done(&g_m), PROG_MSG_NONE);
    model_run(20000u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_READ_DONE);
    /* No DONE in time. */
    CHECK_EQ(esc_prog_leave(&g_m), PROG_MSG_NONE);
    model_run(2000u);
    CHECK_EQ(esc_prog_connect(&g_m, &c), PROG_MSG_NONE);
    model_run(61000u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_TIMEOUT);
}

TEST_CASE(a_write_needs_a_read_a_change_and_the_backup)
{
    static uint8_t draft[ESC_LINK_PAGE_MAX];

    up_am_rig();
    model_up();
    CHECK_EQ(esc_prog_read(&g_m), PROG_MSG_NOT_READY);
    CHECK_EQ(esc_prog_write(&g_m, draft, 1u), PROG_MSG_NOT_READY);
    connected();
    memcpy(draft, g_f.image.page, g_f.image.len);
    CHECK_EQ(esc_prog_write(&g_m, draft, g_f.image.len), PROG_MSG_NO_CHANGE);
    draft[0x18] = 48u;
    /* The backup: captured by the read, and it goes first. */
    CHECK_EQ(esc_prog_backup_state(&g_m), ESC_PROG_BACKUP_OWED);
    CHECK_EQ(esc_prog_write(&g_m, draft, g_f.image.len),
             PROG_MSG_BACKUP_FIRST);
    CHECK_EQ(esc.programs, 0);
    const size_t n = esc_prog_backup_text(&g_m, g_text, sizeof(g_text));

    CHECK(n != 0u);
    CHECK(strncmp(g_text, "ESC settings backup, format 1", 29u) == 0);
    esc_prog_backup_settled(&g_m);
    CHECK_EQ(esc_prog_backup_state(&g_m), ESC_PROG_BACKUP_SETTLED);
    CHECK_EQ(esc_prog_write(&g_m, draft, (uint16_t)(g_f.image.len - 1u)), PROG_MSG_STALE);
    g_armed = true;
    model_run(5u);
    CHECK_EQ(esc_prog_write(&g_m, draft, g_f.image.len), PROG_MSG_ARMED);
    g_armed = false;
    model_run(5u);
    CHECK_EQ(esc_prog_write(&g_m, draft, g_f.image.len), PROG_MSG_NONE);
    CHECK_EQ(esc_prog_write(&g_m, draft, g_f.image.len), PROG_MSG_BUSY);
    model_run(20000u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_WRITE_DONE);
    CHECK_EQ(esc.am[0x18], 48u);
    /* The backup stays the first read's, and stays settled in the session. */
    CHECK_EQ(esc_prog_backup_state(&g_m), ESC_PROG_BACKUP_SETTLED);
    CHECK(g_m.file.page[0x18] != 48u);
    /* A read again. */
    CHECK_EQ(esc_prog_read(&g_m), PROG_MSG_NONE);
    model_run(20000u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_READ_DONE);
    /* Leave: to the application, the pin back, and no backup is left. */
    CHECK_EQ(esc_prog_leave(&g_m), PROG_MSG_NONE);
    model_run(2000u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_LEFT);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_FREE);
    CHECK_EQ(esc_prog_backup_state(&g_m), ESC_PROG_BACKUP_NONE);
    CHECK_EQ(esc_prog_backup_text(&g_m, g_text, sizeof(g_text)), 0u);
    CHECK(!esc_prog_holds_port(&g_m));
}

TEST_CASE(a_page_that_is_not_written_says_so)
{
    /* An AM32 of a revision that is not written. */
    sim_init_am(&esc, 5u, 2u);
    rig_up();
    model_up();
    CHECK_EQ(esc_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
    model_run(30000u);
    if (esc_port_state(&g_p) == LINK_ESC_READY) {
        static uint8_t draft[ESC_LINK_PAGE_MAX];

        memcpy(draft, g_f.image.page, g_f.image.len);
        draft[0x18] ^= 1u;
        CHECK_EQ(esc_prog_write(&g_m, draft, g_f.image.len),
                 PROG_MSG_READ_ONLY);
    }
    CHECK_EQ(esc.programs, 0);
}

TEST_CASE(a_file_loads_into_a_draft_or_says_why_not)
{
    uint16_t detail = 0u;
    uint16_t len = 0u;
    unsigned line = 0u;

    up_am_rig();
    model_up();
    CHECK(esc_prog_file_draft(&g_m, &len) == NULL);
    connected();
    size_t n = esc_prog_backup_text(&g_m, g_text, sizeof(g_text));

    CHECK(n != 0u);
    /* Its own file changes nothing, and is a draft. */
    CHECK_EQ(esc_prog_file_load(&g_m, g_text, n, &line), PROG_MSG_LOADED);
    CHECK_EQ(prog_slot_message(&g_m.s, &detail), PROG_MSG_LOADED);
    CHECK_EQ(detail, 0u);
    const uint8_t *d = esc_prog_file_draft(&g_m, &len);

    CHECK(d != NULL);
    CHECK_EQ(len, EW_MAP_LEN_AM);
    CHECK(memcmp(d, esc.am, len) == 0);
    /* Cut: refused, and no draft. */
    CHECK_EQ(esc_prog_file_load(&g_m, g_text, n / 2u, &line),
             PROG_MSG_FILE_REFUSED);
    CHECK_EQ(prog_slot_message(&g_m.s, &detail), PROG_MSG_FILE_REFUSED);
    CHECK_EQ(detail, EW_FILE_ERR_TRUNCATED);
    CHECK(esc_prog_file_draft(&g_m, &len) == NULL);
    /* Another layout: refused by the load. */
    static ew_file_t other;

    other = g_m.file;
    other.layout = 3u;
    other.page[1] = 3u;
    n = ew_file_format(&other, g_text, sizeof(g_text));
    CHECK(n != 0u);
    CHECK_EQ(esc_prog_file_load(&g_m, g_text, n, NULL),
             PROG_MSG_LOAD_REFUSED);
    CHECK_EQ(prog_slot_message(&g_m.s, &detail), PROG_MSG_LOAD_REFUSED);
    CHECK_EQ(detail, EW_LOAD_LAYOUT);
    /* NULLs. */
    CHECK_EQ(esc_prog_file_load(NULL, g_text, 1u, NULL), PROG_MSG_FILE_REFUSED);
    CHECK_EQ(esc_prog_file_load(&g_m, NULL, 1u, NULL), PROG_MSG_FILE_REFUSED);
    CHECK_EQ(esc_prog_file_restore(NULL, g_text, 1u), PROG_MSG_FILE_REFUSED);
    CHECK_EQ(esc_prog_file_restore(&g_m, NULL, 1u), PROG_MSG_FILE_REFUSED);
    CHECK(esc_prog_file_draft(NULL, &len) == NULL);
    CHECK_EQ(esc_prog_backup_state(NULL), ESC_PROG_BACKUP_NONE);
    CHECK_EQ(esc_prog_backup_text(NULL, g_text, 1u), 0u);
    esc_prog_backup_follow(NULL);
    esc_prog_backup_settled(NULL);
}

TEST_CASE(an_erased_am32_takes_only_a_restore)
{
    uint16_t detail = 0u;
    static uint8_t draft[ESC_LINK_PAGE_MAX];
    static uint8_t good[EW_MAP_LEN_AM];

    up_am_rig();
    model_up();
    connected();
    memcpy(good, esc.am, sizeof(good));
    size_t n = esc_prog_backup_text(&g_m, g_text, sizeof(g_text));

    CHECK(n != 0u);
    /* Not erased: a restore is refused. */
    CHECK_EQ(esc_prog_file_restore(&g_m, g_text, n),
             PROG_MSG_RESTORE_REFUSED);
    CHECK_EQ(prog_slot_message(&g_m.s, &detail), PROG_MSG_RESTORE_REFUSED);
    CHECK_EQ(detail, EW_RESTORE_NOT_ERASED);
    /* Erased, next session. */
    CHECK_EQ(esc_prog_leave(&g_m), PROG_MSG_NONE);
    model_run(2000u);
    memset(esc.am, 0xFF, sizeof(good));
    connected();
    CHECK(flag(LINK_EW_F_ERASED));
    memset(draft, 0x11, sizeof(draft));
    CHECK_EQ(esc_prog_write(&g_m, draft, EW_MAP_LEN_AM), PROG_MSG_ERASED);
    /* The cut file is refused, the whole one goes. */
    CHECK_EQ(esc_prog_file_restore(&g_m, g_text, n / 2u),
             PROG_MSG_FILE_REFUSED);
    CHECK_EQ(esc_prog_file_restore(&g_m, g_text, n), PROG_MSG_NONE);
    CHECK_EQ(esc_prog_file_restore(&g_m, g_text, n), PROG_MSG_BUSY);
    model_run(20000u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_RESTORE_DONE);
    CHECK_EQ(esc.am[0], 0x01u);
}

TEST_CASE(a_stop_or_lost_link_ends_a_flow)
{
    up_am_rig();
    model_up();
    CHECK_EQ(esc_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
    model_run(300u);
    /* The stop key: the link's own, as the control task has it. */
    page_req_stop(&g_l.req);
    model_run(20000u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_CUT);
    CHECK(flag(LINK_EW_F_STOPPED));
    /* The way back: CLEAR, or a close. */
    CHECK_EQ(esc_prog_close(&g_m), PROG_MSG_NONE);
    model_run(50u);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_FREE);
    /* The link goes in a flow. */
    CHECK_EQ(esc_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
    model_run(300u);
    esc_link_lost(&g_l);
    model_run(10u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_NO_ANSWER);
    /* ABORT goes past whatever waits. */
    esc_link_came_up(&g_l, LINK_MINOR_ESC_WIRE);
    model_run(20u);
    esc_prog_abort(&g_m);
    model_run(20u);
    CHECK_EQ(reg(LINK_EW_OP), LINK_ESC_OP_ABORT);
}

TEST_CASE(a_command_the_task_never_took_is_given_up)
{
    static esc_prog_cmd_t c;

    up_am_rig();
    model_up();
    CHECK_EQ(esc_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
    CHECK(esc_prog_next_cmd(&g_m, &c));
    CHECK(!esc_prog_next_cmd(&g_m, &c));
    /* It lies in the queue past its time: taken back, and not carried out. */
    g_f.now_ms += PROG_CMD_WAIT_MS;
    esc_prog_feed(&g_m, &g_f);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_NO_ANSWER);
    CHECK(!prog_gate_claim(&g_gate, c.h.id));
    CHECK(!prog_gate_claim(&g_gate, 0u));
    /* The link's answer to one it could not take. */
    CHECK_EQ(esc_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
    CHECK(esc_prog_next_cmd(&g_m, &c));
    g_answer_id = c.h.id;
    g_answer = PAGE_REQ_START_BUSY;
    g_f.answer_id = c.h.id;
    g_f.answer = PAGE_REQ_START_BUSY;
    esc_prog_feed(&g_m, &g_f);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_BUSY);
    CHECK(!esc_prog_holds_port(&g_m));
}

TEST_CASE(the_word_of_arm_and_the_runs)
{
    static esc_prog_feed_t f;
    static esc_prog_gate_t g2;
    static esc_prog_cmd_t c;

    esc_prog_gate_init(&g2);
    esc_wire_panel_gate(&g2);
    CHECK(!esc_wire_panel_holds_port());
    CHECK(!esc_wire_panel_next_cmd(&c));
    memset(&f, 0, sizeof(f));
    f.rd.known = true;
    f.rd.held = true;
    esc_wire_panel_feed(&f);
    CHECK(esc_wire_panel_holds_port());
    f.rd.held = false;
    esc_wire_panel_feed(&f);
    CHECK(!esc_wire_panel_holds_port());
}

/* The most serious way a write could rest on the wrong ESC: the backup taken at OPEN
 * of a second session, from what the registers and the copy still say. */
TEST_CASE(no_backup_is_taken_before_this_sessions_read)
{
    static esc_prog_feed_t f;
    static esc_prog_t m;

    esc_prog_init(&m);
    memset(&f, 0, sizeof(f));
    f.rd.phase = PAGE_REQ_READY;
    f.rd.known = true;
    f.rd.held = true;
    f.rd.fw = EW_FW_AM;
    f.rd.layout = 4u;
    f.rd.cpu = EW_CPU_ARM;
    f.rd.len = EW_MAP_LEN_AM;
    f.rd.reads = 2u;
    f.rd.read_crc = 0x1234u;
    f.image.gen = 1u;
    f.image.reads = 2u;
    f.image.read_crc = 0x1234u;
    f.image.len = EW_MAP_LEN_AM;
    f.image.page[0] = 0x01u;
    f.image.page[1] = 4u;
    f.rd.state = LINK_ESC_OPEN;
    f.rd.flags = LINK_EW_F_HAVE_READ;
    esc_prog_feed(&m, &f);
    CHECK_EQ(esc_prog_backup_state(&m), ESC_PROG_BACKUP_NONE);
    f.rd.state = LINK_ESC_READY;
    f.rd.flags = 0u;
    esc_prog_feed(&m, &f);
    CHECK_EQ(esc_prog_backup_state(&m), ESC_PROG_BACKUP_NONE);
}

/* LEAVE and ENTER again on the held pin (the bench console): a settled backup is of
 * the ESC before it, and no write rests on it. */
TEST_CASE(a_new_session_on_a_held_pin_settles_its_own_backup)
{
    static esc_prog_feed_t f;
    static esc_prog_t m;
    static uint8_t d[EW_MAP_LEN_AM];

    esc_prog_init(&m);
    memset(&f, 0, sizeof(f));
    f.rd.phase = PAGE_REQ_READY;
    f.rd.known = true;
    f.rd.held = true;
    f.rd.fw = EW_FW_AM;
    f.rd.layout = 4u;
    f.rd.cpu = EW_CPU_ARM;
    f.rd.len = EW_MAP_LEN_AM;
    f.rd.pin_code = 0x26u;
    f.rd.flash_code = 0x1Fu;
    f.rd.protocol = 3u;
    f.rd.state = LINK_ESC_READY;
    f.rd.flags = LINK_EW_F_HAVE_READ | LINK_EW_F_WRITABLE;
    f.rd.reads = 1u;
    f.rd.read_crc = 0x1111u;
    f.image.gen = 1u;
    f.image.reads = 1u;
    f.image.read_crc = 0x1111u;
    f.image.len = EW_MAP_LEN_AM;
    f.image.page[0] = 0x01u;
    f.image.page[1] = 4u;
    f.image.page[2] = 12u;
    esc_prog_feed(&m, &f);
    CHECK_EQ(esc_prog_backup_state(&m), ESC_PROG_BACKUP_OWED);
    esc_prog_backup_settled(&m);
    CHECK_EQ(esc_prog_backup_state(&m), ESC_PROG_BACKUP_SETTLED);
    /* A READ or WRITE running keeps it: HAVE_READ stands through them. */
    f.rd.state = LINK_ESC_RUN;
    esc_prog_feed(&m, &f);
    CHECK_EQ(esc_prog_backup_state(&m), ESC_PROG_BACKUP_SETTLED);
    /* ENTER's hold clears HAVE_READ, the pin held. */
    f.rd.state = LINK_ESC_RUN;
    f.rd.flags = 0u;
    f.image.gen = 0u;
    esc_prog_feed(&m, &f);
    CHECK_EQ(esc_prog_backup_state(&m), ESC_PROG_BACKUP_NONE);
    /* Another ESC read: its backup is owed before a write. */
    f.rd.state = LINK_ESC_READY;
    f.rd.flags = LINK_EW_F_HAVE_READ | LINK_EW_F_WRITABLE;
    f.rd.read_crc = 0x2222u;
    f.image.gen = 1u;
    f.image.read_crc = 0x2222u;
    f.image.page[2] = 13u;
    esc_prog_feed(&m, &f);
    CHECK_EQ(esc_prog_backup_state(&m), ESC_PROG_BACKUP_OWED);
    CHECK_EQ(m.file.page[2], 13u);
    memcpy(d, f.image.page, sizeof(d));
    d[0x20] ^= 1u;
    CHECK_EQ(esc_prog_write(&m, d, EW_MAP_LEN_AM), PROG_MSG_BACKUP_FIRST);
}

/* A second CONNECT holds the first session's backup for nothing: the session's own
 * read gives it, on an ESC of other bytes. */
TEST_CASE(a_second_session_has_its_own_backup)
{
    up_am_rig();
    model_up();
    connected();
    const uint8_t first = esc.am[0x18];

    CHECK_EQ(g_m.file.page[0x18], first);
    CHECK_EQ(esc_prog_leave(&g_m), PROG_MSG_NONE);
    model_run(2000u);
    esc.am[0x18] = (uint8_t)(first == 48u ? 24u : 48u);
    connected();
    CHECK_EQ(esc_prog_backup_state(&g_m), ESC_PROG_BACKUP_OWED);
    CHECK(g_m.file.page[0x18] != first);
}

/* A stop between OPEN and ENTER: no entry starts under it. */
TEST_CASE(a_stop_between_the_steps_starts_no_entry)
{
    up_am_rig();
    model_up();
    CHECK_EQ(esc_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
    model_run(10u);
    g_stopped = true;
    model_run(200u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_STOPPED);
    CHECK_EQ(g.ons, 0);
    CHECK(esc_port_state(&g_p) == LINK_ESC_OPEN
          || esc_port_state(&g_p) == LINK_ESC_STOPPING);
    /* What the control task lets through under a stop. */
    CHECK(prog_cmd_allowed(PROG_CMD_ENTER, false));
    CHECK(prog_cmd_allowed(PROG_CMD_CLOSE, true));
    CHECK(prog_cmd_allowed(PROG_CMD_LEAVE, true));
    CHECK(prog_cmd_allowed(PROG_CMD_ABORT, true));
    CHECK(!prog_cmd_allowed(PROG_CMD_OPEN, true));
    CHECK(!prog_cmd_allowed(PROG_CMD_ENTER, true));
    CHECK(!prog_cmd_allowed(PROG_CMD_HAND_DONE, true));
    CHECK(!prog_cmd_allowed(PROG_CMD_READ, true));
    CHECK(!prog_cmd_allowed(PROG_CMD_WRITE, true));
    CHECK(!prog_cmd_allowed(PROG_CMD_RESTORE, true));
    CHECK(!prog_cmd_allowed(PROG_CMD_CLEAR, true));
}

/* What the screenshot's gate reads: closed on anything not known free. */
TEST_CASE(the_screenshot_waits_for_the_page)
{
    static esc_prog_feed_t f;
    static esc_prog_gate_t g2;
    const shot_bench_t b = { .read = true, .link_up = true };
    shot_facts_t s;

    esc_prog_gate_init(&g2);
    esc_wire_panel_gate(&g2);
    CHECK(!esc_prog_idle(NULL));
    memset(&f, 0, sizeof(f));
    /* No link, or an IOmcu with no page: none to wait for. */
    f.rd.phase = PAGE_REQ_NO_PAGE;
    esc_wire_panel_feed(&f);
    shot_facts_read(&b, &s);
    CHECK(s.port_free);
    CHECK(s.no_session);
    /* Not read yet. */
    f.rd.phase = PAGE_REQ_SYNC;
    esc_wire_panel_feed(&f);
    shot_facts_read(&b, &s);
    CHECK(!s.port_free);
    CHECK(!s.no_session);
    /* Known free. */
    f.rd.phase = PAGE_REQ_READY;
    f.rd.known = true;
    esc_wire_panel_feed(&f);
    shot_facts_read(&b, &s);
    CHECK(s.port_free);
    CHECK(s.no_session);
    /* Held. */
    f.rd.held = true;
    esc_wire_panel_feed(&f);
    shot_facts_read(&b, &s);
    CHECK(!s.port_free);
    CHECK(!s.no_session);
}

/* What ends a start: an error, an OFF of a supply asked at the panel, or an
 * error whose OFF is counted too, which the page puts down to the error. */
enum { BY_ERROR, BY_OFF, BY_BOTH, CAUSES };

static void cut_by(int by)
{
    g_errors += by != BY_OFF ? 1u : 0u;
    g_offs += by != BY_ERROR ? 1u : 0u;
    page_req_error(&g_l.req);
}

/* An error or an OFF after CONNECT's hold, at each 5ms until the page took the
 * ENTER, between the OPEN and the ENTER too: the supply never comes on, and
 * after an OFF the model asks for no ENTER.  A hold after it switches on. */
static unsigned cut_after_the_hold(int by)
{
    unsigned n = 0u;

    for (unsigned at = 0u;; at += 5u) {
        up_am_rig();
        model_up();
        CHECK_EQ(esc_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
        CHECK(prog_slot_connecting(&g_m.s));
        model_run(at);
        if (reg(LINK_EW_OP) == LINK_ESC_OP_ENTER) {
            break;
        }
        cut_by(by);
        const uint32_t id = g_m.s.next_id;
        bool on = false;
        for (unsigned i = 0u; i < 400u; ++i) {
            model_run(5u);
            on = on || g.v.asked_on;
        }
        if (on || prog_slot_message(&g_m.s, NULL)
                      != (by == BY_OFF ? PROG_MSG_OFF_ASKED
                                       : PROG_MSG_ERROR)
            || (by == BY_OFF && g_m.s.next_id != id)) {
            T_FAIL("at %ums: supply %d, message %u", at, on,
                   (unsigned)prog_slot_message(&g_m.s, NULL));
        }
        ++n;
        CHECK_EQ(g_f.rd.held ? esc_prog_enter_again(&g_m, &k_conn)
                             : esc_prog_connect(&g_m, &k_conn),
                 PROG_MSG_NONE);
        model_run(30000u);
        CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_READ_DONE);
    }
    return n;
}

TEST_CASE(an_error_or_an_off_after_the_hold_switches_no_supply_on)
{
    for (int by = 0; by < CAUSES; ++by) {
        CHECK(cut_after_the_hold(by) >= 3u);
    }
}

/* An OFF in a session that has read names no CONNECT: the operation it cuts
 * says that the supply went. */
TEST_CASE(an_off_after_the_first_read_is_not_the_connects)
{
    up_am_rig();
    model_up();
    connected();
    CHECK(!prog_slot_connecting(&g_m.s) && !prog_slot_connecting(NULL));
    ++g_offs;
    g.v.asked_on = false;
    g.v.on = false;
    g.v.off = true;
    model_run(300u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_SUPPLY);
}

/* A page that stops answering under a READ: 10 failed reads end it, the link
 * sends the STOP, and the flag that STOP raises does not replace the word. */
TEST_CASE(a_page_gone_silent_keeps_its_word_over_the_links_own_stop)
{
    up_am_rig();
    model_up();
    connected();
    CHECK_EQ(esc_prog_read(&g_m), PROG_MSG_NONE);
    model_run(10u);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_RUN);
    g_drop = (int)PAGE_REQ_STATUS_FAILS;
    model_run(100u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_NO_ANSWER);
    CHECK_EQ(page_req_faults(&g_l.req), 1u);
    model_run(1000u);
    CHECK(flag(LINK_EW_F_STOPPED));
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_NO_ANSWER);
    CHECK(!g.v.asked_on);
}

/* CONNECT's port is another one by the time the control task carries it out:
 * the page names it, the port is free, and the next CONNECT goes. */
TEST_CASE(a_connect_whose_port_moved_says_so_and_the_next_one_goes)
{
    rig_up();
    model_up();
    g_moved = true;
    CHECK_EQ(esc_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
    model_run(2000u);
    g_moved = false;
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_MOVED);
    CHECK(!prog_slot_connecting(&g_m.s));
    CHECK(!g.v.asked_on);
    CHECK_EQ(esc_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
    CHECK(prog_slot_connecting(&g_m.s));
}

/* An ABORT not handed out yet: no command takes its place in the slot, each is
 * refused with the ABORT's own word and starts no flow.  Handed out, the next
 * command is taken. */
TEST_CASE(an_abort_not_handed_out_yet_is_not_written_over)
{
    esc_prog_cmd_t c;

    up_am_rig();
    model_up();
    connected();
    const size_t n = esc_prog_backup_text(&g_m, g_text, sizeof(g_text));

    CHECK(n != 0u);
    for (int k = 0; k < 7; ++k) {
        prog_msg_t m = PROG_MSG_NONE;

        esc_prog_abort(&g_m);
        switch (k) {
        case 0: m = esc_prog_read(&g_m); break;
        case 1: m = esc_prog_leave(&g_m); break;
        case 2: m = esc_prog_close(&g_m); break;
        case 3: m = esc_prog_clear(&g_m); break;
        case 4: m = esc_prog_enter_again(&g_m, &k_conn); break;
        case 5: m = esc_prog_file_restore(&g_m, g_text, n); break;
        default: m = PROG_MSG_ABORTED; esc_prog_abort(&g_m); break;
        }
        CHECK_EQ(m, PROG_MSG_ABORTED);
        CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_ABORTED);
        CHECK(!prog_slot_busy(&g_m.s));
        CHECK(esc_prog_next_cmd(&g_m, &c));
        CHECK_EQ(c.h.kind, PROG_CMD_ABORT);
        CHECK(!esc_prog_next_cmd(&g_m, &c));
    }
    CHECK_EQ(esc_prog_read(&g_m), PROG_MSG_NONE);
    CHECK(esc_prog_next_cmd(&g_m, &c));
    CHECK_EQ(c.h.kind, PROG_CMD_READ);
}

/* What an ABORT cut is the ABORT's: a stop's word, whatever number the page has
 * for it, would name the wrong hand.  Another end keeps its own, and so does a
 * stop with no ABORT before it. */
TEST_CASE(what_an_abort_cut_is_the_aborts)
{
    static const struct {
        uint8_t kind, result, ses;
        bool abort;
        prog_msg_t says;
    } k_end[] = {
        { PAGE_REQ_OUT_DONE, LINK_ESC_RESULT_CUT, 0u, true, PROG_MSG_ABORTED },
        { PAGE_REQ_OUT_DROPPED, 0u, 0u, true, PROG_MSG_ABORTED },
        { PAGE_REQ_OUT_DONE, LINK_ESC_RESULT_SESSION, EW_SES_ERR_ABORTED, true,
          PROG_MSG_ABORTED },
        { PAGE_REQ_OUT_DONE, LINK_ESC_RESULT_SESSION, EW_SES_ERR_STOPPED, true,
          PROG_MSG_ABORTED },
        { PAGE_REQ_OUT_DONE, LINK_ESC_RESULT_SUPPLY, 0u, true, PROG_MSG_SUPPLY },
        { PAGE_REQ_OUT_DONE, LINK_ESC_RESULT_CUT, 0u, false, PROG_MSG_CUT },
    };

    up_am_rig();
    model_up();
    connected();
    for (size_t i = 0u; i < sizeof(k_end) / sizeof(k_end[0]); ++i) {
        esc_prog_cmd_t c;

        CHECK_EQ(esc_prog_read(&g_m), PROG_MSG_NONE);
        CHECK(esc_prog_next_cmd(&g_m, &c));
        g_f.answer_id = c.h.id;
        g_f.answer = (uint8_t)PAGE_REQ_START_OK;
        esc_prog_feed(&g_m, &g_f);
        if (k_end[i].abort) {
            esc_prog_abort(&g_m);
            CHECK(esc_prog_next_cmd(&g_m, &c));
        }
        ++g_f.outcomes;
        g_f.outcome = (page_req_outcome_t){
            .kind = (page_req_out_t)k_end[i].kind, .op = LINK_ESC_OP_READ,
            .result = k_end[i].result, .ses = k_end[i].ses,
        };
        esc_prog_feed(&g_m, &g_f);
        CHECK_EQ(prog_slot_message(&g_m.s, NULL), k_end[i].says);
        CHECK(!prog_slot_busy(&g_m.s));
    }
}

/* A request with no answer PAGE_REQ_RETRIES times asks no STOP and leaves the pin
 * held.  A supply that fails later is not that error's own: the word is the
 * supply's. */
TEST_CASE(a_supply_that_fails_after_no_answer_has_its_own_word)
{
    up_am_rig();
    model_up();
    connected();
    const uint32_t faults = page_req_faults(&g_l.req);

    CHECK_EQ(esc_prog_read(&g_m), PROG_MSG_NONE);
    g_drop = (int)PAGE_REQ_RETRIES;
    model_run(200u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_NO_ANSWER);
    CHECK_EQ(page_req_faults(&g_l.req), faults);
    CHECK(!flag(LINK_EW_F_STOPPED));
    g.v.asked_on = false;
    g.v.on = false;
    g.v.off = true;
    model_run(300u);
    CHECK(flag(LINK_EW_F_FAULT));
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_SUPPLY);
}

/* The ESC entered and its READ never made: nothing to write, to load against or
 * to restore over.  With the bench ARMED a restore waits too. */
TEST_CASE(nothing_goes_to_an_esc_that_was_not_read)
{
    static uint8_t draft[ESC_LINK_PAGE_MAX];

    up_am_rig();
    model_up();
    connected();
    const size_t n = esc_prog_backup_text(&g_m, g_text, sizeof(g_text));

    CHECK(n != 0u);
    memcpy(draft, g_f.image.page, g_f.image.len);
    draft[0x18] ^= 1u;
    g_armed = true;
    model_run(5u);
    CHECK_EQ(esc_prog_file_restore(&g_m, g_text, n), PROG_MSG_BUSY);
    g_armed = false;
    model_run(5u);
    const int before = g_commands;

    esc_prog_feed_t f = g_f;
    f.image.gen = 0u;
    f.rd.flags = (uint16_t)(f.rd.flags & (uint16_t)~LINK_EW_F_HAVE_READ);
    esc_prog_feed(&g_m, &f);
    CHECK_EQ(esc_prog_write(&g_m, draft, g_f.image.len), PROG_MSG_NOT_READ);
    CHECK_EQ(esc_prog_file_load(&g_m, g_text, n, NULL), PROG_MSG_NOT_READ);
    CHECK_EQ(esc_prog_file_restore(&g_m, g_text, n), PROG_MSG_NOT_READ);
    CHECK_EQ(esc_prog_connect_why(NULL, &k_conn), PROG_MSG_RANGE);
    CHECK_EQ(esc_prog_again_why(NULL, &k_conn), PROG_MSG_BUSY);
    model_run(500u);
    CHECK_EQ(g_commands, before);
    CHECK_EQ(esc.programs, 0);
}

int main(void)
{
    RUN(a_supply_that_fails_after_no_answer_has_its_own_word);
    RUN(what_an_abort_cut_is_the_aborts);
    RUN(an_off_after_the_first_read_is_not_the_connects);
    RUN(an_error_or_an_off_after_the_hold_switches_no_supply_on);
    RUN(connect_is_open_enter_read);
    RUN(what_a_connect_refuses_with_nothing_sent);
    RUN(a_failure_on_the_way_says_what_failed);
    RUN(by_hand_stops_for_the_operator);
    RUN(a_write_needs_a_read_a_change_and_the_backup);
    RUN(a_page_that_is_not_written_says_so);
    RUN(a_file_loads_into_a_draft_or_says_why_not);
    RUN(an_erased_am32_takes_only_a_restore);
    RUN(a_stop_or_lost_link_ends_a_flow);
    RUN(a_command_the_task_never_took_is_given_up);
    RUN(the_word_of_arm_and_the_runs);
    RUN(no_backup_is_taken_before_this_sessions_read);
    RUN(a_new_session_on_a_held_pin_settles_its_own_backup);
    RUN(a_second_session_has_its_own_backup);
    RUN(a_stop_between_the_steps_starts_no_entry);
    RUN(the_screenshot_waits_for_the_page);
    RUN(a_page_gone_silent_keeps_its_word_over_the_links_own_stop);
    RUN(a_connect_whose_port_moved_says_so_and_the_next_one_goes);
    RUN(an_abort_not_handed_out_yet_is_not_written_over);
    RUN(nothing_goes_to_an_esc_that_was_not_read);
    return test_summary("esc_prog");
}
