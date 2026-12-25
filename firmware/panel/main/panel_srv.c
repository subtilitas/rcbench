/**
 * @file panel_srv.c
 * @brief The servo node on the panel (panel_srv.h).
 *
 * The `blec` task runs it every 5ms beside the other clients: the queue's
 * values and commands, the control task's state and the Bluetooth state to
 * the controller (panel_srv_blec_poll()), the events the hub routes to it
 * (panel_srv_blec_event()), every action it hands out
 * (panel_srv_blec_step()), then the view is published
 * (panel_srv_blec_publish()).  The first SERVO NODE ON starts Bluetooth
 * (panel_ble_start()), as the other clients' do.  The node's screen takes
 * the panel's language (LANG).  SERVO NODE (srvn_screen.h) takes the view
 * each frame and hands its requests through the same queue; while it is
 * on top the stream runs at 20 packets a second and the rail packet is
 * asked for, else at 10 (srvn_req.h).
 *
 * The page tunnel (srv_tun.h) is `blec`'s too: the `rio` task
 * (panel_rio.c) hands it one job at a time through s_job and waits on its
 * task notification.  s_job_st passes the job's ownership: FREE (`rio`'s),
 * POSTED (handed over), RUNNING (`blec`'s, in the tunnel), DONE (back to
 * `rio`).
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_srv.h"

#include <stdatomic.h>
#include <string.h>

#include "esp_log.h"
#include "esp_mac.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "panel.h"
#include "panel_ble.h"
#include "panel_ble_sec.h"
#include "panel_blec.h"
#include "panel_node_motor.h"
#include "panel_pair.h"
#include "panel_rio.h"
#include "panel_rnode.h"
#include "panel_snode.h"
#include "esc_wire_node.h"
#include "esc_wire_panel.h"
#include "yge_panel.h"
#include "servo_node_target.h"
#include "srv_accept.h"
#include "srvn_model.h"
#include "srv_bond.h"
#include "srv_pair.h"
#include "srv_node.h"
#include "srv_tun.h"
#include "srv_win_log.h"
#include "servo_node_runs.h"
#include "servo_run.h"
#include "srvn_screen.h"
#include "touch_loss.h"
#include "ui_text.h"
#include "wa_session.h"
#include "wireless_node.h"
#include "wireless_srv.h"

/** @brief The console lines' tag. */
static const char *TAG = "srv";

/** @brief Values and commands the queue holds. */
#define SRV_Q_LEN 24
/** @brief The console's counters line while linked, every this many ms. */
#define SRV_LOG_MS 5000u

_Static_assert(PANEL_BLEC_SRV == SRV_BLE_OWNER,
               "the node's machine hands out the owner the hub added");

/** @brief What a message carries. */
typedef enum {
    SRV_MSG_CFG = 0, /**< SETUP's values */
    SRV_MSG_CMD,     /**< a command of SETUP */
    SRV_MSG_REQ,     /**< a request of SERVO NODE */
    SRV_MSG_NCMD,    /**< SERVO NODE > TEST's BENCH commands */
} srv_msg_kind_t;

/** @brief What the frame task posts: SETUP's values, a command or a
 *         request. */
typedef struct {
    uint8_t    kind; /**< srv_msg_kind_t */
    srv_cfg_t  cfg;  /**< SETUP's values */
    srv_cmd_t  cmd;  /**< SETUP's command */
    srvn_req_t req;  /**< SERVO NODE's request */
    uint32_t   pumps; /**< of a request: s_pumps at its post */
    uint32_t   at_ms; /**< of a request: when it was posted */
    uint32_t   safes; /**< s_safe_asks at the post */
    uint32_t   seq;   /**< s_stop_seq before an ARM was asked */
    uint16_t   ncmd[RCNODE_SRV_CH]; /**< TEST's commands */
} srv_msg_t;

/** @brief What the `blec` task publishes for the frame task. */
typedef struct {
    srv_view_t v;        /**< SETUP's view */
    uint32_t   bind_seq; /**< binds that ended, counted */
} srv_pub_t;

static QueueHandle_t s_q;        /**< the frame task's values and commands */
static portMUX_TYPE  s_mux = portMUX_INITIALIZER_UNLOCKED; /**< guards s_pub */
static srv_pub_t     s_pub;      /**< written by `blec`, read by the frame */
static srv_node_t    s_ctl;      /**< the controller, `blec`'s own */
static srv_pub_t     s_pub_next; /**< `blec`'s publication before it goes */
static srv_pub_t     s_seen;     /**< the frame task's copy of s_pub */
static srv_link_t    s_was = SRV_LINK_OFF; /**< the link as last logged */
static uint32_t      s_kept_seq; /**< the binds the frame task kept */
static atomic_bool   s_live;     /**< ARMED or an arm waiting */
static atomic_bool   s_stopped;  /**< a STOP latched or touch dead */
static atomic_uint   s_stop_seq; /**< stops and errors, counted */
static atomic_uint   s_pass_ms;  /**< the control task's last pass */
static atomic_bool   s_passed;   /**< a pass came since the start */
/** @brief The controller's errors and their causes, handed over as one. */
typedef struct {
    uint32_t errors;     /**< every error (srv_node_errors()) */
    uint32_t cmd_gaps;   /**< of them, no command taken while ARMED */
    uint32_t offs_no;    /**< of them, a refused OFF with its output on */
    uint32_t offs_late;  /**< of them, an OFF not taken in 1000ms */
    uint16_t off_err;    /**< the outputs the last of those names */
} srv_err_pub_t;
static srv_err_pub_t s_err_pub;  /**< written by `blec`, under s_mux */
static srv_err_pub_t s_err_seen; /**< the control task's copy */
static srv_errs_t    s_errs_seen; /**< the counts panel_srv_errors() gave
                                       last, by cause; control task */
