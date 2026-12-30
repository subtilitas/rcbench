/**
 * @file
 * @brief The control task's half of the RECEIVER screen: the RX_CTL and
 *        RX_DATA pages' link module (rx_link.h), the screen's ask, a stop,
 *        and what the screen is fed; and the RX_PASS page's module
 *        (rx_pass_link.h), which holds the line for the pass-through of the
 *        receiver's channels to the PWM outputs.
 *
 * The RECEIVER screen (analyser_screen.h) posts what it asks with
 * rx_want_post(): the line open on a port with a bus, or closed.  rx_pass()
 * runs every pass of the control task, 5ms, and hands the ask to the link
 * module, which makes at most RX_LINK_PASS_MAX exchanges and reads at most
 * RX_LINK_DRAIN_MAX blocks; a stop applied during that drain ends it.  Every
 * stop this end latches is the page's STOP operation.  The page holds no ARM
 * and no supply: the bench arms and drives its other outputs while it
 * listens.
 * While the pass-through is asked for or runs, its port and bus are the line's
 * ask and the screen's is not: leaving the RECEIVER screen does not close the
 * line under a running pass-through.
 * rx_publish() fills the screen's feed under the snapshot's lock.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdatomic.h>
#include <string.h>

#include "analyser_pass.h"
#include "analyser_screen.h"
#include "arming.h"
#include "link_host.h"
#include "link_page_ids.h"
#include "link_pages_rx.h"
#include "outputs.h"
#include "panel.h"
#include "panel_arm.h"
#include "panel_bench.h"
#include "panel_control_settings.h"
#include "panel_link.h"
#include "panel_rx.h"
#include "panel_supply.h"
#include "rx_auto.h"
#include "rx_cancel.h"
#include "rx_link.h"
#include "rx_pass_link.h"
#include "rx_pass_map.h"
#include "rxbus_set.h"
#include "start_clear.h"

/** @brief The receiver pages' module (4.51).  Control task only. */
static rx_link_t s_rx_link;

/** @brief The RX_PASS page's module (4.55).  Control task only. */
static rx_pass_link_t s_rxp_link;

/** @brief The bus search the ask AUTO runs. */
static rx_auto_t    s_rx_auto;
/** @brief The decoders the module feeds, one for each bus. */
static rxbus_set_t  s_rx_set;
/** @brief The stop count as last seen, for the edge. */
static uint32_t     s_rx_stops;
/** @brief The link as last seen, for the edge. */
static bool         s_rx_up;
/** @brief The IOmcu answered its identity read: the minor, 0 for none.
 *         Written by the polling task, taken by the control task. */
static atomic_uint s_rx_minor;
/** @brief Its capability bitmap, with the minor. */
static atomic_uint s_rx_caps;

/**
 * @brief The panel's count of STOPs, for the pass-through's module.
 * @return arming_stop_count(), which only grows until it wraps at 2^32
 */
static uint32_t stops_now(void)
{
    return arming_stop_count(&s_arm);
}

/** @brief The stop count when this pass's drain of RX_DATA began. */
static uint32_t s_drain_stops;

/**
 * @brief The drain's halt hook: a stop or a disarm applied inside the
 *        drain's exchanges (control_pump() runs between the two reads of a
 *        block) ends it after the block in hand, so the pass reaches the
 *        stop's own exchanges without waiting for more blocks.  Asked
 *        between the reads of RX_FRAME and RX_FRAW too: the second is
 *        skipped.
 * @param ctx Unused.
 * @return true when the drain ends here.
 */
static bool drain_halt(void *ctx)
{
    (void)ctx;
    return arming_stop_count(&s_arm) != s_drain_stops
           || panel_disarm_pending();
}

void rx_init(void)
{
    rxbus_set_init(&s_rx_set);
    rx_auto_init(&s_rx_auto);
    rx_link_init(&s_rx_link, rxbus_set_get(&s_rx_set, RXBUS_SBUS));
    rx_link_set_halt(&s_rx_link, drain_halt, NULL);
    rx_pass_link_init(&s_rxp_link);
    rx_pass_link_set_stop_source(&s_rxp_link, stops_now);
    (void)rx_pass_link_rebound(&s_rxp_link);    /* no binding is read yet */
    s_rx_stops = arming_stop_count(&s_arm);
    s_rx_up = false;
}

void rx_came_up(uint16_t minor, uint16_t caps)
{
    atomic_store(&s_rx_caps, caps);
    atomic_store(&s_rx_minor, minor);
}

