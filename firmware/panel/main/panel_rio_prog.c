/**
 * @file panel_rio_prog.c
 * @brief The servo and ESC programmers on the servo node's ports, on the
 *        panel (panel_rio_prog.h).
 *
 * The service runs every pass of the `rio` task (10ms): the commands the
 * control task queued, one pass of each node half (rio_prog_pass(), then
 * rio_esc_pass()), the run's pulse on a programming port
 * (rio_pulse_pass()), and the publications under a lock.  While that pulse
 * drives, the halves exchange nothing and no session starts.  Its exchanges
 * block the task for a tunnel job each, 30 to 100ms over the radio.
 *
 * SPDX-License-Identifier: MIT
 */
#include "esc_prog.h"
#include "hitec_prog.h"
#include "kst_prog.h"
#include "panel_rio_prog.h"
#include "panel_srv.h"
#include "panel_supply.h"

#include <stdatomic.h>
#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "panel_rio.h"

/** @brief The console lines' tag. */
static const char *TAG = "rprog";

/** @brief Commands waiting at most. */
#define RPROG_Q_LEN 4

/** @brief Which model a command is of. */
typedef enum {
    RPROG_KST = 0,           /**< kst_prog.h */
    RPROG_HITEC,             /**< hitec_prog.h */
    RPROG_ESC,               /**< esc_prog.h */
    RPROG_YGE,               /**< yge_prog.h */
} rprog_kind_t;

/** @brief One command for a node half. */
typedef struct {
    uint8_t kind;            /**< rprog_kind_t */
    bool busy;               /**< answer it BUSY, carry nothing out */
    union {
        kst_prog_cmd_t   k;  /**< the KST command */
        hitec_prog_cmd_t h;  /**< the HITEC command */
        esc_prog_cmd_t   e;  /**< the ESC wire command */
        yge_prog_cmd_t   y;  /**< the YGE command */
    } u;                     /**< the command */
} rprog_msg_t;

static rio_prog_t     s_rp;      /**< the servo node half, `rio`'s own */
static rio_esc_t      s_re;      /**< the ESC node half, `rio`'s own */
static rio_esc_pub_t  s_epub;    /**< its publication */
static rio_esc_pub_t  s_enext;   /**< `rio`'s before it goes */
static rio_pulse_t    s_ru;      /**< the run's pulse, `rio`'s own */
static QueueHandle_t  s_q;       /**< control task -> `rio` */
static portMUX_TYPE   s_mux = portMUX_INITIALIZER_UNLOCKED; /**< guards s_pub */
static rio_prog_pub_t s_pub;     /**< the publication */
static rio_pulse_ask_t s_ask;    /**< the node session's ask, `blec`'s */
static uint32_t       s_ask_seq; /**< the ask s_ask_st is of */
static uint8_t        s_ask_st;  /**< rio_pulse_st_t of it */
static rio_prog_pub_t s_next;    /**< `rio`'s publication before it goes */
static rprog_msg_t    s_msg;     /**< `rio`'s command taken, off its stack */
static atomic_uint    s_k;       /**< the target's node port */
static atomic_uint    s_node_board;   /**< the node IOmcu's board */
static atomic_bool    s_node_armed; /**< the node's frame not SAFE */
static atomic_bool    s_port_on; /**< the target's node port reads on */
static atomic_uint    s_rx;      /**< SET_HITEC_RX, link_hitec_rx_t */
static atomic_uint    s_stops;   /**< the panel's stops */
static atomic_bool    s_stopped; /**< its STOP latched */
static atomic_bool    s_armed;   /**< its own outputs ARMED */
static atomic_bool    s_held;    /**< a session of any programmer holds a
                                      node port */
static atomic_bool    s_servo_held; /**< a KST or HITEC session holds one */
static atomic_uint    s_errors;  /**< rio_prog_errors() + rio_esc_errors()
                                      + rio_pulse_errors() */
static atomic_uint    s_run_errors; /**< rio_pulse_errors() */
static atomic_uint    s_esc_k;   /**< ESC wire's node port */
static atomic_uint    s_yge_k;   /**< YGE's node port */
static atomic_uint    s_bec;     /**< node ports a BEC feeds */
static atomic_bool    s_esc_held; /**< ESC wire holds a node port */
static atomic_bool    s_yge_held; /**< YGE holds a node port */
static atomic_uint    s_esc_nb;   /**< ESC wire's pins not given back */
static atomic_uint    s_esc_nb_k; /**< the node port of the last */
static atomic_uint    s_yge_nb;   /**< YGE's pins not given back */
static atomic_uint    s_yge_nb_k; /**< the node port of the last */

