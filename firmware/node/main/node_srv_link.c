/**
 * @file node_srv_link.c
 * @brief The servo node's `srv` task: the UART link host to the Core2350B
 *        (the IOmcu of board 3), its poll, and the pump that runs the
 *        policy and the heartbeat between and during exchanges.
 *
 * The UART is UART0 on IO43 (TX) and IO44 (RX), LINK_UART_BAUD (1Mbaud)
 * 8N1.  Each link frame travels COBS-framed with a CRC-16 (link_uart.h);
 * the requests and their repeat are link_host.c's, as on the panel's CAN
 * (Controller Area Network) link: one request in flight, its repeat after
 * LINK_HOST_RETRY_MS (50ms), given up after LINK_HOST_TIMEOUT_MS (1000ms).
 * The ESP32-S3 ROM's boot messages at 115,200 baud on the same TX pin reach
 * the Core2350B as bad frames, which its framing drops and counts.
 *
 * Board 4 (the rsn9 carrier) has a rail controller that asks the display,
 * through POWER's HB_PAUSE, to pause the heartbeat for its test F8 (rsn9
 * integration notes 10.1, 10.2).  POWER is read every
 * NODE_SRV_POWER_FAST_MS from such a board, and the pump holds IO21 low for the pause asked, 500ms at most, once per new
 * request (node_srv_pause_take()).
 *
 * The screen's pages (PASS, PASS_STAT, CHANNELS, BENCH, OUTPUTS, CHAN_CFG
 * and their HI halves) are read into the view as node_srv_poll.h's table
 * says; the rows a board does not serve, and BENCH without a throttle
 * bound, stay switched off (apply_rows()).
 *
 * The screen's switch (node_srv_post_power()) is node_srv_pw.c's
 * sequence over this task's link: an OFF is carried to the pump in an
 * atomic, owed from there, written as NODE_SRV_X_PW_OFF and repeated until
 * answered, giving way to the all-off writes and CONTROL; every read
 * gives way to it.  An ON is judged by node_srv_pol_power_on() when the
 * pump takes it, at every pump while it waits (dropped when the gate
 * closes) and while it is sent (NODE_SRV_X_POWER, sent once, given up by
 * an OFF).  POWER and SUPPLY are read again after each write.
 *
 * The panel's operations (node_srv_post_*()) reach the pump through
 * node_srv_evq.c's queue and counts, in node_srv_pump.c's order: a STOP or
 * a SAFE before every operation posted before it, which is dropped when it
 * arms or switches on.
 *
 * The central's channel stream and operations are node_srv_chan.c's: the
 * pump hands it the link's state (node_srv_chan_pump()), and the task gives
 * it a turn after the screen's switch (node_srv_chan_work()); its writes go
 * through node_srv_link_write() and give way as the poll's reads do.
 *
 * Order of work in each pass of the task: the pump; the all-off writes
 * while owed; CONTROL when owed now; the screen's OFF while owed;
 * IDENTITY after a link-up; CLEAR and the arming frame when due; the
 * screen's ON; the PD mini's wait when it writes; the central's channel
 * operations; its CMD; one frame of a tunnel batch (node_srv_tunq.h);
 * one subscription's read (node_srv_subq.h); then the poll's next row.  CONTROL's row, when due, goes before the
 * channel operations and the tunnel frame.  An exchange in flight when the all-off
 * writes become owed is given up at the next pump, so they follow a STOP
 * within one pump (1ms) and one exchange's wire time.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"
#include "node_srv.h"
#include "node_srv_bind.h"
#include "node_srv_bsec.h"
#include "node_srv_frame.h"
#include "node_srv_grant.h"
#include "node_srv_poll.h"
#include "node_srv_pump.h"
#include "node_srv_pw.h"
#include "node_srv_stream.h"
#include "node_srv_rst.h"
#include "node_srv_chan.h"
#include "node_srv_evq.h"
#include "node_srv_tunq.h"
#include "node_srv_subq.h"
#include "node_srv_stallq.h"
#include "node_srv_thr.h"

#include <stdatomic.h>
#include <string.h>

#include "driver/uart.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "heartbeat.h"
#include "link_can.h"
#include "link_host.h"
#include "link_port.h"
#include "link_uart.h"
#include "link_uart_dev.h"
#include "mstime.h"

/** @brief The UART to the Core2350B. */
#define SRV_UART UART_NUM_0
/** @brief The UART driver's receive buffer, bytes: 10ms at 1Mbaud. */
#define SRV_RX_BYTES 1024
/** @brief The console's keep-alive period, ms: the panel's. */
#define SRV_CONSOLE_KA_MS 50u
/** @brief The `srv` task's stack, bytes. */
#define SRV_STACK 4096u
/** @brief The `srv` task's priority: above `ble_tx` (6) and the console. */
#define SRV_PRIO  10u

static atomic_bool     s_console_ka;                /**< the console's keep-alive source */
static portMUX_TYPE    s_view_mux = portMUX_INITIALIZER_UNLOCKED; /**< guards s_view */
static node_srv_view_t s_view;                      /**< the published view */

/* The `srv` task's alone. */
static node_srv_pol_t  s_pol;        /**< the policy */
static nsa_t           s_ask;        /**< the ARM card */
static nsg_t           s_grant;      /**< the run's grant (node_srv_grant.h) */
static node_srv_out_t  s_out;        /**< its last step */
static node_srv_poll_t s_poll;       /**< the schedule */
static link_host_t     s_host;       /**< the link host */
static link_uart_rx_t  s_rx;         /**< the UART frame decoder */
static heartbeat_gen_t s_beat;       /**< the heartbeat's generator */
static bool            s_level;      /**< IO21 as driven */
static node_srv_x_t   s_xkind;      /**< what the exchange in flight writes */
static uint16_t        s_xarm;       /**< the ARM value a CONTROL exchange carries */
static uint16_t        s_xthr;       /**< the THROTTLE a CONTROL exchange carries */
static uint32_t        s_ka_ms;      /**< the console source's last KEEPALIVE */
static uint32_t        s_refused;    /**< frames the framing or the decode dropped */
static uint32_t        s_ident_ms;   /**< when IDENTITY was refused */
static bool            s_ident_wait; /**< IDENTITY waits SRV_IDENT_RETRY_MS from s_ident_ms */
static uint16_t        s_board;      /**< IDENTITY's board */
static uint16_t        s_minor;      /**< IDENTITY's protocol minor */
static node_srv_pause_t s_pause;     /**< F8's heartbeat pause */
static bool            s_power_fast; /**< POWER read every NODE_SRV_POWER_FAST_MS: board 4 */
static nsp_t           s_pw;         /**< the screen's switch (node_srv_pw.h) */
static uint8_t         s_pw_seq;     /**< s_pw's end.seq last put into the view */
static bool            s_noretry;    /**< the exchange is sent once: an ON */
static bool            s_until_on;   /**< s_until holds for the exchange */
static bool          (*s_xlive)(void); /**< a tunnel exchange's batch stands; NULL none */
static uint32_t        s_until;      /**< no retry after this ms: a CMD's deadline */
static uint8_t         s_frame_ev;   /**< NODE_SRV_EV_* since the last RCNODE_T_SRV */
static uint32_t        s_frame_ms;   /**< when the last RCNODE_T_SRV went */
static node_srv_ka_gap_t s_ka_gap;   /**< the KEEPALIVE gaps, for RCNODE_T_SRV_PW */
static node_srv_mark_t s_mark;       /**< the STOPs and SAFEs taken (node_srv_pump.h) */
static nsx_t           s_rst;        /**< RESTART (node_srv_rst.h) */
/** @brief The pause before IDENTITY is asked again after a refusal, ms. */
#define SRV_IDENT_RETRY_MS 500u