static atomic_bool   s_off_late; /**< an OFF of the node is late now */
static atomic_uint   s_offs;     /**< OFFs of a port or the rail asked at the
                                      panel, counted */
static atomic_uint   s_node_offs; /**< srv_node_offs(), `blec`'s */
static atomic_bool   s_open;     /**< SERVO NODE is on top */
static srv_go_t      s_go;        /**< the run by the hold here, under s_mux */
static atomic_bool   s_run_scope; /**< a run on a node port stands, frame task's */
static atomic_bool   s_win_fast;  /**< a run on a node port goes: the 50ms stream, frame task's */
static atomic_bool   s_win_log;   /**< a run logs node columns: the 50ms stream, control task's */
static atomic_bool   s_pw_need;  /**< another screen needs the rail packets */
static atomic_uint   s_nt_errors; /**< SERVO NODE > TEST's errors, published */
static atomic_uint   s_nt_refused; /**< TEST ARMs refused, counted */
static atomic_bool   s_nt_touch;   /**< the last of them for a touch loss */
static unsigned      s_nt_refused_seen; /**< frame task: the last one handled */
static uint32_t      s_nt_starts;  /**< frame task: the START count stamped */
static uint32_t      s_nt_seq;     /**< frame task: s_stop_seq before START */
static uint32_t      s_nt_gen;     /**< the loss count stamped at START, s_mux */
static uint32_t      s_nt_consumed; /**< the last touch event taken then, s_mux */
static atomic_bool   s_nt_watched; /**< a TEST run past PREP, published by
                                        the frame task; a stalled frame task
                                        leaves it standing */
static char          s_nt_alert[128]; /**< the alert's line, under s_mux */
static uint32_t      s_nr_seen;    /**< servo_node_runs_errors() as last seen; frame task */

static srv_msg_t     s_run_arm;    /**< TEST's ARM until it is judged, `blec`'s own */
static bool          s_run_arm_on; /**< s_run_arm waits; `blec`'s own */
static atomic_uint   s_safe_asks;  /**< SETUP's SAFEs, counted: past s_q, which can be full */
static uint32_t      s_safes;      /**< of them served, `blec`'s own */

/** @brief Where s_job stands. */
enum {
    JOB_FREE = 0,  /**< `rio`'s: the next job may be posted */
    JOB_POSTED,    /**< handed over to `blec`               */
    JOB_RUNNING,   /**< `blec`'s, in the tunnel             */
    JOB_DONE       /**< back to `rio` with its result       */
};

static srv_tun_t     s_tun;      /**< the page tunnel, `blec`'s own */
static srv_thr_t     s_thr;      /**< a motor run's writer, `blec`'s own */
static srv_tun_job_t s_job;      /**< the one job, owned as s_job_st says */
static atomic_int    s_job_st;   /**< JOB_* */
static TaskHandle_t  s_waiter;   /**< the task waiting for s_job */
static atomic_bool   s_tun_up;   /**< the tunnel stands, published */
static atomic_uint   s_tun_gen;  /**< its generation, published */
static atomic_uint   s_mtu;      /**< the link's ATT MTU, published */
static srvb_t        s_bond;     /**< the bond with the node, `blec`'s own */
static bool          s_bond_up;  /**< the link srvb_link() last saw */

/**
 * @brief SETUP's values as the controller takes them.
 * @param out Receives them.
 */
static void cfg_from_settings(srv_cfg_t *out)
{
    memset(out, 0, sizeof(*out));
    out->en = settings_get_bool(SET_SNODE_EN);
    strncpy(out->addr, settings_text(SET_TEXT_SNODE_ADDR),
            sizeof(out->addr) - 1u);
    strncpy(out->name, settings_text(SET_TEXT_SNODE_NAME),
            sizeof(out->name) - 1u);
    uint8_t mac[6];
    if (esp_read_mac(mac, ESP_MAC_BASE) == ESP_OK) {
        wa_name(mac, out->who);     /* the name the Wi-Fi page has */
    }
    out->bind_seq = s_kept_seq;
    out->lang = ui_text_language() == UI_LANG_DE ? RCNODE_LANG_DE
                                                 : RCNODE_LANG_EN;
}

/** @brief SETUP's values to the task; dropped while its queue is full. */
static void post_cfg(void)
{
    if (s_q == NULL) {
        return;
    }
    srv_msg_t m = { .kind = SRV_MSG_CFG };
    cfg_from_settings(&m.cfg);
    if (xQueueSend(s_q, &m, 0) != pdTRUE) {
        ESP_LOGW(TAG, "queue full: settings not handed over");
    }
}

static bool test_touch_ok(void);

/**
 * @brief `blec` task: claim the key store for a command that writes it.  The
 *        claim first, then the bench: an ARM or an ON taken after the claim
 *        is refused, one before it shuts the gate.  bond_poll() lets it go.
 * @return false on a live bench, nothing claimed; true under a claim that
 *         stands already.
 */
