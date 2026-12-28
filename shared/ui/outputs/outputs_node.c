/**
 * @file
 * @brief OUTPUTS with two boards: the node's binding, its gates, its
 *        writes and the switch's state.  See outputs_node.h; the drawing
 *        and the touch handling are outputs_node_draw.c's.
 *
 * SPDX-License-Identifier: MIT
 */

#include "outputs_node_int.h"

#include <stdio.h>
#include <string.h>

#include "link_pages_bind.h"
#include "link_pages_identity.h"
#include "link_pages_prog.h"
#include "servo_node_drive.h"
#include "settings.h"
#include "srvn_model.h"
#include "wireless_srv.h"
#include "outputs_node_test.h"

/** @brief A write whose result has not come by then is taken as NO LINK:
 *         the longest a job can run (RIO_BIND_JOB_MAX_MS, 68000ms) and 1000ms
 *         for the result to cross to this task.  Every exchange answers or
 *         ends the job within its own bound, so a healthy write at any
 *         pace has its result before this. */
#define NODE_WRITE_GIVE_UP_MS (RIO_BIND_JOB_MAX_MS + 1000u)

on_state_t on_s;

void on_touched(void)
{
    ++on_s.gen;
}

/* ------------------------------------------------------------- the feed */

/**
 * @brief Whether a snapshot names an IOmcu now: complete, current, with
 *        IDENTITY read.
 * @return true when a snapshot names an IOmcu now
 */
static bool snap_ok(void)
{
    return on_s.have_snap && on_s.snap.have_id
           && rio_snap_fresh(&on_s.snap, on_s.now_ms);
}

/**
 * @brief Whether the node counts as answering: a current snapshot, or the
 *        last one while a write is on its way.  The write holds the
 *        tunnel, so no snapshot pass runs until it ends; the write's own
 *        result, or its give-up after NODE_WRITE_GIVE_UP_MS, ends the wait.
 * @return true when the node counts as answering
 */
static bool node_answers(void)
{
    return snap_ok()
           || (on_s.writing && on_s.have_snap && on_s.snap.have_id
               && on_s.snap.complete && on_s.snap.gen == on_s.taken_gen);
}

uint16_t outputs_node_board(void)
{
    return node_answers() ? on_s.snap.id[LINK_ID_HARDWARE] : 0u;
}

bool outputs_node_available(void)
{
    const uint16_t board = outputs_node_board();
    return settings_get_bool(SET_SNODE_EN) && srvn_up(wireless_srv_view())
           && (board == (uint16_t)OUTBIND_BOARD_RSN
               || board == (uint16_t)OUTBIND_BOARD_RSN9);
}

bool outputs_node_shown(void)
{
    return on_s.node && outputs_node_available();
}

void outputs_node_open_on(bool node)
{
    on_s.open_node = node;
}

bool outputs_node_take_open(void)
{
    const bool node = on_s.open_node;
    on_s.open_node = false;
    return node;
}

void outputs_node_show(bool node)
{
    const bool want = node && outputs_node_available();
    if (want != on_s.node) {
        on_s.node = want;
        on_s.open = false;
        ui_press_drop(&on_s.press);
        on_s.tap_why = ON_WHY_NONE;
        if (want && !on_s.visited) {
            /* The first visit opens on the overview, as from SETUP. */
            outbind_set_proto(&on_s.bind, 0u);
            on_s.off_picked = true;
            on_s.visited = true;
        }
        on_touched();
        ++on_s.sw_gen;
    }
}

/**
 * @brief Take a reading of the node's pages, as outputs_screen_set_reading()
 *        takes the bench's: the selection stays on one board, goes to OFF
 *        across a change of board, and an unreadable reading keeps the
 *        binding last confirmed, dimmed.
 * @param r the reading
 */