/** @brief The ms clock.  @return ms since the start, wrapping. */
static uint32_t now_ms(void)
{
    return (uint32_t)(node_us() / 1000u);
}

/**
 * @brief Put the switch's state into the view: a new end for the screen,
 *        a RAIL ON under way and the PD mini's owner.
 */
static void pw_sync(void)
{
    taskENTER_CRITICAL(&s_view_mux);
    s_view.pw_rail_busy = nsp_rail_busy(&s_pw);
    s_view.pw_sup_mine = s_pw.sup_mine;
    if (s_pw.end.seq != s_pw_seq) {
        s_pw_seq = s_pw.end.seq;
        s_view.pw_result = s_pw.end.result;
        s_view.pw_why = s_pw.end.why;
        s_view.pw_nack = s_pw.end.nack;
        s_view.pw_what = s_pw.end.what;
        ++s_view.pw_seq;
    }
    taskEXIT_CRITICAL(&s_view_mux);
}

void node_srv_link_console_ka(bool on)
{
    atomic_store(&s_console_ka, on);
}

bool node_srv_link_console_ka_on(void)
{
    return atomic_load(&s_console_ka);
}

void node_srv_link_view(node_srv_view_t *out)
{
    taskENTER_CRITICAL(&s_view_mux);
    *out = s_view;
    taskEXIT_CRITICAL(&s_view_mux);
}

void node_srv_link_sum(node_srv_sum_t *out)
{
    taskENTER_CRITICAL(&s_view_mux);
    out->panel = s_view.pol.panel;
    out->arm = s_view.pol.arm;
    out->iomcu_lost = s_view.pol.iomcu_lost;
    out->linked = s_view.linked;
    out->beat = s_view.beat;
    out->faults = s_view.status[LINK_ST_FAULTS];
    out->id_major = s_view.identity[LINK_ID_PROTOCOL_MAJOR];
    out->id_minor = s_view.identity[LINK_ID_PROTOCOL_MINOR];
    out->id_board = s_view.identity[LINK_ID_HARDWARE];
    memcpy(out->power, s_view.power, sizeof out->power);
    out->sp_flags = s_view.supply[LINK_SP_FLAGS];
    out->sp_mv = s_view.supply[LINK_SP_V_MV];
    out->sp_ma = s_view.supply[LINK_SP_I_MA];
    out->exchanges = s_view.exchanges;
    out->unanswered = s_view.unanswered;
    out->nacks = s_view.nacks;
    out->refused = s_view.refused;
    out->preempted = s_view.preempted;
    out->run_pulses = s_view.run_pulses;
    out->beats = s_view.beats;
    taskEXIT_CRITICAL(&s_view_mux);
}

/**
 * @brief The node's state to the panel: one RCNODE_T_SRV on STREAM every
 *        RCNODE_SRV_MS (100ms), with the events collected since the last.
 *        Only this task writes s_view, so it reads it without the lock.
 * @param now The clock.
 */
static void frame_step(uint32_t now)
{
    if (!mstime_elapsed(now, s_frame_ms, RCNODE_SRV_MS)) {
        return;
    }
    s_frame_ms = now;
    node_srv_stream_send(&s_view, &s_frame_ev, s_ka_gap.shown);
}

/**
 * @brief Log an ARM card that closed without its hold.
 * @param closed The card closed.
 * @param why    The reason, for the log.
 * @return RCNODE_SEV_ASK_END when it closed, else 0.
 */
static uint8_t ask_closed(bool closed, const char *why)
{
    if (!closed) {
        return 0u;
    }
    ESP_LOGI(NODE_TAG, "srv: card %u closed without the hold: %s",
             (unsigned)s_ask.seq, why);
    return RCNODE_SEV_ASK_END;
}

/**
 * @brief Log a run grant that ended.
 * @param ended The grant ended.
 * @param why   The reason, for the log.
 */
static void grant_ended(bool ended, const char *why)
{
    if (ended) {
        ESP_LOGI(NODE_TAG, "srv: run grant ended after %u ARMs: %s",
                 (unsigned)s_grant.arms, why);
    }
}

/** @brief Log how an ACCEPT went.  @param r It.  @return RCNODE_SEV_* for the
 *         next frame. */
static uint8_t accept_went(nsg_acc_t r)
{
    if (r == NSG_ACC_CARD) {
        ESP_LOGI(NODE_TAG, "srv: ACCEPT: card %u waits for the hold", (unsigned)s_ask.seq);
    } else if (r == NSG_ACC_TAKEN) {
        ESP_LOGI(NODE_TAG, "srv: ACCEPT: a bond in APP MODE, taken without the card");
    } else if (r == NSG_ACC_REFUSED) {
        ESP_LOGW(NODE_TAG, "srv: ACCEPT refused (%d %s)", (int)s_pol.arm_why,
                 node_srv_arm_why_name(s_pol.arm_why));
        return RCNODE_SEV_ASK_END;
    }
    return 0u;
}

/** @brief A STOP: the latch, the card and the grant.  @param ask_end
 *         Receives RCNODE_SEV_* for the next frame. */
static void pump_stop(uint8_t *ask_end)
{
    node_srv_pol_stop(&s_pol, now_ms());
    *ask_end |= ask_closed(nsa_close(&s_ask, NSA_END_STOP), "STOP");
    grant_ended(nsg_end(&s_grant, NSG_END_STOP), "STOP");
}

/** @brief A SAFE: disarmed, the card closed.  @param ask_end
 *         Receives RCNODE_SEV_* for the next frame. */
static void pump_safe(uint8_t *ask_end)
{
    node_srv_pol_safe(&s_pol);
    *ask_end |= ask_closed(nsa_close(&s_ask, NSA_END_SAFE), "SAFE");
}

/** @brief Log an operation nspm_run() dropped.  @param ev It.
 *  @param why What came after it. */
static void pump_dropped(const srv_ev_t *ev, nspm_late_t why)
{
    ESP_LOGW(NODE_TAG, "srv: operation %u dropped: a %s came after it",
             (unsigned)ev->kind, why == NSPM_STOPPED ? "STOP" : "SAFE");
}

/**
 * @brief An operation of the panel or the screen into the policy, the card
 *        and the switch.
 * @param ask_end Receives RCNODE_SEV_* for the next frame.
 * @param ev      The operation.
 */