static bool keys_claim(void)
{
    if (srvb_holds_keys(&s_bond)) {
        return true;
    }
    panel_ble_sec_hold(true);
    if (panel_ble_sec_quiet()) {
        return true;
    }
    panel_ble_sec_hold(false);
    return false;
}

/**
 * @brief A command of SETUP's bond rows to the bond, or UNBIND's judgement.
 * @param kind SRV_CMD_PAIR, _SAME, _NOT_SAME, _FORGET or _UNBIND.
 * @param now  The clock.
 * @return true when it was taken.
 */
static bool bond_command(uint8_t kind, uint32_t now)
{
    static const char *const k_what[] = {
        [SRVB_ASK_TAKEN] = "taken",
        [SRVB_ASK_REFUSED] = "refused",
        [SRVB_ASK_HELD] = "refused: the node is not SAFE and off",
        [SRVB_ASK_LIVE] = "refused: ARMED, a supply on or a programmer",
    };
    const bool quiet = !srvb_writes_keys(kind) || keys_claim();
    const srvb_ask_t r = srvb_ask(&s_bond, kind, srv_node_bond_held(&s_ctl),
                                  quiet, now);
    ESP_LOGI(TAG, "bond command %u %s, bond state %u", (unsigned)kind,
             k_what[r], (unsigned)s_bond.st);
    return r == SRVB_ASK_TAKEN;
}

/**
 * @brief The bond each poll: the link's start and end, the host's
 *        security events of this link, the clock, the actions owed on
 *        NimBLE, and the bond handed to the controller before its writes.
 * @param now The clock.
 */
static void bond_poll(uint32_t now)
{
    bleu_addr_t addr;
    const bool have_addr = bleu_addr_parse(s_ctl.cfg.addr, &addr);
    const bool up = s_ctl.linked && have_addr;
    const uint16_t conn = s_ctl.b.conn;
    if (up != s_bond_up) {
        s_bond_up = up;
        srvb_link(&s_bond, up, up && panel_ble_sec_has_key(&addr), now);
    }
    panel_sec_evt_t e;
    while (panel_ble_sec_get(&e)) {
        if (!up || e.conn != conn) {
            continue;   /* another link's, or one that ended */
        }
        if (e.kind == PANEL_SEC_ENC) {
            srvb_enc(&s_bond, e.status, e.bond, now);
        } else if (e.kind == PANEL_SEC_NUM) {
            srvb_number(&s_bond, e.num, now);
        }
    }
    srvb_step(&s_bond, now);
    for (srvb_act_t a = srvb_take(&s_bond); a != SRVB_ACT_NONE;
         a = srvb_take(&s_bond)) {
        switch (a) {
        case SRVB_ACT_FORGET:
            if (have_addr) {
                panel_ble_sec_forget(&addr);
            }
            break;
        case SRVB_ACT_SECURE:
            if (up) {
                (void)panel_ble_sec_start(conn);
            }
            break;
        case SRVB_ACT_YES:
        case SRVB_ACT_NO:
            if (up) {
                (void)panel_ble_sec_answer(conn, a == SRVB_ACT_YES);
            }
            break;
        case SRVB_ACT_FORGET_OTHERS:
            if (have_addr) {
                panel_ble_sec_forget_others(&addr);
            }
            break;
        default:
            break;
        }
    }
    srv_node_bonded(&s_ctl, up && srvb_bonded(&s_bond));
    /* The host stores a pairing's keys before its ENC_CHANGE, which ended
     * the pairing above, and the deletions owed are done. */
    panel_ble_sec_hold(srvb_holds_keys(&s_bond));
}

/**
 * @brief One command of SETUP, with its console line.
 * @param cmd The command.
 * @param now The clock.
 */
static void run_command(const srv_cmd_t *cmd, uint32_t now)
{
    if (cmd->kind == SRV_CMD_SCAN) {
        const srv_scan_t r = srv_node_scan(
            &s_ctl, atomic_load(&s_live) || s_ctl.live, now);
        panel_rnode_log_scan(TAG, (rnode_scan_t)r, s_ctl.refused);
    } else if (cmd->kind == SRV_CMD_BIND) {
        const bool ok = srv_node_bind(&s_ctl, cmd->arg, now);
        panel_rnode_log_bind(TAG, &s_ctl.core, cmd->arg, ok, s_ctl.cfg.addr,
                             s_ctl.cfg.name);
    } else if (cmd->kind == SRV_CMD_UNBIND) {
        if (!bond_command(cmd->kind, now)) {
            return;
        }
        char was[sizeof(s_ctl.cfg.addr)];
        memcpy(was, s_ctl.cfg.addr, sizeof(was));
        panel_rnode_log_unbind(TAG, srv_node_unbind(&s_ctl, now), was);
        /* The node's keys go with its bind. */
        bleu_addr_t a;
        if (bleu_addr_parse(was, &a)) {
            panel_ble_sec_forget(&a);
        }
        (void)srvb_forget(&s_bond, now);
    } else if (cmd->kind == SRV_CMD_ARM) {
        const srv_arm_t r = srv_node_arm(&s_ctl, now);
        if (r == SRV_ARM_OK) {
            ESP_LOGI(TAG, "ARM to the node");
        } else {
            ESP_LOGW(TAG, "ARM refused: %s",
                     r == SRV_ARM_STOPPED ? "the panel stands stopped"
                     : r == SRV_ARM_DEAD ? "the control task does not pass"
                     : r == SRV_ARM_UNBONDED ? "the link is not bonded"
                     : r == SRV_ARM_OFF_LATE ? "an OFF is not taken"
                                         : "no current frame of the node");
        }
    } else if (cmd->kind == SRV_CMD_SAFE) {
        ESP_LOGI(TAG, "SAFE to the node%s",
                 srv_node_safe(&s_ctl) ? "" : ": no node linked");
    } else {
        (void)bond_command(cmd->kind, now);
    }
}