static void take_reading(const bind_reading_t *r)
{
    const uint8_t was_bound = outbind_chosen_total(&on_s.bind);
    const outbind_t before = on_s.bind;
    const bind_read_t was_read = on_s.read;
    const uint16_t had = on_s.bind.board;
    const uint8_t chosen = on_s.bind.proto;
    if (r->state == BIND_READ_OK) {
        const bool keep = (chosen != 0u || on_s.off_picked)
                          && r->bind.board == had;
        on_s.bind = r->bind;
        outbind_trim(&on_s.bind);
        if (keep) {
            outbind_set_proto(&on_s.bind, chosen);
        } else if (r->bind.board != had) {
            outbind_set_proto(&on_s.bind, 0u);
            on_s.off_picked = true;
        } else {
            on_s.off_picked = false;
        }
        on_s.confirmed = on_s.bind;
    } else if (r->bind.board != had || r->state == BIND_READ_NO_BOARD) {
        on_s.bind = r->bind;
        outbind_trim(&on_s.bind);
        outbind_set_proto(&on_s.bind, 0u);
        on_s.confirmed = on_s.bind;
        on_s.off_picked = true;
    } else {
        on_s.bind = on_s.confirmed;
        outbind_set_proto(&on_s.bind, chosen);
    }
    if (r->bind.board != had) {
        on_s.tap_why = ON_WHY_NONE;
    }
    on_s.read = r->state;
    /* A press on a cell acts on its release; a reading that changes the
     * pins under it, or leaves nothing editable, drops it.  An unchanged
     * reading, the routine snapshot of every second, keeps it. */
    const bool same = before.board == on_s.bind.board
                      && memcmp(before.pins, on_s.bind.pins,
                                sizeof(before.pins)) == 0;
    if (ui_press_on(&on_s.press, ON_HIT_CELL)
        && (!same || r->state != BIND_READ_OK)) {
        ui_press_drop(&on_s.press);
    }
    on_touched();
    /* The switch's count: a repaint of the bench's views only when it
     * moves, not at every snapshot. */
    if (outbind_chosen_total(&on_s.bind) != was_bound || on_s.read != was_read
        || r->bind.board != had) {
        ++on_s.sw_gen;
    }
}

/**
 * @brief The reading the snapshot gives: both binding pages read, else
 *        none.
 * @param out receives it
 */
static void reading_of_snap(bind_reading_t *out)
{
    const rio_snap_t *sn = &on_s.snap;
    const uint16_t board = sn->id[LINK_ID_HARDWARE];
    if (sn->have_out && sn->have_cfg) {
        (void)bind_link_classify(out, board, sn->out, sn->cfg);
    } else {
        (void)bind_link_classify(out, board, NULL, NULL);
    }
}

unsigned on_ports_used(void)
{
    unsigned used = 0u;
    for (unsigned n = 0u; n < LINK_PG_PORTS_MAX; ++n) {
        used += on_s.ports[n] != OUTBIND_NO_GPIO ? 1u : 0u;
    }
    return used;
}

/** @brief The programming ports as shown are what a failed write falls
 *         back to. */
static void ports_confirm(void)
{
    memcpy(on_s.ports_ok, on_s.ports, sizeof(on_s.ports_ok));
    on_s.port_none_ok = on_s.port_none;
}

/**
 * @brief The programming ports' pins of the node, from its PROG page: a
 *        port with a pin, not refused.  The IOmcu gives a pin to one owner,
 *        whatever the port's function.
 */
static void ports_of_snap(void)
{
    const rio_snap_t *sn = &on_s.snap;
    for (unsigned n = 0u; n < LINK_PG_PORTS_MAX; ++n) {
        on_s.ports[n] = OUTBIND_NO_GPIO;
    }
    on_s.port_n = 0u;
    on_s.port_none = 0u;
    if (!sn->have_prog) {
        ports_confirm();
        return;
    }
    const uint16_t count = sn->prog[LINK_PG_COUNT];
    const uint16_t flags = sn->prog[LINK_PG_FLAGS];
    for (unsigned n = 0u; n < LINK_PG_PORTS_MAX && n < count; ++n) {
        const uint16_t pin = sn->prog[LINK_PG_REG(n, LINK_PG_PIN)];
        const uint16_t fn = sn->prog[LINK_PG_FUNC(n)];
        ++on_s.port_n;
        if (pin < 64u && (flags & LINK_PG_F_REFUSED(n)) == 0u) {
            on_s.ports[n] = (uint8_t)pin;
            if (fn == (uint16_t)LINK_PG_FN_NONE) {
                on_s.port_none |= (uint8_t)(1u << n);
            }
        }
    }
    ports_confirm();
}

