/**
 * @file
 * @brief The control task's half of the ESC programmer: the ESC_WIRE page's link
 *        module (esc_link.h), the model's commands, a stop and what the model is
 *        fed.
 *
 * The model (esc_prog.h) runs in the render loop.  It hands its commands over
 * through s_esc_q and reads what became of them in the snapshot.
 *
 * esc_link_service() runs every pass of the control task, 5ms, with at most
 * ESC_LINK_PASS_MAX exchanges.  esc_commands(), esc_pass() and esc_publish() are
 * kept out of line: their locals stay out of control_task()'s frame.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "arming.h"
#include "bind_link.h"
#include "esc_link.h"
#include "esc_prog.h"
#include "link_host.h"
#include "link_msg.h"
#include "link_pages_esc.h"
#include "link_pages_outputs.h"
#include "outputs.h"
#include "panel.h"
#include "panel_bench.h"
#include "panel_esc.h"
#include "panel_link.h"
#include "panel_outputs.h"
#include "panel_rio_prog.h"
#include "panel_services.h"
#include "panel_supply.h"
#include "port_name.h"
#include "ui_screen.h"
#include "ui_text.h"

/** @brief The ESC_WIRE page's module (4.34).  Control task only. */
esc_link_t s_esc_link;

/** @brief The gate a command in the queue is claimed at (esc_prog.h). */
esc_prog_gate_t s_esc_gate;

/** @brief The model's commands, app_main -> control task. */
QueueHandle_t s_esc_q;

/* What became of the commands and the requests.  Control task only. */
/** @brief The id of the last command carried out; 0 none. */
static uint32_t           s_esc_answer_id;
/** @brief What the link module said to it: esc_link_start_t. */
static uint8_t            s_esc_answer;
/** @brief Counts the outcomes handed out. */
static uint32_t           s_esc_outcomes;
/** @brief The last outcome handed out. */
static esc_link_outcome_t s_esc_outcome;

/**
 * @brief Carry out one command.  No pin is taken on an armed bench: an OPEN is
 *        answered BUSY and nothing is sent.  While an update runs (the C6
 *        radio's, the IOmcu's or a wireless device's) an OPEN and an ENTER,
 *        which powers the ESC, are answered BUSY.  With a stop latched only
 *        what gives the pin back or cuts goes (esc_prog_cmd_allowed()).
 * @param c The command.
 */
static void esc_command(const esc_prog_cmd_t *c)
{
    esc_link_start_t a = ESC_LINK_START_ARG;

    if (esc_prog_cmd_late(c, atomic_load(&s_errors_found),
                          prog_offs_asked())) {
        s_esc_answer = (uint8_t)ESC_LINK_START_ERROR;
        s_esc_answer_id = c->id;
        return;
    }
    if (!esc_prog_cmd_allowed(c->kind, arming_stopped(&s_arm))) {
        s_esc_answer = (uint8_t)ESC_LINK_START_BUSY;
        s_esc_answer_id = c->id;
        return;
    }
    if ((c->kind == ESC_PROG_CMD_OPEN || c->kind == ESC_PROG_CMD_ENTER)
        && prog_start_refused_upd()) {
        s_esc_answer = (uint8_t)ESC_LINK_START_BUSY;
        s_esc_answer_id = c->id;
        return;
    }
    switch (c->kind) {
    case ESC_PROG_CMD_OPEN:
        a = outputs_armed(&s_out) ? ESC_LINK_START_BUSY
                                  : esc_link_open(&s_esc_link, c->target, c->id);
        break;
    case ESC_PROG_CMD_ENTER:
        a = esc_link_enter(&s_esc_link, &c->power, c->id);
        break;
    case ESC_PROG_CMD_POWERED:
        a = esc_link_powered(&s_esc_link, c->id);
        break;
    case ESC_PROG_CMD_READ:
        a = esc_link_read(&s_esc_link, c->id);
        break;
    case ESC_PROG_CMD_WRITE:
        a = esc_link_write(&s_esc_link, c->draft, c->len, c->reads, c->read_crc,
                           c->id);
        break;
    case ESC_PROG_CMD_RESTORE:
        a = esc_link_restore(&s_esc_link, c->draft, c->len, c->identity, c->reads,
                             c->read_crc, c->id);
        break;
    case ESC_PROG_CMD_LEAVE:
        a = esc_link_leave(&s_esc_link, c->id);
        break;
    case ESC_PROG_CMD_CLEAR:
        a = esc_link_clear(&s_esc_link, c->id);
        break;
    case ESC_PROG_CMD_CLOSE:
        a = esc_link_close(&s_esc_link, c->id);
        break;
    default:
        esc_link_abort(&s_esc_link);
        return;
    }
    s_esc_answer = (uint8_t)a;
    s_esc_answer_id = c->id;
}