/**
 * @brief TEST's ARM is refused, the screen told: its reason, then the count
 *        that shows it.
 * @param touch For a touch loss.
 */
static void run_arm_tell(bool touch)
{
    atomic_store(&s_nt_touch, touch);
    atomic_fetch_add(&s_nt_refused, 1u);
}

/**
 * @brief TEST's ARM that waits is refused, the screen told.
 * @param why   For the console.
 * @param touch For a touch loss.
 */
static void run_arm_drop(const char *why, bool touch)
{
    if (s_run_arm_on) {
        s_run_arm_on = false;
        ESP_LOGW(TAG, "TEST's ARM refused: %s", why);
        run_arm_tell(touch);
    }
}

/**
 * @brief TEST's ARM, once the control task has drained the touch driver's
 *        queue since its post (arm_pump_judge()): 5ms to 10ms.  A touch lost
 *        since TEST's START refuses it, as a local ARM (arm_watch_take_ok()).
 * @param now The clock.
 */
static void run_arm_poll(uint32_t now)
{
    if (!s_run_arm_on) {
        return;
    }
    const arm_pump_t j = arm_pump_judge(s_run_arm.pumps,
                                        atomic_load(&s_pumps),
                                        now_ms() - s_run_arm.at_ms, false);
    if (j == ARM_PUMP_WAIT) {
        return;
    }
    if (j == ARM_PUMP_OUT) {
        run_arm_drop("no drain of the touch queue", true);
        return;
    }
    if (s_run_arm.seq != (uint32_t)atomic_load(&s_stop_seq)) {
        run_arm_drop("a stop or an error came after it", false);
        return;
    }
    if (!test_touch_ok()) {
        run_arm_drop("a touch loss", true);
        return;
    }
    s_run_arm_on = false;
    if (!srvn_req_apply(&s_ctl, &s_run_arm.req, now)) {
        ESP_LOGW(TAG, "TEST's ARM not taken");
        run_arm_tell(false);
    }
}

/**
 * @brief SETUP's SAFE, before whatever the queue holds.
 * @param now The clock.
 */
static void safe_service(uint32_t now)
{
    const uint32_t asks = (uint32_t)atomic_load(&s_safe_asks);
    if (asks != s_safes) {
        s_safes = asks;
        const srv_cmd_t safe = { .kind = SRV_CMD_SAFE };
        run_arm_drop("a SAFE came after it", false);
        run_command(&safe, now);
    }
}

/**
 * @brief Whether a message was posted before the last SAFE and would drive
 *        after it, an ARM (srvn_req_void()) or TEST's commands, or is an ARM
 *        asked before a stop or an error.
 * @param m The message.
 * @return true when it is dropped; TEST is told of its ARM.
 */
static bool safe_voids(const srv_msg_t *m)
{
    static const srvn_req_t k_arm = { .kind = SRVN_REQ_ARM };
    if (m->kind == SRV_MSG_NCMD) {
        return m->safes != s_safes;
    }
    const srvn_req_t *r = m->kind == SRV_MSG_REQ ? &m->req
                          : m->kind == SRV_MSG_CMD
                                  && m->cmd.kind == SRV_CMD_ARM ? &k_arm
                                                                : NULL;
    const bool arm = r != NULL && (r->kind == (uint8_t)SRVN_REQ_ARM
                                   || r->kind == (uint8_t)SRVN_REQ_ARM_RUN);
    if (!srvn_req_void(r, m->safes, s_safes)
        && !(arm && m->seq != (uint32_t)atomic_load(&s_stop_seq))) {
        return false;
    }
    ESP_LOGW(TAG, "an ARM from before a SAFE, a stop or an error: dropped");
    if (r->kind == (uint8_t)SRVN_REQ_ARM_RUN) {
        run_arm_tell(false);
    }
    return true;
}