/**
 * @brief What the other tasks say, now.
 * @param now The clock.  @param out Receives it.
 */
static void bench_now(uint32_t now, rio_prog_in_t *out)
{
    memset(out, 0, sizeof(*out));
    out->k = (uint8_t)atomic_load(&s_k);
    out->board = (uint8_t)atomic_load(&s_node_board);
    out->node_armed = atomic_load(&s_node_armed);
    out->local_armed = atomic_load(&s_armed);
    out->port_on = atomic_load(&s_port_on);
    out->stopped = atomic_load(&s_stopped);
    out->off_late = panel_srv_off_late();
    out->stops = (uint32_t)atomic_load(&s_stops);
    out->errors = (uint32_t)atomic_load(&s_errors_found);
    out->offs = prog_offs_asked();
    out->rx_mode = (uint8_t)atomic_load(&s_rx);
    out->now = now;
}

/**
 * @brief What the node session asks of its programming port, now.
 * @param in The servo half's.  @param out Receives it.
 */
static void pulse_now(const rio_prog_in_t *in, rio_pulse_in_t *out)
{
    memset(out, 0, sizeof(*out));
    taskENTER_CRITICAL(&s_mux);
    out->ask = s_ask;
    taskEXIT_CRITICAL(&s_mux);
    out->board = in->board;
    out->node_safe = !in->node_armed;
    out->stopped = in->stopped;
    out->now = in->now;
}

/**
 * @brief What the other tasks say to the ESC node half, now.
 * @param in  The servo half's.  @param out Receives it.
 */
static void esc_now(const rio_prog_in_t *in, rio_esc_in_t *out)
{
    memset(out, 0, sizeof(*out));
    out->esc_k = (uint8_t)atomic_load(&s_esc_k);
    out->yge_k = (uint8_t)atomic_load(&s_yge_k);
    out->board = in->board;
    out->bec = (uint16_t)atomic_load(&s_bec);
    out->node_armed = in->node_armed;
    out->local_armed = in->local_armed;
    out->stopped = in->stopped;
    out->off_late = in->off_late;
    out->stops = in->stops;
    out->errors = in->errors;
    out->offs = in->offs;
    out->now = in->now;
}

/**
 * @brief Carry out the command taken (s_msg).  Each half learns first
 *        whether the other holds a node port now: a start an earlier
 *        command of this pass made counts.
 * @param r   The context.
 * @param in  What the other tasks say to the servo half.
 * @param ein And to the ESC half.
 * @param run A run's pulse drives a node port: no session starts.
 */
static void command(rio_t *r, rio_prog_in_t *in, rio_esc_in_t *ein, bool run)
{
    in->ext_held = rio_esc_held(&s_re) || run;
    ein->ext_held = rio_prog_held(&s_rp) || run;
    switch (s_msg.kind) {
    case RPROG_HITEC:
        if (s_msg.busy) {
            rio_prog_busy(&s_rp, true, s_msg.u.h.id);
        } else {
            rio_prog_hitec_cmd(&s_rp, r, in, &s_msg.u.h);
        }
        break;
    case RPROG_ESC:
        if (s_msg.busy) {
            rio_esc_busy(&s_re, false, s_msg.u.e.h.id);
        } else {
            rio_esc_esc_cmd(&s_re, r, ein, &s_msg.u.e);
        }
        break;
    case RPROG_YGE:
        if (s_msg.busy) {
            rio_esc_busy(&s_re, true, s_msg.u.y.h.id);
        } else {
            rio_esc_yge_cmd(&s_re, r, ein, &s_msg.u.y);
        }
        break;
    default:
        if (s_msg.busy) {
            rio_prog_busy(&s_rp, false, s_msg.u.k.id);
        } else {
            rio_prog_kst_cmd(&s_rp, r, in, &s_msg.u.k);
        }
        break;
    }
}

/**
 * @brief The service: one turn on the `rio` task.
 * @param ctx Not used.
 * @param r   The context.
 * @param now The clock.
 */