void outputs_node_set_snapshot(const rio_snap_t *snap, uint32_t now_ms)
{
    const bool was = outputs_node_available();
    on_s.now_ms = now_ms;
    if (snap == NULL) {
        on_s.have_snap = false;
    } else {
        on_s.snap = *snap;
        on_s.have_snap = true;
    }
    if (on_s.writing
        && (uint32_t)(now_ms - on_s.write_at) >= NODE_WRITE_GIVE_UP_MS) {
        const rio_bind_res_t lost = {
            .seq = on_s.seq, .result = (uint8_t)OUTPUTS_NO_LINK,
            .gate = (uint8_t)RIO_BIND_SENT, .why = (uint8_t)LINK_BW_NONE,
            .status = (uint8_t)SRV_TUN_TIMEOUT, .end_ms = now_ms,
        };
        outputs_node_set_result(&lost);
    }
    if (snap_ok()) {
        /* A new link, or a pass newer than the last taken that started
         * after the last write ended: a page read before the write and
         * one after it are never one reading. */
        const rio_snap_t *sn = &on_s.snap;
        const bool newer = !on_s.taken || sn->gen != on_s.taken_gen
                           || sn->at_ms != on_s.taken_at;
        const bool after = !on_s.wrote
                           || (int32_t)(sn->from_ms - on_s.write_end) >= 0;
        if (sn->complete && newer && after && !on_s.writing) {
            bind_reading_t r;
            reading_of_snap(&r);
            ports_of_snap();
            on_s.taken = true;
            on_s.taken_gen = sn->gen;
            on_s.taken_at = sn->at_ms;
            take_reading(&r);
        }
    } else if (on_s.read != BIND_READ_NONE && !node_answers()) {
        /* The snapshot went stale, no write on its way: nothing read is
         * current. */
        bind_reading_t r;
        (void)bind_link_classify(&r, on_s.bind.board, NULL, NULL);
        on_s.taken = false;
        take_reading(&r);
    }
    if (was != outputs_node_available()) {
        /* A node that goes takes the switch with it, back to the bench's
         * board; one that comes back offers it again. */
        on_s.node = false;
        on_s.open = false;
        ui_press_drop(&on_s.press);
        ui_press_drop(&on_s.sw);
        ++on_s.sw_gen;
        on_touched();
    }
}

void outputs_node_set_session(bool held)
{
    if (held != on_s.session) {
        on_s.session = held;
        on_touched();
    }
}

void outputs_node_set_other(bool busy)
{
    if (busy != on_s.other) {
        on_s.other = busy;
        on_touched();
    }
}

bool outputs_node_quiet_since(uint32_t from_ms)
{
    return !on_s.writing
           && (!on_s.wrote || (int32_t)(from_ms - on_s.write_end) >= 0);
}

/** @brief Who takes the end of a register job, and whether one is on its
 *         way. */
static void (*s_written)(const rio_bind_res_t *res);
static bool s_regs; /**< see s_written */

void outputs_node_set_apply(outputs_node_apply_fn fn) { on_s.apply = fn; }

void outputs_node_set_result(const rio_bind_res_t *res)
{
    if (res == NULL || !on_s.writing || res->seq != on_s.seq) {
        return;
    }
    on_s.writing = false;
    if (s_regs) {
        s_regs = false;
        if (s_written != NULL) {
            s_written(res);
        }
    }
    on_s.result = (outputs_result_t)res->result;
    on_s.why = res->why;
    on_s.wrote = true;
    on_s.write_end = res->end_ms;
    if (on_s.result == OUTPUTS_OK) {
        /* Acknowledged whole: the binding in force, which a later write
         * that fails falls back to until a reading replaces it. */
        on_s.confirmed = on_s.bind;
        ports_confirm();
    } else {
        memcpy(on_s.ports, on_s.ports_ok, sizeof(on_s.ports));
        on_s.port_none = on_s.port_none_ok;
        /* Nothing is assumed bound: the binding read or written last, the
         * selection kept. */
        const uint8_t chosen = on_s.bind.proto;
        on_s.bind = on_s.confirmed;
        outbind_set_proto(&on_s.bind, chosen);
    }
    on_touched();
    ++on_s.sw_gen;
}

/* ------------------------------------------------------------- the model */

const outbind_t *outputs_node_binding(void) { return &on_s.bind; }

bind_read_t outputs_node_read_state(void) { return on_s.read; }

outputs_result_t outputs_node_result(void) { return on_s.result; }

bool outputs_node_writing(void) { return on_s.writing; }

void outputs_node_select_port(void)
{
    outbind_set_proto(&on_s.bind, 0u);
    on_s.off_picked = true;
    on_s.port_sel = true;
    on_s.tap_why = ON_WHY_NONE;
    on_touched();
}

