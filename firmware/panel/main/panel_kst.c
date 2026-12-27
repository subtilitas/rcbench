/**
 * @file
 * @brief The control task's half of the programmer for KST and Chaservo servos:
 *        the KST page's link module (kst_link.h), the commands of the
 *        programmer's model and what the model is fed.
 *
 * KST and Chaservo are names or trademarks of their owners; they are used here
 * only to say which servos this module works with.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdatomic.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "arming.h"
#include "kst_link.h"
#include "kst_prog.h"
#include "link_host.h"
#include "link_msg.h"
#include "link_pages_kst.h"
#include "link_pages_prog.h"
#include "outputs.h"
#include "panel_bench.h"
#include "panel_control_settings.h"
#include "panel_kst.h"
#include "panel_link.h"
#include "panel_rio_prog.h"
#include "panel_services.h"
#include "panel_supply.h"
#include "panel_time.h"
#include "prog_link.h"
#include "prog_supply_link.h"
#include "servo_node_target.h"
#include "storage.h"

/*
 * The page of the programmer for KST and Chaservo servos, KST (4.12); see
 * kst_link_service().  Control task only.
 *
 * The programmer's model (kst_prog.h) runs in the render loop.  It hands
 * its commands over through s_kst_q and reads what became of them in the
 * snapshot: the number of the last command carried out with what
 * kst_link_start() said, and a count of the outcomes handed out with the
 * last of them.
 *
 * kst_commands(), kst_link_service() and kst_publish() are kept out of
 * line.  Inlined, their locals widen control_task()'s frame by 448 bytes,
 * and the task's deepest path, a report from inside an exchange, starts in
 * that frame.
 */
kst_link_t s_kst_link;

/** @brief The id of the last command the KST page answered. */
static uint32_t           s_kst_answer_id;
/** @brief The answer to the last ENTER or LEAVE of the KST page. */
static kst_link_start_t   s_kst_answer;
/** @brief The last CONNECT whose port moved since its press, 0 none: answered
 *         MOVED whichever board feeds the model. */
static uint32_t           s_kst_moved_id;
/** @brief The session started last runs on the bench's IOmcu and holds its
 *         port: what follows is the bench's. */
static bool               s_kst_local;
/** @brief Session outcomes counted, as kst_publish() hands them over. */
static uint32_t           s_kst_outcomes;
static kst_link_outcome_t s_kst_outcome;  /**< The latest session outcome. */
static uint32_t           s_kst_stops;    /**< stops an abort was sent for */

/* What app_main and the control task share of a START in the queue: the
 * model offers its pass, kst_commands() claims it, and a START the model
 * gave up is dropped there (kst_prog.h). */
kst_prog_gate_t s_kst_gate;

bool kst_taken(void)
{
    kst_link_readout_t rd;

    kst_link_readout(&s_kst_link, &rd);
    return kst_prog_port_taken(&rd);
}

int kst_taken_port(void)
{
    kst_link_readout_t rd;

    kst_link_readout(&s_kst_link, &rd);
    return (int)rd.port_no;
}

uint32_t kst_faults(void)
{
    return kst_link_faults(&s_kst_link);
}

void kst_pass(bool link_up)
{
    /* KST's exchange is one of the polls': poll_bench() calls
     * kst_link_service() at their rate, and only with the link up. */
    (void)link_up;
}

/** @brief A new error or OFF ends a session's start the page has not taken
 *         (kst_link_error()).  Control task only. */
static void kst_cuts_follow(void)
{
    static prog_cuts_t cuts;
    if (prog_cuts_moved(&cuts)) {
        kst_link_error(&s_kst_link);
    }
}

bool prog_order_moved(const order_target_t *asked)
{
    /* The target last published, not the one of this pass: a CONNECT after a
     * quick pick is not refused. */
    const order_target_t now =
        servo_order_bench(control_servo_target(), &s_prog_link);
    return order_target_moved(asked, &now);
}

/**
 * @brief The programmer's commands, every pass and whatever the link does: a
 * command with no link is answered KST_LINK_START_DOWN, and the model says
 * so.  An ENTER or a REBOOT on an armed bench is answered BUSY and not
 * sent.
 *
 * A session's start goes to the port it was pressed for or is answered MOVED
 * (prog_order_moved()); what follows goes to the board of the session.
 *
 * And STOP.  Every stop this end latches, pressed or the bench's own, ends
 * an operation: kst_link_abort() drops a command not sent yet, sends no
 * command again that went without an answer, and sends ABORT for one the
 * IOmcu runs.  After the commands, so a start queued before the stop
 * is dropped by it.
 *
 * And an error, and an OFF of a supply asked at the panel.  A session's start
 * asked before one is answered ERROR, and one on its way to the page is
 * dropped (kst_prog_cmd_late(), kst_link_error()): it would switch the
 * supply on after the OFF.
 */