static void pump_event(uint8_t *ask_end, const srv_ev_t *ev)
{
    const uint32_t now = now_ms();
    if (nsx_refuses(&s_rst, ev->kind)) {
        ESP_LOGW(NODE_TAG, "srv: operation %u refused: the node is restarting",
                 (unsigned)ev->kind);
        return;
    }
    switch (ev->kind) {
    case EV_RESTART: {
        /* The events before this one moved the policy, the card and
         * the switch: the view takes them before it is judged. */
        taskENTER_CRITICAL(&s_view_mux);
        s_view.pol = s_pol;
        s_view.ask = s_ask;
        taskEXIT_CRITICAL(&s_view_mux);
        pw_sync();
        const nss_rs_t why = nsx_take(&s_rst, &s_view, nsp_busy(&s_pw), now);
        if (why != NSS_RS_OK) {
            ESP_LOGW(NODE_TAG, "srv: RESTART refused: %s", nss_restart_why(why));
            break;
        }
        ESP_LOGW(NODE_TAG, "srv: RESTART taken: the rail and every port off first");
        nsp_post_off(&s_pw, (uint16_t)(NODE_SRV_PW_RAIL | LINK_PW_PORT_ALL));
        break;
    }
    case EV_KA:
        node_srv_pol_keepalive(&s_pol, ev->ms, ev->value != 0u);
        node_srv_ka_gap_take(&s_ka_gap, ev->ms);
        break;
    case EV_ARM: {
        /* A bond at the write and still at the pump, with APP MODE on,
         * arms at once; every other ARM waits for the card's 2s hold.
         * An ARM outside a run never uses the run's grant. */
        bool bonded_now = false;
        bool app_mode = false;
        node_srv_bsec_flags(&bonded_now, &app_mode);
        const bool was_on = s_grant.on;
        node_srv_arm_why_t why = NODE_SRV_ARM_OK;
        const nsg_arm_t r = nsg_arm(&s_grant, &s_ask, &s_pol, ev->value,
                                    ev->addr, ev->bonded && bonded_now,
                                    app_mode, now, &why);
        grant_ended(was_on, "ARM");
        ESP_LOGI(NODE_TAG, "srv: ARM 0x%04X from %02X:%02X:%02X:%02X:%02X:%02X"
                 " (%s, APP MODE %s): %s (%d %s), card %u", (unsigned)ev->value,
                 ev->addr[5], ev->addr[4], ev->addr[3], ev->addr[2], ev->addr[1],
                 ev->addr[0], ev->bonded && bonded_now ? "bonded" : "not bonded",
                 app_mode ? "ON" : "OFF",
                 r == NSG_ARM_CARD ? "the card waits for the hold"
                 : r == NSG_ARM_TAKEN ? "taken without the card" : "refused",
                 (int)why, node_srv_arm_why_name((uint8_t)why), (unsigned)s_ask.seq);
        if (r == NSG_ARM_REFUSED) {
            *ask_end |= RCNODE_SEV_ARM_FAILED;
        }
        break;
    }
    case EV_ACCEPT: {
        /* A bond in APP MODE is accepted at once; any other waits for the
         * 2s hold on the glass.  Neither switches anything on. */
        bool bonded_now = false;
        bool app_mode = false;
        node_srv_bsec_flags(&bonded_now, &app_mode);
        *ask_end |= accept_went(nsg_accept(&s_grant, &s_ask, &s_pol, ev->addr,
                                           ev->bonded && bonded_now && app_mode
                                               && nsw_can_go(&s_view), now));
        break;
    }
    case EV_GRANT: {
        bool bonded_now = false;
        bool app_mode = false;
        node_srv_bsec_flags(&bonded_now, &app_mode);
        const nsg_gone_t gone =
            nsg_go(&s_grant, &s_pol, &ev->go, ev->addr,
                   ev->bonded && bonded_now && app_mode,
                   nsw_go_mv_ok(&s_view, node_srv_link_gate(now), &ev->go), now);
        if (gone != NSG_GO_KEPT) {
            ESP_LOGI(NODE_TAG, "srv: GRANT %u for S%u %s", (unsigned)ev->go.run,
                     (unsigned)ev->go.port,
                     gone == NSG_GO_TAKEN ? "taken" : "refused");
        }
        break;
    }
    case EV_RUN_GO: {
        const node_srv_arm_why_t why =
            nsg_run_go(&s_grant, &s_pol, ev->value, ev->addr,
                       s_view.power[LINK_PW_PORT_ON],
                       s_view.power[LINK_PW_RAIL_MV], now);
        ESP_LOGI(NODE_TAG, "srv: RUN %u: %s (%d %s)", (unsigned)ev->value,
                 why == NODE_SRV_ARM_OK ? "taken" : "refused", (int)why,
                 node_srv_arm_why_name((uint8_t)why));
        if (why != NODE_SRV_ARM_OK) {
            *ask_end |= RCNODE_SEV_ARM_FAILED;
        }
        break;
    }
    case EV_RUN: {
        bool carded = false;
        const node_srv_arm_why_t why =
            nsg_run(&s_grant, &s_ask, &s_pol, ev->value, ev->addr, now, &carded);
        if (carded) {
            ESP_LOGI(NODE_TAG, "srv: RUN ARM 0x%04X: card %u waits for the hold",
                     (unsigned)ev->value, (unsigned)s_ask.seq);
        } else {
            ESP_LOGI(NODE_TAG, "srv: RUN ARM 0x%04X without the card %s (%d %s)",
                     (unsigned)ev->value,
                     why == NODE_SRV_ARM_OK ? "taken" : "refused", (int)why,
                     node_srv_arm_why_name((uint8_t)why));
            if (why != NODE_SRV_ARM_OK) {
                *ask_end |= RCNODE_SEV_ARM_FAILED;
            }
        }
        break;
    }
    case EV_RUN_END:
        grant_ended(nsg_end(&s_grant, NSG_END_RUN), "RUN end");
        break;
    case EV_ASK_HOLD: {
        const node_srv_arm_why_t why =
            nsg_hold(&s_grant, &s_ask, &s_pol, (uint8_t)ev->value, now);
        ESP_LOGI(NODE_TAG, "srv: card %u held: ARM 0x%04X %s (%d %s)",
                 (unsigned)ev->value, (unsigned)s_ask.roles,
                 why == NODE_SRV_ARM_OK ? "taken" : "refused", (int)why,
                 node_srv_arm_why_name((uint8_t)why));
        if (why != NODE_SRV_ARM_OK) {
            *ask_end |= RCNODE_SEV_ASK_END | RCNODE_SEV_ARM_FAILED;
        }
        break;
    }
    case EV_ASK_RELEASE:
        if (s_ask.seq == (uint8_t)ev->value) {
            *ask_end |= ask_closed(nsa_close(&s_ask, NSA_END_RELEASED), "released");
        }
        break;
    case EV_PW_ON:
    case EV_PW_ON_BLE: {
        /* A central's ON (SRV_POWER, after the 2s hold on its own
         * screen) is judged as the screen's. */
        node_srv_pw_why_t why = node_srv_pol_power_on(&s_pol, now);
        if (ev->kind == EV_PW_ON_BLE) {
            /* Only the card accepts a central: the console's source
             * never does, while it stands or after. */
            why = node_srv_ble_on_why(why, s_pol.card);
            if (why == NODE_SRV_PW_OK
                && !nsg_on_ok(&s_grant, ev->value, s_view.power[LINK_PW_RAIL_MV])) {
                why = NODE_SRV_PW_GRANT;
            }
        }
        ESP_LOGI(NODE_TAG, "srv: %s ON 0x%04X %s (%d)",
                 ev->kind == EV_PW_ON ? "screen" : "central", (unsigned)ev->value,
                 why == NODE_SRV_PW_OK ? "taken" : "refused", (int)why);
        nsp_post_on(&s_pw, ev->value, why);
        break;
    }
    default:
        break;
    }
}

/**
 * @brief The pump: the panel's operations into the policy, its step, the
 *        heartbeat and the RUN pulse.  Runs at least every 2ms while the
 *        task runs, inside exchanges as well.
 */