void outputs_node_select(uint8_t proto)
{
    if (proto >= OUTBIND_PROTOS) {
        return;
    }
    on_s.port_sel = false;
    outbind_set_proto(&on_s.bind, proto);
    on_s.off_picked = (proto == 0u);
    on_s.tap_why = ON_WHY_NONE;
    on_touched();
}

int on_cell_index(unsigned k)
{
    const uint16_t board = on_s.bind.board;
    if (k < 1u || k > OUTPUTS_NODE_CELLS
        || k > (unsigned)outbind_cell_count(board)) {
        return -1;
    }
    const uint8_t i = outbind_cell_index(board, (uint8_t)(k - 1u));
    return (i < outbind_pin_count(board)) ? (int)i : -1;
}

/**
 * @brief The programming port that holds catalogue entry @p index, from 0,
 *        or -1: no protocol holds the pin and a port of the node does.
 * @param index the catalogue entry
 * @return the port, or -1
 */
static int port_of(int index)
{
    if (outbind_group_of(&on_s.bind, (uint8_t)index) != 0u) {
        return -1;
    }
    const uint8_t gpio = outbind_pins(on_s.bind.board)[index].gpio;
    for (unsigned n = 0u; n < LINK_PG_PORTS_MAX; ++n) {
        if (on_s.ports[n] == gpio) {
            return (int)n;
        }
    }
    return -1;
}

/**
 * @brief Whether the IOmcu would refuse entry @p index to the protocol
 *        edited: a bound PWM pin's compare register.  A board with soldered
 *        pins gives its ports' pins way to the binding, so no port counts.
 * @param index the catalogue entry
 * @return true for a clash
 */
static bool clash(int index)
{
    return outbind_pwm_clash_ports(&on_s.bind, (uint8_t)index, NULL, 0u,
                                   NULL)
           != OUTBIND_CLASH_NONE;
}

bool on_editable(void)
{
    return on_s.bind.board == (uint16_t)OUTBIND_BOARD_RSN9
           && on_s.read == BIND_READ_OK;
}

outputs_cell_t outputs_node_cell(unsigned k, char *label, size_t cap)
{
    if (label != NULL && cap != 0u) {
        label[0] = '\0';
    }
    const int i = on_cell_index(k);
    if (i < 0) {
        return OUTPUTS_CELL_NONE;
    }
    const outbind_pin_t *pin = &outbind_pins(on_s.bind.board)[i];
    const uint8_t proto = (on_s.bind.proto < OUTBIND_PROTOS)
                              ? on_s.bind.proto : 0u;
    const uint8_t held = outbind_group_of(&on_s.bind, (uint8_t)i);
    const int port = port_of(i);
    if (port >= 0) {
        if (label != NULL) {
            snprintf(label, cap, TR(OUT_PROG_PORT_N), (unsigned)port + 1u);
        }
        return !on_s.port_sel ? OUTPUTS_CELL_RESERVED
               : (on_s.port_none & (1u << (unsigned)port)) != 0u
                   ? OUTPUTS_CELL_HELD : OUTPUTS_CELL_TICKED;
    }
    if (held != 0u && held != proto) {
        if (label != NULL) {
            snprintf(label, cap, "%s", outputs_proto_name(held));
        }
        return OUTPUTS_CELL_HELD;
    }
    if (label != NULL) {
        snprintf(label, cap, "GPIO %u", (unsigned)pin->gpio);
    }
    if (on_s.port_sel) {
        return OUTPUTS_CELL_FREE;
    }
    if (clash(i)) {
        return OUTPUTS_CELL_HELD;
    }
    return (held != 0u) ? OUTPUTS_CELL_TICKED : OUTPUTS_CELL_FREE;
}

const char *outputs_node_port_tag(unsigned k, gfx_color_t *ink)
{
    if (k < 1u || k > OUTPUTS_NODE_CELLS) {
        if (ink != NULL) {
            *ink = UI_TEXT_DIM;
        }
        return "--";
    }
    return srvn_port_tag(wireless_srv_view(), k - 1u, ink);
}

/**
 * @brief Why no tap may write now, or ON_WHY_NONE: the gates that stand
 *        before any cell.
 * @return the gate
 */