/**
 * @brief One exchange of the pages, as rx_link_xchg_fn.
 * @param ctx  Unused.
 * @param x    The exchange.
 * @param regs Receives a read's registers.
 * @return RX_LINK_ACK, a NACK's reason, or RX_LINK_NO_ANSWER.
 */
static int rx_xchg(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    link_msg_t reply = { 0 };
    const bool answered =
        x->write ? write_regs(&s_host, x->page, x->off, x->n, x->regs, &reply)
                 : read_regs(&s_host, x->page, x->off, x->n, &reply);

    (void)ctx;
    if (!answered) {
        return RX_LINK_NO_ANSWER;
    }
    if (reply.op == LINK_OP_NACK) {
        return (int)reply.regs[0];
    }
    if (!x->write) {
        if (reply.op != LINK_OP_DATA || reply.count < x->n) {
            return RX_LINK_NO_ANSWER;
        }
        memcpy(regs, reply.regs, (size_t)x->n * sizeof(regs[0]));
    }
    return RX_LINK_ACK;
}

/** @brief An ON was taken this pass: one ask of the user to the line.
 *         Control task only. */
static bool s_fresh_on;
/** @brief The stop count the pending ON was accepted under. */
static uint32_t s_fresh_gen;
/** @brief The errors counted when an ON was last looked at for one. */
static uint32_t s_on_errors;
/** @brief The panel's stop edge, for rx_pass() to carry to the line after the
 *         pass's asks.  Control task only. */
static bool s_stop_edge;

/**
 * @brief One register of the control page, as start_clear_send_t.
 * @param ctx   The link_msg_t that takes the answer.
 * @param reg   The register.
 * @param value Its value.
 * @return true when the IOmcu acknowledged.
 */
static bool send_clear(void *ctx, uint8_t reg, uint16_t value)
{
    link_msg_t *reply = (link_msg_t *)ctx;

    return write_regs(&s_host, LINK_PAGE_CONTROL, reg, 1u, &value, reply)
           && reply->op == LINK_OP_ACK;
}

/* Here, with the pass-through's module: no CLEAR goes past its ask. */
bool control_clear_failsafe(link_msg_t *reply)
{
    return start_clear_write(&s_rxp_link, send_clear, reply);
}

__attribute__((noinline)) void rx_urgent(bool link_up)
{
    const uint16_t minor = (uint16_t)atomic_exchange(&s_rx_minor, 0u);
    const uint32_t stops = arming_stop_count(&s_arm);

    if (minor != 0u) {
        const uint16_t caps = (uint16_t)atomic_load(&s_rx_caps);
        rx_link_came_up(&s_rx_link, minor, caps);
        rx_pass_link_came_up(&s_rxp_link, minor, caps);
    }
    if (s_rx_up && !link_up) {
        rx_link_lost(&s_rx_link);
        rx_pass_link_lost(&s_rxp_link);
    }
    s_rx_up = link_up;
    {
        uint8_t cport = 0u;
        uint8_t cbus = 0u;
        uint16_t map[LINK_RP_CHANNELS];
        const unsigned cmd = rx_pass_cmd_poll(&cport, &cbus);

        rx_pass_link_take(&s_rxp_link, map);
        /* Before the ask, so an ON takes the scale shown now, and a change
         * since the ON ends it before anything else of the pass. */
        rx_pass_link_set_scale(&s_rxp_link,
                               control_settings()->sbus_in);
        rx_pass_link_ask(&s_rxp_link, cmd, cport, cbus, map,
                         rx_pass_ends_poll(), now_ms());
        if (cmd == 1u && rx_pass_link_wants_line(&s_rxp_link)) {
            s_fresh_on = true;
            s_fresh_gen = arming_stop_count(&s_arm);
        }
    }
    /* A stop wins over anything queued before it or with it: it is applied
     * after this pass's commands are consumed, so an ON taken in the same
     * pass does not survive it. */
    if (stops != s_rx_stops) {
        s_rx_stops = stops;
        s_stop_edge = true;
        rx_cancel_end();    /* a stop ends every RECEIVER ARM posted so far */
        s_fresh_on = false;     /* an ON taken with it is no ask any more */
        rx_pass_link_stop(&s_rxp_link);
    }
    /* OFF acts on the press: its ENABLE 0 is the first exchange of the pass,
     * before the line's status reads and every other page's exchange.  The
     * panel's own stop edge ends the ask the same way. */
    if (link_up) {
        (void)rx_pass_link_urgent(&s_rxp_link, now_ms(), rx_xchg, NULL);
    }
}