void panel_srv_blec_poll(uint32_t now)
{
    if (s_q == NULL) {
        return;
    }
    srv_msg_t m;
    safe_service(now);
    while (xQueueReceive(s_q, &m, 0) == pdTRUE) {
        /* Again with each message: one posted after a SAFE meets it served. */
        safe_service(now);
        if (safe_voids(&m)) {
            continue;
        }
        if (m.kind == SRV_MSG_CFG) {
            if (m.cfg.en && panel_ble_state() == PANEL_BLE_OFF) {
                ESP_LOGI(TAG, "servo node ON: starting Bluetooth LE");
                panel_ble_start();
            }
            srv_node_config(&s_ctl, &m.cfg, now);
        } else if (m.kind == SRV_MSG_REQ) {
            /* SERVO NODE's requests reach the node here, in the blec task,
             * and only here: the frame task only moves them from the
             * screen's queue into s_q.  Every ARM, ACCEPT and SAFE of the
             * screen is thereby a call in this task that runs before the
             * bench's pair state takes its asks later in the same poll;
             * a call from the frame task would pass the pair state by. */
            if (m.req.kind == (uint8_t)SRVN_REQ_ARM_RUN) {
                s_run_arm = m;          /* run_arm_poll() judges it */
                s_run_arm_on = true;
                continue;
            }
            if (srvn_req_is_off(&m.req)) {
                run_arm_drop("an OFF or a SAFE came after it", false);
            }
            if (m.req.kind != (uint8_t)SRVN_REQ_STALL
                && m.seq != (uint32_t)atomic_load(&s_stop_seq)) {
                m.req.b = 0u;   /* a hold from before a stop is none now */
            }
            if (!srvn_req_apply(&s_ctl, &m.req, now)) {
                ESP_LOGW(TAG, "SERVO NODE request %u not taken",
                         (unsigned)m.req.kind);
            }
        } else if (m.kind == SRV_MSG_NCMD) {
            /* TEST's commands: dropped by the controller after a stop or
             * a SAFE, and 150ms old or older (srv_node_cmd()). */
            (void)srv_node_cmd(&s_ctl, m.ncmd, now);
        } else {
            run_command(&m.cmd, now);
        }
    }
    run_arm_poll(now);
    /* The bond before every write of this poll: none of the panel's own
     * goes on a link that is not bonded. */
    bond_poll(now);
    const bool open = atomic_load(&s_open);
    srv_node_win_rate(&s_ctl, srvn_req_win_steps(
                                     open, atomic_load(&s_win_fast)
                                               || atomic_load(&s_win_log)));
    srv_node_run_scope(&s_ctl, atomic_load(&s_run_scope));
    srv_go_t go;
    taskENTER_CRITICAL(&s_mux);
    go = s_go;
    taskEXIT_CRITICAL(&s_mux);
    srv_node_run_go(&s_ctl, &go);
    srv_node_pw_want(&s_ctl, open || atomic_load(&s_pw_need)
                                 || panel_node_motor_pw_want());
    panel_node_motor_blec(&s_thr, s_ctl.bonded,
                          s_ctl.wm.have_win ? &s_ctl.wm.win : NULL, now);
    /* Alive: a pass of the control task within SRV_ALIVE_MS.  The clock
     * is read after the pass's time, so the age is never below 0. */
    const uint32_t pass = (uint32_t)atomic_load(&s_pass_ms);
    const bool alive = atomic_load(&s_passed)
                       && (uint32_t)(now_ms() - pass) < SRV_ALIVE_MS;
    srv_node_panel(&s_ctl, alive, atomic_load(&s_stopped),
                   (uint32_t)atomic_load(&s_stop_seq));
    srv_node_radio(&s_ctl, panel_rnode_radio(), now);
    /* SERVO's LIVE, SWEEP and RUDDER on a node port: their ARM and SAFE
     * before the pair takes the asks, their CMD after the panel's state. */
    panel_snode_blec(&s_ctl, now);
    /* Every ARM, ACCEPT and SAFE of the node through the bench's one
     * state, after the queue's and before the step's writes. */
    panel_pair_blec(&s_ctl, now);
    /* A job `rio` posted goes into the tunnel after the panel's state,
     * so a STOP latched now keeps it back. */
    if (atomic_load(&s_job_st) == JOB_POSTED
        && srv_tun_put(&s_tun, &s_job, now)) {
        atomic_store(&s_job_st, JOB_RUNNING);
    }
}

void panel_srv_blec_event(const bleu_evt_t *e, uint32_t now)
{
    if (s_q != NULL) {
        srv_node_event(&s_ctl, e, now);
        /* Before anything else of the frame is told: a session or a run
         * that sees the port off finds the OFF counted. */
        atomic_store(&s_node_offs, srv_node_offs(&s_ctl));
    }
}

bool panel_srv_blec_step(uint32_t now, bleu_act_t *out)
{
    if (s_q == NULL) {
        return false;
    }
    /* The language the node's screen shows its texts in (LANG). */
    srv_node_lang(&s_ctl, ui_text_language() == UI_LANG_DE ? RCNODE_LANG_DE
                                                           : RCNODE_LANG_EN);
    /* No scan while the bench or the node has an output live: a scan holds
     * the host stack's one connect for up to 12s. */
    return srv_node_step(&s_ctl, now, atomic_load(&s_live) || s_ctl.live,
                         out);
}

/**
 * @brief The console's counters line, every 5s while linked.
 * @param now The clock.
 */
static void log_counters(uint32_t now)
{
    static uint32_t at, frames, kas;
    if (now - at < SRV_LOG_MS) {
        return;
    }
    if (s_ctl.linked) {
        ESP_LOGI(TAG, "%u frames in %ums, lost %u, bad %u, %u KEEPALIVEs "
                      "(%u with STOP), %u STOPs, %u ARMs, %u SAFEs, "
                      "%u writes failed, errors %u",
                 (unsigned)(s_ctl.frames - frames), (unsigned)(now - at),
                 (unsigned)s_ctl.lost, (unsigned)s_ctl.bad,
                 (unsigned)(s_ctl.kas - kas), (unsigned)s_ctl.ka_stops,
                 (unsigned)s_ctl.stops, (unsigned)s_ctl.arms,
                 (unsigned)s_ctl.safes, (unsigned)s_ctl.wr_failed,
                 (unsigned)s_ctl.errors);
    }
    at = now;
    frames = s_ctl.frames;
    kas = s_ctl.kas;
}