static uint8_t gate_now(void)
{
    const srv_view_t *v = wireless_srv_view();
    if (srvn_armed(v) || srvn_asking(v)) {
        return ON_WHY_ARMED;
    }
    if (on_s.session) {
        return ON_WHY_SESSION;
    }
    if (servo_node_drive_held() != 0u) {
        return ON_WHY_RUN;      /* the run's channel range stands */
    }
    if (on_s.writing || on_s.other) {
        return ON_WHY_WAIT;
    }
    return ON_WHY_NONE;
}

/**
 * @brief Post a write built from the one shown; its result is waited for.
 * @param job the job, its seq set here
 * @return false when the panel took none
 */
static bool send(rio_bind_job_t *job)
{
    job->seq = on_s.seq + 1u;
    if (on_s.apply == NULL || !on_s.apply(job)) {
        on_s.tap_why = ON_WHY_NOT_SENT;
        return false;
    }
    on_s.seq = job->seq;
    on_s.writing = true;
    on_s.write_at = on_s.now_ms;
    on_s.result = OUTPUTS_IDLE;
    on_s.why = (uint8_t)LINK_BW_NONE;
    ++on_s.sw_gen;
    return true;
}

void outputs_node_set_written(void (*fn)(const rio_bind_res_t *res))
{
    s_written = fn;
}

bool outputs_node_post(rio_bind_job_t *job)
{
    if (job == NULL || job->kind != (uint8_t)RIO_BIND_REGS || on_s.session
        || on_s.writing || on_s.other || !send(job)) {
        return false;
    }
    s_regs = true;
    return true;
}

/**
 * @brief A tap with PROG PORT picked: the output's pin given to the first
 *        programming port without one, its FUNC SERVO PWM set where it is
 *        NONE, or the port freed.
 * @param k the output
 * @param i its catalogue entry, held by no protocol
 * @return true when it wrote
 */
static bool tap_port(unsigned k, int i)
{
    const uint8_t gate = gate_now();
    int port = port_of(i);
    const bool on = port < 0
                    || (on_s.port_none & (1u << (unsigned)port)) != 0u;
    if (gate != ON_WHY_NONE) {
        on_s.tap_why = gate;
        return false;
    }
    for (int n = 0; port < 0 && n < (int)on_s.port_n; ++n) {
        if (on_s.ports[n] == OUTBIND_NO_GPIO) {
            port = n;
        }
    }
    if (port < 0) {
        on_s.tap_why = ON_WHY_PORTS;
        return false;
    }
    if (on && servo_node_drive_not_bench(k)) {
        on_s.tap_why = ON_WHY_SOURCE;
        return false;
    }
    rio_bind_job_t job;
    memset(&job, 0, sizeof(job));
    job.bind = on_s.bind;
    job.kind = (uint8_t)(on ? RIO_BIND_PORT_ON : RIO_BIND_PORT_OFF);
    job.port = (uint8_t)port;
    job.gpio = outbind_pins(on_s.bind.board)[i].gpio;
    if (!send(&job)) {
        return false;
    }
    on_s.ports[port] = on ? job.gpio : (uint8_t)OUTBIND_NO_GPIO;
    on_s.port_none &= (uint8_t)~(1u << (unsigned)port);
    return true;
}

bool outputs_node_tap(unsigned k)
{
    const int i = on_cell_index(k);
    if (i < 0 || !on_editable()) {
        return false;
    }
    const outbind_proto_t *p =
        &outbind_protos()[(on_s.bind.proto < OUTBIND_PROTOS)
                              ? on_s.bind.proto : 0u];
    const uint8_t held = outbind_group_of(&on_s.bind, (uint8_t)i);
    on_s.tap_why = ON_WHY_NONE;
    on_touched();
    on_s.tap_k = (uint8_t)k;
    if (port_of(i) >= 0 && !on_s.port_sel) {
        on_s.tap_why = ON_WHY_PORT;
        return false;
    }
    if (held != 0u && held != on_s.bind.proto) {
        on_s.tap_why = ON_WHY_HELD;
        on_s.tap_holder = held;
        return false;
    }
    if (on_s.port_sel) {
        return tap_port(k, i);
    }
    if (p->max_pins == 0u) {
        return false;
    }
    const uint8_t gate = gate_now();
    if (gate != ON_WHY_NONE) {
        on_s.tap_why = gate;
        return false;
    }
    if (clash(i)) {
        on_s.tap_why = ON_WHY_CLASH;
        return false;
    }
    if (held == 0u && servo_node_drive_not_bench(k)) {
        on_s.tap_why = ON_WHY_SOURCE;
        return false;
    }
    rio_bind_job_t job;
    memset(&job, 0, sizeof(job));
    job.bind = on_s.bind;
    if (!outbind_toggle(&job.bind, (uint8_t)i)) {
        return false;   /* the protocol's rules: the reason line says why */
    }
    if (!send(&job)) {
        return false;
    }
    on_s.bind = job.bind;
    return true;
}