__attribute__((noinline)) void rx_pass(bool link_up)
{
    bool open = false;
    bool restart = false;
    uint8_t port = 0u;
    uint8_t bus = 0u;

    /* A STOP the command drain took since an ON was accepted ends that ON
     * and its ask for the line here, wherever the stop edge was sampled. */
    (void)rx_pass_link_check_stop(&s_rxp_link);
    /* An error ends an ON that waits for its line, as a stop does. */
    if (s_on_errors != atomic_load(&s_errors_found)) {
        s_on_errors = atomic_load(&s_errors_found);
        s_fresh_on = false;
        rx_pass_link_error(&s_rxp_link);
    }
    if (s_fresh_on && s_fresh_gen != arming_stop_count(&s_arm)) {
        s_fresh_on = false;
    }
    /* The user's asks first, then the search, then a stop: a stop that
     * arrives with a choice or a tap in the same pass leaves the line parked. */
    rx_want_poll(&open, &port, &bus, &restart);
    if (rx_want_choice_poll()) {
        rx_auto_choice(&s_rx_auto, &s_rx_link);
    } else if (s_fresh_on) {
        /* An ON is an ask of the user, like a pick: one token to the line,
         * and a park ends; the bus AUTO has found stays found.  The line is
         * never closed and opened by this module. */
        rx_link_resume(&s_rx_link);
    }
    s_fresh_on = false;
    if (restart) {
        rx_link_restart(&s_rx_link);
    }
    /* The S.BUS scale is a setting of the RECEIVER screen; it applies from
     * the next frame. */
    rxbus_set_sbus_scale(&s_rx_set, control_settings()->sbus_in);
    /* A chosen bus is opened as it is, and one the panel has no decoder for
     * opens S.BUS; AUTO runs the search over the link module. */
    if (rx_pass_link_wants_line(&s_rxp_link)) {
        /* The pass-through's ask comes before the screen's: it holds the
         * line it runs on, on a bus it names. */
        rx_auto_pass_on(&s_rx_auto, &s_rx_link, &s_rx_set, bus,
                        s_rxp_link.port, s_rxp_link.bus);
    } else {
        rx_auto_pass(&s_rx_auto, &s_rx_link, &s_rx_set, open, port, bus,
                     now_ms());
    }
    if (s_stop_edge) {
        s_stop_edge = false;
        rx_link_stop(&s_rx_link);
    }
    /* The panel's own state, link or no link: a link lost while ARMED must
     * not leave the screens locked after the panel is SAFE. */
    rx_pass_link_set_armed(&s_rxp_link, outputs_armed(&s_out));
    rx_pass_link_set_owner(&s_rxp_link,
                           arming_owner(&s_arm) == ARMING_OWNER_RECEIVER);
    if (link_up) {
        s_drain_stops = arming_stop_count(&s_arm);
        (void)rx_link_service(&s_rx_link, now_ms(), rx_xchg, NULL);
        (void)rx_pass_link_service(
            &s_rxp_link, now_ms(), !outputs_armed(&s_out),
            rx_link_running(&s_rx_link, s_rxp_link.port, s_rxp_link.bus),
            rx_xchg, NULL);
    }
}

bool rx_pass_servo_block(void)
{
    return rx_pass_link_servo_block(&s_rxp_link);
}

bool rx_pass_unconfirmed(void)
{
    return rx_pass_link_unconfirmed(&s_rxp_link);
}

uint32_t rx_pass_rebound(void)
{
    return rx_pass_link_rebound(&s_rxp_link);
}

bool rx_pass_arm_ok(void)
{
    return rx_pass_link_arm_ok(&s_rxp_link);
}

void rx_publish(rx_link_feed_t *f, rx_pass_feed_t *p)
{
    rx_link_feed(&s_rx_link, now_ms(), f);
    f->auto_state = rx_auto_state(&s_rx_auto);
    rx_pass_link_feed(&s_rxp_link, p);
}

void rx_ui_service(void)
{
    static rx_link_feed_t feed;
    static rx_pass_feed_t pass;

    snap_lock();
    feed = s_snap.rx;
    pass = s_snap.rxp;
    snap_unlock();
    analyser_screen_feed(&feed);
    rxp_ui_feed(&pass);
    rxp_ui_line(&feed, now_ms());
    {
        /* An ARM of the RECEIVER screen is followed whichever screen is
         * shown. */
        static uint32_t last_ms;
        const uint32_t t = now_ms();

        analyser_pass_watch_idle((float)(uint32_t)(t - last_ms) / 1000.0f);
        last_ms = t;
    }
}
