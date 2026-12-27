/**
 * @file panel_rio.c
 * @brief The servo node's IOmcu on the panel (panel_rio.h).
 *
 * The task `rio` passes every RIO_POLL_MS: the tunnel's state from the
 * `blec` task (panel_srv_tun_up()), the requests of the other tasks, the
 * services, one step of the context (a request, or a page of the
 * snapshot), then the snapshot and the error count published.  A step
 * blocks in panel_srv_tun_run() for as long as its job runs: 30 to 100ms a
 * write over the radio, 1000ms at most for an answer.
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_rio.h"

#include <stdatomic.h>
#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "panel_srv.h"
#include "panel_time.h"

/** @brief The console lines' tag. */
static const char *TAG = "rio";

/** @brief The task's poll, ms. */
#define RIO_POLL_MS 10
/** @brief The task's stack, bytes: tools/stack_check.py holds it. */
#define RIO_STACK 5120
/** @brief Its priority: below the `blec` task's 2, which runs the tunnel. */
#define RIO_PRIO 1

/** @brief A service and its context. */
typedef struct {
    panel_rio_service_t fn;  /**< the service */
    void               *ctx; /**< its context */
} service_t;

static rio_t        s_rio;       /**< the context, the task's own */
static QueueHandle_t s_q;        /**< requests from the other tasks */
static service_t    s_svc[PANEL_RIO_SERVICES]; /**< the services */
static unsigned     s_svcs;      /**< how many */
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED; /**< guards s_pub */
static rio_snap_t   s_pub;       /**< the snapshot, published */
static atomic_uint  s_errors;    /**< rio_errors(), published */

/**
 * @brief The tunnel as the context uses it: panel_srv.h's job.
 * @param ctx Not used.
 * @param f   The frames.
 * @param n   Their count.
 * @param ans Receives the answers.
 * @param got Receives their count.
 * @return srv_tun_status_t.
 */
static uint8_t tun_run(void *ctx, const rcnode_tun_frame_t *f, uint16_t n,
                       rcnode_tun_frame_t *ans, uint16_t *got)
{
    (void)ctx;
    return panel_srv_tun_run(f, n, ans, got);
}

/** @brief The clock.  @param ctx Not used.  @return ms. */
static uint32_t tun_now(void *ctx)
{
    (void)ctx;
    return now_ms();
}

/**
 * @brief The task.
 * @param arg Unused.
 */
static void rio_task(void *arg)
{
    (void)arg;
    uint32_t errors = 0u;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(RIO_POLL_MS));
        uint32_t gen = 0u;
        const bool up = panel_srv_tun_up(&gen);
        rio_link(&s_rio, up, gen);
        static rio_req_t req;   /* off the task's stack */
        while (s_rio.qn < RIO_Q_MAX && xQueueReceive(s_q, &req, 0) == pdTRUE) {
            if (!rio_submit(&s_rio, &req) && req.done != NULL) {
                /* Not reached: panel_rio_submit() checked it.  The caller
                 * still gets its end. */
                rio_res_t res;
                memset(&res, 0, sizeof(res));
                res.status = SRV_TUN_NOT_SENT;
                req.done(req.ctx, &req, &res);
            }
        }
        if (!up) {
            /* rio_link() ended what waited; what came since ends too. */
            rio_link(&s_rio, false, gen);
        }
        const uint32_t now = now_ms();
        for (unsigned i = 0u; i < s_svcs; ++i) {
            s_svc[i].fn(s_svc[i].ctx, &s_rio, now);
        }
        (void)rio_step(&s_rio, now_ms());
        if (rio_errors(&s_rio) != errors) {
            errors = rio_errors(&s_rio);
            ESP_LOGW(TAG, "session cut: status %u, %u errors",
                     (unsigned)rio_last(&s_rio), (unsigned)errors);
        }
        atomic_store(&s_errors, errors);
        taskENTER_CRITICAL(&s_mux);
        s_pub = s_rio.snap;
        taskEXIT_CRITICAL(&s_mux);
    }
}

bool panel_rio_add_service(panel_rio_service_t fn, void *ctx)
{
    if (fn == NULL || s_svcs >= PANEL_RIO_SERVICES || s_q != NULL) {
        return false;
    }
    s_svc[s_svcs].fn = fn;
    s_svc[s_svcs].ctx = ctx;
    ++s_svcs;
    return true;
}

void panel_rio_start(void)
{
    const rio_tunnel_t t = { tun_run, tun_now, NULL };
    rio_init(&s_rio, &t);
    s_pub = s_rio.snap;
    s_q = xQueueCreate(RIO_Q_MAX, sizeof(rio_req_t));
    if (s_q == NULL
        || xTaskCreatePinnedToCore(rio_task, "rio", RIO_STACK, NULL,
                                   RIO_PRIO, NULL, 0) != pdPASS) {
        ESP_LOGE(TAG, "not started: the servo node's IOmcu is not reached");
    }
}

bool panel_rio_submit(const rio_req_t *req)
{
    if (s_q == NULL || !rio_req_ok(req)) {
        return false;
    }
    return xQueueSend(s_q, req, 0) == pdTRUE;
}

void panel_rio_snapshot(rio_snap_t *out)
{
    if (out == NULL) {
        return;
    }
    taskENTER_CRITICAL(&s_mux);
    *out = s_pub;
    taskEXIT_CRITICAL(&s_mux);
}

uint32_t panel_rio_errors(void)
{
    return (uint32_t)atomic_load(&s_errors);
}