static void pump(void)
{
    uint8_t ask_end = 0u;
    /* An OFF on the press: owed at once, every read gives way. */
    nsp_post_off(&s_pw, (uint16_t)node_srv_evq_off_take());
    static const nspm_ops_t k_ops = { pump_stop, pump_safe, pump_event, pump_dropped,
                                      &s_grant, &s_pol, &s_pw };
    const bool stop = nspm_run(&s_mark, &k_ops, &ask_end);
    const uint32_t now = now_ms();
    /* The console's source stands in for a connected panel: on, it is a
     * link; off, a disconnect. */
    const bool console_ka = atomic_load(&s_console_ka);
    if (console_ka && mstime_elapsed(now, s_ka_ms, SRV_CONSOLE_KA_MS)) {
        s_ka_ms = now;
        node_srv_pol_keepalive(&s_pol, now, false);
    }
    const bool ble_up = node_ble_linked();
    node_srv_pol_ble(&s_pol, now, ble_up || console_ka);
    if (!ble_up) {
        /* Both belong to one link: the next central asks again. */
        node_srv_evq_pwrep_end();
        node_srv_ka_gap_reset(&s_ka_gap);
        /* The console's source keeps the policy's link up: the card's
         * acceptance of the central ends with the central's link. */
        node_srv_pol_card_lost(&s_pol);
    }
    node_srv_chan_pump(ble_up, stop, now);
    node_srv_subq_pump(&s_pol, ble_up, s_pol.ble && s_pol.card, now);
    ask_end |= ask_closed(node_srv_stallq_pump(&s_pol, &s_ask, ble_up,
                                               s_pol.ble && s_pol.card), "stall");
    node_srv_ka_gap_step(&s_ka_gap, now);
    if (console_ka) {
        /* Typed on the node's own USB port: a person at the node. */
        node_srv_pol_accept(&s_pol);
    }
    {
        bool bonded = false;
        bool app_mode = false;
        node_srv_bsec_flags(&bonded, &app_mode);
        if (nsg_bond(&s_grant, &s_pol, bonded, app_mode)) {
            ESP_LOGW(NODE_TAG, "srv: APP MODE off or no bond: the link is no longer"
                     " accepted, every output off");
            nsp_post_off(&s_pw, (uint16_t)(NODE_SRV_PW_RAIL | LINK_PW_PORT_ALL));
        }
        ask_end |= accept_went(nsg_accept_step(&s_grant, &s_ask, &s_pol, now));
    }
    const bool was_lost = s_pol.iomcu_lost;
    node_srv_pol_step(&s_pol, now, &s_out);
    {
        const nsa_end_t e = nsa_step(&s_ask, &s_pol, now);
        ask_end |= ask_closed(e != NSA_END_NONE,
                              e == NSA_END_TIMEOUT ? "10s" :
                              e == NSA_END_STOP ? "STOP flag" : "link");
        const nsg_end_t ge = nsg_step(&s_grant, &s_pol, now);
        grant_ended(ge != NSG_END_NONE,
                    ge == NSG_END_STOP ? "STOP" : ge == NSG_END_IOMCU ? "IOmcu"
                    : ge == NSG_END_SAFE ? "SAFE 30s"
                    : ge == NSG_END_WORD ? "no word of the run for 30s" : "link");
        if (nsg_take_off(&s_grant, &s_pol)) {
            ESP_LOGW(NODE_TAG, "srv: the run lost its grant: SAFE, every output off");
            node_srv_pol_off(&s_pol);
            nsp_post_off(&s_pw, (uint16_t)(NODE_SRV_PW_RAIL | LINK_PW_PORT_ALL));
        }
    }
    /* An ON waiting, or waiting for the PD mini, ends with the gate; the
     * OFFs owed hold the reads back. */
    nsp_pump(&s_pw, &s_pol, now);
    pw_sync();
    node_srv_tunq_pump(ble_up, s_out.off || s_pol.off_owed, stop);
    if (s_pol.iomcu_lost && !was_lost) {
        /* A returning IOmcu is asked for its IDENTITY first, before any
         * POWER write too: it may run another image. */
        s_host.numbered = false;
        s_host.held_reads = false;
        nsp_forget(&s_pw);
    }
    uint32_t pulses = 0u;
    if (s_out.run_pulse) {
        ESP_LOGW(NODE_TAG, "srv: the Core2350B silent for 3000ms: RUN pulsed");
        node_srv_hb_run_pulse();
        pulses = 1u;
    }
    /* F8: the heartbeat paused on board 4's request, low throughout. */
    const bool level = heartbeat_gen_step(&s_beat, now,
                                          s_out.beat && !node_srv_pause_on(&s_pause, now));
    uint32_t beats = 0u;
    if (level != s_level) {
        s_level = level;
        node_srv_hb_set(level);
        beats = 1u;
    }
    const uint8_t taken = node_srv_pol_events(&s_pol);
    node_srv_log_events(taken, s_pol.arm_why);
    s_frame_ev |= taken | ask_end;
    char who[RCNODE_UNAME_MAX + 1u];
    node_srv_evq_who(who);
    taskENTER_CRITICAL(&s_view_mux);
    s_view.pol = s_pol;
    s_view.ask = s_ask;
    s_view.ask_left_s = (uint8_t)nsa_left_s(&s_ask, now);
    s_view.run_free = nsw_can_go(&s_view);
    s_view.run_port = s_grant.on && s_grant.by_panel ? s_grant.go.port : 0u;
    memcpy(s_view.run_addr, s_grant.addr, sizeof s_view.run_addr);
    memcpy(s_view.who, who, sizeof s_view.who);
    s_view.beat = s_out.beat;
    s_view.linked = s_pol.identity_ok;
    s_view.run_pulses += pulses;
    s_view.beats += beats;
    s_view.refused = s_refused;
    taskEXIT_CRITICAL(&s_view_mux);
    frame_step(now);
    if (nsx_due(&s_rst, now, s_pw.off_what == 0u && !s_pol.off_owed)) {
        ESP_LOGW(NODE_TAG, "srv: restarting");
        esp_restart();
    }
}

/**
 * @brief Count one outcome in the view.
 * @param field Which counter.
 */
static void count(uint32_t *field)
{
    taskENTER_CRITICAL(&s_view_mux);
    ++*field;
    taskEXIT_CRITICAL(&s_view_mux);
}

/**
 * @brief Send a request's frames.
 * @param req The request.
 * @return false when it renders as no frame.
 */
static bool send_msg(const link_msg_t *req)
{
    link_can_frame_t f[LINK_CAN_MAX_FRAMES];
    const size_t n = link_can_encode(req, f, LINK_CAN_MAX_FRAMES);
    for (size_t i = 0; i < n; ++i) {
        uint8_t wire[LINK_UART_WIRE_MAX];
        const size_t w = link_uart_encode(&f[i], wire, sizeof wire);
        if (w > 0u) {
            (void)uart_write_bytes(SRV_UART, wire, w);
        }
    }
    return n > 0u;
}

/**
 * @brief One request and its answer: link_port_t's exchange.
 *
 * Pumps first and waits in reads of up to 1ms, pumping after each.  Ends
 * answered (a NACK included), unanswered at the request's timeout, or
 * given up, before it is sent or while it waits, as soon as
 * node_srv_pol_keep() refuses s_xkind: a SAFE, STOP or loss taken by the
 * pump ends a write from before it.
 *
 * @param ctx   Not used.
 * @param h     The link host.
 * @param req   The request.
 * @param reply Receives the answer.
 * @return true when answered.
 */