void panel_srv_blec_publish(uint32_t now)
{
    if (s_q == NULL) {
        return;
    }
    srv_node_view(&s_ctl, now, &s_pub_next.v);
    s_pub_next.v.bond = s_bond.st;
    s_pub_next.v.bond_num = s_bond.num;
    s_pub_next.v.bond_secs = srvb_secs_left(&s_bond, now);
    const srv_link_t link = (srv_link_t)s_pub_next.v.link;
    if (link != s_was) {
        ESP_LOGI(TAG, "link %d -> %d, error %d code 0x%X, role %u "
                      "protocol %u board %u",
                 (int)s_was, (int)link, (int)s_ctl.b.err,
                 (unsigned)s_ctl.b.err_status, (unsigned)s_ctl.info_role,
                 (unsigned)s_ctl.info_proto, (unsigned)s_ctl.info_board);
        s_was = link;
    }
    log_counters(now);
    s_pub_next.bind_seq = s_ctl.bind_seq;
    /* The refusal before the error; the count and its causes at once, so
     * no error is told by another one's cause. */
    atomic_store(&s_off_late, srv_node_off_late(&s_ctl) != 0u);
    const srv_err_pub_t errs = {
        .errors = srv_node_errors(&s_ctl),
        .cmd_gaps = s_ctl.cmd_gaps,
        .offs_no = s_ctl.offs_no,
        .offs_late = s_ctl.offs_late,
        .off_err = s_ctl.off_err,
    };
    taskENTER_CRITICAL(&s_mux);
    s_err_pub = errs;
    taskEXIT_CRITICAL(&s_mux);
    if (srv_tun_take(&s_tun) != NULL) {
        atomic_store(&s_job_st, JOB_DONE);
        if (s_waiter != NULL) {
            xTaskNotifyGive(s_waiter);
        }
    }
    const bool up = s_ctl.linked && s_ctl.info_ok && s_ctl.bonded
                    && s_ctl.win_st == SRV_WINS_ON && srv_tun_usable(&s_tun);
    if (up && !atomic_load(&s_tun_up)) {
        atomic_fetch_add(&s_tun_gen, 1u);
    }
    atomic_store(&s_tun_up, up);
    atomic_store(&s_mtu, s_ctl.b.mtu);
    taskENTER_CRITICAL(&s_mux);
    s_pub = s_pub_next;
    taskEXIT_CRITICAL(&s_mux);
}

void panel_srv_start(void)
{
    srv_node_init(&s_ctl);
    srvb_init(&s_bond);
    srv_tun_init(&s_tun);
    srv_node_tun(&s_ctl, &s_tun);
    srv_thr_init(&s_thr);
    srv_node_thr(&s_ctl, &s_thr);
    s_q = xQueueCreate(SRV_Q_LEN, sizeof(srv_msg_t));
    if (s_q == NULL) {
        ESP_LOGE(TAG, "queue not created; servo node off");
        return;
    }
    post_cfg();
}

void panel_srv_settings_changed(setting_id_t id)
{
    if (id == SET_SNODE_EN) {
        post_cfg();
    }
}

void panel_srv_text_changed(setting_text_id_t id)
{
    if (id == SET_TEXT_SNODE_ADDR || id == SET_TEXT_SNODE_NAME) {
        post_cfg();
    }
}

void panel_srv_run_go(const srv_go_t *go)
{
    taskENTER_CRITICAL(&s_mux);
    s_go = *go;
    taskEXIT_CRITICAL(&s_mux);
}

void panel_srv_run_scope(bool on)
{
    atomic_store(&s_run_scope, on);
}

void panel_srv_win_fast(bool on)
{
    atomic_store(&s_win_fast, on);
}

void panel_srv_win_log(bool on)
{
    atomic_store(&s_win_log, on);
}

size_t panel_srv_log_windows(srv_win_cursor_t *c, bool logged,
                             log_node_t *out, size_t max)
{
    /* At most SRV_WIN_RING copies of a few dozen bytes under the lock.  A
     * drop (out NULL, max 0) passes every window waiting. */
    taskENTER_CRITICAL(&s_mux);
    const size_t n = (out == NULL)
                         ? srv_win_log_next(&s_pub.v.w, c, NULL, 0u)
                         : srv_win_log_pass(&s_pub.v.w, c, logged, out, max);
    taskEXIT_CRITICAL(&s_mux);
    return n;
}

