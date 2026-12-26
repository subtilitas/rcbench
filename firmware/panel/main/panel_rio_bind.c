/**
 * @file panel_rio_bind.c
 * @brief OUTPUTS' node view on the panel (panel_rio_bind.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_rio_bind.h"

#include <stdatomic.h>
#include <stdbool.h>
#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"

#include "endpoints_link.h"
#include "outputs_node.h"
#include "panel_rio.h"
#include "panel_settings.h"
#include "panel_time.h"
#include "rio_bind.h"
#include "srvn_bus.h"

/** @brief The console lines' tag. */
static const char *TAG = "rio_bind";

static portMUX_TYPE   s_mux = portMUX_INITIALIZER_UNLOCKED; /**< guards the
                                                                 four below */
static rio_bind_job_t s_job;      /**< the write posted */
static bool           s_job_due;  /**< it waits for the service */
static rio_bind_res_t s_res;      /**< the last write's result */
static bool           s_res_due;  /**< it waits for the frame */
static atomic_bool    s_held;     /**< a session holds the tunnel */

/**
 * @brief The screen's hook, on app_main: one write posted.
 * @param job The write.
 * @return false while one waits.
 */
static bool post(const rio_bind_job_t *job)
{
    bool taken = false;
    taskENTER_CRITICAL(&s_mux);
    if (!s_job_due) {
        s_job = *job;
        s_job_due = true;
        taken = true;
    }
    taskEXIT_CRITICAL(&s_mux);
    return taken;
}

/**
 * @brief The service, on `rio`: the session state, and the write posted.
 * @param ctx Not used.
 * @param r   The context.
 * @param now The clock, ms.
 */
static void service(void *ctx, rio_t *r, uint32_t now)
{
    (void)ctx;
    atomic_store(&s_held, rio_held(r));
    static rio_bind_job_t job;  /* off the task's stack */
    bool due = false;
    taskENTER_CRITICAL(&s_mux);
    if (s_job_due) {
        job = s_job;
        s_job_due = false;
        due = true;
    }
    taskEXIT_CRITICAL(&s_mux);
    if (!due) {
        return;
    }
    rio_bind_res_t res;
    rio_bind_run(r, &job, endpoints_min(&s_endpoints),
                 endpoints_max(&s_endpoints), now, &res);
    ESP_LOGI(TAG, "write %u: result %u, gate %u, why %u, tunnel %u",
             (unsigned)res.seq, (unsigned)res.result, (unsigned)res.gate,
             (unsigned)res.why, (unsigned)res.status);
    taskENTER_CRITICAL(&s_mux);
    s_res = res;
    s_res_due = true;
    taskEXIT_CRITICAL(&s_mux);
}

void panel_rio_bind_init(void)
{
    outputs_node_set_apply(post);
    if (!panel_rio_add_service(service, NULL)) {
        ESP_LOGE(TAG, "no service slot: OUTPUTS writes no node binding");
    }
}

void panel_rio_bind_frame(void)
{
    static rio_snap_t snap;     /* app_main only, off its stack */
    panel_rio_snapshot(&snap);
    outputs_node_set_snapshot(&snap, now_ms());
    srvn_bus_set_snap(&snap, now_ms());
    outputs_node_set_session(atomic_load(&s_held));
    rio_bind_res_t res;
    bool due = false;
    taskENTER_CRITICAL(&s_mux);
    if (s_res_due) {
        res = s_res;
        s_res_due = false;
        due = true;
    }
    taskEXIT_CRITICAL(&s_mux);
    if (due) {
        outputs_node_set_result(&res);
    }
}