static bool xchg(void *ctx, link_host_t *h, const link_msg_t *req,
                 link_msg_t *reply)
{
    (void)ctx;
    pump();
    if (!node_srv_pol_keep(&s_pol, &s_out, s_xkind, s_xarm, s_xthr)
        || (s_xlive != NULL && !s_xlive())) {
        link_host_abandon(h);
        count(&s_view.preempted);
        return false;
    }
    if (!send_msg(req)) {
        link_host_abandon(h);
        count(&s_view.unanswered);
        return false;
    }
    for (;;) {
        uint8_t buf[64];
        bool done = false;
        int got = uart_read_bytes(SRV_UART, buf, 1u, 1);
        if (got == 1) {
            size_t more = 0u;
            (void)uart_get_buffered_data_len(SRV_UART, &more);
            if (more > sizeof buf - 1u) {
                more = sizeof buf - 1u;
            }
            if (more > 0u) {
                const int extra = uart_read_bytes(SRV_UART, buf + 1, (uint32_t)more, 0);
                got += extra > 0 ? extra : 0;
            }
        }
        for (int i = 0; i < got; ++i) {
            link_can_frame_t fr;
            link_msg_t part;
            if (link_uart_feed(&s_rx, buf[i], &fr, &s_refused) && !done
                && link_can_decode_counted(&fr, &part, &s_refused)
                && link_host_accept(h, &part, now_ms(), reply)) {
                /* The rest of this read is fed on, so the decoder stays in
                 * step; a part of a late answer is dropped. */
                done = true;
            }
        }
        if (done) {
            node_srv_pol_answer(&s_pol, now_ms());
            count(&s_view.exchanges);
            if (reply->op == LINK_OP_NACK) {
                count(&s_view.nacks);
            }
            return true;
        }
        pump();
        if (!node_srv_pol_keep(&s_pol, &s_out, s_xkind, s_xarm, s_xthr)
            || (s_xlive != NULL && !s_xlive())) {
            /* A tunnel batch dropped by the pump takes its exchange with
             * it: no repeat goes after its DROPPED. */
            link_host_abandon(h);
            count(&s_view.preempted);
            return false;
        }
        link_msg_t again;
        if (s_noretry || (s_until_on && (int32_t)(now_ms() - s_until) > 0)) {
            /* An ON goes out once; a CMD not after its deadline. */
            link_host_retry_cancel(h);
        }
        if (link_host_retry(h, now_ms(), &again)) {
            (void)send_msg(&again);
        }
        (void)link_host_tick(h, now_ms());
        if (!link_host_pending(h)) {
            count(&s_view.unanswered);
            return false;
        }
    }
}

/** @brief link_port_t's clock.  @param ctx Not used.  @return ms. */
static uint32_t port_now(void *ctx)
{
    (void)ctx;
    return now_ms();
}

/** @brief link_port_t's between: the pump.  @param ctx Not used. */
static void port_between(void *ctx)
{
    (void)ctx;
    pump();
}

/** @brief The link's transport for link_port.c. */
static const link_port_t k_port = { xchg, port_now, NULL, port_between };

/**
 * @brief Write registers; true when answered with an ACK.
 * @param page   The page.
 * @param offset The first register.
 * @param n      The count.
 * @param regs   The values.
 * @param answered Receives whether every frame was answered; may be NULL.
 * @return true on an ACK.
 */
static bool write_regs(uint8_t page, uint8_t offset, uint8_t n,
                       const uint16_t *regs, bool *answered)
{
    link_msg_t reply;
    const bool a = link_write_acked(&s_host, &k_port, page, offset, n, regs, &reply);
    if (answered != NULL) {
        *answered = a;
    }
    return a && reply.op == LINK_OP_ACK;
}

/**
 * @brief The all-off writes: ARM 0 and THROTTLE 0, RAIL 0, PORT_WANT 0,
 *        the supply's OUTPUT 0.  Done when every one was answered.
 */
static void do_off(void)
{
    static const uint16_t k_zero[2] = { 0u, 0u };
    static const struct {
        uint8_t page;
        uint8_t offset;
        uint8_t count;
    } k_writes[] = {
        { LINK_PAGE_CONTROL, LINK_CT_ARM, 2u },
        { LINK_PAGE_POWER, LINK_PW_RAIL, 1u },
        { LINK_PAGE_POWER, LINK_PW_PORT_WANT, 1u },
        { LINK_PAGE_SUPPLY, LINK_SP_OUTPUT, 1u },
    };
    const uint8_t gen = s_out.off_gen;
    s_xkind = NODE_SRV_X_OFF;
    bool all = true;
    for (size_t k = 0; k < sizeof k_writes / sizeof k_writes[0] && all; ++k) {
        /* A refusal is an answer: RAIL 0 and OUTPUT 0 are always taken, and
         * an IOmcu without the page has nothing to switch off there.  An
         * unanswered write ends the round; the next pass starts it again. */
        const bool ack = write_regs(k_writes[k].page, k_writes[k].offset,
                                    k_writes[k].count, k_zero, &all);
        if (k == 0u && ack) {
            node_srv_pol_ctl_done(&s_pol, 0u, 0u);
            taskENTER_CRITICAL(&s_view_mux);
            s_view.throttle = 0u;
            taskEXIT_CRITICAL(&s_view_mux);
        }
    }
    s_xkind = NODE_SRV_X_READ;
    if (all) {
        node_srv_pol_off_done(&s_pol, gen);
        /* RAIL 0, PORT_WANT 0 and SUPPLY OUTPUT 0 went out: the screen's
         * OFFs with them. */
        nsp_all_off_done(&s_pw);
        nsp_pump(&s_pw, &s_pol, now_ms());
        pw_sync();
        taskENTER_CRITICAL(&s_view_mux);
        s_view.power[LINK_PW_RAIL] = 0u;
        s_view.power[LINK_PW_PORT_WANT] = 0u;
        taskEXIT_CRITICAL(&s_view_mux);
    }
}

/**
 * @brief nsp_ops_t's write, as the sequence names its kind and whether it
 *        goes out once.
 * @param ctx Not used.  @param page The page.  @param off The register.
 * @param n The count.  @param regs The values.
 * @param kind For node_srv_pol_keep().  @param once No retry.
 * @param nack Receives the NACK's reason, 0 for an ACK.
 * @return true when answered.
 */
static bool pw_write(void *ctx, uint8_t page, uint8_t off, uint8_t n,
                     const uint16_t *regs, node_srv_x_t kind, bool once, uint8_t *nack)
{
    (void)ctx;
    link_msg_t reply;
    *nack = 0u;
    s_xkind = kind;
    s_noretry = once;
    const bool a = link_write_acked(&s_host, &k_port, page, off, n, regs, &reply);
    s_noretry = false;
    s_xkind = NODE_SRV_X_READ;
    if (a && reply.op == LINK_OP_NACK) {
        *nack = (uint8_t)(reply.regs[0] != 0u ? reply.regs[0] : 0xFFu);
    }
    return a;
}

/**
 * @brief nsp_ops_t's read.
 * @param ctx Not used.  @param page The page.  @param n The count.
 * @param out Receives the registers.  @param kind For node_srv_pol_keep().
 * @return true with DATA.
 */
static bool pw_read(void *ctx, uint8_t page, uint8_t n, uint16_t *out, node_srv_x_t kind)
{
    (void)ctx;
    link_msg_t reply;
    s_xkind = kind;
    const bool a = link_read_split(&s_host, &k_port, page, 0u, n, &reply);
    s_xkind = NODE_SRV_X_READ;
    if (!a || reply.op != LINK_OP_DATA || reply.count < n) {
        return false;
    }
    memcpy(out, reply.regs, (size_t)n * sizeof(uint16_t));
    return true;
}

/** @brief nsp_ops_t's gate.  @param ctx Not used.  @return The gate. */
static node_srv_pw_why_t pw_gate_now(void *ctx)
{
    (void)ctx;
    return node_srv_pol_power_on(&s_pol, now_ms());
}

/** @brief nsp_ops_t's yield.  @param ctx Not used.  @return true to stop. */
static bool pw_yield(void *ctx)
{
    (void)ctx;
    pump();
    return s_out.off || s_out.ctl_now || s_pol.off_owed;
}

/** @brief The exchanges of the screen's switch. */
static const nsp_ops_t k_pw_ops = { NULL, pw_write, pw_read, pw_gate_now, pw_yield };

/**
 * @brief Run one part of the screen's switch on copies of POWER and SUPPLY,
 *        then put them into the view.
 * @param part 0: the OFFs owed; 1: the ON waiting; 2: the PD mini's wait.
 * @return true when it wrote.
 */