static void service(void *ctx, rio_t *r, uint32_t now)
{
    (void)ctx;
    static rio_prog_in_t in;    /* `rio` only: off its stack */
    static rio_esc_in_t  ein;
    static rio_pulse_in_t pin;
    bench_now(now, &in);
    esc_now(&in, &ein);
    pulse_now(&in, &pin);
    const bool run = rio_pulse_driving(&s_ru, &pin);
    /* One session on the node at a time, whichever programmer. */
    while (xQueueReceive(s_q, &s_msg, 0) == pdTRUE) {
        command(r, &in, &ein, run);
    }
    const uint32_t errs = rio_prog_errors(&s_rp) + rio_esc_errors(&s_re)
                          + rio_pulse_errors(&s_ru);
    in.ext_held = rio_esc_held(&s_re) || run;
    ein.ext_held = rio_prog_held(&s_rp) || run;
    const uint8_t k = in.k, esc_k = ein.esc_k, yge_k = ein.yge_k;
    if (run) {
        /* No target, no traffic: the port's commands have the tunnel. */
        in.k = 0u;
        ein.esc_k = 0u;
        ein.yge_k = 0u;
    }
    rio_prog_pass(&s_rp, r, &in);
    ein.ext_held = rio_prog_held(&s_rp) || run;
    rio_esc_pass(&s_re, r, &ein);
    in.k = k;
    ein.esc_k = esc_k;
    ein.yge_k = yge_k;
    /* The ask and the clock again: the halves' exchanges took their time. */
    bench_now(r->tun.now_ms(r->tun.ctx), &in);
    pulse_now(&in, &pin);
    rio_pulse_pass(&s_ru, r, &pin);
    const uint32_t now_errs = rio_prog_errors(&s_rp) + rio_esc_errors(&s_re)
                              + rio_pulse_errors(&s_ru);
    if (now_errs != errs) {
        ESP_LOGW(TAG, "node session ended: %u errors", (unsigned)now_errs);
    }
    const bool drives = rio_pulse_driving(&s_ru, &pin);
    in.ext_held = rio_esc_held(&s_re) || drives;
    ein.ext_held = rio_prog_held(&s_rp) || drives;
    rio_prog_publish(&s_rp, r, &in, &s_next);
    rio_esc_publish(&s_re, r, &ein, &s_enext);
    atomic_store(&s_servo_held, s_next.held);
    atomic_store(&s_held, s_next.held || s_enext.esc_held
                              || s_enext.yge_held);
    atomic_store(&s_esc_held, s_enext.esc_held);
    atomic_store(&s_yge_held, s_enext.yge_held);
    atomic_store(&s_esc_nb_k, (unsigned)s_enext.esc_nb_k);
    atomic_store(&s_esc_nb, s_enext.esc_not_back);
    atomic_store(&s_yge_nb_k, (unsigned)s_enext.yge_nb_k);
    atomic_store(&s_yge_nb, s_enext.yge_not_back);
    atomic_store(&s_errors, now_errs);
    atomic_store(&s_run_errors, rio_pulse_errors(&s_ru));
    taskENTER_CRITICAL(&s_mux);
    s_ask_seq = pin.ask.seq;
    s_ask_st = rio_pulse_state(&s_ru, pin.ask.seq);
    s_pub = s_next;
    s_epub = s_enext;
    taskEXIT_CRITICAL(&s_mux);
}

/**
 * @brief The claim of either half's pass before its first exchange
 *        (rio_prog_claim_fn): the control task's ARM sees it at once.  The
 *        other half's hold counts too: one half's claim never clears it.
 * @param ctx  Not used.
 * @param held A session of the calling half holds or starts on a node port.
 */
static void claim(void *ctx, bool held)
{
    (void)ctx;
    atomic_store(&s_held,
                 held || rio_prog_held(&s_rp) || rio_esc_held(&s_re));
    /* A session just started is the node's from here: an ABORT sent while
     * its first exchange runs reaches it with the target moved. */
    atomic_store(&s_servo_held, rio_prog_held(&s_rp));
}

void panel_rio_prog_start(void)
{
    rio_prog_init(&s_rp);
    rio_esc_init(&s_re);
    rio_pulse_init(&s_ru);
    rio_prog_on_claim(&s_rp, claim, NULL);
    rio_esc_on_claim(&s_re, claim, NULL);
    s_pub.pport = RIO_PROG_NO_PORT;
    s_pub.why = RIO_PROG_NO_TARGET;
    s_epub.esc_why = RIO_ESC_NO_NODE;
    s_epub.yge_why = RIO_ESC_NO_NODE;
    s_q = xQueueCreate(RPROG_Q_LEN, sizeof(rprog_msg_t));
    if (s_q == NULL || !panel_rio_add_service(service, NULL)) {
        ESP_LOGE(TAG, "not started: no programming on the servo node");
    }
}

void panel_rio_prog_node(uint8_t k, uint8_t board, bool node_armed,
                         bool port_on)
{
    atomic_store(&s_port_on, port_on);
    atomic_store(&s_k, (unsigned)k);
    atomic_store(&s_node_board, (unsigned)board);
    atomic_store(&s_node_armed, node_armed);
}