__attribute__((noinline)) void kst_commands(void)
{
    kst_prog_cmd_t cmd;
    s_kst_local = s_kst_local && kst_taken();
    while (xQueueReceive(s_kst_q, &cmd, 0) == pdTRUE) {
        if (cmd.kind == KST_PROG_CMD_START
            && !kst_prog_gate_claim(&s_kst_gate, cmd.id)) {
            /* Given up by the model while it waited here: not carried
             * out and not answered. */
            continue;
        }
        const bool takes = cmd.kind == KST_PROG_CMD_START
                           && (cmd.req.op == LINK_KST_OP_ENTER
                               || cmd.req.op == LINK_KST_OP_REBOOT);
        const bool session = cmd.kind == KST_PROG_CMD_START
                             && cmd.req.session;
        /* An error or an OFF since the press is named before the port. */
        if (session && prog_order_moved(&cmd.at)
            && !kst_prog_cmd_late(&cmd, atomic_load(&s_errors_found),
                                  prog_offs_asked())) {
            s_kst_moved_id = cmd.id;
            continue;
        }
        if (session ? cmd.at.node != 0u : panel_rio_prog_routes(s_kst_local)) {
            /* A servo node port: the node half on the `rio` task takes it,
             * with its own gates (rio_prog.h). */
            const bool c6 = takes && prog_start_refused_upd();
            /* A full queue loses it: the model gives it up unanswered. */
            (void)panel_rio_prog_kst(&cmd, c6);
        } else if (cmd.kind == KST_PROG_CMD_START) {
            /* No port is taken on an armed bench: nothing is sent.  A
             * REBOOT is the CONNECT that switches the supply off first. */
            const bool c6 = takes && prog_start_refused_upd();
            const bool late =
                kst_prog_cmd_late(&cmd, atomic_load(&s_errors_found),
                                  prog_offs_asked());
            s_kst_answer    = late ? KST_LINK_START_ERROR
                              : ((takes && outputs_armed(&s_out)) || c6)
                                  ? KST_LINK_START_BUSY
                                  : kst_link_start(&s_kst_link, &cmd.req);
            s_kst_answer_id = cmd.id;
            s_kst_local = s_kst_local
                          || (session && s_kst_answer == KST_LINK_START_OK);
        } else if (cmd.kind == KST_PROG_CMD_FETCH) {
            (void)kst_link_fetch(&s_kst_link);
        } else {
            kst_link_abort(&s_kst_link);
        }
    }
    const uint32_t stops = arming_stop_count(&s_arm);
    if (stops != s_kst_stops) {
        s_kst_stops = stops;
        kst_link_abort(&s_kst_link);
    }
    kst_cuts_follow();
    /* The node half aborts both of its modules on each new stop. */
    panel_rio_prog_rx((uint8_t)atomic_load(&s_hitec_rx_want));
    panel_rio_prog_bench(stops,
                         arming_stopped(&s_arm)
                             || arming_touch_dead(&s_arm, now_ms()),
                         outputs_armed(&s_out));
    prog_hold_look();
}

/*
 * The programmer's page: status read every KST_LINK_POLL_MS (50ms) while
 * an operation runs and every KST_LINK_IDLE_MS (500ms) otherwise, a
 * request's staged registers and command written, the results and the
 * images read (kst_link.h).  From poll_bench(), at most 4 exchanges a pass;
 * an IOmcu older than 4.12 is sent nothing.
 */
__attribute__((noinline)) void kst_link_service(void)
{
    for (int k = 0; k < 4; ++k) {
        kst_link_xfer_t x;
        /* An error or an OFF since kst_commands(), by a pump of this pass or of
         * the exchange before: the supply's OFF went or goes now, no port
         * holds it, and an ENTER after it would switch it on. */
        kst_cuts_follow();
        if (!kst_link_next(&s_kst_link, now_ms(), &x)) {
            break;
        }
        link_msg_t reply = { 0 };
        const bool answered =
            x.write ? write_regs(&s_host, x.page, x.off, x.n, x.regs, &reply)
                    : read_regs(&s_host, x.page, x.off, x.n, &reply);
        int result = KST_LINK_NO_ANSWER;
        if (answered) {
            result = (reply.op == LINK_OP_NACK) ? (int)reply.regs[0]
                                                : KST_LINK_ACK;
        }
        kst_link_done(&s_kst_link, result,
                      (answered && reply.op == LINK_OP_DATA) ? reply.regs
                                                             : NULL);
        if (result == KST_LINK_NO_ANSWER) {
            break;
        }
    }
}

/** @brief The node half's publication, as the control task last took it.
 *         Control task only: off its stack. */
static rio_prog_pub_t s_node_pub;
/** @brief The node half's KST outcomes counted into s_kst_outcomes. */
static uint32_t       s_node_kst_seen;

/**
 * @brief The feed of a session on a servo node port, behind
 *        rio_prog_kst_begin(): the panel's bench, and no supply reading (the node's rail is the
 *        SERVO NODE screen's).
 * @param f the feed
 */