static bool pw_run(int part)
{
    uint16_t power[LINK_PW_COUNT_RSN9];
    uint16_t supply[LINK_SP_COUNT];
    taskENTER_CRITICAL(&s_view_mux);
    memcpy(power, s_view.power, sizeof power);
    memcpy(supply, s_view.supply, sizeof supply);
    taskEXIT_CRITICAL(&s_view_mux);
    bool wrote = true;
    if (part == 0) {
        (void)nsp_do_off(&s_pw, &k_pw_ops, power);
    } else if (part == 1) {
        nsp_do_on(&s_pw, &k_pw_ops, power, supply, now_ms());
    } else {
        wrote = nsp_wait_step(&s_pw, &k_pw_ops, power, supply, now_ms());
    }
    if (wrote) {
        taskENTER_CRITICAL(&s_view_mux);
        memcpy(s_view.power, power, sizeof power);
        memcpy(s_view.supply, supply, sizeof supply);
        taskEXIT_CRITICAL(&s_view_mux);
        node_srv_poll_now(&s_poll, NODE_SRV_ROW_POWER);
        node_srv_poll_now(&s_poll, NODE_SRV_ROW_SUPPLY);
    }
    nsp_pump(&s_pw, &s_pol, now_ms());
    pw_sync();
    return wrote;
}

/**
 * @brief Switch the conditional rows of the poll for the board and the
 *        bindings in the view: PASS and PASS_STAT on board 3 and on board
 *        4 from 4.46, CHANNELS on board 4 before it, BENCH while an output
 *        is bound as a throttle.
 */
static void apply_rows(void)
{
    nsb_out_t outs[NSB_OUTS];
    taskENTER_CRITICAL(&s_view_mux);
    nsb_outputs(s_board, s_view.outputs, s_view.chan_cfg,
                nsb_cfg_read(s_view.read_rows), outs);
    taskEXIT_CRITICAL(&s_view_mux);
    const uint32_t want = node_srv_poll_wanted(s_board, s_minor, s_view.absent_rows,
                                               nsb_throttles(outs) != 0u);
    for (unsigned k = 0; k < (unsigned)NODE_SRV_ROWS; ++k) {
        if ((NODE_SRV_ROWS_COND & (1u << k)) != 0u) {
            node_srv_poll_set(&s_poll, (node_srv_row_t)k, (want & (1u << k)) != 0u);
        }
    }
}

/** @brief IDENTITY after a link-up: the board and the protocol. */
static void do_identity(void)
{
    link_msg_t reply;
    /* With the screen's OFF owed, as its read: a poll read gives way to it. */
    s_xkind = s_pol.pw_off ? NODE_SRV_X_PW_READ : NODE_SRV_X_READ;
    const bool got = link_read_window(&s_host, &k_port, LINK_PAGE_IDENTITY, 0u,
                                      (uint8_t)LINK_ID_COUNT, &reply);
    s_xkind = NODE_SRV_X_READ;
    if (!got || reply.op != LINK_OP_DATA) {
        return;
    }
    const uint16_t minor = reply.regs[LINK_ID_PROTOCOL_MINOR];
    const bool ok = node_srv_pol_identity(&s_pol, reply.regs[LINK_ID_PROTOCOL_MAJOR],
                                          minor, reply.regs[LINK_ID_HARDWARE]);
    s_host.held_reads = minor >= LINK_MINOR_READ_HELD;
    s_board = reply.regs[LINK_ID_HARDWARE];
    s_minor = minor;
    s_power_fast = node_srv_power_count(s_board, s_minor) >= LINK_PW_COUNT_RSN9;
    nsp_board(&s_pw, s_board, node_srv_power_count(s_board, s_minor), s_minor);
    s_host.numbered = minor >= LINK_MINOR_REPEAT;
    /* IDENTITY register 9, the firmware's rc, from protocol 4.50; the view
     * holds NODE_SRV_RC_UNKNOWN where the IOmcu reports none. */
    uint16_t rc = NODE_SRV_RC_UNKNOWN;
    if (reply.regs[LINK_ID_PROTOCOL_MAJOR] == LINK_PROTOCOL_MAJOR
        && minor >= LINK_MINOR_FW_RC) {
        link_msg_t rr;
        if (link_read_window(&s_host, &k_port, LINK_PAGE_IDENTITY,
                             (uint8_t)LINK_ID_FIRMWARE_RC, 1u, &rr)
            && rr.op == LINK_OP_DATA && rr.count >= 1u && rr.regs[0] <= 255u) {
            rc = rr.regs[0];
        }
    }
    char rcs[8];
    node_srv_rc_text(rcs, sizeof rcs, rc);
    ESP_LOGI(NODE_TAG, "srv: IOmcu protocol %u.%u, firmware %u.%u.%u%s, board %u: %s",
             (unsigned)reply.regs[LINK_ID_PROTOCOL_MAJOR], (unsigned)minor,
             (unsigned)reply.regs[LINK_ID_FIRMWARE_MAJOR],
             (unsigned)reply.regs[LINK_ID_FIRMWARE_MINOR],
             (unsigned)reply.regs[LINK_ID_FIRMWARE_PATCH], rcs,
             (unsigned)reply.regs[LINK_ID_HARDWARE],
             ok ? "taken" : "refused: board 3 at protocol 4.41 or later only");
    /* A new IDENTITY: what was read before it is not drawn, and every row
     * is read again before the screen shows the board. */
    const uint32_t need = ok ? node_srv_screen_rows(s_board, s_minor, 0u) : 0u;
    taskENTER_CRITICAL(&s_view_mux);
    memcpy(s_view.identity, reply.regs, (size_t)LINK_ID_COUNT * sizeof(uint16_t));
    s_view.identity[LINK_ID_FIRMWARE_RC] = rc;
    node_srv_view_forget(&s_view, need);
    s_view.board = ok ? s_board : 0u;
    taskEXIT_CRITICAL(&s_view_mux);
    node_srv_poll_restart(&s_poll);
    apply_rows();
    if (!ok) {
        /* Asked again after a pause, not in a tight loop; the task pumps
         * on through it. */
        s_ident_ms = now_ms();
        s_ident_wait = true;
    }
}

/**
 * @brief CLEAR (0x5AFE), then ARM and THROTTLE 0 in one frame.  Each is an
 *        NODE_SRV_X_ARMING exchange: a SAFE, STOP or loss taken before or
 *        during either ends the sequence before ARM is sent, or ends the
 *        wait for its answer, and CONTROL's ARM 0 or the all-off writes
 *        follow (node_srv_pol_keep()).
 */
static void do_arm(void)
{
    const uint16_t clear = LINK_CLEAR_MAGIC;
    const uint16_t arm[2] = { s_pol.roles, 0u };
    s_xkind = NODE_SRV_X_ARMING;
    bool taken = write_regs(LINK_PAGE_CONTROL, LINK_CT_CLEAR, 1u, &clear, NULL);
    if (taken) {
        node_srv_pol_ctl_sent(&s_pol, arm[0], arm[1]);
        taken = write_regs(LINK_PAGE_CONTROL, LINK_CT_ARM, 2u, arm, NULL);
        if (taken) {
            node_srv_pol_ctl_done(&s_pol, arm[0], arm[1]);
        }
    }
    s_xkind = NODE_SRV_X_READ;
    node_srv_pol_arm_done(&s_pol, now_ms(), taken);
}