void panel_rio_prog_pulse(const rio_pulse_ask_t *ask)
{
    taskENTER_CRITICAL(&s_mux);
    s_ask = *ask;
    taskEXIT_CRITICAL(&s_mux);
}

uint8_t panel_rio_prog_pulse_state(uint32_t *seq)
{
    taskENTER_CRITICAL(&s_mux);
    const uint8_t st = s_ask_st;
    *seq = s_ask_seq;
    taskEXIT_CRITICAL(&s_mux);
    return st;
}

uint32_t panel_rio_prog_pulse_errors(void)
{
    return (uint32_t)atomic_load(&s_run_errors);
}

void panel_rio_prog_bench(uint32_t stops, bool stopped, bool armed)
{
    atomic_store(&s_stops, stops);
    atomic_store(&s_stopped, stopped);
    atomic_store(&s_armed, armed);
}

void panel_rio_prog_esc_node(uint8_t esc_k, uint8_t yge_k, uint16_t bec)
{
    atomic_store(&s_esc_k, (unsigned)esc_k);
    atomic_store(&s_yge_k, (unsigned)yge_k);
    atomic_store(&s_bec, (unsigned)bec);
}

bool panel_rio_prog_esc_routes(bool yge, bool local_held)
{
    if (yge) {
        return atomic_load(&s_yge_held)
               || (!local_held && atomic_load(&s_yge_k) != 0u);
    }
    return atomic_load(&s_esc_held)
           || (!local_held && atomic_load(&s_esc_k) != 0u);
}

void panel_rio_prog_rx(uint8_t mode)
{
    atomic_store(&s_rx, (unsigned)mode);
}

uint8_t panel_rio_prog_esc_k(bool yge)
{
    return (uint8_t)atomic_load(yge ? &s_yge_k : &s_esc_k);
}

bool panel_rio_prog_routes(bool local)
{
    /* The servo programmers' own hold: an ESC wire or YGE session on the
     * node leaves a local KST or HITEC session on its IOmcu. */
    return rio_prog_routes((uint8_t)atomic_load(&s_k),
                           atomic_load(&s_servo_held), local);
}

bool panel_rio_prog_held(void)
{
    return atomic_load(&s_held);
}

bool panel_rio_prog_node_armed(void)
{
    return atomic_load(&s_node_armed);
}

/**
 * @brief Queue a command.
 * @param m The command.  @return false without a queue or with it full.
 */
static bool post(const rprog_msg_t *m)
{
    return s_q != NULL && xQueueSend(s_q, m, 0) == pdTRUE;
}

bool panel_rio_prog_kst(const kst_prog_cmd_t *c, bool busy)
{
    static rprog_msg_t m;   /* control task only: off its stack */
    m.kind = (uint8_t)RPROG_KST;
    m.busy = busy;
    m.u.k = *c;
    return post(&m);
}

bool panel_rio_prog_hitec(const hitec_prog_cmd_t *c, bool busy)
{
    static rprog_msg_t m;   /* control task only: off its stack */
    m.kind = (uint8_t)RPROG_HITEC;
    m.busy = busy;
    m.u.h = *c;
    return post(&m);
}

bool panel_rio_prog_esc(const esc_prog_cmd_t *c, bool busy)
{
    static rprog_msg_t m;   /* control task only: off its stack */
    m.kind = (uint8_t)RPROG_ESC;
    m.busy = busy;
    m.u.e = *c;
    return post(&m);
}

bool panel_rio_prog_yge(const yge_prog_cmd_t *c, bool busy)
{
    static rprog_msg_t m;   /* control task only: off its stack */
    m.kind = (uint8_t)RPROG_YGE;
    m.busy = busy;
    m.u.y = *c;
    return post(&m);
}

void panel_rio_prog_pub(rio_prog_pub_t *out)
{
    if (out == NULL) {
        return;
    }
    taskENTER_CRITICAL(&s_mux);
    *out = s_pub;
    taskEXIT_CRITICAL(&s_mux);
}

void panel_rio_prog_esc_pub(rio_esc_pub_t *out)
{
    if (out == NULL) {
        return;
    }
    taskENTER_CRITICAL(&s_mux);
    *out = s_epub;
    taskEXIT_CRITICAL(&s_mux);
}

uint32_t panel_rio_prog_not_back(bool yge, uint8_t *k)
{
    if (k != NULL) {
        *k = (uint8_t)atomic_load(yge ? &s_yge_nb_k : &s_esc_nb_k);
    }
    return (uint32_t)atomic_load(yge ? &s_yge_nb : &s_esc_nb);
}

uint32_t panel_rio_prog_errors(void)
{
    return (uint32_t)atomic_load(&s_errors);
}