void panel_srv_frame(bool armed)
{
    if (s_q == NULL) {
        return;
    }
    taskENTER_CRITICAL(&s_mux);
    s_seen = s_pub;
    taskEXIT_CRITICAL(&s_mux);
    wireless_pane_set_srv(&s_seen.v);
    panel_node_motor_frame(&s_seen.v);
    srvn_screen_set_view(&s_seen.v, now_ms());
    atomic_store(&s_open, srvn_screen_open());
    /* The screens that need the node's tunnel (an ACCEPT card) and its rail
     * packets (the set point), srv_accept.h. */
    const srv_need_in_t need = {
        .screen = ui_router_current(),
        .node_on = settings_get_bool(SET_SNODE_EN) && srvn_up(&s_seen.v),
        .servo_k = servo_run_node_need(ui_router_current()),
        .esc_k = esc_wire_node_k(false),
        .yge_k = esc_wire_node_k(true),
        .esc_open = esc_wire_pages.is_open(),
        .yge_open = yge_pages.is_open(),
        .srvn_tab = (uint8_t)srvn_screen_tab(),
    };
    atomic_store(&s_pw_need, srv_pwrep_need(&need, false));
    panel_pair_set_tun_need(srv_accept_need(&need));
    if (servo_run_node_take_again()) {
        panel_pair_accept_again();
    }
    /* A bind that ended is kept in SETUP, with a save asked, so the node
     * is the bound one after a restart. */
    panel_rnode_keep(&s_seen.v.rv, s_seen.bind_seq, &s_kept_seq, armed,
                     SET_TEXT_SNODE_ADDR, SET_TEXT_SNODE_NAME);
    /* The stops and errors as the frame before left them: what the screens
     * ask after this take is taken by the next one. */
    static uint32_t seq;
    srv_msg_t m = { .kind = SRV_MSG_CMD, .seq = seq,
                    .safes = (uint32_t)atomic_load(&s_safe_asks) };
    while (wireless_pane_take_srv(&m.cmd)) {
        if (m.cmd.kind == SRV_CMD_SAFE) {
            m.safes = (uint32_t)atomic_fetch_add(&s_safe_asks, 1u) + 1u;
            continue;
        }
        if (!panel_rnode_pass(&m.cmd, armed, s_seen.v.link,
                              TX_BNODE_SCAN_ARMED, TX_BNODE_SCAN_OFF)) {
            continue;
        }
        if (srvb_writes_keys((uint8_t)m.cmd.kind) && !panel_ble_sec_quiet()) {
            ui_router_set_alert(TR(SNODE_KEYS_LIVE));
            continue;
        }
        if (m.cmd.kind == SRV_CMD_UNBIND && s_seen.v.bond_held) {
            ui_router_set_alert(wireless_srv_bond_locked());
            continue;
        }
        if (xQueueSend(s_q, &m, 0) != pdTRUE) {
            ESP_LOGW(TAG, "queue full: command %d dropped", (int)m.cmd.kind);
        }
    }
    /* A request waits in the screen's queue while this one is full: an
     * OFF is never dropped here.  This task only moves requests; the
     * blec task applies them (panel_srv_blec_poll()). */
    m.kind = SRV_MSG_REQ;
    while (uxQueueSpacesAvailable(s_q) > 0u && srvn_screen_take(&m.req)) {
        if (m.req.on == 0u && (m.req.kind == (uint8_t)SRVN_REQ_PORT
                               || m.req.kind == (uint8_t)SRVN_REQ_RAIL)) {
            atomic_fetch_add(&s_offs, 1u);  /* before the OFF goes */
        }
        m.pumps = atomic_load(&s_pumps);
        m.at_ms = now_ms();
        /* TEST's ARM goes back to its START (panel_srv_test_stamp()). */
        m.seq = m.req.kind == (uint8_t)SRVN_REQ_ARM_RUN ? s_nt_seq : seq;
        (void)xQueueSend(s_q, &m, 0);
    }
    m.kind = SRV_MSG_NCMD;
    if (srvn_screen_take_cmd(m.ncmd) && xQueueSend(s_q, &m, 0) != pdTRUE) {
        ESP_LOGW(TAG, "queue full: TEST's command dropped");
    }
    seq = panel_srv_stop_seq();
    atomic_store(&s_nt_watched, srvn_screen_test_watched());
    const unsigned refused = atomic_load(&s_nt_refused);
    if (refused != s_nt_refused_seen) {
        s_nt_refused_seen = refused;
        srvn_screen_test_arm_refused(atomic_load(&s_nt_touch));
    }
    /* TEST's errors, with the alert's line made here in the language
     * showing before the count moves. */
    /* And the SERVO screen's LIMIT RUN and RUDDER AUTO on a node port
     * (servo_node_runs.h), counted with TEST's. */
    const uint32_t nr = servo_node_runs_errors();
    const uint32_t nt = srvn_screen_test_errors() + nr;
    if (nt != atomic_load(&s_nt_errors)) {
        char line[sizeof(s_nt_alert)];
        if (nr != s_nr_seen) {
            s_nr_seen = nr;
            (void)servo_node_runs_alert(line, sizeof(line));
        } else {
            (void)srvn_screen_test_alert(line, sizeof(line));
        }
        taskENTER_CRITICAL(&s_mux);
        memcpy(s_nt_alert, line, sizeof(s_nt_alert));
        taskEXIT_CRITICAL(&s_mux);
        atomic_store(&s_nt_errors, nt);
    }
}

void panel_srv_panel(bool live, bool stopped, uint32_t stop_seq)
{
    atomic_store(&s_live, live);
    atomic_store(&s_stopped, stopped);
    atomic_store(&s_stop_seq, stop_seq);
    atomic_store(&s_pass_ms, now_ms());
    atomic_store(&s_passed, true);
}

uint32_t panel_srv_stop_seq(void)
{
    return (uint32_t)atomic_load(&s_stop_seq);
}

void panel_srv_test_stamp(uint32_t loss_gen, uint32_t consumed, uint32_t seq)
{
    const uint32_t starts = srvn_screen_test_starts();
    if (starts == s_nt_starts) {
        return;
    }
    s_nt_starts = starts;
    s_nt_seq = seq;
    taskENTER_CRITICAL(&s_mux);
    s_nt_gen = loss_gen;
    s_nt_consumed = consumed;
    taskEXIT_CRITICAL(&s_mux);
}