/** @brief CONTROL's ARM and THROTTLE, as the policy has them. */
static void do_control(void)
{
    const uint16_t regs[2] = { s_out.arm, s_out.throttle };
    bool answered = false;
    s_xkind = NODE_SRV_X_CONTROL;
    s_xarm = regs[0];
    s_xthr = regs[1];
    node_srv_pol_ctl_sent(&s_pol, regs[0], regs[1]);
    const bool ack = write_regs(LINK_PAGE_CONTROL, LINK_CT_ARM, 2u, regs, &answered);
    s_xkind = NODE_SRV_X_READ;
    s_xarm = 0u;
    s_xthr = 0u;
    if (ack) {
        node_srv_pol_ctl_done(&s_pol, regs[0], regs[1]);
        taskENTER_CRITICAL(&s_view_mux);
        s_view.throttle = regs[1];
        taskEXIT_CRITICAL(&s_view_mux);
    } else if (answered && regs[0] != 0u) {
        node_srv_pol_refused(&s_pol);
    }
}

/**
 * @brief Read one row of the poll into the view.
 * @param row The row, not NODE_SRV_ROW_CONTROL.
 */
static void do_read(node_srv_row_t row)
{
    const node_srv_row_def_t *d = &node_srv_rows[row];
    const uint8_t count = (row == NODE_SRV_ROW_POWER)
                              ? node_srv_power_count(s_board, s_minor) : d->count;
    link_msg_t reply;
    if (!link_read_split(&s_host, &k_port, d->page, 0u, count, &reply)) {
        return;
    }
    const node_srv_read_t verdict =
        node_srv_read_verdict(reply.op, reply.regs[0], reply.count);
    if (verdict == NODE_SRV_READ_AGAIN) {
        /* Not data and not a missing page: asked again at its period. */
        return;
    }
    if (verdict == NODE_SRV_READ_ABSENT) {
        /* The board has no such page: it stays 0 in the view, is never
         * data, and counts as read so the screen does not wait for it.
         * PASS or PASS_STAT absent (the rsn9 console image) switches the
         * poll and the screen to CHANNELS for this link. */
        taskENTER_CRITICAL(&s_view_mux);
        s_view.absent_rows |= 1u << (unsigned)row;
        node_srv_view_took_row(&s_view, row);
        s_view.need_rows = node_srv_screen_rows(s_board, s_minor, s_view.absent_rows);
        taskEXIT_CRITICAL(&s_view_mux);
        apply_rows();
        return;
    }
    uint16_t *dst = NULL;
    size_t cap = 0u;
    switch (row) {
    case NODE_SRV_ROW_STATUS:
        node_srv_pol_status(&s_pol, now_ms(), reply.regs[LINK_ST_FAULTS]);
        dst = s_view.status;
        cap = LINK_ST_COUNT;
        break;
    case NODE_SRV_ROW_POWER:
        dst = s_view.power;
        cap = LINK_PW_COUNT_MA;
        if (reply.count > LINK_PW_HB_PAUSE) {
            node_srv_pause_take(&s_pause, reply.regs[LINK_PW_HB_PAUSE], now_ms());
        }
        break;
    case NODE_SRV_ROW_SUPPLY:
        dst = s_view.supply;
        cap = LINK_SP_COUNT;
        break;
    case NODE_SRV_ROW_WIN_A:
        dst = s_view.win_a;
        cap = LINK_MAX_REGS;
        break;
    case NODE_SRV_ROW_WIN_B:
        dst = s_view.win_b;
        cap = LINK_MAX_REGS;
        break;
    case NODE_SRV_ROW_PASS:
        dst = s_view.pass;
        cap = LINK_PA_COUNT;
        break;
    case NODE_SRV_ROW_PASS_STAT:
        dst = s_view.pass_stat;
        cap = LINK_PT_COUNT;
        break;
    case NODE_SRV_ROW_CHANNELS:
    case NODE_SRV_ROW_CHANNELS_HI:
        dst = &s_view.channels[row == NODE_SRV_ROW_CHANNELS ? 0u : LINK_CH_COUNT];
        cap = LINK_CH_COUNT;
        break;
    case NODE_SRV_ROW_BENCH:
        dst = s_view.bench;
        cap = LINK_BN_COUNT;
        break;
    case NODE_SRV_ROW_OUTPUTS:
    case NODE_SRV_ROW_OUTPUTS_HI:
        dst = &s_view.outputs[row == NODE_SRV_ROW_OUTPUTS ? 0u : LINK_OS_COUNT];
        cap = LINK_OS_COUNT;
        break;
    case NODE_SRV_ROW_CHAN_CFG:
    case NODE_SRV_ROW_CHAN_CFG_HI:
        dst = &s_view.chan_cfg[row == NODE_SRV_ROW_CHAN_CFG ? 0u : LINK_CC_COUNT];
        cap = LINK_CC_COUNT;
        break;
    case NODE_SRV_ROW_PROG:
        dst = s_view.prog;
        cap = LINK_PG_REGS;
        break;
    default:
        return;
    }
    const size_t n = reply.count < cap ? reply.count : cap;
    taskENTER_CRITICAL(&s_view_mux);
    memcpy(dst, reply.regs, n * sizeof(uint16_t));
    node_srv_view_took_row(&s_view, row);
    if (row == NODE_SRV_ROW_PASS) {
        ++s_view.pass_gen;
    }
    taskEXIT_CRITICAL(&s_view_mux);
    if (row == NODE_SRV_ROW_SUPPLY) {
        nsp_supply_taken(&s_pw);    /* the PD mini's wait may judge it */
    }
    if (row >= NODE_SRV_ROW_OUTPUTS) {
        apply_rows();   /* a throttle bound or unbound: BENCH */
    }
}

uint8_t node_srv_link_write(uint8_t page, uint8_t off, uint8_t n,
                            const uint16_t *regs, uint8_t *why)
{
    link_msg_t reply;
    s_xkind = NODE_SRV_X_READ;
    if (!link_write_acked(&s_host, &k_port, page, off, n, regs, &reply)) {
        return RCNODE_SOR_NO_ANSWER;
    }
    if (reply.op == LINK_OP_NACK) {
        *why = (uint8_t)(reply.regs[0] != 0u ? reply.regs[0] : 0xFFu);
        return RCNODE_SOR_NACK;
    }
    return RCNODE_SOR_TAKEN;
}

uint8_t node_srv_link_read(uint8_t page, uint8_t off, uint8_t n,
                           uint16_t *regs, uint8_t *nack)
{
    link_msg_t reply;
    s_xkind = NODE_SRV_X_READ;
    if (!link_read_split(&s_host, &k_port, page, off, n, &reply)) {
        return RCNODE_SOR_NO_ANSWER;
    }
    if (reply.op == LINK_OP_NACK) {
        *nack = (uint8_t)(reply.regs[0] != 0u ? reply.regs[0] : 0xFFu);
        return RCNODE_SOR_NACK;
    }
    if (reply.op != LINK_OP_DATA || reply.count < n) {
        return RCNODE_SOR_NO_ANSWER;
    }
    memcpy(regs, reply.regs, (size_t)n * sizeof regs[0]);
    return RCNODE_SOR_TAKEN;
}

uint8_t node_srv_link_write_until(uint8_t page, uint8_t off, uint8_t n,
                                  const uint16_t *regs, uint8_t *why, uint32_t until_ms)
{
    s_until = until_ms;
    s_until_on = true;
    const uint8_t res = node_srv_link_write(page, off, n, regs, why);
    s_until_on = false;
    return res;
}