/**
 * @brief The GPIO of output slot @p slot in the binding last read.
 * @param slot from 0
 * @return it; PORT_NAME_NO_PIN with no binding read or an empty slot
 */
static uint8_t slot_gpio(unsigned slot)
{
    /* Written by this task alone (panel_poll.c), so read without its lock. */
    const bind_reading_t *r = &s_outputs_read;
    if (r->state != BIND_READ_OK || slot >= (unsigned)LINK_OUT_SLOTS) {
        return PORT_NAME_NO_PIN;
    }
    const uint16_t *s = &r->slots[(size_t)slot * LINK_OS_STRIDE];
    return (s[LINK_OS_DRIVER] == (uint16_t)LINK_DRIVER_NONE
            || s[LINK_OS_PIN] >= 64u) ? PORT_NAME_NO_PIN
                                      : (uint8_t)s[LINK_OS_PIN];
}

/**
 * @brief The alert a pin that did not come back gets: it names the slot or port.
 *        The bank stays SAFE, ARM is refused, and the CLOSE goes again.
 */
static void esc_not_back_alert(void)
{
    uint16_t target = 0u;

    if (esc_link_not_back(&s_esc_link, &target)) {
        char line[UI_ALERT_MAX];
        const unsigned number = (target & 0xFFu) + 1u;

        char name[24];

        if ((target & LINK_EW_TARGET_PORT) != 0u) {
            port_name_bench_port(number, PORT_NAME_NO_PIN, PORT_NAME_SHORT, name,
                                 sizeof(name));
            snprintf(line, sizeof(line), TR(ALERT_ESC_NOT_BACK_PORT), name);
        } else {
            port_name_slot(number, slot_gpio(number - 1u), name, sizeof(name));
            snprintf(line, sizeof(line), TR(ALERT_ESC_NOT_BACK_SLOT), name);
        }
        control_alert(line);
    }
}

/** @brief The last command the node half's full queue lost, 0 none:
 *         answered BUSY in the node feed.  Control task only. */
static uint32_t s_node_refused;

/** @brief The last OPEN whose port was not the one picked any more, 0 none:
 *         answered MOVED whichever board feeds the model.  Control task only. */
static uint32_t s_moved_id;

/**
 * @brief Hand a command to the node half (panel_rio_prog.h) when it is the
 *        node's: an OPEN of a servo node port (ESC_PROG_TARGET_NODE), any
 *        other while panel_rio_prog_esc_routes() says so.  The node half
 *        judges the OPEN's gates; what this task refuses (a stop latched,
 *        an update under way, its bench armed) goes answered BUSY.  A full
 *        queue loses it: it is answered BUSY in the node feed.
 * @param c The command.
 * @return true when the node half took it, or its port moved and it is
 *         answered MOVED here.
 */
static bool esc_node_command(const esc_prog_cmd_t *c)
{
    const bool open = c->kind == ESC_PROG_CMD_OPEN;
    const bool node = open ? (c->target & ESC_PROG_TARGET_NODE) != 0u
                           : panel_rio_prog_esc_routes(false, esc_taken());
    if (open && (node ? (uint8_t)(c->target & 0xFFu) : 0u)
                    != panel_rio_prog_esc_k(false)
        && !esc_prog_cmd_late(c, atomic_load(&s_errors_found),
                              prog_offs_asked())) {
        /* Pressed for another port than the page's pick is now; an error or
         * an OFF since the press is named first. */
        s_moved_id = c->id;
        return true;
    }
    if (!node) {
        return false;
    }
    const bool busy =
        !esc_prog_cmd_allowed(c->kind, arming_stopped(&s_arm))
        || ((open || c->kind == ESC_PROG_CMD_ENTER) && prog_start_refused_upd())
        || (open && outputs_armed(&s_out));
    if (!panel_rio_prog_esc(c, busy)) {
        /* The queue is full: answered BUSY in the node feed, as the
         * model's gate claim is spent. */
        s_node_refused = c->id;
    }
    return true;
}

/*
 * The model's commands, every pass and whatever the link does: a command with no
 * link is answered ESC_LINK_START_DOWN.  A servo node port's go to the node
 * half (esc_node_command()).
 *
 * And STOP.  Every stop this end latches, pressed or the bench's own, is the
 * page's STOP operation: with ARM refused from OPEN on no disarm reaches a
 * session.  After the commands, so a command queued before the stop is dropped by
 * it.
 */
__attribute__((noinline)) void esc_commands(void)
{
    static esc_prog_cmd_t cmd;

    while (xQueueReceive(s_esc_q, &cmd, 0) == pdTRUE) {
        if (cmd.kind != ESC_PROG_CMD_ABORT
            && !esc_prog_gate_claim(&s_esc_gate, cmd.id)) {
            /* Given up by the model while it waited here. */
            continue;
        }
        if (!esc_node_command(&cmd)) {
            esc_command(&cmd);
        }
    }
    esc_link_stop_follow(&s_esc_link, arming_stop_count(&s_arm));
    /* An error or an OFF ends an OPEN or an ENTER the page has not taken. */
    static prog_cuts_t cuts;
    if (prog_cuts_moved(&cuts)) {
        esc_link_error(&s_esc_link);
    }
}