/**
 * @brief `blec` task: whether TEST's ARM may go as the touch stream stands:
 *        no gesture dropped and no loss notice unconsumed since its START.
 * @return true when it may.
 */
static bool test_touch_ok(void)
{
    taskENTER_CRITICAL(&s_mux);
    const uint32_t gen = s_nt_gen;
    const uint32_t consumed = s_nt_consumed;
    taskEXIT_CRITICAL(&s_mux);
    return arm_watch_take_ok(gen, atomic_load(&s_loss_gen),
                             atomic_load(&s_pump_notice), consumed);
}

bool panel_srv_test_watched(void)
{
    return atomic_load(&s_nt_watched);
}

uint32_t panel_srv_errors(void)
{
    /* The counts and the causes panel_srv_alert() tells are one reading. */
    taskENTER_CRITICAL(&s_mux);
    s_err_seen = s_err_pub;
    taskEXIT_CRITICAL(&s_mux);
    s_errs_seen = (srv_errs_t){
        .tunnel = panel_rio_errors(),
        .cmd_gaps = s_err_seen.cmd_gaps,
        .motor = panel_node_motor_errors(),
        .runs = (uint32_t)atomic_load(&s_nt_errors),
        .offs = s_err_seen.offs_no,
        .offs_late = s_err_seen.offs_late,
    };
    return s_err_seen.errors + s_errs_seen.tunnel + s_errs_seen.runs
           + s_errs_seen.motor;
}

uint32_t panel_srv_offs(void)
{
    return (uint32_t)atomic_load(&s_offs) + (uint32_t)atomic_load(&s_node_offs);
}

bool panel_srv_off_late(void)
{
    return atomic_load(&s_off_late);
}

const char *panel_srv_alert(void)
{
    static srv_errs_t seen;      /* the control task's only */
    const srv_err_t which = srv_err_pick(&seen, &s_errs_seen);
    if (which == SRV_ERR_OFF_LATE) {
        static char late[SRV_OFF_LATE_LINE];
        srv_off_late_line(late, sizeof(late), s_err_seen.off_err);
        return late;
    }
    if (which == SRV_ERR_TUNNEL) {
        return TR(ALERT_SRV_TUN_CUT);
    }
    if (which == SRV_ERR_CMD) {
        return TR(ALERT_SRV_CMD_GAP);
    }
    if (which == SRV_ERR_OFF) {
        return TR(ALERT_SRV_OFF_NO);
    }
    if (which == SRV_ERR_MOTOR) {
        return panel_node_motor_alert();
    }
    if (which == SRV_ERR_RUN) {
        static char line[sizeof(s_nt_alert)];
        taskENTER_CRITICAL(&s_mux);
        memcpy(line, s_nt_alert, sizeof(line));
        taskEXIT_CRITICAL(&s_mux);
        return line;
    }
    return TR(ALERT_SRV_LOST);
}

const uint8_t *panel_srv_blec_ext(const bleu_act_t *a)
{
    return (a != NULL && s_tun.wire_len != 0u && a->h2 == s_tun.wire_len)
               ? s_tun.wire : NULL;
}

bool panel_srv_tun_up(uint32_t *gen)
{
    if (gen != NULL) {
        *gen = (uint32_t)atomic_load(&s_tun_gen);
    }
    return atomic_load(&s_tun_up);
}

/** @brief What `rio` waits past srv_tun_job_ms_max() before it gives a job
 *         up, ms: `blec`'s polls. */
#define TUN_GUARD_SLACK_MS 1000u

uint8_t panel_srv_tun_run(const rcnode_tun_frame_t *f, uint16_t n,
                          rcnode_tun_frame_t *ans, uint16_t *got)
{
    *got = 0u;
    if (s_q == NULL || f == NULL || ans == NULL || n == 0u
        || n > SRV_TUN_JOB_MAX) {
        return SRV_TUN_NOT_SENT;
    }
    /* As long as srv_tun.h's limits can take at the link's MTU; a job no
     * write of which fits is not sent. */
    const uint32_t most = srv_tun_job_ms_max(n, (uint16_t)atomic_load(&s_mtu));
    if (most == 0u) {
        return SRV_TUN_NOT_SENT;
    }
    const uint32_t guard = most + TUN_GUARD_SLACK_MS;
    int st = JOB_DONE;
    /* A job given up on that ended since: its slot is free again. */
    (void)atomic_compare_exchange_strong(&s_job_st, &st, JOB_FREE);
    if (atomic_load(&s_job_st) != JOB_FREE) {
        return SRV_TUN_NOT_SENT;
    }
    memcpy(s_job.f, f, (size_t)n * sizeof(f[0]));
    s_job.n = n;
    s_waiter = xTaskGetCurrentTaskHandle();
    (void)ulTaskNotifyTake(pdTRUE, 0);
    atomic_store(&s_job_st, JOB_POSTED);
    const uint32_t t0 = now_ms();
    while (atomic_load(&s_job_st) != JOB_DONE) {
        if (now_ms() - t0 >= guard) {
            ESP_LOGE(TAG, "tunnel job not ended in %ums", (unsigned)guard);
            return SRV_TUN_TIMEOUT;
        }
        (void)ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100));
    }
    *got = s_job.got;
    memcpy(ans, s_job.ans, (size_t)s_job.got * sizeof(ans[0]));
    const uint8_t status = s_job.status;
    atomic_store(&s_job_st, JOB_FREE);
    return status;
}