bool outputs_node_reason(char *buf, size_t cap)
{
    if (buf == NULL || cap == 0u) {
        return false;
    }
    buf[0] = '\0';
    const uint16_t board = on_s.bind.board;
    if (board != 0u && board != (uint16_t)OUTBIND_BOARD_RSN9) {
        snprintf(buf, cap, TR(OUT_NODE_BOARD), (unsigned)board);
        return true;
    }
    if (on_s.read == BIND_READ_NONE || on_s.read == BIND_READ_NO_BOARD) {
        snprintf(buf, cap, "%s", TR(OUT_NOT_READ));
        return true;
    }
    if (on_s.read == BIND_READ_ODD) {
        snprintf(buf, cap, "%s", TR(OUT_NOT_MAPPED));
        return true;
    }
    char held[24];
    switch (on_s.tap_why) {
    case ON_WHY_ARMED:    snprintf(buf, cap, "%s", TR(OUT_NODE_ARMED));    return true;
    case ON_WHY_SESSION:  snprintf(buf, cap, "%s", TR(OUT_NODE_SESSION));  return true;
    case ON_WHY_WAIT:     snprintf(buf, cap, "%s", TR(OUT_NODE_WAIT));     return true;
    case ON_WHY_NOT_SENT: snprintf(buf, cap, "%s", TR(OUT_NODE_NOT_SENT)); return true;
    case ON_WHY_RUN:      snprintf(buf, cap, "%s", TR(OUT_NODE_RUN));      return true;
    case ON_WHY_HELD:
        snprintf(held, sizeof(held), "%s", outputs_proto_name(on_s.tap_holder));
        snprintf(buf, cap, TR(OUT_NODE_HELD), (unsigned)on_s.tap_k, held, held);
        return true;
    case ON_WHY_PORT: {
        const int port = port_of(on_cell_index(on_s.tap_k));
        if (port < 0) {
            break;                  /* freed since the tap */
        }
        snprintf(held, sizeof(held), TR(OUT_PROG_PORT_N), (unsigned)port + 1u);
        snprintf(buf, cap, TR(OUT_NODE_HELD), (unsigned)on_s.tap_k, held,
                 TR(OUT_PROG_PORT));
        return true;
    }
    case ON_WHY_SOURCE:
        snprintf(buf, cap, TR(OUT_NODE_SOURCE), (unsigned)on_s.tap_k);
        return true;
    case ON_WHY_PORTS:
        snprintf(buf, cap, TR(OUT_NODE_PORTS), (unsigned)on_s.port_n);
        return true;
    case ON_WHY_CLASH:
        return outputs_clash_reason(&on_s.bind, on_cell_index(on_s.tap_k),
                                    NULL, 0u, buf, cap);
    default:
        break;
    }
    return (!on_s.port_sel && outputs_reason_of(&on_s.bind, buf, cap))
           || outputs_why_line(on_s.result, on_s.why, buf, cap);
}

void outputs_node_counts(bool node, unsigned *bound, unsigned *pins)
{
    const outbind_t *b = node ? &on_s.bind : outputs_screen_binding();
    if (bound != NULL) {
        *bound = (node && on_s.read != BIND_READ_OK)
                     ? 0u : (unsigned)outbind_chosen_total(b);
    }
    if (pins != NULL) {
        *pins = (unsigned)outbind_cell_count(b->board);
    }
}

uint32_t outputs_node_sw_revision(void)
{
    return on_s.sw_gen + (outputs_node_available() ? 1u : 0u);
}

void outputs_node_reset(void)
{
    memset(&on_s, 0, sizeof(on_s));
    outbind_init(&on_s.bind);
    on_s.confirmed = on_s.bind;
    on_s.read = BIND_READ_NONE;
    on_s.result = OUTPUTS_IDLE;
    on_s.why = (uint8_t)LINK_BW_NONE;
    for (unsigned n = 0u; n < LINK_PG_PORTS_MAX; ++n) {
        on_s.ports[n] = OUTBIND_NO_GPIO;
        on_s.ports_ok[n] = OUTBIND_NO_GPIO;
    }
    on_touched();
}