/**
 * @brief One exchange of the pages, as esc_link_xchg_fn.
 * @param ctx  Unused.
 * @param x    The exchange.
 * @param regs Receives a read's registers.
 * @return ESC_LINK_ACK, a NACK's reason, or ESC_LINK_NO_ANSWER.
 */
static int esc_xchg(void *ctx, const esc_link_xfer_t *x, uint16_t *regs)
{
    link_msg_t reply = { 0 };
    const bool answered =
        x->write ? write_regs(&s_host, x->page, x->off, x->n, x->regs, &reply)
                 : read_regs(&s_host, x->page, x->off, x->n, &reply);

    (void)ctx;
    if (!answered) {
        return ESC_LINK_NO_ANSWER;
    }
    if (reply.op == LINK_OP_NACK) {
        return (int)reply.regs[0];
    }
    if (!x->write) {
        if (reply.op != LINK_OP_DATA || reply.count < x->n) {
            return ESC_LINK_NO_ANSWER;
        }
        memcpy(regs, reply.regs, (size_t)x->n * sizeof(regs[0]));
    }
    return ESC_LINK_ACK;
}

/**
 * @brief The alert a pin on a servo node port that did not come back gets.
 */
static void esc_node_not_back_alert(void)
{
    static uint32_t seen;   /* control task only */
    uint8_t k = 0u;
    const uint32_t n = panel_rio_prog_not_back(false, &k);

    if (n != seen) {
        char line[UI_ALERT_MAX];

        seen = n;
        snprintf(line, sizeof(line), TR(ALERT_ESC_NOT_BACK_NODE), (unsigned)k);
        control_alert(line);
    }
}

__attribute__((noinline)) void esc_pass(bool link_up)
{
    if (link_up) {
        (void)esc_link_service(&s_esc_link, now_ms(), esc_xchg, NULL);
    }
    esc_not_back_alert();
    esc_node_not_back_alert();
}

bool esc_taken(void)
{
    esc_link_readout_t rd;

    esc_link_readout(&s_esc_link, &rd);
    return esc_prog_port_taken(&rd);
}

int esc_taken_port(void)
{
    esc_link_readout_t rd;

    esc_link_readout(&s_esc_link, &rd);
    return esc_prog_taken_port(&rd);
}

uint32_t esc_faults(void)
{
    return esc_link_faults(&s_esc_link);
}

/** @brief The node half's publication, as this task last took it.  Off the
 *         stack. */
static rio_esc_pub_t s_node_pub;
/** @brief The node half's ESC wire outcomes counted into s_esc_outcomes. */
static uint32_t      s_node_seen;

__attribute__((noinline)) void esc_publish(esc_prog_feed_t *f)
{
    esc_link_outcome_t o;

    if (esc_link_outcome(&s_esc_link, &o)) {
        s_esc_outcome = o;
        ++s_esc_outcomes;
    }
    /* The node half's outcomes count on in the same counter, so a target
     * moved between the two shows the model no outcome it did not get. */
    const bool node = panel_rio_prog_esc_routes(false, esc_taken());
    panel_rio_prog_esc_pub(&s_node_pub);
    if (s_node_pub.esc_outcomes != s_node_seen) {
        s_node_seen = s_node_pub.esc_outcomes;
        if (node) {
            s_esc_outcome = s_node_pub.esc_outcome;
            ++s_esc_outcomes;
        }
    }
    f->now_ms = now_ms();
    f->stopped = arming_stopped(&s_arm);
    if (node) {
        /* A servo node port: the node's page, the panel's bench and the
         * node's. */
        rio_esc_esc_feed(&s_node_pub, f);
        rio_esc_esc_refusal(f, s_node_refused);
        rio_esc_esc_answer(f, s_moved_id, (uint8_t)ESC_LINK_START_MOVED);
        f->outcomes = s_esc_outcomes;
        f->outcome = s_esc_outcome;
        f->armed = outputs_armed(&s_out) || panel_rio_prog_node_armed();
        return;
    }
    esc_link_readout(&s_esc_link, &f->rd);
    f->image = *esc_link_image(&s_esc_link);
    f->answer_id = s_esc_answer_id;
    f->answer = s_esc_answer;
    rio_esc_esc_answer(f, s_moved_id, (uint8_t)ESC_LINK_START_MOVED);
    f->outcomes = s_esc_outcomes;
    f->outcome = s_esc_outcome;
    f->armed = outputs_armed(&s_out);
}