static __attribute__((noinline)) void kst_publish_node(kst_prog_feed_t *f)
{
    f->outcomes   = s_kst_outcomes;
    f->outcome    = s_kst_outcome;
    f->now_ms     = now_ms();
    f->stopped    = arming_stopped(&s_arm);
    f->armed      = outputs_armed(&s_out) || panel_rio_prog_node_armed();
    f->card       = storage_mounted();
    f->card_state = (uint8_t)storage_card_state();
}

/**
 * @brief What the programmer's model is fed, as it stands: the PD mini's
 *        output, its set voltage and its current limit where it is the
 *        supply, answers and is on; on a servo node port, the node's page
 *        (kst_publish_node()).  Under the snapshot's lock.
 * @param f the feed
 */
__attribute__((noinline)) void kst_publish(kst_prog_feed_t *f)
{
    kst_link_outcome_t o;
    if (kst_link_outcome(&s_kst_link, &o)) {
        s_kst_outcome = o;
        /* A fault is counted by the module (kst_link_faults()): an error
         * taken by prog_faults_follow() in the next pump. */
        ++s_kst_outcomes;
    }
    /* The node half's outcomes count on in the same counter, so a target
     * moved between the two shows the model no outcome it did not get. */
    const bool node = panel_rio_prog_routes(s_kst_local);
    panel_rio_prog_pub(&s_node_pub);
    if (s_node_pub.kst_outcomes != s_node_kst_seen) {
        s_node_kst_seen = s_node_pub.kst_outcomes;
        if (node) {
            s_kst_outcome = s_node_pub.kst_outcome;
            ++s_kst_outcomes;
        }
    }
    rio_prog_kst_begin(node ? &s_node_pub : NULL, f);
    if (node) {
        kst_publish_node(f);
        rio_prog_kst_answer(f, s_kst_moved_id, (uint8_t)KST_LINK_START_MOVED);
        return;
    }
    f->now_ms = now_ms();
    kst_link_readout(&s_kst_link, &f->rd);
    f->have_image  = kst_link_image(&s_kst_link, &f->image);
    f->have_backup = kst_link_backup(&s_kst_link, &f->backup);
    f->answer_id   = s_kst_answer_id;
    f->answer      = s_kst_answer;
    /* A CONNECT the node half refused as the target came back here, and one
     * refused before either. */
    rio_prog_kst_answer(f, s_node_pub.kst_answer_id, s_node_pub.kst_answer);
    rio_prog_kst_answer(f, s_kst_moved_id, (uint8_t)KST_LINK_START_MOVED);
    f->outcomes    = s_kst_outcomes;
    f->outcome     = s_kst_outcome;
    f->stopped     = arming_stopped(&s_arm);
    f->armed       = outputs_armed(&s_out);
    f->card        = storage_mounted();
    f->card_state  = (uint8_t)storage_card_state();
    f->target      = prog_link_target(&s_prog_link);
    /* The pin of each programming port, for the journal of a write. */
    f->port_pin_known = 0u;
    for (uint8_t port = 0; port < LINK_PG_PORTS_MAX; ++port) {
        const uint8_t pin = prog_link_pin(&s_prog_link, port);
        f->port_pin[port] = pin;
        if (pin != PROG_LINK_NO_PIN) {
            f->port_pin_known |= (uint8_t)(1u << port);
        }
    }
    /* The PD mini's output while it is the supply, answers and is on.  On
     * a board with the ports' own supply the PD mini feeds the servo rails
     * only, and the ports' 5V has no reading: none. */
    f->supply_read = s_supply_is_real && s_supply.online && s_supply.output
                     && !atomic_load(&s_psup_owns);
    f->fixed_on    = atomic_load(&s_psup_owns)
                     && prog_supply_link_state(&s_psup_link) == PROG_SUPPLY_ON;
    f->out_mv      = 0u;
    f->out_ma      = 0u;
    f->set_mv      = 0u;
    f->set_ma      = 0u;
    if (f->supply_read) {
        const float set = s_supply.set_v * 1000.0f + 0.5f;
        const float lim = s_supply.set_i * 1000.0f + 0.5f;

        f->set_mv = set <= 0.0f ? 0u
                  : set >= 65535.0f ? 65535u : (uint16_t)set;
        f->set_ma = lim <= 0.0f ? 0u
                  : lim >= 65535.0f ? 65535u : (uint16_t)lim;
        const float mv = s_supply.v * 1000.0f + 0.5f;
        const float ma = s_supply.i * 1000.0f + 0.5f;
        f->out_mv = mv <= 0.0f ? 0u : mv >= 65535.0f ? 65535u : (uint16_t)mv;
        f->out_ma = ma <= 0.0f ? 0u : ma >= 65535.0f ? 65535u : (uint16_t)ma;
    }
}