ntun_x_t node_srv_link_xchg(const link_msg_t *req, link_msg_t *reply,
                            bool (*live)(void))
{
    const uint32_t given = s_view.preempted;
    /* Before the frame goes out, so a THROTTLE judged by the pump inside
     * this exchange finds the bindings stale (nthr_wrote()).  `srv` alone
     * writes the word; the screen does not read it. */
    s_view.stale_rows |= req->op == LINK_OP_WRITE ? nthr_wrote(req->page) : 0u;
    s_xkind = NODE_SRV_X_READ;
    s_xlive = live;
    const bool a = req->op == LINK_OP_WRITE
        ? link_write_acked(&s_host, &k_port, req->page, req->offset, req->count,
                           req->regs, reply)
        : link_read_window(&s_host, &k_port, req->page, req->offset, req->count, reply);
    s_xlive = NULL;
    if (a) {
        return NTUN_X_ANSWERED;
    }
    return s_view.preempted != given ? NTUN_X_GAVE_WAY : NTUN_X_NO_ANSWER;
}

const node_srv_view_t *node_srv_link_own(void)
{
    return &s_view;
}

void node_srv_link_took(uint8_t page, uint8_t off, uint8_t n, const uint16_t *regs)
{
    uint16_t *dst = NULL;
    size_t cap = 0u;
    if (page == LINK_PAGE_POWER) {
        dst = s_view.power;
        cap = LINK_PW_COUNT_MA;
    } else if (page == LINK_PAGE_PASS) {
        dst = s_view.pass;
        cap = LINK_PA_COUNT;
    } else if (page == LINK_PAGE_CHANNELS || page == LINK_PAGE_CHANNELS_HI) {
        dst = &s_view.channels[page == LINK_PAGE_CHANNELS ? 0u : LINK_CH_COUNT];
        cap = LINK_CH_COUNT;
    }
    if (dst == NULL || (size_t)off + n > cap) {
        return;
    }
    taskENTER_CRITICAL(&s_view_mux);
    memcpy(&dst[off], regs, (size_t)n * sizeof regs[0]);
    taskEXIT_CRITICAL(&s_view_mux);
}

void node_srv_link_poll_now(node_srv_row_t row)
{
    node_srv_poll_now(&s_poll, row);
}

node_srv_pw_why_t node_srv_link_gate(uint32_t now)
{
    /* A central's ON rule: the card of its own link, never the console's
     * source. */
    return node_srv_ble_on_why(node_srv_pol_power_on(&s_pol, now), s_pol.card);
}

bool node_srv_link_mv_ok(uint16_t mv)
{
    return nsg_mv_ok(&s_grant, mv);
}

/**
 * @brief The `srv` task.  Does not return.
 * @param arg Not used.
 */
static void srv_task(void *arg)
{
    (void)arg;
    for (;;) {
        pump();
        if (s_out.off) {
            do_off();
            continue;
        }
        if (s_out.ctl_now) {
            /* CONTROL owed now goes before every read, IDENTITY's included:
             * node_srv_pol_keep() gives reads up while it is owed. */
            node_srv_poll_taken(&s_poll, NODE_SRV_ROW_CONTROL, now_ms());
            do_control();
            continue;
        }
        if (s_pol.pw_off && s_pw.known) {
            (void)pw_run(0);
            continue;
        }
        if (!s_pol.identity_ok || !s_pw.known) {
            /* IDENTITY after a link-up, and before the next POWER write
             * once PORT_SET or PORT_CLR met BAD_RANGE. */
            if (!s_ident_wait
                || mstime_elapsed(now_ms(), s_ident_ms, SRV_IDENT_RETRY_MS)) {
                s_ident_wait = false;
                do_identity();
            } else {
                vTaskDelay(1);
            }
            continue;
        }
        if (s_out.arm_write) {
            do_arm();
            continue;
        }
        if (s_pw.on_what != 0u) {
            (void)pw_run(1);
            continue;
        }
        if (s_pw.waiting && pw_run(2)) {
            continue;
        }
        const node_srv_row_t urgent =
            node_srv_poll_urgent(&s_poll, now_ms(), s_out.status_fast);
        if (urgent != NODE_SRV_ROW_NONE) {
            /* CONTROL's 50ms and STATUS's period (50ms while an ARM waits)
             * before a channel write or a tunnel frame. */
            node_srv_poll_taken(&s_poll, urgent, now_ms());
            if (urgent == NODE_SRV_ROW_CONTROL) {
                do_control();
            } else {
                do_read(urgent);
            }
            continue;
        }
        /* After a subscription read a due regular row (any but
         * NODE_SRV_ROW_NONE, -1) takes the next turn: nsub_give_way(). */
        if (node_srv_chan_work(now_ms()) || node_srv_tunq_work()
            || node_srv_subq_work(node_srv_poll_next(&s_poll, now_ms(), s_out.status_fast) >= 0)) {
            continue;
        }
        if ((s_view.read_rows & (1u << NODE_SRV_ROW_POWER)) != 0u
            && nsp_watch(&s_pw, s_view.power[LINK_PW_RAIL] != 0u)) {
            ESP_LOGW(NODE_TAG, "srv: RAIL reads 0: the PD mini the screen switched on goes off");
            nsp_pump(&s_pw, &s_pol, now_ms());
            continue;
        }
        const uint32_t now = now_ms();
        if (s_power_fast
            && mstime_elapsed(now, s_poll.last_ms[NODE_SRV_ROW_POWER],
                              NODE_SRV_POWER_FAST_MS)) {
            node_srv_poll_now(&s_poll, NODE_SRV_ROW_POWER);
        }
        const node_srv_row_t row = node_srv_poll_next(&s_poll, now, s_out.status_fast);
        if (row == NODE_SRV_ROW_NONE) {
            vTaskDelay(1);
            continue;
        }
        node_srv_poll_taken(&s_poll, row, now);
        if (row == NODE_SRV_ROW_CONTROL) {
            do_control();
        } else {
            do_read(row);
        }
    }
}

void node_srv_link_start(void)
{
    const uint32_t now = now_ms();
    node_srv_pol_init(&s_pol, now);
    nsa_init(&s_ask);
    nsg_init(&s_grant);
    node_srv_poll_init(&s_poll);
    nsp_init(&s_pw);
    link_host_init(&s_host, now);
    node_srv_rx_start(&s_rx);
    heartbeat_gen_init(&s_beat);
    node_srv_pause_init(&s_pause);
    node_srv_chan_init();
    const bool evq = node_srv_evq_init();
    const uart_config_t cfg = {
        .baud_rate = (int)LINK_UART_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    esp_err_t e = uart_driver_install(SRV_UART, SRV_RX_BYTES, 0, 0, NULL, 0);
    if (e == ESP_OK) {
        e = uart_param_config(SRV_UART, &cfg);
    }
    if (e == ESP_OK) {
        e = uart_set_pin(SRV_UART, NODE_PIN_SRV_TX, NODE_PIN_SRV_RX,
                         UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    }
    if (e == ESP_OK) {
        /* What the line carried before the driver ran is no answer. */
        e = uart_flush_input(SRV_UART);
    }
    if (e != ESP_OK || !evq) {
        /* No link: no heartbeat either, so the Core2350B stays SAFE. */
        ESP_LOGE(NODE_TAG, "srv: UART0 not started (%s): no link, no heartbeat",
                 esp_err_to_name(e));
        return;
    }
    if (xTaskCreate(srv_task, "srv", SRV_STACK, NULL, SRV_PRIO, NULL) != pdPASS) {
        ESP_LOGE(NODE_TAG, "srv: the task did not start: no link, no heartbeat");
        return;
    }
    ESP_LOGI(NODE_TAG, "srv: UART0 %lu baud on IO%d/IO%d, heartbeat on IO%d",
             (unsigned long)LINK_UART_BAUD, NODE_PIN_SRV_TX, NODE_PIN_SRV_RX,
             NODE_PIN_SRV_HB);
}
